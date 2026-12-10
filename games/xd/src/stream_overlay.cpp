#include "stream_overlay_in.h"

#include <chrono>

namespace xd::stream {

namespace in {

/* the made faces and models, kept apart for Pokemon XG: its species rows hold other Pokemon and forms than XD's */
std::string FacesDir() { return PortXD_IsXG() ? "faces_xg" : "faces"; }
std::string Upper(std::string s) {
  for (char& c : s) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
  return s;
}
using Clock = std::chrono::steady_clock;

constexpr int kVersion = 2;
constexpr int kPageVersion = 2;
constexpr const char* kPageMarker = "<!-- xd-stream-overlay-page version ";

#include "stream_overlay_pages.inc"

const char* const kLooks[] = {"belt", "showcase", "native"};

std::string PageText(const std::string& look) {
  const char* const* chunks = look == "showcase" ? kPage_showcase : look == "native" ? kPage_native : kPage_belt;
  std::string t;
  for (; *chunks != nullptr; chunks++) t += *chunks;
  return t;
}

struct Member {
  int slot = 0;
  uint16_t row = 0;
  int national = 0;
  std::string name, nickname, item, status = "none";
  int level = 0, hp = 0, maxHp = 0, heart = 0, heartMax = 0;
  bool shiny = false, shadow = false, egg = false, onField = false;
  int letter = -1; // Unown: 0 A .. 27 ?
  std::string face;
  std::string still, small;
  int stillW = 0, stillH = 0;
  std::string gender = "none";
  long exp = 0, expStart = 0, expNext = 0;
  struct MoveSlot {
    std::string name, type;
    int pp = 0, maxPp = 0, cat = 0; // cat: 0 status, 1 physical, 2 special
  };
  std::vector<MoveSlot> moves; // companion
  std::vector<std::string> types;
  std::string nature, ability;
  bool hiddenAbility = false, haveStats = false;
  int natUp = -1, natDown = -1; // stat index (0 HP .. 5 Spe) the nature raises / lowers; -1 neutral
  int ivs[6] = {}, evs[6] = {}, stats[6] = {};
  struct Idle {
    std::string src;
    int frames = 0, w = 0, h = 0;
    double fps = 15;
  } idle;
};

struct WriteJob {
  std::string json, js;
  bool facesOnly = false;
};
struct FaceJob {
  uint16_t row = 0;
  int letter = -1;  // Unown: one face per letter, faces/201_L<n>_small.png (0 A .. 27 ?)
  std::vector<uint8_t> rgba;
  int w = 0, h = 0;
  bool shiny = false;
};

fs::path sFolder;
bool sLog = false;
bool sActive = false;
bool sStarted = false;
bool sAtExit = false;
bool sHadTeam = false;

std::mutex sMu;
std::condition_variable sCv;
std::deque<WriteJob> sJobs;
std::deque<FaceJob> sFaceJobs;
bool sQuit = false;
std::thread sThread;
std::set<uint16_t> sSmallHave, sSmallShinyHave, sSilHave;

/* The disc's faces sit on a filled background, so a plain darkened face is a dark square. A silhouette: everything
   joined to the edge that looks like the edge (or is see-through) becomes clear, the rest a flat dark fill. */
std::vector<uint8_t> Silhouette(const std::vector<uint8_t>& rgba, int w, int h) {
  std::vector<uint8_t> out(static_cast<size_t>(w) * h * 4, 0);
  if (w < 2 || h < 2 || rgba.size() < out.size()) return out;
  auto px = [&](int x, int y) { return &rgba[(static_cast<size_t>(y) * w + x) * 4]; };
  int br = 0, bg = 0, bb = 0, nb = 0;
  for (int x = 0; x < w; x++)
    for (int y : {0, h - 1}) { const uint8_t* p = px(x, y); if (p[3] > 128) br += p[0], bg += p[1], bb += p[2], nb++; }
  for (int y = 0; y < h; y++)
    for (int x : {0, w - 1}) { const uint8_t* p = px(x, y); if (p[3] > 128) br += p[0], bg += p[1], bb += p[2], nb++; }
  if (nb) br /= nb, bg /= nb, bb /= nb;
  auto back = [&](int x, int y) {
    const uint8_t* p = px(x, y);
    if (p[3] < 60) return true;
    const int d = std::abs(p[0] - br) + std::abs(p[1] - bg) + std::abs(p[2] - bb);
    return nb > 0 && d < 60;
  };
  std::vector<uint8_t> seen(static_cast<size_t>(w) * h, 0);
  std::vector<int> stack;
  for (int x = 0; x < w; x++) stack.push_back(x), stack.push_back((h - 1) * w + x);
  for (int y = 0; y < h; y++) stack.push_back(y * w), stack.push_back(y * w + w - 1);
  while (!stack.empty()) {
    const int i = stack.back();
    stack.pop_back();
    if (seen[i]) continue;
    const int x = i % w, y = i / w;
    if (!back(x, y)) continue;
    seen[i] = 1;
    if (x > 0) stack.push_back(i - 1);
    if (x < w - 1) stack.push_back(i + 1);
    if (y > 0) stack.push_back(i - w);
    if (y < h - 1) stack.push_back(i + w);
  }
  for (int i = 0; i < w * h; i++)
    if (!seen[i]) out[i * 4] = 16, out[i * 4 + 1] = 18, out[i * 4 + 2] = 26, out[i * 4 + 3] = 255;
  return out;
}
std::map<uint16_t, std::pair<int, int>> sStillHave, sStillShinyHave;
std::atomic<unsigned> sFaceVersion{0};
bool sWriteErrorTold = false;

int64_t sFrames = 0, sTotalNs = 0, sMaxNs = 0, sWrites = 0;

std::string sLastText;
Clock::time_point sLastPush{};
bool sDirty = false;
unsigned sSeq = 0;
std::map<uint16_t, int> sFaceTry;
std::map<uint16_t, std::pair<int, Member::Idle>> sIdleTry[2];
std::string sLook = "belt";

bool Explicit() {
  const char* e = std::getenv("XD_STREAM_OVERLAY");
  if (e != nullptr && e[0] == '1') return true;
  const char* s = std::getenv("XD_SETTINGS");
  return s != nullptr && std::strstr(s, "system.stream_overlay") != nullptr;
}

bool Allowed() {
  static int allowed = -1;
  if (allowed < 0) {
    if (std::getenv("XD_STREAM_OVERLAY_HELPER") != nullptr) allowed = 0;
    else if (Explicit()) allowed = 1;
    else {
      const char* replay = std::getenv("XD_BATTLE_REPLAY");
      allowed = (!xd::TestRun() && (replay == nullptr || replay[0] == 0)) ? 1 : 0;
    }
    if (!allowed) std::fprintf(stderr, "[stream overlay] off: this is a test run (XD_STREAM_OVERLAY=1 asks for it)\n");
  }
  return allowed != 0;
}

/* Dual-screen fork: the Android app sets XD_COMPANION=1 when the device has a second screen (XdActivity.java). The
   bottom-screen companion reads the same files as the stream overlay pages, so the writer runs whatever the setting says. */
bool CompanionOn() {
  const char* c = std::getenv("XD_COMPANION");
  return c != nullptr && c[0] == '1';
}

bool SettingOn() {
  if (CompanionOn()) return true;
  const es::Registry& reg = es::Global();
  const size_t i = reg.Find("system.stream_overlay");
  return i != es::kNoSetting && reg.ValueOf(i).i != 0;
}

void TellOnce(const char* what, const fs::path& p, const std::error_code& ec) {
  if (sWriteErrorTold) return;
  sWriteErrorTold = true;
  std::fprintf(stderr, "[stream overlay] %s %s failed (%s); the game goes on, nothing is written until this works again\n", what, p.string().c_str(),
               ec ? ec.message().c_str() : "write error");
}

bool WriteWhole(const fs::path& file, const std::string& text) {
  fs::path tmp = file;
  tmp += ".tmp";
  {
    std::ofstream f(tmp, std::ios::binary | std::ios::trunc);
    if (!f) { TellOnce("opening", tmp, std::error_code()); return false; }
    f.write(text.data(), static_cast<std::streamsize>(text.size()));
    f.flush();
    if (!f) { TellOnce("writing", tmp, std::error_code()); return false; }
  }
  std::error_code ec;
  fs::rename(tmp, file, ec);
  if (ec) {
    std::this_thread::sleep_for(std::chrono::milliseconds(30));
    ec.clear();
    fs::rename(tmp, file, ec);
    if (ec) { TellOnce("replacing", file, ec); fs::remove(tmp, ec); return false; }
  }
  sWriteErrorTold = false;
  return true;
}

void WriteOurPage(const fs::path& page, const std::string& look, bool withLook) {
  std::error_code ec;
  const std::string marker = std::string(kPageMarker) + std::to_string(kPageVersion) + (withLook ? " look=" + look : std::string()) + " -->";
  bool write = true;
  if (fs::exists(page, ec)) {
    std::ifstream f(page, std::ios::binary);
    std::string line;
    std::getline(f, line);
    while (!line.empty() && (line.back() == '\r' || line.back() == '\n')) line.pop_back();
    if (line.compare(0, std::strlen(kPageMarker), kPageMarker) != 0) write = false;
    else write = line != marker;
  }
  if (write) WriteWhole(page, marker + "\n" + PageText(look));
}

void SyncPages() {
  for (const char* l : kLooks) WriteOurPage(sFolder / (std::string("overlay_") + l + ".html"), l, false);
  WriteOurPage(sFolder / "overlay.html", sLook, true);
}

void WriteReadme() {
  std::error_code ec;
  const fs::path readme = sFolder / "READ ME.txt";
  if (!fs::exists(readme, ec)) {
    WriteWhole(readme,
               "Stream overlay (Pokemon XD PC port)\r\n\r\n"
               "OBS: Sources > + > Browser. Tick \"Local file\" and pick a page from this folder. Width 1000, height 260.\r\n"
               "  overlay.html          the look chosen in the game's SETTINGS (Stream overlay look); it changes when you change the setting\r\n"
               "  overlay_belt.html     Battle belt   (always this look)\r\n"
               "  overlay_showcase.html Showcase      (always this look)\r\n"
               "  overlay_native.html   Native XD     (always this look)\r\n"
               "The game writes party.js and party.json here while the setting \"Stream overlay\" is on (nothing otherwise).\r\n"
               "The pictures (ui folder) and the letters (font folder) are made from YOUR copy of the game the first time the overlay runs\r\n"
               "(a few seconds, once). If a page shows plain boxes at first, wait a moment: it reloads by itself when they are there.\r\n"
               "A page is rewritten by the program only while its first line is its own version marker; for your own look copy a page to\r\n"
               "my_overlay.html and change the copy. Format and details: docs/STREAM_OVERLAY.md.\r\n"
               "No server and no internet is used. To stop: switch the setting off. To remove: delete this folder.\r\n");
  }
}

bool PngSize(const fs::path& file, int& w, int& h) {
  std::ifstream f(file, std::ios::binary);
  unsigned char b[24];
  static const unsigned char kSignature[8] = {0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A};
  if (!f.read(reinterpret_cast<char*>(b), 24) || std::memcmp(b, kSignature, 8) != 0) return false;
  w = b[16] << 24 | b[17] << 16 | b[18] << 8 | b[19];
  h = b[20] << 24 | b[21] << 16 | b[22] << 8 | b[23];
  return w > 0 && h > 0 && w < 16384 && h < 16384;
}

bool CopyFile(const fs::path& from, const fs::path& to) {
  std::error_code ec;
  if (!fs::exists(from, ec)) return false;
  fs::path tmp = to;
  tmp += ".tmp";
  fs::copy_file(from, tmp, fs::copy_options::overwrite_existing, ec);
  if (ec) return false;
  fs::rename(tmp, to, ec);
  return !ec;
}

struct StripWant {
  uint16_t row = 0;
  bool shiny = false;
  bool alone = false;
  bool operator<(const StripWant& o) const { return row != o.row ? row < o.row : shiny != o.shiny ? shiny < o.shiny : alone < o.alone; }
};
std::set<StripWant> sStripQueue, sStripDone, sStripBusy;
std::atomic<bool> sInBattle{false};
std::atomic<bool> sHelperStop{false};
std::thread sHelperThread;
std::atomic<int64_t> sHelperMs{0};
std::atomic<int> sIdleGen{0};
std::atomic<bool> sMovingOn{true};

bool HelperExe(fs::path& exe) {
#if defined(_WIN32)
  wchar_t buf[4096];
  const DWORD n = GetModuleFileNameW(nullptr, buf, 4096);
  if (n == 0 || n >= 4096) return false;
  exe = fs::path(std::wstring(buf, n));
#elif defined(__APPLE__)
  char buf[4096];
  uint32_t size = sizeof buf;
  if (_NSGetExecutablePath(buf, &size) != 0) return false;
  exe = fs::path(buf);
#else
  char buf[4096];
  const ssize_t n = readlink("/proc/self/exe", buf, sizeof buf - 1);
  if (n <= 0) return false;
  buf[n] = 0;
  exe = fs::path(buf);
#endif
  return true;
}

std::vector<std::string> HelperEnvironment(const std::string& items, bool packs, const fs::path& faces, const fs::path& scratch) {
  static const char* const kDrop[] = {"XD_RENDER_", "XD_INPUT_", "XD_REPLAY", "XD_WARP", "XD_DEV_", "XD_PHOTO", "XD_MENU_SCRIPT", "XD_STREAM_OVERLAY", "XD_STATE_",
                                      "XD_CALL_", "XD_BATTLE_REPLAY", "XD_CAPTURE", "XD_AUDIO_DUMP", "XD_RECORD", "XD_SHOT", "XD_CARD_DIR", "XD_CACHE_DIR",
                                      "XD_PARENT_PID", "XD_TURBO", "XD_DETERMINISTIC", "XD_CHALLENGES", "XD_RUN_LABEL"};
  std::vector<std::string> env;
#if defined(_WIN32)
  LPWCH block = GetEnvironmentStringsW();
  for (const wchar_t* p = block; p != nullptr && *p != 0; p += std::wcslen(p) + 1) {
    const int n = WideCharToMultiByte(CP_UTF8, 0, p, -1, nullptr, 0, nullptr, nullptr);
    std::string e(n > 0 ? n - 1 : 0, '\0');
    if (n > 1) WideCharToMultiByte(CP_UTF8, 0, p, -1, e.data(), n, nullptr, nullptr);
    env.push_back(std::move(e));
  }
  FreeEnvironmentStringsW(block);
#else
  for (char** e = environ; e != nullptr && *e != nullptr; e++) env.emplace_back(*e);
#endif
  std::vector<std::string> out;
  for (const std::string& e : env) {
    bool drop = e.empty() || e[0] == '=';
    for (const char* d : kDrop) drop = drop || e.compare(0, std::strlen(d), d) == 0;
    if (!drop) out.push_back(e);
  }
  const auto u8 = [](const fs::path& p) { const std::u8string t = p.u8string(); return std::string(t.begin(), t.end()); };
  out.push_back("XD_RENDER_ICON=" + items);
  out.push_back("XD_RENDER_ICON_DIR=" + u8(faces));
  out.push_back("XD_RENDER_ICON_SIZE=512");
  out.push_back("XD_CARD_DIR=" + u8(scratch / "card"));
  out.push_back("XD_CACHE_DIR=" + u8(scratch / "cache"));
  out.push_back("XD_STREAM_OVERLAY_HELPER=1");
  out.push_back("XD_RUN_LABEL=stream overlay pictures");
  out.push_back("XD_NO_MESSAGE_BOXES=1");
  out.push_back("SDL_AUDIO_DRIVER=dummy");
  out.push_back("SDL_AUDIODRIVER=dummy");
  if (packs) out.push_back("XD_CHALLENGES=gen4_pokemon,gen57_pokemon");
#if defined(_WIN32)
  out.push_back("XD_PARENT_PID=" + std::to_string(static_cast<unsigned long>(GetCurrentProcessId())));
#else
  out.push_back("XD_PARENT_PID=" + std::to_string(static_cast<long>(getpid())));
#endif
  return out;
}

int RunHelper(const std::string& items, bool packs) {
  fs::path exe;
  const char* disc = PortXD_DiscPath();
  if (!HelperExe(exe) || disc == nullptr || disc[0] == 0) return -1;
  const fs::path faces = sFolder / FacesDir(), scratch = sFolder / "helper";
  std::error_code ec;
  fs::create_directories(faces, ec);
  fs::create_directories(scratch / "card", ec);
  fs::create_directories(scratch / "cache", ec);
  const std::vector<std::string> env = HelperEnvironment(items, packs, faces, scratch);
#if defined(_WIN32)
  std::wstring envBlock;
  const auto wide = [](const std::string& t) {
    const int n = MultiByteToWideChar(CP_UTF8, 0, t.c_str(), -1, nullptr, 0);
    std::wstring w(n > 0 ? n - 1 : 0, L'\0');
    if (n > 1) MultiByteToWideChar(CP_UTF8, 0, t.c_str(), -1, w.data(), n);
    return w;
  };
  for (const std::string& e : env) {
    envBlock += wide(e);
    envBlock += L'\0';
  }
  envBlock += L'\0';
  std::wstring cmd = L"\"" + exe.wstring() + L"\" \"" + wide(disc) + L"\"";
  STARTUPINFOW si{};
  si.cb = sizeof si;
  PROCESS_INFORMATION pi{};
  const BOOL ok = CreateProcessW(nullptr, cmd.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW | CREATE_UNICODE_ENVIRONMENT | BELOW_NORMAL_PRIORITY_CLASS, envBlock.data(),
                                 exe.parent_path().c_str(), &si, &pi);
  if (!ok) return -1;
  CloseHandle(pi.hThread);
  DWORD code = 0;
  for (int waited = 0;; waited += 250) {
    if (WaitForSingleObject(pi.hProcess, 250) == WAIT_OBJECT_0) break;
    if (sHelperStop.load() || waited > 15 * 60 * 1000) {
      TerminateProcess(pi.hProcess, 124);
      WaitForSingleObject(pi.hProcess, 5000);
      break;
    }
  }
  GetExitCodeProcess(pi.hProcess, &code);
  CloseHandle(pi.hProcess);
  return static_cast<int>(code);
#else
  std::vector<char*> envp;
  for (const std::string& e : env) envp.push_back(const_cast<char*>(e.c_str()));
  envp.push_back(nullptr);
  const std::string exeText = exe.string();
  std::string discText = disc;
  char* argv[] = {const_cast<char*>(exeText.c_str()), discText.data(), nullptr};
  pid_t pid = 0;
  if (posix_spawn(&pid, exeText.c_str(), nullptr, nullptr, argv, envp.data()) != 0) return -1;
  setpriority(PRIO_PROCESS, static_cast<id_t>(pid), 10);
  int status = 0;
  for (int waited = 0;; waited += 250) {
    const pid_t r = waitpid(pid, &status, WNOHANG);
    if (r == pid) return WIFEXITED(status) ? WEXITSTATUS(status) : -2;
    if (sHelperStop.load() || waited > 15 * 60 * 1000) {
      kill(pid, SIGKILL);
      waitpid(pid, &status, 0);
      return -3;
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(250));
  }
#endif
}

void HelperMain() {
  for (;;) {
    std::vector<StripWant> batch;
    for (;;) {
      if (sHelperStop.load()) return;
      {
        std::lock_guard<std::mutex> g(sMu);
        if (!sStripQueue.empty() && !sInBattle.load()) break;
      }
      std::this_thread::sleep_for(std::chrono::milliseconds(300));
    }
    for (int i = 0; i < 10 && !sHelperStop.load(); i++) std::this_thread::sleep_for(std::chrono::milliseconds(300));
    if (sHelperStop.load()) return;
    {
      std::lock_guard<std::mutex> g(sMu);
      for (const StripWant& w : sStripQueue) {
        if (!batch.empty() && (w.alone || batch.front().alone)) continue;
        if (batch.size() < 6) batch.push_back(w);
      }
      for (StripWant w : batch) {
        sStripQueue.erase(w);
        w.alone = false;
        sStripBusy.insert(w);
      }
    }
    if (batch.empty()) continue;
    std::string items;
    bool packs = false;
    for (const StripWant& w : batch) {
      items += (items.empty() ? "" : ",") + std::string("strip:") + std::to_string(w.row) + (w.shiny ? ":shiny" : "");
      packs = packs || w.row >= 415;
    }
    const auto t0 = Clock::now();
    const int code = RunHelper(items, packs);
    const int64_t ms = std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now() - t0).count();
    sHelperMs += ms;
    if (sLog || code != 0) std::fprintf(stderr, "[stream overlay] moving pictures for %s: helper ended with %d after %.1f s\n", items.c_str(), code, ms / 1000.0);
    {
      std::error_code ec;
      std::lock_guard<std::mutex> g(sMu);
      for (StripWant w : batch) {
        w.alone = false;
        sStripBusy.erase(w);
      }
      for (StripWant w : batch) {
        const bool made = fs::exists(sFolder / FacesDir() / (std::to_string(w.row) + (w.shiny ? "_idle_shiny" : "_idle") + ".txt"), ec);
        if (!made && batch.size() > 1 && !w.alone) {
          w.alone = true;
          sStripQueue.insert(w);
        } else {
          w.alone = false;
          sStripDone.insert(w);
        }
      }
    }
    sIdleGen++;
  }
}

void WantIdle(const Member& m) {
  if (!sMovingOn || m.egg || m.idle.frames > 0) return;
  std::lock_guard<std::mutex> g(sMu);
  const StripWant w{m.row, m.shiny, false};
  const StripWant alone{m.row, m.shiny, true};
  if (sStripDone.count(w) == 0 && sStripBusy.count(w) == 0 && sStripQueue.count(w) == 0 && sStripQueue.count(alone) == 0) sStripQueue.insert(w);
}

void ThreadMain() {
  const fs::path pictures = xd::UserFolder() / "icons" / "pokedex";
  std::unique_lock<std::mutex> lk(sMu);
  for (;;) {
    sCv.wait(lk, [] { return sQuit || !sJobs.empty() || !sFaceJobs.empty(); });
    while (!sFaceJobs.empty()) {
      FaceJob j = std::move(sFaceJobs.front());
      sFaceJobs.pop_front();
      lk.unlock();
      std::error_code ec;
      fs::create_directories(sFolder / FacesDir(), ec);
      const std::string n = j.letter >= 0 ? std::to_string(j.row) + "_L" + std::to_string(j.letter) : std::to_string(j.row);
      bool changed = false;
      if (j.rgba.empty()) {
        for (int sh = 0; sh < 2; sh++) {
          const std::string suffix = sh ? "_shiny.png" : ".png";
          bool have;
          {
            std::lock_guard<std::mutex> g(sMu);
            have = (sh ? sStillShinyHave : sStillHave).count(j.row) != 0;
          }
          if (have) continue;
          const fs::path to = sFolder / FacesDir() / (n + suffix);
          if (CopyFile(pictures / ("pokemon_" + n + suffix), to)) {
            int w = 0, h = 0;
            if (!PngSize(to, w, h)) { fs::remove(to, ec); continue; }
            std::lock_guard<std::mutex> g(sMu);
            (sh ? sStillShinyHave : sStillHave)[j.row] = {w, h};
            changed = true;
          }
        }
      } else {
        const bool have = j.letter < 0 && [&] {
          std::lock_guard<std::mutex> g(sMu);
          return (j.shiny ? sSmallShinyHave : sSmallHave).count(j.row) != 0;
        }();
        if (j.letter >= 0) {  // an Unown letter: just the picture
          if (engine::hdtex::WritePngRgba(sFolder / FacesDir() / (n + (j.shiny ? "_small_shiny.png" : "_small.png")), static_cast<uint32_t>(j.w), static_cast<uint32_t>(j.h), j.rgba.data()))
            changed = true;
          lk.lock();
          if (changed) sFaceVersion++;
          continue;
        }
        if (!have && engine::hdtex::WritePngRgba(sFolder / FacesDir() / (n + (j.shiny ? "_small_shiny.png" : "_small.png")), static_cast<uint32_t>(j.w), static_cast<uint32_t>(j.h), j.rgba.data())) {
          std::lock_guard<std::mutex> g(sMu);
          (j.shiny ? sSmallShinyHave : sSmallHave).insert(j.row);
          changed = true;
        }
        const bool haveSil = [&] {
          std::lock_guard<std::mutex> g(sMu);
          return sSilHave.count(j.row) != 0;
        }();
        if (!j.shiny && !haveSil) {
          const auto sil = Silhouette(j.rgba, j.w, j.h);
          if (engine::hdtex::WritePngRgba(sFolder / FacesDir() / (n + "_sil.png"), static_cast<uint32_t>(j.w), static_cast<uint32_t>(j.h), sil.data())) {
            std::lock_guard<std::mutex> g(sMu);
            sSilHave.insert(j.row);
            changed = true;
          }
        }
      }
      lk.lock();
      if (changed) sFaceVersion++;
    }
    if (!sJobs.empty()) {
      WriteJob j = std::move(sJobs.back());
      sJobs.clear();
      lk.unlock();
      std::error_code ec;
      fs::create_directories(sFolder, ec);
      const bool a = WriteWhole(sFolder / "party.json", j.json);
      const bool b = WriteWhole(sFolder / "party.js", j.js);
      if (a && b) sWrites++;
      lk.lock();
    }
    if (sQuit && sJobs.empty() && sFaceJobs.empty()) return;
  }
}

std::string Utf8Of(const uint16_t* chars) { return xd::pokedex::Utf8(chars); }

std::string StatusOf(uint32_t condition) {
  switch (condition) {
    case 3: return "poison";
    case 4: return "bad_poison";
    case 5: return "paralysis";
    case 6: return "burn";
    case 7: return "freeze";
    case 8: return "sleep";
    default: return "none";
  }
}

void SpeciesInfo(uint16_t row, int& national, std::string& name) {
  national = 0;
  name.clear();
  if (pokemon_data == nullptr || pokemon_data_number == nullptr || row == 0 || row >= *pokemon_data_number) return;
  const PokemonData& d = pokemon_data[row];
  national = d.numPokemon;
  if (national == 0 && xd::forms::Loaded()) {
    const uint32_t base = xd::forms::BaseOf(row);
    if (base != 0 && base < *pokemon_data_number) national = pokemon_data[base].numPokemon;
  }
  if (d.name != 0) name = Utf8Of(GSmsgGetGSchar(d.name));
}

int sDiscFaceState = 0; // 0 not tried, 1 poke_face.fsys open, 2 could not be read
std::string sDiscFaceNote;  // companion status: what poke_face.fsys holds, and how the last face was matched
int sDiscFaceHits = 0, sDiscFaceMisses = 0;
bool DiscFaceTexture(u32 texID, std::vector<uint8_t>& rgba, int& w, int& h) {
  static std::vector<uint8_t> bytes;
  static FsysArchive fsys{};
  int& state = sDiscFaceState;
  if (state == 0) {
    bytes = xd::kit2::DiscFile("poke_face.fsys");
    state = !bytes.empty() && Fsys_Open(bytes.data(), bytes.size(), &fsys) ? 1 : 2;
    if (state == 1) {
      sDiscFaceNote = "entries " + std::to_string(fsys.count) + ":";
      for (uint32_t i = 0; i < fsys.count && i < 4; i++) {
        FsysEntry e;
        if (Fsys_Entry(&fsys, i, &e)) {
          char b[48];
          std::snprintf(b, sizeof b, " %08x/t%u", static_cast<unsigned>(e.id), static_cast<unsigned>(e.type));
          sDiscFaceNote += b;
        }
      }
    }
  }
  if (state != 1) return false;
  /* The texture's id as the face table names it; the archive may list it with only its low 16 bits (the file's number
     within poke_face.fsys) or with another group number on top. Try the exact id first. */
  for (int pass = 0; pass < 3; pass++) {
    for (uint32_t i = 0; i < fsys.count; i++) {
      FsysEntry e;
      if (!Fsys_Entry(&fsys, i, &e)) continue;
      const bool match = pass == 0 ? e.id == texID : pass == 1 ? e.id == (texID >> 16) : (e.id & 0xFFFF) == (texID & 0xFFFF);
      if (!match) continue;
      uint32_t size = 0;
      uint8_t* data = Fsys_Extract(&fsys, i, &size);
      if (data == nullptr) continue;
      const bool ok = xd::kit2::DecodeTexture(data, size, rgba, w, h);
      std::free(data);
      if (!ok) continue;
      sDiscFaceHits++;
      if (sDiscFaceHits == 1) {
        char b[64];
        std::snprintf(b, sizeof b, "; first hit tex %08x by rule %d (t%u)", static_cast<unsigned>(texID), pass, static_cast<unsigned>(e.type));
        sDiscFaceNote += b;
      }
      return true;
    }
  }
  if (++sDiscFaceMisses == 1) {
    char b[48];
    std::snprintf(b, sizeof b, "; first miss tex %08x", static_cast<unsigned>(texID));
    sDiscFaceNote += b;
  }
  return false;
}

bool FaceOfId(uint16_t row, uint16_t faceId, int letter);
/* Unown has no face of its own in its species row: the game picks one per letter (menuFace.cpp unknown_face_id_tbl, face
   0x305 + letter, the shiny one 0x321 + letter). The species' face is A's; each letter's goes to faces/201_L<n>_small.png. */
void TryGameFace(uint16_t row) {
  if (pokemon_data == nullptr || pokemon_data_number == nullptr || row >= *pokemon_data_number || poke_face == nullptr || poke_face_number == nullptr) return;
  if (row == 201) {
    static uint32_t lettersDone = 0;
    for (int k = 0; k < 28; k++)
      if (!((lettersDone >> k) & 1) && FaceOfId(row, static_cast<uint16_t>(0x305 + k), k)) lettersDone |= 1u << k;
    FaceOfId(row, 0x305, -1);
    return;
  }
  FaceOfId(row, pokemon_data[row].cgData[0].spriteId, -1);
}
bool FaceOfId(uint16_t row, uint16_t faceId, int letter) {
  if (faceId == 0 || faceId >= *poke_face_number) return false;
  const u32 texID = static_cast<const MenuFaceData*>(poke_face)[faceId].texID;
  if (texID == 0) return false;
  std::vector<uint8_t> all;
  int w = 0, h = 0;
  const auto* tex = menuFaceSearchEnable(faceId) == 1 ? static_cast<const GStexture*>(GSresGetResourceAllGroup(texID)) : nullptr;
  if (tex != nullptr) {
    const void* data = GXGetTexObjData(&tex->texObj);
    w = GXGetTexObjWidth(&tex->texObj), h = GXGetTexObjHeight(&tex->texObj);
    const u32 fmt = GXGetTexObjFmt(&tex->texObj);
    const u32 tlutFmt = tex->tlutFormat == 2 ? GX_TL_RGB565 : tex->tlutFormat == 3 ? GX_TL_RGB5A3 : GX_TL_IA8;
    all.assign(static_cast<size_t>(w) * h * 4, 0);
    if (data == nullptr || w == 0 || h == 0 || !PortGX_DecodeTexture(data, w, h, fmt, tex->tlutData, tlutFmt, all.data())) all.clear();
  }
  if (all.empty() && !DiscFaceTexture(texID, all, w, h)) return false;
  if (w > 42 && w % 42 == 0 && h % 42 == 0) {
    const int tile = 42;
    std::vector<uint8_t> first(static_cast<size_t>(tile) * h * 4);
    for (int y = 0; y < h; y++) std::memcpy(&first[static_cast<size_t>(y) * tile * 4], &all[static_cast<size_t>(y) * w * 4], static_cast<size_t>(tile) * 4);
    all = std::move(first);
    w = tile;
  }
  const bool sheet = h >= 2 * w;
  const int part = sheet ? h / 2 : h;
  std::lock_guard<std::mutex> g(sMu);
  for (int k = 0; k < (sheet ? 2 : 1); k++) {
    FaceJob j;
    j.row = row;
    j.letter = letter;
    j.w = w;
    j.h = part;
    j.shiny = k == 1;
    j.rgba.assign(all.begin() + static_cast<size_t>(k) * part * w * 4, all.begin() + static_cast<size_t>(k + 1) * part * w * 4);
    sFaceJobs.push_back(std::move(j));
  }
  sCv.notify_one();
  return true;
}

void WantFace(uint16_t row) {
  bool needStill, needSmall;
  {
    std::lock_guard<std::mutex> g(sMu);
    needStill = sStillHave.count(row) == 0 || sStillShinyHave.count(row) == 0;
    needSmall = sSmallHave.count(row) == 0;
  }
  if (!needStill && !needSmall) return;
  int& wait = sFaceTry[row];
  if (wait > 0) { wait--; return; }
  wait = 180;
  if (needStill) {
    FaceJob j;
    j.row = row;
    std::lock_guard<std::mutex> g(sMu);
    sFaceJobs.push_back(j);
    sCv.notify_one();
  }
  if (needSmall) TryGameFace(row);
}

void PicturesOf(Member& m) {
  std::lock_guard<std::mutex> g(sMu);
  const std::string n = std::to_string(m.row);
  if (m.shiny && sStillShinyHave.count(m.row)) {
    m.still = FacesDir() + "/" + n + "_shiny.png";
    m.stillW = sStillShinyHave[m.row].first, m.stillH = sStillShinyHave[m.row].second;
  } else if (sStillHave.count(m.row)) {
    m.still = FacesDir() + "/" + n + ".png";
    m.stillW = sStillHave[m.row].first, m.stillH = sStillHave[m.row].second;
  }
  if (m.shiny && sSmallShinyHave.count(m.row)) m.small = FacesDir() + "/" + n + "_small_shiny.png";
  else if (sSmallHave.count(m.row)) m.small = FacesDir() + "/" + n + "_small.png";
  m.face = !m.still.empty() ? m.still : m.small;
}

void IdleOf(Member& m) {
  if (!sMovingOn.load()) { m.idle = Member::Idle{}; return; }
  auto& e = sIdleTry[m.shiny ? 1 : 0][m.row];
  if (e.first > 0) e.first--;
  else {
    e.first = 180;
    e.second = Member::Idle{};
    const std::string base = FacesDir() + "/" + std::to_string(m.row) + (m.shiny ? "_idle_shiny" : "_idle");
    std::error_code ec;
    const char* ext = fs::exists(sFolder / (base + ".png"), ec) ? ".png" : ".webp";
    if (fs::exists(sFolder / (base + ext), ec)) {
      std::ifstream f(sFolder / (base + ".txt"));
      int frames = 0, w = 0, h = 0;
      double fps = 0;
      if (f && (f >> frames >> fps >> w >> h) && frames > 0 && frames <= 600 && fps > 0 && fps <= 60 && w > 0 && h > 0 && w <= 4096 && h <= 4096) {
        e.second.src = base + ext, e.second.frames = frames, e.second.fps = fps, e.second.w = w, e.second.h = h;
      }
    }
  }
  m.idle = e.second;
}

bool ReadParty(std::vector<Member>& out, bool& battle, bool& any) {
  out.clear();
  battle = false;
  any = false;
  if (floordata == nullptr || GSfloorGetCurrent() == 0 || pokemon_data == nullptr || !xd::speedrun::PlaythroughChosen()) return true;
  void* party[6];
  for (int s = 0; s < 6; s++) party[s] = reinterpret_cast<void*>(heroGetStatus(nullptr, 3, static_cast<u16>(s)));
  void* copy[6] = {};
  void* copyFp[6] = {};
  bool onField[6] = {};
  if (fightIsFight() != 0) {
    void* trainer = fightFloorGetGcHeroFightTrainerPtr(nullptr);
    if (trainer != nullptr) {
      battle = true;
      void* fps[6] = {};
      for (uint16_t i = 0; i < 6; i++) fps[i] = fightTrainerGetValidFightPokemonPtr(trainer, i);
      const auto same = [](void* a, void* b) {
        const Pokemon* x = static_cast<const Pokemon*>(a);
        const Pokemon* y = static_cast<const Pokemon*>(b);
        return x != nullptr && y != nullptr && x->dataID == y->dataID && x->rnd == y->rnd && x->catchTrainerRnd == y->catchTrainerRnd;
      };
      for (int s = 0; s < 6; s++) {
        if (party[s] == nullptr) continue;
        for (int i = 0; i < 6 && copyFp[s] == nullptr; i++) {
          if (fps[i] == nullptr || !same(fightPokemon_GetMotoPokemonPtr(fps[i]), party[s])) continue;
          void* buff = fightPokemon_GetPokemonBuffPtr(fps[i]);
          if (buff == nullptr) continue;
          copy[s] = buff;
          copyFp[s] = fps[i];
        }
      }
      for (int s = 0; s < 6; s++) {
        if (copyFp[s] != nullptr || party[s] == nullptr || fps[s] == nullptr) continue;
        bool taken = false;
        for (int t = 0; t < 6; t++) taken = taken || copyFp[t] == fps[s];
        if (taken) continue;
        void* buff = fightPokemon_GetPokemonBuffPtr(fps[s]);
        if (buff == nullptr || pokemonBiosGetPokemonDataId(buff) != pokemonBiosGetPokemonDataId(party[s])) continue;
        copy[s] = buff;
        copyFp[s] = fps[s];
      }
      for (int s = 0; s < 6; s++) {
        if (copyFp[s] != nullptr && fightTrainerGetFightPokemonPtrToFightOutPokemonPtr(trainer, copyFp[s]) != nullptr) onField[s] = true;
      }
    }
  }
  for (int s = 0; s < 6; s++) {
    void* rec = party[s];
    if (rec == nullptr || !(pokemonCheckValid(rec) & 0xFF)) continue;
    const uint16_t row = pokemonBiosGetPokemonDataId(rec);
    if (row == 0) continue;
    void* live = copy[s] != nullptr ? copy[s] : rec;
    Member m;
    m.slot = s + 1;
    m.row = row;
    SpeciesInfo(row, m.national, m.name);
    m.nickname = Utf8Of(reinterpret_cast<const uint16_t*>(pokemonBiosGetNicknamePtr(rec)));
    m.level = pokemonBiosGetLevel(live);
    m.hp = static_cast<int>(pokemon_GetHp(static_cast<Pokemon*>(live)));
    m.maxHp = static_cast<int>(pokemon_GetMaxHp(static_cast<Pokemon*>(live)));
    m.shiny = (pokemonCheckRare(static_cast<Pokemon*>(rec)) & 0xFF) != 0;
    if (row == 201) m.letter = PortXD_UnownLetterOf(pokemonBiosGetRnd(rec));
    m.egg = pokemonBiosGetTamagoFlag(rec) != 0;
    const uint16_t item = pokemonBiosGetItemDataId(rec);
    if (item != 0) {
      if (void* p = itemDataBiosGetPtr(item)) m.item = Utf8Of(GSmsgGetGSchar(itemDataBiosGetName(p)));
    }
    if (pokemonIsDarkPokemon(rec) != 0) {
      m.shadow = true;
      const f32 dp = pokemonGetDp(rec);
      m.heart = dp > 0 ? static_cast<int>(dp) : 0;
      m.heartMax = static_cast<int>(darkPokemonBiosGetDarkPoint(pokemonBiosGetDarkpokemonDataId(rec)));
    }
    if (!m.egg) {
      const int sex = menuSubGetPokemonSexForDisp(rec);
      m.gender = sex == 0 ? "male" : sex == 1 ? "female" : "none";
      m.exp = static_cast<long>(pokemon_GetExp(static_cast<Pokemon*>(rec)));
      if (m.level > 0 && m.level < 100) {
        m.expStart = static_cast<long>(pokemonGetLevelToExp(rec, static_cast<uint8_t>(m.level)));
        m.expNext = static_cast<long>(pokemonGetLevelToExp(rec, static_cast<uint8_t>(m.level + 1)));
      }
    }
    m.status = m.hp <= 0 && !m.egg ? "fainted" : StatusOf(pokemonGetJoutaiDataId(live));
    if (!m.egg && CompanionOn()) {
      for (u32 k = 0; k < 4; k++) {
        const u16 id = pokemonBiosGetPokemonWazaDataId(live, k);
        if (id == 0) continue;
        void* w = wazaDataBiosGetPtr(id);
        if (w == nullptr) continue;
        Member::MoveSlot mv;
        mv.name = Utf8Of(GSmsgGetGSchar(wazaDataBiosGetName(w)));
        mv.type = xd::pokedex::MoveInfoOf(id).typeName;
        const int base = static_cast<const uint8_t*>(w)[1]; // WazaData::pp
        mv.maxPp = base + base * pokemonBiosGetPokemonWazaPpCount(rec, k) / 5;
        mv.pp = pokemonBiosGetPokemonWazaPp(live, k);
        mv.cat = PortXD_MoveCategory(id);
        m.moves.push_back(std::move(mv));
      }
      if (const engine::pokedex::Species* sp = xd::pokedex::Find(row)) {
        for (const std::string& t : sp->typeNames)
          if (!t.empty() && (m.types.empty() || m.types[0] != t)) m.types.push_back(t);
      }
      const xd::save::Pokemon parsed = xd::save::ParsePokemon(static_cast<const uint8_t*>(rec), xd::save::ByteOrder::PC);
      if (const void* n = pokemonSeikakuDataBiosGetPtr(parsed.Nature())) {
        u32 msg = 0;
        std::memcpy(&msg, static_cast<const uint8_t*>(n) + 0x14, 4); // PokemonSeikakuDataBios::name
        if (msg != 0) m.nature = Utf8Of(GSmsgGetGSchar(msg));
      }
      /* stats page: IVs, EVs, ability and which stats the nature moves (natures run Atk Def Spe SpA SpD in 5 x 5 order) */
      if (!parsed.IsEmpty()) {
        static const int kNatStat[5] = {1, 2, 5, 3, 4};
        const int nat = parsed.Nature(), up = nat / 5, down = nat % 5;
        if (up != down) m.natUp = kNatStat[up], m.natDown = kNatStat[down];
        for (int k = 0; k < 6; k++) m.ivs[k] = parsed.ivs[k], m.evs[k] = parsed.evs[k], m.stats[k] = parsed.stats[k];
        m.haveStats = true;
        m.hiddenAbility = parsed.HiddenAbility();
        if (const engine::pokedex::Species* sp = xd::pokedex::Find(row)) {
          const std::string& a = sp->abilities[parsed.SecondAbility() && !sp->abilities[1].empty() ? 1 : 0];
          m.ability = a;
        }
      }
    }
    m.onField = onField[s] && m.hp > 0;
    out.push_back(std::move(m));
  }
  any = !out.empty();
  return true;
}

/* Unown around Orre for the LETTERS tab: on, the caught mask (bit per spot) and each spot's letter and place (the game's own
   place name of its room, the same name where.js gives, so the page can tell "somewhere in this area") */
std::string UnownText() {
  if (!PortXD_UnownOn()) return ",\"unown\":null";
  if (floordata == nullptr) return ",\"unown\":{\"on\":1,\"mask\":" + std::to_string(PortXD_UnownCaughtMask()) + ",\"spots\":[]}";
  static std::string spots;
  if (spots.empty()) {
    std::string t;
    bool named = true;
    int room = 0, ent = 0;
    char c = 0;
    for (int i = 0; PortXD_UnownSpot(i, &room, &ent, &c); i++) {
      const u32 key = floorGetPlaceName(static_cast<uint32_t>(room));
      const std::string place = key != 0 ? Utf8Of(GSmsgGetGSchar(key)) : std::string();
      named = named && !place.empty();
      t += std::string(i ? "," : "") + "[\"" + c + "\"," + JsonString(place) + "]";
    }
    if (!named) return ",\"unown\":{\"on\":1,\"mask\":" + std::to_string(PortXD_UnownCaughtMask()) + ",\"spots\":[" + t + "]}";
    spots = t;
  }
  return ",\"unown\":{\"on\":1,\"mask\":" + std::to_string(PortXD_UnownCaughtMask()) + ",\"spots\":[" + spots + "]}";
}

std::string BuildText(const std::vector<Member>& party, bool battle) {
  std::string t = "\"party\":[";
  for (size_t i = 0; i < party.size(); i++) {
    const Member& m = party[i];
    if (i) t += ",";
    t += "{\"slot\":" + std::to_string(m.slot);
    t += ",\"species_id\":" + std::to_string(m.row);
    t += ",\"national\":" + std::to_string(m.national);
    t += ",\"name\":" + JsonString(m.name);
    t += ",\"nickname\":" + JsonString(m.nickname);
    t += ",\"level\":" + std::to_string(m.level);
    t += ",\"hp\":" + std::to_string(m.hp);
    t += ",\"max_hp\":" + std::to_string(m.maxHp);
    t += ",\"status\":" + JsonString(m.status);
    t += std::string(",\"shiny\":") + (m.shiny ? "true" : "false");
    t += std::string(",\"shadow\":") + (m.shadow ? "true" : "false");
    t += ",\"heart\":" + std::to_string(m.heart);
    t += ",\"heart_max\":" + std::to_string(m.heartMax);
    t += std::string(",\"egg\":") + (m.egg ? "true" : "false");
    if (m.letter >= 0) t += ",\"letter\":" + std::to_string(m.letter);
    t += ",\"item\":" + JsonString(m.item);
    if (!m.moves.empty() || !m.types.empty()) {
      t += ",\"types\":[";
      for (size_t k = 0; k < m.types.size(); k++) t += (k ? "," : "") + JsonString(m.types[k]);
      t += "],\"nature\":" + JsonString(m.nature) + ",\"moves\":[";
      for (size_t k = 0; k < m.moves.size(); k++)
        t += std::string(k ? "," : "") + "{\"name\":" + JsonString(m.moves[k].name) + ",\"type\":" + JsonString(m.moves[k].type) +
             ",\"pp\":" + std::to_string(m.moves[k].pp) + ",\"max_pp\":" + std::to_string(m.moves[k].maxPp) + ",\"cat\":" + std::to_string(m.moves[k].cat) + "}";
      t += "]";
      t += ",\"ability\":" + JsonString(m.ability) + std::string(",\"hidden_ability\":") + (m.hiddenAbility ? "true" : "false");
      if (m.haveStats) {
        const auto arr = [&](const int* v) {
          std::string a = "[";
          for (int k = 0; k < 6; k++) a += (k ? "," : "") + std::to_string(v[k]);
          return a + "]";
        };
        t += ",\"ivs\":" + arr(m.ivs) + ",\"evs\":" + arr(m.evs) + ",\"stats\":" + arr(m.stats) + ",\"nat_up\":" + std::to_string(m.natUp) +
             ",\"nat_down\":" + std::to_string(m.natDown);
      }
    }
    t += std::string(",\"on_field\":") + (m.onField ? "true" : "false");
    t += ",\"face\":" + JsonString(m.face);
    t += ",\"gender\":" + JsonString(m.gender);
    t += ",\"exp\":" + std::to_string(m.exp);
    t += ",\"exp_level_start\":" + std::to_string(m.expStart);
    t += ",\"exp_next\":" + std::to_string(m.expNext);
    t += ",\"still\":" + JsonString(m.still);
    t += ",\"still_w\":" + std::to_string(m.stillW);
    t += ",\"still_h\":" + std::to_string(m.stillH);
    t += ",\"small\":" + JsonString(m.small);
    if (m.idle.frames > 0) {
      char fps[32];
      std::snprintf(fps, sizeof fps, "%g", m.idle.fps);
      t += ",\"idle\":{\"src\":" + JsonString(m.idle.src) + ",\"frames\":" + std::to_string(m.idle.frames) + ",\"fps\":" + fps + ",\"w\":" + std::to_string(m.idle.w) + ",\"h\":" + std::to_string(m.idle.h) + "}";
    } else {
      t += ",\"idle\":null";
    }
    t += "}";
  }
  t += "],\"in_battle\":";
  t += battle ? "true" : "false";
  t += std::string(",\"ed\":\"") + (PortXD_IsXG() ? "xg" : "xd") + "\"";
  t += UnownText();
  return t;
}

void Push(const std::string& text) {
  const std::string body = "{\"version\":" + std::to_string(kVersion) + ",\"game\":\"xd\",\"seq\":" + std::to_string(++sSeq) + "," + text + "}";
  if (sLog) std::fprintf(stderr, "[stream overlay] frame %u json %s\n", static_cast<unsigned>(PortVI_GetFlipCount()), body.c_str());
  WriteJob j;
  j.json = body + "\n";
  j.js = "window.XDParty(" + body + ");\n";
  std::lock_guard<std::mutex> g(sMu);
  sJobs.push_back(std::move(j));
  sCv.notify_one();
}

std::string LookSetting() {
  const es::Registry& reg = es::Global();
  const size_t i = reg.Find("system.stream_overlay_look");
  if (i == es::kNoSetting) return "belt";
  const std::string t = reg.ValueText(i);
  for (const char* l : kLooks)
    if (t == l) return t;
  return "belt";
}

void SyncMoving() {
  const char* mv = std::getenv("XD_STREAM_OVERLAY_MOVING");
  bool on = mv == nullptr || mv[0] != '0';
  if (on) {
    const es::Registry& reg = es::Global();
    const size_t i = reg.Find("system.stream_overlay_moving");
    if (i != es::kNoSetting) on = reg.ValueOf(i).i != 0;
  }
  if (on == sMovingOn.load() && (!on || sHelperThread.joinable())) return;
  sMovingOn = on;
  if (on) {
    if (!sHelperThread.joinable()) sHelperThread = std::thread(HelperMain);
  } else {
    std::lock_guard<std::mutex> g(sMu);
    sStripQueue.clear();
  }
  if (sLog) std::fprintf(stderr, "[stream overlay] moving pictures: %s\n", on ? "on" : "off");
}

void Start() {
  sFolder = xd::SettingsFolder() / "stream_overlay";
  if (const char* own = std::getenv("XD_STREAM_OVERLAY_DIR"); own != nullptr && own[0] != 0 && Explicit()) sFolder = fs::path(own);
  std::error_code ec;
  fs::create_directories(sFolder / FacesDir(), ec);
#ifndef _WIN32
  if (CompanionOn()) setenv("XD_COMPANION_DIR", sFolder.string().c_str(), 1); // the app's Java side opens the companion from here
#endif
  sLook = LookSetting();
  SyncPages();
  WriteReadme();
  {
    std::lock_guard<std::mutex> g(sMu);
    sQuit = false;
    for (const auto& e : fs::directory_iterator(sFolder / FacesDir(), ec)) {
      const std::string n = e.path().stem().string();
      if (n.empty() || e.path().extension() != ".png") continue;
      const int row = std::atoi(n.c_str());
      if (row <= 0 || row > 65535) continue;
      const bool shiny = n.size() > 6 && n.compare(n.size() - 6, 6, "_shiny") == 0;
      const bool small = n.find("_small") != std::string::npos;
      if (n == std::to_string(row) + "_sil") {
        sSilHave.insert(static_cast<uint16_t>(row));
      } else if (small) {
        (shiny ? sSmallShinyHave : sSmallHave).insert(static_cast<uint16_t>(row));
      } else if (n == std::to_string(row) || n == std::to_string(row) + "_shiny") {
        int w = 0, h = 0;
        if (PngSize(e.path(), w, h)) (shiny ? sStillShinyHave : sStillHave)[static_cast<uint16_t>(row)] = {w, h};
      }
    }
  }
  sThread = std::thread(ThreadMain);
  {
    sHelperStop = false;
    SyncMoving();
  }
  sStarted = true;
  sLastText.clear();
  sDirty = false;
  const char* l = std::getenv("XD_STREAM_OVERLAY_LOG");
  sLog = l != nullptr && l[0] == '1';
  std::fprintf(stderr, "[stream overlay] on: writing %s\n", sFolder.string().c_str());
  if (!sAtExit) {
    sAtExit = true;
    std::atexit([] { Shutdown(); });
  }
}

}

