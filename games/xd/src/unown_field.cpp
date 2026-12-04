/* Overworld Unown (0.6): 26 Unown standing in rooms around Orre, one letter each, once per save. Talk to one (A, close to it)
   for a wild battle with that letter; catch it and it is gone from that save. Setting gameplay.overworld_unown (Enhanced on,
   Original off; never on XG).

   - The model: the Pokemon's own battle model from the player's disc (Sequence_LoadPokemon, variant = the letter), shown in
     the room's scene, as tested with the test kit's field Pokemon test (v0.5.2).
   - Where: each spot is "this room, a few steps into it from entrance N" (the room's own entrance list), picked from the
     test kit's room survey (2026-12-02).
   - Solid: the player is kept outside a small circle around it each frame.
   - Battle: the Poke Spot wild battle row (Cave), armed with the species, the level and a personality value that makes that
     letter (script_gifts.cpp).
   - Caught: the catch hook (script_events.cpp) tells us; the save extension "unown_field" keeps the 26 letters caught. */
#include "xd_challenges.h"
#include "xd_save_ext.h"

#include <dolphin/pad.h>
#include <settings.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <chrono>
#include <ctime>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

extern "C" {
struct UfVec {
  float x, y, z;
};
struct GSthread;
GSthread* GSthreadCreate(uint8_t affinity, uint32_t group, uint32_t stackSize, uint8_t usesFPU, uint8_t autoStart, void* entry);
int32_t GSfloorGetCurrentFloorGroupID(void);
int32_t GSfloorGetCurrent(void);
extern void* floordata;
bool GSfloorIsFloorPushed(void);
uint8_t fightIsFight(void);
int32_t windowGetActiveID(void);
bool PortMenu_Active(void);
void* Sequence_LoadPokemon(uint16_t id, uint32_t variant, bool rare);
void* Sequence_GetGSmodel(void* seq);
void Sequence_SetVisibility(void* seq, bool visible);
void Sequence_DoAnimation(void* seq, int index);
void GSmodelSetPosition(void* model, UfVec* position);
void GSmodelSetScale(void* model, UfVec* scale);
void GSmodelSetRotation(void* model, UfVec* rotation);
void GSmodelSetBoundCheck(void* model, uint8_t enable);
void GSmodelSetRenderCamera(void* model, void* camera);
uintptr_t pokemonGetStatus(void* pokemon, uint16_t id, uint16_t kind, uint16_t index);
uint16_t pokemonBiosGetPokemonDataId(void* pokemon);
void peopleGetPos(uint32_t groupID, uint32_t peopleID, UfVec* out);
void peopleSetPos(uint32_t groupID, uint32_t peopleID, UfVec* pos);
uint32_t peopleGetHumanID(int32_t groupID, int32_t peopleID);
void* peopleSearchID(void* searchID);
void peopleBiosGetRot(void* work, UfVec* out);
int32_t floorDataBiosGetPosListData(uint32_t idx, float* pos, float* angle);
uint32_t PortXD_WildRowOfSpot(int32_t spot);
int PortXD_WildArm(int32_t species, int32_t level);
int PortXD_WildArmRnd(int32_t species, int32_t level, uint32_t rnd);
uint32_t scriptEncount(uint16_t id, uint8_t fade, int32_t noFade);
uint8_t fightFloorIsGcHeroWin(void* floor, uint32_t result);
uint32_t fightGetFightResultId(void);
void* fightEncountDataBiosGetPtr(uint16_t id);
uint16_t fightEncountDataBiosGetFightFloorDataId(void* data);
int PortXD_IsXG(void);
uint8_t GSsndPlayNow(uint32_t id);
uint32_t PortXD_CrySoundOf(uint32_t row);
}

