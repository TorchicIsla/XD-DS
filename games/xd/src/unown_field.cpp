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
   - Caught: the catch hook (script_events.cpp) tells us; the save extension "unown_field" keeps the 26 letters caught.

   Wild grass (0.5.9) battles here too (kGrass), so they get the same menu (Items, RUN) and field as the Unown and the
   legendaries: walking in a patch of a room that has its grass (orre_ds.json's wild_grass, made at start-up in
   mods_boot.cpp) can start a battle with one of that place's Pokemon, each step a chance. */
#include "orre_ds_data.h"
#include "xd_challenges.h"
#include "xd_save_ext.h"

#include <dolphin/pad.h>
#include <settings.h>
#include "xd_locomotion.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstdint>
#include <chrono>
#include <ctime>
#include <cstdio>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

extern "C" {
uint32_t GSflagGet(uint32_t id);
struct UfVec {
  float x, y, z;
};
struct GSthread;
GSthread* GSthreadCreate(uint8_t affinity, uint32_t group, uint32_t stackSize, uint8_t usesFPU, uint8_t autoStart, void* entry);
void GSthreadSwitch(void);                    // 0.5.9.1: town Pokemon walk on the game's own frames
extern int32_t pokecoloFrameCounter;
int32_t GSfloorGetCurrentFloorGroupID(void);
int32_t GSfloorGetCurrent(void);
extern void* floordata;
bool GSfloorIsFloorPushed(void);
uint8_t fightIsFight(void);
int32_t windowGetActiveID(void);
bool PortMenu_Active(void);
void* Sequence_LoadPokemon(uint16_t id, uint32_t variant, bool rare);
void* Sequence_GetGSmodel(void* seq);
void PortXD_WorldSplash(float x, float y, float z, int kind, float big);  // fishing_field.cpp (1.0)
int PortXD_SeaInView(float hx, float hy, float hz, float minD, float maxD, float clear, float* ox, float* oy, float* oz);  // fishing_field.cpp (1.0)
void Sequence_SetVisibility(void* seq, bool visible);
void Sequence_DoAnimation(void* seq, int index);
void GSmodelSetPosition(void* model, UfVec* position);
void GSmodelSetScale(void* model, UfVec* scale);
void GSmodelSetRotation(void* model, UfVec* rotation);
void GSmodelSetBoundCheck(void* model, uint8_t enable);
void GSmodelSetRenderCamera(void* model, void* camera);
void GSmodelSetRenderLayer(void* model, int32_t count, int32_t* layers);
int PortXD_HeroRenderLayers(int32_t* out, int max);  // field_pokemon.cpp (1.1): the hero's own render layers
void GSmodelGetPosition(void* model, UfVec* out);
void* GSmodelGetBound(void* model);                                                        // 0.5.9.1: town Pokemon walk about
void GSboundGetMinMax(void* bound, UfVec* min, UfVec* max, bool scale, bool rot, bool trans, bool ignoreRoot);
bool GScolsys2HitCollision(UfVec* start, UfVec* end, float radius, UfVec* hitOut);
bool GScolsys2HitNpcCollision(UfVec* start, UfVec* end, float radius, UfVec* hitOut);
uintptr_t pokemonGetStatus(void* pokemon, uint16_t id, uint16_t kind, uint16_t index);
uint16_t pokemonBiosGetPokemonDataId(void* pokemon);
void PortXD_MarkMade(void* pokemon, int32_t kind);  // day_care.cpp (0.5.9.1)
void peopleGetPos(uint32_t groupID, uint32_t peopleID, UfVec* out);
void peopleSetPos(uint32_t groupID, uint32_t peopleID, UfVec* pos);
void peopleSetRot(uint32_t groupID, uint32_t peopleID, UfVec* rot);  // 1.0: the test kit's Unown buttons face you at it
void* GScameraGetActiveCamera(void);              // 1.0: an Unown on the floor turns its face to the camera
void GScameraGetPosition(void* camera, UfVec* position);
uint32_t peopleGetHumanID(int32_t groupID, int32_t peopleID);
void* peopleSearchID(void* searchID);
void peopleBiosGetRot(void* work, UfVec* out);
int32_t floorDataBiosGetPosListData(uint32_t idx, float* pos, float* angle);
uint32_t PortXD_WildRowOfSpot(int32_t spot);
int PortXD_WildArm(int32_t species, int32_t level);
int PortXD_WildArmRnd(int32_t species, int32_t level, uint32_t rnd);
void PortXD_WildDisarm(void);
uint32_t scriptEncount(uint16_t id, uint8_t fade, int32_t noFade);
uint8_t fightFloorIsGcHeroWin(void* floor, uint32_t result);
uint32_t fightGetFightResultId(void);
void* fightEncountDataBiosGetPtr(uint16_t id);
uint16_t fightEncountDataBiosGetFightFloorDataId(void* data);
int PortXD_IsXG(void);
uint8_t GSsndPlayNow(uint32_t id);
uint32_t PortXD_CrySoundOf(uint32_t row);
int PortXD_StoryStep(int i, unsigned* battle, unsigned* story);
/* 1.0: town Pokemon's ground under their walks, and their shadows in rooms whose data names no shadow light */
struct UfWalkHit {
  float height;
  uint16_t attrHi, attrLo;
  uint8_t layer, subLayer;
};
int32_t GScolsys2WalkGetHeight(float* pos, UfWalkHit* hits);
int32_t GScolsys2WalkGetLayer(UfVec* pos, uint8_t* layer, uint8_t* subLayer);
void* floorDataBiosGetCurrentPtr(void);
uint32_t floorDataBiosGetCharNum(void* floor);
void* floorCharacterBiosGetCurrentPtr(uint32_t idx);
int32_t floorCharacterBiosGetPos(void* info, void* pos);
int32_t floorCharacterBiosGetMoveType(void* info);
int32_t floorDataBiosGetShadowReciveNum(void* floor);
uint32_t floorDataBiosGetShadowReciveID(void* floor, uint32_t idx);
uint32_t floorDataBiosGetShadowLightID(void* floor);
void* GSresGetResource(uint32_t group, uint32_t id);
void GSmodelSetShadowFlags(void* model, uint32_t flags);
void GSmodelSetShadowLight(void* model, void* light);
void GSmodelSetShadowSurface(void* model, int32_t count, void* surfaces);
void* GSlightCreate(void);
void GSlightSetType(void* light, int32_t type);
void GSlightSetActive(void* light, uint8_t active);
void GSlightSetPosition(void* light, float* position);
void GSlightSetTarget(void* light, float* target);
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
/* a wild grass battle (0.5.9): not a spot that stands anywhere, only a battle; what it is lives in G below */
constexpr int kGrass = 101;
/* an overworld Pokemon (0.5.9): one of the 2 or 3 standing in a town's room this visit; which one lives in O below */
constexpr int kOver = 102;
const char* Tag(int spot) { return spot == kLegend ? "legend" : spot == kGrass ? "grass" : spot == kOver ? "overworld" : "unown"; }
/* the homes are ORRE DS's data file's (legendary_homes; the built-in copy holds the places picked on the test kit; Regirock,
   Groudon and Kyogre (x3, in the water) moved on Dec 3). 0.5.9.1: the order no longer matters: the chains
   (stream_overlay_rewards.cpp) find each legendary by species, and the saved "caught" marks are species too. */
using Home = xd::orreds::Home;
const std::vector<Home>& Homes() { return xd::orreds::Current().homes; }  // read on first use, never before the game starts
constexpr int kHomeMax = 32;                                               // the caught and unlocked marks are 32 bits
int HomeCount() { return std::min(static_cast<int>(Homes().size()), kHomeMax); }
uint16_t sHomeRow[kHomeMax] = {};  // the game's row of each (stream_overlay.cpp)
uint32_t sHomeLive = 0;              // unlocked now (stream_overlay.cpp)
uint32_t sHomeCaught = 0;            // caught in its own battle, saved (only these count for the chains); bit per home
/* 0.5.9.1: what the save held, until the homes list may be read (never before the game starts): species (version 2), or
   from older saves bits by place in the list (version 1: the list they were made with, today's). Species no longer in the
   list stay here, so they are saved again and count once the list has them back. */
std::vector<uint16_t> sCaughtNats;
uint32_t sCaughtOldBits = 0;
bool sCaughtPending = false;
void ResolveHomes() {
  if (!sCaughtPending || HomeCount() == 0) return;
  sCaughtPending = false;
  sHomeCaught = sCaughtOldBits, sCaughtOldBits = 0;
  std::vector<uint16_t> unknown;
  for (const uint16_t nat : sCaughtNats) {
    bool found = false;
    for (int i = 0; i < HomeCount(); i++)
      if (Homes()[i].nat == nat) sHomeCaught |= 1u << i, found = true;
    if (!found) unknown.push_back(nat);
  }
  sCaughtNats = std::move(unknown);
}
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
float LegendK() { return sPreview.row == 0 && sLegend.home >= 0 ? Homes()[sLegend.home].size * sLegendScale : sLegendScale; }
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
/* 0.6.0: where each letter waits in its room, picked from the rooms' own floors (the test kit's room maps): tucked into a
   corner, up against a wall (raised, as if stuck to it), in a dead-end nook, and E in a corner of a house in Agate. Faces
   out into the room. The test kit's PLACE HERE still moves any of them (unown_places.txt wins); M and B (Mt. Battle) keep
   their place by the entrance. */
struct Fixed {
  char letter;
  uint16_t room;
  float x, y, z, face;
};
const Fixed kFixed[] = {
    {'O', 0xA4, -82.6f, 2.0f, -30.6f, 0.785f},  // corner
    {'H', 0x8C, 9.5f, 10.0f, -72.8f, -1.374f},  // wall
    {'I', 0x8C, -74.5f, 2.0f, -92.8f, 1.046f},  // corner
    {'G', 0x99, -7.5f, 3.0f, 227.5f, 0.785f},  // nook
    {'W', 0x99, -430.5f, 9.0f, -177.5f, 2.553f},  // wall
    {'A', 0x84, 137.5f, -4.0f, 71.6f, 0.982f},  // corner
    {'E', 0x86, 2.1f, 2.0f, -1.3f, -0.196f},  // house
    {'C', 0x0A, -2.3f, 10.0f, -113.1f, -1.767f},  // wall
    {'P', 0x77, -55.2f, 2.0f, -69.2f, 1.767f},  // nook
    {'Y', 0x77, 178.8f, 10.0f, -531.2f, -2.160f},  // wall
    {'X', 0x5A, 59.0f, 2.0f, 65.0f, 1.178f},  // corner
    {'Q', 0x5B, -25.0f, 10.0f, -53.0f, 0.393f},  // wall
    {'V', 0x5C, -25.0f, 2.0f, -43.0f, 0.589f},  // corner
    {'F', 0x64, -50.2f, 34.0f, -116.2f, 2.356f},  // nook
    {'N', 0x64, 74.8f, 10.0f, 36.2f, -0.589f},  // wall
    {'D', 0x65, 51.0f, 2.0f, -2.2f, 1.571f},  // corner
    {'L', 0x24, -5.0f, 10.0f, -32.0f, -0.196f},  // wall
    {'K', 0xA9, -1.5f, 2.0f, -83.0f, 2.945f},  // corner
    {'S', 0xA5, -50.5f, 2.0f, -26.3f, 0.589f},  // nook
    {'R', 0x2E, -45.0f, 1.0f, 48.6f, 2.356f},  // corner
    {'T', 0x2E, 47.0f, 1.0f, -45.4f, -0.785f},  // corner
    {'U', 0x2E, 47.0f, 1.0f, 48.6f, -2.356f},  // nook
    {'J', 0x40, -67.0f, 10.0f, 39.0f, -0.196f},  // wall
    {'Z', 0x53, 9.0f, 2.0f, 83.0f, -1.767f},  // corner
};
const Fixed* FixedOf(int i) {
  if (i < 0 || i >= kSpotCount) return nullptr;
  for (const Fixed& f : kFixed)
    if (f.letter == kSpots[i].letter) return &f;
  return nullptr;
}
uint16_t RoomOf(int i) {
  if (i >= 0 && i < kSpotCount && sPlaced[i].set) return sPlaced[i].room;
  if (const Fixed* f = FixedOf(i)) return f->room;
  return kSpots[i].room;
}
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
    h.version = 2;  // 0.5.9.1: the caught legendaries by National Dex number (two bytes each); 1 was bits by place in the list
    h.required = false;
    h.save = [] {
      ResolveHomes();
      std::vector<uint8_t> d;
      const auto put = [&d](uint16_t nat) { d.push_back(static_cast<uint8_t>(nat)), d.push_back(static_cast<uint8_t>(nat >> 8)); };
      if (sCaughtPending) {  // the list could not be read (no data file): an old save's places kept as 0x8000 + place
        for (int i = 0; i < 32; i++)
          if ((sCaughtOldBits >> i) & 1) put(static_cast<uint16_t>(0x8000u | static_cast<unsigned>(i)));
      } else {
        for (int i = 0; i < HomeCount(); i++)
          if ((sHomeCaught >> i) & 1) put(static_cast<uint16_t>(Homes()[i].nat));
      }
      for (const uint16_t nat : sCaughtNats) put(nat);
      return d;
    };
    h.load = [](const uint8_t* d, size_t n, uint16_t v) {
      if (v == 1 && n >= 4) {
        sHomeCaught = 0, sCaughtNats.clear();
        sCaughtOldBits = d[0] | (d[1] << 8) | (d[2] << 16) | (static_cast<uint32_t>(d[3]) << 24);
        sCaughtPending = true;
        return true;
      }
      if (v != 2 || n % 2 != 0) return false;
      sHomeCaught = 0, sCaughtOldBits = 0, sCaughtNats.clear();
      for (size_t i = 0; i + 2 <= n; i += 2) {
        const uint16_t nat = static_cast<uint16_t>(d[i] | d[i + 1] << 8);
        if (nat & 0x8000u) sCaughtOldBits |= 1u << (nat & 31u);  // an old save's place, kept (see save)
        else sCaughtNats.push_back(nat);
      }
      sCaughtPending = true;
      return true;
    };
    h.reset = [] { sHomeCaught = 0, sCaughtOldBits = 0, sCaughtNats.clear(), sCaughtPending = false; };
    xd::saveext::Register(h);
  }
} sHomesExt;
/* this room's legendary: unlocked, not caught, in kHomes order (so Latias before Latios) */
void LegendForRoom(int32_t room) {
  ResolveHomes();
  for (int i = 0; i < HomeCount(); i++) {
    if (!((sHomeLive >> i) & 1) || ((sHomeCaught >> i) & 1) || sHomeRow[i] == 0 || Homes()[i].room != static_cast<uint16_t>(room)) continue;
    if (sLegend.home != i) sLegend.caught = false;
    sLegend.row = sHomeRow[i], sLegend.room = Homes()[i].room, sLegend.level = Homes()[i].level, sLegend.home = i;
    return;
  }
  sLegend.row = 0, sLegend.room = 0, sLegend.home = -1, sLegend.caught = false;
}

