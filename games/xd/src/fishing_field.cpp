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
#include "ui_kit2.h"

#include <imgui.h>
#include <port_imgui.h>

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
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
void* PortXD_FishBallModel(void);  // field_ball.cpp: the game's own Poke Ball, in this room (1.0)
void PortXD_FishPreload(void);     // field_ball.cpp: its file and the splash's, read ahead of the first cast (1.0)
const uint8_t* PortXD_FishSplashPicture(int i, int* w, int* h);  // field_ball.cpp: the splash's pictures from the disc (1.0)
uint32_t PortXD_FloorMapId(void);  // field_ball.cpp: this room's map model (its resource number's top half)
void GSmodelSetPosition(void* model, float* position);
void GSmodelSetRotation(void* model, float* rotation);
void GSmodelSetScale(void* model, float* scale);
void GSmodelSetVisibility(void* model, uint8_t visible);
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
constexpr int kLShoulderA = 20, kLShoulder = 21, kLElbow = 22, kLHand = 23;  // 1.0: his left arm too (both hands on the rod)
struct State {
  bool on = false;        // the pose is on (cast .. a moment after the hook)
  int phase = 0;          // 0 waiting, 1 a bite, 2 hooked (the pull)
  double phaseAt = 0, startedAt = 0, lastFx = 0;
  double beat = 0;        // 1.1: when the pose's thread last ran (each frame while it lives; see Hook)
  /* 1.0: the room it was cast in (fast travel from the companion leaves it at once), and when the pose's thread and the hook
     last ran: a stall of both (the app in the background, a hold-up) is not counted as the thread being gone */
  int32_t room = 0;
  double lastRun = 0, lastHook = 0;
  void* model = nullptr;  // the hero's model the joints below belong to
  JObj* j[kJoints] = {};
  bool ok = false;        // his skeleton is the one the pose knows
  bool left = false;      // 1.0: his left arm was found too
};
State S;
std::mutex sDrawLock;
struct Draw {
  bool on = false;
  float hand[3] = {}, tip[3] = {}, fl[3] = {};  // world: the rod's end in his hand, its tip, the float
  float sag = 0, splash = 0;
  /* 1.0: the line as it really runs: from the reel along the rod through its guides to the tip (path), then hanging from
     the tip to the float (rope, its last point the float's top) */
  float path[6][3] = {};
  float rope[16][3] = {};
  int ropeN = 0;
  float body[3] = {};  // his feet: the rod's faces behind his body are left out (the picture is drawn over the game's)
  bool ball3d = false;  // 1.0: the game's own Poke Ball floats there (the drawn one only when it can't be had)
  /* 1.0: the splash, from the game's own water pictures (Splash below): each a picture (0 foam, 1 puff, 2 drop, 3 streak,
     4 double ring, 5 thin ring) at a place, its size in units and how clear; rings lie flat on the water */
  struct Sprite {
    float p[3] = {};
    float size = 0, alpha = 0;
    int pic = 0;
    bool flat = false;
  };
  Sprite spr[40];
  int nSpr = 0;
  bool splashPics = false;  // the pictures were read (from the game's thread; the drawing makes them into textures)
  double until = 0;  // drawn only until a little after the game last placed it: when the battle's wipe starts, the pose's
                     // thread stops with its room and the rod goes at once (the Thor: it stayed through the transition)
} sDraw;
int sDrawSeen = 0;  // the first draws of each cast go to the log: drawn, or why not
double Now() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

/* this frame's rod, from the phase (radians; back: tilted up and back from where it rests, as the newer games): the cast
   swings it up over his shoulder and flicks it forward while the float flies out (fly: 0 on the rod's tip .. 1 on the
   water); a bite dips the tip; the pull flings it up and back past his head and holds it there (the Thor's Sword and
   Shield reference, Dec 14). sink: how far the float is pulled under. */
float Ease(float u) {
  u = std::min(1.f, std::max(0.f, u));
  return u * u * (3.f - 2.f * u);
}
void Motion(double now, float* back, float* dip, float* sway, float* sink, float* fly) {
  const float t = static_cast<float>(now - S.startedAt), k = static_cast<float>(now - S.phaseAt);
  *back = 0, *dip = 0, *sink = 0, *fly = 1.f, *sway = 0.04f * std::sin(t * 2.2f);
  if (t < 0.75f) {  // the cast
    if (t < 0.30f) *back = 1.5f * Ease(t / 0.30f);
    else if (t < 0.45f) *back = 1.5f - 1.75f * Ease((t - 0.30f) / 0.15f);
    else *back = -0.25f + 0.25f * Ease((t - 0.45f) / 0.30f);
    *fly = t < 0.40f ? 0.f : std::min(1.f, (t - 0.40f) / 0.35f);
    *sway = 0.f;
  }
  if (S.phase == 1) *dip = 0.22f * std::exp(-3.f * k) * std::fabs(std::sin(k * 14.f)) + 0.10f, *sink = 1.6f + 0.8f * std::sin(k * 20.f);
  else if (S.phase == 2) *back = 1.75f * Ease(k / 0.22f) + (k > 0.22f ? 0.18f * std::sin(std::min(1.f, (k - 0.22f) / 0.25f) * 3.14159265f) : 0.f);
}
/* the rod's way in his own frame (x his left, y up, z forward): forward and up a little, tilted back by `back` */
V3 RodDir(float back, float dip, float sway) { return Norm(PitchUp(V3{-0.05f, 0.62f, 0.78f}, back + sway - dip * 1.6f)); }
/* where his right hand holds the grip, in his own frame: in front of his belly, rising toward his chin as the rod goes back
   (Michael's model on the disc: shoulders 9.3 up and 0.9 out, each arm 1.9 + 2.0 long, 12.5 tall) */