namespace {

constexpr uint16_t kUnownRow = 201;
/* size: the test kit can change it while playing (SIZE buttons), to settle on one; solid and talk reach follow it
   (×4 was the field test's pick: solid 5, talk 11) */
float sScale = 1.5f;
/* the rumor legendaries (0.5.8): each has a home, a room and a place picked by the player with the test kit's PLACE A
   LEGENDARY HERE (2026-12-02). stream_overlay.cpp works out which are unlocked (the chains) and hands that over
   (PortXD_LegendHomes); the one unlocked and not yet caught in this room stands there. Latias and Latios share a home: Latios
   comes once Latias is caught. Spot index kLegend; the test kit's LEGEND SIZE multiplies the home's own size. */
constexpr int kLegend = 100;
struct Home {
  int nat;
  uint16_t room;
  float x, y, z, face, size;
  uint8_t level;
};
const Home kHomes[] = {  // Regirock, Groudon and Kyogre (x3, in the water) moved with the test kit on Dec 3
    {377, 0x5A, -4.35f, 0.00f, -64.71f, -0.0011f, 1.0f, 45},      // Regirock: Rock Poké Spot
    {378, 0x5C, 0.43f, 0.00f, 6.11f, 6.2322f, 1.0f, 45},        // Regice: Cave Poké Spot
    {379, 0x40, 92.33f, 0.00f, -180.26f, 0.0004f, 1.0f, 45},    // Registeel: Cipher Key Lair
    {380, 0x64, 0.86f, 66.05f, -203.08f, 0.0005f, 1.0f, 50},    // Latias: Phenac City
    {381, 0x64, 0.86f, 66.05f, -203.08f, 0.0005f, 1.0f, 50},    // Latios: the same place, after Latias
    {383, 0xAD, -3.71f, -0.29f, -66.81f, 0.3143f, 1.0f, 70},   // Groudon: by Kaminko's house
    {382, 0x99, -17.31f, -58.00f, 40.40f, 1.5833f, 3.0f, 70},   // Kyogre: Gateon Port
    {384, 0x3A, 0.17f, -14.50f, 101.83f, 6.2525f, 1.6f, 70},    // Rayquaza: Realgam Tower
    {250, 0x84, 296.24f, 160.00f, -120.62f, 5.5704f, 1.0f, 70}, // Ho-Oh: Agate Village
    {244, 0x77, 7.38f, 0.00f, 216.29f, 6.2601f, 1.0f, 50},      // Entei: Pyrite Town
    {243, 0xA3, 63.01f, 0.00f, -15.63f, 0.1588f, 1.0f, 50},     // Raikou: Outskirt Stand
    {245, 0x5B, 1.38f, 0.12f, -34.97f, 6.2258f, 1.0f, 50},      // Suicune: Oasis Poké Spot
    {150, 0x0A, 150.19f, 0.00f, 76.56f, 4.7124f, 1.0f, 70},     // Mewtwo: Cipher Lab
    {386, 0x53, -3.17f, 0.00f, 81.82f, 3.5304f, 1.0f, 70},      // Deoxys: Citadark Isle
};
constexpr int kHomeCount = static_cast<int>(sizeof kHomes / sizeof kHomes[0]);
uint16_t sHomeRow[kHomeCount] = {};  // the game's row of each (stream_overlay.cpp)
uint32_t sHomeLive = 0;              // unlocked now (stream_overlay.cpp)
uint32_t sHomeCaught = 0;            // caught in its own battle, saved (only these count for the chains)
struct Legend {
  uint16_t row = 0, room = 0;
  uint8_t level = 0;
  int home = -1;
  bool caught = false;
} sLegend;
float sLegendScale = 1.f;
/* the test kit's PLACE LEGENDARY HERE: one legendary shown in front of the player in this room, to judge size and room;
   no battle (A does nothing), gone with the room or the next preview */
struct Preview {
  uint16_t row = 0, room = 0;
  float x = 0, y = 0, z = 0, face = 0;
} sPreview;
float LegendK() { return sPreview.row == 0 && sLegend.home >= 0 ? kHomes[sLegend.home].size * sLegendScale : sLegendScale; }
int ShownSpot();
float LegendK();
float ScaleOf(int spot) { return spot == kLegend ? LegendK() : sScale; }
/* solid: the Pokémon's own width plus the player's (at ×1.5 the old 2 units let the player walk into an Unown) */
float Solid() { return ShownSpot() == kLegend ? 5.f + 7.f * LegendK() : 3.5f + sScale * 0.4f; }
float Talk() { return Solid() + 6.f; }

struct Spot {
  char letter;    // A..Z
  uint16_t room;  // floor id
  uint8_t entrance;
  float ahead, side;  // steps into the room from that entrance, and to its right
  uint8_t level;
};
/* the approved list (2026-12-01), rooms from the survey: the area's main room (most entrances) */
const Spot kSpots[] = {
    {'O', 0xA4, 0, 10, 0, 12},  {'H', 0x8C, 0, 10, -4, 12}, {'I', 0x8C, 0, 10, 4, 12},  {'G', 0x99, 4, 12, 0, 14}, {'W', 0x99, 7, 12, 0, 14},
    {'A', 0x84, 0, 12, 0, 16},  {'E', 0x84, 1, 10, 0, 16},  {'C', 0x0A, 2, 12, 0, 20},  {'P', 0x77, 0, 14, 0, 22}, {'Y', 0x77, 3, 10, 0, 22},
    {'X', 0x5A, 0, 20, 0, 24},  {'Q', 0x5B, 0, 20, 0, 24},  {'V', 0x5C, 0, 20, 0, 24},  {'M', 0x0D, 0, 10, -4, 28}, {'B', 0x0D, 0, 10, 4, 28},
    {'F', 0x64, 0, 14, 0, 30},  {'N', 0x64, 4, 10, 0, 30},  {'D', 0x65, 0, 10, 0, 30},  {'L', 0x24, 0, 12, 0, 34}, {'K', 0xA9, 0, 10, 0, 36},
    {'S', 0xA5, 0, 10, 0, 40},  {'R', 0x2E, 0, 8, -4, 42},  {'T', 0x2E, 0, 8, 4, 42},   {'U', 0x2E, 2, 8, 0, 42},  {'J', 0x40, 0, 12, 0, 45},
    {'Z', 0x53, 0, 14, 0, 55},
};
constexpr int kSpotCount = static_cast<int>(sizeof kSpots / sizeof kSpots[0]);
/* the test kit's PLACE HERE (2026-12): a letter put where the player is standing, in any room; kept in the companion folder
   (unown_places.txt, stream_overlay.cpp) and sent with reports, to become the real spots */
struct Placed {
  bool set = false;
  uint16_t room = 0;
  UfVec at{}, face{};
} sPlaced[kSpotCount];
uint16_t RoomOf(int i) { return i >= 0 && i < kSpotCount && sPlaced[i].set ? sPlaced[i].room : kSpots[i].room; }
bool sRespawn = false;  // a letter or a legendary preview was placed in this room: what stands here makes way, then it shows
/* a spot by index: the 26 letters, or the legendary (from its Poké Spot's first entrance, further in than the Unown there) */
Spot SpotAt(int i) {
  if (i == kLegend && sPreview.row != 0) return Spot{'*', sPreview.room, 0, 0.f, 0.f, 50};
  if (i == kLegend) return Spot{'*', sLegend.room, 0, 0.f, 0.f, sLegend.level};
  return kSpots[i];
}

/* the personality value that gives a letter (Gen 3: the low two bits of each byte, read as a number, mod 28) */
/* a personality value whose letter is `letter` (the low two bits of each byte spell it: pokemonGetAnnonKatati). The rest is
   random, so nature, gender and the rest vary like a real wild one; and it is never 0, which the battle takes as "no value
   given" and rolls its own (that made every A come out as some other letter). */
uint32_t RndOfLetter(int letter) {
  const uint32_t bits = (static_cast<uint32_t>((letter >> 6) & 3) << 24) | (static_cast<uint32_t>((letter >> 4) & 3) << 16) |
                        (static_cast<uint32_t>((letter >> 2) & 3) << 8) | static_cast<uint32_t>(letter & 3);
  static uint32_t seed = 0x2545F491u;
  seed ^= static_cast<uint32_t>(GSfloorGetCurrent()) * 0x9E3779B9u + static_cast<uint32_t>(std::clock());
  seed ^= seed << 13, seed ^= seed >> 17, seed ^= seed << 5;
  uint32_t rnd = (seed & 0xFCFCFCFCu) | bits;
  if (rnd == 0) rnd = 0x04u;
  return rnd;
}

uint32_t sCaught = 0;  // bit per spot index, saved
struct SaveExt {
  SaveExt() {
    xd::saveext::Handler h;
    h.name = "unown_field";
    h.version = 1;
    h.required = false;
    h.save = [] { return std::vector<uint8_t>{static_cast<uint8_t>(sCaught), static_cast<uint8_t>(sCaught >> 8), static_cast<uint8_t>(sCaught >> 16), static_cast<uint8_t>(sCaught >> 24)}; };
    h.load = [](const uint8_t* d, size_t n, uint16_t v) {
      if (v != 1 || n < 4) return false;
      sCaught = d[0] | (d[1] << 8) | (d[2] << 16) | (static_cast<uint32_t>(d[3]) << 24);
      return true;
    };
    h.reset = [] { sCaught = 0; };
    xd::saveext::Register(h);
  }
} sSaveExt;
struct HomesExt {
  HomesExt() {
    xd::saveext::Handler h;
    h.name = "legend_homes";
    h.version = 1;
    h.required = false;
    h.save = [] { return std::vector<uint8_t>{static_cast<uint8_t>(sHomeCaught), static_cast<uint8_t>(sHomeCaught >> 8), static_cast<uint8_t>(sHomeCaught >> 16), static_cast<uint8_t>(sHomeCaught >> 24)}; };
    h.load = [](const uint8_t* d, size_t n, uint16_t v) {
      if (v != 1 || n < 4) return false;
      sHomeCaught = d[0] | (d[1] << 8) | (d[2] << 16) | (static_cast<uint32_t>(d[3]) << 24);
      return true;
    };
    h.reset = [] { sHomeCaught = 0; };
    xd::saveext::Register(h);
  }
} sHomesExt;
/* this room's legendary: unlocked, not caught, in kHomes order (so Latias before Latios) */
void LegendForRoom(int32_t room) {
  for (int i = 0; i < kHomeCount; i++) {
    if (!((sHomeLive >> i) & 1) || ((sHomeCaught >> i) & 1) || sHomeRow[i] == 0 || kHomes[i].room != static_cast<uint16_t>(room)) continue;
    if (sLegend.home != i) sLegend.caught = false;
    sLegend.row = sHomeRow[i], sLegend.room = kHomes[i].room, sLegend.level = kHomes[i].level, sLegend.home = i;
    return;
  }
  sLegend.row = 0, sLegend.room = 0, sLegend.home = -1, sLegend.caught = false;
}

struct State {
  int32_t room = 0;
  int steady = 0;
  int spot = -1;  // index in kSpots shown in this room
  void* seq = nullptr;
  bool loading = false, wantBattle = false, inBattle = false;
  std::chrono::steady_clock::time_point loadingSince{};  // the watchdog: a thread of ours that never finishes
  int battleSpot = -1;
  UfVec at{}, face{};
  uint16_t prevButtons = 0;
  uint32_t gen = 0, startGen = 0;
  bool afterBattle = false, won = false;
  /* beaten this visit: the battle reloads the room (same id), which looked like a new visit and brought it straight back */
  int32_t beatenRoom = 0;
  int beatenSpot = -1;
  /* a legendary cries first (0.5.9): A plays its cry, the player stands still, and the battle starts once the cry has had
     its moment (kCryWait). Until then cryAt is set and A does nothing more. */
  std::chrono::steady_clock::time_point cryAt{};
  UfVec cryHero{};
  int settled = 0;  // frames in this room; a beaten one is forgotten after 2 s in another room (not the battle's reload)  // gen: +1 per room change; a thread started in an older room does nothing
} S;
int ShownSpot() { return S.spot; }

constexpr auto kCryWait = std::chrono::milliseconds(1400);
bool CryPending() { return S.cryAt != std::chrono::steady_clock::time_point{}; }
/* the pad stays locked only for the cry: if anything ends it early (a room change, the legendary gone), the lock lapses */
bool Crying() { return CryPending() && std::chrono::steady_clock::now() - S.cryAt < kCryWait + std::chrono::milliseconds(600); }

bool On() {
  static bool checked = false, on = false;
  if (!checked) {
    const auto& reg = engine::settings::Global();
    on = reg.Find("gameplay.overworld_unown") != engine::settings::kNoSetting && reg.Bool("gameplay.overworld_unown").Get();
    checked = floordata != nullptr;  // kept once the game is running (the settings file is read by then)
  }
  return on && !PortXD_IsXG();
}

int32_t SpawnThread() {
  const uint32_t mine = S.startGen;
  if (mine != S.gen || S.spot < 0) return 1;  // the room changed before it ran (that change already cleared loading)
  const Spot sp = SpotAt(S.spot);
  const bool legend = S.spot == kLegend;
  const uint16_t row = legend ? (sPreview.row != 0 ? sPreview.row : sLegend.row) : kUnownRow;
  const uint16_t model = static_cast<uint16_t>(static_cast<uint32_t>(pokemonGetStatus(nullptr, row, 0x66, 0)));
  void* seq = model != 0 ? Sequence_LoadPokemon(model, legend ? 0u : static_cast<uint32_t>(sp.letter - 'A'), false) : nullptr;
  if (mine != S.gen) return 1;  // left the room while the model loaded: it went with that room
  void* m = seq != nullptr ? Sequence_GetGSmodel(seq) : nullptr;
  if (m != nullptr) {
    const float k = ScaleOf(S.spot);
    UfVec scale{k, k, k};
    GSmodelSetRenderCamera(m, nullptr);
    GSmodelSetBoundCheck(m, 0);
    GSmodelSetPosition(m, &S.at);
    GSmodelSetRotation(m, &S.face);
    GSmodelSetScale(m, &scale);
    Sequence_SetVisibility(seq, true);
    Sequence_DoAnimation(seq, 0);
    S.seq = seq;
  }
  if (legend)
    std::fprintf(stderr, "[legend] row %u in room 0x%X at %.1f %.1f %.1f: %s\n", static_cast<unsigned>(row), static_cast<unsigned>(sp.room), S.at.x, S.at.y,
                 S.at.z, m != nullptr ? "shown" : "the model did not load");
  else
    std::fprintf(stderr, "[unown] %c in room 0x%X at %.1f %.1f %.1f: %s\n", sp.letter, static_cast<unsigned>(sp.room), S.at.x, S.at.y, S.at.z,
                 m != nullptr ? "shown" : "the model did not load");
  S.loading = false;
  return 1;
}

int32_t HideThread() {
  if (S.startGen != S.gen) return 1;
  if (S.seq != nullptr) Sequence_SetVisibility(S.seq, false);
  S.seq = nullptr;
  S.loading = false;
  return 1;
}

int32_t ScaleThread() {
  if (S.startGen != S.gen) return 1;
  void* m = S.seq != nullptr ? Sequence_GetGSmodel(S.seq) : nullptr;
  const float k = ScaleOf(S.spot);
  UfVec scale{k, k, k};
  if (m != nullptr) GSmodelSetScale(m, &scale);
  S.loading = false;
  return 1;
}
bool sRescale = false;
/* the test kit's RAISE / LOWER / CLOSER / FARTHER: the shown Unown goes to its new place (a thread of the room, like the scale) */
bool sMove = false;
int32_t MoveThread() {
  if (S.startGen != S.gen) return 1;
  void* m = S.seq != nullptr ? Sequence_GetGSmodel(S.seq) : nullptr;
  if (m != nullptr) GSmodelSetPosition(m, &S.at), GSmodelSetRotation(m, &S.face);
  S.loading = false;
  return 1;
}

/* each legendary fights on its own place's battle field (0.5.9): the field a story battle there uses, found by name (the
   field's own, or its battle's opponents) the first time; the Poke Spot ones on their spot's field. The borrowed wild battle
   row's field is swapped for that battle only (FightEncountData.fightFloorDataId, 2 bytes at offset 6), and the wild Pokemon
   code, which picks the Poke Spot by the field (0x39-0x3B), is still told the Rock spot (__wrap below). */
struct LegendField {
  int nat;
  int fixed;  // a Poke Spot's field, or 0: found by the keys
  std::vector<std::string> keys;
};
const LegendField kLegendFields[] = {
    {377, 0x39, {}}, {378, 0x3B, {}}, {245, 0x3A, {}},
    {379, 0, {"Key Lair", "Lair"}}, {380, 0, {"Phenac"}}, {381, 0, {"Phenac"}}, {383, 0, {"Kaminko", "Chobin"}},
    {382, 0, {"Gateon"}}, {384, 0, {"Realgam"}}, {250, 0, {"Agate", "Eagun"}}, {244, 0, {"Pyrite"}},
    {243, 0, {"Outskirt", "Zigzagoon"}}, {150, 0, {"Cipher Lab"}}, {386, 0, {"Citadark"}},
};
bool sFieldSwapped = false;
int sLegendField = -1;  // the shown legendary's battle field (FieldOfLegend), or -1
int FieldOfLegend(int nat) {
  static int found[sizeof kLegendFields / sizeof kLegendFields[0]];
  static bool looked[sizeof kLegendFields / sizeof kLegendFields[0]] = {};
  for (size_t i = 0; i < sizeof kLegendFields / sizeof kLegendFields[0]; i++) {
    if (kLegendFields[i].nat != nat) continue;
    if (kLegendFields[i].fixed != 0) return kLegendFields[i].fixed;
    if (!looked[i]) looked[i] = true, found[i] = xd::challenges::FieldFor(kLegendFields[i].keys);
    return found[i];
  }
  return -1;
}
void SetRowField(uint32_t row, uint16_t field) {
  uint8_t* e = static_cast<uint8_t*>(fightEncountDataBiosGetPtr(static_cast<uint16_t>(row)));
  if (e != nullptr) std::memcpy(e + 6, &field, 2);
}

int32_t BattleThread() {
  if (S.startGen != S.gen || S.battleSpot < 0) return 1;
  const Spot sp = SpotAt(S.battleSpot);
  const bool legend = S.battleSpot == kLegend;
  /* an Unown battles with the Cave Poké Spot's setup; a legendary with the Rock Poké Spot's (the setup only: species, level
     and the room's own look come from us and the field) */
  const uint32_t row = PortXD_WildRowOfSpot(legend ? 1 : 3);
  const bool armed = row != 0 && (legend ? PortXD_WildArm(sLegend.row, sp.level) : PortXD_WildArmRnd(kUnownRow, sp.level, RndOfLetter(sp.letter - 'A'))) != 0;
  if (legend) std::fprintf(stderr, "[legend] battle with row %u (Lv %u): %s\n", static_cast<unsigned>(sLegend.row), sp.level, armed ? "started" : "no battle row");
  else std::fprintf(stderr, "[unown] battle with %c (Lv %u): %s\n", sp.letter, sp.level, armed ? "started" : "no battle row");
  uint16_t ownField = 0;
  int field = -1;
  if (armed && legend && sLegend.home >= 0) {
    void* e = fightEncountDataBiosGetPtr(static_cast<uint16_t>(row));
    ownField = e != nullptr ? fightEncountDataBiosGetFightFloorDataId(e) : 0;
    field = sLegendField;  // found on the main thread when the legendary was shown: the battle thread's stack is small
    if (field > 0 && ownField != 0 && field != ownField) {
      SetRowField(row, static_cast<uint16_t>(field));
      sFieldSwapped = e != nullptr && fightEncountDataBiosGetFightFloorDataId(e) == field;
      if (!sFieldSwapped) SetRowField(row, ownField);
    }
    std::fprintf(stderr, "[legend] battle field %d (%s)%s\n", sFieldSwapped ? field : ownField,
                 xd::challenges::FieldName(static_cast<unsigned>(sFieldSwapped ? field : ownField)).c_str(),
                 sFieldSwapped ? ", its own place's" : field < 0 ? ": no field found for its place, the Rock Poke Spot's" : "");
  }
  if (armed) {
    S.inBattle = true;
    scriptEncount(static_cast<uint16_t>(row), 1, 0);  // returns once the battle is over and the field is back
    if (sFieldSwapped) SetRowField(row, ownField), sFieldSwapped = false;
    S.won = fightFloorIsGcHeroWin(nullptr, fightGetFightResultId()) == 1;
    S.inBattle = false;
    S.afterBattle = true;
    std::fprintf(stderr, "[%s] the battle is over: result %u (%s)\n", legend ? "legend" : "unown", static_cast<unsigned>(fightGetFightResultId()),
                 S.won ? "won" : "not won: caught, ran or lost");
  }
  S.loading = false;
  return 1;
}

bool Start(int32_t (*fn)()) {
  S.loading = true;
  S.loadingSince = std::chrono::steady_clock::now();
  S.startGen = S.gen;
  if (GSthreadCreate(1, static_cast<uint32_t>(GSfloorGetCurrentFloorGroupID()), 0x4000, 1, 1, reinterpret_cast<void*>(fn)) != nullptr) return true;
  S.loading = false;
  return false;
}

bool PlaceFor(int i) {
  if (i == kLegend && sPreview.row != 0) {
    S.at = UfVec{sPreview.x, sPreview.y, sPreview.z}, S.face = UfVec{0.f, sPreview.face, 0.f};
    return true;
  }
  if (i == kLegend) {
    if (sLegend.home < 0) return false;
    const Home& h = kHomes[sLegend.home];
    S.at = UfVec{h.x, h.y, h.z}, S.face = UfVec{0.f, h.face, 0.f};
    return true;
  }
  if (i >= 0 && i < kSpotCount && sPlaced[i].set) {  // the test kit's PLACE HERE
    S.at = sPlaced[i].at, S.face = sPlaced[i].face;
    return true;
  }
  const Spot sp = SpotAt(i);
  float pos[3] = {}, ang = 0.f;
  if (!floorDataBiosGetPosListData(sp.entrance, pos, &ang)) return false;
  /* the entrance faces into the room: forward is (sin, cos) of its angle, right is (cos, -sin) */
  const float fx = std::sin(ang), fz = std::cos(ang);
  S.at = UfVec{pos[0] + fx * sp.ahead + fz * sp.side, pos[1], pos[2] + fz * sp.ahead - fx * sp.side};
  S.face = UfVec{0.f, ang + 3.14159265f, 0.f};  // looking back at the entrance
  return true;
}

}  // namespace

