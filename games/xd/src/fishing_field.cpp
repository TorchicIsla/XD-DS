/* XD: DS's fishing in the field (0.5.9.1): what the hero does while the companion's fishing runs. XD has no fishing of its
   own (no rod, no fishing motions), so this uses what the game has:
   - each bite shows the game's own "!" over the hero, with its sound (peopleDispMark: the mark a trainer gets on seeing you);
   - the test kit's HERO ANIM plays one of the hero's own animations for a few seconds, to find one that can stand in for
     holding a rod (the fishing pose comes once one is picked).
   - while the line is out, the hero holds a rod: his right arm is posed in code after the game's animation each frame (none
     of his 155 animations looks like fishing), and the rod, its line and the float are drawn over the picture (our own
     drawing, as the shiny sparkles of field_pokemon.cpp), with a sway while waiting, a dip on each bite and a pull on the hook.
   They run on threads of the room, as the game's own scripts do these things. */
#include "xd_locomotion.h"

#include <imgui.h>
#include <port_imgui.h>

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cmath>
#include <string>
#include <mutex>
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
void* GSgfxMatrixGetPtr(int which);
void* GScameraGetActiveCamera(void);
void GScameraGetPerspective(void* camera, float* fov, float* aspect, float* nearZ, float* farZ);
void PortVideo_SetFrameDrawer(void (*draw)());
void PortMenu_PictureRect(float* x, float* y, float* scale);
struct FishWalkHit {
  float height;
  uint16_t attrHi, attrLo;
  uint8_t layer, subLayer;
};
int32_t GScolsys2WalkGetHeight(float* pos, FishWalkHit* hits);  // the ground under a point (up to 8 floors)
bool GScolsys2HitCollision(float* start, float* end, float radius, float* hitOut);
}

