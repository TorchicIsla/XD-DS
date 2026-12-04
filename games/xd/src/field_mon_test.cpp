/* Field Pokemon test (0.5.x, the test kit's "Unown in the room"): can a Pokemon's battle (PKX) model stand in a field room?
   The answer decides the overworld Unown plan. It loads the model the way the companion's model pictures do
   (Sequence_LoadPokemon, from the player's disc), shows it in the room's scene and puts it a little in front of the player.
   Nothing is saved; leaving the room forgets it (the room's memory goes with the room). Runs in a game thread (the developer
   menu's), never in a battle. Everything it finds goes to the log as "[field mon]". */
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>

extern "C" {
struct FmVec {
  float x, y, z;
};
void* Sequence_LoadPokemon(uint16_t id, uint32_t variant, bool rare);
void* Sequence_GetGSmodel(void* seq);
void Sequence_SetVisibility(void* seq, bool visible);
void Sequence_DoAnimation(void* seq, int index);
void Sequence_Free(void* seq);
void GSmodelSetPosition(void* model, FmVec* position);
void GSmodelSetScale(void* model, FmVec* scale);
void GSmodelSetRotation(void* model, FmVec* rotation);
void GSmodelSetBoundCheck(void* model, uint8_t enable);
void GSmodelSetRenderCamera(void* model, void* camera);
uintptr_t pokemonGetStatus(void* pokemon, uint16_t id, uint16_t kind, uint16_t index);
void peopleGetPos(uint32_t groupID, uint32_t peopleID, FmVec* out);
uint32_t peopleGetHumanID(int32_t groupID, int32_t peopleID);
void* peopleSearchID(void* id);
void peopleBiosGetRot(void* work, FmVec* out);
int32_t GSfloorGetCurrent(void);
extern void* floordata;
bool PortXD_HeapModelStats(int heap, int32_t* total, int32_t* largest, int32_t* freeBlocks, int32_t* usedBlocks);
}

namespace {
/* up to three at once (0.5.9, overworld research): the first in front of the player, the next to its left and right */
constexpr int kSlots = 3;
void* sSeq[kSlots] = {};
int sRow[kSlots] = {};
int32_t sFloor = 0;
int sAnim = 0;

/* the game's own memory (heap_model.cpp), before and after a model loads, for "how many fit in a room" */
std::string MemoryNow() {
  std::string out;
  for (int h = 0; h < 8; h++) {
    int32_t total = 0, largest = 0, freeBlocks = 0, used = 0;
    if (!PortXD_HeapModelStats(h, &total, &largest, &freeBlocks, &used)) continue;
    char b[96];
    std::snprintf(b, sizeof b, "%sheap %d: %d KB free (largest %d KB)", out.empty() ? "" : ", ", h, total / 1024, largest / 1024);
    out += b;
  }
  return out.empty() ? std::string("heap figures not kept in this build") : out;
}

void Forget(int i, bool free) {
  if (sSeq[i] != nullptr && free) {
    Sequence_SetVisibility(sSeq[i], false);
    Sequence_Free(sSeq[i]);
  }
  sSeq[i] = nullptr, sRow[i] = 0;
}

const char* Show(int slot, int row, int variant, int scaleTenths) {
  static std::string msg;
  const std::string before = MemoryNow();
  const auto t0 = std::chrono::steady_clock::now();
  const uint16_t model = static_cast<uint16_t>(static_cast<uint32_t>(pokemonGetStatus(nullptr, static_cast<uint16_t>(row), 0x66, 0)));
  void* seq = model != 0 ? Sequence_LoadPokemon(model, static_cast<uint32_t>(variant), false) : nullptr;
  void* m = seq != nullptr ? Sequence_GetGSmodel(seq) : nullptr;
  const long ms = static_cast<long>(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0).count());
  std::fprintf(stderr, "[field mon] slot %d row %d model %u variant %d: %s in %ld ms\n", slot, row, model, variant, m != nullptr ? "loaded" : "did not load", ms);
  std::fprintf(stderr, "[field mon] memory before: %s\n[field mon] memory after:  %s\n", before.c_str(), MemoryNow().c_str());
  if (m == nullptr) {
    if (seq != nullptr) Sequence_Free(seq);
    return (msg = "field mon: the model did not load (row " + std::to_string(row) + ")").c_str();
  }
  FmVec pos{0.f, 0.f, 0.f}, rot{0.f, 0.f, 0.f};
  peopleGetPos(0, 0x64, &pos);  // the player
  void* hero = peopleSearchID(reinterpret_cast<void*>(static_cast<uintptr_t>(peopleGetHumanID(0, 0x64))));
  if (hero != nullptr) peopleBiosGetRot(hero, &rot);
  /* slot 0 straight ahead, slot 1 ahead and to the left, slot 2 ahead and to the right, all facing the player */
  const float side[kSlots] = {0.f, 0.6f, -0.6f};
  const float d = slot == 0 ? 3.f : 5.f, a = rot.y + side[slot];
  FmVec at{pos.x + d * std::sin(a), pos.y, pos.z + d * std::cos(a)};
  FmVec face{0.f, a + 3.14159265f, 0.f};
  const float s = (scaleTenths > 0 ? scaleTenths : 10) / 10.f;
  FmVec scale{s, s, s};
  GSmodelSetRenderCamera(m, nullptr);
  GSmodelSetBoundCheck(m, 0);
  GSmodelSetPosition(m, &at);
  GSmodelSetRotation(m, &face);
  GSmodelSetScale(m, &scale);
  Sequence_SetVisibility(seq, true);
  Sequence_DoAnimation(seq, sAnim);
  sSeq[slot] = seq, sRow[slot] = row;
  sFloor = GSfloorGetCurrent();
  std::fprintf(stderr, "[field mon] slot %d shown at %.2f %.2f %.2f (player %.2f %.2f %.2f, turned %.3f), scale %.1f, room 0x%X, animation %d\n", slot,
               at.x, at.y, at.z, pos.x, pos.y, pos.z, a, s, static_cast<unsigned>(sFloor), sAnim);
  return (msg = "field mon: shown (slot " + std::to_string(slot + 1) + ", row " + std::to_string(row) + ")").c_str();
}
}

