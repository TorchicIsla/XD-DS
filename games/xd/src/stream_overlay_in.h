/* The companion feed (stream_overlay.cpp and its parts, 0.6.0): what its files share. The game's declarations the
   feed uses, and the feed's own shared helpers and state (namespace xd::stream::in). Split out of stream_overlay.cpp
   without changes to how anything works. */
#pragma once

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
int32_t PortXD_GiftPokemonMade(int32_t species, int32_t level, int32_t kind);  // day_care.cpp: marked as made by the companion (0.5.9)
int32_t PortXD_MadeKind(uint32_t pid);  // day_care.cpp: 0, or how the companion made it (0.5.9)
int PortXD_FishBattle(uint32_t row, int level, int spot);  // unown_field.cpp: a hooked fish's wild battle (0.5.9.1)
void PortXD_FishMark(void);                  // fishing_field.cpp: a bite's "!" over the hero (0.5.9.1)
void PortXD_FishFx(const char* what);       // fishing_field.cpp: cast, bite, hook, stop: the pose and the rod (0.5.9.1)
int PortXD_FishWater(void);                  // fishing_field.cpp: is the hero facing water (1), not (0), not known (-1) (0.5.9.1)
const char* PortXD_HeroAnimTest(int n);     // fishing_field.cpp: the test kit's HERO ANIM (0.5.9.1)
const char* PortXD_HeroJoints(void);        // fishing_field.cpp: the test kit's HERO JOINTS (0.5.9.1)
int PortXD_MythicalEventFlags(void);  // day_care.cpp: Mew and Deoxys get their event flag (0.5.9)
int32_t PortXD_GiftPokemonDressed(int32_t species, int32_t level, int32_t friendship, int32_t item, int32_t move);  // day_care.cpp: with friendship, an item, a move (0.5.9)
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
void PortXD_UnownGoTo(int i, int newRoom);
int PortXD_FishWaterNudge(float dy, int clear, int* room, float* y);  // 1.0: the kit's FISHING WATER
void PortXD_FishWaterSet(int room, float y);
int PortXD_FishWaterAt(int i, int* room, float* y);
int PortXD_FishWaterHere(float* y);  // 1.0: the kit's Unown buttons put the player in front of the letter
int PortXD_UnownPlaceHere(int i, int* room, float* x, float* y, float* z, float* face);
int PortXD_UnownNudge(int i, float dy, float ahead, float turn, float* y);
int PortXD_LegendNudge(float dy, float ahead, float turn, int* row, int* room, float* x, float* y, float* z, float* face);
void PortXD_UnownSetPlaced(int i, int room, float x, float y, float z, float face);
int PortXD_UnownPlaced(int i, int* room, float* x, float* y, float* z, float* face);
int PortXD_UnownIsCaught(int i);
int PortXD_LegendPreviewHere(int row, int* room, float* x, float* y, float* z, float* face);
void* floorDataBiosGetPtr(uint32_t key);
int32_t floorDataBiosGetPosListData(uint32_t idx, float* pos, float* angle);
bool PortXD_DevKitAction(const char* action);uint32_t PortXD_RouteFloor(void);void PortXD_RouteWhere(char* out,size_t size);const char* PortXD_RouteWhy(void); // routes.cpp (0.5.9.1)
void PortXD_ShinyCompanion(int noLock, int divisor); // shiny_odds.cpp (0.5.9)
int PortXD_OrreHard(void);                            // orre_ds_battle.cpp (0.5.9): Challenge mode
int PortXD_OrreHardOpen(void);
int PortXD_OrreHardSet(int want);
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
namespace in {
namespace fs = std::filesystem;
namespace es = engine::settings;

/* SHARED: declarations of what the parts use from each other */
struct SlotGame {
  const char* name;
  int spots[3][8]; // Rock, Oasis, Cave; 0 ends a list
};struct ClaimDef {
  const char* ach;  // the page's achievement id
  const char* item; // the item's English name, compared letters and digits only (a Pokemon's name for a Pokemon reward)
  int count;
  int nat = 0;      // 0.5.8: a Pokemon reward (Pokedex number; -1: the player's pick of the Johto starters)
  int level = 0;
  bool shiny = false;
  int fossil = -1;  // 0.5.9: one of ORRE DS's fossils (xd_fossils.h), not a Bag item
};struct ItemFound {
  u16 id = 0;
  std::string name; // as the game writes it
};struct RewardWorld {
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
};struct IconState {
  int state = 0; // 0 not tried, 1 open, 2 no archive, 3 done
  std::vector<uint8_t> bytes;
  FsysArchive fsys{};
  u16 next = 1;
  int made = 0, have = 0, failed = 0;
  std::string note;
};constexpr int R_ = 1000;constexpr int kHomeIdCount = 14;extern fs::path sFolder;std::string JNum(int v);std::string Utf8Of(const uint16_t* chars);extern int sKitRumor;extern bool sSlotNow, sRewardsNow;extern const ClaimDef kClaims[];extern const int kClaimCount;extern RewardWorld sWorld;extern IconState sIcons;extern uint8_t sKitGift;extern const char* const kHomeIds[];extern const char* const kHomeNames[];extern const char* const kHomePlaces[];int HomeListIndexOf(int slot);int HomeSlotOf(int listIndex);extern std::string sQuietWhy;extern uint8_t sGiftsGot;extern std::set<std::string> sClaimed;extern const SlotGame kSlotGames[5];void SpeciesInfo(uint16_t row, int& national, std::string& name);void KitTick(int tick, bool quiet);void RoomMapTick(int tick, bool quiet);bool WriteWhole(const fs::path& file, const std::string& text);void XdGives(const RewardWorld& w, std::set<u16>& rows, std::vector<u16>& starters);const ItemFound* FindItem(const char* english);void DayCareTick(int tick, bool quiet);void FishTick(int tick, bool quiet);void WildTick(int tick);void StepPalTick(int tick, bool quiet);void ContestTick(int tick, bool quiet);int LocalDay();
struct SpotRowView {
  u8 minLevel, maxLevel;
  u16 id;
  u32 prob, rate;
};
static_assert(sizeof(SpotRowView) == 12, "EsaEntry");void SlotTick(int tick);void RewardsTick(int tick, bool quiet);void ActTick(int tick, bool quiet);void SpotsTick(int tick);
struct TravelPlace {
  u32 floor = 0, flag = 0, key = 0;
};
extern std::vector<TravelPlace> sTravel;
bool GateonVisited();
void FeedStamps();  // feeds.js (stream_overlay.cpp); also from the contest page (0.5.9.1)
void TravelRemember(const std::vector<TravelPlace>& places);
}  // namespace in
using namespace in;
}  // namespace xd::stream