/* each frame (boot.c, through the developer menu's frame): show this room's Unown, keep it solid, start its battle */
extern "C" void PortXD_UnownFieldFrame(void) {
  if ((!On() && sHomeLive == 0 && sPreview.row == 0 && S.seq == nullptr) || floordata == nullptr || PortXD_IsXG()) return;  // nothing before the rooms are loaded
  const int32_t room = GSfloorGetCurrent();
  const bool fight = fightIsFight() != 0;
  if (fight) return;
  if (sRescale && !S.loading && S.seq != nullptr && room == S.room) sRescale = !Start(&ScaleThread);
  if (sMove && !S.loading && S.seq != nullptr && room == S.room) sMove = !Start(&MoveThread);
  /* back from its battle (the battle thread has finished, so the field is back): caught, or beaten, it goes. A beaten one
     comes back the next time you enter the room; a caught one never does. Ran away: it stays. (Before, this ran while the
     battle thread was still finishing, so the hide never started and the Unown stayed, fightable again.) */
  if (S.afterBattle && !S.loading) {
    S.afterBattle = false;
    const bool caught = S.battleSpot == kLegend ? sLegend.caught : S.battleSpot >= 0 && ((sCaught >> S.battleSpot) & 1);
    std::fprintf(stderr, "[%s] after the battle: %s\n", S.battleSpot == kLegend ? "legend" : "unown", caught ? "caught" : S.won ? "beaten" : "still here");
    if (S.won && !caught) S.beatenRoom = S.room, S.beatenSpot = S.battleSpot;
    if ((caught || S.won) && S.seq != nullptr) Start(&HideThread), S.spot = -1;
    S.battleSpot = -1;
    S.won = false;
  }
  if (room != S.room) {  // a new room: its memory went with the old one, so the model is only forgotten
    S.settled = 0;
    if (sPreview.row != 0 && static_cast<uint16_t>(room) != sPreview.room && room != 0) sPreview = Preview{};
    S.room = room, S.steady = 0, S.spot = -1, S.seq = nullptr, S.wantBattle = false, S.cryAt = {};
    S.gen++, S.loading = false;  // a load still running for the old room is dropped (it would otherwise block this room)
    return;
  }
  if (++S.settled == 120 && room != S.beatenRoom) S.beatenRoom = 0, S.beatenSpot = -1;
  if (sRespawn && !S.loading && !S.afterBattle) {
    sRespawn = false;
    if (S.seq != nullptr) {
      Start(&HideThread), S.spot = -1, S.steady = 44;
      return;
    }
    S.spot = -1, S.steady = 44;
  }
  /* the watchdog: a thread of ours that has not finished in 20 s (outside a battle) is given up, so the Unown or the
     legendary stays solid and answers A again instead of standing there for good */
  if (S.loading && !S.inBattle && std::chrono::steady_clock::now() - S.loadingSince > std::chrono::seconds(20)) {
    std::fprintf(stderr, "[unown] a field thread never finished (20 s): given up, the room's Pokemon answers again\n");
    S.loading = false, S.gen++;
  }
  if (S.loading || room == 0) return;
  LegendForRoom(room);
  /* the rumor became live after this room's Unown appeared (the rewards are read every few seconds, the room's Pokémon
     after 0.75 s): the Unown makes way for the legendary (0.5.7.3 showed Unown X and Q at the Rock and Oasis instead) */
  if (sLegend.row != 0 && !sLegend.caught && sLegend.room == static_cast<uint16_t>(room) && S.spot >= 0 && S.spot != kLegend &&
      S.seq != nullptr && !S.afterBattle && !S.inBattle) {
    Start(&HideThread), S.spot = -1, S.steady = 44;  // the legendary next frame
    return;
  }
  /* the rumor ended (caught, or the game left the slot): its legendary goes */
  if (S.spot == kLegend && sPreview.row == 0 && S.seq != nullptr && (sLegend.row == 0 || sLegend.room != static_cast<uint16_t>(room)) && !S.afterBattle) {
    Start(&HideThread), S.spot = -1;
    return;
  }
  if (S.spot < 0 && ++S.steady == 45 && !GSfloorIsFloorPushed()) {
    const auto beaten = [&](int i) { return S.beatenRoom == room && S.beatenSpot == i; };
    if (sPreview.row != 0 && sPreview.room == static_cast<uint16_t>(room) && PlaceFor(kLegend)) {  // the test kit's preview
      S.spot = kLegend;
      Start(&SpawnThread);
      return;
    }
    if (sLegend.row != 0 && !sLegend.caught && sLegend.room == static_cast<uint16_t>(room) && !beaten(kLegend) && PlaceFor(kLegend)) {  // the legendary first
      /* its battle field, looked up here on the game's own thread: the lookup reads every battle's teams, too much for the
         small stack of the battle thread (build 14 did it there; the thread never came back, so the legendary only cried,
         and stopped being solid or answering A) */
      sLegendField = sLegend.home >= 0 ? FieldOfLegend(kHomes[sLegend.home].nat) : -1;
      S.spot = kLegend;
      Start(&SpawnThread);
      return;
    }
    for (int i = 0; i < kSpotCount && On(); i++) {
      if (RoomOf(i) != room || ((sCaught >> i) & 1) || beaten(i)) continue;
      if (PlaceFor(i)) {
        S.spot = i;
        Start(&SpawnThread);
      }
      break;  // one Unown shown per room at a time; the next appears after this one is caught
    }
    return;
  }
  if (S.seq == nullptr || S.spot < 0) {
    S.cryAt = {};
    return;
  }
  UfVec hero{};
  peopleGetPos(0, 0x64, &hero);
  const float dx = hero.x - S.at.x, dz = hero.z - S.at.z, d = std::sqrt(dx * dx + dz * dz);
  if (d < Solid() && d > 0.01f) {  // solid: back to the edge of the circle
    hero.x = S.at.x + dx / d * Solid();
    hero.z = S.at.z + dz / d * Solid();
    peopleSetPos(0, 0x64, &hero);
  }
  if (S.wantBattle && S.spot == kLegend && !CryPending()) {  // a legendary: its cry first
    const uint32_t snd = PortXD_CrySoundOf(sLegend.row);
    if (snd != 0) {
      GSsndPlayNow(snd);
      S.cryAt = std::chrono::steady_clock::now();
      S.cryHero = hero;
      S.wantBattle = false;
      std::fprintf(stderr, "[legend] cry %u, the battle follows\n", static_cast<unsigned>(snd));
    }
  }
  if (CryPending()) {
    peopleSetPos(0, 0x64, &S.cryHero);  // the player stays put while it cries
    if (std::chrono::steady_clock::now() - S.cryAt < kCryWait) return;
    S.cryAt = {};
    S.wantBattle = true;
  }
  if (S.wantBattle) {
    S.wantBattle = false;
    S.battleSpot = S.spot;
    Start(&BattleThread);
  }
}

