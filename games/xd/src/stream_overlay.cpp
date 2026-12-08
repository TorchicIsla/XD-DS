#include "stream_overlay.h"

#include "stream_overlay_assets.h"

#include "xd_forms.h"
#include "xd_pokedex.h"
#include "xd_speedrun.h"
#include "xd_challenges.h"
#include "xd_extra_shadows.h"
#include "xd_gen_rules.h"
#include "xd_playthrough.h"
#include "xd_test_run.h"
#include "ui_kit2.h"
#include "xd_user_folder.h"
#include "xd_pc_boxes.h"
#include "xd_save_ext.h"
#include "xd_pda_mail.h"
#include "xd_day_care.h"
#include "orre_ds_data.h"
#include "xd_fossils.h"
#include <zlib.h>
#include <xd_save.h>

#include <gs_formats.h>
#include <hd_textures.h>
#include <gx_texture_decode.h>
#include <settings.h>

#include <dolphin/types.h>
#include <game/faceData.h>
#include <game/gstexture.h>
#include <game/pxdvs/app/pokemon/pokemonDB.hpp>
#include <game/relglobal.h>
#include <game/pxdvs/app/esaba/esabaData.h>

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#else
#include <signal.h>
#include <spawn.h>
#include <sys/resource.h>
#include <sys/wait.h>
#include <unistd.h>
#if defined(__APPLE__)
#include <mach-o/dyld.h>
#endif
extern char** environ;
#endif

#include <atomic>
#include <cctype>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <deque>
#include <filesystem>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <map>
#include <mutex>
#include <set>
#include <string>
#include <thread>
#include <vector>

bool PortXD_PcTradeBusy(void); // pc_trade.cpp (C++ linkage)
struct Hero {  // the game's own (hero.hpp); only its trainer ID is read here
  u32 getHeroRnd() const;
};
extern "C" {
u32 PortXD_CrySoundOf(u32 row);
void GSsndPlayNow(u32 id);
u32 soundPauseBGMEX(u32 ms, u8 wait);
void soundContinueBGMEX(u32 id, u32 ms, u8 wait);
int32_t PortXD_MoveCategory(uint16_t waza);
int PortXD_IsXG(void);
int PortXD_MtShadows(int* snagged, int* purified);
int PortXD_StoryShadowSpecies(u16* out, int max);
int32_t PortXD_GiftPokemon(int32_t species, int32_t level, int32_t move1, int32_t move2, int32_t move3, int32_t move4, int32_t flags);
int32_t PortXD_GiftPokemonShiny(int32_t species, int32_t level);  // day_care.cpp: the same, always shiny
int32_t windowGetActiveID(void);
bool PortMenu_Active(void);
bool PortMenu_Pending(void);
bool PortXD_DevMenuOn(void);
bool GSfloorIsFloorPushed(void);
uint32_t PortXD_UnownCaughtMask(void);
void PortXD_UnownSetScale(int tenths);
int PortXD_LegendHomeCount(void);
int PortXD_LegendHomeNat(int i);
void PortXD_LegendHomes(const uint16_t* rows, uint32_t live);
uint32_t PortXD_LegendHomesCaught(void);
void PortXD_LegendHomesSetCaught(uint32_t mask);
void* savedataGetStatus(void* save, int32_t kind);
uint32_t pokemonBiosGetCatchTrainerRnd(void* pokemon);
void PortXD_LegendSetScale(int tenths);
int PortXD_LegendScaleTenths(void);
int PortXD_UnownScaleTenths(void);
struct PortXD_WalkHit {
  float height;
  uint16_t attrHi, attrLo;
  uint8_t layer, subLayer;
};
int32_t GScolsys2WalkGetHeight(float* pos, PortXD_WalkHit* hits); /* GSvec* pos; up to 8 hits */
bool GScolsys2HitCollision(float* start, float* end, float radius, float* hitOut); /* walls and objects (the room's hit models) */
void peopleGetPos(uint32_t groupID, uint32_t peopleID, void* out);
uint32_t peopleGetHumanID(int32_t groupID, int32_t peopleID);
void* peopleSearchID(void* searchID);
void peopleBiosGetRot(void* work, void* out);
int PortXD_UnownOn(void);
int PortXD_UnownLetterOf(uint32_t rnd);
uint32_t pokemonBiosGetRnd(void*);
void PortXD_UnownSetCaughtMask(uint32_t mask);
int PortXD_UnownSpot(int i, int* room, int* entrance, char* letter);
int PortXD_UnownPlaceHere(int i, int* room, float* x, float* y, float* z, float* face);
int PortXD_UnownNudge(int i, float dy, float ahead, float turn, float* y);
int PortXD_LegendNudge(float dy, float ahead, float turn, int* row, int* room, float* x, float* y, float* z, float* face);
void PortXD_UnownSetPlaced(int i, int room, float x, float y, float z, float face);
int PortXD_UnownPlaced(int i, int* room, float* x, float* y, float* z, float* face);
int PortXD_UnownIsCaught(int i);
int PortXD_LegendPreviewHere(int row, int* room, float* x, float* y, float* z, float* face);
void* floorDataBiosGetPtr(uint32_t key);
int32_t floorDataBiosGetPosListData(uint32_t idx, float* pos, float* angle);
bool PortXD_DevKitAction(const char* action);
void PortXD_ShinyCompanion(int noLock, int divisor); // shiny_odds.cpp (0.5.9)
int PortXD_OrreHard(void);                            // orre_ds_battle.cpp (0.5.9): Challenge mode
int PortXD_OrreHardOpen(void);
int PortXD_OrreHardSet(int want);
uint32_t PortXD_RouteFloor(void);  // routes.cpp
void PortXD_RouteCheck(void);       // routes.cpp
bool PortXD_DevGameAction(const char* action); // dev_menu.cpp: the companion's own game actions (fast travel, PURIFY NOW)
const char* PortXD_DevMenuLastStatus(void);
bool itemDataCheckValid(u16 id);
int32_t heroItemAddItemDataId(void* hero, uint32_t item, uint32_t num, int32_t slot);
uint16_t zokuseiBiosGetWazaJoutai(uint32_t id, uint32_t target);
void PortXD_ScreenshotTo(void* hwnd, const char* folder, uint32_t field, uint32_t gameFrame);
extern unsigned char xdExpLevelLimit;
u16* GSmsgGetGSchar(u32 msg);
const char* PortXD_DiscPath(void);
void* itemDataBiosGetPtr(u16 id);
u32 itemDataBiosGetWazaMachineNo(void* item); // 0-based machine number, 0xFF: not a TM
u32 itemDataBiosGetName(void* item);
uintptr_t heroGetStatus(void* hero, u32 selector, u16 index);
uint8_t pokemonCheckValid(void* pokemon);
uint16_t pokemonBiosGetPokemonDataId(void* pokemon);
uint8_t pokemonBiosGetLevel(void* pokemon);
u32 pokemonGetJoutaiDataId(void* pokemon);
uint8_t pokemonIsDarkPokemon(void* pokemon);
extern u16 darkPokemonList[];
extern u32 darkPokemonList_number;
BOOL darkPokemonBiosGetFightFlag(u16 id);
BOOL darkPokemonBiosGetSnatchSuccessFlag(u16 id);
BOOL darkPokemonBiosGetReliveFlag(u16 id);
int PortXD_StoryStepCount(void);
const char* PortXD_WideNote(void);
int PortXD_GameProgress(int* v, int n);
int PortXD_StoryStep(int i, unsigned* battle, unsigned* story);
void* PortXD_SpotList(int spot, uint32_t* count);
extern u32* esabadata_number;    // the three Poke Spots' state (esaba.cpp): snacks, steps, visitor
int PortXD_SpotGuestRows(void);
f32 pokemonGetDp(void* pokemon);
uint16_t pokemonBiosGetDarkpokemonDataId(void* pokemon);
u32 darkPokemonBiosGetDarkPoint(u16 id);
u8 pokemonBiosGetTamagoFlag(void* pokemon);
u16 pokemonBiosGetItemDataId(void* pokemon);
char* pokemonBiosGetNicknamePtr(void* pokemon);
s32 menuSubGetPokemonSexForDisp(void* pokemon);
u32 pokemonGetLevelToExp(void* pokemon, uint8_t level);
s32 GSfloorGetCurrent(void);
extern void* floordata;
u8 fightIsFight(void);
uint32_t PortVI_GetFlipCount(void);
void* fightFloorGetGcHeroFightTrainerPtr(void* floor);
void* fightTrainerGetValidFightPokemonPtr(void* trainer, uint16_t index);
void* fightTrainerGetValidFightOutPokemonPtr(void* trainer, uint16_t index);
void* fightPokemon_GetPokemonBuffPtr(void* fightPokemon);
void* fightPokemon_GetMotoPokemonPtr(void* fightPokemon);
void* fightTrainer_GetFightoutPokemonPtr(void* trainer, uint16_t index);
u8 fightOutPokemonCheckValid(void* fop);
u32 joutaiDataBiosGetName(u16 id);
void* fightOutPokemon_GetMotoFightPokemonPtr(void* fop);
void* fightTrainerGetFightPokemonPtrToFightOutPokemonPtr(void* trainer, void* fightPokemon);
void* GSresGetResourceAllGroup(u32 id);
s8 menuFaceSearchEnable(u16 id);
/* dual-screen companion: moves, PP and nature of the party (decomp: pokemonBios.hpp, wazaData.h, pokemonSeikaku.h) */
u16 pokemonBiosGetPokemonWazaDataId(void* pokemon, u32 slot);
u8 pokemonBiosGetPokemonWazaPp(void* pokemon, u32 slot);
u8 pokemonBiosGetPokemonWazaPpCount(void* pokemon, u32 slot);
void* wazaDataBiosGetPtr(u16 id);
u32 wazaDataBiosGetName(void* waza);
void* pokemonSeikakuDataBiosGetPtr(u32 id);
uint32_t floorGetPlaceName(uint32_t floorID);
u32 GSflagGet(u32 id);
u32 esabaGetDigestRate(u32 place);
void GSmodelGetPosition(void* model, void* out);
int PortXD_CompanionMapCapture(const char* dir, const float* places, const int* ids, int n);
void PortXD_CompanionGba(const char* dir, int tick, int quiet);
void PortXD_CompanionBattle(const char* dir, int tick);
const char* PortXD_CompanionMapNote(void);
void PortXD_CompanionModels(const char* dir, const char* want, int quiet, int floor);
const char* PortXD_CompanionModelsNote(void);
/* the world map's places (decomp: worldMapData.h): room, name, camera view */
struct CompanionWorldMapData {
  s16 camera;
  u16 npc;
  u32 flag, selectIndex, model, snap, motion, pad18, floorID, msgID;
};
struct CompanionWorldMapCamera {
  f32 x, y, z, a, b, c, fov;
};
extern s32* worldmapXD_data_number;
extern u32* worldmap_cameradata_number;
}

/* the game's Purify Chamber and PC boxes (classes in the game code) */
struct CReliveStage {
  s32 getTempo();
  s32 getDancerQuantity();
  Pokemon* getDancerPointer(s32);
  Pokemon* getVisitorPointer();
  s32 getPassion();
};
struct CReliveHall {
  static CReliveHall* getPointer();
  CReliveStage* getStage(s32);
};
struct PCBOX {
  static PCBOX* getPointer();
  Pokemon* getPokemon(signed char, signed char);
};

#include <port_menu.h>
#include <port_audio.h>
#include <audio_stream.h>
#include <audio_codec.h>