namespace {

constexpr uint32_t kHero = 0x64;  // the hero's usual person; the one walking is asked of the game each time (below)
bool sMarkBusy = false;
int32_t sAnim = -1, sAnimBack = -1;
bool sAnimBusy = false;
std::chrono::steady_clock::time_point sAnimUntil{};

}  // namespace
extern "C" {
int32_t heroMoveGetLeader(void);
void heroMoveGetResID(uint32_t* group, uint32_t* id, int32_t member);
}
namespace {
/* 0.5.9.1: the person the player walks as, asked of the game (as the follower does): the Thor's report of 12-12 showed
   person 0x64 standing at 0 0 0 facing straight ahead in Gateon Port while the hero walked the pier, so the water check
   looked from the wrong place the wrong way (and the pose may have held the wrong model) */
uint32_t HeroG() {
  uint32_t g = 0, id = 0;
  heroMoveGetResID(&g, &id, heroMoveGetLeader());
  return id != 0 ? g : 0u;
}
uint32_t HeroI() {
  uint32_t g = 0, id = 0;
  heroMoveGetResID(&g, &id, heroMoveGetLeader());
  return id != 0 ? id : kHero;
}
bool Field() { return floordata != nullptr && GSfloorGetCurrent() != 0 && fightIsFight() == 0 && !GSfloorIsFloorPushed() && peopleGet(HeroG(), HeroI()) != nullptr; }
bool Thread(void* entry) { return GSthreadCreate(1, static_cast<uint32_t>(GSfloorGetCurrentFloorGroupID()), 0x4000, 1, 1, entry) != nullptr; }

int32_t MarkThread() {
  if (Field()) peopleDispMark(HeroG(), HeroI());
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
  peopleManualAnimation(HeroG(), HeroI());
  int32_t playing = -1, frames = 0;
  while (std::chrono::steady_clock::now() < sAnimUntil && GSfloorGetCurrent() == room && Field()) {
    if (sAnim != playing) playing = sAnim, frames = 0, peopleSetMotion(HeroG(), HeroI(), sAnim, 0, true);
    if (++frames == 20) {  // what the model really plays a moment later (the log: if this isn't the number asked, something put it back)
      void* work = peopleGet(HeroG(), HeroI());
      void* model = work != nullptr ? peopleBiosGetModelPtr(work) : nullptr;
      int32_t index = -1, blend = -1;
      if (model != nullptr) GSmodelGetAnimIndex(model, &index, &blend);
      std::fprintf(stderr, "[fishing] test kit: hero animation %d asked, the model plays %d\n", playing, index);
    }
    GSthreadSwitch();
  }
  if (Field() && sAnimBack >= 0) peopleSetMotion(HeroG(), HeroI(), sAnimBack, 0, true);
  peopleAutoAnimation(HeroG(), HeroI());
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
  void* work = peopleGet(HeroG(), HeroI());
  const int32_t room = GSfloorGetCurrent();
  heroMoveInitEvent();
  peopleManualAnimation(HeroG(), HeroI());
  int32_t back = -1, blend = -1;
  if (void* m = work != nullptr ? peopleBiosGetModelPtr(work) : nullptr) GSmodelGetAnimIndex(m, &back, &blend);
  peopleSetMotion(HeroG(), HeroI(), 0, 0, true);
  for (int i = 0; i < 20; i++) GSthreadSwitch();  // a few frames for the pose to be drawn (the matrices follow it)
  void* model = Field() && GSfloorGetCurrent() == room && (work = peopleGet(HeroG(), HeroI())) != nullptr ? peopleBiosGetModelPtr(work) : nullptr;
  if (model != nullptr) {
    float pos[3] = {}, rot[3] = {};
    peopleGetPos(HeroG(), HeroI(), pos);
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
  if (Field() && back >= 0) peopleSetMotion(HeroG(), HeroI(), back, 0, true);
  peopleAutoAnimation(HeroG(), HeroI());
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

extern "C" void PortXD_FishMark(void);

/* ---- 0.5.9.1: the fishing pose ----
   The hero's skeleton (the report's HERO JOINTS, Dec 10): 56 joints in the rooms' depth-first order; his right arm is 37 and 38
   (shoulder), 39 (elbow), 41 (hand); his model's own frame has x to his left, y up, z forward. While the pose is on, the
   after-animation hook (script_puppet_legs.cpp, SetExtraHook) turns 38 and 39 so the upper arm and the forearm point where
   the pose wants them, whatever his standing animation does; nothing else of his moves. A model with another skeleton (a
   mod's) gets no pose and no rod. */
namespace pose {
struct M3 { float m[3][3]; };
struct V3 { float x, y, z; };
M3 Mul(const M3& a, const M3& b) {
  M3 r{};
  for (int i = 0; i < 3; i++)
    for (int j = 0; j < 3; j++) r.m[i][j] = a.m[i][0] * b.m[0][j] + a.m[i][1] * b.m[1][j] + a.m[i][2] * b.m[2][j];
  return r;
}
M3 T(const M3& a) {
  M3 r{};
  for (int i = 0; i < 3; i++)
    for (int j = 0; j < 3; j++) r.m[i][j] = a.m[j][i];
  return r;
}
M3 Ident() { return M3{{{1, 0, 0}, {0, 1, 0}, {0, 0, 1}}}; }
V3 Apply(const M3& a, V3 v) { return {a.m[0][0] * v.x + a.m[0][1] * v.y + a.m[0][2] * v.z, a.m[1][0] * v.x + a.m[1][1] * v.y + a.m[1][2] * v.z, a.m[2][0] * v.x + a.m[2][1] * v.y + a.m[2][2] * v.z}; }
V3 Norm(V3 v) { const float l = std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z); return l > 1e-6f ? V3{v.x / l, v.y / l, v.z / l} : V3{0, 0, 1}; }
V3 Cross(V3 a, V3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
float Dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
/* the joints' euler order and quaternions, as script_puppet_legs.cpp (the port's HSD joints) */
M3 FromEuler(float x, float y, float z) {
  const float sx = std::sin(x), cx = std::cos(x), sy = std::sin(y), cy = std::cos(y), sz = std::sin(z), cz = std::cos(z);
  return M3{{{cy * cz, cz * sx * sy - cx * sz, cz * cx * sy + sx * sz}, {cy * sz, sz * sx * sy + cx * cz, sz * cx * sy - sx * cz}, {-sy, sx * cy, cx * cy}}};
}
void ToEuler(const M3& r, float* x, float* y, float* z) {
  const float s = std::fmax(-1.0f, std::fmin(1.0f, -r.m[2][0]));
  *y = std::asin(s);
  if (std::fabs(s) < 0.9999f) *x = std::atan2(r.m[2][1], r.m[2][2]), *z = std::atan2(r.m[1][0], r.m[0][0]);
  else *x = std::atan2(-r.m[1][2], r.m[1][1]), *z = 0.0f;
}
M3 FromQuat(const float* q) {
  const float x = q[0], y = q[1], z = q[2], w = q[3];
  return M3{{{1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w)},
             {2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w)},
             {2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)}}};
}
void ToQuat(const M3& r, float* q) {
  const float tr = r.m[0][0] + r.m[1][1] + r.m[2][2];
  if (tr > 0) {
    const float s = std::sqrt(tr + 1.0f) * 2;
    q[3] = 0.25f * s, q[0] = (r.m[2][1] - r.m[1][2]) / s, q[1] = (r.m[0][2] - r.m[2][0]) / s, q[2] = (r.m[1][0] - r.m[0][1]) / s;
  } else if (r.m[0][0] > r.m[1][1] && r.m[0][0] > r.m[2][2]) {
    const float s = std::sqrt(1.0f + r.m[0][0] - r.m[1][1] - r.m[2][2]) * 2;
    q[3] = (r.m[2][1] - r.m[1][2]) / s, q[0] = 0.25f * s, q[1] = (r.m[0][1] + r.m[1][0]) / s, q[2] = (r.m[0][2] + r.m[2][0]) / s;
  } else if (r.m[1][1] > r.m[2][2]) {
    const float s = std::sqrt(1.0f + r.m[1][1] - r.m[0][0] - r.m[2][2]) * 2;
    q[3] = (r.m[0][2] - r.m[2][0]) / s, q[0] = (r.m[0][1] + r.m[1][0]) / s, q[1] = 0.25f * s, q[2] = (r.m[1][2] + r.m[2][1]) / s;
  } else {
    const float s = std::sqrt(1.0f + r.m[2][2] - r.m[0][0] - r.m[1][1]) * 2;
    q[3] = (r.m[1][0] - r.m[0][1]) / s, q[0] = (r.m[0][2] + r.m[2][0]) / s, q[1] = (r.m[1][2] + r.m[2][1]) / s, q[2] = 0.25f * s;
  }
}
constexpr uint32_t kMtxDirty = 1u << 6, kInstance = 1u << 12, kQuat = 1u << 17, kUserMtx = 1u << 23, kIndepParent = 1u << 24;
M3 Local(const JObj* j) { return (j->flags & kQuat) ? FromQuat(j->rotate) : FromEuler(j->rotate[0], j->rotate[1], j->rotate[2]); }
void SetLocal(JObj* j, const M3& r) {
  if (j->flags & kQuat) ToQuat(r, j->rotate);
  else ToEuler(r, &j->rotate[0], &j->rotate[1], &j->rotate[2]);
}
void MarkDirty(JObj* j) {
  if (!(j->flags & kUserMtx) && (j->flags & kMtxDirty)) return;
  j->flags |= kMtxDirty;
  if (j->flags & kInstance) return;
  for (JObj* c = j->child; c != nullptr; c = c->next)
    if (!(c->flags & kIndepParent)) MarkDirty(c);
}
/* the rotation that turns direction a onto direction b (both unit) */
M3 Between(V3 a, V3 b) {
  const V3 v{a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
  const float c = a.x * b.x + a.y * b.y + a.z * b.z;
  if (c < -0.9999f) return M3{{{-1, 0, 0}, {0, 1, 0}, {0, 0, -1}}};  // straight back: half a turn about up
  const float k = 1.f / (1.f + c);
  return M3{{{v.x * v.x * k + c, v.x * v.y * k - v.z, v.x * v.z * k + v.y},
             {v.y * v.x * k + v.z, v.y * v.y * k + c, v.y * v.z * k - v.x},
             {v.z * v.x * k - v.y, v.z * v.y * k + v.x, v.z * v.z * k + c}}};
}
V3 PitchUp(V3 v, float a) {  // turn a direction up (a > 0) about his left-right axis (the model's x)
  const float c = std::cos(a), s = std::sin(a);
  return {v.x, v.y * c + v.z * s, -v.y * s + v.z * c};
}

constexpr int kJoints = 56, kChest = 18, kShoulderA = 37, kShoulder = 38, kElbow = 39, kHand = 41;
struct State {
  bool on = false;        // the pose is on (cast .. a moment after the hook)
  int phase = 0;          // 0 waiting, 1 a bite, 2 hooked (the pull)
  double phaseAt = 0, startedAt = 0, lastFx = 0;
  void* model = nullptr;  // the hero's model the joints below belong to
  JObj* j[kJoints] = {};
  bool ok = false;        // his skeleton is the one the pose knows
};
State S;
std::mutex sDrawLock;
struct Draw {
  bool on = false;
  float hand[3] = {}, tip[3] = {}, fl[3] = {};  // world: the rod's end in his hand, its tip, the float
  float sag = 0, splash = 0;
  float body[3] = {};  // his feet: the rod's faces behind his body are left out (the picture is drawn over the game's)
  double until = 0;  // drawn only until a little after the game last placed it: when the battle's wipe starts, the pose's
                     // thread stops with its room and the rod goes at once (the Thor: it stayed through the transition)
} sDraw;
int sDrawSeen = 0;  // the first draws of each cast go to the log: drawn, or why not
double Now() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

/* this frame's pull, dip and sway (radians up), from the phase */
void Motion(double now, float* lift, float* dip, float* sway, float* sink) {
  const float t = static_cast<float>(now - S.startedAt), k = static_cast<float>(now - S.phaseAt);
  *lift = 0, *dip = 0, *sink = 0, *sway = 0.04f * std::sin(t * 2.2f);
  if (S.phase == 1) *dip = 0.22f * std::exp(-3.f * k) * std::fabs(std::sin(k * 14.f)) + 0.10f, *sink = 1.6f + 0.8f * std::sin(k * 20.f);
  else if (S.phase == 2) {
    const float u = std::min(1.f, k / 0.35f);
    *lift = 0.55f * u * (2.f - u);
  }
}

bool FindJoints(void* model) {
  S.model = model, S.ok = false;
  std::fill(std::begin(S.j), std::end(S.j), nullptr);
  JObj* root = model != nullptr ? reinterpret_cast<ModelHead*>(model)->jobj : nullptr;
  std::vector<JObj*> stack, order;
  if (root != nullptr) stack.push_back(root);
  while (!stack.empty() && order.size() < 300) {
    JObj* j = stack.back();
    stack.pop_back();
    order.push_back(j);
    if (j->next != nullptr) stack.push_back(j->next);
    if (j->child != nullptr) stack.push_back(j->child);
  }
  /* his right arm, found by its shape rather than by number (the Thor showed 60 joints in Gateon Port where the skeleton
     report had 56): a joint on his right (minus x: the model's x is his left) that runs on a chain of three single joints
     (shoulder, upper arm, forearm), the forearm's longest child being the hand. His legs fork one joint sooner, his head
     joints have no chain. */
  const auto len = [](const JObj* j) { return std::sqrt(j->translate[0] * j->translate[0] + j->translate[1] * j->translate[1] + j->translate[2] * j->translate[2]); };
  for (JObj* c : order) {
    if (S.ok) break;
    JObj* a = c->child;
    JObj* sh = a != nullptr ? a->child : nullptr;
    JObj* el = sh != nullptr ? sh->child : nullptr;
    if (el == nullptr || c->translate[0] >= -0.05f || a->next != nullptr || sh->next != nullptr || el->next != nullptr) continue;
    JObj* hand = nullptr;
    for (JObj* h = el->child; h != nullptr; h = h->next)
      if (hand == nullptr || len(h) > len(hand)) hand = h;
    if (hand == nullptr || len(hand) < 0.5f || len(el) < 0.5f) continue;
    S.j[0] = root, S.j[kChest] = c->parent, S.j[kShoulderA] = a, S.j[kShoulder] = sh, S.j[kElbow] = el, S.j[kHand] = hand;
    S.ok = true;
  }
  const auto at = [&](const JObj* j) { return static_cast<int>(std::find(order.begin(), order.end(), j) - order.begin()); };
  if (S.ok)
    std::fprintf(stderr, "[fishing] the hero's skeleton: %zu joints: his right arm is joints %d %d %d, hand %d\n", order.size(), at(S.j[kShoulderA]), at(S.j[kShoulder]),
                 at(S.j[kElbow]), at(S.j[kHand]));
  else std::fprintf(stderr, "[fishing] the hero's skeleton: %zu joints: no right arm found: the rod without the pose\n", order.size());
  return S.ok;
}

/* after the game's animation, each frame: his right arm into the pose */
/* the world matrices of a joint and all below it, from its parent's (the hook runs after the game has worked out this frame's
   matrices: marking them dirty alone may come too late for the picture, so the arm's are put right here too) */
void Recompute(JObj* j) {
  const JObj* p = j->parent;
  if (p == nullptr) return;
  const M3 l = Local(j);
  for (int r = 0; r < 3; r++) {
    for (int c = 0; c < 3; c++)
      j->mtx[r][c] = (p->mtx[r][0] * l.m[0][c] + p->mtx[r][1] * l.m[1][c] + p->mtx[r][2] * l.m[2][c]) * j->scale[c];
    j->mtx[r][3] = p->mtx[r][0] * j->translate[0] + p->mtx[r][1] * j->translate[1] + p->mtx[r][2] * j->translate[2] + p->mtx[r][3];
  }
  for (JObj* c = j->child; c != nullptr; c = c->next) Recompute(c);
}
/* the Thor: his arms stayed down. What the hook did goes to the log once a cast: called, his model or not, the hand moved */
struct HookSeen {
  int calls = 0, his = 0;
  float handBefore[3] = {}, handAfter[3] = {};
} sSeen;
void Hook(_GSmodel* model) {
  sSeen.calls++;
  if (!S.on || model == nullptr || static_cast<void*>(model) != S.model || !S.ok) return;
  sSeen.his++;
  for (int k = 0; k < 3; k++) sSeen.handBefore[k] = S.j[kHand]->mtx[k][3];
  float lift, dip, sway, sink;
  Motion(Now(), &lift, &dip, &sway, &sink);
  /* the chain's turning from joint 1 down (joint 0 is the model's place and facing): the model's own frame */
  M3 w = Ident();
  JObj* p = S.j[kShoulderA];
  std::vector<JObj*> up;
  for (JObj* q = p; q != nullptr && q != S.j[0]; q = q->parent) up.push_back(q);
  for (auto it = up.rbegin(); it != up.rend(); ++it) w = Mul(w, Local(*it));  // the shoulder's parent's world turning
  const auto aim = [](JObj* j, const JObj* c, const M3& parent, V3 want) {  // c: the joint at the bone's far end (the elbow, the hand)
    const M3 now = Mul(parent, Local(j));
    const V3 have = Norm(Apply(now, V3{c->translate[0], c->translate[1], c->translate[2]}));
    const M3 turned = Mul(Between(have, Norm(want)), now);
    SetLocal(j, Mul(T(parent), turned));
    MarkDirty(j);
    return turned;
  };
  const V3 upper = PitchUp(V3{-0.10f, -0.80f, 0.60f}, lift * 0.8f - dip * 0.5f);   // down and forward (x: his left)
  const V3 fore = PitchUp(V3{0.15f, 0.18f, 0.97f}, lift + sway - dip);            // forward, a little up and in
  const M3 shoulder = aim(S.j[kShoulder], S.j[kElbow], w, upper);
  aim(S.j[kElbow], S.j[kHand], shoulder, fore);
  Recompute(S.j[kShoulder]);
  for (int k = 0; k < 3; k++) sSeen.handAfter[k] = S.j[kHand]->mtx[k][3];
}

/* the rod, its line and the float, drawn over the picture (the render's own camera) */
bool Camera(float view[3][4], float* p11, float* p00) {
  void* cam = GScameraGetActiveCamera();
  const float* m = cam != nullptr ? static_cast<const float*>(GSgfxMatrixGetPtr(2)) : nullptr;
  if (m == nullptr) return false;
  for (int i = 0; i < 3; i++)
    for (int k = 0; k < 4; k++) view[i][k] = m[i * 4 + k];
  float fov = 0, aspect = 0, n = 0, f = 0;
  GScameraGetPerspective(cam, &fov, &aspect, &n, &f);
  if (!(fov > 1.f && fov < 170.f)) fov = 45.f;
  *p11 = 1.f / std::tan(fov * 0.5f * 3.14159265f / 180.f);
  *p00 = *p11 / (aspect > 0.5f && aspect < 3.f ? aspect : 4.f / 3.f);
  return true;
}
bool ToPicture(const float v[3][4], float p11, float p00, const float* w, float x0, float y0, float sc, ImVec2* out, float* depth) {
  const float vx = v[0][0] * w[0] + v[0][1] * w[1] + v[0][2] * w[2] + v[0][3];
  const float vy = v[1][0] * w[0] + v[1][1] * w[1] + v[1][2] * w[2] + v[1][3];
  const float vz = v[2][0] * w[0] + v[2][1] * w[1] + v[2][2] * w[2] + v[2][3];
  if (vz > -1e-3f) return false;
  *out = ImVec2(x0 + (320.f + 320.f * vx * p00 / -vz) * sc, y0 + (240.f - 240.f * vy * p11 / -vz) * sc);
  if (depth != nullptr) *depth = -vz;
  return true;
}
void DrawRod() {
  Draw d;
  {
    std::lock_guard<std::mutex> l(sDrawLock);
    d = sDraw;
  }
  if (!d.on) return;
  /* the report of 12-11 showed the pose's thread waiting out the battle (its room's threads stop): the rod would have been
     left over the battle, so it is only drawn in the field */
  if (fightIsFight() != 0 || GSfloorIsFloorPushed() || Now() > d.until) return;
  const bool tell = sDrawSeen++ == 0;
  float view[3][4], p11 = 0, p00 = 0;
  if (!Camera(view, &p11, &p00)) {
    if (tell) std::fprintf(stderr, "[fishing] the rod: no camera to draw it with\n");
    return;
  }
  float x0 = 0, y0 = 0, sc = 1;
  PortMenu_PictureRect(&x0, &y0, &sc);
  ImVec2 h, t, f;
  float dh = 1, dt = 1, df = 1;
  if (!ToPicture(view, p11, p00, d.hand, x0, y0, sc, &h, &dh) || !ToPicture(view, p11, p00, d.tip, x0, y0, sc, &t, &dt)) {
    if (tell) std::fprintf(stderr, "[fishing] the rod: behind the camera (hand %.1f %.1f %.1f)\n", d.hand[0], d.hand[1], d.hand[2]);
    return;
  }
  if (tell) std::fprintf(stderr, "[fishing] the rod: drawn from (%.0f, %.0f) to (%.0f, %.0f) on the screen\n", h.x, h.y, t.x, t.y);
  ImDrawList* dl = port_imgui::Background();
  const float px = p11 * 240.f * sc;  // picture pixels per unit at depth 1
  const auto width = [&](float units, float depth, float lo) { return std::max(lo * sc, units * px / std::max(depth, 1.f)); };
  /* the line: from the tip, sagging, to the float */
  if (ToPicture(view, p11, p00, d.fl, x0, y0, sc, &f, &df)) {
    ImVec2 prev = t;
    for (int i = 1; i <= 16; i++) {
      const float u = i / 16.f, w[3] = {d.tip[0] + (d.fl[0] - d.tip[0]) * u, d.tip[1] + (d.fl[1] - d.tip[1]) * u - d.sag * u * (1 - u), d.tip[2] + (d.fl[2] - d.tip[2]) * u};
      ImVec2 q;
      if (!ToPicture(view, p11, p00, w, x0, y0, sc, &q, nullptr)) break;
      dl->AddLine(prev, q, IM_COL32(245, 245, 245, 220), std::max(1.f, 1.2f * sc));
      prev = q;
    }
    const float r = width(0.75f, df, 6.f);  // big enough to read on the water (the old flat one was)
    if (d.splash > 0.f) dl->AddCircle(ImVec2(f.x, f.y + r * 0.3f), r * 2.0f, IM_COL32(255, 255, 255, static_cast<int>(200 * d.splash)), 0, 2.f * sc);  // a splash ring
    /* the float is a Poke Ball (the Thor: "make the bob itself the Poke Ball"), shaded as a ball lit from the upper left */
    const ImU32 ink = IM_COL32(25, 25, 30, 255);
    dl->AddCircleFilled(f, r * 1.08f, ink);                                   // its outline
    dl->AddCircleFilled(f, r, IM_COL32(200, 200, 206, 255));                  // the white half, in shade
    dl->AddCircleFilled(ImVec2(f.x - r * 0.12f, f.y - r * 0.1f), r * 0.84f, IM_COL32(250, 250, 252, 255));
    dl->PathArcTo(f, r, 3.14159265f, 6.2831853f);                             // the red half, on top
    dl->PathFillConvex(IM_COL32(160, 20, 22, 255));
    dl->PathArcTo(ImVec2(f.x - r * 0.1f, f.y), r * 0.84f, 3.14159265f, 6.2831853f);
    dl->PathFillConvex(IM_COL32(228, 40, 38, 255));
    dl->AddLine(ImVec2(f.x - r, f.y), ImVec2(f.x + r, f.y), ink, std::max(1.f, r * 0.2f));  // the band
    dl->AddCircleFilled(f, r * 0.34f, ink);                                   // the button
    dl->AddCircleFilled(f, r * 0.22f, IM_COL32(250, 250, 252, 255));
    dl->AddCircleFilled(ImVec2(f.x - r * 0.42f, f.y - r * 0.5f), std::max(1.f, r * 0.16f), IM_COL32(255, 235, 235, 255));  // a shine
  }
  /* the rod, modelled (the Thor: the flat drawing "feels drawn in"): a small 3D rod made of tubes, after the newer games'
     rods: a cork grip, a silver reel seat, a glossy yellow rod tapering to a silver tip with line guides under it, and a
     teal-and-silver spinning reel hanging below with its crank and red knob. Each tube is 10 flat faces, lit from above the
     camera with a shine on the metal, back faces left out and the rest drawn far to near. Its own shapes: nothing from a game. */
  const V3 Z = Norm(V3{d.tip[0] - d.hand[0], d.tip[1] - d.hand[1], d.tip[2] - d.hand[2]});
  V3 Y = V3{-Z.x * Z.y, 1.f - Z.y * Z.y, -Z.z * Z.y};  // the world's up, square to the rod
  Y = Norm(std::fabs(Y.y) < 1e-3f ? V3{1, 0, 0} : Y);
  const V3 X = Cross(Y, Z);
  const V3 O{d.hand[0], d.hand[1], d.hand[2]};
  const auto at = [&](V3 l) { return V3{O.x + X.x * l.x + Y.x * l.y + Z.x * l.z, O.y + X.y * l.x + Y.y * l.y + Z.y * l.z, O.z + X.z * l.x + Y.z * l.y + Z.z * l.z}; };
  /* the camera: where it is (for the shine and which faces look at it) and its light, up and to the left of the view */
  const V3 cr{view[0][0], view[0][1], view[0][2]}, cu{view[1][0], view[1][1], view[1][2]}, cb{view[2][0], view[2][1], view[2][2]};
  const V3 cam{-(cr.x * view[0][3] + cu.x * view[1][3] + cb.x * view[2][3]), -(cr.y * view[0][3] + cu.y * view[1][3] + cb.y * view[2][3]),
               -(cr.z * view[0][3] + cu.z * view[1][3] + cb.z * view[2][3])};
  const V3 light = Norm(V3{-0.4f * cr.x + 0.85f * cu.x + 0.5f * cb.x, -0.4f * cr.y + 0.85f * cu.y + 0.5f * cb.y, -0.4f * cr.z + 0.85f * cu.z + 0.5f * cb.z});
  /* his body, as a standing tube (1.7 units round, 12.5 tall) between the camera and a point: then the point is behind him.
     The Thor showed the rod's grip drawn over his chest while it was in his far hand. */
  const auto Hidden = [&](V3 q) {
    const float dx = q.x - cam.x, dz = q.z - cam.z, ox = cam.x - d.body[0], oz = cam.z - d.body[2], r = 1.7f;
    const float a = dx * dx + dz * dz, b = 2.f * (ox * dx + oz * dz), c = ox * ox + oz * oz - r * r;
    const float disc = b * b - 4.f * a * c;
    if (a < 1e-6f || disc <= 0.f) return false;
    const float t = (-b - std::sqrt(disc)) / (2.f * a);
    if (t <= 0.f || t >= 0.97f) return false;
    const float y = cam.y + (q.y - cam.y) * t;
    return y > d.body[1] && y < d.body[1] + 12.5f;
  };
  struct Face {
    ImVec2 p[4];
    int n;
    float depth;
    ImU32 col;
  };
  std::vector<Face> faces;
  faces.reserve(400);
  enum Finish { kMatte, kGloss, kMetal };
  const auto shade = [&](V3 nrm, V3 pt, const float* rgb, Finish fin) {
    const V3 v = Norm(V3{cam.x - pt.x, cam.y - pt.y, cam.z - pt.z});
    const float diff = std::max(0.f, Dot(nrm, light));
    const V3 hv = Norm(V3{light.x + v.x, light.y + v.y, light.z + v.z});
    const float sp = fin == kMatte ? 0.f : std::pow(std::max(0.f, Dot(nrm, hv)), fin == kMetal ? 18.f : 40.f) * (fin == kMetal ? 0.85f : 0.55f);
    const float k = (fin == kMetal ? 0.32f : 0.42f) + (fin == kMetal ? 0.55f : 0.62f) * diff;
    const auto c = [&](float x) { return static_cast<int>(std::clamp(x * k * 255.f + sp * 255.f, 0.f, 255.f)); };
    return IM_COL32(c(rgb[0]), c(rgb[1]), c(rgb[2]), 255);
  };
  const auto put = [&](const V3* w, int n, V3 nrm, const float* rgb, Finish fin) {
    V3 mid{0, 0, 0};
    for (int i = 0; i < n; i++) mid = V3{mid.x + w[i].x / n, mid.y + w[i].y / n, mid.z + w[i].z / n};
    if (Dot(nrm, V3{cam.x - mid.x, cam.y - mid.y, cam.z - mid.z}) <= 0.f) return;  // facing away
    if (Hidden(mid)) return;                                                       // behind him
    Face f{};
    f.n = n;
    float dsum = 0;
    for (int i = 0; i < n; i++) {
      const float wp[3] = {w[i].x, w[i].y, w[i].z};
      float dd = 0;
      if (!ToPicture(view, p11, p00, wp, x0, y0, sc, &f.p[i], &dd)) return;
      dsum += dd;
    }
    f.depth = dsum / n;
    f.col = shade(nrm, mid, rgb, fin);
    faces.push_back(f);
  };
  /* a tube from a to b (in the rod's own frame), radius r0 to r1, with its ends closed */
  const auto tube = [&](V3 a, V3 b, float r0, float r1, const float* rgb, Finish fin, bool caps = true) {
    constexpr int kSeg = 10;
    const V3 wa = at(a), wb = at(b), ax = Norm(V3{wb.x - wa.x, wb.y - wa.y, wb.z - wa.z});
    V3 e1 = Cross(ax, std::fabs(ax.y) < 0.9f ? V3{0, 1, 0} : V3{1, 0, 0});
    e1 = Norm(e1);
    const V3 e2 = Cross(ax, e1);
    V3 ra[kSeg], rb[kSeg], nr[kSeg];
    for (int i = 0; i < kSeg; i++) {
      const float t = 6.2831853f * i / kSeg, c = std::cos(t), s = std::sin(t);
      nr[i] = V3{e1.x * c + e2.x * s, e1.y * c + e2.y * s, e1.z * c + e2.z * s};
      ra[i] = V3{wa.x + nr[i].x * r0, wa.y + nr[i].y * r0, wa.z + nr[i].z * r0};
      rb[i] = V3{wb.x + nr[i].x * r1, wb.y + nr[i].y * r1, wb.z + nr[i].z * r1};
    }
    for (int i = 0; i < kSeg; i++) {
      const int j = (i + 1) % kSeg;
      const V3 q[4] = {ra[i], rb[i], rb[j], ra[j]};
      put(q, 4, Norm(V3{nr[i].x + nr[j].x, nr[i].y + nr[j].y, nr[i].z + nr[j].z}), rgb, fin);
    }
    if (!caps) return;
    for (int i = 0; i + 2 < kSeg; i += 2) {  // each end as a fan of quads
      const V3 qa[4] = {ra[0], ra[i + 1], ra[i + 2], ra[std::min(i + 3, kSeg - 1)]}, qb[4] = {rb[0], rb[i + 1], rb[i + 2], rb[std::min(i + 3, kSeg - 1)]};
      put(qa, 4, V3{-ax.x, -ax.y, -ax.z}, rgb, fin);
      put(qb, 4, ax, rgb, fin);
    }
  };
  static const float kCork[3] = {0.80f, 0.60f, 0.36f}, kCorkDark[3] = {0.55f, 0.38f, 0.22f}, kSilver[3] = {0.78f, 0.80f, 0.84f}, kDark[3] = {0.22f, 0.22f, 0.26f},
                     kYellow[3] = {0.96f, 0.76f, 0.10f}, kRed[3] = {0.86f, 0.20f, 0.17f}, kTeal[3] = {0.14f, 0.62f, 0.70f};
  const float L = std::sqrt((d.tip[0] - d.hand[0]) * (d.tip[0] - d.hand[0]) + (d.tip[1] - d.hand[1]) * (d.tip[1] - d.hand[1]) + (d.tip[2] - d.hand[2]) * (d.tip[2] - d.hand[2]));
  tube(V3{0, 0, -2.7f}, V3{0, 0, -2.4f}, 0.31f, 0.31f, kDark, kMetal);              // the butt cap
  tube(V3{0, 0, -2.4f}, V3{0, 0, -0.9f}, 0.31f, 0.29f, kCork, kMatte);              // the grip, behind his hand
  tube(V3{0, 0, -0.9f}, V3{0, 0, -0.7f}, 0.295f, 0.295f, kCorkDark, kMatte, false);  // a darker cork ring
  tube(V3{0, 0, -0.7f}, V3{0, 0, 0.9f}, 0.29f, 0.27f, kCork, kMatte);               // the grip, in his hand
  tube(V3{0, 0, 0.9f}, V3{0, 0, 2.1f}, 0.24f, 0.24f, kSilver, kMetal);              // the reel seat
  tube(V3{0, 0, 2.1f}, V3{0, 0, 2.3f}, 0.21f, 0.2f, kRed, kGloss);                  // the winding
  tube(V3{0, 0, 2.3f}, V3{0, 0, L - 0.15f}, 0.17f, 0.05f, kYellow, kGloss);          // the rod
  tube(V3{0, 0, L - 0.15f}, V3{0, 0, L + 0.1f}, 0.07f, 0.06f, kSilver, kMetal);      // its tip
  for (const float g : {0.33f, 0.55f, 0.75f, 0.9f}) {                               // the line guides, under it
    const float z = 2.3f + (L - 2.4f) * g, r = 0.20f * (1.f - g * 0.55f);
    tube(V3{0, -0.05f, z}, V3{0, -0.32f - r, z}, 0.03f, 0.03f, kSilver, kMetal, false);
    tube(V3{0, -0.4f - r, z - 0.03f}, V3{0, -0.4f - r, z + 0.03f}, r, r, kSilver, kMetal, false);
  }
  tube(V3{0, -0.2f, 1.5f}, V3{0, -0.95f, 1.5f}, 0.08f, 0.08f, kSilver, kMetal);      // the reel's foot
  tube(V3{0, -1.3f, 0.8f}, V3{0, -1.3f, 1.9f}, 0.42f, 0.52f, kTeal, kGloss);         // its body
  tube(V3{0, -1.3f, 1.9f}, V3{0, -1.3f, 2.5f}, 0.47f, 0.44f, kSilver, kMetal);       // its spool
  tube(V3{0.5f, -1.3f, 1.3f}, V3{1.15f, -1.3f, 1.3f}, 0.06f, 0.06f, kSilver, kMetal); // the crank
  tube(V3{1.15f, -1.3f, 1.3f}, V3{1.15f, -1.78f, 1.3f}, 0.13f, 0.11f, kRed, kGloss);  // and its knob
  std::sort(faces.begin(), faces.end(), [](const Face& a, const Face& b) { return a.depth > b.depth; });
  for (const Face& f : faces) {
    if (f.n == 4) dl->AddQuadFilled(f.p[0], f.p[1], f.p[2], f.p[3], f.col);
    else dl->AddTriangleFilled(f.p[0], f.p[1], f.p[2], f.col);
  }
}

/* where the rod goes this frame (the game's thread, from his hand's last drawn place) */
void Publish() {
  Draw d;
  void* work = peopleGet(HeroG(), HeroI());
  if (S.on && work != nullptr) {
    float lift, dip, sway, sink;
    const double now = Now();
    Motion(now, &lift, &dip, &sway, &sink);
    float pos[3] = {}, rot[3] = {};
    peopleGetPos(HeroG(), HeroI(), pos);
    peopleBiosGetRot(work, rot);
    const float fx = std::sin(rot[1]), fz = std::cos(rot[1]);  // forward; his left is (fz, -fx)
    const auto world = [&](V3 v) { return V3{v.x * fz + v.z * fx, v.y, -v.x * fx + v.z * fz}; };
    if (S.ok && peopleBiosGetModelPtr(work) == S.model) {
      const JObj* hj = S.j[kHand];
      d.hand[0] = hj->mtx[0][3], d.hand[1] = hj->mtx[1][3], d.hand[2] = hj->mtx[2][3];
    }
    /* no hand to hold it (his skeleton not known, or not placed yet): where his right hand is when posed, from his place */
    if (std::fabs(d.hand[0]) + std::fabs(d.hand[1]) + std::fabs(d.hand[2]) == 0.f || std::hypot(d.hand[0] - pos[0], d.hand[2] - pos[2]) > 15.f) {
      const V3 h = world(V3{-1.2f, 0, 2.6f});
      d.hand[0] = pos[0] + h.x, d.hand[1] = pos[1] + 6.2f, d.hand[2] = pos[2] + h.z;  // at his waist, a little out in front
    }
    const V3 rod = world(Norm(PitchUp(V3{-0.05f, 0.62f, 0.78f}, lift * 0.9f + sway - dip * 1.6f)));
    constexpr float kRod = 14.f;
    d.tip[0] = d.hand[0] + rod.x * kRod, d.tip[1] = d.hand[1] + rod.y * kRod, d.tip[2] = d.hand[2] + rod.z * kRod;
    const V3 out = world(V3{-1.0f, 0, 20.0f});
    const float bob = S.phase == 0 ? 0.25f * std::sin(static_cast<float>(now - S.startedAt) * 5.f) : 0.f, up = S.phase == 2 ? 1.5f * std::min(1.f, static_cast<float>(now - S.phaseAt) / 0.35f) : 0.f;
    d.fl[0] = d.hand[0] + out.x, d.fl[1] = pos[1] - 2.f + bob - sink * 0.6f + up, d.fl[2] = d.hand[2] + out.z;
    d.sag = S.phase == 2 ? 1.f : 6.f * (1.f - lift);
    d.splash = sink > 1.2f ? 1.f : 0.f;
    d.on = true;
  }
  std::lock_guard<std::mutex> l(sDrawLock);
  {
    float bp[3] = {};
    peopleGetPos(HeroG(), HeroI(), bp);
    d.body[0] = bp[0], d.body[1] = bp[1], d.body[2] = bp[2];
  }
  d.until = Now() + 0.12;
  sDraw = d;
}

bool sThreadOn = false;
int32_t PoseThread() {
  const int32_t room = GSfloorGetCurrent();
  heroMoveInitEvent();  // he stands still while fishing (as in the main series) and his walking code leaves his motion alone
  std::fprintf(stderr, "[fishing] the pose: on\n");
  sSeen = HookSeen{};
  bool told = false;
  while (S.on && GSfloorGetCurrent() == room && Field()) {
    const double now = Now();
    if (!told && now - S.startedAt > 1.0) {
      told = true;
      std::fprintf(stderr, "[fishing] the arm: the hook ran %d times, %d on his model; his hand moved from %.1f %.1f %.1f to %.1f %.1f %.1f\n", sSeen.calls,
                   sSeen.his, sSeen.handBefore[0], sSeen.handBefore[1], sSeen.handBefore[2], sSeen.handAfter[0], sSeen.handAfter[1], sSeen.handAfter[2]);
    }
    if (S.phase == 2 && now - S.phaseAt > 0.7) S.on = false;           // the pull done: the battle comes
    if (now - S.lastFx > 15.0) S.on = false;                           // the page stopped telling: let him go
    void* work = peopleGet(HeroG(), HeroI());
    void* model = work != nullptr ? peopleBiosGetModelPtr(work) : nullptr;
    if (model != S.model) FindJoints(model);
    Publish();
    GSthreadSwitch();
  }
  S.on = false;
  {
    std::lock_guard<std::mutex> l(sDrawLock);
    sDraw = Draw{};
  }
  xd::puppet::legs::SetExtraHook(nullptr);
  if (GSfloorGetCurrent() == room) heroMoveTermEvent();
  std::fprintf(stderr, "[fishing] the pose: off\n");
  sThreadOn = false;
  return 1;
}
}  // namespace pose

/* 0.5.9.1: is he in front of water? As in the main series, a rod is only cast facing water. 1 yes, 0 no, -1 not known (not
   in the field, or no ground under him: the page then lets him cast).
   Third try. The Thor's report of 12-12 said "ground all the way ahead" on the Gateon pier and the Agate bridge: the water
   in XD is itself a floor in the room's collision, a little below the dock, and the second try followed the ground down
   onto it as if it were a slope. What does tell a dock's edge from a slope: the game's own wall along it (what stops him
   walking off), and a sheer drop. So now, looking ahead (within 16 units):
   - a wall at his waist, and past it the floor is lower than his by more than 1 unit (or there is none): water;
   - no wall, but the floor drops more than 1.2 units in one step of 1 unit and stays down past it: water;
   - a wall with floor at his own height past it (a planter, a fence, a house's wall) or something tall above his head
     (a building): no.
   Which way he faces is taken from his model (its forward axis) as well as from the people data, and both go to the log
   with the heights and the floors' marks, each time the answer changes. */
extern "C" int PortXD_FishWater(void) {
  static int last = 2;
  static char why[560] = "";
  /* to the log when the answer changes, and also every 2 seconds while he moves or turns (the Thor's report of 12-12: the
     answers in between, where it mattered, never showed) */
  static double toldAt = 0;
  static float toldPos[3] = {}, toldFx = 0, toldFz = 0;
  float fx = 0, fz = 0;
  float pos[3] = {};
  auto tell = [&](int v) {
    const double now = pose::Now();
    const bool moved = std::hypot(pos[0] - toldPos[0], pos[2] - toldPos[2]) > 1.5f || fx * toldFx + fz * toldFz < 0.94f;
    if (v != last || (moved && now - toldAt > 2.0)) {
      std::fprintf(stderr, "[fishing] facing water: %s (%s)\n", v == 1 ? "yes" : v == 0 ? "no" : "can't tell", why);
      toldAt = now, toldFx = fx, toldFz = fz;
      std::copy(pos, pos + 3, toldPos);
    }
    last = v;
    return v;
  };
  if (!Field()) return last = -1;
  void* work = peopleGet(HeroG(), HeroI());
  float rot[3] = {};
  peopleGetPos(HeroG(), HeroI(), pos);
  peopleBiosGetRot(work, rot);
  fx = std::sin(rot[1]), fz = std::cos(rot[1]);
  /* his model's forward axis, when it can be read: the root joint's matrix, its third column */
  float mfx = 0, mfz = 0;
  if (void* model = work != nullptr ? peopleBiosGetModelPtr(work) : nullptr) {
    if (const JObj* root = reinterpret_cast<ModelHead*>(model)->jobj) {
      mfx = root->mtx[0][2], mfz = root->mtx[2][2];
      const float l = std::sqrt(mfx * mfx + mfz * mfz);
      if (l > 0.5f) mfx /= l, mfz /= l;  // logged only: the Thor showed his model's axis is not where he faces
    }
  }
  /* and the way he last walked: he faces where he walks, so the last step's direction is the surest (kept per room) */
  static float lastPos[3] = {}, walkX = 0, walkZ = 0;
  static int32_t walkRoom = -1;
  if (GSfloorGetCurrent() != walkRoom) walkRoom = GSfloorGetCurrent(), walkX = walkZ = 0, std::copy(pos, pos + 3, lastPos);
  {
    const float dx = pos[0] - lastPos[0], dz = pos[2] - lastPos[2], l = std::sqrt(dx * dx + dz * dz);
    if (l > 0.4f && l < 30.f) walkX = dx / l, walkZ = dz / l;
    if (l > 0.4f) std::copy(pos, pos + 3, lastPos);
  }
  const bool walked = walkX != 0.f || walkZ != 0.f;
  if (walked) fx = walkX, fz = walkZ;
  FishWalkHit hits[8];
  /* the floor under a point nearest a height: false when there is none */
  auto floorAt = [&](float d, float h, float* out, uint16_t* attr) {
    float p[3] = {pos[0] + fx * d, h + 5.f, pos[2] + fz * d};
    const int n = GScolsys2WalkGetHeight(p, hits);
    float best = 1e9f;
    for (int k = 0; k < n && k < 8; k++)
      if (std::fabs(hits[k].height - h) < std::fabs(best - h)) best = hits[k].height, *attr = hits[k].attrHi;
    if (best > 1e8f) return false;
    *out = best;
    return true;
  };
  float h = 0;
  uint16_t aHere = 0;
  if (!floorAt(0.f, pos[1], &h, &aHere) || std::fabs(h - pos[1]) > 4.f) {
    std::snprintf(why, sizeof why, "no ground under him at %.0f %.0f %.0f", pos[0], pos[1], pos[2]);
    return tell(-1);
  }
  const auto tall = [&](float d) {
    float a[3] = {pos[0], h + 14.f, pos[2]}, b[3] = {pos[0] + fx * d, h + 14.f, pos[2] + fz * d}, hit[3] = {};
    return GScolsys2HitCollision(a, b, 1.5f, hit);
  };
  /* past a point: is the floor lower than his by more than 1 unit, or gone, 2 and 4 units further on? */
  /* water lies flat: 2 and 4 units past the point the floor is lower than his by more than 1 unit and level (within 0.4),
     or there is none at all. A slope or ramp down keeps falling, so it doesn't count (the Thor: a ramp in Gateon read as
     water for a moment) */
  const auto lowPast = [&](float d, float* seen, uint16_t* attr) {
    float f2 = 0, f4 = 0;
    const bool has2 = floorAt(d + 2.f, h, &f2, attr), has4 = floorAt(d + 4.f, h, &f4, attr);
    *seen = has2 ? f2 : f4;
    if (!has2 && !has4) return true;
    if (!has2 || !has4) return (has2 ? f2 : f4) < h - 1.f;
    return f2 < h - 1.f && f4 < h - 1.f && std::fabs(f2 - f4) < 0.4f;
  };
  char head[200];
  std::snprintf(head, sizeof head, "person %u:0x%X at %.0f %.0f %.0f, facing %.2f %.2f (%s; data %.2f, model %.2f %.2f), floor %.1f mark 0x%X", HeroG(), HeroI(), pos[0], pos[1], pos[2], fx, fz,
                walked ? "as he walked" : "from the data", rot[1], mfx, mfz, h, aHere);
  /* a wall at his waist */
  float wa[3] = {pos[0], h + 5.f, pos[2]}, wb[3] = {pos[0] + fx * 16.f, h + 5.f, pos[2] + fz * 16.f}, wh[3] = {};
  if (GScolsys2HitCollision(wa, wb, 0.8f, wh)) {
    const float dw = std::hypot(wh[0] - pos[0], wh[2] - pos[2]);
    float seen = 0;
    uint16_t at = 0;
    if (!lowPast(dw, &seen, &at)) {
      std::snprintf(why, sizeof why, "%s; a wall %.0f ahead, floor at his height past it (%.1f, mark 0x%X)", head, dw, seen, at);
      return tell(0);
    }
    if (tall(dw + 4.f)) {
      std::snprintf(why, sizeof why, "%s; a wall %.0f ahead, lower past it, but something tall", head, dw);
      return tell(0);
    }
    std::snprintf(why, sizeof why, "%s; a wall %.0f ahead, the floor past it at %.1f (mark 0x%X)", head, dw, seen, at);
    return tell(1);
  }
  /* no wall: a sheer drop */
  float g = h;
  for (float d = 1.f; d <= 16.f; d += 1.f) {
    float f = 0;
    uint16_t at = 0;
    if (floorAt(d, g, &f, &at) && f > g - 1.2f && f < g + 1.2f) {
      g = f;
      continue;
    }
    float seen = 0;
    if (lowPast(d, &seen, &at) && !tall(d + 4.f)) {
      std::snprintf(why, sizeof why, "%s; a drop %.0f ahead, the floor past it at %.1f (mark 0x%X)", head, d, seen, at);
      return tell(1);
    }
    break;
  }
  /* nothing found: the floors ahead go to the log with it (every floor under each point, 2 units apart), so the next report
     shows what the room's data looks like there */
  std::string prof;
  for (float d = 0.f; d <= 16.f; d += 2.f) {
    float p[3] = {pos[0] + fx * d, h + 5.f, pos[2] + fz * d};
    const int n = GScolsys2WalkGetHeight(p, hits);
    char b[48];
    std::snprintf(b, sizeof b, " %.0f:", d);
    prof += b;
    for (int k = 0; k < n && k < 4; k++) {
      std::snprintf(b, sizeof b, "%s%.1f", k ? "/" : "", hits[k].height);
      prof += b;
    }
    if (n <= 0) prof += "-";
  }
  float wa2[3] = {pos[0], h + 2.f, pos[2]}, wb2[3] = {pos[0] + fx * 16.f, h + 2.f, pos[2] + fz * 16.f}, wh2[3] = {};
  const bool low = GScolsys2HitCollision(wa2, wb2, 0.8f, wh2);
  std::snprintf(why, sizeof why, "%s; no wall and no drop ahead; floors ahead%s; a low wall (knee height): %s", head, prof.substr(0, 150).c_str(),
                low ? "yes" : "no");
  return tell(0);
}

/* the page's fishing, as it goes (companion_fishfx.txt): "cast", "bite", "hook" or "stop" */
extern "C" void PortXD_FishFx(const char* what) {
  using namespace pose;
  const std::string w = what != nullptr ? what : "";
  const double now = Now();
  S.lastFx = now;
  if (w == "bite") {
    PortXD_FishMark();
    if (S.on) S.phase = 1, S.phaseAt = now;
    return;
  }
  if (w == "hook") {
    if (S.on) S.phase = 2, S.phaseAt = now;
    return;
  }
  if (w == "stop") {
    S.on = false;
    return;
  }
  if (w != "cast") return;
  if (S.on) {  // another cast with the line still out
    S.phase = 0, S.phaseAt = now;
    return;
  }
  /* whether he faces water is the page's to judge (it can be turned off there: ⚙ ▸ MINIGAMES ▸ Cast only facing water), so
     a cast that reaches the game always gets its pose */
  if (sThreadOn || !Field()) {
    std::fprintf(stderr, "[fishing] cast: no pose (%s)\n", sThreadOn ? "the last one is still ending" : "not in the field");
    return;
  }
  static bool drawer = false;
  if (!drawer) drawer = true, PortVideo_SetFrameDrawer(&DrawRod);
  /* the Thor's first try showed nothing at all: with no way to pose his arm, he still holds still and the rod is still drawn */
  if (!xd::puppet::legs::SetExtraHook(&Hook)) std::fprintf(stderr, "[fishing] this build has no after-animation hook: the rod without his arm posed\n");
  std::fprintf(stderr, "[fishing] cast: the pose starts\n");
  sDrawSeen = 0;
  S.on = true, S.phase = 0, S.phaseAt = S.startedAt = now, S.model = nullptr;
  sThreadOn = Thread(reinterpret_cast<void*>(&PoseThread));
  if (!sThreadOn) S.on = false, xd::puppet::legs::SetExtraHook(nullptr);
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
  void* work = peopleGet(HeroG(), HeroI());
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