/* the companion's battle page: our Unown and legendary battles use the Poke Spot setup, whose menu has no BAG and says
   GIVE IN for RUN */
extern "C" int PortXD_UnownBattling(void) { return S.inBattle ? 1 : 0; }

/* the pad filter (settings_menu.cpp Filter): A pressed next to the Unown, in the field with no window open, is ours */
extern "C" void PortXD_UnownPadFilter(PADStatus* status) {
  uint16_t buttons = 0;
  if (status[0].err == PAD_ERR_NONE) buttons = status[0].button;
  const uint16_t pressed = buttons & ~S.prevButtons;
  S.prevButtons = buttons;
  if (Crying()) {  // the cry is playing and the battle is coming: no menu, no talking, no walking off
    status[0].button = 0;
    status[0].stickX = status[0].stickY = 0;
    return;
  }
  if (!(pressed & PAD_BUTTON_A) || floordata == nullptr || S.seq == nullptr || S.spot < 0 || S.loading || fightIsFight() != 0 || windowGetActiveID() != 0 || PortMenu_Active())
    return;
  UfVec hero{};
  peopleGetPos(0, 0x64, &hero);
  const float dx = hero.x - S.at.x, dz = hero.z - S.at.z;
  if (dx * dx + dz * dz > Talk() * Talk()) return;
  if (S.spot == kLegend && sPreview.row != 0) return;  // a preview: no battle
  status[0].button &= static_cast<uint16_t>(~PAD_BUTTON_A);
  S.wantBattle = true;
}