/* "row variant scale_tenths" from the developer menu: everything shown goes, then this one stands in front; row 0 only
   removes. Returns what happened, for the status line. */
extern "C" const char* PortXD_FieldMonTest(int row, int variant, int scaleTenths) {
  static std::string msg;
  const bool here = GSfloorGetCurrent() == sFloor;
  int n = 0;
  for (int i = 0; i < kSlots; i++) n += sSeq[i] != nullptr, Forget(i, here);
  if (n) std::fprintf(stderr, "[field mon] removed %d; memory now: %s\n", n, MemoryNow().c_str());
  sAnim = 0;
  if (row <= 0) return (msg = "field mon: removed").c_str();
  return Show(0, row, variant, scaleTenths);
}

/* the test kit's "Add another" (0.5.9): one more beside the ones shown, up to three */
extern "C" const char* PortXD_FieldMonAdd(int row, int scaleTenths) {
  static std::string msg;
  if (GSfloorGetCurrent() != sFloor)
    for (int i = 0; i < kSlots; i++) Forget(i, false);
  for (int i = 0; i < kSlots; i++)
    if (sSeq[i] == nullptr) return Show(i, row, 0, scaleTenths);
  return (msg = "field mon: three are shown already").c_str();
}

/* the test kit's animation step (0.5.9): every shown Pokemon plays animation n, to find which ones a field Pokemon can use */
extern "C" const char* PortXD_FieldMonAnim(int n) {
  static std::string msg;
  sAnim = n < 0 ? 0 : n;
  int shown = 0;
  for (int i = 0; i < kSlots; i++)
    if (sSeq[i] != nullptr && GSfloorGetCurrent() == sFloor) Sequence_DoAnimation(sSeq[i], sAnim), shown++;
  std::fprintf(stderr, "[field mon] animation %d on %d Pokemon (rows %d %d %d)\n", sAnim, shown, sRow[0], sRow[1], sRow[2]);
  return (msg = "field mon: animation " + std::to_string(sAnim) + " on " + std::to_string(shown)).c_str();
}

/* each frame: a new room took the room's memory with it, so the models are only forgotten, never freed */
extern "C" void PortXD_FieldMonFrame(void) {
  /* nothing shown: nothing to forget. This also runs from the first frame, before the rooms are loaded, when asking for the
     room reads memory that isn't there yet (build 16 crashed at start) */
  bool any = false;
  for (int i = 0; i < kSlots; i++) any |= sSeq[i] != nullptr;
  if (!any || floordata == nullptr || GSfloorGetCurrent() == sFloor) return;
  for (int i = 0; i < kSlots; i++) Forget(i, false);
  std::fprintf(stderr, "[field mon] the room changed: forgotten\n");
}