/* wild grass (0.5.9): the rooms that got their grass at start-up (mods_boot.cpp; only those have wild battles: no grass, no
   battles), and the walk through it. A step is xd::orreds::kGrassStep of walking with the stick or the pad held; each step in
   a patch is a chance of a battle (the place's rate), after a few calm steps once a battle is over. */
using Grass = xd::orreds::Grass;
std::vector<uint16_t> sGrassRooms;
/* every place with grass: orre_ds.json's wild_grass, then (0.5.9.1) the parts of XD: DS's routes, given their room by
   PortXD_RouteGrassRoom once the route's room is made (on the game's thread, before any of its battles) */
std::vector<Grass> sAllGrass;
bool sAllGrassMade = false;
const std::vector<Grass>& AllGrass() {
  if (!sAllGrassMade) sAllGrass = xd::orreds::Current().grass, sAllGrassMade = true;
  return sAllGrass;
}
struct GrassWalk {
  bool have = false, moving = false;
  UfVec last{};
  float walked = 0;
  int calm = 0;
  uint32_t row = 0;
  uint8_t level = 0;
  int field = -1;
  std::string place;
  std::vector<int> fields;  // each place's battle field, looked up once (-2: not yet)
  uint32_t seed = 0;
} G;
constexpr int kGrassCalmSteps = 4;
bool sFishing = false;  // 0.5.9.1: this grass battle is a hooked fish (the companion's fishing): caught ones are tagged "fished"

/* overworld Pokemon (0.5.9): the rooms in orre_ds.json's overworld; each visit 2 or 3 of the room's spots get a Pokemon of
   the place (a rare one about 1 visit in 10). Models load one at a time, in a thread of the room, like the Unown's. */
using Over = xd::orreds::Overworld;
struct OverSlot {
  int spot = -1;  // index in the place's spots (1.0: 100 + n for a scenery Pokemon's own slot)
  int deco = -1;  // 1.0: this slot is scenery Pokemon n's while it is in reach (landed, or hovering by the player)
  uint32_t row = 0;
  uint8_t level = 0;
  void* seq = nullptr;
  UfVec at{}, face{};
  bool loaded = false, gone = false;  // gone: caught or beaten this visit
  /* 0.5.9.1, Settings > Pokemon walk about: its spot (it wanders round it), where it walks to, how long it stands first, its
     model and the port's walker (walk animations for battle models, as the Safari Zone's Pokemon have) */
  UfVec home{}, target{};
  int pause = 0;
  void* model = nullptr;
  std::shared_ptr<xd::locomotion::Walker> walker;
  float pace = 0.f;  // its speed now (it speeds up and slows down instead of starting and stopping at once)
  int walked = 0;    // game frames of this walk (for the log)
  int legs = 0;      // 1.0: legs left of this stroll (it rests when they run out)
  float lookTo = 0.f;  // 1.0: where it turns to look while it stands
  bool looking = false;
  float k = 1.f;  // 1.0: its size (TownScale)
};
/* 1.0: a Pokemon there only to be seen (the place's scenery): birds circling, or a big one coming up out of the water */
struct DecoSlot {
  int q = 0, k = 0;  // which of the place's scenery, and which of its count
  void* seq = nullptr;
  void* model = nullptr;
  bool loaded = false;
  float phase = 0.f, yaw = 0.f;
  int state = 0;  // surfacing: 0 under, waiting; 1 coming up; 2 up; 3 going down
  double stateAt = 0, nextAt = 0;
  bool spouted = false;
  /* 1.0, reach: its own slot among the town Pokemon (-1: none, it never comes in reach), the landing (0 circling, 1 gliding
     down, 2 landed, 3 rising back), where it went down from and to, hovering by the player, gone (caught or beaten) */
  int slot = -1, land = 0, landSpot = -1;
  UfVec from{}, to{};
  bool hovering = false, gone = false;
  double hoverAt = 0, lost = 0;  // when it stopped to hover; the circling time it lost meanwhile
  int leapNo = -1;
  /* 1.1, the big one: its body's height range at its size, from its model's bound (0, 0: not known, the place's numbers) */
  float bodyLo = 0.f, bodyHi = 0.f;
};
struct OverState {
  int place = -1;  // index in Current().overworld, or -1 (not an overworld room)
  bool planned = false, loading = false;
  int loadingSlot = -1, want = -1, crySlot = -1, battleSlot = -1;
  bool caught = false;  // the battle's Pokemon was caught (the catch hook)
  int field = -1;       // the place's battle field (looked up on the game's thread)
  std::vector<OverSlot> slots;
  std::chrono::steady_clock::time_point cryAt{};
  UfVec cryHero{};
  bool walkThread = false;  // 0.5.9.1: the room's walking thread was started
  bool fought = false;      // 0.5.9.1: a battle ran since the models were loaded (the room is reloaded after it: they are gone)
  std::vector<DecoSlot> deco;  // 1.0: the place's scenery this visit
  bool decoThread = false;
} O;
/* caught today (gone for the day): room << 8 | spot; cleared when the local day changes */
std::vector<uint32_t> sOverCaughtToday;
int sOverDay = -1;
int LocalDayNow() {
  const std::time_t t = std::time(nullptr);
  std::tm lt{};
#if defined(_WIN32)
  localtime_s(&lt, &t);
#else
  localtime_r(&t, &lt);
#endif
  return (lt.tm_year + 1900) * 400 + lt.tm_yday;
}
bool OverCrying() { return O.crySlot >= 0 && std::chrono::steady_clock::now() - O.cryAt < std::chrono::milliseconds(2000); }
constexpr uint32_t kStoryFlag = 0x3C4;  // the story's progress (challenges.cpp, speedrun.cpp)
uint32_t GrassRandom() {
  if (G.seed == 0) G.seed = 0x6C8E9CF5u ^ static_cast<uint32_t>(std::chrono::steady_clock::now().time_since_epoch().count());
  G.seed ^= G.seed << 13, G.seed ^= G.seed >> 17, G.seed ^= G.seed << 5;
  return G.seed;
}
int GrassPlaceOf(int32_t room) {
  if (std::find(sGrassRooms.begin(), sGrassRooms.end(), static_cast<uint16_t>(room)) == sGrassRooms.end()) return -1;
  const std::vector<Grass>& all = AllGrass();
  for (size_t i = 0; i < all.size(); i++)
    if (all[i].room == static_cast<uint16_t>(room)) return static_cast<int>(i);
  return -1;
}