/* the catch hook: an Unown caught in our battle takes its letter off this save's list */
extern "C" void PortXD_UnownOnCaught(void* pokemon) {
  if (S.battleSpot == kLegend && pokemon != nullptr && pokemonBiosGetPokemonDataId(pokemon) == sLegend.row) {
    sLegend.caught = true;
    if (sLegend.home >= 0) sHomeCaught |= 1u << sLegend.home;
    std::fprintf(stderr, "[legend] row %u caught (home %d)\n", static_cast<unsigned>(sLegend.row), sLegend.home);
    return;
  }
  if (S.battleSpot < 0 || S.battleSpot == kLegend || pokemon == nullptr || pokemonBiosGetPokemonDataId(pokemon) != kUnownRow) return;
  sCaught |= 1u << S.battleSpot;
  std::fprintf(stderr, "[unown] %c caught (%d of %d)\n", kSpots[S.battleSpot].letter, __builtin_popcount(sCaught), kSpotCount);
}

/* the homes (stream_overlay.cpp, each time it reads the rewards): the game's row of each home's species and which are unlocked */
extern "C" int PortXD_LegendHomeCount(void) { return kHomeCount; }
extern "C" int PortXD_LegendHomeNat(int i) { return i >= 0 && i < kHomeCount ? kHomes[i].nat : 0; }
extern "C" int PortXD_LegendHomeRoom(int i) { return i >= 0 && i < kHomeCount ? kHomes[i].room : 0; }
extern "C" void PortXD_LegendHomes(const uint16_t* rows, uint32_t live) {
  if (live != sHomeLive) std::fprintf(stderr, "[legend] unlocked: 0x%X (caught 0x%X)\n", static_cast<unsigned>(live), static_cast<unsigned>(sHomeCaught));
  for (int i = 0; i < kHomeCount; i++) sHomeRow[i] = rows[i];
  sHomeLive = live;
}
extern "C" uint32_t PortXD_LegendHomesCaught(void) { return sHomeCaught; }
extern "C" void PortXD_LegendHomesSetCaught(uint32_t mask) { sHomeCaught = mask, sRespawn = true; }  // the test kit