V3 Grip(float back) {
  const float u = std::min(1.f, std::max(0.f, back / 1.6f));
  return V3{-0.35f * (1 - u) - 0.45f * u, 6.9f * (1 - u) + 9.3f * u, 2.5f * (1 - u) + 1.5f * u};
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
  bool right = false, left = false;
  for (JObj* c : order) {
    if (right && left) break;
    JObj* a = c->child;
    JObj* sh = a != nullptr ? a->child : nullptr;
    JObj* el = sh != nullptr ? sh->child : nullptr;
    if (el == nullptr || std::fabs(c->translate[0]) <= 0.05f || a->next != nullptr || sh->next != nullptr || el->next != nullptr) continue;
    JObj* hand = nullptr;
    for (JObj* h = el->child; h != nullptr; h = h->next)
      if (hand == nullptr || len(h) > len(hand)) hand = h;
    if (hand == nullptr || len(hand) < 0.5f || len(el) < 0.5f) continue;
    if (c->translate[0] < 0.f && !right) {  // his right (the model's x is his left)
      S.j[0] = root, S.j[kChest] = c->parent, S.j[kShoulderA] = a, S.j[kShoulder] = sh, S.j[kElbow] = el, S.j[kHand] = hand;
      right = true;
    } else if (c->translate[0] > 0.f && !left) {  // 1.0: and his left, the same shape mirrored
      S.j[kLShoulderA] = a, S.j[kLShoulder] = sh, S.j[kLElbow] = el, S.j[kLHand] = hand;
      left = true;
    }
  }
  S.ok = right;
  S.left = left;
  const auto at = [&](const JObj* j) { return static_cast<int>(std::find(order.begin(), order.end(), j) - order.begin()); };
  if (S.ok)
    std::fprintf(stderr, "[fishing] the hero's skeleton: %zu joints: his right arm is joints %d %d %d, hand %d; his left %s %d %d %d, hand %d\n", order.size(),
                 at(S.j[kShoulderA]), at(S.j[kShoulder]), at(S.j[kElbow]), at(S.j[kHand]), S.left ? "is" : "was not found:", S.left ? at(S.j[kLShoulderA]) : -1,
                 S.left ? at(S.j[kLShoulder]) : -1, S.left ? at(S.j[kLElbow]) : -1, S.left ? at(S.j[kLHand]) : -1);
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
  if (!S.on || model == nullptr || !S.ok) return;
  /* 1.1 (the Thor, 12-19: a crash in Recompute right after a fishing battle): a hooked Pokemon's battle starts while the
     pose is still on, the room's threads stop for it and the room is loaded again after it, so the pose's thread never
     ran to its end and the joints kept here belonged to the hero's old model, now freed; the new model can sit at the old
     one's address, so the check below passed and the arm was posed through freed joints. The pose's thread marks each frame
     it runs: a second without it means it is gone, and the pose ends here before any joint is touched. */
  {
    const double now = Now();
    if (S.lastHook > 0 && now - S.lastHook > 0.5) S.beat = std::min(now, S.beat + (now - S.lastHook));  // a stall of everything
    S.lastHook = now;
  }
  if (Now() - S.beat > 1.0 || fightIsFight() != 0 || GSfloorIsFloorPushed() || GSfloorGetCurrent() != S.room) {
    S.on = false, S.ok = false, S.model = nullptr;
    for (JObj*& j : S.j) j = nullptr;
    std::fprintf(stderr, "[fishing] the pose: ended without its thread (a battle, a new room or fast travel): his arm is left as the game has it\n");
    return;
  }
  if (static_cast<void*>(model) != S.model) return;
  sSeen.his++;
  /* 1.0: the hand before and after the first pose of the cast (the report of 12-14 compared the last frame's, by then
     already posed: "from X to X" read as an arm that never moved; the same pose drawn from Michael's model on the disc
     (rinto_0000) lowers his upper arm and holds his forearm out in front, as meant) */
  const bool first = sSeen.his == 1;
  if (first)
    for (int k = 0; k < 3; k++) sSeen.handBefore[k] = S.j[kHand]->mtx[k][3];
  float back, dip, sway, sink, fly;
  Motion(Now(), &back, &dip, &sway, &sink, &fly);
  /* 1.0: both hands on the rod (the Thor: "both hands are used on the rod"): his right on the grip, his left a little up
     it, each arm reaching there by its own shoulder and elbow (the elbow bent down and out). Positions in his root joint's
     frame: the root's world matrix undone. */
  const JObj* root = S.j[0];
  M3 rr{};
  for (int r = 0; r < 3; r++)
    for (int c = 0; c < 3; c++) rr.m[r][c] = root->mtx[r][c];
  /* the inverse of the root's turning and size (it may be scaled): its rows' lengths squared undo the size */
  M3 inv = T(rr);
  for (int r = 0; r < 3; r++) {
    const float l2 = rr.m[0][r] * rr.m[0][r] + rr.m[1][r] * rr.m[1][r] + rr.m[2][r] * rr.m[2][r];
    for (int c = 0; c < 3; c++) inv.m[r][c] /= (l2 > 1e-8f ? l2 : 1.f);
  }
  const auto local = [&](const JObj* j) {
    const V3 d{j->mtx[0][3] - root->mtx[0][3], j->mtx[1][3] - root->mtx[1][3], j->mtx[2][3] - root->mtx[2][3]};
    return Apply(inv, d);
  };
  const auto aim = [](JObj* j, const JObj* c, const M3& parent, V3 want) {  // c: the joint at the bone's far end (the elbow, the hand)
    const M3 now = Mul(parent, Local(j));
    const V3 have = Norm(Apply(now, V3{c->translate[0], c->translate[1], c->translate[2]}));
    const M3 turned = Mul(Between(have, Norm(want)), now);
    SetLocal(j, Mul(T(parent), turned));
    MarkDirty(j);
    return turned;
  };
  const auto reach = [&](JObj* a, JObj* sh, JObj* el, JObj* hand, V3 target, V3 pole) {
    M3 w = Ident();
    JObj* up[64];  // 1.0: no new memory each frame (a skeleton is far shallower than this)
    int nUp = 0;
    for (JObj* q = a; q != nullptr && q != S.j[0] && nUp < 64; q = q->parent) up[nUp++] = q;
    for (int u = nUp - 1; u >= 0; u--) w = Mul(w, Local(up[u]));  // the shoulder's parent's turning
    const V3 s = local(sh);
    const float la = std::sqrt(Dot(V3{el->translate[0], el->translate[1], el->translate[2]}, V3{el->translate[0], el->translate[1], el->translate[2]}));
    const float lb = std::sqrt(Dot(V3{hand->translate[0], hand->translate[1], hand->translate[2]}, V3{hand->translate[0], hand->translate[1], hand->translate[2]}));
    V3 d{target.x - s.x, target.y - s.y, target.z - s.z};
    float L = std::sqrt(Dot(d, d));
    const V3 n = Norm(d);
    L = std::min(std::max(L, std::fabs(la - lb) + 1e-3f), la + lb - 1e-3f);
    const float ca = (la * la + L * L - lb * lb) / (2.f * la * L), sa = std::sqrt(std::max(0.f, 1.f - ca * ca));
    const float pn = Dot(pole, n);
    const V3 p = Norm(V3{pole.x - n.x * pn, pole.y - n.y * pn, pole.z - n.z * pn});
    const V3 e{s.x + n.x * la * ca + p.x * la * sa, s.y + n.y * la * ca + p.y * la * sa, s.z + n.z * la * ca + p.z * la * sa};
    const M3 upper = aim(sh, el, w, V3{e.x - s.x, e.y - s.y, e.z - s.z});
    aim(el, hand, upper, V3{target.x - e.x, target.y - e.y, target.z - e.z});
    Recompute(sh);
  };
  const V3 rd = RodDir(back, dip, sway), g = Grip(back);
  reach(S.j[kShoulderA], S.j[kShoulder], S.j[kElbow], S.j[kHand], g, V3{-0.7f, -1.f, -0.2f});
  if (S.left) reach(S.j[kLShoulderA], S.j[kLShoulder], S.j[kLElbow], S.j[kLHand], V3{g.x + rd.x * 1.35f + 0.15f, g.y + rd.y * 1.35f, g.z + rd.z * 1.35f}, V3{0.7f, -1.f, -0.2f});
  if (first)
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
/* 1.0: the splash pictures as overlay textures, made once (on the drawing's thread) */
ImTextureID sSplashTex[6] = {};
bool SplashTextures() {
  static bool made = false, ok = false;
  if (!made) {
    made = true;
    for (int i = 0; i < 6; i++) {
      int w = 0, h = 0;
      if (const uint8_t* px = PortXD_FishSplashPicture(i, &w, &h)) sSplashTex[i] = xd::kit2::MakeTexture(w, h, px);
    }
    ok = static_cast<bool>(sSplashTex[0]);
  }
  return ok;
}
void DrawSprites(ImDrawList* dl, const float view[3][4], float p11, float p00, float x0, float y0, float sc, const Draw::Sprite* spr, int n) {
  const float px = p11 * 240.f * sc;
  for (int i = 0; i < n; i++) {
    const Draw::Sprite& s = spr[i];
    const ImU32 col = IM_COL32(235, 245, 255, std::clamp(static_cast<int>(255 * s.alpha), 0, 255));
    const bool pic = static_cast<bool>(sSplashTex[s.pic]);
    if (!pic) {
      /* 1.1: no pictures from the disc (the Thor's 12-19 report: its file wasn't found): drawn instead, so the scenery's
         splashes still show: a ring on the water as a thin ellipse, a drop or puff as a soft white dot */
      if (s.flat) {
        ImVec2 ring[24];
        bool all = true;
        for (int k = 0; k < 24 && all; k++) {
          const float a = static_cast<float>(k) * 0.2617994f;
          const float c[3] = {s.p[0] + s.size * 0.8f * std::cos(a), s.p[1], s.p[2] + s.size * 0.8f * std::sin(a)};
          all = ToPicture(view, p11, p00, c, x0, y0, sc, &ring[k], nullptr);
        }
        if (all) dl->AddPolyline(ring, 24, col, ImDrawFlags_Closed, std::max(1.f, 1.5f * sc));
      } else {
        ImVec2 c;
        float dep = 1;
        if (!ToPicture(view, p11, p00, s.p, x0, y0, sc, &c, &dep)) continue;
        const float half = std::max(1.f * sc, s.size * px / std::max(dep, 1.f));
        dl->AddCircleFilled(c, half * 0.45f, col);
      }
      continue;
    }
    if (s.flat) {  // a ring lying on the water, seen in perspective
      const float c[4][3] = {{s.p[0] - s.size, s.p[1], s.p[2] - s.size}, {s.p[0] + s.size, s.p[1], s.p[2] - s.size},
                             {s.p[0] + s.size, s.p[1], s.p[2] + s.size}, {s.p[0] - s.size, s.p[1], s.p[2] + s.size}};
      ImVec2 q[4];
      bool all = true;
      for (int k = 0; k < 4 && all; k++) all = ToPicture(view, p11, p00, c[k], x0, y0, sc, &q[k], nullptr);
      if (all) dl->AddImageQuad(sSplashTex[s.pic], q[0], q[1], q[2], q[3], ImVec2(0, 0), ImVec2(1, 0), ImVec2(1, 1), ImVec2(0, 1), col);
    } else {
      ImVec2 c;
      float dep = 1;
      if (!ToPicture(view, p11, p00, s.p, x0, y0, sc, &c, &dep)) continue;
      const float half = std::max(1.f * sc, s.size * px / std::max(dep, 1.f));
      dl->AddImage(sSplashTex[s.pic], ImVec2(c.x - half, c.y - half), ImVec2(c.x + half, c.y + half), ImVec2(0, 0), ImVec2(1, 1), col);
    }
  }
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
  /* the line: from the reel along the rod to its tip, then hanging to the float (Publish's Line) */
  if (ToPicture(view, p11, p00, d.fl, x0, y0, sc, &f, &df)) {
    ImVec2 prev{}, q{};
    bool have = false;
    const auto to = [&](const float* w) {
      if (!ToPicture(view, p11, p00, w, x0, y0, sc, &q, nullptr)) return void(have = false);
      if (have) dl->AddLine(prev, q, IM_COL32(245, 245, 245, 220), std::max(1.f, 1.2f * sc));
      prev = q, have = true;
    };
    for (int i = 0; i < 6; i++) to(d.path[i]);
    for (int i = 1; i < d.ropeN; i++) to(d.rope[i]);
    const float r = width(0.75f, df, 6.f);  // big enough to read on the water (the old flat one was)
    /* 1.0: the splash from the game's own pictures (SplashStep); the old drawn ring when they can't be had */
    if (d.splashPics && SplashTextures()) {
      DrawSprites(dl, view, p11, p00, x0, y0, sc, d.spr, d.nSpr);
    } else if (d.splash > 0.f) {
      dl->AddCircle(ImVec2(f.x, f.y + r * 0.3f), r * 2.0f, IM_COL32(255, 255, 255, static_cast<int>(200 * d.splash)), 0, 2.f * sc);  // a splash ring
    }
    /* the float is a Poke Ball (the Thor: "make the bob itself the Poke Ball"), shaded as a ball lit from the upper left;
       1.0: only when the game's own ball model could not be had (field_ball.cpp) */
    if (!d.ball3d) {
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
  static std::vector<Face> faces;  // 1.0: kept from frame to frame (it was made anew each frame)
  faces.clear();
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

/* 1.0: the water's height where you fish. XD's ground data has no water (it runs flat on over it, the Thor's report of
   12-13), so the float hung at his feet less 2, against the pier's wall at Gateon, and "Cast only facing water" could not
   tell. The water is in the towns' own map models: read from the disc (Dec 14) into a grid of where the water lies open
   and how high (fishing_water_grids.inc), by the room's map model (its resource number's top half, the same in every room
   using that map). A town can have several waters (Agate's stream and its ponds on three terraces, Phenac's canals and
   fountains, Gateon's curved sea): the float sits on the one under it, if it is below his feet and no more than 60 below.
   Elsewhere it still hangs at his feet less 2. The test kit's FISHING WATER buttons can still set one height for a room
   (fish_water.txt), which wins. */
struct WaterGrid {
  uint16_t map;
  float x0, z0;
  uint16_t nx, nz;
  const float* heights;
  uint16_t nHeights;
  const uint8_t* runs;
  uint32_t nRuns;
};
#include "fishing_water_grids.inc"
constexpr float kWaterCell = 4.f;
/* the grid of this map, its cells unpacked once (0: no water, else 1 + its height's index) */
const std::vector<uint8_t>* GridOf(uint32_t map, const WaterGrid** g) {
  static std::vector<std::vector<uint8_t>> cells(sizeof kWaterGrids / sizeof kWaterGrids[0]);
  static std::mutex lock;
  for (size_t k = 0; k < sizeof kWaterGrids / sizeof kWaterGrids[0]; k++) {
    if (kWaterGrids[k].map != map) continue;
    std::lock_guard<std::mutex> l(lock);
    std::vector<uint8_t>& c = cells[k];
    if (c.empty()) {
      c.reserve(size_t(kWaterGrids[k].nx) * kWaterGrids[k].nz);
      for (uint32_t r = 0; r < kWaterGrids[k].nRuns; r++) c.insert(c.end(), kWaterGrids[k].runs[2 * r], kWaterGrids[k].runs[2 * r + 1]);
      c.resize(size_t(kWaterGrids[k].nx) * kWaterGrids[k].nz, 0);
    }
    *g = &kWaterGrids[k];
    return &c;
  }
  return nullptr;
}
/* the water at a point (true), from this map's grid; has: whether the map has a grid at all */
bool GridWater(float x, float z, float* y, bool* has) {
  const WaterGrid* g = nullptr;
  const std::vector<uint8_t>* c = GridOf(PortXD_FloorMapId(), &g);
  *has = c != nullptr;
  if (c == nullptr) return false;
  const int i = static_cast<int>(std::floor((x - g->x0) / kWaterCell)), j = static_cast<int>(std::floor((z - g->z0) / kWaterCell));
  if (i < 0 || j < 0 || i >= g->nx || j >= g->nz) return false;
  const uint8_t v = (*c)[size_t(j) * g->nx + size_t(i)];
  if (v == 0 || v > g->nHeights) return false;
  *y = g->heights[v - 1];
  return true;
}
struct Water {
  uint16_t room;
  float y;
};
std::mutex sWaterLock;
std::vector<Water> sWaterSet;  // the kit's, which win
float sLastWater = 0.f;
bool sHaveLastWater = false;
bool WaterOf(int32_t room, float x, float z, float feet, float* y) {
  {
    std::lock_guard<std::mutex> l(sWaterLock);
    for (const Water& w : sWaterSet)
      if (w.room == room) return *y = w.y, true;
  }
  float wy = 0.f;
  bool has = false;
  if (!GridWater(x, z, &wy, &has) || wy > feet + 0.5f || wy < feet - 60.f) return false;
  *y = wy;
  return true;
}

/* 1.0: the line (the Thor: "the string just stretches and shortens to follow it all"): a real length of line, a chain of
   points from the rod's tip to the float that falls under its own weight and never stretches, only goes slack. Cast, it
   pays out behind the flying float; on the water it gets a little slack and the float floats there, its drift dying at
   once; a bite pulls the float under; hooked, the reel locks and winds in, so the rod's fling drags the float up out of
   the water toward him. Worked a game frame at a time, in four steps. */
struct Line {
  static constexpr int kN = 14;
  V3 p[kN + 1] = {}, q[kN + 1] = {};
  float seg = 0.05f;
  bool started = false, landed = false;
} sLine;
V3 Add(V3 a, V3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
V3 Sub(V3 a, V3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
V3 Scale(V3 a, float k) { return {a.x * k, a.y * k, a.z * k}; }
enum class LineMode { kFly, kWater, kFree };
void LineStep(V3 tip, float dt, float water, LineMode mode, V3 target, float floatY, float reel) {
  Line& l = sLine;
  if (!l.started) {
    for (int i = 0; i <= Line::kN; i++) l.p[i] = l.q[i] = tip;
    l.seg = 0.05f, l.started = true, l.landed = false;
  }
  l.p[0] = tip;
  for (int i = 1; i <= Line::kN; i++) {  // falling, a little air drag
    const V3 v = Scale(Sub(l.p[i], l.q[i]), 0.97f);
    l.q[i] = l.p[i];
    l.p[i] = Add(Add(l.p[i], v), V3{0.f, -60.f * dt * dt, 0.f});
  }
  if (mode == LineMode::kFly) {  // the float in flight: the line pays out behind it
    l.p[Line::kN] = l.q[Line::kN] = target;
    const V3 d = Sub(target, tip);
    l.seg = std::max(l.seg, std::sqrt(Dot(d, d)) / Line::kN * 1.04f);
  } else if (mode == LineMode::kWater) {  // floating: held at the water's top, its drift gone at once
    if (!l.landed) l.landed = true, l.seg *= 1.06f;  // a little slack once it lands
    V3& e = l.p[Line::kN];
    const V3 drift = Sub(e, l.q[Line::kN]);
    e.y = floatY;
    l.q[Line::kN] = Sub(e, Scale(V3{drift.x, 0.f, drift.z}, 0.15f));
  }
  if (reel > 0.f) l.seg = std::max(0.05f, l.seg - reel * dt / Line::kN);
  for (int it = 0; it < 24; it++) {  // never longer than its length (slack is free)
    l.p[0] = tip;
    for (int i = 0; i < Line::kN; i++) {
      const V3 d = Sub(l.p[i + 1], l.p[i]);
      const float len = std::sqrt(Dot(d, d));
      if (len <= l.seg || len < 1e-6f) continue;
      const V3 c = Scale(d, (len - l.seg) / len);
      if (i == 0) l.p[1] = Sub(l.p[1], c);
      else if (i + 1 == Line::kN && mode == LineMode::kFly) l.p[i] = Add(l.p[i], c);
      else if (i + 1 == Line::kN) l.p[i] = Add(l.p[i], Scale(c, 0.8f)), l.p[i + 1] = Sub(l.p[i + 1], Scale(c, 0.2f));
      else l.p[i] = Add(l.p[i], Scale(c, 0.5f)), l.p[i + 1] = Sub(l.p[i + 1], Scale(c, 0.5f));
    }
    if (mode == LineMode::kWater && l.p[Line::kN].y < floatY) l.p[Line::kN].y = floatY;
  }
  for (int i = 1; i < Line::kN; i++)  // the line lies on the water, not under it
    if (l.p[i].y < water) l.p[i].y = water;
}

/* 1.0: the splash (the Thor: "real game splash effects"). Pieces of the game's own Water Gun hit: when the float lands,
   a foam burst, drops flying up and falling back and two rings spreading; while it waits, a ring now and then; at each
   tug of a bite a ring and a few drops; on the catch a bigger burst. They move by the clock, like the line. */
struct SplashBit {
  V3 at{}, v{};
  double born = 0;
  float life = 1, size = 1, grow = 1, alpha = 1;
  int pic = 0;
  bool flat = false, falls = false;
};
struct SplashState {
  std::vector<SplashBit> bits;
  double cast = -1, nextRing = 0, nextTug = 0;
  bool landed = false;
  int phase = 0;
} sSplashSim;
float Rnd() { return static_cast<float>(std::rand() % 1000) / 1000.f; }
void SplashBurst(std::vector<SplashBit>& b, V3 at, float water, double now, float big) {
  b.push_back({V3{at.x, water + 0.6f * big, at.z}, {}, now, 0.45f, 3.2f * big, 1.7f, 0.95f, 0, false, false});
  b.push_back({V3{at.x, water + 0.3f, at.z}, {}, now, 0.7f, 4.5f * big, 1.5f, 0.6f, 1, false, false});
  const int drops = static_cast<int>(5 + 9 * big);
  for (int i = 0; i < drops; i++) {
    const float a = Rnd() * 6.2831853f, out = (2.5f + 4.f * Rnd()) * big, up = (9.f + 9.f * Rnd()) * std::sqrt(big);
    b.push_back({V3{at.x, water + 0.4f, at.z}, V3{std::cos(a) * out, up, std::sin(a) * out}, now + 0.03 * Rnd(), 1.2f, (0.7f + 0.5f * Rnd()) * big, 1.f, 0.9f,
                 Rnd() < 0.4f ? 3 : 2, false, true});
  }
  b.push_back({V3{at.x, water + 0.05f, at.z}, {}, now, 1.1f, 2.0f * big, 4.5f, 0.85f, 4, true, false});
  b.push_back({V3{at.x, water + 0.05f, at.z}, {}, now + 0.18, 1.2f, 1.5f * big, 5.f, 0.7f, 5, true, false});
}
void SplashRing(std::vector<SplashBit>& b, V3 at, float water, double now, float big, float alpha) {
  b.push_back({V3{at.x, water + 0.05f, at.z}, {}, now, 1.3f, 1.2f * big, 4.5f, alpha, 5, true, false});
}
void SplashDrops(std::vector<SplashBit>& b, V3 at, float water, double now, int n) {
  for (int i = 0; i < n; i++) {
    const float a = Rnd() * 6.2831853f, out = 1.5f + 2.f * Rnd();
    b.push_back({V3{at.x, water + 0.3f, at.z}, V3{std::cos(a) * out, 6.f + 5.f * Rnd(), std::sin(a) * out}, now, 1.f, 0.6f + 0.3f * Rnd(), 1.f, 0.85f, 2, false, true});
  }
}
/* the pieces as they are now (the gone ones dropped), for the drawing */
int SpritesOf(std::vector<SplashBit>& bits, double now, Draw::Sprite* out, int most) {
  int n = 0;
  size_t kept = 0;  // 1.0: the live pieces moved up in place (a new list was made each frame)
  for (size_t bi = 0; bi < bits.size(); bi++) {
    const SplashBit b = bits[bi];
    const float t = static_cast<float>(now - b.born);
    if (t > b.life) continue;
    V3 p = b.at;
    if (b.falls) {
      p = V3{b.at.x + b.v.x * t, b.at.y + b.v.y * t - 30.f * t * t, b.at.z + b.v.z * t};
      if (p.y < b.at.y - 0.5f && b.v.y - 60.f * t < 0.f) continue;  // back in the water
    }
    bits[kept++] = b;
    if (t < 0.f || n >= most) continue;
    const float k = t / b.life;
    Draw::Sprite& s = out[n++];
    s.p[0] = p.x, s.p[1] = p.y, s.p[2] = p.z;
    s.size = b.size * (1.f + (b.grow - 1.f) * (1.f - (1.f - k) * (1.f - k)));
    s.alpha = b.alpha * (k < 0.1f ? k / 0.1f : 1.f) * (1.f - k * k);
    s.pic = b.pic, s.flat = b.flat;
  }
  bits.erase(bits.begin() + static_cast<std::ptrdiff_t>(kept), bits.end());
  return n;
}
/* this frame's splash: new pieces from what the float did, the old ones moved on; out to the drawing */
void SplashStep(double now, V3 fl, float water, Draw& d) {
  SplashState& z = sSplashSim;
  if (z.cast != S.startedAt) z = SplashState{}, z.cast = S.startedAt;
  const V3 at{fl.x, water, fl.z};
  if (sLine.landed && !z.landed) SplashBurst(z.bits, at, water, now, 0.75f), z.nextRing = now + 1.4;
  z.landed = sLine.landed;
  if (S.phase != z.phase) {
    if (S.phase == 1) SplashBurst(z.bits, at, water, now, 0.5f), z.nextTug = now + 0.3;
    if (S.phase == 2) SplashBurst(z.bits, at, water, now, 1.25f);
    z.phase = S.phase;
  }
  if (S.phase == 0 && z.landed && now >= z.nextRing) SplashRing(z.bits, at, water, now, 0.9f, 0.55f), z.nextRing = now + 1.5 + 0.6 * Rnd();
  if (S.phase == 1 && now >= z.nextTug) SplashRing(z.bits, at, water, now, 1.1f, 0.75f), SplashDrops(z.bits, at, water, now, 2 + std::rand() % 3), z.nextTug = now + 0.28 + 0.12 * Rnd();
  d.nSpr = SpritesOf(z.bits, now, d.spr, 40);
}

/* where the rod goes this frame (the game's thread, from his hand's last drawn place) */
void Publish() {
  Draw d;
  void* work = peopleGet(HeroG(), HeroI());
  if (S.on && work != nullptr) {
    float back, dip, sway, sink, fly;
    const double now = Now();
    Motion(now, &back, &dip, &sway, &sink, &fly);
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
    const V3 rod = world(RodDir(back, dip, sway));
    constexpr float kRod = 14.f;
    d.tip[0] = d.hand[0] + rod.x * kRod, d.tip[1] = d.hand[1] + rod.y * kRod, d.tip[2] = d.hand[2] + rod.z * kRod;
    const V3 out = world(V3{-1.0f, 0, 20.0f});
    const float bob = S.phase == 0 ? 0.25f * std::sin(static_cast<float>(now - S.startedAt) * 5.f) : 0.f, up = S.phase == 2 ? 1.5f * std::min(1.f, static_cast<float>(now - S.phaseAt) / 0.35f) : 0.f;
    float water = pos[1] - 2.f;
    {
      static int32_t toldRoom = -1;
      const bool known = WaterOf(GSfloorGetCurrent(), d.hand[0] + out.x, d.hand[2] + out.z, pos[1], &water);
      if (toldRoom != GSfloorGetCurrent())
        toldRoom = GSfloorGetCurrent(), std::fprintf(stderr, "[fishing] the water: room 0x%X, map 0x%04X, feet %.1f: %s %.2f\n", static_cast<unsigned>(toldRoom),
                                                     static_cast<unsigned>(PortXD_FloorMapId()), static_cast<double>(pos[1]), known ? "the water at" : "none known, his feet less 2:",
                                                     static_cast<double>(water));
      sLastWater = water, sHaveLastWater = true;
    }
    /* 1.0: the float is the line's end (Line above): flying out on the cast, floating, pulled under by a bite, dragged up
       when hooked */
    {
      const V3 tipv{d.tip[0], d.tip[1], d.tip[2]}, land{d.hand[0] + out.x, water, d.hand[2] + out.z};
      const float t = static_cast<float>(now - S.startedAt);
      static double last = 0;  // the time since the last step, in four parts (the line moves by the clock, not by frames)
      const float kDt = static_cast<float>(std::min(0.1, std::max(0.0, now - last))) / 4.f;
      last = now;
      for (int step = 0; step < 4; step++) {
        if (fly < 1.f) {
          const V3 at = t < 0.40f ? tipv : Add(Add(tipv, Scale(Sub(land, tipv), fly)), V3{0.f, 6.f * std::sin(fly * 3.14159265f), 0.f});
          LineStep(tipv, kDt, water, LineMode::kFly, at, 0.f, 0.f);
        } else if (S.phase == 2) {
          LineStep(tipv, kDt, water, LineMode::kFree, tipv, 0.f, 4.f);
        } else {
          LineStep(tipv, kDt, water, LineMode::kWater, tipv, water + bob - sink * 0.6f, 0.f);
        }
      }
      const V3 e = sLine.p[Line::kN];
      d.fl[0] = e.x, d.fl[1] = e.y, d.fl[2] = e.z;
      (void)up;
      int pw = 0, ph = 0;
      d.splashPics = PortXD_FishSplashPicture(0, &pw, &ph) != nullptr;  // (read once, here on the game's thread)
      if (d.splashPics) SplashStep(now, e, water, d);
    }
    /* 1.0: the game's own Poke Ball as the float, half in the water, its button turned back toward him */
    if (void* ball = PortXD_FishBallModel(); ball != nullptr) {
      /* 1.0: its size between the two the Thor compared (1.6 a dot from Gateon's pier, 4 too big): 2.6 */
      constexpr float kBall = 2.6f;
      float at[3] = {d.fl[0], d.fl[1] - 0.15f, d.fl[2]}, turn[3] = {0.f, rot[1] + 3.14159265f, 0.f}, size[3] = {kBall, kBall, kBall};
      GSmodelSetPosition(ball, at);
      GSmodelSetRotation(ball, turn);
      GSmodelSetScale(ball, size);
      GSmodelSetVisibility(ball, 1);
      d.ball3d = true;
      d.fl[1] += kBall * 0.45f - 0.15f;  // the line ties on at its top
    }
    /* the line's path along the rod (reel, the four guides, the tip) and its hanging part */
    {
      const V3 Z = rod;
      V3 Y{-Z.x * Z.y, 1.f - Z.y * Z.y, -Z.z * Z.y};
      Y = Norm(std::fabs(Y.y) < 1e-3f ? V3{1, 0, 0} : Y);
      const auto on = [&](float y, float z) { return V3{d.hand[0] + Y.x * y + Z.x * z, d.hand[1] + Y.y * y + Z.y * z, d.hand[2] + Y.z * y + Z.z * z}; };
      const float gs[4] = {0.33f, 0.55f, 0.75f, 0.9f};
      const V3 reel = on(-1.3f, 1.5f);
      d.path[0][0] = reel.x, d.path[0][1] = reel.y, d.path[0][2] = reel.z;
      for (int g = 0; g < 4; g++) {
        const V3 q = on(-0.4f - 0.2f * (1.f - gs[g] * 0.55f), 2.3f + (kRod - 2.4f) * gs[g]);
        d.path[g + 1][0] = q.x, d.path[g + 1][1] = q.y, d.path[g + 1][2] = q.z;
      }
      std::copy(d.tip, d.tip + 3, d.path[5]);
      d.ropeN = Line::kN + 1;
      for (int i = 0; i <= Line::kN; i++) d.rope[i][0] = sLine.p[i].x, d.rope[i][1] = sLine.p[i].y, d.rope[i][2] = sLine.p[i].z;
      std::copy(d.fl, d.fl + 3, d.rope[Line::kN]);  // to the float's top
    }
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
    /* 1.0: a stall (the app in the background, a hold-up of a second or more) moves its clocks on: the pose goes on where it
       was, instead of ending because "the page stopped telling" or the pull ran out while nothing ran */
    if (S.lastRun > 0 && now - S.lastRun > 0.5) {
      const double stall = now - S.lastRun;
      S.lastFx += stall, S.phaseAt += stall, S.startedAt += stall;
    }
    S.lastRun = now;
    S.beat = now;
    if (!told && now - S.startedAt > 1.0) {
      told = true;
      std::fprintf(stderr, "[fishing] the arm: the hook ran %d times, %d on his model; his hand at the first pose moved from %.1f %.1f %.1f to %.1f %.1f %.1f\n", sSeen.calls,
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
  if (GSfloorGetCurrent() == room)  // the ball goes back out of sight (in another room it went with its room)
    if (void* ball = PortXD_FishBallModel(); ball != nullptr) GSmodelSetVisibility(ball, 0);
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
    if (v != last) {  // 1.0: only when the answer changes (every 2 s while he moved filled the log all session)
      (void)moved;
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
  bool newRoom = false;
  if (GSfloorGetCurrent() != walkRoom) walkRoom = GSfloorGetCurrent(), walkX = walkZ = 0, std::copy(pos, pos + 3, lastPos), newRoom = true;
  {
    const float dx = pos[0] - lastPos[0], dz = pos[2] - lastPos[2], l = std::sqrt(dx * dx + dz * dz);
    if (l > 0.4f && l < 30.f) walkX = dx / l, walkZ = dz / l;
    if (l > 0.4f) std::copy(pos, pos + 3, lastPos);
  }
  const bool walked = walkX != 0.f || walkZ != 0.f;
  if (walked) fx = walkX, fz = walkZ;
  /* 1.0: water ahead, from the town's water grid (see WaterOf): the points from 6 to 24 units in front of him, where the
     float would land; open water there below his feet. A room with no grid can't tell (the page lets him cast). */
  bool has = false;
  if (newRoom) {  // 1.0: a room with fishing water: the ball's and the splash's files are read now, not at the first cast
    float wy = 0.f;
    bool grid = false;
    pose::GridWater(pos[0], pos[2], &wy, &grid);
    if (grid) PortXD_FishPreload();
  }
  for (float d = 6.f; d <= 24.f; d += 2.f) {
    float wy = 0.f;
    if (pose::GridWater(pos[0] + fx * d, pos[2] + fz * d, &wy, &has) && wy <= pos[1] + 0.5f && wy >= pos[1] - 60.f) {
      std::snprintf(why, sizeof why, "person %u:0x%X at %.0f %.0f %.0f, facing %.2f %.2f (%s): water at %.1f, %.0f ahead (map 0x%04X)", HeroG(), HeroI(), pos[0], pos[1],
                    pos[2], fx, fz, walked ? "as he walked" : "from the data", wy, d, static_cast<unsigned>(PortXD_FloorMapId()));
      return tell(1);
    }
  }
  std::snprintf(why, sizeof why, "person %u:0x%X at %.0f %.0f %.0f, facing %.2f %.2f (%s; data %.2f, model %.2f %.2f): %s (map 0x%04X)", HeroG(), HeroI(), pos[0], pos[1], pos[2],
                fx, fz, walked ? "as he walked" : "from the data", rot[1], mfx, mfz, has ? "no open water ahead" : "this room has no water grid",
                static_cast<unsigned>(PortXD_FloorMapId()));
  return tell(has ? 0 : -1);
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
  if (S.on) {  // another cast with the line still out: cast again (1.0: the swing and the line too)
    S.phase = 0, S.phaseAt = S.startedAt = now, sLine.started = false;
    return;
  }
  /* whether he faces water is the page's to judge (it can be turned off there: ⚙ ▸ MINIGAMES ▸ Cast only facing water), so
     a cast that reaches the game always gets its pose */
  if (sThreadOn && now - S.beat > 1.0) {  // 1.1: its thread went with the room (a battle) without ending: start afresh
    std::fprintf(stderr, "[fishing] cast: the last pose's thread is gone (a battle or a new room); a new one starts\n");
    sThreadOn = false, S.on = false, S.ok = false, S.model = nullptr;
    xd::puppet::legs::SetExtraHook(nullptr);
  }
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
  S.on = true, S.phase = 0, S.phaseAt = S.startedAt = S.beat = now, S.model = nullptr, sLine.started = false;
  S.room = GSfloorGetCurrent(), S.lastRun = S.lastHook = now;
  sThreadOn = Thread(reinterpret_cast<void*>(&PoseThread));
  if (!sThreadOn) S.on = false, xd::puppet::legs::SetExtraHook(nullptr);
}

/* a bite: the "!" over the hero (stream_overlay_minigames.cpp, from the companion's fishing) */
/* the test kit's FISHING WATER: this room's water up or down by dy (from his feet less 2 when it has none yet); clear
   forgets this room's. Returns the room and its height now (has: 0 when it has none). */
extern "C" int PortXD_FishWaterNudge(float dy, int clear, int* room, float* y) {
  using namespace pose;
  const int32_t r = GSfloorGetCurrent();
  if (floordata == nullptr || r == 0) return 0;
  *room = r;
  std::lock_guard<std::mutex> l(sWaterLock);
  auto it = std::find_if(sWaterSet.begin(), sWaterSet.end(), [&](const Water& w) { return w.room == r; });
  if (clear) {
    if (it != sWaterSet.end()) sWaterSet.erase(it);
    *y = 0.f;
    return 1;
  }
  if (it == sWaterSet.end()) {
    float base = 0.f, pos[3] = {};
    if (sHaveLastWater) base = sLastWater;  // where the float last sat
    else {
      if (peopleGet(HeroG(), HeroI()) == nullptr) return 0;
      peopleGetPos(HeroG(), HeroI(), pos);
      base = pos[1] - 2.f;
    }
    sWaterSet.push_back(Water{static_cast<uint16_t>(r), base});
    it = sWaterSet.end() - 1;
  }
  it->y += dy;
  *y = it->y;
  std::fprintf(stderr, "[fishing] the water in room 0x%X: %.2f (the test kit)\n", static_cast<unsigned>(r), static_cast<double>(*y));
  return 1;
}
/* from fish_water.txt at start, and for the kit's list (i: 0.. until it returns 0) */
extern "C" void PortXD_FishWaterSet(int room, float y) {
  using namespace pose;
  std::lock_guard<std::mutex> l(sWaterLock);
  for (Water& w : sWaterSet)
    if (w.room == room) return void(w.y = y);
  sWaterSet.push_back(Water{static_cast<uint16_t>(room), y});
}
extern "C" int PortXD_FishWaterAt(int i, int* room, float* y) {
  using namespace pose;
  std::lock_guard<std::mutex> l(sWaterLock);
  if (i < 0 || i >= static_cast<int>(sWaterSet.size())) return 0;
  *room = sWaterSet[static_cast<size_t>(i)].room, *y = sWaterSet[static_cast<size_t>(i)].y;
  return 1;
}
extern "C" int PortXD_FishWaterHere(float* y) {
  using namespace pose;
  const int32_t r = GSfloorGetCurrent();
  if (floordata == nullptr || r == 0) return 0;
  {
    std::lock_guard<std::mutex> l(sWaterLock);
    for (const Water& w : sWaterSet)
      if (w.room == r) return *y = w.y, 1;
  }
  return 0;
}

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

/* 1.0: splashes anywhere in a room (the town decorations: Wailord rising, blowing and going down), with the fishing splash's
   own pictures, drawn over the picture by their own drawer. kind 0: a big burst and rings (something comes up through the
   water), 1: a spout rising (y is where it starts), 2: rings spreading (something goes down). big: how big (1 the float's). */
namespace pose {
std::mutex sWorldLock;
std::vector<SplashBit> sWorldBits;
void DrawWorldSplash() {
  Draw::Sprite spr[64];
  int n = 0;
  {
    std::lock_guard<std::mutex> l(sWorldLock);
    if (sWorldBits.empty()) return;
    n = SpritesOf(sWorldBits, Now(), spr, 64);
  }
  if (n == 0 || fightIsFight() != 0 || GSfloorIsFloorPushed()) return;
  SplashTextures();  // (1.1: without the disc's pictures the splashes are drawn: DrawSprites)
  float view[3][4], p11 = 0, p00 = 0;
  if (!Camera(view, &p11, &p00)) return;
  float x0 = 0, y0 = 0, sc = 1;
  PortMenu_PictureRect(&x0, &y0, &sc);
  DrawSprites(port_imgui::Background(), view, p11, p00, x0, y0, sc, spr, n);
}
}  // namespace pose

extern "C" void PortXD_WorldSplash(float x, float y, float z, int kind, float big) {
  using namespace pose;
  int w = 0, h = 0;
  PortXD_FishSplashPicture(0, &w, &h);  // (read once, on the caller's thread: the game's; 1.1: drawn splashes without them)
  static bool drawer = false;
  if (!drawer) drawer = true, PortVideo_SetFrameDrawer(&DrawWorldSplash);
  const double now = Now();
  const V3 at{x, y, z};
  std::lock_guard<std::mutex> l(sWorldLock);
  if (sWorldBits.size() > 200) return;
  if (kind == 0) {
    SplashBurst(sWorldBits, at, y, now, big);
  } else if (kind == 1) {
    for (int k = 0; k < 14; k++)
      sWorldBits.push_back({V3{x + (Rnd() - 0.5f) * big * 0.4f, y + k * big * 0.5f, z}, {}, now + 0.04 * k, 1.1f, big * (1.f + 0.15f * k), 1.6f, 0.85f, 1, false, false});
  } else {
    SplashRing(sWorldBits, at, y, now, big, 0.8f);
    SplashRing(sWorldBits, at, y, now + 0.3, big * 0.7f, 0.6f);
  }
}

/* 1.0: open sea in front of the game's camera, for a big scenery Pokemon to come up where the player sees it (Wailord):
   a place min..max units from the camera, near the middle of the picture, over the room's water map's water at least 20
   under the hero (the sea, not a pool), with open water all round it out to "clear" (its body's reach), and 60 plus that
   from the hero. 1: found (x, y the water's, z); 0: none in view now;
   -1: this room has no water map. */
extern "C" int PortXD_SeaInView(float hx, float hy, float hz, float minD, float maxD, float clear, float* ox, float* oy, float* oz) {
  using namespace pose;
  float view[3][4], p11 = 0, p00 = 0;
  if (!Camera(view, &p11, &p00)) return 0;
  float wy = 0;
  bool has = false;
  if (!GridWater(hx, hz, &wy, &has) && !has) return -1;
  /* the camera's place and the way it looks (the view's rows are its axes; it looks down its -z) */
  const float cx = -(view[0][0] * view[0][3] + view[1][0] * view[1][3] + view[2][0] * view[2][3]);
  const float cz = -(view[0][2] * view[0][3] + view[1][2] * view[1][3] + view[2][2] * view[2][3]);
  float fx = -view[2][0], fz = -view[2][2];
  const float fl = std::sqrt(fx * fx + fz * fz);
  if (fl < 1e-3f) return 0;
  fx /= fl, fz /= fl;
  for (float d = minD; d <= maxD; d += 15.f)
    for (const float side : {0.f, -0.2f, 0.2f, -0.35f, 0.35f}) {
      const float x = cx + fx * d - fz * d * side, z = cz + fz * d + fx * d * side;
      if (!GridWater(x, z, &wy, &has) || wy > hy - 20.f || std::hypot(x - hx, z - hz) < 60.f + clear) continue;
      /* (the Thor, 1.0: by a quay it came up through the port's floor) open water all round it, as far as its body
         reaches, at the one sea level: nothing of the port within "clear" of it */
      bool open = true;
      for (int ring = 1; ring <= 2 && open; ring++)
        for (int k = 0; k < 16 && open; k++) {
          const float r = clear * 0.5f * static_cast<float>(ring), a = static_cast<float>(k) * 0.3926991f;
          float ry = 0;
          bool rh = false;
          open = GridWater(x + r * std::cos(a), z + r * std::sin(a), &ry, &rh) && std::fabs(ry - wy) < 1.5f;
        }
      if (!open) continue;
      const float w[3] = {x, wy, z};
      const float vx = view[0][0] * w[0] + view[0][1] * w[1] + view[0][2] * w[2] + view[0][3];
      const float vz = view[2][0] * w[0] + view[2][1] * w[1] + view[2][2] * w[2] + view[2][3];
      if (vz > -1.f || std::fabs(vx * p00 / -vz) > 0.75f) continue;  // in front, and in the middle three quarters across
      *ox = x, *oy = wy, *oz = z;
      return 1;
    }
  return 0;
}