namespace xd::stream {

namespace {
namespace fs = std::filesystem;
namespace es = engine::settings;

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
namespace {
std::string JNum(int v) { return std::to_string(v); }
int sDexCount = 0;
void CompanionStatus(int tick, bool dexDone, int nextFace);

/* 3D models (render_icon.cpp, live mode), the room you are in, and which models are ready */
std::set<int> sModelRows;
int sOrreWrites = 0;
std::vector<float> sMapXYZ;
std::vector<int> sMapIds;
bool sLite = false; // companion setting "lighter companion": no premade models, faces made more slowly

/* ---- dual-screen companion 0.5.0: a GBA game in the slot, rumors and Mystery Gifts ----
   GBA game in the slot (companion setting, the GBA ROM the player picked for Pokedex entries, the first boss beaten): each
   Poke Spot's last two rows (added at boot, common_rel.cpp) become two guests from that game, new each day: Pokemon XD itself
   doesn't give. The natives are scaled to 90 and each guest gets 5; a rare guest is one of the day's two about one day in four.
   Rumors: with the right game in the slot and a point in the story reached, a legendary is the next visitor at one spot
   (natives 0, the first guest row 100) until it is caught. Mystery Gifts: three achievements each give one Pokemon, once
   per save, through the game's own gift (PortXD_GiftPokemon), only while the player stands in the field.
   slot.js and rewards.js tell the page; companion_gift.txt is the page asking for a gift. Off on Pokemon XG. */
struct SpotRowView {
  u8 minLevel, maxLevel;
  u16 id;
  u32 prob, rate;
};
static_assert(sizeof(SpotRowView) == 12, "EsaEntry");
int LocalDay() {
  const std::time_t now = std::time(nullptr);
  const std::tm* lt = std::localtime(&now);
  if (lt == nullptr) return static_cast<int>(now / 86400);
  int y = lt->tm_year + 1900;
  const int m = lt->tm_mon + 1, d = lt->tm_mday;
  y -= m <= 2;
  const int era = (y >= 0 ? y : y - 399) / 400;
  const int yoe = y - era * 400;
  const int doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  const int doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return era * 146097 + doe - 719468;
}
/* the guests of each game, by Pokedex number; a number + 1000 is a rare guest.
   0.5.8: no guest of a family XD already has as a Shadow Pokemon (Slugma, Magby, Taillow, Electrike, Ponyta, Bagon, Shuppet,
   Cubone, Ekans, Tyrogue, Doduo, Bellsprout, Staryu left); Meditite (Ruby Rock), Volbeat (Ruby Cave), Nidoran♂ (FireRed Rock)
   and Magikarp (LeafGreen Oasis) came in. Krabby, Goldeen, Shuckle, Dratini and Larvitar are achievement gifts instead. */
constexpr int R_ = 1000;
struct SlotGame {
  const char* name;
  int spots[3][8]; // Rock, Oasis, Cave; 0 ends a list
};
const SlotGame kSlotGames[5] = {
    {"Ruby",
     {{327, 263, R_ + 255, 190, 307, 0, 0, 0}, {265, 311, 270, 191, 193, 72, 320, 0}, {313, 325, 198, 202, 74, 290, 0, 0}}},
    {"Sapphire",
     {{206, 225, 203, 0, 0, 0, 0, 0}, {278, R_ + 258, 298, 222, 211, 0, 0, 0}, {360, 314, R_ + 351, 92, 109, 95, 0, 0}}},  // 0.5.9: Slakoth, Anorith, Skarmory, Whismur, Heracross (Greevil) are Shadow Pokemon now; Relicanth comes with Wailord
    {"Emerald",
     {{331, 324, 185, 161, 0, 0, 0, 0}, {R_ + 252, 370, 366, 0, 0, 0, 0, 0}, {200, 215, 163, 0, 0, 0, 0, 0}}},  // 0.5.9: Absol, Feebas, Corphish, Chinchou, Beldum, Mantine (Greevil) are Shadow Pokemon now
    {"FireRed",
     {{R_ + 4, 209, 39, 0, 0, 0, 0, 0}, {43, 25, R_ + 1, 79, 172, 0, 0, 0}, {35, 63, 238, 174, 132, 0, 0, 0}}},  // 0.5.9: Nidoran♂, Aerodactyl, Horsea, Porygon are Shadow Pokemon now; Jigglypuff to the Rock; Kabuto, Omanyte only from Kaminko's fossils
    {"LeafGreen",
     {{352, 234, 241, 29, 0, 0, 0, 0}, {R_ + 357, 223, 339, 129, R_ + 7, 0, 0, 0},  // 0.5.9: Lileep, Seviper are Shadow Pokemon now; Unown is found around Orre
      {358, 235, 173, 66, 312, 0, 0, 0}}},
};
/* story steps (speedrun.cpp kSplits): 9 the Snagem boss, 10 the Key Lair admin, 13 Greevil (the end) */
struct RumorDef {
  const char* id;
  int game, nat, spot, level, step;
  bool birds; // the three legendary birds purified first
};
/* the legendary homes, in unown_field.cpp's kHomes order (the test kit's ids, names and places) */
const char* const kHomeIds[] = {"regirock", "regice", "registeel", "latias", "latios", "groudon", "kyogre", "rayquaza", "hooh", "entei", "raikou", "suicune", "mewtwo", "deoxys"};
const char* const kHomeNames[] = {"Regirock", "Regice", "Registeel", "Latias", "Latios", "Groudon", "Kyogre", "Rayquaza", "Ho-Oh", "Entei", "Raikou", "Suicune", "Mewtwo", "Deoxys"};
const char* const kHomePlaces[] = {"Rock Poké Spot", "Cave Poké Spot", "Cipher Key Lair", "Phenac City", "Phenac City, after Latias", "by Kaminko's house", "Gateon Port",
                                   "Realgam Tower", "Agate Village", "Pyrite Town", "Outskirt Stand", "Oasis Poké Spot", "Cipher Lab", "Citadark Isle"};
constexpr int kHomeIdCount = 14;
const RumorDef kRumors[4] = {
    {"groudon", 0, 383, 0, 40, 9, false},
    {"kyogre", 1, 382, 1, 45, 10, false},
    {"rayquaza", 2, 384, 2, 70, 13, false},
    {"hooh", 3, 250, 0, 70, 13, true},
};
struct GiftDef {
  const char* id;
  int nat, level;
};
/* wailmer (0.5.8): the first key for the Regis, given at Gateon Port once the Cipher Key Lair is cleared (level it to Wailord) */
constexpr int kGiftCount = 4;
const GiftDef kGifts[kGiftCount] = {{"jirachi", 385, 10}, {"mew", 151, 10}, {"celebi", 251, 10}, {"wailmer", 320, 25}};

/* which gifts this save has received (a section of the save's companion file, kept with the save) */
uint8_t sGiftsGot = 0;
struct GiftsSaveExt {
  GiftsSaveExt() {
    xd::saveext::Handler h;
    h.name = "companion_gifts";
    h.version = 1;
    h.required = false;
    h.save = [] { return sGiftsGot != 0 ? std::vector<uint8_t>{sGiftsGot} : std::vector<uint8_t>{}; };
    h.load = [](const uint8_t* d, size_t n, uint16_t v) {
      if (v != 1 || n != 1) return false;
      sGiftsGot = static_cast<uint8_t>(d[0] & 7);
      return true;
    };
    h.reset = [] { sGiftsGot = 0; };
    xd::saveext::Register(h);
  }
} sGiftsSaveExt;

/* what the slot, the rumors and the gifts read from the game (RewardsTick fills it; SlotTick uses it) */
struct RewardWorld {
  bool ok = false, xg = false, setting = false, boss = false;
  int game = -1; // kSlotGames index, -1: no GBA ROM picked
  std::map<int, u16> rowOf; // Pokedex number -> species row
  int rumor = -1;            // kRumors index of the live rumor (one game at a time: at most one)
  bool force = false;        // the test kit forced that rumor (no game in the slot or story needed)
  bool legends = true;       // the legendaries at their homes (companion setting legends=0 turns them off)
  bool daycare = true;       // the Day Care (companion setting daycare=0 turns it off)
  bool pdamail = true;       // Duking's letters as real P★DA mail (companion setting pdamail=0 turns them off)
  int jstarter[3] = {0, 0, 0};  // the Johto starters the player didn't pick, at the Rock / Oasis / Cave (0: none there)
  bool relicanth = false;    // Relicanth visits the Oasis Poké Spot (the player has a Wailord of their own, no Relicanth of their own yet)
};
RewardWorld sWorld;

std::string SlotGameOfEntries() {
  std::ifstream f(sFolder / "entries.js");
  char head[96] = {};
  if (f) f.read(head, sizeof head - 1);
  const char* g = std::strstr(head, "\"game\":\"");
  if (g == nullptr) return "";
  g += 8;
  const char* e = std::strchr(g, '"');
  return e != nullptr ? std::string(g, e) : "";
}

/* species rows XD itself gives (for Mew): the story's Shadow Pokemon, the Poke Spots' own Pokemon, the gifts and trades */
void XdGives(const RewardWorld& w, std::set<u16>& rows, std::vector<u16>& starters) {
  const auto add = [&](int nat) {
    const auto it = w.rowOf.find(nat);
    if (it != w.rowOf.end()) rows.insert(it->second);
  };
  std::vector<u16> shadows(256);
  const int n = PortXD_StoryShadowSpecies(shadows.data(), static_cast<int>(shadows.size()));
  for (int i = 0; i < n; i++)
    if (shadows[i] != 0 && shadows[i] < *pokemon_data_number) rows.insert(shadows[i]);
  for (int sp = 0; sp < 3; sp++) {
    uint32_t count = 0;
    auto* list = static_cast<SpotRowView*>(PortXD_SpotList(sp, &count));
    if (list == nullptr || count > 64) continue;
    const uint32_t own = count > static_cast<uint32_t>(PortXD_SpotGuestRows()) ? count - PortXD_SpotGuestRows() : count;
    for (uint32_t k = 0; k < own; k++)
      if (list[k].id != 0 && list[k].id < *pokemon_data_number) rows.insert(list[k].id);
  }
  for (int nat : {133, 239, 307, 213, 246, 446, 438}) add(nat); // Eevee, the trades (Elekid, Meditite, Shuckle, Larvitar), Munchlax, Bonsly
  for (int nat : {152, 155, 158}) { // the Mt. Battle prize: one of the three counts
    const auto it = w.rowOf.find(nat);
    if (it != w.rowOf.end()) starters.push_back(it->second);
  }
}

/* ---- achievement item rewards (0.5.0): CLAIM on the companion, the item goes to the Bag in the field, once per save ----
   The items are found by their names on the player's disc (nothing of the game in the app). */
struct ClaimDef {
  const char* ach;  // the page's achievement id
  const char* item; // the item's English name, compared letters and digits only (a Pokemon's name for a Pokemon reward)
  int count;
  int nat = 0;      // 0.5.8: a Pokemon reward (Pokedex number; -1: the player's pick of the Johto starters)
  int level = 0;
  bool shiny = false;
  int fossil = -1;  // 0.5.9: one of ORRE DS's fossils (xd_fossils.h), not a Bag item
};
/* the Johto starters for "Hero of Orre": the claim id is storyend + c / y / t; the two not picked visit the Poke Spots
   (Cyndaquil the Rock, Chikorita the Oasis, Totodile the Cave) until the player catches them */
const int kJohto[3] = {152, 155, 158};
const char kJohtoKey[3] = {'c', 'y', 't'};
const int kJohtoSpot[3] = {1, 0, 2};
int JohtoPick();  // the starter this save picked (0: none yet), from sClaimed
const ClaimDef kClaims[] = {
    {"six", "Great Ball", 5},       {"snag5", "Nest Ball", 10},      {"snag10", "Ultra Ball", 5},      {"story3", "Poke Snack", 20},
    {"visit10", "Shuckle", 1, 213, 20},        {"colo1", "Scope Lens", 1},      {"snag25", "Ultra Ball", 10},     {"pur5", "Joy Scent", 5},
    {"pur10", "Excite Scent", 5},   {"dex100S", "Great Ball", 10},   {"dex50B", "Net Ball", 10},       {"story7", "TM43", 1},
    {"colo2", "Shell Bell", 1},     {"snag50", "Timer Ball", 10},    {"story11", "Ultra Ball", 10},    {"pur25", "Vivid Scent", 5},
    {"lv50", "TM46", 1},            {"win50", "TM37", 1},            {"trade5", "TM07", 1},            {"storyend", "Johto starter", 1, -1, 30},
    {"legend0", "Master Ball", 1},
    {"snag83", "Leftovers", 1},     {"dex100P", "TM21", 1},          {"dex200S", "Rare Candy", 3},     {"visitall", "TM28", 1},
    {"item50", "Nugget", 3},        {"egg", "PP Max", 2},            {"lv100", "Rare Candy", 5},       {"win150", "Choice Band", 1},
    {"colo3", "Dratini", 1, 147, 30, true},      {"cds", "King's Rock", 1},       {"bingo", "Rare Candy", 3},       {"mtsnag", "Ultra Ball", 10},
    {"mtpur", "Rare Candy", 3},     {"guest1", "Poke Snack", 10},    {"rare1", "Ultra Ball", 5},       {"cart", "Rare Candy", 3},
    {"five", "PP Max", 3},          {"rumor1", "Timer Ball", 10},    {"rumor4", "Rare Candy", 5},      {"shiny", "Ultra Ball", 10},
    /* 0.5.9: a fossil for a trade with each GBA game (fossils.cpp; Kaminko revives them) */
    {"linkfr", "Helix Fossil", 1, 0, 0, false, 0},  {"linklg", "Dome Fossil", 1, 0, 0, false, 1}, {"linkru", "Root Fossil", 1, 0, 0, false, 2},
    {"linksa", "Claw Fossil", 1, 0, 0, false, 3},   {"linkem", "Old Amber", 1, 0, 0, false, 4},
    {"dock", "Krabby", 1, 98, 10},  {"item10", "Goldeen", 1, 118, 10}, {"win200", "Larvitar", 1, 246, 30, true},
};
constexpr int kClaimCount = static_cast<int>(sizeof kClaims / sizeof kClaims[0]);

/* letters and digits only, upper case; "TM07" and "TM 7" both become "TM7" (é and other marks drop out on both sides) */
std::string ItemKey(const std::string& name) {
  std::string o;
  for (size_t i = 0; i < name.size(); i++) {
    const unsigned char c = static_cast<unsigned char>(name[i]);
    if (c == 0xC3 && i + 1 < name.size() && (static_cast<unsigned char>(name[i + 1]) == 0xA9 || static_cast<unsigned char>(name[i + 1]) == 0x89)) {
      o += 'E'; // é / É (POKé SNACK)
      i++;
    } else if (c < 0x80 && std::isalnum(c)) {
      o += static_cast<char>(std::toupper(c));
    }
  }
  if (o.size() > 2 && o[0] == 'T' && o[1] == 'M' && std::isdigit(static_cast<unsigned char>(o[2]))) {
    size_t i = 2;
    while (i + 1 < o.size() && o[i] == '0') i++;
    o = "TM" + o.substr(i);
  }
  return o;
}
struct ItemFound {
  u16 id = 0;
  std::string name; // as the game writes it
};
std::map<std::string, ItemFound> sItemsByKey;
bool sItemsRead = false;
const ItemFound* FindItem(const char* english) {
  if (!sItemsRead) {
    int named = 0;
    for (u16 i = 1; i < 0x400; i++) {
      if (!itemDataCheckValid(i)) continue;
      void* p = itemDataBiosGetPtr(i);
      const u32 key = p != nullptr ? itemDataBiosGetName(p) : 0;
      if (key == 0) continue;
      const std::string name = Utf8Of(GSmsgGetGSchar(key));
      if (name.empty()) continue;
      named++;
      const std::string k = ItemKey(name);
      if (!k.empty() && !sItemsByKey.count(k)) sItemsByKey[k] = ItemFound{i, name};
      /* a TM by its machine number too: the game's TM names aren't "TM07" text (build 17: every TM reward was not found),
         and with TM move names on they are the move's name */
      const u32 machine = itemDataBiosGetWazaMachineNo(p);
      if (machine < 100) sItemsByKey["TM" + std::to_string(machine + 1)] = ItemFound{i, name};
    }
    sItemsRead = named > 50; // the game's text not loaded yet: try again later
    if (!sItemsRead) sItemsByKey.clear();
  }
  const auto it = sItemsByKey.find(ItemKey(english));
  if (it != sItemsByKey.end()) return &it->second;
  /* not found: say so once per name, with what the game's list holds, and read the list again a little later (it may have
     been read while the game's text was still changing) */
  static std::set<std::string> told;
  static int rereads = 0;
  if (told.insert(english).second) {
    std::string some;
    int n = 0;
    for (const auto& [k, v] : sItemsByKey)
      if (n++ < 12) some += (some.empty() ? "" : ", ") + v.name;
    std::fprintf(stderr, "[companion] reward item \"%s\" (%s) not among the game's %zu item names (%s ...)\n", english, ItemKey(english).c_str(),
                 sItemsByKey.size(), some.c_str());
  }
  if (sItemsRead && rereads < 5) sItemsRead = false, sItemsByKey.clear(), rereads++;
  return nullptr;
}

/* which rewards this save has claimed: achievement ids, kept with the save */
std::set<std::string> sClaimed;
int JohtoPick() {
  for (int nat : kJohto)
    if (sClaimed.count("jstarter" + std::to_string(nat))) return nat;
  return 0;
}
struct ClaimsSaveExt {
  ClaimsSaveExt() {
    xd::saveext::Handler h;
    h.name = "companion_claims";
    h.version = 1;
    h.required = false;
    h.save = [] {
      std::string t;
      for (const std::string& id : sClaimed) t += (t.empty() ? "" : ",") + id;
      return std::vector<uint8_t>(t.begin(), t.end());
    };
    h.load = [](const uint8_t* d, size_t n, uint16_t v) {
      if (v != 1 || n > 4096) return false;
      sClaimed.clear();
      std::string id;
      for (size_t i = 0; i <= n; i++) {
        const char c = i < n ? static_cast<char>(d[i]) : ',';
        if (c == ',') {
          if (!id.empty()) sClaimed.insert(id);
          id.clear();
        } else if (std::isalnum(static_cast<unsigned char>(c)) && id.size() < 16) {
          id += c;
        }
      }
      return true;
    };
    h.reset = [] { sClaimed.clear(); };
    xd::saveext::Register(h);
  }
} sClaimsSaveExt;

/* the test kit's overrides (this session only, never saved): gifts as if unlocked, one rumor forced live */
uint8_t sKitGift = 0;
int sKitRumor = -1;
bool sSlotNow = false, sRewardsNow = false;

std::string sGiftResult, sClaimResult;
std::string sQuietWhy;  // set by CompanionLive each frame
void RewardsTick(int tick, bool quiet) {
  std::error_code ec;
  const fs::path req = sFolder / "companion_gift.txt", claimReq = sFolder / "companion_claim.txt";
  const bool due = tick % 300 == 140 || sRewardsNow; // 440 and 1040: just before SlotTick (450 of each 600)
  if (!due && tick % 30 != 11) return;
  const bool asked = fs::exists(req, ec), claimAsked = fs::exists(claimReq, ec);
  if (!due && !asked && !claimAsked) return;
  sRewardsNow = false;
  if (floordata == nullptr || GSfloorGetCurrent() == 0 || pokemon_data == nullptr || pokemon_data_number == nullptr) return;
  RewardWorld w;
  w.ok = true;
  w.xg = PortXD_IsXG() != 0;
  {
    std::ifstream f(sFolder / "companion_settings.txt");
    std::string line;
    while (f && std::getline(f, line))
      if (line.rfind("slot=1", 0) == 0) w.setting = true;
      else if (line.rfind("legends=0", 0) == 0) w.legends = false;
      else if (line.rfind("pdamail=0", 0) == 0) w.pdamail = false;
      else if (line.rfind("daycare=0", 0) == 0) w.daycare = false;
  }
  const std::string gameName = SlotGameOfEntries();
  for (int g = 0; g < 5; g++)
    if (gameName == kSlotGames[g].name) w.game = g;
  w.boss = PortXD_StoryStep(0, nullptr, nullptr) == 1;
  for (u16 r = 1; r < *pokemon_data_number && r < 0x2000; r++) {
    const int nat = pokemon_data[r].numPokemon;
    if (nat > 0 && !w.rowOf.count(nat)) w.rowOf[nat] = r;
  }
  xd::pokedex::RefreshPlayer();
  const std::set<uint16_t>& caught = xd::pokedex::Player().caught;
  const auto hasCaught = [&](int nat) {
    const auto it = w.rowOf.find(nat);
    return it != w.rowOf.end() && caught.count(it->second) != 0;
  };
  int v[14];
  for (int& x : v) x = -1;
  PortXD_GameProgress(v, 14);
  /* the three legendary birds (Articuno, Zapdos, Moltres): purified Shadow rows of their species */
  int birds = 0;
  for (int nat : {144, 145, 146}) {
    const auto it = w.rowOf.find(nat);
    bool done = false;
    for (uint32_t i = 1; it != w.rowOf.end() && i < darkPokemonList_number && i < 512 && !done; i++)
      done = darkPokemonList[i] == it->second && darkPokemonBiosGetReliveFlag(static_cast<u16>(i));
    birds += done ? 1 : 0;
  }
  /* 0.5.8: the legendary homes (unown_field.cpp) and their chains. Not tied to the GBA game in the slot: only XD's story,
     the chain and the keys. Only a catch in the legendary's own battle counts (unown_field's "legend_homes" marks), so one
     traded in skips nothing. Order (kHomeIds): 0-2 Regis, 3 Latias, 4 Latios, 5 Groudon, 6 Kyogre, 7 Rayquaza, 8 Ho-Oh,
     9-11 Entei / Raikou / Suicune, 12 Mewtwo, 13 Deoxys. */
  const int homeCount = std::min(PortXD_LegendHomeCount(), 32);
  uint16_t homeRow[32] = {};
  for (int i = 0; i < homeCount; i++) {
    const auto it = w.rowOf.find(PortXD_LegendHomeNat(i));
    homeRow[i] = it != w.rowOf.end() ? static_cast<uint16_t>(it->second) : 0;
  }
  const uint32_t here = PortXD_LegendHomesCaught();
  const auto got = [&](int i) { return ((here >> i) & 1) != 0; };
  /* the keys for the Regis: a Wailord and a Relicanth in the party, both the player's own (their trainer ID) */
  bool wailord = false, relicanth = false, wailordAny = false, relicanthAny = false;  // in the party; anywhere (party or PC)
  if (const Hero* hero = static_cast<const Hero*>(savedataGetStatus(nullptr, 2))) {
    const u32 me = hero->getHeroRnd();
    const auto rowOfNat = [&](int nat) { const auto it = w.rowOf.find(nat); return it != w.rowOf.end() ? it->second : -1; };
    const int wRow = rowOfNat(321), rRow = rowOfNat(369);
    const auto own = [&](void* rec, bool party) {
      if (rec == nullptr || !(pokemonCheckValid(rec) & 0xFF) || pokemonBiosGetCatchTrainerRnd(rec) != me) return;
      const int sp = pokemonBiosGetPokemonDataId(rec);
      if (sp == wRow) wailordAny = true, wailord |= party;
      if (sp == rRow) relicanthAny = true, relicanth |= party;
    };
    for (int slot = 0; slot < 6; slot++) own(reinterpret_cast<void*>(heroGetStatus(nullptr, 3, static_cast<u16>(slot))), true);
    constexpr size_t kBoxBytes = 20 + 30 * 0xC4;  // the PC: 8 boxes of 30 (as pokedex_data.cpp reads them)
    if (uint8_t* base = static_cast<uint8_t*>(savedataGetStatus(nullptr, 3)))
      for (int box = 0; box < 8; box++)
        for (int i = 0; i < 30; i++) own(base + static_cast<size_t>(box) * kBoxBytes + 20 + static_cast<size_t>(i) * 0xC4, false);
  }
  bool lugia = false;
  if (const auto it = w.rowOf.find(249); it != w.rowOf.end())
    for (uint32_t i = 1; i < darkPokemonList_number && i < 512 && !lugia; i++)
      lugia = darkPokemonList[i] == it->second && darkPokemonBiosGetReliveFlag(static_cast<u16>(i));
  const bool afterKeyLair = PortXD_StoryStep(10, nullptr, nullptr) == 1, afterStory = PortXD_StoryStep(13, nullptr, nullptr) == 1;
  w.relicanth = !w.xg && w.legends && wailordAny && !relicanthAny && w.rowOf.count(369) != 0;
  /* the two Johto starters not picked visit their Poke Spots, with or without a GBA game, until caught */
  const int jpick = JohtoPick();
  for (int j = 0; j < 3; j++)
    w.jstarter[kJohtoSpot[j]] = !w.xg && jpick != 0 && kJohto[j] != jpick && w.rowOf.count(kJohto[j]) && !hasCaught(kJohto[j]) ? kJohto[j] : 0;
  uint32_t live = 0;
  const auto unlock = [&](int i, bool yes) { if (yes) live |= 1u << i; };
  if (!w.xg && w.legends) {
    for (int i : {0, 1, 2}) unlock(i, afterKeyLair && wailord && relicanth);
    for (int i : {3, 4}) unlock(i, afterStory && got(0) && got(1) && got(2));
    unlock(5, got(3));
    unlock(6, got(4));
    unlock(7, got(5) && got(6));
    unlock(8, afterStory && birds >= 3);
    for (int i : {9, 10, 11}) unlock(i, got(8));
    unlock(12, got(9) && got(10) && got(11) && lugia);
    bool all = true;
    for (int i = 0; i < 13; i++) all &= got(i);
    unlock(13, all);
  }
  const uint32_t chainLive = live;  // unlocked by the chains
  if (sKitRumor >= 0 && sKitRumor < homeCount && !w.xg) live |= 1u << sKitRumor;  // the test kit: even if caught already
  PortXD_LegendHomes(homeRow, live & ~(sKitRumor >= 0 ? here & ~(1u << sKitRumor) : here));
  if (sKitRumor >= 0 && got(sKitRumor)) PortXD_LegendHomesSetCaught(here & ~(1u << sKitRumor));  // forced: back for another test
  /* Duking's letter for each unlocked legendary, as real mail in the P★DA (pda_mail.cpp), once */
  if (w.pdamail && !w.xg)
    for (int i = 0; i < homeCount; i++)
      if ((((chainLive >> i) & 1) && !got(i)) || i == sKitRumor) PortXD_MailDeliver(i);  // the test kit's unlock sends its letter too
  /* 0.5.9: Kaminko's letter (Complete Pokedex, after the story, a fossil never had): come to the manor */
  {
    const engine::settings::Registry& reg = engine::settings::Global();
    const size_t ci = reg.Find("gameplay.complete_dex");
    xd::fossils::SetComplete(!w.xg && ci != engine::settings::kNoSetting && reg.ValueOf(ci).i != 0);
  }
  if (w.pdamail && !w.xg && xd::fossils::WantsLetter()) PortXD_MailDeliver(xd::pdamail::Count() - 1);
  /* rumors (the companion: SPECIAL page, Duking's mail on Home): one per home */
  std::string rumors;
  for (int i = 0; i < homeCount && i < kHomeIdCount; i++) {
    const int nat = PortXD_LegendHomeNat(i);
    const bool isLive = ((live >> i) & 1) && !got(i);
    for (int k = 0; k < 4; k++)
      if (kRumors[k].nat == nat && isLive && w.rumor < 0) w.rumor = k, w.force = sKitRumor == i;
    rumors += std::string(i ? "," : "") + "{\"id\":\"" + kHomeIds[i] + "\",\"nat\":" + JNum(nat) + ",\"row\":" + JNum(homeRow[i]) + ",\"live\":" + (isLive ? "1" : "0") +
              ",\"caught\":" + (got(i) ? "1" : "0") + ",\"test\":" + (sKitRumor == i ? "1" : "0") + ",\"birds\":" + JNum(birds) + ",\"story\":" + (afterStory ? "1" : "0") +
              ",\"keylair\":" + (afterKeyLair ? "1" : "0") + ",\"keys\":" + JNum((wailord ? 1 : 0) + (relicanth ? 2 : 0)) + "}";
  }
  /* gifts: Jirachi (Mt. Battle's 100 in one run), Mew (every Pokemon XD itself gives, caught), Celebi (every Shadow Pokemon purified) */
  std::set<u16> gives;
  std::vector<u16> starters;
  XdGives(w, gives, starters);
  int mewHave = 0;
  for (u16 row : gives) mewHave += caught.count(row) ? 1 : 0;
  bool starter = false;
  for (u16 row : starters) starter = starter || caught.count(row) != 0;
  const int mewNeed = static_cast<int>(gives.size()) + (starters.empty() ? 0 : 1);
  mewHave += starter ? 1 : 0;
  /* Celebi: every story Shadow Pokemon purified, the count XD's own extra ending reads (More Shadow Pokemon's Mt. Battle extras
     have achievements of their own and are left out) */
  const int shadowAll = v[2] > 0 ? v[2] : 0, shadowPur = v[3] > 0 ? v[3] : 0;
  const int have[kGiftCount] = {v[12] == 1 && afterStory ? 1 : 0,  // Jirachi: post-game only, like the legendaries
                                 mewHave, shadowPur, afterKeyLair ? 1 : 0}, need[kGiftCount] = {1, mewNeed, shadowAll, 1};
  bool ready[kGiftCount];
  for (int k = 0; k < kGiftCount; k++) ready[k] = !w.xg && ((need[k] > 0 && have[k] >= need[k]) || ((sKitGift >> k) & 1));
  /* a gift the page asked for: given only in the field (no battle, menu or message box) */
  std::string wait;
  if (asked) {
    std::string line;
    {
      std::ifstream f(req);
      std::getline(f, line);
    }
    char id[16] = {};
    long nonce = 0;
    const bool parsed = std::sscanf(line.c_str(), "%15[a-z],%ld", id, &nonce) == 2;
    const int32_t win = windowGetActiveID();
    const bool safe = quiet && win == 0 && !PortMenu_Active() && !PortMenu_Pending() && !PortXD_PcTradeBusy();
    int k = -1;
    for (int i = 0; i < kGiftCount && parsed; i++)
      if (std::strcmp(id, kGifts[i].id) == 0) k = i;
    const int32_t floorNow = GSfloorGetCurrent();
    std::string msg;
    bool ok = false, done = true;
    if (k < 0) msg = "That gift request could not be read.";
    else if (w.xg) msg = "Mystery Gifts are off on Pokémon XG.";
    else if (sGiftsGot & (1u << k)) msg = "This save already received it.";
    else if (!ready[k]) msg = "Not unlocked yet.";
    else if (k == 3 && !(floorNow >= 0x90 && floorNow <= 0xA2)) msg = "Go to Gateon Port to receive it.";
    else if (!safe) done = false, wait = "Waiting for you to stand still in the field…";
    else {
      const auto it = w.rowOf.find(kGifts[k].nat);
      const int32_t r = it == w.rowOf.end() ? -3 : PortXD_GiftPokemon(it->second, kGifts[k].level, 0, 0, 0, 0, 0);
      ok = r >= 0 || r == -1;
      if (ok) sGiftsGot = static_cast<uint8_t>(sGiftsGot | (1u << k));
      msg = r >= 0 ? "It joined your party. Save your game to keep it."
            : r == -1 ? "Your party is full, so it went to your PC. Save your game to keep it."
            : r == -2 ? "There's no room in your party or your PC. Make some room, then try again."
                      : "The game could not make this Pokémon.";
      std::fprintf(stderr, "[companion] Mystery Gift %s: %s (%d)\n", kGifts[k].id, ok ? "given" : "not given", r);
    }
    if (done) {
      fs::remove(req, ec);
      sGiftResult = "{\"n\":" + std::to_string(nonce) + ",\"ok\":" + (ok ? "1" : "0") + ",\"msg\":" + JsonString(msg) + "}";
    }
  }
  /* an item reward the page asked for: in the field, like the gifts; the page only offers it once the achievement is unlocked */
  if (claimAsked) {
    std::string line;
    {
      std::ifstream f(claimReq);
      std::getline(f, line);
    }
    char id[20] = {};
    long nonce = 0;
    const bool parsed = std::sscanf(line.c_str(), "%16[A-Za-z0-9],%ld", id, &nonce) == 2;
    const bool safe = quiet && windowGetActiveID() == 0 && !PortMenu_Active() && !PortMenu_Pending() && !PortXD_PcTradeBusy();
    int k = -1, pick = 0;
    for (int i = 0; i < kClaimCount && parsed; i++)
      if (std::strcmp(id, kClaims[i].ach) == 0) k = i;
    /* Hero of Orre: storyendc / storyendy / storyendt */
    if (k < 0 && parsed && std::strlen(id) == 9 && std::strncmp(id, "storyend", 8) == 0)
      for (int j = 0; j < 3; j++)
        if (id[8] == kJohtoKey[j])
          for (int i = 0; i < kClaimCount; i++)
            if (kClaims[i].nat == -1) k = i, pick = kJohto[j];
    const bool mon = k >= 0 && kClaims[k].nat != 0;
    const int nat = k < 0 ? 0 : kClaims[k].nat == -1 ? pick : kClaims[k].nat;
    const bool fossil = k >= 0 && kClaims[k].fossil >= 0;
    const ItemFound* item = k >= 0 && !mon && !fossil ? FindItem(kClaims[k].item) : nullptr;
    const auto rowIt = w.rowOf.find(nat);
    std::string msg;
    bool ok = false, done = true;
    if (k < 0) msg = "That reward request could not be read.";
    else if (w.xg) msg = "Rewards are off on Pokémon XG.";
    else if (sClaimed.count(kClaims[k].ach)) msg = "This save already claimed it.";
    else if (mon && nat == 0) msg = "Pick one of the three first.";
    else if (mon && rowIt == w.rowOf.end()) msg = "This game has no " + std::string(kClaims[k].item) + ".";
    else if (!mon && !fossil && item == nullptr) msg = "This game has no item called " + std::string(kClaims[k].item) + ".";
    else if (!safe) done = false, wait = "Waiting for you to stand still in the field…";
    else if (fossil) {
      xd::fossils::Give(kClaims[k].fossil);
      sClaimed.insert(kClaims[k].ach);
      ok = true;
      msg = std::string(kClaims[k].item) + " is yours. Kaminko can revive it: talk to him at his manor. Save your game to keep it.";
      std::fprintf(stderr, "[companion] reward %s: %s given\n", kClaims[k].ach, kClaims[k].item);
    } else if (mon) {
      const int32_t r = kClaims[k].shiny ? PortXD_GiftPokemonShiny(rowIt->second, kClaims[k].level) : PortXD_GiftPokemon(rowIt->second, kClaims[k].level, 0, 0, 0, 0, 0);
      ok = r >= 0 || r == -1;
      if (ok) {
        sClaimed.insert(kClaims[k].ach);
        if (kClaims[k].nat == -1) sClaimed.insert("jstarter" + std::to_string(nat)), sRewardsNow = true, sSlotNow = true;
      }
      std::string also;
      if (ok && kClaims[k].nat == -1) {
        std::string others;
        for (int j = 0; j < 3; j++)
          if (kJohto[j] != nat) others += std::string(others.empty() ? "" : " and ") + (j == 0 ? "Chikorita" : j == 1 ? "Cyndaquil" : "Totodile");
        also = " " + others + " went off to the Poké Spots: snacks will bring them out.";
      }
      msg = r >= 0 ? "It joined your party." + also + " Save your game to keep it."
            : r == -1 ? "Your party is full, so it went to your PC." + also + " Save your game to keep it."
            : r == -2 ? "There's no room in your party or your PC. Make some room, then try again."
                      : "The game could not make this Pokémon.";
      std::fprintf(stderr, "[companion] reward %s: No. %d Lv %d%s %s (%d)\n", kClaims[k].ach, nat, kClaims[k].level, kClaims[k].shiny ? " shiny" : "", ok ? "given" : "not given", r);
    } else {
      const int32_t left = heroItemAddItemDataId(nullptr, item->id, static_cast<uint32_t>(kClaims[k].count), -1);
      ok = left == 0;
      if (ok) sClaimed.insert(kClaims[k].ach);
      const std::string what = (kClaims[k].count > 1 ? std::to_string(kClaims[k].count) + " × " : std::string()) + item->name;
      msg = ok ? what + " went to your Bag. Save your game to keep it."
            : left > 0 ? "Your Bag has no room for " + what + ". Make some room, then try again."
                       : "The game could not give " + item->name + ".";
      std::fprintf(stderr, "[companion] reward %s: %s x%d %s (%d left)\n", kClaims[k].ach, item->name.c_str(), kClaims[k].count, ok ? "given" : "not given", left);
    }
    if (done && !ok) std::fprintf(stderr, "[companion] reward %s: %s\n", id, msg.c_str());
    if (!done) {
      static std::string lastWait;
      if (lastWait != id) lastWait = id, std::fprintf(stderr, "[companion] reward %s: waiting (%s; window %d, port menu %s%s%s)\n", id,
                                                     quiet ? "standing still in the field" : sQuietWhy.c_str(), static_cast<int>(windowGetActiveID()),
                                                     PortMenu_Active() ? "open" : "closed", PortMenu_Pending() ? ", a menu is pending" : "",
                                                     PortXD_PcTradeBusy() ? ", a PC trade is busy" : "");
    }
    if (done) {
      fs::remove(claimReq, ec);
      sClaimResult = "{\"n\":" + std::to_string(nonce) + ",\"ok\":" + (ok ? "1" : "0") + ",\"msg\":" + JsonString(msg) + "}";
    }
  }
  std::string items;
  /* [ach, name, count, found, claimed, nat, level, shiny, row, picked]; nat -1 is the Johto pick (picked: its Pokedex number, 0 before) */
  for (int k = 0; k < kClaimCount; k++) {
    const int nat = kClaims[k].nat == -1 ? JohtoPick() : kClaims[k].nat;
    const bool mon = kClaims[k].nat != 0;
    const bool fossil = kClaims[k].fossil >= 0;
    const ItemFound* item = mon || fossil ? nullptr : FindItem(kClaims[k].item);
    const int row = nat > 0 && w.rowOf.count(nat) ? w.rowOf.at(nat) : 0;
    const bool found = fossil || (mon ? (kClaims[k].nat == -1 || row != 0) : item != nullptr);
    items += std::string(k ? "," : "") + "[\"" + kClaims[k].ach + "\"," + JsonString(item != nullptr ? item->name : std::string(kClaims[k].item)) + "," +
             JNum(kClaims[k].count) + "," + (found ? "1" : "0") + "," + (sClaimed.count(kClaims[k].ach) ? "1" : "0") + "," + JNum(kClaims[k].nat) + "," +
             JNum(kClaims[k].level) + "," + (kClaims[k].shiny ? "1" : "0") + "," + JNum(row) + "," + JNum(kClaims[k].nat == -1 ? nat : 0) + "]";
  }
  /* the GBA guests caught (for the slot achievements): in all, rare ones, games with one, and the most complete game */
  int guestAll = 0, guestRare = 0, gamesWith = 0, bestHave = 0, bestNeed = 0, bestGame = -1;
  for (int g = 0; g < 5; g++) {
    int have = 0, need = 0;
    for (int sp = 0; sp < 3; sp++)
      for (int x : kSlotGames[g].spots[sp]) {
        if (x == 0) break;
        const int nat = x % R_;
        if (!w.rowOf.count(nat)) continue;
        need++;
        if (!hasCaught(nat)) continue;
        have++;
        guestAll++;
        guestRare += x >= R_ ? 1 : 0;
      }
    gamesWith += have > 0 ? 1 : 0;
    if (need > 0 && (bestGame < 0 || have * bestNeed > bestHave * need)) bestHave = have, bestNeed = need, bestGame = g;
  }
  const int rumorsCaught = __builtin_popcount(PortXD_LegendHomesCaught());  // legendaries caught at their homes
  const std::string guests = "{\"all\":" + JNum(guestAll) + ",\"rare\":" + JNum(guestRare) + ",\"games\":" + JNum(gamesWith) + ",\"best\":[" + JNum(bestHave) + "," +
                             JNum(bestNeed) + "," + JsonString(bestGame >= 0 ? kSlotGames[bestGame].name : "") + "],\"rumors\":" + JNum(rumorsCaught) + "}";
  std::string gifts;
  for (int k = 0; k < kGiftCount; k++)
    gifts += std::string(k ? "," : "") + "{\"id\":\"" + kGifts[k].id + "\",\"nat\":" + JNum(kGifts[k].nat) +
             ",\"row\":" + JNum(w.rowOf.count(kGifts[k].nat) ? w.rowOf[kGifts[k].nat] : 0) + ",\"level\":" + JNum(kGifts[k].level) +
             ",\"have\":" + JNum(have[k]) + ",\"need\":" + JNum(need[k]) + ",\"ready\":" + (ready[k] ? "1" : "0") +
             ",\"got\":" + ((sGiftsGot >> k) & 1 ? "1" : "0") + "}";
  sWorld = w;
  const std::string t = "window.XDRewards&&XDRewards({\"on\":" + std::string(w.xg ? "0" : "1") + ",\"slot\":" + JsonString(w.game >= 0 ? kSlotGames[w.game].name : "") +
                        ",\"setting\":" + (w.setting ? "1" : "0") + ",\"gifts\":[" + gifts + "],\"rumors\":[" + rumors + "],\"wait\":" + JsonString(wait) +
                        ",\"res\":" + (sGiftResult.empty() ? "null" : sGiftResult) + ",\"items\":[" + items + "],\"claim\":" +
                        (sClaimResult.empty() ? "null" : sClaimResult) + ",\"guests\":" + guests + ",\"test\":" + (sKitGift || sKitRumor >= 0 ? "1" : "0") + "});\n";
  static std::string last;
  if (t != last && WriteWhole(sFolder / "rewards.js", t)) last = t;
}

void SlotTick(int tick) {
  if ((tick % 600 != 450 && !sSlotNow) || PortXD_SpotGuestRows() != 2 || !sWorld.ok) return;
  sSlotNow = false;
  static std::vector<u32> original[3];
  static u8 guestLv[3][2][2];
  static bool haveLv[3] = {false, false, false};
  static int lastGame = -2;
  const RewardWorld& w = sWorld;
  const bool rom = w.game >= 0;
  const bool on = w.setting && rom && w.boss && !w.xg;
  /* what XD already gives (Shadow Pokemon, the spots' own rows): those are never guests */
  std::set<int> inXd;
  for (uint32_t i = 1; i < darkPokemonList_number && i < 512; i++)
    if (darkPokemonList[i] != 0 && darkPokemonList[i] < *pokemon_data_number) inXd.insert(pokemon_data[darkPokemonList[i]].numPokemon);
  for (int sp = 0; sp < 3; sp++) {
    uint32_t count = 0;
    auto* rows = static_cast<SpotRowView*>(PortXD_SpotList(sp, &count));
    if (rows == nullptr || count < 3 || count > 64) continue;
    for (uint32_t k = 0; k + 2 < count; k++)
      if (rows[k].id < *pokemon_data_number) inXd.insert(pokemon_data[rows[k].id].numPokemon);
  }
  const int day = LocalDay();
  std::string spots;
  int rumorSpot = -1, rumorNat = 0;
  for (int sp = 0; sp < 3; sp++) {
    uint32_t count = 0;
    auto* rows = static_cast<SpotRowView*>(PortXD_SpotList(sp, &count));
    if (rows == nullptr || count < 3 || count > 64) {
      spots += std::string(spots.empty() ? "" : ",") + "[]";
      continue;
    }
    const uint32_t natives = count - 2;
    if (original[sp].size() != natives) {
      original[sp].clear();
      for (uint32_t k = 0; k < natives; k++) original[sp].push_back(rows[k].prob);
    }
    if (!haveLv[sp]) {
      for (int g = 0; g < 2; g++) guestLv[sp][g][0] = rows[natives + g].minLevel, guestLv[sp][g][1] = rows[natives + g].maxLevel;
      haveLv[sp] = true;
    }
    /* today's two guests: a rare one about one day in four */
    int pick[2] = {0, 0};
    if (on) {
      std::vector<int> common, rare;
      for (int x : kSlotGames[w.game].spots[sp]) {
        if (x == 0) break;
        const int nat = x % R_;
        if (inXd.count(nat) || !w.rowOf.count(nat)) continue;
        (x >= R_ ? rare : common).push_back(nat);
      }
      uint32_t h = static_cast<uint32_t>(day) * 2654435761u ^ static_cast<uint32_t>(sp + 1) * 40503u ^ static_cast<uint32_t>(w.game + 7) * 2246822519u;
      h ^= h >> 15, h *= 2246822519u, h ^= h >> 13;
      if (!common.empty()) {
        pick[0] = common[h % common.size()];
        if (!rare.empty() && (h >> 8) % 4 == 0) pick[1] = rare[(h >> 12) % rare.size()];
        else if (common.size() >= 2) pick[1] = common[(h % common.size() + 1 + (h >> 16) % (common.size() - 1)) % common.size()];
      } else if (!rare.empty()) {
        pick[0] = rare[h % rare.size()];
      }
    }
    /* 0.5.8: Relicanth, the second key for the Regis, comes to the Oasis's snacks every time once the player has a Wailord
       of their own, until they catch a Relicanth of their own (in place of the old rumor's takeover of the snack tray) */
    /* 0.5.8: a Johto starter the player didn't pick takes a guest place here (the second one), GBA game or not */
    if (w.jstarter[sp] != 0) (pick[0] == 0 ? pick[0] : pick[1]) = w.jstarter[sp];
    const bool rumorHere = sp == 1 && w.relicanth;
    const bool live = pick[0] != 0;
    u32 total = 0;
    for (u32 p : original[sp]) total += p;
    const int guests = live ? (pick[1] != 0 ? 2 : 1) : 0;
    const u32 share = 100 - 5 * static_cast<u32>(guests);
    u32 given = 0;
    for (uint32_t k = 0; k < natives; k++) {
      u32 p = original[sp][k];
      if (rumorHere) p = 0;
      else if (guests > 0 && total > 0) p = static_cast<u32>((static_cast<uint64_t>(p) * share + total / 2) / total);
      rows[k].prob = p, given += p;
    }
    if (!rumorHere && guests > 0 && total > 0 && given != share) { // rounding: the largest native takes the difference
      uint32_t big = 0;
      for (uint32_t k = 1; k < natives; k++)
        if (rows[k].prob > rows[big].prob) big = k;
      rows[big].prob = static_cast<u32>(static_cast<int>(rows[big].prob) + static_cast<int>(share) - static_cast<int>(given));
    }
    for (int g = 0; g < 2; g++) {
      SpotRowView& row = rows[natives + g];
      row.minLevel = guestLv[sp][g][0], row.maxLevel = guestLv[sp][g][1];
      if (rumorHere) {
        if (g == 0) {
          row.id = static_cast<u16>(w.rowOf.at(369));
          row.minLevel = 30, row.maxLevel = 35;
          row.prob = 100;
          rumorSpot = sp, rumorNat = 369;
        } else {
          row.prob = 0;
        }
        continue;
      }
      if (live && pick[g] != 0) row.id = w.rowOf.at(pick[g]);
      row.prob = live && pick[g] != 0 ? 5 : 0;
    }
    spots += std::string(spots.empty() ? "" : ",") + "[" + JNum(rumorHere ? 0 : pick[0]) + "," + JNum(rumorHere ? 0 : pick[1]) + "]";
  }
  if (w.game != lastGame) std::fprintf(stderr, "[companion] GBA game in the slot: %s (%s)\n", rom ? kSlotGames[w.game].name : "none", on ? "on" : "off");
  lastGame = w.game;
  const std::string why = !w.setting ? "setting" : w.xg ? "xg" : !rom ? "rom" : !w.boss ? "story" : "";
  const std::string t = "window.XDSlot&&XDSlot({\"on\":" + std::string(on ? "1" : "0") + ",\"why\":\"" + why + "\",\"game\":" +
                        JsonString(rom ? kSlotGames[w.game].name : "") + ",\"day\":" + JNum(day) + ",\"spots\":[" + spots + "],\"rumor\":[" + JNum(rumorSpot) + "," +
                        JNum(rumorNat) + "]});\n";
  static std::string last;
  if (t != last && WriteWhole(sFolder / "slot.js", t)) last = t;
}
/* ---- XD's own PC-box icons (0.5.0), read from the player's disc: poke_dance.fsys, one file per picture (normal and shiny,
   cgData.pokebodyId), a 64 x 192 texture of three 64 x 64 frames. Written as faces/<row>_icon.png and <row>_icon_shiny.png
   for the companion's party, Strategy Memo and Mystery Gift screens. Nothing of the game in the app. */
struct IconState {
  int state = 0; // 0 not tried, 1 open, 2 no archive, 3 done
  std::vector<uint8_t> bytes;
  FsysArchive fsys{};
  u16 next = 1;
  int made = 0, have = 0, failed = 0;
  std::string note;
};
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

/* ---- the test kit (0.5.0): a TEST page on the companion, only with the developer menu on (system.dev_menu). It changes the
   loaded save through the developer menu's own actions (story points, flags, Pokemon), so test on a spare save. The gift and
   rumor overrides last this session only. companion_kit.txt: "nonce verb args"; kit.js tells the page. */
/* ---- the test kit's room survey (overworld Unown spots, 2026-12): warps through the rooms of the areas below, one by one,
   and notes each room's entrances (position and facing) as the game lists them. Spots for the Unown are picked from these.
   The notes go to survey.js (the page adds them to SAVE A REPORT) and to the log as "[survey]". */
struct SurveyState {
  bool on = false;
  std::vector<uint32_t> rooms;
  size_t next = 0;
  uint32_t waiting = 0, home = 0;
  int since = 0, wait = 0, skips = 0;
  uint32_t skipRoom = 0;
  std::string text;
  bool written = true;
};
SurveyState sSurvey;
const char* const kSurveyAreas[] = {"outskirt", "hq lab", "gateon", "agate", "cipher lab", "pyrite", "rock", "oasis", "cave",
                                    "phenac", "kaminko", "snagem", "realgam", "key lair", "colosseum", "citadark"};
std::string Lower(std::string t) {
  for (char& c : t) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  return t;
}
/* survey_notes.txt in the companion folder keeps the rooms noted ("0x..: ...") and the rooms to leave out ("bad 0x..")
   across restarts: a run that had to stop goes on where the last one stopped */
void SurveyKeep(const std::string& line) {
  std::ofstream f(sFolder / "survey_notes.txt", std::ios::app);
  f << line << "\n";
}
void SurveyNote(const std::string& line) {
  if (line.rfind("0x", 0) == 0 && line.find(" skipped") == std::string::npos) SurveyKeep(line);
  sSurvey.text += line + "\n";
  sSurvey.written = false;
  std::fprintf(stderr, "[survey] %s\n", line.c_str());
}
void SurveyStart() {
  SurveyState& sv = sSurvey;
  sv = SurveyState{};
  sv.home = static_cast<uint32_t>(GSfloorGetCurrent());
  std::string all, earlier;
  std::set<uint32_t> done;
  {
    std::ifstream f(sFolder / "survey_notes.txt");
    std::string line;
    while (f && std::getline(f, line)) {
      unsigned id = 0;
      if (std::sscanf(line.c_str(), "bad 0x%X", &id) == 1 || std::sscanf(line.c_str(), "0x%X", &id) == 1) done.insert(id);
      if (line.rfind("0x", 0) == 0) earlier += line + "\n";
    }
  }
  for (uint32_t id = 1; id < 0x400; id++) {
    const uint8_t* fd = static_cast<const uint8_t*>(floorDataBiosGetPtr(id));
    if (fd == nullptr) continue;
    const u32 key = floorGetPlaceName(id);
    const std::string place = key != 0 ? Utf8Of(GSmsgGetGSchar(key)) : std::string();
    char b[96];
    std::snprintf(b, sizeof b, "room 0x%X area %u kind %u: ", id, fd[0], fd[1]);
    all += b + (place.empty() ? std::string("-") : place) + "\n";
    const std::string low = Lower(place);
    /* kind 1 = the rooms you walk in; kind 2 are scene rooms (story events), left out, except the Orre Colosseum */
    if (fd[1] != 1 && low.find("colosseum") == std::string::npos) continue;
    if (done.count(id)) continue; // noted by an earlier run, or left out
    for (const char* a : kSurveyAreas)
      if (!place.empty() && low.find(a) != std::string::npos) {
        sv.rooms.push_back(id);
        break;
      }
  }
  sv.on = !sv.rooms.empty();
  sv.text = "ROOMS\n" + all + (earlier.empty() ? std::string() : "EARLIER RUNS\n" + earlier) + "SURVEY (" + std::to_string(sv.rooms.size()) + " rooms)\n";
  sv.written = false;
  std::fprintf(stderr, "[survey] %zu rooms to visit, starting from 0x%X\n", sv.rooms.size(), static_cast<unsigned>(sv.home));
}
/* each frame while on: warp to the next room, wait for it (up to 10 s), note its entrances, go on; at the end, home */
void SurveyTick(int tick) {
  SurveyState& sv = sSurvey;
  if ((!sv.written || (sv.on && tick % 60 == 29)) && tick % 30 == 29) {
    std::string t = "window.XDSurvey&&XDSurvey(" + JsonString(sv.text) + "," + (sv.on ? "1" : "0") + "," + JNum(static_cast<int>(sv.next)) + "," +
                    JNum(static_cast<int>(sv.rooms.size())) + "," + JNum(static_cast<int>(sv.waiting)) + "," + JNum(sv.wait / 60) + ");\n";
    if (WriteWhole(sFolder / "survey.js", t)) sv.written = true;
  }
  if (!sv.on) return;
  if (fightIsFight() != 0) {
    SurveyNote("stopped: a battle started");
    sv.on = false;
    return;
  }
  const uint32_t cur = static_cast<uint32_t>(GSfloorGetCurrent());
  if (sv.waiting == 0) {
    if (sv.next >= sv.rooms.size()) {
      SurveyNote("done");
      sv.on = false;
      if (sv.home != 0) PortXD_DevKitAction(("warp " + std::to_string(sv.home) + " 0").c_str());
      return;
    }
    sv.waiting = sv.rooms[sv.next++];
    sv.since = 0, sv.wait = 0;
    if (!PortXD_DevKitAction(("warp " + std::to_string(sv.waiting) + " 0").c_str())) {
      SurveyNote("stopped: the developer menu is off");
      sv.on = false;
    }
    return;
  }
  sv.wait++;
  sv.since = cur == sv.waiting ? sv.since + 1 : 0;
  if (sv.since >= 90) { // in the room for 1.5 s: note its entrances
    const u32 key = floorGetPlaceName(cur);
    std::string line = "0x" + [&] { char b[12]; std::snprintf(b, sizeof b, "%X", static_cast<unsigned>(cur)); return std::string(b); }() + " " +
                       (key != 0 ? Utf8Of(GSmsgGetGSchar(key)) : std::string("-")) + ":";
    for (uint32_t i = 0; i < 64; i++) {
      float pos[3] = {}, ang = 0.f;
      if (!floorDataBiosGetPosListData(i, pos, &ang)) break;
      char b[80];
      std::snprintf(b, sizeof b, " [%u %.1f %.1f %.1f %.2f]", static_cast<unsigned>(i), pos[0], pos[1], pos[2], ang);
      line += b;
    }
    SurveyNote(line);
    sv.waiting = 0, sv.skips = 0;
  } else if (sv.wait > 360 && GSfloorIsFloorPushed()) {
    /* a story scene took over (a room put on top of the room, like the Hexagon Brothers' scenes): every warp is refused
       until it ends, so stop here */
    SurveyNote("stopped: a story scene started (in 0x" + [&] { char b[12]; std::snprintf(b, sizeof b, "%X", static_cast<unsigned>(cur)); return std::string(b); }() +
               "). Finish the scene, or run the survey on a post-game save.");
    sv.on = false;
  } else if (sv.wait > 360) {
    SurveyNote("0x" + [&] { char b[12]; std::snprintf(b, sizeof b, "%X", static_cast<unsigned>(sv.waiting)); return std::string(b); }() + " skipped (no warp in 6 s; now in 0x" +
               [&] { char b[12]; std::snprintf(b, sizeof b, "%X", static_cast<unsigned>(cur)); return std::string(b); }() + ")");
    /* three skips in a row in the same room: the game stopped taking warps there (Mt. Battle did that), so stop */
    sv.skips = sv.skipRoom == cur ? sv.skips + 1 : 1;
    sv.skipRoom = cur;
    if (sv.skips >= 3) {
      /* leave this room's whole place out of later runs (Mt. Battle and the S.S. Libra did this) */
      const u32 key = floorGetPlaceName(cur);
      std::string left;
      for (uint32_t id = 1; id < 0x400 && key != 0; id++)
        if (floorGetPlaceName(id) == key) SurveyKeep("bad 0x" + [&] { char b[12]; std::snprintf(b, sizeof b, "%X", static_cast<unsigned>(id)); return std::string(b); }()), left = Utf8Of(GSmsgGetGSchar(key));
      SurveyNote("stopped: warps stopped working in this room. Restart the game and start the survey again: it goes on from here and leaves out " +
                 (left.empty() ? std::string("this room") : left) + ".");
      sv.on = false;
    }
    sv.waiting = 0;
  }
}


/* ---- the test kit's MAP UNOWN ROOMS (2026-12): warps to each room an Unown stands in and records where you can walk, from
   the game's own collision data (GScolsys2WalkGetHeight: the ground under a point), on a grid around the room's entrances.
   Each room becomes one line of unown_maps.txt in the companion folder, which SAVE A REPORT adds; rooms already there are
   left out (a run that had to stop goes on). Line: MAP 0x77 x0 z0 cell nx nz yref | entrances | base64(zlib(grid)), the grid
   one byte per cell, row by row (z from z0 up): 0 no ground, 1 ground with a wall or object on it, else 128 + (ground height
   nearest yref - yref) / 2 (2..255). MAP2 (0.5.7.2): the walk mesh alone (MAP, 0.5.7.1) has no buildings, which are the
   room's hit models, so each ground cell is also tested against them (GScolsys2HitCollision, a ball at waist height). */
struct MapRun {
  bool on = false;
  std::vector<uint32_t> rooms;
  size_t next = 0;
  uint32_t waiting = 0, home = 0;
  int since = 0, wait = 0, skips = 0;
  uint32_t skipRoom = 0;
  bool raster = false;
  float x0 = 0, z0 = 0, cell = 2, yref = 0;
  int nx = 0, nz = 0, row = 0;
  std::vector<uint8_t> grid;
  std::string entr;
  std::string text;
  int mapped = 0;
  bool written = true;
};
MapRun sMaps;
std::string Base64(const uint8_t* d, size_t n) {
  static const char* k = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
  std::string o;
  o.reserve((n + 2) / 3 * 4);
  for (size_t i = 0; i < n; i += 3) {
    const uint32_t v = (static_cast<uint32_t>(d[i]) << 16) | (i + 1 < n ? static_cast<uint32_t>(d[i + 1]) << 8 : 0) | (i + 2 < n ? d[i + 2] : 0);
    o += k[(v >> 18) & 63];
    o += k[(v >> 12) & 63];
    o += i + 1 < n ? k[(v >> 6) & 63] : '=';
    o += i + 2 < n ? k[v & 63] : '=';
  }
  return o;
}
std::string Hex(uint32_t v) {
  char b[12];
  std::snprintf(b, sizeof b, "%X", static_cast<unsigned>(v));
  return b;
}
void MapNote(const std::string& line) {
  sMaps.text += line + "\n";
  sMaps.written = false;
  std::fprintf(stderr, "[maps] %s\n", line.c_str());
}
std::set<uint32_t> MapsDone() {
  std::set<uint32_t> done;
  std::ifstream f(sFolder / "unown_maps.txt");
  std::string line;
  unsigned id = 0;
  while (f && std::getline(f, line))
    if (std::sscanf(line.c_str(), "MAP2 0x%X", &id) == 1) done.insert(id);
  return done;
}
void MapStart() {
  MapRun& mr = sMaps;
  mr = MapRun{};
  mr.home = static_cast<uint32_t>(GSfloorGetCurrent());
  const std::set<uint32_t> done = MapsDone();
  std::vector<uint32_t> last;  // Mt. Battle and the S.S. Libra: warps stopped working there in the survey, so they go last
  int room = 0, ent = 0;
  char c = 0;
  for (int i = 0; PortXD_UnownSpot(i, &room, &ent, &c); i++) {
    const uint32_t id = static_cast<uint32_t>(room);
    if (done.count(id) || std::find(mr.rooms.begin(), mr.rooms.end(), id) != mr.rooms.end() || std::find(last.begin(), last.end(), id) != last.end()) continue;
    (id == 0x0D || id == 0x24 ? last : mr.rooms).push_back(id);
  }
  /* 0.5.8 legendaries in the field: the rest of Agate Village (the Relic Stone) and the walkable floors of Realgam Tower;
     the other rooms they may use (Pyrite, Gateon, Phenac, Outskirt, Cipher Lab, Citadark, the Poké Spots) are Unown rooms */
  for (uint32_t id : {0x7Du, 0x7Eu, 0x7Fu, 0x80u, 0x81u, 0x82u, 0x83u, 0x85u, 0x86u, 0x87u, 0x39u, 0x3Au, 0x3Bu, 0x3Cu, 0x3Du})
    if (!done.count(id) && std::find(mr.rooms.begin(), mr.rooms.end(), id) == mr.rooms.end()) mr.rooms.push_back(id);
  std::sort(last.begin(), last.end(), [](uint32_t a, uint32_t b) { return a == 0x24 && b != 0x24; });  // the S.S. Libra, then Mt. Battle
  mr.rooms.insert(mr.rooms.end(), last.begin(), last.end());
  mr.mapped = static_cast<int>(done.size());
  mr.on = !mr.rooms.empty();
  mr.text = "MAP UNOWN ROOMS: " + std::to_string(done.size()) + " mapped earlier, " + std::to_string(mr.rooms.size()) + " to go\n";
  mr.written = false;
}
/* the grid around the room's entrances (150 units past them), at most 400 cells a side */
void MapBegin(uint32_t cur) {
  MapRun& mr = sMaps;
  float lo[2] = {1e9f, 1e9f}, hi[2] = {-1e9f, -1e9f};
  mr.entr.clear();
  for (uint32_t i = 0; i < 64; i++) {
    float pos[3] = {}, ang = 0.f;
    if (!floorDataBiosGetPosListData(i, pos, &ang)) break;
    lo[0] = std::min(lo[0], pos[0]), hi[0] = std::max(hi[0], pos[0]);
    lo[1] = std::min(lo[1], pos[2]), hi[1] = std::max(hi[1], pos[2]);
    char b[80];
    std::snprintf(b, sizeof b, "%s[%u %.1f %.1f %.1f %.2f]", i ? " " : "", static_cast<unsigned>(i), pos[0], pos[1], pos[2], ang);
    mr.entr += b;
  }
  struct V { float x, y, z; } hero{};
  peopleGetPos(0, 0x64, &hero);
  if (lo[0] > hi[0]) lo[0] = hi[0] = hero.x, lo[1] = hi[1] = hero.z;
  mr.x0 = lo[0] - 150.f, mr.z0 = lo[1] - 150.f;
  const float span = std::max(hi[0] - lo[0], hi[1] - lo[1]) + 300.f;
  mr.cell = std::max(2.f, std::ceil(span / 400.f * 2.f) / 2.f);
  mr.nx = static_cast<int>(std::ceil((hi[0] - lo[0] + 300.f) / mr.cell));
  mr.nz = static_cast<int>(std::ceil((hi[1] - lo[1] + 300.f) / mr.cell));
  mr.yref = hero.y;
  mr.grid.assign(static_cast<size_t>(mr.nx) * mr.nz, 0);
  mr.row = 0, mr.raster = true;
  (void)cur;
}
/* a few rows a frame; true when the room is done */
bool MapRows() {
  MapRun& mr = sMaps;
  int budget = 2000;
  const float r = std::max(1.5f, mr.cell * 0.75f);
  PortXD_WalkHit hits[8];
  while (mr.row < mr.nz && budget > 0) {
    const float z = mr.z0 + (mr.row + 0.5f) * mr.cell;
    for (int x = 0; x < mr.nx; x++) {
      float p[3] = {mr.x0 + (x + 0.5f) * mr.cell, mr.yref, z};
      const int n = GScolsys2WalkGetHeight(p, hits);
      if (n <= 0) continue;
      float best = hits[0].height;
      for (int k = 1; k < n && k < 8; k++)
        if (std::fabs(hits[k].height - mr.yref) < std::fabs(best - mr.yref)) best = hits[k].height;
      const int q = static_cast<int>(std::lround((best - mr.yref) / 2.f)) + 128;
      float ball[3] = {p[0], best + r + 6.f, p[2]};
      const bool wall = GScolsys2HitCollision(ball, ball, r, nullptr);
      mr.grid[static_cast<size_t>(mr.row) * mr.nx + x] = wall ? 1 : static_cast<uint8_t>(std::clamp(q, 2, 255));
    }
    budget -= mr.nx;
    mr.row++;
  }
  return mr.row >= mr.nz;
}
void MapFinish(uint32_t cur) {
  MapRun& mr = sMaps;
  uLongf len = compressBound(static_cast<uLong>(mr.grid.size()));
  std::vector<uint8_t> z(len);
  if (compress2(z.data(), &len, mr.grid.data(), static_cast<uLong>(mr.grid.size()), 9) != Z_OK) len = 0;
  size_t ground = 0, walls = 0;
  for (uint8_t b : mr.grid) ground += b != 0, walls += b == 1;
  char head[160];
  std::snprintf(head, sizeof head, "MAP2 0x%X %.1f %.1f %.1f %d %d %.1f | ", static_cast<unsigned>(cur), mr.x0, mr.z0, mr.cell, mr.nx, mr.nz, mr.yref);
  {
    std::ofstream f(sFolder / "unown_maps.txt", std::ios::app);
    f << head << mr.entr << " | " << Base64(z.data(), len) << "\n";
  }
  const u32 key = floorGetPlaceName(cur);
  MapNote("0x" + Hex(cur) + " " + (key != 0 ? Utf8Of(GSmsgGetGSchar(key)) : std::string("-")) + ": " + std::to_string(mr.nx) + "×" + std::to_string(mr.nz) +
          " cells of " + std::to_string(static_cast<int>(mr.cell)) + ", ground in " + std::to_string(ground * 100 / std::max<size_t>(1, mr.grid.size())) + "%, walls on " +
          std::to_string(walls * 100 / std::max<size_t>(1, ground)) + "% of it");
  mr.mapped++;
  mr.raster = false;
  mr.grid.clear();
  mr.grid.shrink_to_fit();
}
/* 0.5.8: the companion's room map (Home and Map pages): the room the player is in, drawn by the page from the same scan as the
   test kit's maps (walk mesh + walls), made once per room the first time the player stands in it and kept in the companion
   folder (rooms/<id>.js); here.js says where the player is, a few times a second. Nothing from the disc is copied: it is a
   grid of "ground / wall / height" read from the room's collision data. */
struct RoomScan {
  uint32_t room = 0;
  float x0 = 0, z0 = 0, cell = 2, yref = 0;
  int nx = 0, nz = 0, row = 0;
  std::vector<uint8_t> grid;
  std::string ents;
  bool on = false;
} sRoom;
void RoomMapTick(int tick, bool quiet) {
  if (floordata == nullptr || sMaps.on) return;
  const uint32_t cur = static_cast<uint32_t>(GSfloorGetCurrent());
  if (tick % 6 == 3 && cur != 0) {  /* where the player is */
    struct { float x, y, z; } pos{}, rot{};
    peopleGetPos(0, 0x64, &pos);
    if (void* hero = peopleSearchID(reinterpret_cast<void*>(static_cast<uintptr_t>(peopleGetHumanID(0, 0x64))))) peopleBiosGetRot(hero, &rot);
    char b[160];
    std::snprintf(b, sizeof b, "window.XDHere&&XDHere({\"room\":\"%X\",\"x\":%.1f,\"z\":%.1f,\"a\":%.3f});\n", static_cast<unsigned>(cur), pos.x, pos.z, rot.y);
    static std::string last;
    if (last != b && WriteWhole(sFolder / "here.js", b)) last = b;
  }
  if (sRoom.on && sRoom.room != cur) sRoom.on = false;  // left before it was done: made again next time
  if (!sRoom.on) {
    if (!quiet || cur == 0 || fightIsFight() != 0 || tick % 30 != 17) return;
    std::error_code ec;
    if (fs::exists(sFolder / "rooms" / (Hex(cur) + ".js"), ec)) return;
    /* the grid around the room's entrances, as the test kit's MapBegin */
    float lo[2] = {1e9f, 1e9f}, hi[2] = {-1e9f, -1e9f};
    sRoom = RoomScan{};
    for (uint32_t i = 0; i < 64; i++) {
      float pos[3] = {}, ang = 0.f;
      if (!floorDataBiosGetPosListData(i, pos, &ang)) break;
      lo[0] = std::min(lo[0], pos[0]), hi[0] = std::max(hi[0], pos[0]);
      lo[1] = std::min(lo[1], pos[2]), hi[1] = std::max(hi[1], pos[2]);
      char b[48];
      std::snprintf(b, sizeof b, "%s[%.1f,%.1f]", i ? "," : "", pos[0], pos[2]);
      sRoom.ents += b;
    }
    struct { float x, y, z; } hero{};
    peopleGetPos(0, 0x64, &hero);
    if (lo[0] > hi[0]) lo[0] = hi[0] = hero.x, lo[1] = hi[1] = hero.z;
    lo[0] = std::min(lo[0], hero.x), hi[0] = std::max(hi[0], hero.x), lo[1] = std::min(lo[1], hero.z), hi[1] = std::max(hi[1], hero.z);
    sRoom.room = cur, sRoom.x0 = lo[0] - 150.f, sRoom.z0 = lo[1] - 150.f;
    const float span = std::max(hi[0] - lo[0], hi[1] - lo[1]) + 300.f;
    sRoom.cell = std::max(2.f, std::ceil(span / 400.f * 2.f) / 2.f);
    sRoom.nx = static_cast<int>(std::ceil((hi[0] - lo[0] + 300.f) / sRoom.cell));
    sRoom.nz = static_cast<int>(std::ceil((hi[1] - lo[1] + 300.f) / sRoom.cell));
    sRoom.yref = hero.y;
    sRoom.grid.assign(static_cast<size_t>(sRoom.nx) * sRoom.nz, 0);
    sRoom.on = true;
    return;
  }
  if (fightIsFight() != 0) return;
  int budget = 1500;
  const float r = std::max(1.5f, sRoom.cell * 0.75f);
  PortXD_WalkHit hits[8];
  while (sRoom.row < sRoom.nz && budget > 0) {
    const float z = sRoom.z0 + (sRoom.row + 0.5f) * sRoom.cell;
    for (int x = 0; x < sRoom.nx; x++) {
      float p[3] = {sRoom.x0 + (x + 0.5f) * sRoom.cell, sRoom.yref, z};
      const int n = GScolsys2WalkGetHeight(p, hits);
      if (n <= 0) continue;
      float best = hits[0].height;
      for (int k = 1; k < n && k < 8; k++)
        if (std::fabs(hits[k].height - sRoom.yref) < std::fabs(best - sRoom.yref)) best = hits[k].height;
      const int q = static_cast<int>(std::lround((best - sRoom.yref) / 2.f)) + 128;
      float ball[3] = {p[0], best + r + 6.f, p[2]};
      const bool wall = GScolsys2HitCollision(ball, ball, r, nullptr);
      sRoom.grid[static_cast<size_t>(sRoom.row) * sRoom.nx + x] = wall ? 1 : static_cast<uint8_t>(std::clamp(q, 2, 255));
    }
    budget -= sRoom.nx;
    sRoom.row++;
  }
  if (sRoom.row < sRoom.nz) return;
  uLongf len = compressBound(static_cast<uLong>(sRoom.grid.size()));
  std::vector<uint8_t> zb(len);
  if (compress2(zb.data(), &len, sRoom.grid.data(), static_cast<uLong>(sRoom.grid.size()), 9) != Z_OK) len = 0;
  char head[200];
  std::snprintf(head, sizeof head, "window.XDRoomMap&&XDRoomMap({\"room\":\"%X\",\"x0\":%.1f,\"z0\":%.1f,\"cell\":%.2f,\"nx\":%d,\"nz\":%d,\"e\":[",
                static_cast<unsigned>(sRoom.room), sRoom.x0, sRoom.z0, sRoom.cell, sRoom.nx, sRoom.nz);
  std::error_code ec;
  fs::create_directories(sFolder / "rooms", ec);
  if (len > 0) WriteWhole(sFolder / "rooms" / (Hex(sRoom.room) + ".js"), std::string(head) + sRoom.ents + "],\"g\":\"" + Base64(zb.data(), len) + "\"});\n");
  std::fprintf(stderr, "[room map] 0x%X: %dx%d cells of %.1f\n", static_cast<unsigned>(sRoom.room), sRoom.nx, sRoom.nz, sRoom.cell);
  sRoom = RoomScan{};
}
void MapTick(int tick) {
  MapRun& mr = sMaps;
  if ((!mr.written || (mr.on && tick % 60 == 29)) && tick % 30 == 29) {
    std::string t = "window.XDMaps&&XDMaps(" + JsonString(mr.text) + "," + (mr.on ? "1" : "0") + "," + JNum(mr.mapped) + "," +
                    JNum(static_cast<int>(mr.next)) + "," + JNum(static_cast<int>(mr.rooms.size())) + "," + JNum(mr.raster && mr.nz > 0 ? mr.row * 100 / mr.nz : -1) + ");\n";
    if (WriteWhole(sFolder / "maps.js", t)) mr.written = true;
  }
  if (!mr.on) return;
  if (fightIsFight() != 0) {
    MapNote("stopped: a battle started");
    mr.on = false, mr.raster = false;
    return;
  }
  const uint32_t cur = static_cast<uint32_t>(GSfloorGetCurrent());
  if (mr.raster) {
    if (cur != mr.waiting) {
      MapNote("0x" + Hex(mr.waiting) + ": left the room while mapping it; run it again for this room");
      mr.raster = false, mr.waiting = 0;
      return;
    }
    if (MapRows()) MapFinish(cur), mr.waiting = 0, mr.skips = 0;
    return;
  }
  if (mr.waiting == 0) {
    if (mr.next >= mr.rooms.size()) {
      MapNote("done: " + std::to_string(mr.mapped) + " rooms mapped. SAVE A REPORT and send it.");
      mr.on = false;
      if (mr.home != 0) PortXD_DevKitAction(("warp " + std::to_string(mr.home) + " 0").c_str());
      return;
    }
    mr.waiting = mr.rooms[mr.next++];
    mr.since = 0, mr.wait = 0;
    if (!PortXD_DevKitAction(("warp " + std::to_string(mr.waiting) + " 0").c_str())) {
      MapNote("stopped: the developer menu is off");
      mr.on = false;
    }
    return;
  }
  mr.wait++;
  mr.since = cur == mr.waiting ? mr.since + 1 : 0;
  if (mr.since >= 90) {  // in the room for 1.5 s: map it
    MapBegin(cur);
  } else if (mr.wait > 360 && GSfloorIsFloorPushed()) {
    MapNote("stopped: a story scene started (in 0x" + Hex(cur) + "). Finish the scene, or use a post-game save.");
    mr.on = false;
  } else if (mr.wait > 360) {
    MapNote("0x" + Hex(mr.waiting) + " skipped (no warp in 6 s; now in 0x" + Hex(cur) + ")");
    mr.skips = mr.skipRoom == cur ? mr.skips + 1 : 1;
    mr.skipRoom = cur;
    if (mr.skips >= 2) {
      MapNote("stopped: warps stopped working here. Restart the game and press MAP UNOWN ROOMS again: it goes on with the rooms left.");
      mr.on = false;
    }
    mr.waiting = 0;
  }
}

/* the test kit's PLACE HERE: unown_places.txt in the companion folder, one line per placed letter (index room x y z face),
   read once at the first tick and written after each change; SAVE A REPORT sends it */
int sLastPlaced = -1;
int sLastLegendNat = 0;  // the test kit's last PLACE A LEGENDARY HERE (its national number)  // the test kit's last PLACE HERE letter (RAISE / LOWER move it)
void PlacesSave() {
  std::string t;
  int room = 0;
  float x = 0, y = 0, z = 0, f = 0;
  for (int i = 0; i < 26; i++)
    if (PortXD_UnownPlaced(i, &room, &x, &y, &z, &f)) {
      char b[128];
      std::snprintf(b, sizeof b, "%d 0x%X %.2f %.2f %.2f %.4f\n", i, static_cast<unsigned>(room), x, y, z, f);
      t += b;
    }
  std::error_code ec;
  if (t.empty()) fs::remove(sFolder / "unown_places.txt", ec);
  else WriteWhole(sFolder / "unown_places.txt", t);
}
void PlacesLoad() {
  std::ifstream f(sFolder / "unown_places.txt");
  std::string line;
  while (f && std::getline(f, line)) {
    int i = -1;
    unsigned room = 0;
    float x = 0, y = 0, z = 0, a = 0;
    if (std::sscanf(line.c_str(), "%d 0x%X %f %f %f %f", &i, &room, &x, &y, &z, &a) == 6) PortXD_UnownSetPlaced(i, static_cast<int>(room), x, y, z, a);
  }
}

std::string sKitResult;
void KitTick(int tick, bool quiet) {
  static bool placesRead = false;
  if (!placesRead) placesRead = true, PlacesLoad();
  SurveyTick(tick);
  MapTick(tick);
  std::error_code ec;
  const fs::path req = sFolder / "companion_kit.txt";
  const bool dev = PortXD_DevMenuOn();
  if (tick % 30 == 17 && fs::exists(req, ec)) {
    std::string line;
    {
      std::ifstream f(req);
      std::getline(f, line);
    }
    char verb[16] = {}, a[16] = {}, b[16] = {}, c[16] = {};
    long nonce = 0;
    const int got = std::sscanf(line.c_str(), "%ld %15s %15s %15s %15s", &nonce, verb, a, b, c);
    const bool safe = quiet && windowGetActiveID() == 0 && !PortMenu_Active() && !PortMenu_Pending() && !PortXD_PcTradeBusy() &&
                      floordata != nullptr && GSfloorGetCurrent() != 0;
    const std::string v = got >= 2 ? verb : "";
    const bool field = v == "route" || v == "uwarp" || v == "uplace" || v == "rwarp" || v == "lplace" || v == "survey" || v == "maps" || v == "story" || v == "mt100" || v == "caughtxd" || v == "give" || v == "guest" || v == "fieldmon" || v == "unown" || v == "additem" || v == "fieldadd" || v == "fieldanim" || v == "shadow";
    std::string msg;
    bool ok = false, done = true;
    const auto send = [&](const std::string& action) {
      ok = PortXD_DevKitAction(action.c_str());
      if (!ok) msg = "The developer menu is off.";
    };
    if (!dev) msg = "Turn on ⚙ DATA ▸ Developer menu, then restart the game.";
    else if (got < 2) msg = "That test request could not be read.";
    else if (field && !safe) {
      done = false;
      static long lastNonce = 0;
      if (lastNonce != nonce) lastNonce = nonce, std::fprintf(stderr, "[companion] test kit: %s waits (%s; window %d, port menu %s)\n", line.c_str(),
                                                             quiet ? "standing still in the field" : sQuietWhy.c_str(), static_cast<int>(windowGetActiveID()),
                                                             PortMenu_Active() ? "open" : "closed");
    } else if (v == "story") {
      const long after = std::strtol(a, nullptr, 10);
      if (after < 0 || after > 2000) msg = "No such story point.";
      else send("kstory " + std::to_string(after)), msg = ok ? "Story point sent to the game. The map reloads there." : msg;
      sRewardsNow = sSlotNow = true;
    } else if (v == "mt100") {
      send("flag 1469 1");
      if (ok) msg = "Mt. Battle's 100 in one run: marked done.";
      sRewardsNow = true;
    } else if (v == "caughtxd") {
      std::set<u16> rows;
      std::vector<u16> starters;
      XdGives(sWorld, rows, starters);
      if (!starters.empty()) rows.insert(starters[0]);
      std::string action = "caughtlist";
      for (u16 r : rows) action += " " + std::to_string(r);
      if (rows.empty()) msg = "The game's lists aren't read yet. Try again in a moment.";
      else send(action), msg = ok ? std::to_string(rows.size()) + " species marked caught (every Pokémon XD gives)." : msg;
      sRewardsNow = true;
    } else if (v == "give" || v == "guest") {
      long row = std::strtol(a, nullptr, 10), level = std::strtol(b, nullptr, 10);
      const bool shiny = std::strcmp(c, "shiny") == 0;
      if (v == "guest") { // a guest of that game: "guest <game 0-4> <level> [rare]"
        const long g = row;
        row = 0;
        for (int sp = 0; sp < 3 && g >= 0 && g < 5 && row == 0; sp++)
          for (int x : kSlotGames[g].spots[sp]) {
            if (x == 0) break;
            if ((x >= R_) != (std::strcmp(c, "rare") == 0)) continue; // "rare": a rare guest
            const auto it = sWorld.rowOf.find(x % R_);
            if (it != sWorld.rowOf.end() && !xd::pokedex::Player().caught.count(it->second)) { row = it->second; break; }
          }
        if (row == 0) msg = "Every guest of that kind is already caught (or the game isn't read yet).";
      }
      if (row > 0 && (row >= static_cast<long>(*pokemon_data_number) || level < 1 || level > 100)) msg = "No such Pokémon or level.", row = 0;
      if (row > 0) {
        send("give " + std::to_string(row) + " " + std::to_string(level) + (v == "give" && shiny ? " shiny" : " normal"));
        if (ok) msg = "Sent to the game: to your party, or your PC if the party is full.";
      }
      sRewardsNow = true;
    } else if (v == "uwarp") {
      int room = 0, entrance = 0;
      char letter = 0;
      if (!PortXD_UnownSpot(static_cast<int>(std::strtol(a, nullptr, 10)), &room, &entrance, &letter)) msg = "No such Unown spot.";
      else send("warp " + std::to_string(room) + " " + std::to_string(entrance)), msg = ok ? std::string("Warped to Unown ") + letter + "'s room: it should stand a few steps ahead." : msg;
    } else if (v == "route") {  // 0.6.0: Route 1 (routes.cpp), the first new room between towns
      const uint32_t r = PortXD_RouteFloor();
      if (r == 0) msg = "Route 1 was not made (see the [routes] and [mods] lines in the log).";
      else PortXD_RouteCheck(), send("warp " + std::to_string(r) + " 0"), msg = ok ? "Warped to Route 1 (room 0x" + Hex(r) + ")." : msg;
    } else if (v == "rwarp") {  // a mapped room (the kit's ROOMS list), by its id
      const long room = std::strtol(a, nullptr, 10);
      if (room <= 0 || room > 0x1F3) msg = "No such room.";
      else send("warp " + std::to_string(room) + " 0"), msg = ok ? "Warped to room 0x" + Hex(static_cast<uint32_t>(room)) + "." : msg;
    } else if (v == "lplace") {  // PLACE A LEGENDARY HERE: by national number; "off" takes it away
      if (std::strcmp(a, "off") == 0) {
        int room = 0;
        float x, y, z, f;
        PortXD_LegendPreviewHere(0, &room, &x, &y, &z, &f);
        ok = true, msg = "The legendary is gone.";
      } else {
        const int nat = static_cast<int>(std::strtol(a, nullptr, 10));
        int row = 0;
        for (u16 r = 1; pokemon_data != nullptr && r < *pokemon_data_number && r < 0x2000 && row == 0; r++)
          if (pokemon_data[r].numPokemon == nat) row = r;
        int room = 0;
        float x = 0, y = 0, z = 0, f = 0;
        if (row == 0 || !PortXD_LegendPreviewHere(row, &room, &x, &y, &z, &f)) msg = "Couldn't show that one here.";
        else {
          /* legend_places.txt: the last place per legendary (nat room x y z face size), sent with reports */
          std::map<int, std::string> lines;
          {
            std::ifstream in(sFolder / "legend_places.txt");
            std::string line;
            while (in && std::getline(in, line)) {
              int n = 0;
              if (std::sscanf(line.c_str(), "%d", &n) == 1) lines[n] = line;
            }
          }
          sLastLegendNat = nat;
          char b[160];
          std::snprintf(b, sizeof b, "%d 0x%X %.2f %.2f %.2f %.4f x%.1f", nat, static_cast<unsigned>(room), x, y, z, f, PortXD_LegendScaleTenths() / 10.0);
          lines[nat] = b;
          std::string t;
          for (const auto& kv : lines) t += kv.second + "\n";
          WriteWhole(sFolder / "legend_places.txt", t);
          ok = true, msg = "It's standing in front of you (no battle). Change its size below; the place is kept for the report.";
        }
      }
    } else if (v == "steady") {
      /* 0.5.9: Android's sustained performance mode (steady, capped clocks) off or on for the next start, to compare */
      const bool off = std::strcmp(a, "off") == 0;
      if (off) WriteWhole(sFolder / "sustained_off.txt", "off\n");
      else fs::remove(sFolder / "sustained_off.txt", ec);
      ok = true, msg = std::string("Steady clocks ") + (off ? "off" : "on") + " from the next start. Play a few minutes, then SAVE A REPORT.";
    } else if (v == "perf") {
      /* 0.5.9: the game thread's boost (platform/sdk/game_thread_perf.cpp) off or on for the next start, to compare */
      const bool off = std::strcmp(a, "off") == 0;
      if (!off) WriteWhole(sFolder / "perf_on.txt", "on\n");
      else fs::remove(sFolder / "perf_on.txt", ec);
      ok = true, msg = std::string("Speed boost ") + (off ? "off" : "on") + " from the next start. Play a few minutes, then SAVE A REPORT: the [perf] lines compare.";
    } else if (v == "additem") {
      /* 0.5.9: any item into the Bag, for testing (the item list: kit_items.js) */
      const long id = std::strtol(a, nullptr, 10), n = std::clamp(std::strtol(b, nullptr, 10), 1L, 99L);
      void* p = id > 0 && id < 0x400 && itemDataCheckValid(static_cast<u16>(id)) ? itemDataBiosGetPtr(static_cast<u16>(id)) : nullptr;
      const std::string name = p != nullptr ? Utf8Of(GSmsgGetGSchar(itemDataBiosGetName(p))) : std::string();
      if (name.empty()) msg = "No such item.";
      else {
        const int32_t left = heroItemAddItemDataId(nullptr, static_cast<u32>(id), static_cast<u32>(n), -1);
        ok = left == 0;
        msg = ok ? std::to_string(n) + " × " + name + " went to your Bag." : left > 0 ? "Your Bag has no room for " + name + "." : "The game could not give " + name + ".";
        std::fprintf(stderr, "[companion] test kit: item %ld (%s) x%ld: %s\n", id, name.c_str(), n, ok ? "given" : "not given");
      }
    } else if (v == "lnudge") {
      /* 0.5.9: the legendary shown with PLACE A LEGENDARY HERE: up, down, closer, farther, or turned 15 degrees */
      const std::string d = a;
      const float dy = d == "up" ? 1.f : d == "down" ? -1.f : 0.f, ahead = d == "out" ? 1.f : d == "in" ? -1.f : 0.f,
                  turn = d == "left" ? 0.2617994f : d == "right" ? -0.2617994f : 0.f;
      int row = 0, room = 0;
      float x = 0, y = 0, z = 0, f = 0;
      if (sLastLegendNat == 0 || !PortXD_LegendNudge(dy, ahead, turn, &row, &room, &x, &y, &z, &f)) msg = "Place a legendary here first, then move it.";
      else {
        std::map<int, std::string> lines;
        {
          std::ifstream in(sFolder / "legend_places.txt");
          std::string line;
          while (in && std::getline(in, line)) {
            int n = 0;
            if (std::sscanf(line.c_str(), "%d", &n) == 1) lines[n] = line;
          }
        }
        char b[160];
        std::snprintf(b, sizeof b, "%d 0x%X %.2f %.2f %.2f %.4f x%.1f", sLastLegendNat, static_cast<unsigned>(room), x, y, z, f, PortXD_LegendScaleTenths() / 10.0);
        lines[sLastLegendNat] = b;
        std::string t;
        for (const auto& kv : lines) t += kv.second + "\n";
        WriteWhole(sFolder / "legend_places.txt", t);
        char h[48];
        std::snprintf(h, sizeof h, "height %.1f, facing %d°", y, static_cast<int>(std::lround(f * 57.29578f + 360.f)) % 360);
        ok = true, msg = std::string(turn != 0 ? "Turned " : "Moved ") + (dy > 0 ? "up" : dy < 0 ? "down" : ahead > 0 ? "away from you" : ahead < 0 ? "toward you" : turn > 0 ? "left" : "right") +
                         " (" + h + "). Saved for the report.";
      }
    } else if (v == "unudge") {
      /* 0.5.9: the last placed Unown up, down, closer or farther (Unown on walls) */
      float y = 0;
      const std::string d = a;
      const float dy = d == "up" ? 1.f : d == "down" ? -1.f : 0.f, ahead = d == "out" ? 1.f : d == "in" ? -1.f : 0.f,
                  turn = d == "left" ? 0.2617994f : d == "right" ? -0.2617994f : 0.f;  // 15 degrees a tap
      if (sLastPlaced < 0) msg = "Place an Unown first (PLACE HERE), then move it.";
      else if (!PortXD_UnownNudge(sLastPlaced, dy, ahead, turn, &y)) msg = "That Unown has no place of its own yet.";
      else {
        PlacesSave();
        char h[32];
        std::snprintf(h, sizeof h, "%.1f", y);
        ok = true, msg = std::string("Unown ") + static_cast<char>("OHIGWAECPYXQVMBFNDLKSRTUJZ"[sLastPlaced]) + " moved " +
                         (turn != 0 ? "turned " : "moved ") + (dy > 0 ? "up" : dy < 0 ? "down" : ahead > 0 ? "away from you" : ahead < 0 ? "toward you" : turn > 0 ? "left" : "right") + " (height " + h + "). Saved for the report.";
      }
    } else if (v == "uplace") {
      if (std::strcmp(a, "clear") == 0) {
        PortXD_UnownSetPlaced(-1, 0, 0, 0, 0, 0), PlacesSave();
        ok = true, msg = "Every Unown is back at its first spot.";
      } else {
        int room = 0, entrance = 0;
        float x = 0, y = 0, z = 0, f = 0;
        char letter = 0;
        const int i = static_cast<int>(std::strtol(a, nullptr, 10));
        if (!PortXD_UnownSpot(i, &room, &entrance, &letter) || !PortXD_UnownPlaceHere(i, &room, &x, &y, &z, &f)) msg = "Couldn't place that Unown here.";
        else sLastPlaced = i, PlacesSave(), ok = true,
             msg = std::string("Unown ") + letter + (PortXD_UnownIsCaught(i) ? " is placed here, but this save caught it: press All back to see it." : " now stands here (in front of you). It's saved for the next report.");
      }
    } else if (v == "lsize") {
      PortXD_LegendSetScale(static_cast<int>(std::strtol(a, nullptr, 10)));
      const int t = PortXD_LegendScaleTenths();
      ok = true, msg = "Legendary size ×" + std::to_string(t / 10) + (t % 10 ? "." + std::to_string(t % 10) : "") + " (until the game closes).";
      std::fprintf(stderr, "[legend] size x%.1f\n", t / 10.0);
    } else if (v == "usize") {
      PortXD_UnownSetScale(static_cast<int>(std::strtol(a, nullptr, 10)));
      const int t = PortXD_UnownScaleTenths();
      ok = true, msg = "Unown size ×" + std::to_string(t / 10) + (t % 10 ? "." + std::to_string(t % 10) : "") + " (until the game closes).";
      std::fprintf(stderr, "[unown] size x%.1f\n", t / 10.0);
    } else if (v == "ureset") {
      PortXD_UnownSetCaughtMask(0);
      ok = true, msg = "Every Unown is back (save the game to keep that).";
    } else if (v == "maps") {
      if (std::strcmp(a, "stop") == 0) sMaps.on = false, sMaps.raster = false, ok = true, msg = "Mapping stopped.";
      else if (std::strcmp(a, "forget") == 0) fs::remove(sFolder / "unown_maps.txt", ec), ok = true, msg = "Earlier maps forgotten.";
      else if (sSurvey.on) msg = "The room survey is running; stop it first.";
      else MapStart(), ok = sMaps.on, msg = ok ? "Mapping " + std::to_string(sMaps.rooms.size()) + " rooms, about " + std::to_string(sMaps.rooms.size() * 5 / 60 + 1) + " min. Don't touch the controls; it comes back here at the end." : "Every Unown room is mapped already (FORGET EARLIER MAPS to start over).";
    } else if (v == "survey") {
      if (std::strcmp(a, "stop") == 0) sSurvey.on = false, ok = true, msg = "Survey stopped.";
      else if (std::strcmp(a, "forget") == 0) fs::remove(sFolder / "survey_notes.txt", ec), ok = true, msg = "Earlier survey runs forgotten.";
      else SurveyStart(), ok = sSurvey.on, msg = ok ? "Survey started: " + std::to_string(sSurvey.rooms.size()) + " rooms, about " + std::to_string(sSurvey.rooms.size() * 3 / 60 + 1) + " min. Don't touch the controls; it comes back here at the end." : "No rooms found for the survey.";
    } else if (v == "shadow") {
      /* 0.5.9: one of the game's Shadow Pokemon into the party, at a level ("shadow <Shadow row> <level>") */
      const long id = std::strtol(a, nullptr, 10), lv = std::clamp(std::strtol(b, nullptr, 10), 1L, 100L);
      if (id < 1 || static_cast<uint32_t>(id) >= darkPokemonList_number) msg = "No such Shadow Pokémon.";
      else send("giveshadow " + std::to_string(id) + " " + std::to_string(lv)), msg = ok ? "Sent: the Shadow Pokémon joins your party (it needs a free party slot)." : msg;
    } else if (v == "fieldadd" || v == "fieldanim") {
      /* 0.5.9, overworld research: "fieldadd <row> <scale x10>" one more Pokemon beside the shown ones (up to three, the
         game's memory logged before and after each); "fieldanim <n>" plays animation n on them all */
      const long n = std::strtol(a, nullptr, 10), scale = std::clamp(std::strtol(b, nullptr, 10), 1L, 100L);
      if (v == "fieldanim") send("fieldanim " + std::to_string(std::clamp(n, 0L, 40L))), msg = ok ? "Animation " + std::to_string(n) + " on the shown Pokémon. Note what it does." : msg;
      else if (n <= 0 || (pokemon_data_number != nullptr && n >= static_cast<long>(*pokemon_data_number))) msg = "Pick a Pokémon in ADD first.";
      else send("fieldadd " + std::to_string(n) + " " + std::to_string(scale)), msg = ok ? "Sent: one more should stand beside the others (up to three)." : msg;
    } else if (v == "fieldmon" || v == "unown") {
      /* the field Pokemon test (overworld Unown research): "unown <letter 0-27> <scale x10>", "fieldmon <row> <scale x10>",
         "fieldmon 0" removes it */
      long row = std::strtol(a, nullptr, 10), variant = 0, scale = std::strtol(b, nullptr, 10);
      if (v == "unown") {
        variant = row;
        const auto it = sWorld.rowOf.find(201);
        row = it != sWorld.rowOf.end() ? it->second : 201;
      }
      if (scale < 1 || scale > 100) scale = 10;
      if (row < 0 || (pokemon_data_number != nullptr && row >= static_cast<long>(*pokemon_data_number)) || variant < 0 || variant > 27) msg = "No such Pokémon.";
      else send("fieldmon " + std::to_string(row) + " " + std::to_string(variant) + " " + std::to_string(scale)),
             msg = ok ? (row ? "Sent: the Pokémon should stand in front of you. Tell me what you see." : "Removed.") : msg;
    } else if (v == "forcegift") {
      const std::string id = a;
      sKitGift = id == "off" ? 0 : static_cast<uint8_t>(sKitGift | (id == "jirachi" ? 1 : id == "mew" ? 2 : id == "celebi" ? 4 : id == "wailmer" ? 8 : 0));
      ok = true, msg = id == "off" ? "Gift overrides off." : "That gift counts as unlocked this session.";
      sRewardsNow = true;
    } else if (v == "forcerumor") {
      const std::string id = a;
      sKitRumor = -1;
      for (int k = 0; k < kHomeIdCount; k++)
        if (id == kHomeIds[k]) sKitRumor = k;
      ok = true, msg = sKitRumor >= 0 ? std::string(kHomeNames[sKitRumor]) + " is unlocked at its home this session (" + kHomePlaces[sKitRumor] + ")." : "Legendary override off.";
      sRewardsNow = sSlotNow = true;
    } else if (v == "bossteams") {
      /* 0.5.9: every boss battle's opposing teams, from the disc, into boss_teams.txt and the log (for Challenge mode) */
      const auto mon = [](unsigned row) { int nat = 0; std::string nm; if (row != 0 && row < 0x2000) SpeciesInfo(static_cast<uint16_t>(row), nat, nm); return nm.empty() ? "row " + std::to_string(row) : nm; };
      const auto item = [](unsigned id) { void* p = id != 0 ? itemDataBiosGetPtr(static_cast<u16>(id)) : nullptr; return p != nullptr ? Utf8Of(GSmsgGetGSchar(itemDataBiosGetName(p))) : std::string(); };
      const auto move = [](unsigned id) { void* w = id != 0 ? wazaDataBiosGetPtr(static_cast<u16>(id)) : nullptr; return w != nullptr ? Utf8Of(GSmsgGetGSchar(wazaDataBiosGetName(w))) : std::string(); };
      std::string out = "# boss teams (story value, battle, trainer, AI id, empty places; then each place)\n";
      int trainers = 0;
      for (const xd::challenges::BossTrainer& t : xd::challenges::BossTeams()) {
        int empty = 0;
        for (const auto& m : t.team) empty += m.row == 0 ? 1 : 0;
        out += "\n[" + std::to_string(t.after) + "] battle " + std::to_string(t.battle) + " · " + Utf8Of(GSmsgGetGSchar(t.nameKey)) + " (" + t.file + " #" +
               std::to_string(t.trainer) + ") AI " + std::to_string(t.ai) + " · " + std::to_string(empty) + " empty\n";
        for (size_t k = 0; k < t.team.size(); k++) {
          const auto& m = t.team[k];
          if (m.row == 0) continue;
          std::string mv;
          for (unsigned w : m.moves) if (w != 0) mv += (mv.empty() ? "" : " / ") + move(w);
          std::string sm;
          for (unsigned w : m.shadowMoves) if (w != 0) sm += (sm.empty() ? "" : " / ") + move(w);
          out += "  " + std::to_string(k + 1) + ". " + (m.shadow ? "SHADOW " : "") + mon(m.row) + " Lv " + std::to_string(m.level) +
                 (m.item ? " @ " + item(m.item) : std::string()) + " · " + mv + (sm.empty() ? "" : " · shadow: " + sm) + "\n";
        }
        trainers++;
      }
      WriteWhole(sFolder / "boss_teams.txt", out);
      for (size_t at = 0; at < out.size();) {
        const size_t nl = out.find('\n', at);
        std::fprintf(stderr, "[boss teams] %s\n", out.substr(at, nl == std::string::npos ? std::string::npos : nl - at).c_str());
        at = nl == std::string::npos ? out.size() : nl + 1;
      }
      ok = trainers > 0, msg = ok ? std::to_string(trainers) + " boss trainers written to the log: export a report and send it." : "The disc's trainer data could not be read.";
    } else if (v == "fields") {
      /* 0.5.9: every battle field and every battle's field, for the legendaries' own fields (field_list.txt and the log) */
      const std::string out = xd::challenges::FieldList();
      WriteWhole(sFolder / "field_list.txt", out);
      int lines = 0;
      for (size_t at = 0; at < out.size(); lines++) {
        const size_t nl = out.find('\n', at);
        std::fprintf(stderr, "[fields] %s\n", out.substr(at, nl == std::string::npos ? std::string::npos : nl - at).c_str());
        at = nl == std::string::npos ? out.size() : nl + 1;
      }
      ok = lines > 3, msg = ok ? "Battle fields written to the log: export a report and send it." : "The disc's battle data could not be read.";
    } else if (v == "reset") {
      sGiftsGot = 0;
      sClaimed.clear();
      sKitGift = 0, sKitRumor = -1;
      ok = true, msg = "This save's gifts and rewards can be received again (save the game to keep that). Overrides off.";
      sRewardsNow = sSlotNow = true;
    } else {
      msg = "Unknown test request.";
    }
    if (done) {
      fs::remove(req, ec);
      sKitResult = "{\"n\":" + std::to_string(nonce) + ",\"ok\":" + (ok ? "1" : "0") + ",\"msg\":" + JsonString(msg) + "}";
      std::fprintf(stderr, "[companion] test kit: %s -> %s\n", line.c_str(), msg.c_str());
    }
  }
  /* the companion's Developer menu switch (⚙ DATA): settings.ini's system.dev_menu, for the next start (Android has no launcher) */
  const fs::path devReq = sFolder / "companion_devmenu.txt";
  if (tick % 30 == 19 && fs::exists(devReq, ec)) {
    std::string want;
    {
      std::ifstream f(devReq);
      std::getline(f, want);
    }
    fs::remove(devReq, ec);
    engine::settings::Registry& reg = engine::settings::Global();
    const bool set = reg.SetBool("system.dev_menu", want == "1");
    const xd::SettingsSave saved = set ? xd::SaveSettings(reg) : xd::SettingsSave::Failed;
    std::fprintf(stderr, "[companion] developer menu %s for the next start: %s\n", want == "1" ? "on" : "off",
                 !set ? "not allowed here" : saved == xd::SettingsSave::Failed ? "settings.ini not written" : "saved");
  }
  if (tick % 60 != 23) return;
  /* 0.5.9: the test kit's item adder: every item the game has, once (kit_items.js) */
  static bool itemsWritten = false;
  /* only once a room is loaded: the Shadow Pokemon's records (darkPokemonBios) aren't there before a save is running, and
     asking for them crashed build 17 while a save was loading */
  const bool roomLoaded = floordata != nullptr && GSfloorGetCurrent() != 0;
  if (dev && !itemsWritten && roomLoaded) {
    std::string list;
    int n = 0;
    for (u16 i = 1; i < 0x400; i++) {
      if (!itemDataCheckValid(i)) continue;
      void* p = itemDataBiosGetPtr(i);
      const std::string name = p != nullptr ? Utf8Of(GSmsgGetGSchar(itemDataBiosGetName(p))) : std::string();
      if (name.empty()) continue;
      list += std::string(n++ ? "," : "") + "[" + std::to_string(i) + "," + JsonString(name) + "]";
    }
    /* and the game's Shadow Pokemon (the test kit's ADD ▸ SHADOW): [Shadow row, species row, snagged] */
    std::string shadows;
    for (uint32_t i = 1; i < darkPokemonList_number && i < 512; i++)
      if (darkPokemonList[i] != 0)
        shadows += std::string(shadows.empty() ? "" : ",") + "[" + std::to_string(i) + "," + std::to_string(darkPokemonList[i]) + "," +
                   (darkPokemonBiosGetSnatchSuccessFlag(static_cast<u16>(i)) ? "1" : "0") + "]";
    if (n > 50) itemsWritten = WriteWhole(sFolder / "kit_items.js", "window.XDKitItems&&XDKitItems({\"items\":[" + list + "],\"shadows\":[" + shadows + "]});\n");
  }
  const bool devNext = engine::settings::Global().Bool("system.dev_menu").Get();
  std::string t = "window.XDKit&&XDKit({\"on\":" + std::string(dev ? "1" : "0") + ",\"next\":" + (devNext ? "1" : "0");
  t += std::string(",\"steadyoff\":") + (fs::exists(sFolder / "sustained_off.txt", ec) ? "1" : "0");
  t += std::string(",\"perfoff\":") + (fs::exists(sFolder / "perf_on.txt", ec) ? "0" : "1");
  t += std::string(",\"lnext\":") + (fs::exists(sFolder / "companion_launcher.txt", ec) ? "1" : "0");  // ORRE DS: the launcher at the next start
  if (dev) {
    unsigned story = 0;
    PortXD_StoryStep(0, nullptr, &story);
    std::string items;
    for (int k = 0; k < kClaimCount; k++) {
      bool seen = false;
      for (int j = 0; j < k && !seen; j++) seen = std::strcmp(kClaims[j].item, kClaims[k].item) == 0;
      if (seen || kClaims[k].nat != 0 || kClaims[k].fossil >= 0) continue;  // Pokemon rewards and fossils are not items
      const ItemFound* it = FindItem(kClaims[k].item);
      items += std::string(items.empty() ? "" : ",") + "[" + JsonString(kClaims[k].item) + "," + (it ? "1" : "0") + "," + JsonString(it ? it->name : std::string()) + "]";
    }
    const char* last = PortXD_DevMenuLastStatus();
    t += ",\"story\":" + JNum(static_cast<int>(story)) + ",\"icons\":{\"state\":" + JNum(sIcons.state) + ",\"made\":" + JNum(sIcons.made + sIcons.have) +
         ",\"failed\":" + JNum(sIcons.failed) + ",\"note\":" + JsonString(sIcons.note) + "},\"items\":[" + items + "],\"gift\":" + JNum(sKitGift) +
         ",\"rumor\":" + JsonString(sKitRumor >= 0 ? kHomeIds[sKitRumor] : "") + ",\"last\":" + JsonString(last ? last : "") +
         ",\"res\":" + (sKitResult.empty() ? "null" : sKitResult) + ",\"unown\":" + JNum(static_cast<int>(PortXD_UnownCaughtMask())) + ",\"usize\":" + JNum(PortXD_UnownScaleTenths()) + ",\"uplaced\":" + JNum([] {
           int m = 0, room = 0;
           float x, y, z, f;
           for (int i = 0; i < 26; i++)
             if (PortXD_UnownPlaced(i, &room, &x, &y, &z, &f)) m |= 1 << i;
           return m;
         }()) + ",\"lsize\":" + JNum(PortXD_LegendScaleTenths()) + ",\"uletters\":\"" +
         [] { std::string l; int room = 0, ent = 0; char c = 0; for (int i = 0; PortXD_UnownSpot(i, &room, &ent, &c); i++) l += c; return l; }() + "\"";
  }
  t += "});\n";
  static std::string lastT;
  if (t != lastT && WriteWhole(sFolder / "kit.js", t)) lastT = t;
}
/* the Day Care (0.5.8): steps each frame, the page's requests (companion_daycare.txt) and its view (daycare.js) */
void DayCareTick(int tick, bool quiet) {
  if (!sWorld.ok || sWorld.xg || !sWorld.daycare || floordata == nullptr) return;
  xd::daycare::Frame();
  static std::string result;
  std::error_code ec;
  const fs::path req = sFolder / "companion_daycare.txt";
  std::string wait;
  if (tick % 15 == 7 && fs::exists(req, ec)) {
    std::string line;
    {
      std::ifstream f(req);
      std::getline(f, line);
    }
    const size_t comma = line.find(',');
    const std::string cmd = line.substr(0, comma);
    const long nonce = comma != std::string::npos ? std::atol(line.c_str() + comma + 1) : 0;
    const bool safe = quiet && windowGetActiveID() == 0 && !PortMenu_Active() && !PortMenu_Pending() && !PortXD_PcTradeBusy();
    bool ok = false, done = true;
    const std::string msg = xd::daycare::Do(cmd, safe, ok, done);
    if (done) {
      fs::remove(req, ec);
      result = "{\"n\":" + std::to_string(nonce) + ",\"ok\":" + (ok ? "1" : "0") + ",\"msg\":" + JsonString(msg) + "}";
      std::fprintf(stderr, "[daycare] %s: %s\n", cmd.c_str(), msg.c_str());
    } else {
      wait = msg;
    }
  }
  if (tick % 30 != 11) return;
  const std::string t = "window.XDDaycare&&XDDaycare(Object.assign(" + xd::daycare::Json() + ",{\"res\":" + (result.empty() ? "null" : result) +
                        ",\"wait\":" + JsonString(wait) + "}));\n";
  static std::string last;
  if (t != last && WriteWhole(sFolder / "daycare.js", t)) last = t;
}
/* ---- 0.5.9: fishing (the companion's MINIGAMES tab): a fish the player keeps (companion_fish.txt "nat,level,nonce") joins
   the party or PC through the gift path once the player stands still in the field; 5 a day (fish_today.txt keeps the count
   by local day), off on XG. fish.js gives the page the count and the answer. Only the species and levels the page's spots
   can give are accepted. */
namespace {
/* lo, hi: the levels when the story can't be read. olo, ohi (0.5.9): the levels follow the story, next to the strongest
   Pokemon of the story's next boss (after the end, the final boss's), as the wild grass does; the page uses the same numbers
   (FSPOTS). Magikarp lowest, each spot's rare one a little higher, Citadark Isle's near the boss. */
struct FishKind {
  u16 nat;
  u8 lo, hi;
  int8_t olo, ohi;
  bool complete = false;  // only with Complete Pokedex (the page: the spot's fish with a 7th 1)
};
const FishKind kFish[] = {
    {129, 10, 18, -14, -8},                                                                                   // Magikarp
    {72, 12, 20, -12, -6},  {320, 16, 24, -12, -6}, {170, 15, 22, -12, -6}, {370, 14, 22, -12, -6}, {222, 18, 24, -8, -4},  // Gateon Port
    {118, 14, 24, -12, -6}, {60, 12, 20, -12, -6},  {183, 14, 22, -12, -6}, {339, 16, 24, -12, -6}, {349, 15, 20, -8, -4},  // Agate Village
    {54, 14, 22, -12, -6},  {270, 12, 20, -12, -6}, {283, 12, 20, -12, -6}, {120, 18, 24, -8, -4},                          // Phenac City
    {98, 14, 22, -12, -6},  {90, 16, 24, -12, -6},  {116, 15, 23, -12, -6}, {131, 25, 30, -8, -4},                          // Pokemon HQ Lab
    {79, 14, 22, -12, -6, true}, {211, 14, 22, -12, -6, true}, {223, 14, 22, -12, -6, true},  // Complete Pokedex: Slowpoke (Agate), Qwilfish (Gateon), Remoraid (HQ Lab)
    {73, 35, 42, -6, -2},   {319, 36, 44, -6, -2},  {130, 38, 45, -6, -2},  {171, 36, 42, -6, -2}, {321, 38, 45, -6, -2}, {230, 38, 44, -4, 0},  // Citadark Isle
};
/* the levels a fish of this kind has now: the story's, or its own when the story can't be read */
void FishLevels(const FishKind& k, int boss, int& lo, int& hi) {
  if (boss <= 0) {
    lo = k.lo, hi = k.hi;
    return;
  }
  lo = std::clamp(boss + k.olo, 2, 100), hi = std::clamp(boss + k.ohi, lo, 100);
}
constexpr int kFishPerDay = 5;
}  // namespace
bool SettingIsOn(const char* id) {
  const es::Registry& reg = es::Global();
  const size_t i = reg.Find(id);
  return i != es::kNoSetting && reg.ValueOf(i).i != 0;
}
void FishTick(int tick, bool quiet) {
  if (!sWorld.ok || floordata == nullptr) return;
  static bool loaded = false;
  static int day = 0, count = 0;
  static std::string result, wait;  // wait: why a kept fish is still waiting (kept until it is given)
  if (!loaded) {
    loaded = true;
    std::ifstream f(sFolder / "fish_today.txt");
    if (!(f >> day >> count)) day = 0, count = 0;
  }
  std::error_code ec;
  const fs::path req = sFolder / "companion_fish.txt";
  if (tick % 15 == 8) {
    const int today = LocalDay();
    if (today != day) day = today, count = 0;
  }
  if (tick % 15 == 8 && !fs::exists(req, ec)) wait.clear();
  else if (tick % 15 == 8) {
    std::string line;
    {
      std::ifstream f(req);
      std::getline(f, line);
    }
    int nat = 0, level = 0;
    long nonce = 0;
    const bool parsed = std::sscanf(line.c_str(), "%d,%d,%ld", &nat, &level, &nonce) == 3;
    bool known = false;
    const int boss = xd::challenges::StoryBossLevel(GSflagGet(0x3C4));
    const bool complete = SettingIsOn("gameplay.complete_dex");
    for (const FishKind& k : kFish) {
      if (k.complete && !complete) continue;
      int lo = 0, hi = 0;
      FishLevels(k, boss, lo, hi);
      if (k.nat == nat && level >= lo && level <= hi) known = true;
    }
    const bool safe = quiet && windowGetActiveID() == 0 && !PortMenu_Active() && !PortMenu_Pending() && !PortXD_PcTradeBusy();
    std::string msg;
    bool ok = false, done = true;
    if (!parsed || !known) msg = "That fish could not be read.";
    else if (sWorld.xg) msg = "Fishing is off on Pokémon XG.";
    else if (count >= kFishPerDay) msg = "That's all the fish you can keep today. Come back tomorrow!";
    else if (!safe) done = false, wait = "Waiting for you to stand still in the field…";
    else {
      const auto it = sWorld.rowOf.find(nat);
      const int32_t r = it == sWorld.rowOf.end() ? -3 : PortXD_GiftPokemon(it->second, level, 0, 0, 0, 0, 0);
      ok = r >= 0 || r == -1;
      if (ok) {
        count++;
        WriteWhole(sFolder / "fish_today.txt", std::to_string(day) + " " + std::to_string(count) + "\n");
      }
      msg = r >= 0 ? "It joined your party. Save your game to keep it."
            : r == -1 ? "Your party is full, so it went to your PC. Save your game to keep it."
            : r == -2 ? "There's no room in your party or your PC. Make some room, then keep it again."
                      : "The game could not make this Pokémon.";
      std::fprintf(stderr, "[fish] No.%d Lv%d: %s (%d)\n", nat, level, ok ? "given" : "not given", r);
    }
    if (done) {
      wait.clear();
      fs::remove(req, ec);
      result = "{\"n\":" + std::to_string(nonce) + ",\"ok\":" + (ok ? "1" : "0") + ",\"msg\":" + JsonString(msg) + "}";
    }
  }
  if (tick % 30 != 13) return;
  const std::string t = std::string("window.XDFish&&XDFish({\"on\":") + (sWorld.xg ? "0" : "1") + ",\"day\":" + std::to_string(day) +
                        ",\"boss\":" + std::to_string(xd::challenges::StoryBossLevel(GSflagGet(0x3C4))) +
                        ",\"complete\":" + (SettingIsOn("gameplay.complete_dex") ? "1" : "0") +
                        ",\"count\":" + std::to_string(count) + ",\"max\":" + std::to_string(kFishPerDay) +
                        ",\"res\":" + (result.empty() ? "null" : result) + ",\"wait\":" + JsonString(wait) + "});\n";
  static std::string last;
  if (t != last && WriteWhole(sFolder / "fish.js", t)) last = t;
}

/* 0.5.9: the wild grass and overworld Pokemon for the Dex's WHERE tab (wild.js): each place, whether its kind is on, its
   story_levels and Pokemon ([No., lowest, highest, after the story only, rare]). The page works out the levels "now" from boss
   (the story's next boss, as fish.js), so the list itself only changes with the story and the settings. */
void WildTick(int tick) {
  if (tick % 120 != 61 || floordata == nullptr) return;
  const xd::orreds::Data& d = xd::orreds::Current();
  const auto mons = [](const std::vector<xd::orreds::GrassMon>& list) {
    std::string t;
    for (const auto& m : list)
      t += std::string(t.empty() ? "" : ",") + "[" + std::to_string(m.nat) + "," + std::to_string(m.low) + "," + std::to_string(m.high) + "," +
           (m.afterStory ? "1" : "0") + "," + (m.rare ? "1" : "0") + "," + (m.complete ? "1" : "0") + "," + (m.night ? "1" : "0") + "]";
    return t;
  };
  const auto place = [&](const std::string& name, bool story, int lo, int hi, const std::vector<xd::orreds::GrassMon>& list) {
    return "[" + JsonString(name) + "," + (story ? "1" : "0") + "," + std::to_string(lo) + "," + std::to_string(hi) + ",[" + mons(list) + "]]";
  };
  std::string g, o;
  for (const auto& x : d.grass) g += (g.empty() ? "" : ",") + place(x.place, x.story, x.storyLow, x.storyHigh, x.pokemon);
  for (const auto& x : d.overworld) o += (o.empty() ? "" : ",") + place(x.place, x.story, x.storyLow, x.storyHigh, x.pokemon);
  const bool xg = sWorld.xg;
  const std::string t = std::string("window.XDWild&&XDWild({\"boss\":") + std::to_string(xd::challenges::StoryBossLevel(GSflagGet(0x3C4))) +
                        ",\"after\":" + (PortXD_StoryStep(13, nullptr, nullptr) == 1 ? "1" : "0") +
                        ",\"gon\":" + (!xg && SettingIsOn("gameplay.wild_grass") ? "1" : "0") + ",\"oon\":" + (!xg && SettingIsOn("gameplay.overworld_pokemon") ? "1" : "0") +
                        ",\"con\":" + (!xg && SettingIsOn("gameplay.complete_dex") ? "1" : "0") +
                        ",\"g\":[" + g + "],\"o\":[" + o + "]});\n";
  static std::string last;
  if (t != last && WriteWhole(sFolder / "wild.js", t)) last = t;
}
/* ---- 0.6.0: Orre Walker and contests (the companion's MINIGAMES tab) ----
   Party records are read the way the Gen 3 trade reads them (heroGetStatus 3, the save's record in the PC's byte order):
   species row 0x00, friendship 0x06, sheen 0x12, egg flag 0x1D, OT 0x24, personality 0x28, moves 0x80, contest stats 0xAE
   (cool, beauty, cute, smart, tough), contest ribbons 0xB3 (one byte a category: 0 none, 1-4 Normal to Master won),
   Shadow id 0xBA. Nothing is written to the save itself: the player saves the game to keep what changed. */
namespace {
u8* PartyRec(int slot) { return reinterpret_cast<u8*>(heroGetStatus(nullptr, 3, static_cast<u16>(slot))); }
u16 RecU16(const u8* r, size_t at) {
  u16 v;
  std::memcpy(&v, r + at, 2);
  return v;
}
u32 RecU32(const u8* r, size_t at) {
  u32 v;
  std::memcpy(&v, r + at, 4);
  return v;
}
bool RecShiny(const u8* r) {
  const u32 pid = RecU32(r, 0x28), ot = RecU32(r, 0x24);
  return ((pid >> 16) ^ (pid & 0xFFFF) ^ (ot >> 16) ^ (ot & 0xFFFF)) < 8;
}
bool RecEgg(const u8* r) { return (r[0x1D] & 0x80) != 0; }
/* a Shadow Pokemon not yet purified (the same test the party page uses) */
bool RecShadow(const u8* r) { return pokemonIsDarkPokemon(const_cast<u8*>(r)) != 0; }
/* the party slot holding this personality value (not an egg), or -1 */
int SlotOfPid(u32 pid) {
  if (pid == 0) return -1;
  for (int s = 0; s < 6; s++) {
    const u8* r = PartyRec(s);
    if (r != nullptr && RecU16(r, 0x00) != 0 && !RecEgg(r) && RecU32(r, 0x28) == pid) return s;
  }
  return -1;
}
std::string PartyJson() {
  std::string j = "[";
  bool first = true;
  for (int s = 0; s < 6; s++) {
    const u8* r = PartyRec(s);
    if (r == nullptr || RecU16(r, 0x00) == 0) continue;
    char b[320];
    std::snprintf(b, sizeof b,
                  "%s{\"slot\":%d,\"pid\":%u,\"row\":%u,\"sh\":%d,\"egg\":%d,\"shadow\":%d,\"lv\":%u,\"friend\":%u,\"moves\":[%u,%u,%u,%u],"
                  "\"cond\":[%u,%u,%u,%u,%u],\"sheen\":%u,\"rib\":[%u,%u,%u,%u,%u]}",
                  first ? "" : ",", s, static_cast<unsigned>(RecU32(r, 0x28)), static_cast<unsigned>(RecU16(r, 0x00)), RecShiny(r) ? 1 : 0,
                  RecEgg(r) ? 1 : 0, RecShadow(r) ? 1 : 0, static_cast<unsigned>(r[0x11]), static_cast<unsigned>(RecU16(r, 0x06)),
                  static_cast<unsigned>(RecU16(r, 0x80)), static_cast<unsigned>(RecU16(r, 0x84)), static_cast<unsigned>(RecU16(r, 0x88)),
                  static_cast<unsigned>(RecU16(r, 0x8C)), r[0xAE], r[0xAF], r[0xB0], r[0xB1], r[0xB2], r[0x12], r[0xB3] & 7, r[0xB4] & 7,
                  r[0xB5] & 7, r[0xB6] & 7, r[0xB7] & 7);
    j += b;
    first = false;
  }
  return j + "]";
}
std::string ReadRequest(const fs::path& req) {
  std::ifstream f(req);
  std::string line;
  std::getline(f, line);
  return line;
}

/* Orre Walker: one party Pokemon walks with the player. Steps are counted like the Day Care's (the hero's walked distance in
   the field, 5 units a step). Every 128 steps the pal's friendship goes up by 1 (to 255); every 500 steps it may find an
   item (3 at most wait to be collected; COLLECT puts them in the Bag once the player stands still in the field).
   steppal.txt in the companion folder keeps "pid steps-together finds..." between runs. */
const u16 kPalFinds[] = {13, 13, 13, 139, 139, 139, 4, 4, 14, 18, 17, 15, 22, 22, 138, 141, 142, 3, 3, 103, 106, 108, 2, 109, 110, 69, 68};
struct PalState {
  bool loaded = false, dirty = false;
  u32 pid = 0, steps = 0, toFriend = 0, toFind = 0;
  std::vector<u16> finds;
  std::string result, wait;
  int32_t room = -1;
  float x = 0, z = 0, carry = 0;
};
PalState sPal;
void PalSave() {
  std::string t = std::to_string(sPal.pid) + " " + std::to_string(sPal.steps) + " " + std::to_string(sPal.toFriend) + " " + std::to_string(sPal.toFind);
  for (u16 f : sPal.finds) t += " " + std::to_string(f);
  WriteWhole(sFolder / "steppal.txt", t + "\n");
  sPal.dirty = false;
}
void StepPalTick(int tick, bool quiet) {
  if (!sWorld.ok || floordata == nullptr) return;
  PalState& P = sPal;
  if (!P.loaded) {
    P.loaded = true;
    std::ifstream f(sFolder / "steppal.txt");
    unsigned v[4] = {};
    if (f >> v[0] >> v[1] >> v[2] >> v[3]) {
      P.pid = v[0], P.steps = v[1], P.toFriend = v[2], P.toFind = v[3];
      unsigned item = 0;
      while (P.finds.size() < 3 && f >> item) P.finds.push_back(static_cast<u16>(item));
    }
  }
  const int slot = SlotOfPid(P.pid);
  const int32_t room = GSfloorGetCurrent();
  if (slot >= 0 && room != 0 && fightIsFight() == 0) {
    struct { float x, y, z; } now{};
    peopleGetPos(0, 0x64, &now);
    if (room != P.room) {
      P.room = room, P.x = now.x, P.z = now.z;
    } else {
      const float d = std::hypot(now.x - P.x, now.z - P.z);
      P.x = now.x, P.z = now.z;
      if (d > 0.01f && d <= 30.f) {  // not standing, not a jump (warp, cutscene)
        P.carry += d / 5.f;
        while (P.carry >= 1.f) {
          P.carry -= 1.f;
          P.steps++, P.dirty = true;
          if (++P.toFriend >= 128) {
            P.toFriend = 0;
            u8* r = PartyRec(slot);
            const u16 fr = RecU16(r, 0x06);
            if (fr < 255) {
              const u16 up = static_cast<u16>(fr + 1);
              std::memcpy(r + 0x06, &up, 2);  // the record's friendship, like the contest ribbons below
            }
          }
          if (++P.toFind >= 500) {
            P.toFind = 0;
            if (P.finds.size() < 3 && std::rand() % 100 < 60) P.finds.push_back(kPalFinds[static_cast<size_t>(std::rand()) % (sizeof kPalFinds / sizeof kPalFinds[0])]);
          }
        }
      }
    }
  } else {
    P.room = -1;
  }
  if (P.dirty && tick % 600 == 77) PalSave();
  const fs::path req = sFolder / "companion_steppal.txt";
  std::error_code ec;
  if (tick % 15 == 9 && fs::exists(req, ec)) {
    const std::string line = ReadRequest(req);
    char verb[16] = {};
    unsigned long long arg = 0, nonce = 0;
    bool done = true, ok = false;
    std::string msg;
    if (std::sscanf(line.c_str(), "pick %llu,%llu", &arg, &nonce) == 2) {
      if (SlotOfPid(static_cast<u32>(arg)) < 0) msg = "That Pokémon isn't in your party.";
      else {
        if (P.pid != static_cast<u32>(arg)) P.steps = 0, P.toFriend = 0, P.toFind = 0;
        P.pid = static_cast<u32>(arg), ok = true, msg = "Off you go!";
        PalSave();
      }
    } else if (std::sscanf(line.c_str(), "stop,%llu", &nonce) == 1) {
      P.pid = 0, P.steps = 0, P.toFriend = 0, P.toFind = 0, ok = true, msg = "Your pal is resting.";
      PalSave();
    } else if (std::sscanf(line.c_str(), "%15[a-z],%llu", verb, &nonce) == 2 && std::strcmp(verb, "collect") == 0) {
      const bool safe = quiet && windowGetActiveID() == 0 && !PortMenu_Active() && !PortMenu_Pending() && !PortXD_PcTradeBusy();
      if (P.finds.empty()) msg = "Nothing to collect yet.";
      else if (!safe) done = false, P.wait = "Waiting for you to stand still in the field…";
      else {
        int given = 0;
        while (!P.finds.empty() && heroItemAddItemDataId(nullptr, P.finds.front(), 1, -1) == 0) P.finds.erase(P.finds.begin()), given++;
        ok = given > 0;
        msg = P.finds.empty() ? "They went to your Bag." : "Your Bag is full: make some room, then collect the rest.";
        PalSave();
      }
    } else {
      msg = "That request could not be read.";
    }
    if (done) {
      P.wait.clear();
      fs::remove(req, ec);
      P.result = "{\"n\":" + std::to_string(nonce) + ",\"ok\":" + (ok ? "1" : "0") + ",\"msg\":" + JsonString(msg) + "}";
    }
  }
  if (tick % 30 != 21) return;
  std::string t = "window.XDStepPal&&XDStepPal({\"pid\":" + std::to_string(slot >= 0 ? P.pid : 0) + ",\"slot\":" + std::to_string(slot) +
                  ",\"steps\":" + std::to_string(P.steps) + ",\"next\":" + std::to_string(500 - P.toFind) + ",\"finds\":[";
  for (size_t i = 0; i < P.finds.size(); i++) t += (i ? "," : "") + std::to_string(P.finds[i]);
  t += "],\"party\":" + PartyJson() + ",\"res\":" + (P.result.empty() ? "null" : P.result) + ",\"wait\":" + JsonString(P.wait) + "});\n";
  static std::string last;
  if (t != last && WriteWhole(sFolder / "steppal.js", t)) last = t;
}

/* Contests: the companion runs the contest (its rules and the moves' contest data come from the player's Emerald ROM) and
   shows it on the top screen over the game. "begin <pid>" waits for the field, then opens an empty menu page: the game
   holds still while it is open. "end <pid> <category> <rank> <place>" gives the ribbon to the winner (the rank must be the
   next one for that category, as in the GBA games) and closes the page. Holding the controller's buttons down for three
   seconds while the page is open stops the contest (nothing is given). contest.js tells the page. */
/* Contest music (0.6.0): XD's own tracks, read from the player's disc and written once as WAV files into music/ for the
   contest's top-screen page (contest_tv.html plays them; the game's own sound is turned down while a contest runs).
   Battle Bingo's battle theme for the rounds; the "stage" result jingles for 1st to 4th place. Nothing of the game in the app. */
constexpr int kMusicVersion = 2;  // 2 (0.5.9): a looping track is written as its intro (_in) and its loop, for a clean loop
const char* const kContestTracks[][2] = {{"stm_bgm_B_bingo.fsys", "contest_round"},      {"stm_bgm_bingo.fsys", "contest_intro"},
                                         {"stm_bgm_stage_perfect.fsys", "contest_1st"},  {"stm_bgm_stage_verygood.fsys", "contest_2nd"},
                                         {"stm_bgm_stage_good.fsys", "contest_3rd"},     {"stm_bgm_stage_bad.fsys", "contest_4th"}};
constexpr int kContestTrackCount = static_cast<int>(sizeof kContestTracks / sizeof kContestTracks[0]);
struct MusicState {
  int step = -1;  // -1: check the marker; 0..n-1: read that archive; n: decoding; n+1: done
  std::vector<std::vector<uint8_t>> archives;
  std::atomic<int> made{-1};  // set by the worker when it is done
};
MusicState sMusic;
bool WriteWav(const fs::path& to, const engine::audio::Pcm& pcm) {
  const int ch = pcm.Channels();
  const size_t frames = pcm.Frames();
  if (ch < 1 || frames == 0) return false;
  const uint32_t data = static_cast<uint32_t>(frames * static_cast<size_t>(ch) * 2), rate = static_cast<uint32_t>(pcm.rate);
  std::string out;
  out.reserve(44 + data);
  auto u32 = [&](uint32_t v) { for (int i = 0; i < 4; i++) out.push_back(static_cast<char>(v >> (8 * i))); };
  auto u16 = [&](uint16_t v) { out.push_back(static_cast<char>(v)), out.push_back(static_cast<char>(v >> 8)); };
  out += "RIFF", u32(36 + data), out += "WAVEfmt ", u32(16), u16(1), u16(static_cast<uint16_t>(ch)), u32(rate), u32(rate * static_cast<uint32_t>(ch) * 2),
      u16(static_cast<uint16_t>(ch * 2)), u16(16), out += "data", u32(data);
  for (size_t i = 0; i < frames; i++)
    for (int k = 0; k < ch; k++) u16(static_cast<uint16_t>(static_cast<int16_t>(std::lround(std::clamp(pcm.ch[k][i], -1.f, 1.f) * 32767.f))));
  return WriteWhole(to, out);
}
int DecodeContestMusic(const fs::path& dir, const std::vector<std::vector<uint8_t>>& archives) {
  int made = 0;
  for (int t = 0; t < kContestTrackCount; t++) {
    const std::vector<uint8_t>& b = archives[static_cast<size_t>(t)];
    FsysArchive a{};
    if (b.empty() || !Fsys_Open(b.data(), b.size(), &a)) continue;
    int hi = -1, bi = -1;
    for (uint32_t i = 0; i < a.count; i++) {
      FsysEntry e{};
      if (!Fsys_Entry(&a, i, &e)) continue;
      if (e.type == 20 && hi < 0) hi = static_cast<int>(i);
      if (e.type == 21 && bi < 0) bi = static_cast<int>(i);
    }
    if (hi < 0 || bi < 0) continue;
    auto get = [&](int i) {
      uint32_t n = 0;
      uint8_t* p = Fsys_Extract(&a, static_cast<uint32_t>(i), &n);
      std::vector<uint8_t> v(p, p + (p != nullptr ? n : 0));
      std::free(p);
      return v;
    };
    engine::audio::Pcm pcm;
    engine::audio::LoopPoints loop;
    engine::audio::StreamInfo info;
    std::string error;
    if (!engine::audio::DecodeStream(get(hi), get(bi), pcm, loop, info, error)) {
      std::fprintf(stderr, "[contest] music %s: %s\n", kContestTracks[t][0], error.c_str());
      continue;
    }
    /* a track with a loop (the rounds' theme): the part before the loop (<name>_in.wav, played once) and the loop itself
       (<name>.wav, which the page repeats), so it goes round from the game's own loop point, not from the very start */
    const std::string name = kContestTracks[t][1];
    bool ok = false;
    if (loop.found && loop.end > loop.start && loop.end <= pcm.Frames()) {
      const auto part = [&](uint64_t from, uint64_t to) {
        engine::audio::Pcm p;
        p.rate = pcm.rate;
        for (const auto& c : pcm.ch) p.ch.emplace_back(c.begin() + static_cast<std::ptrdiff_t>(from), c.begin() + static_cast<std::ptrdiff_t>(to));
        return p;
      };
      ok = WriteWav(dir / (name + ".wav"), part(loop.start, loop.end)) && (loop.start == 0 || WriteWav(dir / (name + "_in.wav"), part(0, loop.start)));
      std::fprintf(stderr, "[contest] music %s: a %.1f s intro and a %.1f s loop\n", name.c_str(), static_cast<double>(loop.start) / pcm.rate,
                   static_cast<double>(loop.end - loop.start) / pcm.rate);
    } else {
      ok = WriteWav(dir / (name + ".wav"), pcm);
    }
    if (ok) made++;
  }
  return made;
}
void ContestMusicTick(bool quiet) {
  MusicState& M = sMusic;
  const fs::path dir = sFolder / "music";
  if (M.step == -1) {
    std::ifstream f(dir / "contest.txt");
    int v = 0;
    M.step = (f >> v) && v == kMusicVersion ? kContestTrackCount + 1 : 0;
    return;
  }
  if (M.step < kContestTrackCount) {
    if (!quiet) return;  // the disc is read while the game stands still in the field
    M.archives.push_back(xd::kit2::DiscFile(kContestTracks[M.step][0]));
    M.step++;
    if (M.step == kContestTrackCount) {
      std::error_code ec;
      fs::create_directories(dir, ec);
      std::thread([dir, archives = std::move(M.archives)]() {
        const int made = DecodeContestMusic(dir, archives);
        if (made == kContestTrackCount) WriteWhole(dir / "contest.txt", std::to_string(kMusicVersion) + "\n");
        std::fprintf(stderr, "[contest] music: %d of %d tracks made from the disc\n", made, kContestTrackCount);
        sMusic.made = made;
      }).detach();
      M.archives.clear();
    }
    return;
  }
  if (M.step == kContestTrackCount && M.made.load() >= 0) M.step = kContestTrackCount + 1;
}
/* the game's own sound, turned down while a contest is on the top screen (its music would play under the TV's) */
float GameVolume() {
  const es::Registry& reg = es::Global();
  return reg.Find("audio.master_volume") != es::kNoSetting ? static_cast<float>(reg.Int("audio.master_volume").Get()) / 100.f : 1.f;
}
float MusicVolume() {
  const es::Registry& reg = es::Global();
  float v = GameVolume();
  if (reg.Find("audio.music_volume") != es::kNoSetting) v *= static_cast<float>(reg.Int("audio.music_volume").Get()) / 100.f;
  return v;
}
bool ContestOpenPage();
struct ContestState {
  bool live = false, closeNow = false;
  u32 pid = 0;
  std::string result, wait;
  int frames = 0, lastPress = -1;  // lastPress: the frame the buttons went down (-1: none held)
  u32 bgm = 0xFFFFFFFFu;            // the game's music, paused while the contest is on (0.5.9)
  int cryUntil = 0;                 // the frame the sound goes down again after an appeal's cry
};
ContestState sContest;
void ContestWrite() {
  const std::string t = std::string("window.XDContest&&XDContest({\"live\":") + (sContest.live ? "1" : "0") + ",\"pid\":" +
                        std::to_string(sContest.pid) + ",\"on\":" + (sWorld.xg ? "0" : "1") + ",\"vol\":" + std::to_string(std::lround(MusicVolume() * 100.f)) + ",\"party\":" + PartyJson() + ",\"res\":" +
                        (sContest.result.empty() ? "null" : sContest.result) + ",\"wait\":" + JsonString(sContest.wait) + "});\n";
  static std::string last;
  if (t != last && WriteWhole(sFolder / "contest.js", t)) last = t;
}
/* the end of a contest: the ribbon, if won; returns the message */
std::string ContestEnd(u32 pid, int cat, int rank, int place, bool& ok) {
  ok = false;
  const int slot = SlotOfPid(pid);
  if (slot < 0) return "That Pokémon isn't in your party any more.";
  if (place != 1) return "No ribbon this time. Keep trying!";
  u8* r = PartyRec(slot);
  const int have = r[0xB3 + cat] & 7;
  if (rank > have) return "That rank isn't open yet: win the one before it first.";
  if (rank < have) return "It already has this ribbon.";
  r[0xB3 + cat] = static_cast<u8>((r[0xB3 + cat] & ~7) | (rank + 1));
  ok = true;
  std::fprintf(stderr, "[contest] ribbon: category %d rank %d to party slot %d\n", cat, rank, slot);
  return "It won the ribbon! Save your game to keep it.";
}
void ContestRequest(bool quiet) {
  const fs::path req = sFolder / "companion_contest.txt";
  std::error_code ec;
  if (!fs::exists(req, ec)) {
    if (!sContest.live) sContest.wait.clear();
    return;
  }
  const std::string line = ReadRequest(req);
  unsigned long long pid = 0, nonce = 0;
  int cat = 0, rank = 0, place = 0;
  bool done = true, ok = false;
  std::string msg;
  if (std::sscanf(line.c_str(), "begin %llu,%llu", &pid, &nonce) == 2) {
    const int slot = SlotOfPid(static_cast<u32>(pid));
    const bool safe = quiet && windowGetActiveID() == 0 && !PortMenu_Active() && !PortMenu_Pending() && !PortXD_PcTradeBusy();
    if (sContest.live) ok = true, msg = "The contest is on.";
    else if (sWorld.xg) msg = "Contests are off on Pokémon XG.";
    else if (slot < 0) msg = "That Pokémon isn't in your party.";
    else if (RecShadow(PartyRec(slot))) msg = "A Shadow Pokémon can't enter a contest. Purify it first.";
    else if (!safe) done = false, sContest.wait = "Waiting for you to stand still in the field…";
    else if (!ContestOpenPage()) done = false, sContest.wait = "Waiting for the game…";
    else sContest.live = true, sContest.pid = static_cast<u32>(pid), ok = true, msg = "The contest is on.";
  } else if (std::sscanf(line.c_str(), "end %llu %d %d %d,%llu", &pid, &cat, &rank, &place, &nonce) == 5 && cat >= 0 && cat < 5 && rank >= 0 &&
             rank < 4 && place >= 1 && place <= 4) {
    msg = sContest.live && sContest.pid == static_cast<u32>(pid) ? ContestEnd(static_cast<u32>(pid), cat, rank, place, ok) : "That contest isn't running.";
    sContest.closeNow = sContest.live;
  } else if (std::sscanf(line.c_str(), "cancel,%llu", &nonce) == 1) {
    msg = "The contest stopped.";
    if (sContest.live) std::fprintf(stderr, "[contest] stopped from the companion\n");
    sContest.closeNow = sContest.live;
  } else {
    msg = "That request could not be read.";
  }
  if (done) {
    sContest.wait.clear();
    fs::remove(req, ec);
    sContest.result = "{\"n\":" + std::to_string(nonce) + ",\"ok\":" + (ok ? "1" : "0") + ",\"msg\":" + JsonString(msg) + "}";
  }
}
/* 0.5.9: an appeal's cry (companion_cry.txt: the species row). The game's sound is turned down while the TV plays, so it
   comes up for the cry alone (the game's music is paused for the whole contest, ContestPageOpen) and goes down again. */
void ContestCry(ContestState& C) {
  if (C.cryUntil > 0 && C.frames >= C.cryUntil) C.cryUntil = 0, PortAudio_SetVolume(0.f);
  const fs::path req = sFolder / "companion_cry.txt";
  std::error_code ec;
  if (!fs::exists(req, ec)) return;
  const std::string line = ReadRequest(req);
  fs::remove(req, ec);
  const unsigned long row = std::strtoul(line.c_str(), nullptr, 10);
  const u32 snd = row > 0 && row < 0x200 ? PortXD_CrySoundOf(static_cast<u32>(row)) : 0;
  if (snd == 0) return;
  PortAudio_SetVolume(GameVolume());
  GSsndPlayNow(snd);
  C.cryUntil = C.frames + 90;  // a cry is under a second and a half
}
bool ContestPageFrame(void*, const PortMenuInput* in) {
  ContestState& C = sContest;
  C.frames++;
  /* a way out from the controller if the companion is gone: any buttons held down for three seconds. (Two presses within two
     seconds stopped contests in build 22: players press A out of habit while the TV plays.) */
  if (in != nullptr && in->held != 0) {
    if (C.lastPress < 0) C.lastPress = C.frames;
    if (C.frames - C.lastPress >= 180 && !C.closeNow) {
      C.closeNow = true;
      std::fprintf(stderr, "[contest] buttons held for 3 seconds: the contest stops\n");
    }
  } else {
    C.lastPress = -1;
  }
  if (C.frames % 15 == 4) ContestRequest(true);
  if (C.frames % 30 == 11) ContestWrite();
  if (C.frames % 4 == 2) ContestCry(C);
  return !C.closeNow;
}
void ContestPageOpen(void*) {
  sContest.frames = 0, sContest.lastPress = -1, sContest.closeNow = false;
  PortAudio_SetVolume(0.f);  // the TV plays the contest's music; the game's own sound waits
  sContest.bgm = soundPauseBGMEX(0, 0), sContest.cryUntil = 0;  // its music paused too, so only the cries come up (ContestCry)
  std::fprintf(stderr, "[contest] the game is paused for the contest\n");
}
void ContestPageClose(void*) {
  sContest.live = false, sContest.closeNow = false;
  PortAudio_SetVolume(GameVolume());
  soundContinueBGMEX(sContest.bgm, 500, 0), sContest.bgm = 0xFFFFFFFFu;
  ContestWrite();
  std::fprintf(stderr, "[contest] the contest is over; the game goes on\n");
}
const PortMenuPage kContestPage{"contest", ContestPageOpen, ContestPageFrame, ContestPageClose, nullptr};
bool ContestOpenPage() { return PortMenu_Open(&kContestPage); }
void ContestTick(int tick, bool quiet) {
  if (!sWorld.ok || floordata == nullptr || sContest.live) return;  // while it runs, the page's frames do the work
  if (tick % 30 == 19) ContestMusicTick(quiet);
  if (tick % 15 == 6) ContestRequest(quiet);
  if (tick % 30 == 25) ContestWrite();
}
}  // namespace
/* ---- 0.5.9: fast travel and PURIFY NOW (companion_act.txt, travel.js) ----
   Fast travel is the world map's own jump: floorLink(floor, 0), the place's main entrance, and the world map's visited mark.
   The world map's table is only in memory while the world map is on screen, so its floors and flags are kept from the
   last time it was read (travel_places.txt). Allowed only while quiet in the field, not in a pushed room, from a place the
   world map itself lists as unlocked, and never in the story's Citadark Isle part (story 890 to the end at 960), which
   the player must not leave. */
namespace {
struct TravelPlace {
  u32 floor = 0, flag = 0, key = 0;
};
std::vector<TravelPlace> sTravel;
void TravelLoad() {
  static bool loaded = false;
  if (loaded) return;
  loaded = true;
  std::ifstream f(sFolder / "travel_places.txt");
  TravelPlace t;
  while (f >> t.floor >> t.flag) {
    t.key = 0;
    sTravel.push_back(t);
  }
}
void TravelRemember(const std::vector<TravelPlace>& places) {
  if (places.empty()) return;
  sTravel = places;
  std::string t;
  for (const TravelPlace& p : places) t += std::to_string(p.floor) + " " + std::to_string(p.flag) + "\n";
  WriteWhole(sFolder / "travel_places.txt", t);
}
bool TravelUnlocked(const TravelPlace& p) { return p.flag == 0 || GSflagGet(p.flag) != 0; }
u32 TravelKey(TravelPlace& p) {
  if (p.key == 0 && p.floor != 0 && p.floor < 0x10000) p.key = floorGetPlaceName(p.floor);
  return p.key;
}
/* why fast travel can't go now ("" = it can) */
std::string TravelWhy(bool quiet) {
  if (sTravel.empty()) return "Open the world map in the game once: its places are read while it is on screen.";
  if (floordata == nullptr || GSfloorGetCurrent() == 0) return "Waiting for the game.";
  if (fightIsFight() != 0) return "Not during a battle.";
  const u32 story = GSflagGet(0x3C4);
  if (story >= 890 && story < 960) return "Not now: Citadark Isle has to be finished first.";
  if (GSfloorIsFloorPushed()) return "Not from here.";
  if (!quiet || windowGetActiveID() != 0 || PortMenu_Active() || PortMenu_Pending() || PortXD_PcTradeBusy())
    return "Stand still in the field for a moment, with no menu open.";
  const u32 here = floorGetPlaceName(static_cast<u32>(GSfloorGetCurrent()));
  bool known = false;
  for (TravelPlace& p : sTravel)
    if (TravelUnlocked(p) && here != 0 && TravelKey(p) == here) known = true;
  if (!known) return "Only from a place on the world map.";
  return "";
}
/* 0.5.9: the Gen 3 trade opens after the first visit to Gateon Port: its world-map place marked visited (2), the player
   standing there, or the story past the Agate elder (Gateon comes before Agate) */
bool GateonVisited() {
  if (floordata == nullptr || GSfloorGetCurrent() == 0) return false;
  if (GSflagGet(0x3C4) >= 270) return true;
  const u32 gateon = floorGetPlaceName(153);  // room 153: Gateon Port (the test kit's room list)
  if (gateon == 0) return false;
  if (floorGetPlaceName(static_cast<u32>(GSfloorGetCurrent())) == gateon) return true;
  for (TravelPlace& p : sTravel)
    if (TravelKey(p) == gateon && p.flag != 0 && GSflagGet(p.flag) == 2) return true;
  return false;
}
/* 0.5.9: the POKé SPOTS page (spots.js). The game counts steps, not time (esaba.cpp): with snacks out and no visitor,
   one may come once flag4 reaches limitA and surely by limitB; a visitor eats a snack every "rate" steps (flag8 counts
   toward it) and leaves when they are gone. When a visitor first shows up is noted here (the game keeps no time). */
void SpotsTick(int tick) {
  const EsaData* spots = static_cast<const EsaData*>(esabadata);  // relglobal.h has them as void*
  const EsaAppData* app = static_cast<const EsaAppData*>(esabaappdata);
  if (tick % 60 != 17 || spots == nullptr || esabadata_number == nullptr || app == nullptr || floordata == nullptr || GSfloorGetCurrent() == 0)
    return;
  static uint32_t seenId[3] = {0, 0, 0};
  static long long seenAt[3] = {0, 0, 0};
  const long long now = static_cast<long long>(std::time(nullptr));
  std::string t = "window.XDSpots&&XDSpots({\"a\":" + std::to_string(app->limitA) + ",\"b\":" + std::to_string(app->limitB) + ",\"spots\":[";
  const u32 n = std::min<u32>(*esabadata_number, 3);
  for (u32 i = 0; i < n; i++) {
    const EsaData& d = spots[i];
    const u32 id = GSflagGet(d.flagID), num = GSflagGet(d.flagNum);
    if (id != seenId[i]) seenId[i] = id, seenAt[i] = id != 0 ? now : 0;
    int lo = 0, hi = 0;
    uint32_t count = 0;
    if (id != 0)
      if (auto* rows = static_cast<SpotRowView*>(PortXD_SpotList(static_cast<int>(i), &count)))
        for (uint32_t k = 0; k < count && k < 64; k++)
          if (rows[k].id == id) lo = rows[k].minLevel, hi = rows[k].maxLevel;
    t += (i ? "," : "") + std::string("{\"row\":") + std::to_string(id) + ",\"num\":" + std::to_string(num) + ",\"rate\":" +
         std::to_string(id != 0 ? esabaGetDigestRate(i) : 0) + ",\"eaten\":" + std::to_string(GSflagGet(d.flag8)) + ",\"steps\":" +
         std::to_string(GSflagGet(d.flag4)) + ",\"paused\":" + (GSflagGet(d.flag14) != 0 ? "1" : "0") + ",\"lo\":" + std::to_string(lo) +
         ",\"hi\":" + std::to_string(hi) + ",\"ago\":" + std::to_string(seenAt[i] ? (now - seenAt[i]) / 60 : -1) + "}";
  }
  t += "]});\n";
  static std::string last;
  if (t != last && WriteWhole(sFolder / "spots.js", t)) last = t;
}
void ActTick(int tick, bool quiet) {
  TravelLoad();
  static std::string result;
  std::error_code ec;
  const fs::path req = sFolder / "companion_act.txt";
  if (tick % 15 == 9 && fs::exists(req, ec)) {
    std::string line;
    {
      std::ifstream f(req);
      std::getline(f, line);
    }
    fs::remove(req, ec);
    const size_t comma = line.find(',');
    const std::string cmd = line.substr(0, comma);
    const long nonce = comma != std::string::npos ? std::atol(line.c_str() + comma + 1) : 0;
    const std::string why = TravelWhy(quiet);
    bool ok = false;
    std::string msg;
    if (cmd.rfind("travel ", 0) == 0) {
      const u32 floor = static_cast<u32>(std::strtoul(cmd.c_str() + 7, nullptr, 10));
      const TravelPlace* to = nullptr;
      for (const TravelPlace& p : sTravel)
        if (p.floor == floor) to = &p;
      if (!why.empty()) msg = why;
      else if (to == nullptr || !TravelUnlocked(*to)) msg = "That place isn't on the world map yet.";
      else if (static_cast<u32>(GSfloorGetCurrent()) == floor) msg = "You are already there.";
      else {
        ok = PortXD_DevGameAction(("travel " + std::to_string(floor) + " " + std::to_string(to->flag)).c_str());
        msg = ok ? "On the way." : "The game couldn't take it now.";
      }
    } else if (cmd == "hard 1" || cmd == "hard 0") {
      const bool on = cmd == "hard 1";
      if (floordata == nullptr || GSfloorGetCurrent() == 0) msg = "Load your save first.";
      else if (on && !PortXD_OrreHardOpen()) msg = PortXD_OrreHard() != 0 ? "Hard can't be chosen again on this save." : "Hard is chosen on a new save, before its first battle.";
      else {
        ok = PortXD_OrreHardSet(on ? 1 : 0) != 0;
        msg = on ? "Challenge mode on: save in the game to keep it." : "Back to Original, for good: save in the game to keep it.";
      }
    } else if (cmd == "purify") {
      const bool safe = floordata != nullptr && GSfloorGetCurrent() != 0 && fightIsFight() == 0 && !GSfloorIsFloorPushed() && quiet &&
                        windowGetActiveID() == 0 && !PortMenu_Active() && !PortMenu_Pending() && !PortXD_PcTradeBusy();
      if (!safe) msg = "Stand still in the field for a moment, with no menu open.";
      else {
        ok = PortXD_DevGameAction("purify");
        msg = ok ? "The Relic Stone's purification starts." : "The game couldn't take it now.";
      }
    } else {
      msg = "That request could not be read.";
    }
    result = "{\"n\":" + std::to_string(nonce) + ",\"ok\":" + (ok ? "1" : "0") + ",\"msg\":" + JsonString(msg) + "}";
    std::fprintf(stderr, "[companion] %s: %s\n", cmd.c_str(), msg.c_str());
  }
  if (tick % 30 != 13) return;
  std::string t = "window.XDTravel&&XDTravel({\"places\":[";
  for (size_t i = 0; i < sTravel.size(); i++)
    t += (i ? "," : "") + std::string("{\"floor\":") + std::to_string(sTravel[i].floor) + ",\"ok\":" + (TravelUnlocked(sTravel[i]) ? "1" : "0") + "}";
  t += "],\"hard\":" + std::to_string(floordata != nullptr && GSfloorGetCurrent() != 0 ? PortXD_OrreHard() : -1) + ",\"hardok\":" +
       std::to_string(floordata != nullptr && GSfloorGetCurrent() != 0 ? PortXD_OrreHardOpen() : 0);
  t += ",\"gateon\":" + std::string(GateonVisited() ? "1" : "0") + ",\"why\":" + JsonString(TravelWhy(quiet)) + ",\"here\":" + std::to_string(floordata != nullptr ? GSfloorGetCurrent() : 0) +
       ",\"res\":" + (result.empty() ? "null" : result) + "});\n";
  static std::string last;
  if (t != last && WriteWhole(sFolder / "travel.js", t)) last = t;
}
}  // namespace
extern "C" int PortXD_TradeOpen(void) {
  static int open = 0;  // once open, open for this run (a save loaded later is checked again on the next start)
  if (!open && GateonVisited()) open = 1;
  return open;
}
void CompanionLive(int tick) {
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
  PortXD_CompanionGba(sFolder.string().c_str(), tick, quiet ? 1 : 0); // Gen 3 trade (companion_gba.cpp)
  static bool redoOnce = false; // 0.3.1: Mew's models were made with a black face; made again with the face fixed
  if (!redoOnce) {
    redoOnce = true;
    std::error_code ec;
    if (!fs::exists(sFolder / FacesDir() / ".remade1", ec)) {
      for (const char* kind : {"still", "idle", "spin"}) fs::remove(sFolder / FacesDir() / (std::string("151_") + kind + ".txt"), ec);
      WriteWhole(sFolder / FacesDir() / ".remade1", "Mew\n");
    }
  }
  PortXD_CompanionBattle(sFolder.string().c_str(), tick); // battle page (companion_battle.cpp)
  KitTick(tick, quiet);     // the test kit (developer menu on only): before the rewards, which it can ask to run now
  RewardsTick(tick, quiet); // rumors, Mystery Gifts and item rewards (rewards.js, companion_gift.txt, companion_claim.txt)
  IconsTick();              // the box icons from the disc, a few per frame until all are written
  SlotTick(tick);
  DayCareTick(tick, quiet); // the Day Care (day_care.cpp, daycare.js, companion_daycare.txt)
  FishTick(tick, quiet);
  WildTick(tick);           // 0.5.9: the wild grass and overworld Pokemon for the Dex's WHERE tab (wild.js)    // 0.5.9: fishing, the companion's MINIGAMES tab (companion_fish.txt, fish.js)
  StepPalTick(tick, quiet); // 0.6.0: Orre Walker (companion_steppal.txt, steppal.js)
  ContestTick(tick, quiet); // 0.6.0: contests (companion_contest.txt, contest.js; the game pauses while one runs)
  ActTick(tick, quiet);     // 0.5.9: fast travel and PURIFY NOW (companion_act.txt, travel.js)
  SpotsTick(tick);          // 0.5.9: the POKé SPOTS page (spots.js)
  RoomMapTick(tick, quiet); // the room map (rooms/<id>.js, here.js)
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