/* for the companion and the test kit */
/* the test kit: PLACE LEGENDARY HERE and the legendary size */
extern "C" int PortXD_LegendPreviewHere(int row, int* room, float* x, float* y, float* z, float* face) {
  if (floordata == nullptr) return 0;
  if (row <= 0) {
    sPreview = Preview{};
    sRespawn = true;
    return 1;
  }
  UfVec pos{}, rot{};
  peopleGetPos(0, 0x64, &pos);
  void* hero = peopleSearchID(reinterpret_cast<void*>(static_cast<uintptr_t>(peopleGetHumanID(0, 0x64))));
  if (hero != nullptr) peopleBiosGetRot(hero, &rot);
  const float ahead = 6.f + 6.f * sLegendScale;  // far enough to see a big one whole
  sPreview = Preview{static_cast<uint16_t>(row), static_cast<uint16_t>(GSfloorGetCurrent()), pos.x + ahead * std::sin(rot.y), pos.y,
                     pos.z + ahead * std::cos(rot.y), rot.y + 3.14159265f};
  sRespawn = true;
  *room = sPreview.room, *x = sPreview.x, *y = sPreview.y, *z = sPreview.z, *face = sPreview.face;
  std::fprintf(stderr, "[legend] preview row %d in room 0x%X at %.1f %.1f %.1f facing %.3f, size x%.1f\n", row, static_cast<unsigned>(sPreview.room),
               sPreview.x, sPreview.y, sPreview.z, sPreview.face, sLegendScale);
  return 1;
}

