/* XD: DS's fishing in the field (0.5.9.1): what the hero does while the companion's fishing runs. XD has no fishing of its
   own (no rod, no fishing motions), so this uses what the game has:
   - each bite shows the game's own "!" over the hero, with its sound (peopleDispMark: the mark a trainer gets on seeing you);
   - the test kit's HERO ANIM plays one of the hero's own animations for a few seconds, to find one that can stand in for
     holding a rod (the fishing pose comes once one is picked).
   Both run on a thread of the room, as the game's own scripts do these things. */
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cmath>
#include <string>
#include <vector>

extern "C" {
struct GSthread;
GSthread* GSthreadCreate(uint8_t affinity, uint32_t group, uint32_t stackSize, uint8_t usesFPU, uint8_t autoStart, void* entry);
void GSthreadSwitch(void);
int32_t GSfloorGetCurrentFloorGroupID(void);
int32_t GSfloorGetCurrent(void);
bool GSfloorIsFloorPushed(void);
extern void* floordata;
uint8_t fightIsFight(void);
void* peopleGet(uint32_t group, uint32_t id);
void* peopleBiosGetModelPtr(void* work);
int32_t peopleSetMotion(uint32_t group, uint32_t id, int32_t motion, int32_t frame, bool loop);
void peopleDispMark(uint32_t group, uint32_t id);
uint32_t GSmodelGetMaxAnimIndex(void* model);
void GSmodelGetAnimIndex(void* model, int32_t* index, int32_t* blendIndex);
void heroMoveInitEvent(void);  // the hero stops answering the controller (and his walking code stops setting his motion)
void heroMoveTermEvent(void);
bool peopleManualAnimation(uint32_t group, uint32_t id);  // the people code stops choosing his motion (standing, walking) itself
bool peopleAutoAnimation(uint32_t group, uint32_t id);
void peopleGetPos(uint32_t group, uint32_t id, float* out);
void peopleBiosGetRot(void* work, float* out);
}

namespace {

constexpr uint32_t kHero = 0x64;
bool sMarkBusy = false;
int32_t sAnim = -1, sAnimBack = -1;
bool sAnimBusy = false;
std::chrono::steady_clock::time_point sAnimUntil{};

bool Field() { return floordata != nullptr && GSfloorGetCurrent() != 0 && fightIsFight() == 0 && !GSfloorIsFloorPushed() && peopleGet(0, kHero) != nullptr; }
bool Thread(void* entry) { return GSthreadCreate(1, static_cast<uint32_t>(GSfloorGetCurrentFloorGroupID()), 0x4000, 1, 1, entry) != nullptr; }

int32_t MarkThread() {
  if (Field()) peopleDispMark(0, kHero);
  sMarkBusy = false;
  return 1;
}

/* the animation, held for 3 s (the hero's own update would put his standing one back), then his standing one again. A new
   number asked meanwhile takes over and starts the 3 s again (the first build said "wait" instead: the game's frames are
   slower than the screen's, so its 180 frames were 6 s). */
int32_t AnimThread() {
  const int32_t room = GSfloorGetCurrent();
  /* as the game's own events do (a door, the Day Care): the hero is held while his motion plays, else his walking code puts
     his standing motion back every frame (the first test build set the motion without it: nothing showed) */
  heroMoveInitEvent();
  /* and the people code's own choice of motion is switched off meanwhile (the second test build held the hero only: the
     people code still put his standing motion back each frame, so nothing showed) */
  peopleManualAnimation(0, kHero);
  int32_t playing = -1, frames = 0;
  while (std::chrono::steady_clock::now() < sAnimUntil && GSfloorGetCurrent() == room && Field()) {
    if (sAnim != playing) playing = sAnim, frames = 0, peopleSetMotion(0, kHero, sAnim, 0, true);
    if (++frames == 20) {  // what the model really plays a moment later (the log: if this isn't the number asked, something put it back)
      void* work = peopleGet(0, kHero);
      void* model = work != nullptr ? peopleBiosGetModelPtr(work) : nullptr;
      int32_t index = -1, blend = -1;
      if (model != nullptr) GSmodelGetAnimIndex(model, &index, &blend);
      std::fprintf(stderr, "[fishing] test kit: hero animation %d asked, the model plays %d\n", playing, index);
    }
    GSthreadSwitch();
  }
  if (Field() && sAnimBack >= 0) peopleSetMotion(0, kHero, sAnimBack, 0, true);
  peopleAutoAnimation(0, kHero);
  if (GSfloorGetCurrent() == room) heroMoveTermEvent();
  sAnimBusy = false;
  return 1;
}

}  // namespace

/* ---- 0.5.9.1: the hero's skeleton, for a fishing pose made in code (none of his own 155 animations looks like fishing) ----
   The test kit's HERO JOINTS puts him in his bind pose (motion 0: arms straight out) for a moment and writes every joint of
   his model to the log: its number (the rooms' depth-first numbering), its parent, and where it is from his feet, in his
   own directions (right, up, forward), so the arms, elbows and hands can be found. */