struct State {
  int32_t room = 0;
  int steady = 0;
  int spot = -1;  // index in kSpots shown in this room
  void* seq = nullptr;
  bool loading = false, wantBattle = false, inBattle = false;
  /* our battle's fight was seen (fightIsFight), and frames since it ended with our battle thread not back: a thread that
     never comes back (a whiteout warp ends it) is noticed by this, not by the room (the battle's setup changes the room
     for a moment, which must not end our battle) */
  bool fightSeen = false;
  int afterFight = 0;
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
  int settled = 0;
  int quiet = 60;  // frames in a room before our models load: 6 s in the first room after the title screen (its music, read from
                   // the disc, waited behind them: the title's went on for seconds after a save loaded), else 1 s  // frames in this room; a beaten one is forgotten after 2 s in another room (not the battle's reload)  // gen: +1 per room change; a thread started in an older room does nothing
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

/* 0.6.0 fix: a letter meant to be stuck on a wall (raised) sat where the floor map ended, which is not always where the wall
   is: H floated off its wall in Phenac on the Thor. When it shows, it looks for the room's real wall behind it (the game's own
   collision, at the middle of its model) and moves back against it, facing out; with no wall within reach behind it, the
   nearest wall around it. The test kit's PLACE HERE spots stay where they were put. */
constexpr char kWallLetters[] = "HWCYQNLJ";
bool OnWall(int i) {
  const Fixed* f = FixedOf(i);
  return f != nullptr && !sPlaced[i].set && std::strchr(kWallLetters, f->letter) != nullptr;
}
void ToWall(void* model, float k) {
  UfVec mn{}, mx{};
  GSboundGetMinMax(GSmodelGetBound(model), &mn, &mx, false, false, false, false);
  const float mid = (mn.y + mx.y) * 0.5f * k, back = std::max(0.5f, -mn.z * k) + 0.4f, reach = 40.f, r = 0.5f;
  /* at the middle of its model, and a little lower (a wall shorter than how high it hangs) */
  auto cast = [&](float ang, float& dist, UfVec& hit) {
    for (const float h : {mid, mid - 6.f}) {
      UfVec a{S.at.x, S.at.y + h, S.at.z}, b{S.at.x + std::sin(ang) * reach, a.y, S.at.z + std::cos(ang) * reach};
      if (!GScolsys2HitCollision(&a, &b, r, &hit)) continue;
      dist = std::hypot(hit.x - S.at.x, hit.z - S.at.z);
      return true;
    }
    return false;
  };
  const float behind = S.face.y + 3.14159265f;
  float best = 1e9f, bestAng = behind, d = 0.f;
  UfVec hit{}, at{};
  if (cast(behind, d, hit)) best = d, at = hit;
  else
    for (int n = 0; n < 16; n++) {
      const float ang = behind + 6.28318531f * static_cast<float>(n) / 16.f;
      if (cast(ang, d, hit) && d < best) best = d, bestAng = ang, at = hit;
    }
  if (best > reach) {
    std::fprintf(stderr, "[unown] no wall found within %.0f units around it: it stays at %.1f %.1f\n", reach, S.at.x, S.at.z);
    return;
  }
  const float gap = std::max(0.f, best - back);
  S.at.x += std::sin(bestAng) * gap, S.at.z += std::cos(bestAng) * gap;
  S.face.y = bestAng + 3.14159265f;  // its back to the wall
  std::fprintf(stderr, "[unown] the wall was %.1f units away: moved %.1f units to it, now at %.1f %.1f, facing out\n", best, gap, S.at.x, S.at.z);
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
    if (!legend && OnWall(S.spot)) ToWall(m, k);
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
uint32_t sSwapRow = 0;    // the row whose field is lent, and its own field: put back after the battle, or by the frame
uint16_t sSwapOwn = 0;    // if the battle thread never came back (a whiteout warp ends it with the old room)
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
/* the battle's music (0.5.9): the borrowed Poke Spot row's own is the Poke Spots' theme (0x50D). The row's music comes first
   (fightEncountGetBgmSndDataId), so it is lent like the field: the game's usual trainer battle theme for wild Pokemon and the
   Unown, the admins' and bosses' for the legendaries (from the disc's battle rows: 0x467 plays in 169 battles, 0x57F in 20). */
constexpr uint32_t kWildBgm = 0x467, kLegendBgm = 0x57F;
uint32_t sBgmRow = 0, sBgmOwn = 0;  // the row whose music is lent, and its own
uint32_t RowBgm(uint32_t row) {
  const uint8_t* e = static_cast<const uint8_t*>(fightEncountDataBiosGetPtr(static_cast<uint16_t>(row)));
  uint32_t v = 0;
  if (e != nullptr) std::memcpy(&v, e + 0x10, 4);
  return v;
}
void SetRowBgm(uint32_t row, uint32_t bgm) {
  uint8_t* e = static_cast<uint8_t*>(fightEncountDataBiosGetPtr(static_cast<uint16_t>(row)));
  if (e != nullptr) std::memcpy(e + 0x10, &bgm, 4);
}
void PutBgmBack() {
  if (sBgmRow != 0) SetRowBgm(sBgmRow, sBgmOwn), sBgmRow = 0;
}

int32_t BattleThread() {
  if (S.startGen != S.gen || S.battleSpot < 0) return 1;
  const bool legend = S.battleSpot == kLegend, over = S.battleSpot == kOver && O.battleSlot >= 0 && O.battleSlot < static_cast<int>(O.slots.size());
  const bool grass = S.battleSpot == kGrass || over;  // an overworld Pokemon battles as a grass one, with its own species and level
  if (S.battleSpot == kOver && !over) {
    S.loading = false;
    return 1;
  }
  const OverSlot* os = over ? &O.slots[static_cast<size_t>(O.battleSlot)] : nullptr;
  const uint8_t wildLevel = over ? os->level : G.level;
  const uint32_t wildRow = over ? os->row : G.row;
  const Spot sp = grass ? Spot{'*', static_cast<uint16_t>(S.room), 0, 0.f, 0.f, wildLevel} : SpotAt(S.battleSpot);
  /* an Unown battles with the Cave Poké Spot's setup; a legendary and a wild grass Pokemon with the Rock Poké Spot's (the
     setup only: species, level and the room's own look come from us and the field) */
  const uint32_t row = PortXD_WildRowOfSpot(legend || grass ? 1 : 3);
  const bool armed = row != 0 && (grass    ? PortXD_WildArm(static_cast<int32_t>(wildRow), sp.level)
                                  : legend ? PortXD_WildArm(sLegend.row, sp.level)
                                           : PortXD_WildArmRnd(kUnownRow, sp.level, RndOfLetter(sp.letter - 'A'))) != 0;
  if (grass) std::fprintf(stderr, "[%s] %s: battle with row %u (Lv %u): %s\n", Tag(S.battleSpot), over ? "here" : G.place.c_str(), static_cast<unsigned>(wildRow), sp.level, armed ? "started" : "no battle row");
  else if (legend) std::fprintf(stderr, "[legend] battle with row %u (Lv %u): %s\n", static_cast<unsigned>(sLegend.row), sp.level, armed ? "started" : "no battle row");
  else std::fprintf(stderr, "[unown] battle with %c (Lv %u): %s\n", sp.letter, sp.level, armed ? "started" : "no battle row");
  uint16_t ownField = 0;
  int field = -1;
  if (armed && ((legend && sLegend.home >= 0) || grass)) {
    void* e = fightEncountDataBiosGetPtr(static_cast<uint16_t>(row));
    ownField = e != nullptr ? fightEncountDataBiosGetFightFloorDataId(e) : 0;
    field = over ? O.field : grass ? G.field : sLegendField;  // found on the main thread: the battle thread's stack is small
    if (field > 0 && ownField != 0 && field != ownField) {
      SetRowField(row, static_cast<uint16_t>(field));
      sFieldSwapped = e != nullptr && fightEncountDataBiosGetFightFloorDataId(e) == field;
      if (!sFieldSwapped) SetRowField(row, ownField);
      else sSwapRow = row, sSwapOwn = ownField;
    }
    std::fprintf(stderr, "[%s] battle field %d (%s)%s\n", Tag(S.battleSpot), sFieldSwapped ? field : ownField,
                 xd::challenges::FieldName(static_cast<unsigned>(sFieldSwapped ? field : ownField)).c_str(),
                 sFieldSwapped ? ", its own place's" : field < 0 ? ": no field found for its place, the Rock Poke Spot's" : "");
  }
  if (armed) {
    sBgmOwn = RowBgm(row), sBgmRow = row;
    SetRowBgm(row, legend ? kLegendBgm : kWildBgm);
    S.inBattle = true, S.fightSeen = false, S.afterFight = 0;
    scriptEncount(static_cast<uint16_t>(row), 1, 0);  // returns once the battle is over and the field is back
    if (sFieldSwapped) SetRowField(row, ownField), sFieldSwapped = false, sSwapRow = 0;
    PutBgmBack();
    S.won = fightFloorIsGcHeroWin(nullptr, fightGetFightResultId()) == 1;
    S.inBattle = false;
    S.afterBattle = true;
    std::fprintf(stderr, "[%s] the battle is over: result %u (%s)\n", Tag(S.battleSpot), static_cast<unsigned>(fightGetFightResultId()),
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
    const Home& h = Homes()[sLegend.home];
    S.at = UfVec{h.x, h.y, h.z}, S.face = UfVec{0.f, h.face, 0.f};
    return true;
  }
  if (i >= 0 && i < kSpotCount && sPlaced[i].set) {  // the test kit's PLACE HERE
    S.at = sPlaced[i].at, S.face = sPlaced[i].face;
    return true;
  }
  if (const Fixed* f = FixedOf(i)) {  // 0.6.0: its own corner or wall of the room
    S.at = UfVec{f->x, f->y, f->z}, S.face = UfVec{0.f, f->face, 0.f};
    /* 1.0: one standing on the floor faces the camera as it appears, so its letter reads (the Thor showed D in Phenac's
       Pokemon Center side-on to the camera, a thin black sliver). One hung on a wall keeps facing out from it. */
    static const char kOnWalls[] = "HWCYQNLJ";
    void* cam = GScameraGetActiveCamera();
    if (std::strchr(kOnWalls, f->letter) == nullptr && cam != nullptr) {
      UfVec c{};
      GScameraGetPosition(cam, &c);
      if (std::hypot(c.x - f->x, c.z - f->z) > 1.f) S.face.y = std::atan2(c.x - f->x, c.z - f->z);
    }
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

/* 1.0: the test kit's UNOWN AROUND ORRE buttons. The Unown now wait in corners and on walls (0.6.0), no longer a few steps
   from the room's first entrance, so the warp alone left the player at the door (the Thor, Dec 14). Once the room has
   loaded, the player is put a few steps in front of the letter, facing it, on walking ground with nothing in between. */
int sGoTo = -1;
uint32_t sGoToGen = 0;
bool sGoToNewRoom = true;
std::chrono::steady_clock::time_point sGoToAt{};
bool GoToNow(int i) {
  const UfVec keepAt = S.at, keepFace = S.face;
  const bool known = PlaceFor(i);
  const UfVec at = S.at, face = S.face;
  S.at = keepAt, S.face = keepFace;
  if (!known) return false;
  const float offs[] = {0.f, 0.5f, -0.5f, 1.f, -1.f, 1.6f, -1.6f, 2.4f, -2.4f, 3.14159265f};
  for (const float dist : {12.f, 9.f, 15.f, 7.f})
    for (const float off : offs) {
      const float a = face.y + off, cx = at.x + dist * std::sin(a), cz = at.z + dist * std::cos(a);
      float p[3] = {cx, at.y + 5.f, cz};
      UfWalkHit hits[8];
      const int n = GScolsys2WalkGetHeight(p, hits);
      float best = 1e9f;
      for (int k = 0; k < n && k < 8; k++)  // the floor under it: the one nearest its feet, not far above them (it may hang on a wall)
        if (hits[k].height <= at.y + 3.f && std::fabs(hits[k].height - (at.y - 2.f)) < std::fabs(best - (at.y - 2.f))) best = hits[k].height;
      if (best > 1e8f || at.y - best > 14.f) continue;
      UfVec from{at.x, best + 8.5f, at.z}, to{cx, best + 8.5f, cz}, hit{};
      if (GScolsys2HitCollision(&from, &to, 2.f, &hit)) continue;
      from = UfVec{at.x, best + 8.5f, at.z}, to = UfVec{cx, best + 8.5f, cz};
      if (GScolsys2HitNpcCollision(&from, &to, 3.f, &hit)) continue;
      UfVec stand{cx, best, cz}, turn{0.f, std::atan2(at.x - cx, at.z - cz), 0.f};
      peopleSetPos(0, 0x64, &stand);
      peopleSetRot(0, 0x64, &turn);
      std::fprintf(stderr, "[unown] test kit: put in front of %c at %.1f %.1f %.1f (%.0f units from it)\n", kSpots[i].letter, cx, best, cz, dist);
      return true;
    }
  std::fprintf(stderr, "[unown] test kit: no clear ground in front of %c (at %.1f %.1f %.1f): left at the room's entrance\n", kSpots[i].letter, at.x, at.y, at.z);
  return true;
}
void GoToFrame(int32_t room) {
  if (sGoTo < 0) return;
  if (std::chrono::steady_clock::now() - sGoToAt > std::chrono::seconds(20)) {
    std::fprintf(stderr, "[unown] test kit: the warp to %c's room never came; not moved\n", kSpots[sGoTo].letter);
    sGoTo = -1;
    return;
  }
  if ((sGoToNewRoom && S.gen == sGoToGen) || room != static_cast<int32_t>(RoomOf(sGoTo)) || S.settled < 20 || GSfloorIsFloorPushed()) return;
  GoToNow(sGoTo);
  sGoTo = -1;
}

bool StoryOver();
/* Complete Pokedex (0.5.9): the Pokemon marked complete (the ones that make one GBA game enough) come only with it on */
bool CompleteOn() {
  static bool checked = false, on = false;
  if (!checked) {
    const auto& reg = engine::settings::Global();
    on = reg.Find("gameplay.complete_dex") != engine::settings::kNoSetting && reg.Bool("gameplay.complete_dex").Get();
    checked = floordata != nullptr;
  }
  return on;
}
bool NightNow() {
  const std::time_t t = std::time(nullptr);
  std::tm lt{};
#if defined(_WIN32)
  localtime_s(&lt, &t);
#else
  localtime_r(&t, &lt);
#endif
  return lt.tm_hour >= 19 || lt.tm_hour < 6;
}
/* may this one come now: after_story ones once the story is over, complete ones with Complete Pokedex, night ones at night */
bool MayCome(const xd::orreds::GrassMon& m, bool storyOver) {
  return (!m.afterStory || storyOver) && (!m.complete || CompleteOn()) && (!m.night || NightNow());
}
/* wild grass: the hero's walk in this room's patches, each frame. True when a battle was started (the frame stops there). */
bool GrassStep(int32_t room) {
  if (GrassPlaceOf(room) < 0) return false;
  /* only the player's own walking counts: not in a window, a menu, a scene, the first second in the room, or while one of
     our other battles is coming */
  if (S.afterBattle || S.wantBattle || CryPending() || S.settled < S.quiet || windowGetActiveID() != 0 || PortMenu_Active() || GSfloorIsFloorPushed()) {
    G.have = false;
    return false;
  }
  UfVec hero{};
  peopleGetPos(0, 0x64, &hero);
  if (!G.have) {
    G.last = hero, G.have = true;
    return false;
  }
  const float dx = hero.x - G.last.x, dz = hero.z - G.last.z, d = std::sqrt(dx * dx + dz * dz);
  G.last = hero;
  if (!G.moving || d < 0.01f || d > 30.f) return false;  // standing, or put somewhere (not a walk)
  /* the place whose patch the hero walks in (0.5.9.1: a route's room has several, its shore and its meadow) */
  const std::vector<Grass>& all = AllGrass();
  int place = -1;
  for (size_t i = 0; i < all.size() && place < 0; i++) {
    if (all[i].room != static_cast<uint16_t>(room)) continue;
    for (const xd::orreds::GrassPatch& p : all[i].patches) {
      const float px = hero.x - p.x, pz = hero.z - p.z;
      if (px * px + pz * pz <= p.r * p.r && std::fabs(hero.y - p.y) < 15.f) place = static_cast<int>(i);
    }
  }
  if (place < 0) return false;
  const Grass& g = all[static_cast<size_t>(place)];
  G.walked += d;
  if (G.walked < xd::orreds::kGrassStep) return false;
  G.walked -= xd::orreds::kGrassStep;
  if (G.calm > 0) {
    G.calm--;
    return false;
  }
  if (GrassRandom() % 100 >= g.rate || g.pokemon.empty()) return false;
  uint32_t total = 0;
  const bool over = StoryOver();  // after_story ones (the post-game starters) only once the story is over
  for (const xd::orreds::GrassMon& m : g.pokemon) total += MayCome(m, over) ? m.weight : 0;
  if (total == 0) return false;
  uint32_t pick = GrassRandom() % total;
  const xd::orreds::GrassMon* mon = &g.pokemon.front();
  for (const xd::orreds::GrassMon& m : g.pokemon) {
    if (!MayCome(m, over)) continue;
    if (pick < m.weight) {
      mon = &m;
      break;
    }
    pick -= m.weight;
  }
  G.row = mon->row;
  G.level = static_cast<uint8_t>(mon->low + GrassRandom() % (static_cast<uint32_t>(mon->high - mon->low) + 1));
  /* story_levels: the levels follow the story (the next boss's strongest Pokemon, after the end the final boss's) */
  const int boss = g.story ? xd::challenges::StoryBossLevel(GSflagGet(kStoryFlag)) : 0;
  if (boss > 0) {
    const int lo = std::clamp(boss + g.storyLow, 2, 100), hi = std::clamp(boss + g.storyHigh, lo, 100);
    G.level = static_cast<uint8_t>(lo + static_cast<int>(GrassRandom() % static_cast<uint32_t>(hi - lo + 1)));
  }
  G.place = g.place;
  /* the place's own battle field, looked up here on the game's own thread (the lookup reads every battle: too much for the
     battle thread's small stack, as with the legendaries) */
  if (G.fields.size() != AllGrass().size()) G.fields.assign(AllGrass().size(), -2);
  if (G.fields[static_cast<size_t>(place)] == -2) G.fields[static_cast<size_t>(place)] = g.field.empty() ? -1 : xd::challenges::FieldFor(g.field);
  G.field = G.fields[static_cast<size_t>(place)];
  G.walked = 0;
  std::fprintf(stderr, "[grass] %s: a wild row %u (Lv %u) at %.1f %.1f %.1f\n", g.place.c_str(), static_cast<unsigned>(G.row), G.level, hero.x, hero.y, hero.z);
  S.battleSpot = kGrass;
  if (!Start(&BattleThread)) {
    S.battleSpot = -1;
    return false;
  }
  return true;
}

/* ---- overworld Pokemon (0.5.9) ---- */
bool OverOn() {
  static bool checked = false, on = false;
  if (!checked) {
    const auto& reg = engine::settings::Global();
    on = reg.Find("gameplay.overworld_pokemon") != engine::settings::kNoSetting && reg.Bool("gameplay.overworld_pokemon").Get();
    checked = floordata != nullptr;
  }
  return on && !PortXD_IsXG();
}
/* 0.5.9.1: Settings > Pokemon walk about (off by default): the town Pokemon wander round their spots */
bool WalkOn() {
  static bool checked = false, on = false;
  if (!checked) {
    const auto& reg = engine::settings::Global();
    on = reg.Find("gameplay.overworld_walk") != engine::settings::kNoSetting && reg.Bool("gameplay.overworld_walk").Get();
    checked = floordata != nullptr;
  }
  return on;
}
/* 1.0: Settings > Pokemon scenery (on to begin with): the places' Pokemon only to be seen */
bool SceneryOn() {
  static bool checked = false, on = true;
  if (!checked) {
    const auto& reg = engine::settings::Global();
    on = reg.Find("gameplay.overworld_scenery") == engine::settings::kNoSetting || reg.Bool("gameplay.overworld_scenery").Get();
    checked = floordata != nullptr;
  }
  return on;
}
int OverPlaceOf(int32_t room) {
  const std::vector<Over>& all = xd::orreds::Current().overworld;
  for (size_t i = 0; i < all.size(); i++)
    if (all[i].room == static_cast<uint16_t>(room)) return static_cast<int>(i);
  return -1;
}
constexpr float kOverSolid = 6.f, kOverTalk = 12.f;
constexpr uint32_t kOverRareIn = 10;  // a rare slot about 1 visit in 10

/* the level of a place's Pokemon now: the story's (next to the next boss), or its own */
uint8_t WildLevel(bool story, int8_t lo, int8_t hi, const xd::orreds::GrassMon& m) {
  const int boss = story ? xd::challenges::StoryBossLevel(GSflagGet(kStoryFlag)) : 0;
  if (boss <= 0) return static_cast<uint8_t>(m.low + GrassRandom() % (static_cast<uint32_t>(m.high - m.low) + 1));
  const int a = std::clamp(boss + lo, 2, 100), b = std::clamp(boss + hi, a, 100);
  return static_cast<uint8_t>(a + static_cast<int>(GrassRandom() % static_cast<uint32_t>(b - a + 1)));
}
bool StoryOver() { return PortXD_StoryStep(13, nullptr, nullptr) == 1; }
/* one Pokemon of the list by weight, among those that may come now (rare: only the rare ones; else only the common ones).
   1.0: taken, the rows already standing in the room this visit: each one there already makes that kind a quarter as
   likely again (the Thor showed three Lotad in Agate, which has two kinds before the Complete Pokedex: a visit with three
   was all one kind 1 time in 4; now about 1 in 85, and a pair of one kind still happens) */
const xd::orreds::GrassMon* PickWild(const std::vector<xd::orreds::GrassMon>& list, bool rare, bool over, const std::vector<uint32_t>* taken = nullptr) {
  auto weightOf = [&](const xd::orreds::GrassMon& m) {
    uint32_t w = m.weight * 16u;
    if (taken != nullptr)
      for (const uint32_t r : *taken)
        if (r == m.row) w = std::max(1u, w / 4u);
    return w;
  };
  uint32_t total = 0;
  for (const auto& m : list)
    if (m.rare == rare && MayCome(m, over)) total += weightOf(m);
  if (total == 0) return nullptr;
  uint32_t pick = GrassRandom() % total;
  for (const auto& m : list) {
    if (m.rare != rare || !MayCome(m, over)) continue;
    const uint32_t w = weightOf(m);
    if (pick < w) return &m;
    pick -= w;
  }
  return nullptr;
}

/* this visit's Pokemon: 2 or 3 of the room's spots not caught from today, one of them perhaps rare */
void OverPlan(int32_t room) {
  O.planned = true;
  const Over& o = xd::orreds::Current().overworld[static_cast<size_t>(O.place)];
  const int today = LocalDayNow();
  if (today != sOverDay) sOverDay = today, sOverCaughtToday.clear();
  std::vector<int> free;
  for (int i = 0; i < static_cast<int>(o.spots.size()); i++)
    if (std::find(sOverCaughtToday.begin(), sOverCaughtToday.end(), static_cast<uint32_t>(room) << 8 | static_cast<uint32_t>(i)) == sOverCaughtToday.end())
      free.push_back(i);
  /* 1.0: not where the room's people stand (the room's own list of them: 18 units clear, 30 for those who walk about),
     unless that leaves fewer than two */
  {
    std::vector<int> clear;
    void* floor = floorDataBiosGetCurrentPtr();
    const uint32_t people = floor != nullptr ? floorDataBiosGetCharNum(floor) : 0;
    for (const int i : free) {
      const xd::orreds::OverworldSpot& p = o.spots[static_cast<size_t>(i)];
      bool ok = true;
      for (uint32_t k = 0; k < people && k < 64 && ok; k++) {
        void* c = floorCharacterBiosGetCurrentPtr(k);
        if (c == nullptr) continue;
        UfVec at{};
        floorCharacterBiosGetPos(c, &at);
        const float clearOf = floorCharacterBiosGetMoveType(c) != 0 ? 30.f : 18.f;
        ok = std::hypot(at.x - p.x, at.z - p.z) >= clearOf || std::fabs(at.y - p.y) > 15.f;
      }
      if (ok) clear.push_back(i);
    }
    if (clear.size() < free.size())
      std::fprintf(stderr, "[overworld] %s: %d of %d spots are by the room's people this visit\n", o.place.c_str(), static_cast<int>(free.size() - clear.size()),
                   static_cast<int>(free.size()));
    if (clear.size() >= 2) free.swap(clear);
  }
  /* 1.0 (the Thor: an Abra stood right under the Beautifly): not under where the place's low fliers go (circling or
     roaming 10 or less over the ground): 18 units clear of their circle or their loop on the same level, unless that leaves fewer than two */
  if (SceneryOn()) {
    using K = xd::orreds::Overworld::Scenery::Kind;
    const auto under = [&](const xd::orreds::OverworldSpot& p) {
      for (const auto& sc : o.scenery) {
        if (sc.height > 10.f || (sc.day && NightNow()) || (sc.night && !NightNow())) continue;
        if (sc.kind == K::kCircle && std::fabs(p.y - sc.y) < 8.f && std::hypot(p.x - sc.x, p.z - sc.z) < sc.radius + 18.f) return true;
        if (sc.kind == K::kRoam)
          for (size_t i = 0; i < sc.path.size(); i++) {
            const auto& a0 = sc.path[i];
            const auto& a1 = sc.path[(i + 1) % sc.path.size()];
            const float ex = a1[0] - a0[0], ez = a1[2] - a0[2], l2 = ex * ex + ez * ez;
            const float t = l2 > 1e-3f ? std::clamp(((p.x - a0[0]) * ex + (p.z - a0[2]) * ez) / l2, 0.f, 1.f) : 0.f;
            if (std::fabs(p.y - (a0[1] + (a1[1] - a0[1]) * t)) < 8.f && std::hypot(p.x - (a0[0] + ex * t), p.z - (a0[2] + ez * t)) < 18.f) return true;
          }
      }
      return false;
    };
    std::vector<int> open;
    for (const int i : free)
      if (!under(o.spots[static_cast<size_t>(i)])) open.push_back(i);
    if (open.size() >= 2 && open.size() < free.size()) {
      std::fprintf(stderr, "[overworld] %s: %d spots are under the scenery's low fliers, left out\n", o.place.c_str(), static_cast<int>(free.size() - open.size()));
      free.swap(open);
    }
  }
  const int want = std::min(static_cast<int>(free.size()), GrassRandom() % 100 < 40 ? 3 : 2);
  const bool over = StoryOver();
  bool rareDone = GrassRandom() % kOverRareIn != 0;
  std::vector<uint32_t> taken;  // 1.0: the kinds already placed (fewer repeats)
  for (int k = 0; k < want; k++) {
    const int at = static_cast<int>(GrassRandom() % free.size());
    const int spot = free[static_cast<size_t>(at)];
    free.erase(free.begin() + at);
    const xd::orreds::GrassMon* m = rareDone ? nullptr : PickWild(o.pokemon, true, over);
    rareDone = true;
    if (m == nullptr) m = PickWild(o.pokemon, false, over, &taken);
    if (m == nullptr) continue;
    taken.push_back(m->row);
    OverSlot s;
    s.spot = spot;
    s.row = m->row;
    s.level = WildLevel(o.story, o.storyLow, o.storyHigh, *m);
    const xd::orreds::OverworldSpot& p = o.spots[static_cast<size_t>(spot)];
    s.at = UfVec{p.x, p.y, p.z};
    s.face = UfVec{0.f, static_cast<float>(GrassRandom() % 628) / 100.f, 0.f};  // each one looks its own way
    s.home = s.at, s.target = s.at, s.pause = 60 + static_cast<int>(GrassRandom() % 180);  // walking about: not all at once
    s.legs = 1 + static_cast<int>(GrassRandom() % 3);  // 1.0: off on a stroll soon after the room opens
    O.slots.push_back(s);
    std::fprintf(stderr, "[overworld] %s: row %u (Lv %u%s) at spot %d (%.1f %.1f %.1f)\n", o.place.c_str(), static_cast<unsigned>(s.row), s.level,
                 m->rare ? ", rare" : "", spot, p.x, p.y, p.z);
  }
  /* 1.0: the place's scenery (only the day ones by day, the night ones at night) */
  for (int q = 0; SceneryOn() && q < static_cast<int>(o.scenery.size()); q++) {
    const auto& sc = o.scenery[static_cast<size_t>(q)];
    if ((sc.day && NightNow()) || (sc.night && !NightNow())) continue;
    for (int k = 0; k < sc.count; k++) {
      DecoSlot d;
      d.q = q, d.k = k, d.phase = static_cast<float>(k) * 2.1f + static_cast<float>(GrassRandom() % 628) / 100.f;
      if (sc.lands || sc.hover) {  // its own town Pokemon slot, empty (no model) until it comes in reach
        OverSlot t;
        t.spot = 100 + static_cast<int>(O.deco.size()), t.deco = static_cast<int>(O.deco.size()), t.row = sc.row, t.loaded = true;
        xd::orreds::GrassMon m;
        m.low = sc.low, m.high = sc.high;
        t.level = std::max(sc.minLevel, WildLevel(o.story, o.storyLow, o.storyHigh, m));
        d.slot = static_cast<int>(O.slots.size());
        O.slots.push_back(t);
      }
      O.deco.push_back(d);
    }
  }
  /* the place's own battle field, looked up here on the game's thread (as the grass and the legendaries) */
  O.field = o.field.empty() ? -1 : xd::challenges::FieldFor(o.field);
}

bool OnGround(float x, float y, float z);  // (with the walking, below)
/* 1.0: a town Pokemon's size. Battle models come in very different sizes (a Minun as tall as a Tentacool), so each is
   sized from its Pokedex height instead: about as tall next to the hero (12.5, a person of about 1.45 m) as it really is,
   the small ones a little bigger so they can be seen (4.5 at least), none taller than 18; and never more than twice or
   less than half its model's own size, in case a model's bounds are odd (the legendary homes keep their own sizes) */
float TownScale(float modelHeight, float modelAcross, unsigned realDm) {
  /* (the Thor, 1.0: a flying Wingull's model is flat, wings out, so by its height alone it was doubled: a giant Wingull.
     Its size now goes by its height or three quarters of its longest side across, whichever is more) */
  const float size = std::max(modelHeight, 0.75f * modelAcross);
  if (size < 0.5f || realDm == 0) return 1.f;
  const float want = std::clamp(8.6f * std::pow(static_cast<float>(realDm) / 10.f, 0.75f), 4.5f, 18.f);
  return std::clamp(want / size, 0.5f, 2.f);
}
uint32_t sOverGen = 0;
int32_t OverSpawnThread() {
  const uint32_t mine = sOverGen;
  const int i = O.loadingSlot;
  if (mine != S.gen || i < 0 || i >= static_cast<int>(O.slots.size())) {
    if (mine == S.gen) O.loading = false;
    return 1;
  }
  const uint32_t row = O.slots[static_cast<size_t>(i)].row;
  const uint16_t model = static_cast<uint16_t>(static_cast<uint32_t>(pokemonGetStatus(nullptr, static_cast<uint16_t>(row), 0x66, 0)));
  void* seq = model != 0 ? Sequence_LoadPokemon(model, 0, false) : nullptr;
  if (mine != S.gen || i >= static_cast<int>(O.slots.size())) return 1;  // left the room while it loaded (the room change dropped the slots)
  OverSlot& s = O.slots[static_cast<size_t>(i)];
  void* m = seq != nullptr ? Sequence_GetGSmodel(seq) : nullptr;
  if (m != nullptr) {
    UfVec mn{}, mx{};
    GSboundGetMinMax(GSmodelGetBound(m), &mn, &mx, false, false, false, false);
    const float height = mx.y - mn.y;
    const unsigned realDm = static_cast<unsigned>(pokemonGetStatus(nullptr, static_cast<uint16_t>(s.row), 0x5E, 0));
    s.k = TownScale(height, std::max(mx.x - mn.x, mx.z - mn.z), realDm);
    std::fprintf(stderr, "[overworld] row %u: model %.1f tall, %.1f m in the Pokedex: size %.2f (%.1f tall; the hero is about 12.5)\n",
                 static_cast<unsigned>(s.row), height, realDm / 10.f, s.k, height * s.k);
    UfVec scale{s.k, s.k, s.k};
    GSmodelSetRenderCamera(m, nullptr);
    GSmodelSetBoundCheck(m, 0);
    GSmodelSetPosition(m, &s.at);
    GSmodelSetRotation(m, &s.face);
    GSmodelSetScale(m, &scale);
    Sequence_SetVisibility(seq, true);
    Sequence_DoAnimation(seq, 0);
    s.seq = seq;
    s.model = m;
    if (WalkOn()) {  // 0.5.9.1: legs for walking about (its size and shape as the port's field Pokemon measure theirs)
      const bool hover = height > 0.001f && mn.y > 0.15f * height, upright = height > 1.15f * (mx.z - mn.z);
      s.walker = std::make_shared<xd::locomotion::Walker>();
      s.walker->Attach(static_cast<_GSmodel*>(m), static_cast<int>(s.row), 0, s.k, height * s.k, 17.f, upright, hover, "town pokemon");
    }
  }
  s.loaded = true;
  if (m == nullptr) s.gone = true;  // nothing stands there: no battle with nothing
  if (m != nullptr && !OnGround(s.at.x, s.at.y, s.at.z))  // 1.0: for the spot lists (a spot off the ground, or in a fountain)
    std::fprintf(stderr, "[overworld] spot %d (%.1f %.1f %.1f): no walking ground at its height\n", s.spot, s.at.x, s.at.y, s.at.z);
  std::fprintf(stderr, "[overworld] row %u at %.1f %.1f %.1f: %s\n", static_cast<unsigned>(s.row), s.at.x, s.at.y, s.at.z, m != nullptr ? "shown" : "the model did not load");
  O.loading = false;
  return 1;
}
int32_t OverHideThread() {
  const int i = O.loadingSlot;
  if (sOverGen != S.gen) return 1;
  if (i >= 0 && i < static_cast<int>(O.slots.size()) && O.slots[static_cast<size_t>(i)].seq != nullptr) {
    Sequence_SetVisibility(O.slots[static_cast<size_t>(i)].seq, false);
    O.slots[static_cast<size_t>(i)].seq = nullptr;
    O.slots[static_cast<size_t>(i)].model = nullptr, O.slots[static_cast<size_t>(i)].walker.reset();  // 0.5.9.1: its legs go with it
  }
  O.loading = false;
  return 1;
}
bool OverStart(int32_t (*fn)(), int slot) {
  O.loading = true, O.loadingSlot = slot, sOverGen = S.gen;
  if (GSthreadCreate(1, static_cast<uint32_t>(GSfloorGetCurrentFloorGroupID()), 0x4000, 1, 1, reinterpret_cast<void*>(fn)) != nullptr) return true;
  O.loading = false;
  return false;
}

/* ---- 1.0: scenery (Pokemon only to be seen) ---- */
double DecoNow() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
int32_t DecoSpawnThread() {
  const uint32_t mine = sOverGen;
  const int i = O.loadingSlot;
  if (mine != S.gen || i < 0 || i >= static_cast<int>(O.deco.size()) || O.place < 0) {
    if (mine == S.gen) O.loading = false;
    return 1;
  }
  const auto& q = xd::orreds::Current().overworld[static_cast<size_t>(O.place)].scenery[static_cast<size_t>(O.deco[static_cast<size_t>(i)].q)];
  const uint16_t model = static_cast<uint16_t>(static_cast<uint32_t>(pokemonGetStatus(nullptr, static_cast<uint16_t>(q.row), 0x66, 0)));
  void* seq = model != 0 ? Sequence_LoadPokemon(model, 0, false) : nullptr;
  if (mine != S.gen || i >= static_cast<int>(O.deco.size())) return 1;
  DecoSlot& d = O.deco[static_cast<size_t>(i)];
  void* m = seq != nullptr ? Sequence_GetGSmodel(seq) : nullptr;
  if (m != nullptr) {
    /* its size as the town Pokemon's (TownScale; so a landed Wingull is a town Wingull's size), times the place's size;
       the big one that comes up out of the water keeps its own (its heights are in its model's units) */
    UfVec mn{}, mx{};
    GSboundGetMinMax(GSmodelGetBound(m), &mn, &mx, false, false, false, false);
    const unsigned realDm = static_cast<unsigned>(pokemonGetStatus(nullptr, static_cast<uint16_t>(q.row), 0x5E, 0));
    const float k = q.surface ? q.size : q.size * TownScale(mx.y - mn.y, std::max(mx.x - mn.x, mx.z - mn.z), realDm);
    UfVec scale{k, k, k}, at{q.x, q.surface ? q.y - q.height - q.rise : q.y + q.height, q.z}, face{};
    GSmodelSetRenderCamera(m, nullptr);
    GSmodelSetBoundCheck(m, 0);
    GSmodelSetPosition(m, &at);
    GSmodelSetRotation(m, &face);
    GSmodelSetScale(m, &scale);
    Sequence_SetVisibility(seq, !q.surface && q.kind != xd::orreds::Overworld::Scenery::Kind::kLeap);
    Sequence_DoAnimation(seq, 0);
    /* 1.1 (the Thor's video of 12-19: Wailord's whole body showed as it went "under the water"): the ones in the water are
       drawn in the hero's render layers, as the port's field Pokemon are, so the room's own sea, drawn over the people,
       covers the part under the surface instead of the Pokemon being drawn over the sea */
    if (q.surface || q.kind == xd::orreds::Overworld::Scenery::Kind::kLeap || q.kind == xd::orreds::Overworld::Scenery::Kind::kDrift) {
      int32_t layers[8];
      const int n = PortXD_HeroRenderLayers(layers, 8);
      if (n > 0) GSmodelSetRenderLayer(m, n, layers);
      std::fprintf(stderr, "[scenery] row %u: drawn %s\n", static_cast<unsigned>(q.row), n > 0 ? "with the hero's render layers (under the room's water)" : "in its own layers (no hero to copy)");
    }
    if (q.surface && mx.y > mn.y) {
      d.bodyLo = mn.y * k, d.bodyHi = mx.y * k;
      std::fprintf(stderr, "[scenery] row %u: body %.1f to %.1f over its feet at its size\n", static_cast<unsigned>(q.row), d.bodyLo, d.bodyHi);
    }
    d.seq = seq, d.model = m;
    d.state = 0, d.stateAt = DecoNow(), d.nextAt = d.stateAt + 8.0 + static_cast<double>(GrassRandom() % 12);
  }
  d.loaded = true;
  static const char* const kKind[] = {"circles", "comes up out of the water now and then", "floats on the water", "perches", "leaps out of the water", "roams"};
  std::fprintf(stderr, "[scenery] row %u %s%s: %s\n", static_cast<unsigned>(q.row), kKind[static_cast<int>(q.kind)], q.lands ? " (lands now and then: a battle)" : q.hover ? " (stops by you: a battle)" : "", m != nullptr ? "shown" : "the model did not load");
  O.loading = false;
  return 1;
}
/* 1.0: a scenery Pokemon comes in reach: its model in its own town Pokemon slot (A next to it: its battle, as the town's) */
void DecoLink(DecoSlot& d, const UfVec& ground, float face) {
  if (d.slot < 0 || d.slot >= static_cast<int>(O.slots.size())) return;
  OverSlot& t = O.slots[static_cast<size_t>(d.slot)];
  if (t.gone) return;
  t.seq = d.seq, t.model = d.model, t.at = ground, t.home = ground, t.target = ground, t.face = UfVec{0.f, face, 0.f};
  std::fprintf(stderr, "[scenery] row %u is in reach at (%.1f %.1f %.1f): A for a battle\n", static_cast<unsigned>(t.row), ground.x, ground.y, ground.z);
}
void DecoUnlink(DecoSlot& d) {
  if (d.slot < 0 || d.slot >= static_cast<int>(O.slots.size())) return;
  OverSlot& t = O.slots[static_cast<size_t>(d.slot)];
  if (!t.gone) t.seq = nullptr, t.model = nullptr;
}
/* a free spot of the place to land on: no town Pokemon there or on its way, not right by the player, the nearest to where
   it circles (-1: none) */
int DecoFreeSpot(const xd::orreds::Overworld& place, float x, float z, const UfVec& hero) {
  int best = -1;
  float bestD = 1e9f;
  for (int i = 0; i < static_cast<int>(place.spots.size()); i++) {
    const auto& p = place.spots[static_cast<size_t>(i)];
    if (std::hypot(p.x - hero.x, p.z - hero.z) < 25.f) continue;
    bool taken = false;
    for (const OverSlot& o : O.slots)
      if (o.seq != nullptr && !o.gone && (std::hypot(o.at.x - p.x, o.at.z - p.z) < 15.f || std::hypot(o.target.x - p.x, o.target.z - p.z) < 15.f)) taken = true;
    for (const DecoSlot& d : O.deco)
      if (d.landSpot == i && d.land != 0) taken = true;
    const float dd = std::hypot(p.x - x, p.z - z);
    if (!taken && dd < bestD && dd < 260.f) best = i, bestD = dd;
  }
  return best;
}
/* one game frame of the scenery: birds round their circle (landing now and then, or stopping by the player), floaters on
   the water, perchers, leapers, the big one up and down */
void DecoStep() {
  if (O.place < 0 || O.fought || fightIsFight() != 0 || GSfloorIsFloorPushed() || O.crySlot >= 0) return;
  const auto& place = xd::orreds::Current().overworld[static_cast<size_t>(O.place)];
  const double now = DecoNow();
  UfVec hero{};
  peopleGetPos(0, 0x64, &hero);
  using K = xd::orreds::Overworld::Scenery::Kind;
  for (int di = 0; di < static_cast<int>(O.deco.size()); di++) {
    DecoSlot& d = O.deco[static_cast<size_t>(di)];
    if (d.model == nullptr || d.gone || d.q >= static_cast<int>(place.scenery.size())) continue;
    const auto& q = place.scenery[static_cast<size_t>(d.q)];
    if (d.slot >= 0 && d.slot < static_cast<int>(O.slots.size()) && O.slots[static_cast<size_t>(d.slot)].gone) {
      if (d.seq != nullptr) Sequence_SetVisibility(d.seq, false);  // 1.0: out of sight, not left standing in the air
      d.gone = true, d.model = nullptr, d.seq = nullptr;  // caught or beaten: its slot hides it; gone this visit
      continue;
    }
    UfVec at{}, face{};
    if (q.kind == K::kCircle || q.kind == K::kRoam) {
      /* circle: each of a flock on its own circle, a little smaller and higher than the last, every other one the other way
         round. roam (1.0): a smooth loop through the place's points at "speed" units a second, the flock spread out along
         it, each a little higher than the last, bobbing */
      const float r = q.radius * (1.f - 0.22f * static_cast<float>(d.k)), w = q.speed * (d.k % 2 == 0 ? 1.f : -1.15f);
      const auto circle = [&](double tt, UfVec& p, float& yaw) {
        const float t = static_cast<float>(std::fmod(tt - d.lost, 10000.0));
        if (q.kind == K::kRoam) {
          const int n = static_cast<int>(q.path.size());
          float len = 0.f;
          for (int i = 0; i < n; i++) {
            const auto& a0 = q.path[static_cast<size_t>(i)];
            const auto& a1 = q.path[static_cast<size_t>((i + 1) % n)];
            len += std::hypot(a1[0] - a0[0], a1[2] - a0[2]);
          }
          if (len < 1.f) {
            p = UfVec{q.path[0][0], q.path[0][1] + q.height, q.path[0][2]}, yaw = 0.f;
            return;
          }
          const auto spot = [&](float sAt) {  // where it is sAt units along the loop (a Catmull-Rom curve through the points)
            float sm = std::fmod(sAt, len);
            if (sm < 0.f) sm += len;
            int i = 0;
            float segLen = 0.f;
            for (; i < n; i++) {
              const auto& a0 = q.path[static_cast<size_t>(i)];
              const auto& a1 = q.path[static_cast<size_t>((i + 1) % n)];
              segLen = std::hypot(a1[0] - a0[0], a1[2] - a0[2]);
              if (sm <= segLen || i == n - 1) break;
              sm -= segLen;
            }
            const float u = segLen > 1e-3f ? std::clamp(sm / segLen, 0.f, 1.f) : 0.f, u2 = u * u, u3 = u2 * u;
            const auto& p0 = q.path[static_cast<size_t>((i + n - 1) % n)];
            const auto& p1 = q.path[static_cast<size_t>(i)];
            const auto& p2 = q.path[static_cast<size_t>((i + 1) % n)];
            const auto& p3 = q.path[static_cast<size_t>((i + 2) % n)];
            float o[3];
            for (int c = 0; c < 3; c++)
              o[c] = 0.5f * (2.f * p1[c] + (p2[c] - p0[c]) * u + (2.f * p0[c] - 5.f * p1[c] + 4.f * p2[c] - p3[c]) * u2 + (3.f * p1[c] - p0[c] - 3.f * p2[c] + p3[c]) * u3);
            return UfVec{o[0], o[1], o[2]};
          };
          /* (how far along, worked out in full and then round the loop: no jump when t comes round its 10000 s) */
          const float sAt = static_cast<float>(std::fmod(static_cast<double>(len) * d.k / std::max(1, q.count) + d.phase * 7.0 + static_cast<double>(q.speed) * (tt - d.lost), static_cast<double>(len)));
          const UfVec a = spot(sAt), ahead = spot(sAt + 2.f);
          p = UfVec{a.x, a.y + q.height + 2.f * static_cast<float>(d.k) + 1.5f * std::sin(t * 2.1f + d.phase), a.z};
          yaw = std::atan2(ahead.x - a.x, ahead.z - a.z);  // the way it flies
          return;
        }
        const float a = d.phase + static_cast<float>(std::fmod(static_cast<double>(w) * (tt - d.lost), 6.283185307179586));  // (no jump at the 10000 s turn)
        p = UfVec{q.x + r * std::cos(a), q.y + q.height + 8.f * static_cast<float>(d.k) + 3.f * std::sin(t * 1.3f + d.phase), q.z + r * std::sin(a)};
        yaw = std::atan2(-std::sin(a) * w, std::cos(a) * w);  // the way it flies
      };
      float yaw = 0.f;
      circle(now, at, yaw);
      /* hover: a low one stops by the player (in reach, a battle) and goes on when the player leaves */
      if (q.hover && d.land == 0) {
        const float hd = std::hypot(hero.x - at.x, hero.z - at.z);
        const float ground = q.kind == K::kRoam ? hero.y : q.y;  // (a roaming one: the ground under it is where the player stands)
        if (!d.hovering && hd < 18.f && std::fabs(hero.y - (q.kind == K::kRoam ? at.y - q.height : q.y)) < 12.f) {
          d.hovering = true, d.hoverAt = now, d.from = at, d.to = UfVec{0.f, yaw, 0.f};
          DecoLink(d, UfVec{at.x, ground, at.z}, yaw);
        }
        if (d.hovering) {
          at = d.from, yaw = d.to.y;
          const UfVec fh{hero.x - at.x, 0.f, hero.z - at.z};
          yaw = std::atan2(fh.x, fh.z);  // it turns to the player
          if (hd > 32.f) DecoUnlink(d), d.hovering = false, d.lost += now - d.hoverAt;  // the player left: it flies on
        }
      }
      /* lands: now and then it glides down to a free spot (3 s), stays (in reach, a battle) and rises back to its circle */
      if (q.lands && !d.hovering) {
        if (d.nextAt == 0) d.nextAt = now + 20.0 + static_cast<double>(GrassRandom() % 40);
        const float k = static_cast<float>(now - d.stateAt);
        if (d.land == 0 && now >= d.nextAt) {
          const int sp = DecoFreeSpot(place, q.x, q.z, hero);
          if (sp >= 0) {
            const auto& p = place.spots[static_cast<size_t>(sp)];
            d.land = 1, d.stateAt = now, d.landSpot = sp, d.from = at, d.to = UfVec{p.x, p.y, p.z};
            std::fprintf(stderr, "[scenery] row %u comes down to spot %d\n", static_cast<unsigned>(q.row), sp);
          } else {
            d.nextAt = now + 15.0;
          }
        }
        if (d.land == 1) {
          const float u = std::min(1.f, k / 3.f), e = u * u * (3.f - 2.f * u);
          at = UfVec{d.from.x + (d.to.x - d.from.x) * e, d.from.y + (d.to.y - d.from.y) * e + 6.f * std::sin(u * 3.14159265f), d.from.z + (d.to.z - d.from.z) * e};
          yaw = std::atan2(d.to.x - d.from.x, d.to.z - d.from.z);
          if (u >= 1.f) d.land = 2, d.stateAt = now, d.spouted = false, DecoLink(d, d.to, yaw), d.from.y = yaw;  // (from.y: the way it faces, landed)
        } else if (d.land == 2) {
          at = d.to, yaw = d.from.y;
          /* it stays 25 to 40 s, and while the player is near it waits */
          const bool near = std::hypot(hero.x - d.to.x, hero.z - d.to.z) < 30.f;
          if (k > 25.f + static_cast<float>(di % 4) * 5.f && !near) {
            DecoUnlink(d), d.land = 3, d.stateAt = now, d.from = d.to;
            std::fprintf(stderr, "[scenery] row %u flies off again\n", static_cast<unsigned>(q.row));
          }
        } else if (d.land == 3) {
          UfVec back{};
          float by = 0.f;
          circle(now, back, by);
          const float u = std::min(1.f, k / 3.f), e = u * u * (3.f - 2.f * u);
          at = UfVec{d.from.x + (back.x - d.from.x) * e, d.from.y + (back.y - d.from.y) * e, d.from.z + (back.z - d.from.z) * e};
          yaw = std::atan2(back.x - d.from.x, back.z - d.from.z);
          if (u >= 1.f) d.land = 0, d.landSpot = -1, d.nextAt = now + 40.0 + static_cast<double>(GrassRandom() % 50);
        }
      }
      face = UfVec{0.f, yaw, 0.f};
    } else if (q.kind == K::kDrift) {
      /* floating round a little loop on the water, bobbing; a ripple now and then */
      const float r = q.radius * (1.f - 0.3f * static_cast<float>(d.k)), w = q.speed * (d.k % 2 == 0 ? 1.f : -1.f);
      const float t = static_cast<float>(std::fmod(now, 10000.0)), a = d.phase + w * t;
      at = UfVec{q.x + r * std::cos(a), q.y + q.height + 0.25f * std::sin(t * 2.f + d.phase), q.z + r * std::sin(a)};
      face = UfVec{0.f, std::atan2(-std::sin(a) * w, std::cos(a) * w), 0.f};
      if (now >= d.nextAt) d.nextAt = now + 2.2 + static_cast<double>(GrassRandom() % 10) / 10.0, PortXD_WorldSplash(at.x, q.y, at.z, 2, 1.2f * q.size);
    } else if (q.kind == K::kPerch) {
      const auto& p = q.perches[static_cast<size_t>(std::min(d.k, static_cast<int>(q.perches.size()) - 1))];
      at = UfVec{p[0], p[1], p[2]}, face = UfVec{0.f, p[3], 0.f};
    } else if (q.kind == K::kLeap) {
      /* out of the water every few seconds: an arc along its way, a splash at each end */
      const double per = std::max(1.5f, q.every), air = 1.0;
      /* 1.0 (Phenac's fountain): with a "radius", each leap is somewhere new on a ring round "at", along the ring, either
         way round; a school's fish take turns */
      const double tt = now + static_cast<double>(d.phase) + per * static_cast<double>(d.k) / static_cast<double>(std::max(1, q.count));
      const int no = static_cast<int>(tt / per);
      const float u = static_cast<float>((tt - no * per) / air);
      if (u > 1.f) {
        Sequence_SetVisibility(d.seq, false);
        continue;
      }
      float lx = q.x, lz = q.z, dx = q.dirX, dz = q.dirZ;
      if (q.radius > 0.f) {
        uint32_t h = static_cast<uint32_t>(no) * 2654435761u ^ static_cast<uint32_t>(d.k + 1) * 0x9E3779B9u;
        h ^= h >> 15, h *= 0x2C1B3C6Du, h ^= h >> 12;
        const float a = static_cast<float>(h & 0xFFFF) / 65536.f * 6.2831853f, way = (h & 0x10000u) != 0 ? 1.f : -1.f;
        lx = q.x + q.radius * std::cos(a), lz = q.z + q.radius * std::sin(a), dx = -std::sin(a) * way, dz = std::cos(a) * way;
      }
      if (no != d.leapNo) {
        d.leapNo = no;
        Sequence_SetVisibility(d.seq, true);
        PortXD_WorldSplash(lx - dx * q.span * 0.4f, q.y, lz - dz * q.span * 0.4f, 0, 0.8f * q.size);
        d.spouted = false;
      }
      if (u > 0.85f && !d.spouted) d.spouted = true, PortXD_WorldSplash(lx + dx * q.span * 0.4f, q.y, lz + dz * q.span * 0.4f, 0, 0.8f * q.size);
      at = UfVec{lx + dx * q.span * (u - 0.5f), q.y - 4.f + q.height * 4.f * u * (1.f - u), lz + dz * q.span * (u - 0.5f)};
      face = UfVec{0.f, std::atan2(dx, dz), 0.f};
    } else {
      /* the big one: under and out of sight, then 2 s coming up (a burst), 6 s up (a spout), 2 s going down (rings) */
      /* (the Thor, 1.0: at one place it was never in sight. Now each time it comes up in front of the camera, out at sea,
         where the player looks; while the camera looks away from the sea it waits) */
      if (d.state == 0 && now >= d.nextAt) {
        float sx = q.x, sy = q.y, sz = q.z;
        /* its body's reach: Wailord's model is about 140 long, so 75 from its middle, times its size */
        const int found = PortXD_SeaInView(hero.x, hero.y, hero.z, 110.f, 320.f, 75.f * q.size, &sx, &sy, &sz);
        if (found == 0) {
          d.nextAt = now + 3.0;
          continue;
        }
        d.to = UfVec{sx, sy, sz};
        std::fprintf(stderr, "[scenery] row %u comes up at (%.0f %.0f %.0f)%s\n", static_cast<unsigned>(q.row), sx, sy, sz,
                     found > 0 ? ", in front of the camera" : " (no water map here: its own place)");
      }
      const UfVec w = d.state == 0 && now < d.nextAt ? UfVec{q.x, q.y, q.z} : d.to;
      /* 1.1 (the Thor's video of 12-19: it rose with its whole body out of the water, sat still, then sank straight down):
         as Wailord swims in the main series. It glides forward the whole time; comes up nose first and settles with only
         its back out of the water (the top quarter of its body, from its model's own size); bobs while it blows its spout;
         then tips nose down and dives forward until all of it is under, with rings where its back went under. */
      const bool known = d.bodyHi > d.bodyLo;
      const float body = known ? d.bodyHi - d.bodyLo : q.rise;
      const float up = known ? w.y - (d.bodyLo + 0.75f * body) : w.y - q.height;  // its feet when only its back is out
      const float under = known ? w.y - d.bodyHi - 0.15f * body : up - q.rise;      // all of it under the water
      const float k = static_cast<float>(now - d.stateAt);
      const float fx = std::sin(d.yaw), fz = std::cos(d.yaw), big = 8.f * q.size;
      constexpr float kRise = 3.f, kUp = 6.f, kDive = 3.5f, kSwim = 3.f;  // seconds, seconds, seconds, units a second
      /* the swim is centred on the open water found (its path stays inside the clear water round it) */
      const float off = 0.5f * (kSwim * (kRise + kUp) + kSwim * 1.4f * kDive);
      float y = under, pitch = 0.f, along = 0.f;  // pitch: nose down positive; along: how far it has swum since coming up
      const auto smooth = [](float u) { u = std::clamp(u, 0.f, 1.f); return u * u * (3.f - 2.f * u); };
      if (d.state == 0 && now >= d.nextAt) {
        d.state = 1, d.stateAt = now, d.yaw = static_cast<float>(GrassRandom() % 628) / 100.f, d.spouted = false, d.leapNo = 0;
        Sequence_SetVisibility(d.seq, true);
        PortXD_WorldSplash(w.x - fx * off, w.y, w.z - fz * off, 0, big);  // where it comes up: the start of its swim
      } else if (d.state == 1) {
        const float u = std::min(1.f, k / kRise), e = 1.f - (1.f - u) * (1.f - u) * (1.f - u);  // fast at first, easing in
        y = under + (up - under) * e;
        pitch = -0.3f * (1.f - smooth(u));  // nose up as it breaks the surface, levelling out
        along = kSwim * k;
        if (k >= kRise) d.state = 2, d.stateAt = now;
      } else if (d.state == 2) {
        y = up + 0.9f * std::sin(k * 1.3f) * std::min(1.f, k);  // a slow bob
        pitch = 0.04f * std::sin(k * 1.3f + 0.8f);
        along = kSwim * (kRise + k);
        if (!d.spouted && k >= 1.5f) d.spouted = true, PortXD_WorldSplash(w.x + fx * (28.f * q.size + along - off), w.y + 14.f * q.size, w.z + fz * (28.f * q.size + along - off), 1, 6.f * q.size);  // its blowhole: on top, toward its head
        if (k >= kUp) d.state = 3, d.stateAt = now, PortXD_WorldSplash(w.x + fx * (along - off), w.y, w.z + fz * (along - off), 2, big);
      } else if (d.state == 3) {
        const float u = std::min(1.f, k / kDive), e = u * u;  // slow at first, then down
        y = up + (under - up) * e;
        pitch = 0.45f * smooth(u * 1.6f);  // nose down: its head goes under first, its tail last
        along = kSwim * (kRise + kUp) + kSwim * 1.4f * k;
        if (d.leapNo == 0 && u > 0.6f) d.leapNo = 1, PortXD_WorldSplash(w.x + fx * (along - off), w.y, w.z + fz * (along - off), 2, big * 1.3f);  // its back goes under
        if (k >= kDive) d.state = 0, d.stateAt = now, d.nextAt = now + 45.0 + static_cast<double>(GrassRandom() % 55), Sequence_SetVisibility(d.seq, false);
      }
      at = UfVec{w.x + fx * (along - off), y, w.z + fz * (along - off)}, face = UfVec{pitch, d.yaw, 0.f};
    }
    GSmodelSetPosition(d.model, &at);
    GSmodelSetRotation(d.model, &face);
  }
}
uint32_t sDecoGen = 0;
uint32_t sRoomThreads = 0;  // 1.0: counted up after a battle's reload: the walking and scenery threads start again, any old one stops
int32_t DecoThread() {
  const uint32_t mine = sDecoGen, epoch = sRoomThreads;
  int32_t seen = pokecoloFrameCounter;
  for (;;) {
    GSthreadSwitch();
    if (mine != S.gen || epoch != sRoomThreads) return 1;
    if (pokecoloFrameCounter == seen) continue;
    seen = pokecoloFrameCounter;
    DecoStep();
  }
}

/* ---- 0.5.9.1: walking about (Settings > Pokemon walk about) ----
   Each one wanders round its spot: it picks a place it can walk to in a straight line (no wall, person or other Pokemon in
   the way, as the game's own collision says), walks there at a stroll and stands again. It waits while the player is in its
   way. Its ground height stays its spot's (the spots stand on level ground).
   1.0, as the town's own wandering people (the Thor: "walking around, living life akin to wandering npc's"): it goes on
   strolls of a few legs, each mostly onward from the way it was going, with short stops between, then rests a while and
   looks about; it roams up to 60 from its spot (a place may set its own reach), heading back toward it when far. The way
   must stay on ground at its spot's height all along (the Thor showed them wading into Realgam Tower's fountains, whose rims
   are too low for the waist-high wall test); a place with low_walls also tests for walls just above the ground. Elsewhere a
   fence may still be walked round now and then (HQ Lab's: kept, it reads as the world's own). */
constexpr float kWanderR = 60.f, kWalkSpeed = 0.4f, kWanderMin = 8.f;
bool OnGround(float x, float y, float z) {
  float p[3] = {x, y + 5.f, z};
  UfWalkHit hits[8];
  const int n = GScolsys2WalkGetHeight(p, hits);
  for (int k = 0; k < n && k < 8; k++)
    if (std::fabs(hits[k].height - y) < 1.5f) return true;
  return false;
}
bool PathClear(const UfVec& from, const UfVec& to, bool lowWalls) {
  UfVec a{from.x, from.y + 8.5f, from.z}, b{to.x, to.y + 8.5f, to.z}, hit{};
  if (GScolsys2HitCollision(&a, &b, 4.f, &hit)) return false;
  if (lowWalls) {
    a = UfVec{from.x, from.y + 2.f, from.z}, b = UfVec{to.x, to.y + 2.f, to.z};
    if (GScolsys2HitCollision(&a, &b, 2.5f, &hit)) return false;
  }
  a = UfVec{from.x, from.y + 8.5f, from.z}, b = UfVec{to.x, to.y + 8.5f, to.z};
  if (GScolsys2HitNpcCollision(&a, &b, 4.f, &hit)) return false;
  const float len = std::hypot(to.x - from.x, to.z - from.z);
  const int steps = std::max(1, static_cast<int>(len / 3.f));
  for (int i = 1; i <= steps; i++) {  // every 3 units and the end: ground there, at the spot's height
    const float t = static_cast<float>(i) / static_cast<float>(steps);
    if (!OnGround(from.x + (to.x - from.x) * t, from.y, from.z + (to.z - from.z) * t)) return false;
  }
  return true;
}
/* 1.0: does the way from a to b cross one of the place's keep_out circles or boxes (parts of the model with no walls) */
bool KeptOut(const Over& place, const UfVec& a, const UfVec& b) {
  if (place.keepOut.empty()) return false;
  const float len = std::hypot(b.x - a.x, b.z - a.z);
  const int steps = std::max(1, static_cast<int>(len / 2.f));
  for (int i = 0; i <= steps; i++) {
    const float t = static_cast<float>(i) / static_cast<float>(steps), x = a.x + (b.x - a.x) * t, z = a.z + (b.z - a.z) * t;
    for (const auto& k : place.keepOut)
      if (k.box ? (x >= k.a - kOverSolid && x <= k.c + kOverSolid && z >= k.b - kOverSolid && z <= k.d + kOverSolid)
                : std::hypot(x - k.a, z - k.b) < k.c + kOverSolid)
        return true;
  }
  return false;
}
float Rand01() { return static_cast<float>(GrassRandom() % 1000) / 1000.f; }
void NewTarget(OverSlot& s, size_t self) {
  const Over& place = xd::orreds::Current().overworld[static_cast<size_t>(O.place)];
  const float reach = place.wander > 0.f ? place.wander : kWanderR, least = std::min(kWanderMin, reach * 0.5f);
  const float fromHome = std::hypot(s.at.x - s.home.x, s.at.z - s.home.z);
  for (int tries = 0; tries < 10; tries++) {
    /* the way: onward from where it faces, turning up to 70 degrees either way (a quarter of the time any way at all);
       past two thirds of its reach it heads back toward its spot instead */
    float ang = s.face.y + (Rand01() * 2.f - 1.f) * 1.22f;
    if (GrassRandom() % 4 == 0 || tries >= 6) ang = Rand01() * 6.2831853f;
    if (fromHome > reach * 0.66f) ang = std::atan2(s.home.x - s.at.x, s.home.z - s.at.z) + (Rand01() * 2.f - 1.f) * 0.6f;
    const float len = least + Rand01() * 22.f;
    const UfVec c{s.at.x + len * std::sin(ang), s.home.y, s.at.z + len * std::cos(ang)};
    if (std::hypot(c.x - s.home.x, c.z - s.home.z) > reach) continue;
    bool apart = true;
    for (size_t j = 0; j < O.slots.size(); j++) {
      const OverSlot& o = O.slots[j];
      if (j == self || o.gone || o.seq == nullptr) continue;
      apart = apart && std::hypot(c.x - o.at.x, c.z - o.at.z) > 12.f && std::hypot(c.x - o.target.x, c.z - o.target.z) > 12.f;
    }
    if (apart && !KeptOut(place, s.at, c) && PathClear(s.at, c, place.lowWalls)) {
      s.target = c;
      return;
    }
  }
  s.target = s.at, s.legs = 0;  // nowhere to go just now: it rests a while longer
  std::fprintf(stderr, "[overworld walk] row %u at (%.1f %.1f): no clear way on level ground in 10 tries; it rests\n", static_cast<unsigned>(s.row), s.at.x, s.at.z);
}
/* One game frame of walking. Since the first walk-about build this runs on a thread of the room, once per game frame (as the
   follower's keeper), not from the frame hook at present time: the Thor showed them playing their walk in place and then
   jumping to where they were going, so the model's place is now set where the game updates its models. */
void OverWalk() {
  if (fightIsFight() != 0) O.fought = O.fought || !O.slots.empty();  // the models go with this battle's room reload (see the frame)
  if (!WalkOn() || O.fought || S.loading || O.crySlot >= 0 || fightIsFight() != 0 || windowGetActiveID() != 0 || PortMenu_Active() || GSfloorIsFloorPushed()) return;
  UfVec hero{};
  peopleGetPos(0, 0x64, &hero);
  for (size_t i = 0; i < O.slots.size(); i++) {
    OverSlot& s = O.slots[i];
    if (s.seq == nullptr || s.gone || s.model == nullptr || !s.walker) continue;
    float moved = 0.f;
    if (s.pause > 0) {
      s.pause--;
      s.pace = 0.f;
      /* resting, it looks about now and then */
      if (s.looking) {
        const float d = std::remainder(s.lookTo - s.face.y, 6.28318531f);
        s.face.y += d * 0.06f;
        if (std::fabs(d) < 0.02f) s.looking = false;
      } else if (s.legs == 0 && s.pause > 40 && GrassRandom() % 150 == 0) {
        s.lookTo = s.face.y + (Rand01() * 2.f - 1.f) * 1.6f, s.looking = true;
      }
    } else {
      const float tx = s.target.x - s.at.x, tz = s.target.z - s.at.z, dist = std::hypot(tx, tz);
      if (dist < 0.3f) {
        if (s.walked > 0) {
          UfVec shown{};
          GSmodelGetPosition(s.model, &shown);
          std::fprintf(stderr, "[overworld walk] row %u arrived at (%.1f %.1f) after %d game frames; its model is at (%.1f %.1f)\n", static_cast<unsigned>(s.row), s.at.x,
                       s.at.z, s.walked, shown.x, shown.z);
        }
        s.walked = 0, s.pace = 0.f, s.looking = false;
        /* on a stroll: a short stop (a third to one second) before the next leg; at its end a rest (3 to 9 s), then a new
           stroll of 2 to 5 legs (now and then just one, a short wander) */
        if (s.legs > 0) {
          s.legs--;
          s.pause = 20 + static_cast<int>(GrassRandom() % 40);
        } else {
          s.pause = 180 + static_cast<int>(GrassRandom() % 360);
          s.legs = GrassRandom() % 5 == 0 ? 0 : 1 + static_cast<int>(GrassRandom() % 4);
        }
        NewTarget(s, i);
        if (s.target.x != s.at.x || s.target.z != s.at.z)
          std::fprintf(stderr, "[overworld walk] row %u will walk %.1f units to (%.1f %.1f) after %d game frames\n", static_cast<unsigned>(s.row),
                       std::hypot(s.target.x - s.at.x, s.target.z - s.at.z), s.target.x, s.target.z, s.pause);
      } else {
        /* speeds up over about half a second and slows down over its last few units */
        const float top = std::min(kWalkSpeed, std::max(0.08f, dist * 0.12f));
        s.pace = std::min(top, s.pace + kWalkSpeed / 30.f);
        const float step = std::min(s.pace, dist);
        const UfVec next{s.at.x + tx / dist * step, s.at.y, s.at.z + tz / dist * step};
        if (std::hypot(hero.x - next.x, hero.z - next.z) < kOverSolid + 2.f && std::fabs(hero.y - s.at.y) < 15.f) {
          s.pause = 30, s.pace = 0.f;  // the player is in the way: wait
        } else {
          s.at = next, moved = step;
          const float want = std::atan2(tx, tz);  // facing (sin, cos) of its angle, as the entrances
          s.face.y += std::remainder(want - s.face.y, 6.28318531f) * 0.15f;
          if (++s.walked % 60 == 1) {  // every 60 game frames while it walks: where it is, and where its model is drawn
            UfVec shown{};
            GSmodelGetPosition(s.model, &shown);
            std::fprintf(stderr, "[overworld walk] row %u walking: at (%.1f %.1f), model at (%.1f %.1f), %.2f a frame\n", static_cast<unsigned>(s.row), s.at.x, s.at.z,
                         shown.x, shown.z, step);
          }
        }
      }
    }
    xd::locomotion::Vec3 p{s.at.x, s.at.y, s.at.z}, r{0.f, s.face.y, 0.f}, k{s.k, s.k, s.k};
    s.walker->Step(moved, p, r, k);
    UfVec pp{p.x, p.y, p.z}, rr{r.x, r.y, r.z}, kk{k.x, k.y, k.z};
    GSmodelSetPosition(s.model, &pp);
    GSmodelSetRotation(s.model, &rr);
    GSmodelSetScale(s.model, &kk);
  }
}
/* the room's walking thread: one pass per game frame until the room changes (a thread of the room's group goes with it) */
uint32_t sWalkGen = 0;
int32_t OverWalkThread() {
  const uint32_t mine = sWalkGen, epoch = sRoomThreads;
  std::fprintf(stderr, "[overworld walk] walking thread on for this room (game frame %d)\n", static_cast<int>(pokecoloFrameCounter));
  int32_t seen = pokecoloFrameCounter;
  for (;;) {
    GSthreadSwitch();
    if (mine != S.gen || epoch != sRoomThreads || !WalkOn()) return 1;
    if (pokecoloFrameCounter == seen) continue;
    seen = pokecoloFrameCounter;
    OverWalk();
  }
}

/* 1.0: their shadows where the room names no shadow light. A Pokemon the game loads gets a shadow only from the room's own
   shadow light (modelSequence.cpp); people use a light of their own above them when the room has none, so the Thor showed
   the hero's shadow in Pyrite Town and none under its Chimecho. Each one here gets a light straight above it, as the
   game's people have (people.cpp), cast on the room's ground model for the walk layer it stands on. */
void* sOverLight[3] = {};
void OverShadows() {
  void* floor = floorDataBiosGetCurrentPtr();
  if (floor == nullptr || floorDataBiosGetShadowLightID(floor) != 0) return;  // the room's own light: the game's shadows
  const int32_t num = floorDataBiosGetShadowReciveNum(floor);
  const uint32_t group = static_cast<uint32_t>(GSfloorGetCurrentFloorGroupID());
  static bool told = false;
  for (size_t i = 0; i < O.slots.size() && i < 3; i++) {
    OverSlot& s = O.slots[i];
    if (s.model == nullptr || s.gone || num <= 0) continue;
    if (sOverLight[i] == nullptr) {
      sOverLight[i] = GSlightCreate();
      if (sOverLight[i] == nullptr) continue;
      GSlightSetType(sOverLight[i], 2);
      GSlightSetActive(sOverLight[i], 0);
    }
    UfVec at{}, ground{};
    GSmodelGetPosition(s.model, &at);
    ground = UfVec{at.x, s.at.y + 1.f, at.z};
    uint8_t layer = 0, sub = 0;
    if (GScolsys2WalkGetLayer(&ground, &layer, &sub) == 0) layer = sub = 0;
    if (layer >= num || sub >= num) continue;
    void* surfaces[2] = {GSresGetResource(group, floorDataBiosGetShadowReciveID(floor, layer)), nullptr};
    int32_t count = 1;
    if (sub != layer) surfaces[count++] = GSresGetResource(group, floorDataBiosGetShadowReciveID(floor, sub));
    if (surfaces[0] == nullptr) continue;
    float target[3] = {at.x, 0.f, at.z}, from[3] = {at.x, 2500.f, at.z};
    GSlightSetTarget(sOverLight[i], target);
    GSlightSetPosition(sOverLight[i], from);
    GSmodelSetShadowFlags(s.model, 1);
    GSmodelSetShadowLight(s.model, sOverLight[i]);
    GSmodelSetShadowSurface(s.model, count, surfaces);
    if (!told) told = true, std::fprintf(stderr, "[overworld] the room names no shadow light: the town Pokemon get lights of their own (layer %u)\n", layer);
  }
}

/* each frame in an overworld room. True when its battle was started (the frame stops there). */
bool OverFrame(int32_t room) {
  if (O.place < 0 || !OverOn()) return false;
  if (!O.planned) {
    if (S.settled < S.quiet || GSfloorIsFloorPushed() || windowGetActiveID() != 0) return false;
    OverPlan(room);
  }
  /* models one at a time, never while one of the Unown's or the legendary's threads runs */
  if (!O.loading && !S.loading && !GSfloorIsFloorPushed())
    for (int i = 0; i < static_cast<int>(O.slots.size()); i++) {
      const OverSlot& s = O.slots[static_cast<size_t>(i)];
      if (s.gone && s.seq != nullptr) {  // caught or beaten: it goes
        OverStart(&OverHideThread, i);
        break;
      }
      if (!s.loaded) {
        OverStart(&OverSpawnThread, i);
        break;
      }
    }
  /* 1.0: then the scenery, one at a time, once the town Pokemon are all loaded; its own thread moves it */
  if (!O.loading && !S.loading && !GSfloorIsFloorPushed() && std::all_of(O.slots.begin(), O.slots.end(), [](const OverSlot& s) { return s.loaded; }))
    for (int i = 0; i < static_cast<int>(O.deco.size()); i++)
      if (!O.deco[static_cast<size_t>(i)].loaded) {
        DecoSlot& d = O.deco[static_cast<size_t>(i)];
        if (d.slot >= 0 && d.slot < static_cast<int>(O.slots.size()) && O.slots[static_cast<size_t>(d.slot)].gone) {
          d.gone = true, d.loaded = true;  // 1.0: caught or beaten where it landed: gone this visit (it came back frozen in the air)
          continue;
        }
        OverStart(&DecoSpawnThread, i);
        break;
      }
  if (!O.deco.empty() && (!O.decoThread || sDecoGen != S.gen) && !GSfloorIsFloorPushed()) {
    sDecoGen = S.gen, O.decoThread = true;
    if (GSthreadCreate(1, static_cast<uint32_t>(GSfloorGetCurrentFloorGroupID()), 0x4000, 1, 1, reinterpret_cast<void*>(&DecoThread)) == nullptr)
      std::fprintf(stderr, "[scenery] no game thread could be made: it stays where it was put\n");
  }
  UfVec hero{};
  peopleGetPos(0, 0x64, &hero);
  /* its cry, the player standing still, then the battle (as the legendaries) */
  if (O.crySlot >= 0) {
    peopleSetPos(0, 0x64, &O.cryHero);
    if (std::chrono::steady_clock::now() - O.cryAt < kCryWait || O.loading) return false;
    O.battleSlot = O.crySlot, O.crySlot = -1, O.caught = false;
    S.battleSpot = kOver;
    if (!Start(&BattleThread)) S.battleSpot = -1, O.battleSlot = -1;
    return true;
  }
  /* 0.5.9.1: walking about runs on its own thread of the room, started once the room's Pokemon are planned */
  if (WalkOn() && (!O.walkThread || sWalkGen != S.gen) && !O.slots.empty() && !GSfloorIsFloorPushed()) {  // once a room (again if the room's threads were given up)
    sWalkGen = S.gen, O.walkThread = true;
    if (GSthreadCreate(1, static_cast<uint32_t>(GSfloorGetCurrentFloorGroupID()), 0x4000, 1, 1, reinterpret_cast<void*>(&OverWalkThread)) == nullptr)
      std::fprintf(stderr, "[overworld walk] no game thread could be made: they stand still in this room\n");
  }
  if (!GSfloorIsFloorPushed() && fightIsFight() == 0) OverShadows();
  for (const OverSlot& s : O.slots) {
    if (s.seq == nullptr || s.gone) continue;
    const float dx = hero.x - s.at.x, dz = hero.z - s.at.z, d = std::sqrt(dx * dx + dz * dz);
    if (d < kOverSolid && d > 0.01f && std::fabs(hero.y - s.at.y) < 15.f) {  // solid: back to the edge of its circle
      hero.x = s.at.x + dx / d * kOverSolid;
      hero.z = s.at.z + dz / d * kOverSolid;
      peopleSetPos(0, 0x64, &hero);
    }
  }
  if (O.want >= 0) {
    const int i = O.want;
    O.want = -1;
    if (i < static_cast<int>(O.slots.size()) && !O.slots[static_cast<size_t>(i)].gone) {
      const uint32_t snd = PortXD_CrySoundOf(O.slots[static_cast<size_t>(i)].row);
      if (snd != 0) GSsndPlayNow(snd);
      O.crySlot = i, O.cryAt = std::chrono::steady_clock::now(), O.cryHero = hero;
    }
  }
  return false;
}
/* A next to one of them (the pad filter): the nearest within reach */
bool OverPadA() {
  if (O.place < 0 || O.crySlot >= 0 || S.loading || fightIsFight() != 0 || windowGetActiveID() != 0 || PortMenu_Active()) return false;
  UfVec hero{};
  peopleGetPos(0, 0x64, &hero);
  int best = -1;
  float bestD = kOverTalk * kOverTalk;
  for (int i = 0; i < static_cast<int>(O.slots.size()); i++) {
    const OverSlot& s = O.slots[static_cast<size_t>(i)];
    if (s.seq == nullptr || s.gone || std::fabs(hero.y - s.at.y) > 15.f) continue;
    const float dx = hero.x - s.at.x, dz = hero.z - s.at.z, d = dx * dx + dz * dz;
    if (d <= bestD) best = i, bestD = d;
  }
  if (best < 0) return false;
  O.want = best;
  return true;
}

}  // namespace

/* each frame (boot.c, through the developer menu's frame): show this room's Unown, keep it solid, start its battle */
extern "C" void PortXD_UnownFieldFrame(void) {
  if ((!On() && sHomeLive == 0 && sPreview.row == 0 && S.seq == nullptr && sGrassRooms.empty() && !OverOn() && S.battleSpot < 0 && !S.inBattle) || floordata == nullptr ||
      PortXD_IsXG())
    return;  // nothing before the rooms are loaded (0.5.9.1: a fishing battle's end is still seen to with everything else off)
  const int32_t room = GSfloorGetCurrent();
  const bool fight = fightIsFight() != 0;
  if (fight) {
    if (S.inBattle) S.fightSeen = true, S.afterFight = 0;
    O.fought = O.fought || !O.slots.empty() || !O.deco.empty();
    /* 1.0: any battle loads the room again, and the shown Unown or legendary went with the old one (as the town Pokemon do):
       its pointer is forgotten here, so nothing hides, scales or moves the freed model after the battle (the Thor's Unown O
       crash). A caught or beaten one stays gone (caught, or beatenRoom); one you ran from is loaded again. */
    if (S.seq != nullptr) S.seq = nullptr, S.spot = -1, S.steady = 0;
    return;
  }
  /* 0.5.9.1: after any battle the room is loaded again and the town Pokemon's models went with the old one (their pointers
     then lead into freed memory: walking about wrote to them and the game crashed in the next animation, Thor Dec 10). They
     are loaded again where they stood; the caught or beaten one stays gone. */
  if (O.fought) {
    O.fought = false;
    for (OverSlot& s : O.slots) {
      if (s.deco >= 0) {  // 1.0: a scenery Pokemon's slot: empty again (it comes back up in the air, never as a standing one)
        s.seq = nullptr, s.model = nullptr, s.loaded = true;
        continue;
      }
      if (s.seq == nullptr && s.loaded) continue;
      s.seq = nullptr, s.model = nullptr, s.walker.reset(), s.pace = 0.f, s.walked = 0;
      s.loaded = s.gone;  // the gone one is not loaded again
    }
    for (DecoSlot& d : O.deco)  // 1.0: the scenery too (the caught or beaten one stays gone)
      d.seq = nullptr, d.model = nullptr, d.loaded = d.gone, d.state = 0, d.land = 0, d.landSpot = -1, d.hovering = false, d.nextAt = 0, d.leapNo = -1;
    sRoomThreads++, O.walkThread = false, O.decoThread = false;  // 1.0: their threads start again (an old one left running stops)
    O.loading = false;
    std::fprintf(stderr, "[overworld] after a battle: the room was loaded again, so its Pokemon are loaded again too\n");
  }
  /* our battle's fight is over but its thread has not come back for 3 s: it never will (a whiteout warp ended it). The battle
     is over: its lent field goes back, the borrowed row is disarmed, and nothing waits for it any more. */
  if (S.inBattle && S.fightSeen && ++S.afterFight > 180) {
    std::fprintf(stderr, "[%s] the battle thread never came back: the battle counts as over\n", Tag(S.battleSpot));
    if (sSwapRow != 0) SetRowField(sSwapRow, sSwapOwn), sSwapRow = 0, sFieldSwapped = false;
    PutBgmBack();
    S.inBattle = false, S.fightSeen = false, S.battleSpot = -1, S.won = false, S.afterBattle = false, S.loading = false;
    O.battleSlot = -1, O.caught = false, sFishing = false;
    PortXD_WildDisarm();
  }
  if (sRescale && !S.loading && S.seq != nullptr && room == S.room) sRescale = !Start(&ScaleThread);
  if (sMove && !S.loading && S.seq != nullptr && room == S.room) sMove = !Start(&MoveThread);
  /* back from its battle (the battle thread has finished, so the field is back): caught, or beaten, it goes. A beaten one
     comes back the next time you enter the room; a caught one never does. Ran away: it stays. (Before, this ran while the
     battle thread was still finishing, so the hide never started and the Unown stayed, fightable again.) */
  if (S.afterBattle && !S.loading && S.battleSpot == kOver) {  // an overworld Pokemon: caught (gone for the day) or beaten (gone this visit) goes
    S.afterBattle = false;
    const int i = O.battleSlot;
    if (i >= 0 && i < static_cast<int>(O.slots.size())) {
      OverSlot& s = O.slots[static_cast<size_t>(i)];
      if (O.caught) sOverCaughtToday.push_back(static_cast<uint32_t>(S.room) << 8 | static_cast<uint32_t>(s.spot));
      if (O.caught || S.won) s.gone = true;
      std::fprintf(stderr, "[overworld] after the battle: %s\n", O.caught ? "caught (gone for today)" : S.won ? "beaten (back next visit)" : "still here");
    }
    O.battleSlot = -1, O.caught = false;
    S.battleSpot = -1;
    S.won = false;
  }
  if (S.afterBattle && !S.loading && S.battleSpot == kGrass) {  // a wild grass battle: nothing stands there to hide
    S.afterBattle = false;
    std::fprintf(stderr, "[%s] after the battle: %s\n", sFishing ? "fishing" : "grass", S.won ? "won" : "caught, ran or lost");
    sFishing = false;
    S.battleSpot = -1;
    S.won = false;
    G.have = false, G.walked = 0, G.calm = kGrassCalmSteps;
  }
  if (S.afterBattle && !S.loading) {
    S.afterBattle = false;
    const bool caught = S.battleSpot == kLegend ? sLegend.caught : S.battleSpot >= 0 && S.battleSpot < kSpotCount && ((sCaught >> S.battleSpot) & 1);
    std::fprintf(stderr, "[%s] after the battle: %s\n", S.battleSpot == kLegend ? "legend" : "unown", caught ? "caught" : S.won ? "beaten" : "still here");
    if (S.won && !caught) S.beatenRoom = S.room, S.beatenSpot = S.battleSpot;
    if ((caught || S.won) && S.seq != nullptr) Start(&HideThread), S.spot = -1;
    S.battleSpot = -1;
    S.won = false;
  }
  /* a new room: its memory went with the old one, so the model is only forgotten. Not while our battle runs: its setup changes
     the room for a moment, and the battle (its Pokemon, its field, its RUN) must stay ours */
  if (room != S.room && !S.inBattle) {
    S.quiet = S.room == 0 ? 360 : 60;  // from no room (the title screen, a save loading): the first room
    S.settled = 0;
    if (sPreview.row != 0 && static_cast<uint16_t>(room) != sPreview.room && room != 0) sPreview = Preview{};
    S.room = room, S.steady = 0, S.spot = -1, S.seq = nullptr, S.wantBattle = false, S.cryAt = {};
    G.have = false, G.walked = 0, G.calm = 0;
    O = OverState{};  // its models went with the old room
    O.place = OverOn() ? OverPlaceOf(room) : -1;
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
  if (room != 0) GoToFrame(room);
  if (S.loading || room == 0) return;
  if (GrassStep(room)) return;
  if (OverFrame(room)) return;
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
      sLegendField = sLegend.home >= 0 ? FieldOfLegend(Homes()[sLegend.home].nat) : -1;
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
  /* wild grass: only steps the player walks count (the stick or the pad held), not a scene moving the hero */
  G.moving = status[0].err == PAD_ERR_NONE && (std::abs(static_cast<int>(status[0].stickX)) > 24 || std::abs(static_cast<int>(status[0].stickY)) > 24 ||
                                               (buttons & (PAD_BUTTON_LEFT | PAD_BUTTON_RIGHT | PAD_BUTTON_UP | PAD_BUTTON_DOWN)) != 0);
  const uint16_t pressed = buttons & ~S.prevButtons;
  S.prevButtons = buttons;
  if (Crying() || OverCrying()) {  // the cry is playing and the battle is coming: no menu, no talking, no walking off
    status[0].button = 0;
    status[0].stickX = status[0].stickY = 0;
    return;
  }
  /* an overworld Pokemon in reach, unless the Unown or the legendary of this room is (they answer first) */
  if ((pressed & PAD_BUTTON_A) && floordata != nullptr) {
    bool theirs = false;
    if (S.seq != nullptr && S.spot >= 0) {
      UfVec h{};
      peopleGetPos(0, 0x64, &h);
      theirs = (h.x - S.at.x) * (h.x - S.at.x) + (h.z - S.at.z) * (h.z - S.at.z) <= Talk() * Talk();
    }
    if (!theirs && OverPadA()) {
      status[0].button &= static_cast<uint16_t>(~PAD_BUTTON_A);
      return;
    }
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

/* 0.5.9.1: the companion's fishing hooked a fish (stream_overlay_minigames.cpp, FishTick): its wild battle, as a wild grass
   one (the same menu, RUN and catching), on the spot's own battle field. 1: started; 0: not now (another battle or one of
   our threads is busy: asked again); -1: not here (no room, or Pokemon XG). */
extern "C" int PortXD_FishBattle(uint32_t row, int level, int spot) {
  static const char* const kFields[] = {"Gateon", "Agate", "Phenac", "HQ Lab", "Citadark"};  // the page's spots, in its order
  if (floordata == nullptr || GSfloorGetCurrent() == 0 || PortXD_IsXG() || row == 0) return -1;
  if (S.loading || S.inBattle || S.battleSpot >= 0 || S.afterBattle || fightIsFight() != 0 || O.crySlot >= 0 || GSfloorIsFloorPushed()) return 0;
  if (S.room != GSfloorGetCurrent()) return 0;  // the frame has not seen this room yet
  G.row = row, G.level = static_cast<uint8_t>(std::clamp(level, 2, 100));
  G.place = spot >= 0 && spot < 5 ? std::string("fishing at ") + kFields[spot] : "fishing";
  G.field = spot >= 0 && spot < 5 ? xd::challenges::FieldFor({kFields[spot]}) : -1;  // on the game's own thread, as the grass's
  std::fprintf(stderr, "[fishing] hooked row %u (Lv %u) at spot %d: its battle starts\n", static_cast<unsigned>(row), G.level, spot);
  S.battleSpot = kGrass, sFishing = true;
  if (!Start(&BattleThread)) {
    S.battleSpot = -1, sFishing = false;
    return 0;
  }
  return 1;
}

/* the catch hook: an Unown caught in our battle takes its letter off this save's list */
extern "C" void PortXD_UnownOnCaught(void* pokemon) {
  /* 0.5.9.1: anything caught in one of our own battles (grass, the towns' Pokémon, an Unown, a legendary at its home), and
     the Johto starters that visit the Poké Spots after "Hero of Orre" (the original XD has no wild ones; Gen 1-2 rows are
     their National Dex numbers), is marked as made by XD: DS, so the trade page's legality tag says where it came from
     instead of judging it by XD's own random numbers */
  if (pokemon != nullptr) {
    const uint16_t row = pokemonBiosGetPokemonDataId(pokemon);
    if (S.battleSpot >= 0 || row == 152 || row == 155 || row == 158) PortXD_MarkMade(pokemon, S.battleSpot == kGrass && sFishing ? 3 : 5);
  }
  if (S.battleSpot == kGrass) return;  // a wild grass Pokemon: nothing more of ours to mark
  if (S.battleSpot == kOver) {
    O.caught = true;
    return;
  }
  if (S.battleSpot == kLegend && pokemon != nullptr && pokemonBiosGetPokemonDataId(pokemon) == sLegend.row) {
    sLegend.caught = true;
    ResolveHomes();  // 0.5.9.1: a save's marks first, so this catch adds to them
    if (sLegend.home >= 0) sHomeCaught |= 1u << sLegend.home;
    std::fprintf(stderr, "[legend] row %u caught (home %d)\n", static_cast<unsigned>(sLegend.row), sLegend.home);
    return;
  }
  if (S.battleSpot < 0 || S.battleSpot == kLegend || pokemon == nullptr || pokemonBiosGetPokemonDataId(pokemon) != kUnownRow) return;
  sCaught |= 1u << S.battleSpot;
  std::fprintf(stderr, "[unown] %c caught (%d of %d)\n", kSpots[S.battleSpot].letter, __builtin_popcount(sCaught), kSpotCount);
}

/* the homes (stream_overlay.cpp, each time it reads the rewards): the game's row of each home's species and which are unlocked */
extern "C" int PortXD_LegendHomeCount(void) { return HomeCount(); }
extern "C" int PortXD_LegendHomeNat(int i) { return i >= 0 && i < HomeCount() ? Homes()[i].nat : 0; }
extern "C" int PortXD_LegendHomeRoom(int i) { return i >= 0 && i < HomeCount() ? Homes()[i].room : 0; }
extern "C" void PortXD_LegendHomes(const uint16_t* rows, uint32_t live) {
  if (live != sHomeLive) std::fprintf(stderr, "[legend] unlocked: 0x%X (caught 0x%X)\n", static_cast<unsigned>(live), static_cast<unsigned>(sHomeCaught));
  for (int i = 0; i < HomeCount(); i++) sHomeRow[i] = rows[i];
  sHomeLive = live;
}
extern "C" uint32_t PortXD_LegendHomesCaught(void) { ResolveHomes(); return sHomeCaught; }
extern "C" void PortXD_LegendHomesSetCaught(uint32_t mask) { ResolveHomes(), sHomeCaught = mask, sRespawn = true; }  // the test kit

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
    if (told++ < 6) std::fprintf(stderr, "[%s] battle menu asked 0x%X: yes\n", Tag(S.battleSpot), st);
    return 1;
  }
  return __real_fightFloorGetStatus(floor, dataId, status, arg);
}
/* The fourth button's word: the menu with Items (online_battle.cpp's PortXD_MenuSetAction) says CALL there (text 0x42A0);
   in our battles it runs, so it says RUN (an added text, added_rows.cpp). The decompilation's menu asks this hook for each
   button's text (menuFight.cpp, PortXD_FightMenuLabel). */
extern "C" uint32_t (*PortXD_FightMenuLabel)(uint32_t itemId, uint32_t msgId);
static uint32_t UnownMenuLabel(uint32_t itemId, uint32_t msgId) {
  if (S.inBattle && itemId == 0x136 && msgId == 0x42A0) return (0x7D0u << 20) | 0xBCF0u;
  return msgId;
}
[[maybe_unused]] static const bool kMenuLabelHook = (PortXD_FightMenuLabel = &UnownMenuLabel, true);
extern "C" void* __real_fightOutPokemonCreateFightAction(void* fop, int32_t a, int32_t kind, int32_t c, void* data, int32_t buff);
extern "C" void* __wrap_fightOutPokemonCreateFightAction(void* fop, int32_t a, int32_t kind, int32_t c, void* data, int32_t buff) {
  if (S.inBattle && kind == 0xA) {
    std::fprintf(stderr, "[%s] RUN chosen: running away\n", Tag(S.battleSpot));
    kind = 8;
  }
  return __real_fightOutPokemonCreateFightAction(fop, a, kind, c, data, buff);
}
/* Our battles borrow a Poké Spot row, and those rows carry the whiteout flag: any result that isn't a win (2 or 3) heals
   the party and warps the player to the battle resume floor (fightEncount.cpp, script.cpp scriptEncount and
   fightEncountCheckZenmetu). Running away gives 4 or 5, so RUN sent the player home. A real loss still whites out. */
extern "C" uint8_t __real_fightEncountDataBiosGetZenmetuFlag(void* data);
extern "C" uint8_t __wrap_fightEncountDataBiosGetZenmetuFlag(void* data) {
  const uint32_t r = fightGetFightResultId();
  if (S.inBattle && (r == 4 || r == 5)) return 0;
  return __real_fightEncountDataBiosGetZenmetuFlag(data);
}
#endif
extern "C" int PortXD_UnownOn(void) { return On() ? 1 : 0; }
/* mods_boot.cpp, at start-up: this room got its grass, so walking in it can start wild battles */
extern "C" void PortXD_GrassRoomReady(int room) {
  if (room > 0 && room <= 0xFFFF && std::find(sGrassRooms.begin(), sGrassRooms.end(), static_cast<uint16_t>(room)) == sGrassRooms.end())
    sGrassRooms.push_back(static_cast<uint16_t>(room));
}
/* 0.5.9.1 (routes.cpp, once the mods are loaded): this route's room is made, with the grass of its parts (route_grass) */
extern "C" void PortXD_RouteGrassRoom(const char* route, int room) {
  if (route == nullptr || room <= 0 || room > 0xFFFF) return;
  AllGrass();
  sAllGrass.erase(std::remove_if(sAllGrass.begin(), sAllGrass.end(), [route](const Grass& g) { return g.route == route; }), sAllGrass.end());  // mods loaded again
  int parts = 0;
  for (const Grass& part : xd::orreds::Current().routeGrass) {
    if (part.route != route) continue;
    Grass g = part;
    g.room = static_cast<uint16_t>(room);
    sAllGrass.push_back(std::move(g));
    parts++;
  }
  if (parts > 0) PortXD_GrassRoomReady(room);
  std::fprintf(stderr, "[grass] %s (room 0x%X): %d part(s) of grass with wild Pokemon\n", route, static_cast<unsigned>(room), parts);
}
/* the letter (0 A .. 25 Z, 26 !, 27 ?) a personality value gives */
extern "C" int PortXD_UnownLetterOf(uint32_t rnd) {
  return static_cast<int>((((rnd >> 24) & 3) << 6 | ((rnd >> 16) & 3) << 4 | ((rnd >> 8) & 3) << 2 | (rnd & 3)) % 28);
}
extern "C" void PortXD_UnownSetCaughtMask(uint32_t mask) { sCaught = mask; }
extern "C" int PortXD_UnownSpot(int i, int* room, int* entrance, char* letter) {
  if (i < 0 || i >= kSpotCount) return 0;
  *room = RoomOf(i), *entrance = sPlaced[i].set || FixedOf(i) != nullptr ? 0 : kSpots[i].entrance, *letter = kSpots[i].letter;
  return 1;
}
/* the test kit's buttons: after the warp to letter i's room (or now, already in it), put the player in front of it */
extern "C" void PortXD_UnownGoTo(int i, int newRoom) {
  if (i < 0 || i >= kSpotCount) return;
  sGoTo = i, sGoToGen = S.gen, sGoToNewRoom = newRoom != 0, sGoToAt = std::chrono::steady_clock::now();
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