/* the test kit (0.5.9): the legendary shown with PLACE A LEGENDARY HERE up, down, closer, farther or turned, like the Unown */
extern "C" int PortXD_LegendNudge(float dy, float ahead, float turn, int* row, int* room, float* x, float* y, float* z, float* face) {
  if (sPreview.row == 0) return 0;
  sPreview.y += dy;
  sPreview.x -= ahead * std::sin(sPreview.face);
  sPreview.z -= ahead * std::cos(sPreview.face);
  sPreview.face = std::remainder(sPreview.face + turn, 6.28318531f);
  if (S.spot == kLegend && S.seq != nullptr) S.at = UfVec{sPreview.x, sPreview.y, sPreview.z}, S.face = UfVec{0.f, sPreview.face, 0.f}, sMove = true;
  *row = sPreview.row, *room = sPreview.room, *x = sPreview.x, *y = sPreview.y, *z = sPreview.z, *face = sPreview.face;
  std::fprintf(stderr, "[legend] preview moved to %.1f %.1f %.1f facing %.3f\n", sPreview.x, sPreview.y, sPreview.z, sPreview.face);
  return 1;
}

extern "C" void PortXD_LegendSetScale(int tenths) {
  sLegendScale = std::clamp(tenths, 3, 40) / 10.f;
  sRescale = true;
}
extern "C" int PortXD_LegendScaleTenths(void) { return static_cast<int>(std::lround(sLegendScale * 10.f)); }
extern "C" uint32_t PortXD_UnownCaughtMask(void) { return sCaught; }
/* the test kit's SIZE buttons: tenths (10 = ×1); the Unown in this room changes at once */
extern "C" void PortXD_UnownSetScale(int tenths) {
  sScale = std::clamp(tenths, 5, 60) / 10.f;
  sRescale = true;
}
extern "C" int PortXD_UnownScaleTenths(void) { return static_cast<int>(std::lround(sScale * 10.f)); }
/* Run in an Unown battle. Its battle uses the Cave Poké Spot's setup, and XD's Poké Spot battles have no RUN: the menu's
   fourth button is CALL there. The run check (fightFloor_GetFightKindNigeruFlag, read by the battle menu in fightMenu.cpp and
   fightFloor.cpp, both outside its own file) is wrapped at link time (CMake: -Wl,--wrap) to say yes during our battle. */
#if !defined(_MSC_VER) && !defined(__APPLE__)
extern "C" uint8_t __real_fightFloor_GetFightKindNigeruFlag(void* floor);
extern "C" uint8_t __wrap_fightFloor_GetFightKindNigeruFlag(void* floor) {
  if (S.inBattle) return 1;
  return __real_fightFloor_GetFightKindNigeruFlag(floor);
}
/* a legendary on its own field: code outside the field's own file (the wild Pokemon's setup, which picks the Poke Spot by the
   field) still hears the Rock Poke Spot's field, as before */
extern "C" uint16_t __real_fightFloor_GetFightFloorDataId(void* floor);
extern "C" uint16_t __wrap_fightFloor_GetFightFloorDataId(void* floor) {
  if (sFieldSwapped) return 0x39;
  return __real_fightFloor_GetFightFloorDataId(floor);
}
/* The menu's fourth button. Saying yes to "can run" (fightFloorGetStatus 0x22) made the game switch to its runnable menu,
   which has no Items slot (FIGHT, GIVE IN, POKEMON: 0.5.8 to build 14, so nothing could be caught). Now the game keeps its
   own Poke Spot menu (FIGHT, Items, POKEMON and the fourth button, labelled RUN by the flag above): the fourth button is
   allowed (0x21, "can call", so the menu acts on it), and the call it makes is turned into running away (action 8, as the
   runnable menu's own button does; fightMenu.cpp). Only in our Unown and legendary battles. */