struct JObj {  // the port's HSD joint, as script_puppet_legs.cpp reads it
  void* class_info;
  uint16_t ref_count, ref_count_individual;
  JObj* next;
  JObj* parent;
  JObj* child;
  uint32_t flags;
  void* u;
  float rotate[4], scale[3], translate[3];
  float mtx[3][4];  // the joint's world matrix (its place: the last column)
};
struct ModelHead {
  uint32_t flags;
  void* next;
  void* set;
  JObj* jobj;
};
bool sJointsBusy = false;
int32_t JointsThread() {
  void* work = peopleGet(0, kHero);
  const int32_t room = GSfloorGetCurrent();
  heroMoveInitEvent();
  peopleManualAnimation(0, kHero);
  int32_t back = -1, blend = -1;
  if (void* m = work != nullptr ? peopleBiosGetModelPtr(work) : nullptr) GSmodelGetAnimIndex(m, &back, &blend);
  peopleSetMotion(0, kHero, 0, 0, true);
  for (int i = 0; i < 20; i++) GSthreadSwitch();  // a few frames for the pose to be drawn (the matrices follow it)
  void* model = Field() && GSfloorGetCurrent() == room && (work = peopleGet(0, kHero)) != nullptr ? peopleBiosGetModelPtr(work) : nullptr;
  if (model != nullptr) {
    float pos[3] = {}, rot[3] = {};
    peopleGetPos(0, kHero, pos);
    peopleBiosGetRot(work, rot);
    const float a = rot[1], fx = std::sin(a), fz = std::cos(a);  // his forward (sin, cos), as the rooms' angles
    std::vector<std::pair<JObj*, int>> stack;
    std::vector<JObj*> order;
    if (JObj* root = reinterpret_cast<ModelHead*>(model)->jobj) stack.push_back({root, -1});
    std::fprintf(stderr, "[hero joints] the hero's model in its bind pose (motion 0), at (%.1f %.1f %.1f) facing %.1f degrees; per joint: number (parent) right up forward, from his feet\n",
                 pos[0], pos[1], pos[2], a * 57.29578f);
    while (!stack.empty() && order.size() < 300) {
      auto [j, parent] = stack.back();
      stack.pop_back();
      const int me = static_cast<int>(order.size());
      order.push_back(j);
      const float dx = j->mtx[0][3] - pos[0], dy = j->mtx[1][3] - pos[1], dz = j->mtx[2][3] - pos[2];
      const float fwd = dx * fx + dz * fz, right = dx * fz - dz * fx;  // right: his forward turned a quarter to the right (as seen from above)
      std::fprintf(stderr, "[hero joints] %d (%d): %.2f %.2f %.2f\n", me, parent, right, dy, fwd);
      /* children before the next sibling: the next sibling goes on the stack first */
      if (j->next != nullptr) stack.push_back({j->next, parent});
      if (j->child != nullptr) stack.push_back({j->child, me});
    }
    std::fprintf(stderr, "[hero joints] %zu joints\n", order.size());
  }
  if (Field() && back >= 0) peopleSetMotion(0, kHero, back, 0, true);
  peopleAutoAnimation(0, kHero);
  if (GSfloorGetCurrent() == room) heroMoveTermEvent();
  sJointsBusy = false;
  return 1;
}
extern "C" const char* PortXD_HeroJoints(void) {
  if (!Field()) return "Stand in the field first.";
  if (sJointsBusy || sAnimBusy) return "Wait a moment and try again.";
  sJointsBusy = Thread(reinterpret_cast<void*>(&JointsThread));
  return sJointsBusy ? "Your character's skeleton is in the report now (he holds his arms out for a moment)." : "No game thread could be made.";
}

/* a bite: the "!" over the hero (stream_overlay_minigames.cpp, from the companion's fishing) */
extern "C" void PortXD_FishMark(void) {
  if (sMarkBusy || !Field()) return;
  sMarkBusy = Thread(reinterpret_cast<void*>(&MarkThread));
  std::fprintf(stderr, "[fishing] a bite: the hero's \"!\"%s\n", sMarkBusy ? "" : " (no game thread could be made)");
}

/* the test kit's HERO ANIM: "heroanim <n>" */
extern "C" const char* PortXD_HeroAnimTest(int n) {
  static std::string msg;
  void* work = peopleGet(0, kHero);
  void* model = work != nullptr ? peopleBiosGetModelPtr(work) : nullptr;
  if (!Field() || model == nullptr) return msg = "Stand in the field first.", msg.c_str();
  const uint32_t count = GSmodelGetMaxAnimIndex(model);
  if (n < 0 || static_cast<uint32_t>(n) >= count) return msg = "Your character has animations 0 to " + std::to_string(count == 0 ? 0 : count - 1) + ".", msg.c_str();
  sAnimUntil = std::chrono::steady_clock::now() + std::chrono::seconds(3);
  if (sAnimBusy) {
    sAnim = n;  // the running one takes it over
    std::fprintf(stderr, "[fishing] test kit: hero animation %d of %u\n", n, count);
    return msg = "Animation " + std::to_string(n) + " (of 0 to " + std::to_string(count - 1) + ") for 3 seconds. Note what it looks like.", msg.c_str();
  }
  int32_t now = -1, blend = -1;
  GSmodelGetAnimIndex(model, &now, &blend);
  sAnim = n, sAnimBack = now;
  sAnimBusy = Thread(reinterpret_cast<void*>(&AnimThread));
  std::fprintf(stderr, "[fishing] test kit: hero animation %d of %u (he was on %d)%s\n", n, count, now, sAnimBusy ? "" : ": no game thread could be made");
  msg = sAnimBusy ? "Animation " + std::to_string(n) + " (of 0 to " + std::to_string(count - 1) + ") for 3 seconds (you can't move meanwhile). Note what it looks like." : "No game thread could be made.";
  return msg.c_str();
}