void Shutdown() {
  if (!sStarted) return;
  sStarted = false;
  sActive = false;
  Push("\"party\":[],\"in_battle\":false");
  {
    std::lock_guard<std::mutex> g(sMu);
    sQuit = true;
    sCv.notify_one();
  }
  sHelperStop = true;
  if (sHelperThread.joinable()) sHelperThread.join();
  if (sThread.joinable()) sThread.join();
  assets::Join();
  if (sFrames > 0) {
    std::fprintf(stderr, "[stream overlay] %lld frames, %.2f us each on average, longest %.1f us; %lld writes\n", static_cast<long long>(sFrames),
                 static_cast<double>(sTotalNs) / sFrames / 1000.0, static_cast<double>(sMaxNs) / 1000.0, static_cast<long long>(sWrites));
  }
}

/* ---- dual-screen companion: the Strategy Memo and the Pokédex for the bottom screen ----
   dex.js    every species (names, types, abilities, base stats, evolutions, level-up moves, where found), written once
   memo.js   the player's Strategy Memo (seen in met order, caught), rewritten when it changes
   faces/    every species' face from the player's disc (<row>_small.png), a few per frame
   status.js counters, so the companion can show what works on this device */
namespace in {
std::string JNum(int v) { return std::to_string(v); }
int sDexCount = 0;
void CompanionStatus(int tick, bool dexDone, int nextFace);

/* 3D models (render_icon.cpp, live mode), the room you are in, and which models are ready */
std::set<int> sModelRows;
int sOrreWrites = 0;
std::vector<float> sMapXYZ;
std::vector<int> sMapIds;
bool sLite = false; // companion setting "lighter companion": no premade models, faces made more slowly

/* GBA slot guests, rumors, Mystery Gifts and achievement rewards: stream_overlay_rewards.cpp */
/* ---- XD's own PC-box icons (0.5.0), read from the player's disc: poke_dance.fsys, one file per picture (normal and shiny,
   cgData.pokebodyId), a 64 x 192 texture of three 64 x 64 frames. Written as faces/<row>_icon.png and <row>_icon_shiny.png
   for the companion's party, Strategy Memo and Mystery Gift screens. Nothing of the game in the app. */
IconState sIcons;
bool BoxIconFile(u32 bodyId, std::vector<uint8_t>& rgba, int& w, int& h) {
  IconState& st = sIcons;
  for (int pass = 0; pass < 3; pass++) {
    for (uint32_t i = 0; i < st.fsys.count; i++) {
      FsysEntry e;
      if (!Fsys_Entry(&st.fsys, i, &e)) continue;
      const bool match = pass == 0 ? e.id == bodyId : pass == 1 ? e.id == (bodyId >> 16) : (e.id & 0xFFFF) == (bodyId & 0xFFFF);
      if (!match) continue;
      uint32_t size = 0;
      uint8_t* data = Fsys_Extract(&st.fsys, i, &size);
      if (data == nullptr) continue;
      bool ok = size > 0xA0 + 0x80 && xd::kit2::DecodeTexture(data + 0xA0, size - 0xA0, rgba, w, h); // the texture sits at 0xA0 in each file
      if (!ok || w <= 0 || h != 3 * w) ok = xd::kit2::DecodeTexture(data, size, rgba, w, h) && w > 0 && h == 3 * w;
      std::free(data);
      if (ok) return true;
    }
  }
  return false;
}
void IconsTick() {
  IconState& st = sIcons;
  if (st.state >= 2 || pokemon_data == nullptr || pokemon_data_number == nullptr || *pokemon_data_number < 2) return;
  if (st.state == 0) {
    st.bytes = xd::kit2::DiscFile("poke_dance.fsys");
    st.state = !st.bytes.empty() && Fsys_Open(st.bytes.data(), st.bytes.size(), &st.fsys) ? 1 : 2;
    st.note = st.state == 1 ? "poke_dance.fsys: " + std::to_string(st.fsys.count) + " files" : "poke_dance.fsys could not be read";
    std::fprintf(stderr, "[companion] box icons: %s\n", st.note.c_str());
    if (st.state != 1) return;
    std::error_code ec;
    fs::create_directories(sFolder / FacesDir(), ec);
  }
  for (int n = 0; n < 3 && st.next < *pokemon_data_number && st.next < 0x2000; n++, st.next++) {
    const u16 row = st.next;
    for (int k = 0; k < 2; k++) {
      const u32 bodyId = pokemon_data[row].cgData[k].pokebodyId;
      if (bodyId == 0) continue;
      const fs::path to = sFolder / FacesDir() / (std::to_string(row) + (k ? "_icon_shiny.png" : "_icon.png"));
      std::error_code ec;
      if (fs::exists(to, ec)) {
        st.have++;
        continue;
      }
      std::vector<uint8_t> rgba;
      int w = 0, h = 0;
      if (BoxIconFile(bodyId, rgba, w, h) && engine::hdtex::WritePngRgba(to, static_cast<uint32_t>(w), static_cast<uint32_t>(h), rgba.data())) {
        st.made++;
      } else if (++st.failed == 1) {
        char b[64];
        std::snprintf(b, sizeof b, "; first miss: row %u picture %08x", static_cast<unsigned>(row), static_cast<unsigned>(bodyId));
        st.note += b;
      }
    }
  }
  if (st.next >= *pokemon_data_number || st.next >= 0x2000) {
    st.state = 3;
    std::fprintf(stderr, "[companion] box icons: %d made, %d already there, %d not found (%s)\n", st.made, st.have, st.failed, st.note.c_str());
  }
}
/* the test kit and the room maps: stream_overlay_kit.cpp */
/* minigames (the Day Care, fishing, the wild Pokemon list, Orre Walker, contests): stream_overlay_minigames.cpp */
/* fast travel, PURIFY NOW and the POKé SPOTS page: stream_overlay_travel.cpp */
extern "C" int PortXD_TradeOpen(void) {
  static int open = 0;  // once open, open for this run (a save loaded later is checked again on the next start)
  if (!open && GateonVisited()) open = 1;
  return open;
}
/* 0.5.9 (logs): where the time goes. Each companion step is timed; a frame where they take 25 ms or more together is logged
   with the slow ones, and so is a gap of 150 ms or more between two frames (the game itself stalling, e.g. loading a
   battle), with what was going on. For the stall at the start of a battle (Dec 8 2026 report). At most one line a second. */
struct StepClock {
  using C = std::chrono::steady_clock;
  std::string slow;
  double total = 0;
  void Time(const char* name, const C::time_point& t0) {
    const double ms = std::chrono::duration<double, std::milli>(C::now() - t0).count();
    total += ms;
    if (ms >= 5) {
      char b[64];
      std::snprintf(b, sizeof b, "%s %.0f ms, ", name, ms);
      slow += b;
    }
  }
};
/* 0.5.9 (OPTIMIZATION_ROADMAP stage 2): feeds.js, each feed file's change stamp (time and size), so the page reloads
   only what changed instead of every file every few seconds. Checked 4 times a second; written only when a stamp moved.
   The list matches the page's feeds (companion/src/95_rail_feeds_boot.js), whoever writes them (this code or the app).
   0.5.9.1: also from the contest's page, which holds the game (and this tick) while it runs: without it the page saw
   contest.js change only when its once-a-minute reload came round, so a contest seemed to freeze the game on opening. */
void FeedStamps() {
  if (sFolder.empty()) return;
  static const char* const kFeeds[] = {"party.js", "battle.js", "rom.js", "datause.js", "datafile.js", "dex.js", "memo.js",
                                       "status.js", "models.js", "where.js", "orre.js", "orre_map.js", "items.js", "gba.js",
                                       "purify.js", "story.js", "premake.js", "slot.js", "daycare.js", "fish.js", "wild.js",
                                       "gbaart.js", "steppal.js", "contest.js", "travel.js", "spots.js", "rewards.js", "kit.js",
                                       "survey.js", "maps.js", "opts.js"};
  static std::string lastStamps;
  std::string t = "window.XDFeeds&&XDFeeds({";
  bool first = true;
  for (const char* name : kFeeds) {
    std::error_code ec;
    const fs::path file = sFolder / name;
    const auto when = fs::last_write_time(file, ec);
    if (ec) continue;
    const auto size = fs::file_size(file, ec);
    if (ec) continue;
    t += std::string(first ? "" : ",") + "\"" + name + "\":\"" +
         std::to_string(static_cast<long long>(when.time_since_epoch().count())) + "-" + std::to_string(size) + "\"";
    first = false;
  }
  t += "})";
  if (t != lastStamps && WriteWhole(sFolder / "feeds.js", t)) lastStamps = t;
}
#define XD_TIMED(clock, name, call)            \
  do {                                         \
    const auto t0__ = StepClock::C::now();      \
    call;                                      \
    (clock).Time(name, t0__);                  \
  } while (0)
void CompanionLive(int tick) {
  static StepClock::C::time_point last = StepClock::C::now(), lastLog{};
  static StepClock clk;  // the frame before's, logged here (a step can return early)
  const auto start = StepClock::C::now();
  const double gap = std::chrono::duration<double, std::milli>(start - last).count();
  last = start;
  if ((clk.total >= 25 || gap >= 150) && start - lastLog > std::chrono::seconds(1)) {
    lastLog = start;
    std::fprintf(stderr, "[frame time] %s%.0f ms since the frame before, its companion steps %.0f ms%s%s (%s, room 0x%X)\n",
                 gap >= 150 ? "stall: " : "", gap, clk.total, clk.slow.empty() ? "" : ": ",
                 clk.slow.empty() ? "" : clk.slow.substr(0, clk.slow.size() - 2).c_str(),
                 fightIsFight() != 0 ? "in a battle now" : sQuietWhy.empty() ? "quiet" : sQuietWhy.c_str(),
                 floordata != nullptr ? static_cast<unsigned>(GSfloorGetCurrent()) : 0u);
  }
  clk.slow.clear(), clk.total = 0;
  /* 0.5.9 (logs): frame pacing once a minute, for comparing builds and devices (OPTIMIZATION_ROADMAP stage 1): the
     frames shown, the average and the slowest 1% of frame times (as a frame rate: the "1% low"), and how many frames
     missed a refresh (over 20 ms), missed two (over 33 ms) or were a freeze (over 100 ms) */
  {
    static std::vector<float> times;
    static StepClock::C::time_point since = start;
    if (gap > 0 && gap < 60000) times.push_back(static_cast<float>(gap));
    if (start - since >= std::chrono::seconds(60) && !times.empty()) {
      const double secs = std::chrono::duration<double>(start - since).count();
      double sum = 0;
      int over20 = 0, over33 = 0, over100 = 0;
      for (const float t : times) sum += t, over20 += t > 20.f, over33 += t > 33.4f, over100 += t > 100.f;
      std::vector<float> sorted = times;
      const size_t k = sorted.size() - 1 - sorted.size() / 100;  // the frame time the slowest 1% are at or above
      std::nth_element(sorted.begin(), sorted.begin() + static_cast<std::ptrdiff_t>(k), sorted.end());
      const float p99 = sorted[k];
      std::fprintf(stderr, "[frame pacing] %.0f s: %zu frames (%.1f/s), average %.2f ms, slowest 1%% %.1f ms (1%% low %.1f fps), "
                           "over 20 ms: %d, over 33 ms: %d, over 100 ms: %d\n",
                   secs, times.size(), times.size() / secs, sum / times.size(), static_cast<double>(p99),
                   p99 > 0 ? 1000.0 / p99 : 0.0, over20, over33, over100);
      /* 0.5.9.1: the same frames in pairs. With in-between pictures (60 a second from the game's 30) a picture of the game and
         an in-between one follow each other and the gaps alternate, long and short; a pair is one picture of the game (about
         33 ms). Even pairs with uneven halves = the picture is steady; uneven pairs = it really stutters. Odd and even
         halves are averaged apart to show which is the long one. */
      if (times.size() >= 4) {
        std::vector<float> pairs;
        double half[2] = {0, 0};
        for (size_t i = 0; i + 1 < times.size(); i += 2) pairs.push_back(times[i] + times[i + 1]), half[0] += times[i], half[1] += times[i + 1];
        double psum = 0;
        int pover40 = 0, pover50 = 0;
        for (const float p : pairs) psum += p, pover40 += p > 40.f, pover50 += p > 50.f;
        const size_t pk = pairs.size() - 1 - pairs.size() / 100;
        std::nth_element(pairs.begin(), pairs.begin() + static_cast<std::ptrdiff_t>(pk), pairs.end());
        std::fprintf(stderr, "[frame pacing] in pairs: %zu, average %.2f ms, slowest 1%% %.1f ms, over 40 ms: %d, over 50 ms: %d; halves %.2f / %.2f ms\n",
                     pairs.size(), psum / pairs.size(), static_cast<double>(pairs[pk]), pover40, pover50, half[0] / pairs.size(), half[1] / pairs.size());
      }
      times.clear(), since = start;
    }
  }
  if (tick % 15 == 0) FeedStamps();
  const int floor = floordata != nullptr ? static_cast<int>(GSfloorGetCurrent()) : 0;
  static int lastFloor = -1, sameSince = 0;
  if (floor != lastFloor) lastFloor = floor, sameSince = tick;
  const bool battle = fightIsFight() != 0;
  static bool mapOpen = false;
  if (tick % 30 == 5) mapOpen = GSresGetResourceAllGroup(0x18531000) != nullptr;
  /* 0.5.9: a save must be playing (a Pokemon in the party): the title and the intro (rooms like 0x39A) are not quiet, or the
     companion's pictures were drawn into the intro's busy drawing list and the game stopped (Dec 3 2026) */
  static bool playing = false;
  if (tick % 60 == 3) {
    std::vector<Member> party;
    bool b = false, any = false;
    ReadParty(party, b, any);
    playing = !party.empty();
  }
  const bool quiet = floor != 0 && playing && !battle && !mapOpen && tick - sameSince > 150;
  /* 0.5.9 (logs): why the companion's field actions (rewards, gifts, test kit) are waiting, when they are */
  sQuietWhy = quiet ? "" : floor == 0 ? "no room loaded" : !playing ? "no Pokemon in the party read yet" : battle ? "in a battle" : mapOpen ? "the world map is loaded" : "the room changed under 5 s ago";
  std::string want;
  static std::string lastWant;
  if (tick % 60 == 0) {
    std::vector<Member> party;
    bool b = false, any = false;
    ReadParty(party, b, any);
    for (const Member& m : party)
      if (!m.egg) want += (want.empty() ? "" : ",") + std::to_string(m.row);
    std::ifstream f(sFolder / "companion_want.txt");
    std::string line;
    if (f && std::getline(f, line)) {
      std::string clean;
      for (char c : line)
        if ((c >= '0' && c <= '9') || c == ',' || c == 'i' || c == 's') clean += c;
      if (!clean.empty()) want += (want.empty() ? "" : ",") + clean;
    }
  }
  const bool changed = !want.empty() && want != lastWant;
  if (changed) {
    lastWant = want;
    for (size_t start = 0;;) {
      const size_t comma = want.find(',', start);
      const std::string tok = want.substr(start, comma == std::string::npos ? std::string::npos : comma - start);
      const int row = std::atoi(tok.c_str() + (!tok.empty() && (tok[0] == 'i' || tok[0] == 's') ? 1 : 0));
      if (row > 0) sModelRows.insert(row);
      if (comma == std::string::npos) break;
      start = comma + 1;
    }
  }
  XD_TIMED(clk, "gen 3 trade", PortXD_CompanionGba(sFolder.string().c_str(), tick, quiet ? 1 : 0)); // Gen 3 trade (companion_gba.cpp)
  static bool redoOnce = false; // 0.3.1: Mew's models were made with a black face; made again with the face fixed
  if (!redoOnce) {
    redoOnce = true;
    std::error_code ec;
    if (!fs::exists(sFolder / FacesDir() / ".remade1", ec)) {
      for (const char* kind : {"still", "idle", "spin"}) fs::remove(sFolder / FacesDir() / (std::string("151_") + kind + ".txt"), ec);
      WriteWhole(sFolder / FacesDir() / ".remade1", "Mew\n");
    }
  }
  XD_TIMED(clk, "battle page", PortXD_CompanionBattle(sFolder.string().c_str(), tick)); // battle page (companion_battle.cpp)
  XD_TIMED(clk, "test kit", KitTick(tick, quiet));     // the test kit (developer menu on only): before the rewards, which it can ask to run now
  XD_TIMED(clk, "rewards", RewardsTick(tick, quiet)); // rumors, Mystery Gifts and item rewards (rewards.js, companion_gift.txt, companion_claim.txt)
  XD_TIMED(clk, "box icons", IconsTick());              // the box icons from the disc, a few per frame until all are written
  XD_TIMED(clk, "gba slot", SlotTick(tick));
  XD_TIMED(clk, "day care", DayCareTick(tick, quiet)); // the Day Care (day_care.cpp, daycare.js, companion_daycare.txt)
  XD_TIMED(clk, "fishing", FishTick(tick, quiet));
  XD_TIMED(clk, "wild list", WildTick(tick));           // 0.5.9: the wild grass and overworld Pokemon for the Dex's WHERE tab (wild.js)    // 0.5.9: fishing, the companion's MINIGAMES tab (companion_fish.txt, fish.js)
  XD_TIMED(clk, "orre walker", StepPalTick(tick, quiet)); // 0.6.0: Orre Walker (companion_steppal.txt, steppal.js)
  XD_TIMED(clk, "contests", ContestTick(tick, quiet)); // 0.6.0: contests (companion_contest.txt, contest.js; the game pauses while one runs)
  XD_TIMED(clk, "travel", ActTick(tick, quiet));     // 0.5.9: fast travel and PURIFY NOW (companion_act.txt, travel.js)
  XD_TIMED(clk, "poke spots", SpotsTick(tick));          // 0.5.9: the POKé SPOTS page (spots.js)
  XD_TIMED(clk, "room map", RoomMapTick(tick, quiet)); // the room map (rooms/<id>.js, here.js)
  /* Companion setting "make every Pokemon's 3D model": a still pose for each species, one at a time while quiet */
  static bool premake = false;
  static std::vector<uint16_t> preRows;
  static size_t preAt = 0;
  static int preSince = 0, preDone = 0;
  static uint16_t preWaiting = 0;
  std::string preWant;
  if (tick % 300 == 120) {
    std::ifstream f(sFolder / "companion_settings.txt");
    std::string line;
    premake = false, sLite = false;
    bool noLock = false, odds512 = false;
    while (f && std::getline(f, line)) {
      if (line.rfind("premake=1", 0) == 0) premake = true;
      if (line.rfind("lite=1", 0) == 0) sLite = true;
      if (line.rfind("shinylock=0", 0) == 0) noLock = true;  // 0.5.9: ENHANCED ▸ No shiny lock
      if (line.rfind("shiny512=1", 0) == 0) odds512 = true;  // 0.5.9: ENHANCED ▸ Shiny odds 1 in 512
    }
    PortXD_ShinyCompanion(noLock ? 1 : 0, odds512 ? 512 : 8192);
  }
  if (preRows.empty() && pokemon_data != nullptr && pokemon_data_number != nullptr && floor != 0 && tick % 300 == 150) {
    for (uint16_t r = 1; r < *pokemon_data_number && r < 0x2000; r++) {
      if (pokemon_data[r].numPokemon == 0) continue;
      int nat = 0;
      std::string nm;
      SpeciesInfo(r, nat, nm);
      if (nat >= 1 && nat <= 386 && !nm.empty()) preRows.push_back(r);
    }
    if (preRows.size() < 100) preRows.clear(); // the names were not there yet: again later
  }
  const auto haveStill = [&](uint16_t r) {
    std::error_code ec2;
    return fs::exists(sFolder / FacesDir() / (std::to_string(r) + "_still.txt"), ec2) || fs::exists(sFolder / FacesDir() / (std::to_string(r) + "_idle.txt"), ec2);
  };
  if (!preRows.empty() && tick % 600 == 300) {
    preDone = 0;
    for (uint16_t r : preRows) preDone += haveStill(r) ? 1 : 0;
    const std::string t = "window.XDPremake&&XDPremake({\"done\":" + std::to_string(preDone) + ",\"total\":" + std::to_string(preRows.size()) +
                          ",\"on\":" + (premake ? "1" : "0") + ",\"quiet\":" + (quiet ? "1" : "0") + "});\n";
    static std::string lastPre;
    if (t != lastPre && WriteWhole(sFolder / "premake.js", t)) lastPre = t;
  }
  if (premake && !sLite && quiet && !preRows.empty() && tick % 60 == 45) {
    const bool waiting = preWaiting != 0 && !haveStill(preWaiting) && tick - preSince < 2400;
    if (!waiting) {
      preWaiting = 0;
      for (size_t k = 0; k < preRows.size() && preWaiting == 0; k++) {
        const uint16_t r = preRows[(preAt + k) % preRows.size()];
        if (!haveStill(r)) preWaiting = r, preAt = (preAt + k + 1) % preRows.size();
      }
      if (preWaiting != 0) preWant = std::to_string(preWaiting), preSince = tick;
    }
  }
  const std::string faces = (sFolder / FacesDir()).string();
  PortXD_CompanionModels(faces.c_str(), changed ? want.c_str() : !preWant.empty() ? preWant.c_str() : nullptr, quiet ? 1 : 0, floor);
  if (tick % 120 == 30) {
    std::string t = "window.XDModels&&XDModels({";
    bool first = true;
    for (int row : sModelRows) {
      std::string one;
      for (const char* kind : {"still", "idle", "spin"}) {
        std::ifstream f(sFolder / FacesDir() / (std::to_string(row) + "_" + kind + ".txt"));
        int n = 0, w = 0, h = 0;
        double fps = 0;
        if (f && (f >> n >> fps >> w >> h) && n > 0 && w > 0 && h > 0) {
          int bx = 0, by = 0, bw = 0, bh = 0; // the first frame's outline (newer pictures only)
          if (!(f >> bx >> by >> bw >> bh) || bw <= 0 || bh <= 0) bx = 0, by = 0, bw = w, bh = h;
          char b[160];
          std::snprintf(b, sizeof b, "%s\"%s\":[%d,%g,%d,%d,%d,%d,%d,%d]", one.empty() ? "" : ",", kind, n, fps, w, h, bx, by, bw, bh);
          one += b;
        }
      }
      if (one.empty()) continue;
      t += (first ? "\"" : ",\"") + std::to_string(row) + "\":{" + one + "}";
      first = false;
    }
    t += "});\n";
    static std::string last;
    if (t != last && WriteWhole(sFolder / "models.js", t)) last = t;
  }
  static bool mapDone = false;
  /* The world map's tables only hold real data while the world map screen is loaded (its pointer model is a sign of
     that); otherwise they read as garbage. Write orre.js while it is open, again whenever it opens. */
  static bool mapWasOpen = false;
  static bool oldRemoved = false;
  if (!oldRemoved) { // an early build wrote it from the tables while they held garbage: only a file without our mark goes
    std::ifstream f(sFolder / "orre.js");
    char head[48] = {};
    if (f) f.read(head, sizeof head - 1);
    f.close();
    if (head[0] != 0 && std::strstr(head, "\"v\":2") == nullptr) {
      std::error_code ec;
      fs::remove(sFolder / "orre.js", ec);
    }
    oldRemoved = true;
  }
  if (mapOpen && !mapWasOpen) mapDone = false;
  mapWasOpen = mapOpen;
  if (mapOpen && !mapDone && tick % 30 == 10 && worldmapXD_data != nullptr && worldmapXD_data_number != nullptr && *worldmapXD_data_number > 0) {
    std::string t = "window.XDOrre&&XDOrre({\"v\":2,\"places\":[";
    sMapXYZ.clear(), sMapIds.clear();
    const int n = *worldmapXD_data_number;
    const int cams = worldmap_cameradata_number != nullptr ? static_cast<int>(*worldmap_cameradata_number) : 0;
    int named = 0;
    std::vector<TravelPlace> travel;
    for (int i = 0; i < n && i < 64; i++) {
      const CompanionWorldMapData& d = static_cast<const CompanionWorldMapData*>(worldmapXD_data)[i];
      if (d.floorID != 0 && d.floorID < 0x10000) travel.push_back(TravelPlace{d.floorID, d.flag, 0});
      const u32 placeKey0 = d.floorID != 0 && d.floorID < 0x10000 ? floorGetPlaceName(d.floorID) : 0;
      const std::string name = placeKey0 != 0 ? Utf8Of(GSmsgGetGSchar(placeKey0)) : std::string();
      named += name.empty() ? 0 : 1;
      char b[160];
      std::snprintf(b, sizeof b, "%s{\"i\":%d,\"floor\":%u,\"flag\":%u,\"sel\":%u,\"cam\":%d", i ? "," : "", i, static_cast<unsigned>(d.floorID),
                    static_cast<unsigned>(d.flag), static_cast<unsigned>(d.selectIndex), static_cast<int>(d.camera));
      t += b;
      t += ",\"name\":" + JsonString(name);
      t += ",\"place\":" + JsonString(name);
      /* where the place sits on the map: its icon model's position, as the world map screen itself reads it */
      if (void* icon = d.model != 0 ? GSresGetResourceAllGroup(d.model) : nullptr) {
        float v[3] = {0, 0, 0};
        GSmodelGetPosition(icon, v);
        std::snprintf(b, sizeof b, ",\"p\":[%.1f,%.1f,%.1f]", v[0], v[1], v[2]);
        t += b;
        sMapXYZ.insert(sMapXYZ.end(), {v[0], v[1], v[2]});
        sMapIds.push_back(i);
      }
      t += "}";
    }
    t += "],\"raw\":\"";
    { // the first two entries as bytes, and the camera table's first one: to check the layout against the decomp
      const auto* b = static_cast<const uint8_t*>(worldmapXD_data);
      char h[4];
      for (int k = 0; k < 0x48; k++) { std::snprintf(h, sizeof h, "%02x", b[k]); t += h; if (k % 4 == 3) t += ' '; }
      t += "|";
      if (worldmap_cameradata != nullptr) {
        const auto* c = static_cast<const uint8_t*>(worldmap_cameradata);
        for (int k = 0; k < 0x1C; k++) { std::snprintf(h, sizeof h, "%02x", c[k]); t += h; if (k % 4 == 3) t += ' '; }
      }
      char m[64];
      std::snprintf(m, sizeof m, "|n=%d cams=%d", n, cams);
      t += m;
    }
    t += "\"});\n";
    TravelRemember(travel);
    if (WriteWhole(sFolder / "orre.js", t)) mapDone = true;
    sOrreWrites += mapDone ? 1 : 0;
  }
  static bool captured = false;
  if (mapOpen && mapDone && !captured && sMapIds.size() >= 3)
    captured = PortXD_CompanionMapCapture(sFolder.string().c_str(), sMapXYZ.data(), sMapIds.data(), static_cast<int>(sMapIds.size())) != 0;
  /* Purification: the Purify Chamber's nine sets and the Shadow Pokemon still in the PC boxes */
  if (tick % 120 == 90 && floor != 0 && !battle) {
    auto mon = [](void* rec, std::string& out) {
      if (rec == nullptr || !(pokemonCheckValid(rec) & 0xFF)) return false;
      const uint16_t row = pokemonBiosGetPokemonDataId(rec);
      if (row == 0) return false;
      int nat = 0;
      std::string name;
      SpeciesInfo(row, nat, name);
      const std::string nick = Utf8Of(reinterpret_cast<const uint16_t*>(pokemonBiosGetNicknamePtr(rec)));
      out = "{\"row\":" + JNum(row) + ",\"name\":" + JsonString(nick.empty() ? name : nick) + ",\"lv\":" + JNum(pokemonBiosGetLevel(rec));
      if (pokemonIsDarkPokemon(rec) != 0) {
        const f32 dp = pokemonGetDp(rec);
        out += ",\"shadow\":1,\"heart\":" + JNum(dp > 0 ? static_cast<int>(dp) : 0);
        out += ",\"heart_max\":" + JNum(static_cast<int>(darkPokemonBiosGetDarkPoint(pokemonBiosGetDarkpokemonDataId(rec)))); /* the page shows bars, not raw points */
      }
      out += "}";
      return true;
    };
    std::string t = "window.XDPurify&&XDPurify({\"stages\":[";
    if (CReliveHall* hall = CReliveHall::getPointer()) {
      for (int i = 0; i < 9; i++) {
        CReliveStage* st = hall->getStage(i);
        t += i ? ",{" : "{";
        std::string v;
        if (st != nullptr && mon(st->getVisitorPointer(), v)) t += "\"shadow\":" + v + ",";
        t += "\"normal\":[";
        bool f = true;
        for (int k = 0; st != nullptr && k < 4; k++) {
          std::string d;
          if (mon(st->getDancerPointer(k), d)) t += std::string(f ? "" : ",") + d, f = false;
        }
        t += "],\"tempo\":" + JNum(st != nullptr ? st->getTempo() : 0) + "}";
      }
    }
    t += "],\"boxes\":[";
    bool first = true;
    if (PCBOX* pc = PCBOX::getPointer()) {
      const int boxes = xd::pcboxes::Count();
      for (int b = 0; b < boxes; b++)
        for (int k = 0; k < xd::pcboxes::kSlots; k++) {
          void* rec = pc->getPokemon(static_cast<signed char>(b), static_cast<signed char>(k));
          if (rec == nullptr || pokemonIsDarkPokemon(rec) == 0) continue;
          std::string d;
          if (!mon(rec, d)) continue;
          d.insert(d.size() - 1, ",\"box\":" + JNum(b + 1));
          t += std::string(first ? "" : ",") + d;
          first = false;
        }
    }
    /* every Shadow Pokemon's own record: [species row, met in battle, snagged, purified] (darkPokemonBios) */
    t += "],\"snag\":[";
    for (uint32_t i = 1; i < darkPokemonList_number && i < 512; i++) {
      if (darkPokemonList[i] == 0) continue;
      const u16 id = static_cast<u16>(i);
      t += std::string(t.back() == '[' ? "" : ",") + "[" + JNum(darkPokemonList[i]) + "," + (darkPokemonBiosGetFightFlag(id) ? "1" : "0") + "," +
           (darkPokemonBiosGetSnatchSuccessFlag(id) ? "1" : "0") + "," + (darkPokemonBiosGetReliveFlag(id) ? "1" : "0") + "]";
    }
    t += "]});\n";
    static std::string last;
    if (t != last && WriteWhole(sFolder / "purify.js", t)) last = t;
  }
  /* TIPS page: where the story is (the speedrun's boss battles, in order), and each step's place and trainer from the disc */
  if (tick % 300 == 200 && floor != 0) {
    static std::vector<std::pair<std::string, std::string>> names;
    static int tries = 0;
    const int n = PortXD_StoryStepCount();
    bool missing = static_cast<int>(names.size()) != n;
    for (const auto& x : names) missing = missing || x.first.empty();
    if (missing && tries++ < 20) { // the disc's battle tables and text may not be there yet: again later
      names.assign(static_cast<size_t>(n), {});
      for (int i = 0; i < n; i++) {
        unsigned battle = 0;
        PortXD_StoryStep(i, &battle, nullptr);
        std::string who;
        const std::string place = battle != 0 ? xd::pokedex::BattlePlace(battle, &who) : std::string();
        names[static_cast<size_t>(i)] = {place, who};
      }
    }
    if (static_cast<int>(names.size()) != n) names.assign(static_cast<size_t>(n), {});
    unsigned story = 0;
    std::string t = "window.XDStory&&XDStory({\"steps\":[";
    for (int i = 0; i < n; i++) {
      const int done = PortXD_StoryStep(i, nullptr, &story);
      t += std::string(i ? "," : "") + "[" + (done > 0 ? "1" : "0") + "," + JsonString(names[static_cast<size_t>(i)].first) + "," +
           JsonString(names[static_cast<size_t>(i)].second) + "]";
    }
    int prog[14];
    const int np = PortXD_GameProgress(prog, 14);
    t += "],\"p\":[";
    for (int i = 0; i < np; i++) t += std::string(i ? "," : "") + JNum(prog[i]);
    t += "],\"v\":" + JNum(static_cast<int>(story)) + "});\n";
    static std::string last;
    if (t != last && WriteWhole(sFolder / "story.js", t)) last = t;
  }
  /* SAVE A REPORT asks for a picture of the top screen (companion_shot.txt); it is saved as shot/f0.png for the report */
  if (tick % 10 == 3) {
    std::error_code ec;
    const fs::path req = sFolder / "companion_shot.txt";
    if (fs::exists(req, ec)) {
      fs::remove(req, ec);
      fs::remove(sFolder / "shot" / "f0.png", ec);
      PortXD_ScreenshotTo(nullptr, (sFolder / "shot").string().c_str(), 0, 0);
    }
  }
  /* the engine's options the companion follows: Shadow totals (with More Shadow Pokemon), level cap, Physical/Special split, Fairy,
     the highest National number loaded, randomizer and XG. The page only mentions an option while it is on. */
  if (tick % 300 == 250 && floor != 0) {
    int prog[14];
    const int storyTotal = PortXD_GameProgress(prog, 14) > 2 ? std::max(0, prog[2]) : 0;
    const bool more = !xd::pt::LoadedMoreShadows().empty();
    const int extra = more ? static_cast<int>(xd::shadowrows::Count()) : 0;
    int mtSnag = 0, mtPur = 0;
    const int mt = more ? std::max(0, PortXD_MtShadows(&mtSnag, &mtPur)) : 0;
    const int base = more ? std::max(0, storyTotal - (extra - mt)) : storyTotal;
    int highest = 0;
    for (const auto& sp : xd::pokedex::All()) highest = std::max<int>(highest, sp.national);
    static engine::settings::BoolSetting split;
    static bool splitReady = false;
    if (!splitReady) splitReady = true, split = engine::settings::Global().Bool("gameplay.physical_special_split");
    const bool cap = xd::challenges::Active("level_cap");
    const bool xg = PortXD_IsXG() != 0;  // XG has the split and Fairy built in
    /* the game's own type chart (what XD, XG or modern types really use): attacker -> defender -> x2 / x0.5 / x0, neutral left out */
    std::string chart = "{";
    for (uint32_t a = 0; a < 24; a++) {
      const std::string an = xd::pokedex::TypeNameOf(static_cast<uint8_t>(a));
      if (an.empty()) break;
      std::string row;
      for (uint32_t d = 0; d < 24; d++) {
        const std::string dn = xd::pokedex::TypeNameOf(static_cast<uint8_t>(d));
        if (dn.empty()) break;
        const uint16_t v = zokuseiBiosGetWazaJoutai(a, d);
        const char* m = v == 0x41 ? "2" : v == 0x42 ? "0.5" : v == 0x43 ? "0" : nullptr;
        if (m != nullptr) row += std::string(row.empty() ? "" : ",") + JsonString(Upper(dn)) + ":" + m;
      }
      chart += std::string(chart.size() > 1 ? "," : "") + JsonString(Upper(an)) + ":{" + row + "}";
    }
    chart += "}";
    std::string t = "window.XDOpts&&XDOpts({\"shadows\":" + JNum(storyTotal) + ",\"base\":" + JNum(base) + ",\"more\":" + (more ? "1" : "0") +
                    ",\"mt\":" + JNum(mt) + ",\"mts\":" + JNum(mtSnag) + ",\"mtp\":" + JNum(mtPur) + ",\"cap\":" + JNum(cap ? static_cast<int>(xdExpLevelLimit) : 0) +
                    ",\"split\":" + (xg || (split.Valid() && split.Get()) ? "1" : "0") + ",\"fairy\":" + (xg || xd::challenges::Active("modern_types") ? "1" : "0") +
                    ",\"dex\":" + JNum(highest) + ",\"rando\":" + (xd::pt::LoadedRandomizer().empty() ? "0" : "1") + ",\"xg\":" + (xg ? "1" : "0") + ",\"ed\":\"" + (xg ? "xg" : "xd") + "\",\"bounce\":" +
                    (engine::settings::Global().Bool("video.icon_bounce").Get() ? "1" : "0") + ",\"chart\":" + chart + "});\n";
    static std::string last;
    if (t != last && WriteWhole(sFolder / "opts.js", t)) last = t;
  }
  /* Item boxes: the game's own list (each box's room, item, count, and the flag set once it is opened) */
  if (tick % 300 == 200 && floor != 0 && !battle && floor_tresure_list != nullptr && floor_tresure_list_number != nullptr) {
    struct TreasureView {
      u8 bits, count;
      s16 angle;
      u16 floorID, eventFlag, flagB;
      u8 pad[2];
      u32 item;
      f32 x, y, z;
    };
    static_assert(sizeof(TreasureView) == 28, "FloorTresure is 28 bytes");
    const auto* list = static_cast<const TreasureView*>(floor_tresure_list);
    const u32 n = *floor_tresure_list_number;
    std::string t = "window.XDItems&&XDItems({\"items\":[";
    bool first = true;
    for (u32 i = 0; i < n && i < 1024; i++) {
      const TreasureView& b = list[i];
      if (b.item == 0 || b.item > 0xFFFF || b.floorID == 0) continue;
      const u32 key = floorGetPlaceName(b.floorID);
      const std::string place = key != 0 ? Utf8Of(GSmsgGetGSchar(key)) : std::string();
      void* ip = itemDataBiosGetPtr(static_cast<u16>(b.item));
      const std::string name = ip != nullptr ? Utf8Of(GSmsgGetGSchar(itemDataBiosGetName(ip))) : std::string();
      if (place.empty() || name.empty()) continue;
      const bool got = b.eventFlag != 0 && GSflagGet(b.eventFlag) != 0;
      t += std::string(first ? "" : ",") + "[" + JsonString(place) + "," + JsonString(name) + "," + JNum(b.count ? b.count : 1) + "," + (got ? "1" : "0") + "," + JNum(b.floorID) + "]";
      first = false;
    }
    t += "]});\n";
    static std::string last;
    if (!first && t != last && WriteWhole(sFolder / "items.js", t)) last = t;
  }
  if (tick % 30 == 15 && floor != 0 && !battle) {
    const u32 key = floorGetPlaceName(static_cast<uint32_t>(floor));
    const std::string place = key != 0 ? Utf8Of(GSmsgGetGSchar(key)) : std::string();
    const std::string t = "window.XDWhere&&XDWhere({\"place\":" + JsonString(place) + ",\"floor\":" + JNum(floor) + "});\n";
    static std::string last;
    if (t != last && WriteWhole(sFolder / "where.js", t)) last = t;
  }
}
void CompanionExtras() {
  if (!CompanionOn() || sFolder.empty()) return;
  static int tick = 0;
  tick++;
  static bool dexDone = false;
  static uint16_t nextFace = 1;
  CompanionStatus(tick, dexDone, nextFace);
  if (pokemon_data == nullptr || pokemon_data_number == nullptr) return;
  CompanionLive(tick);
  if (nextFace >= *pokemon_data_number && tick % 900 == 0) nextFace = 1; // another pass for the faces still missing
  if (poke_face != nullptr && nextFace < *pokemon_data_number && (tick & (sLite ? 7 : 1)) == 0) {
    for (int k = 0; k < 3 && nextFace < *pokemon_data_number; k++, nextFace++) {
      bool have;
      {
        std::lock_guard<std::mutex> g(sMu);
        have = sSmallHave.count(nextFace) != 0;
      }
      if (!have && pokemon_data[nextFace].numPokemon != 0) TryGameFace(nextFace);
    }
  }
  if (!dexDone && tick % 60 == 30 && floordata != nullptr && GSfloorGetCurrent() != 0) {
    const auto& all = xd::pokedex::All();
    int named = 0, noMoves = 0;
    for (const engine::pokedex::Species& sp : all) {
      named += sp.name.empty() ? 0 : 1;
      if (sp.national >= 1 && sp.national <= 386 && !sp.name.empty()) {
        bool level = false;
        for (const engine::pokedex::LearnedMove& lm : sp.moves) level = level || lm.source == engine::pokedex::MoveSource::Level;
        noMoves += level ? 0 : 1;
      }
    }
    static int movesRetries = 0;
    if (noMoves > 0) std::fprintf(stderr, "[companion] dex: %d of the 386 have no level-up moves yet\n", noMoves);
    if (named < 100) xd::pokedex::Invalidate(); // built before the game's text was there: build again later
    else if (noMoves > 20 && movesRetries++ < 10) xd::pokedex::Invalidate(); // the move tables weren't all there yet: again later
    else {
      dexDone = true;
      std::string t = "window.XDDex&&XDDex({\"species\":[";
      bool first = true;
      for (const engine::pokedex::Species& sp : all) {
        if (sp.index == 0 || sp.name.empty()) continue;
        t += first ? "{" : ",{";
        first = false;
        t += "\"i\":" + JNum(sp.index) + ",\"n\":" + JNum(sp.national) + ",\"name\":" + JsonString(sp.name) + ",\"cat\":" + JsonString(sp.category) +
             ",\"e\":" + JsonString(sp.entry) + ",\"sh\":" + (sp.shadow ? "1" : "0") + ",\"from\":" + JNum(sp.evolvesFrom) + ",\"t\":[";
        bool f2 = true;
        for (const std::string& x : sp.typeNames)
          if (!x.empty()) { t += (f2 ? "" : ",") + JsonString(x); f2 = false; }
        t += "],\"ab\":[";
        f2 = true;
        for (const std::string& x : sp.abilities)
          if (!x.empty()) { t += (f2 ? "" : ",") + JsonString(x); f2 = false; }
        t += "],\"b\":[";
        for (int k = 0; k < 6; k++) t += (k ? "," : "") + JNum(sp.base[k]);
        t += "],\"ev\":[";
        for (size_t k = 0; k < sp.evolutions.size(); k++) {
          const engine::pokedex::Evolution& e = sp.evolutions[k];
          const engine::pokedex::Species* to = xd::pokedex::Find(e.to);
          t += std::string(k ? "," : "") + "[" + JNum(e.to) + "," + JsonString(to ? to->name : std::string()) + "," + JsonString(e.text) + "]";
        }
        t += "],\"mv\":[";
        f2 = true;
        for (const engine::pokedex::LearnedMove& lm : sp.moves) {
          if (lm.source != engine::pokedex::MoveSource::Level) continue;
          const xd::pokedex::MoveInfo mi = xd::pokedex::MoveInfoOf(lm.move);
          t += std::string(f2 ? "" : ",") + "[" + JNum(lm.level) + "," + JsonString(lm.name) + "," + JsonString(mi.typeName) + "," + JNum(mi.power) + "]";
          f2 = false;
        }
        /* TMs / HMs (number: 1-50 TM, 101-108 HM, 51+ added ones) and the move tutors, from the disc */
        for (int src = 0; src < 2; src++) {
          t += src == 0 ? "],\"tm\":[" : "],\"tu\":[";
          f2 = true;
          for (const engine::pokedex::LearnedMove& lm : sp.moves) {
            if (lm.source != (src == 0 ? engine::pokedex::MoveSource::Machine : engine::pokedex::MoveSource::Tutor)) continue;
            const xd::pokedex::MoveInfo mi = xd::pokedex::MoveInfoOf(lm.move);
            t += std::string(f2 ? "" : ",") + "[" + JNum(src == 0 ? lm.number : 0) + "," + JsonString(lm.name) + "," + JsonString(mi.typeName) + "," + JNum(mi.power) + "]";
            f2 = false;
          }
        }
        const engine::pokedex::Where& w = xd::pokedex::WhereOf(sp.index);
        t += "],\"ws\":[";
        for (size_t k = 0; k < w.shadow.size(); k++)
          t += std::string(k ? "," : "") + "[" + JsonString(w.shadow[k].who) + "," + JsonString(w.shadow[k].place) + "," + JNum(w.shadow[k].level) + "]";
        t += "],\"wp\":[";
        for (size_t k = 0; k < w.spots.size(); k++)
          t += std::string(k ? "," : "") + "[" + JsonString(w.spots[k].place) + "," + JsonString(w.spots[k].note) + "]";
        t += "]}";
      }
      t += "]});\n";
      WriteWhole(sFolder / "dex.js", t);
      sDexCount = named;
    }
  }
  if (tick % 180 == 90 && floordata != nullptr && GSfloorGetCurrent() != 0) {
    xd::pokedex::RefreshPlayer();
    const engine::pokedex::PlayerState& pl = xd::pokedex::Player();
    std::string t = "window.XDMemo&&XDMemo({\"order\":[";
    const std::vector<uint16_t> order = xd::pokedex::MetOrder();
    for (size_t k = 0; k < order.size(); k++) t += (k ? "," : "") + JNum(order[k]);
    t += "],\"seen\":[";
    bool f = true;
    for (uint16_t id : pl.seen) { t += (f ? "" : ",") + JNum(id); f = false; }
    t += "],\"caught\":[";
    f = true;
    for (uint16_t id : pl.caught) { t += (f ? "" : ",") + JNum(id); f = false; }
    t += "]});\n";
    static std::string last;
    if (t != last && WriteWhole(sFolder / "memo.js", t)) last = t;
  }

}
void CompanionStatus(int tick, bool dexDone, int nextFace) {
  if (tick % 120 != 60) return;
  std::error_code ec;
  size_t faces;
  {
    std::lock_guard<std::mutex> g(sMu);
    faces = sSmallHave.size();
  }
  const bool data = pokemon_data != nullptr && pokemon_data_number != nullptr;
  std::string t = "window.XDStatus&&XDStatus({\"build\":\"companion-22\",\"game_data\":" + std::string(data ? "1" : "0") +
                  ",\"in_game\":" + (floordata != nullptr && GSfloorGetCurrent() != 0 ? "1" : "0") + ",\"disc_face\":" + JNum(sDiscFaceState) +
                  ",\"faces\":" + JNum(static_cast<int>(faces)) + ",\"next_face\":" + JNum(nextFace) + ",\"rows\":" + JNum(data ? *pokemon_data_number : 0) +
                  ",\"poke_face\":" + (poke_face != nullptr ? "1" : "0") + ",\"pieces\":" + (fs::exists(sFolder / "ui" / "hp2.png", ec) ? "1" : "0") +
                  ",\"fonts\":" + (fs::exists(sFolder / "font" / "xd1.ttf", ec) ? "1" : "0") + ",\"dex\":" + (dexDone ? "1" : "0") +
                  ",\"dex_species\":" + JNum(sDexCount) + ",\"face_hits\":" + JNum(sDiscFaceHits) + ",\"face_misses\":" + JNum(sDiscFaceMisses) +
                  ",\"face_note\":" + JsonString(sDiscFaceNote) + ",\"models\":" + JsonString(PortXD_CompanionModelsNote()) + ",\"orre_writes\":" + JNum(sOrreWrites) + ",\"map\":" + JsonString(PortXD_CompanionMapNote()) + ",\"wide\":" + JsonString(PortXD_WideNote()) + ",\"party_writes\":" + JNum(static_cast<int>(sWrites)) + ",\"folder\":" + JsonString(sFolder.string()) + "});\n";
  static std::string last;
  if (t != last && WriteWhole(sFolder / "status.js", t)) last = t;
}
}