extern "C" uintptr_t __real_fightFloorGetStatus(void* floor, int dataId, int status, int arg);
extern "C" uintptr_t __wrap_fightFloorGetStatus(void* floor, int dataId, int status, int arg) {
  /* build 17 still showed FIGHT, GIVE IN, POKEMON: the Items slot is its own question, 0x20 ("items allowed"), which the
     Poke Spot setup answers no. Answered as the story battles' menu answers it (online_battle.cpp PortXD_MenuStatus:
     0x22 run and 0x20 items both yes), and 0x21 as before. */
  const int st = status & 0xFFFF;
  if (S.inBattle && (st == 0x20 || st == 0x21 || st == 0x22)) {
    static int told = 0;
    if (told++ < 6) std::fprintf(stderr, "[%s] battle menu asked 0x%X: yes\n", S.battleSpot == kLegend ? "legend" : "unown", st);
    return 1;
  }
  return __real_fightFloorGetStatus(floor, dataId, status, arg);
}
extern "C" void* __real_fightOutPokemonCreateFightAction(void* fop, int32_t a, int32_t kind, int32_t c, void* data, int32_t buff);
extern "C" void* __wrap_fightOutPokemonCreateFightAction(void* fop, int32_t a, int32_t kind, int32_t c, void* data, int32_t buff) {
  if (S.inBattle && kind == 0xA) {
    std::fprintf(stderr, "[%s] RUN chosen: running away\n", S.battleSpot == kLegend ? "legend" : "unown");
    kind = 8;
  }
  return __real_fightOutPokemonCreateFightAction(fop, a, kind, c, data, buff);
}
#endif
extern "C" int PortXD_UnownOn(void) { return On() ? 1 : 0; }
/* the letter (0 A .. 25 Z, 26 !, 27 ?) a personality value gives */
extern "C" int PortXD_UnownLetterOf(uint32_t rnd) {
  return static_cast<int>((((rnd >> 24) & 3) << 6 | ((rnd >> 16) & 3) << 4 | ((rnd >> 8) & 3) << 2 | (rnd & 3)) % 28);
}
extern "C" void PortXD_UnownSetCaughtMask(uint32_t mask) { sCaught = mask; }
extern "C" int PortXD_UnownSpot(int i, int* room, int* entrance, char* letter) {
  if (i < 0 || i >= kSpotCount) return 0;
  *room = RoomOf(i), *entrance = sPlaced[i].set ? 0 : kSpots[i].entrance, *letter = kSpots[i].letter;
  return 1;
}
/* PLACE HERE: letter i five steps in front of the player, facing them; returns where (for the file and the log) */
extern "C" int PortXD_UnownPlaceHere(int i, int* room, float* x, float* y, float* z, float* face) {
  if (i < 0 || i >= kSpotCount || floordata == nullptr) return 0;
  UfVec pos{}, rot{};
  peopleGetPos(0, 0x64, &pos);
  void* hero = peopleSearchID(reinterpret_cast<void*>(static_cast<uintptr_t>(peopleGetHumanID(0, 0x64))));
  if (hero != nullptr) peopleBiosGetRot(hero, &rot);
  Placed& p = sPlaced[i];
  p.set = true;
  p.room = static_cast<uint16_t>(GSfloorGetCurrent());
  p.at = UfVec{pos.x + 5.f * std::sin(rot.y), pos.y, pos.z + 5.f * std::cos(rot.y)};
  p.face = UfVec{0.f, rot.y + 3.14159265f, 0.f};
  sRespawn = true;
  *room = p.room, *x = p.at.x, *y = p.at.y, *z = p.at.z, *face = p.face.y;
  std::fprintf(stderr, "[unown] %c placed in room 0x%X at %.1f %.1f %.1f facing %.3f\n", kSpots[i].letter, static_cast<unsigned>(p.room), p.at.x, p.at.y,
               p.at.z, p.face.y);
  return 1;
}
/* the test kit (0.5.9, Unown on walls): move placed letter i up (dy) and away from where the player faced when placing it
   (ahead; the letter faces back at the player, so away is the other way from its facing). Shown in this room: it moves at once. */
extern "C" int PortXD_UnownNudge(int i, float dy, float ahead, float turn, float* y) {
  if (i < 0 || i >= kSpotCount || !sPlaced[i].set) return 0;
  Placed& p = sPlaced[i];
  p.at.y += dy;
  p.at.x -= ahead * std::sin(p.face.y);
  p.at.z -= ahead * std::cos(p.face.y);
  p.face.y = std::remainder(p.face.y + turn, 6.28318531f);
  if (S.spot == i && S.seq != nullptr) S.at = p.at, S.face = p.face, sMove = true;
  *y = p.at.y;
  std::fprintf(stderr, "[unown] %c moved to %.1f %.1f %.1f\n", kSpots[i].letter, p.at.x, p.at.y, p.at.z);
  return 1;
}
/* from unown_places.txt at start; i < 0 forgets them all */
extern "C" void PortXD_UnownSetPlaced(int i, int room, float x, float y, float z, float face) {
  if (i < 0) {
    for (Placed& p : sPlaced) p = Placed{};
    sRespawn = true;
    return;
  }
  if (i >= kSpotCount) return;
  sPlaced[i] = Placed{true, static_cast<uint16_t>(room), UfVec{x, y, z}, UfVec{0.f, face, 0.f}};
}
extern "C" int PortXD_UnownIsCaught(int i) { return i >= 0 && i < kSpotCount && ((sCaught >> i) & 1) ? 1 : 0; }
extern "C" int PortXD_UnownPlaced(int i, int* room, float* x, float* y, float* z, float* face) {
  if (i < 0 || i >= kSpotCount || !sPlaced[i].set) return 0;
  const Placed& p = sPlaced[i];
  *room = p.room, *x = p.at.x, *y = p.at.y, *z = p.at.z, *face = p.face.y;
  return 1;
}
