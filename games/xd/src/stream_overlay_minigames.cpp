/* The companion feed's minigames (the Day Care, fishing, the wild Pokemon list, Orre Walker, contests): split out of stream_overlay.cpp (0.6.0) without changes. */
#include "stream_overlay_in.h"

namespace xd::stream {
namespace in {

/* the Day Care (0.5.8): steps each frame, the page's requests (companion_daycare.txt) and its view (daycare.js) */
void DayCareTick(int tick, bool quiet) {
  if (!sWorld.ok || sWorld.xg || floordata == nullptr) return;
  if (tick % 600 == 300 && !quiet) PortXD_MythicalEventFlags();  // 0.5.9: Mew and Deoxys already on a save (day_care.cpp)
  if (!sWorld.daycare) return;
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
/* ---- fishing (the companion's MINIGAMES tab). 0.5.9.1: as the main series: the page hooks a fish (companion_fish.txt
   "nat,level,spot,nonce") and a wild battle with it starts here once the player stands still in the field
   (unown_field.cpp, PortXD_FishBattle): it is caught with the player's own balls, so there is no daily limit any more (0.5.9
   gave a kept fish through the gift path, 5 a day). Off on XG. fish.js gives the page the answer. Only the species and
   levels the page's spots can give are accepted. */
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
bool SettingIsOn(const char* id) {
  const es::Registry& reg = es::Global();
  const size_t i = reg.Find(id);
  return i != es::kNoSetting && reg.ValueOf(i).i != 0;
}
std::string ReadRequest(const fs::path& req);  // below
void FishTick(int tick, bool quiet) {
  if (!sWorld.ok || floordata == nullptr) return;
  static std::string result, wait;  // wait: why a hooked fish is still waiting for its battle
  std::error_code ec;
  /* 0.5.9.1: the page's fishing as it goes (companion_fishfx.txt "cast", "bite", "hook", "stop"): the hero's pose and rod,
     and on a bite the game's own "!" over him; checked every other frame so it keeps up with the page */
  if (tick % 2 == 0) {
    const fs::path fx = sFolder / "companion_fishfx.txt";
    if (fs::exists(fx, ec)) {
      const std::string what = ReadRequest(fx);
      fs::remove(fx, ec);
      const std::string w = what.substr(0, what.find_first_of(" \r\n"));
      if ((w != "bite" && w != "cast") || (windowGetActiveID() == 0 && !PortMenu_Active() && !sWorld.xg)) PortXD_FishFx(w.c_str());  // the pose, the rod and the bite's "!"
      else std::fprintf(stderr, "[fishing] the page's %s, not shown: %s\n", w.c_str(), sWorld.xg ? "Pokemon XG" : windowGetActiveID() != 0 ? "a window is open" : "a menu is open");
    }
  }
  const fs::path req = sFolder / "companion_fish.txt";
  if (tick % 15 == 8 && !fs::exists(req, ec)) wait.clear();
  else if (tick % 15 == 8) {
    std::string line;
    {
      std::ifstream f(req);
      std::getline(f, line);
    }
    int nat = 0, level = 0, spot = -1;
    long nonce = 0;
    const bool parsed = std::sscanf(line.c_str(), "%d,%d,%d,%ld", &nat, &level, &spot, &nonce) == 4;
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
    const auto it = sWorld.rowOf.find(nat);
    if (!parsed || !known || spot < 0 || spot > 4 || it == sWorld.rowOf.end()) msg = "That fish could not be read.";
    else if (sWorld.xg) msg = "Fishing is off on Pokémon XG.";
    else if (!safe) done = false, wait = "Waiting for you to stand still in the field…";
    else {
      const int r = PortXD_FishBattle(it->second, level, spot);
      if (r == 0) done = false, wait = "Waiting for the game…";
      else ok = r > 0, msg = r > 0 ? "A wild battle! Catch it in your game." : "The game could not start its battle.";
      std::fprintf(stderr, "[fish] No.%d Lv%d at spot %d: %s\n", nat, level, spot, r > 0 ? "its battle starts" : r == 0 ? "waits" : "no battle");
    }
    if (done) {
      wait.clear();
      fs::remove(req, ec);
      result = "{\"n\":" + std::to_string(nonce) + ",\"ok\":" + (ok ? "1" : "0") + ",\"msg\":" + JsonString(msg) + "}";
    }
  }
  if (tick % 10 != 3) return;  // 0.5.9.1: a third of a second (was 1 s), for "water" as he turns
  /* 0.5.9.1: water: whether he stands facing water (1), not (0), or it can't be told (-1): CAST only facing water */
  const std::string t = std::string("window.XDFish&&XDFish({\"on\":") + (sWorld.xg ? "0" : "1") + ",\"water\":" + std::to_string(PortXD_FishWater()) +
                        ",\"boss\":" + std::to_string(xd::challenges::StoryBossLevel(GSflagGet(0x3C4))) +
                        ",\"complete\":" + (SettingIsOn("gameplay.complete_dex") ? "1" : "0") +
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
  if (C.frames % 15 == 12) FeedStamps();  // 0.5.9.1: the page's change list too (the companion feed's own tick is held with the game)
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

}  // namespace in
}  // namespace xd::stream