void Frame() {
  if (!Allowed()) return;
  const bool want = SettingOn();
  if (!want) {
    if (sStarted && sActive) {
      sActive = false;
      Push("\"party\":[],\"in_battle\":false");
      sLastText.clear();
    }
    return;
  }
  const auto t0 = Clock::now();
  if (!sStarted) Start();
  static bool namesTold = false;
  if (sLog && !namesTold && pokemon_data != nullptr && fightIsFight() != 0) {
    namesTold = true;
    for (uint16_t id = 3; id <= 8; id++) std::fprintf(stderr, "[stream overlay] status %u = \"%s\" (written as %s)\n", id, Utf8Of(GSmsgGetGSchar(joutaiDataBiosGetName(id))).c_str(), StatusOf(id).c_str());
  }
  if (!sActive) { sActive = true; sLastText.clear(); sDirty = true; }
  std::vector<Member> party;
  bool battle = false, any = false;
  ReadParty(party, battle, any);
  {
    static int idleSeen = 0;
    const int gen = sIdleGen.load();
    if (gen != idleSeen) {
      idleSeen = gen;
      for (auto& tbl : sIdleTry)
        for (auto& kv : tbl) kv.second.first = 0;
    }
  }
  for (Member& m : party) {
    WantFace(m.row);
    PicturesOf(m);
    IdleOf(m);
    if (m.idle.frames == 0 && sIdleTry[m.shiny ? 1 : 0][m.row].first < 170) WantIdle(m);
  }
  sInBattle = battle;
  SyncMoving();
  {
    const std::string look = LookSetting();
    if (look != sLook) {
      sLook = look;
      WriteOurPage(sFolder / "overlay.html", sLook, true);
      if (sLog) std::fprintf(stderr, "[stream overlay] look: %s\n", sLook.c_str());
    }
  }
  assets::Pump(sFolder);
  CompanionExtras();
  const std::string text = BuildText(party, battle);
  if (text != sLastText) {
    sLastText = text;
    sDirty = true;
  }
  const auto now = Clock::now();
  if (sDirty && (sLastPush == Clock::time_point{} || now - sLastPush >= std::chrono::milliseconds(250))) {
    sDirty = false;
    sLastPush = now;
    Push(text);
    if (sLog) std::fprintf(stderr, "[stream overlay] write: %zu Pokemon%s\n", party.size(), battle ? " (in battle)" : "");
  }
  const int64_t ns = std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now() - t0).count();
  sFrames++;
  sTotalNs += ns;
  if (ns > sMaxNs) sMaxNs = ns;
  if (sLog && sFrames % 1800 == 0) {
    std::fprintf(stderr, "[stream overlay] cost: %lld frames, %.2f us each on average, longest %.1f us, %lld writes\n", static_cast<long long>(sFrames),
                 static_cast<double>(sTotalNs) / sFrames / 1000.0, static_cast<double>(sMaxNs) / 1000.0, static_cast<long long>(sWrites));
  }
}

/* the species name as the running game shows it (the companion's Gen 3 trade uses it) */
extern "C" int PortXD_CompanionSpeciesName(int row, char* out, int size) {
  if (out == nullptr || size <= 0) return 0;
  out[0] = 0;
  if (pokemon_data == nullptr || pokemon_data_number == nullptr || row <= 0 || row >= static_cast<int>(*pokemon_data_number)) return 0;
  int national = 0;
  std::string name;
  SpeciesInfo(static_cast<uint16_t>(row), national, name);
  std::snprintf(out, static_cast<size_t>(size), "%s", name.c_str());
  return out[0] != 0;
}

}

/* species numbers both ways, for the Day Care (day_care.cpp) */
extern "C" int PortXD_NatOfRow(int row) { return pokemon_data != nullptr && row > 0 && static_cast<u32>(row) < *pokemon_data_number ? pokemon_data[row].numPokemon : 0; }
extern "C" int PortXD_RowOfNat(int nat) {
  for (u32 r = 1; pokemon_data != nullptr && nat > 0 && r < *pokemon_data_number && r < 0x2000; r++)
    if (pokemon_data[r].numPokemon == nat) return static_cast<int>(r);
  return 0;
}
