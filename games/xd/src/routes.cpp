/* XD: DS's routes (0.5.9.1): Route 1, a walk between Gateon Port (south) and Agate Village (north), on the Gateon end by the
   sea, turning into a meadow towards Agate. Settings > Routes (gameplay.routes).

   The route is a NEW room, made the way the 0.9.0 port's mods make theirs (the Safari Zone mod's rooms open on the Thor,
   Dec 9; the earlier tests, before 0.9.0, never managed to open a new room there):
   - a built-in data file adds the floor "route_1", a copy of a small Agate house (M3_houseA_1F: its light, script and text;
     the Safari Zone's rooms are copies of it too);
   - its recipe (rooms/route_1/room.json, written here at start-up into a folder of the player's data, with our own ground
     and sea models) puts the route far north of the house (the house stays where it was, out of sight and out of reach)
     and furnishes it with pieces of the player's own disc: Mt. Battle's bushes, the Outskirt Stand's cargo, the HQ Lab
     lawn's grass tufts (the pieces the wild grass uses), so nothing of the game is in the program or the APK;
   - its grass parts and Pokemon are orre_ds.json's route_grass (the shore, the meadow), battled as the wild grass is
     (unown_field.cpp, PortXD_RouteGrassRoom);
   - walking off either end takes the hero to that town (each frame here, as the room has no exits of its own there), and
     once Agate has been visited, Gateon Port's way out leads here instead of to the world map (0.5.9.1, below).
   This first version is for testing: the test kit warps in (ROOMS > ROUTE 1) and says where the hero stands, to find the
   place on Gateon's edge where the route will start. */
#include "xd_routes.h"
#include "xd_locomotion.h"

#include "xd_added_rows.h"
#include "xd_user_folder.h"
#include "xd_xg.h"
#include "orre_ds_data.h"

#include <mods.h>
#include <settings.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

extern "C" {
int32_t GSfloorGetCurrent(void);
bool GSfloorIsFloorPushed(void);
uint8_t fightIsFight(void);
int32_t windowGetActiveID(void);
void peopleGetPos(uint32_t groupID, uint32_t peopleID, void* out);
extern void* floordata;
bool PortXD_DevGameAction(const char* action);
void PortXD_RouteGrassRoom(const char* route, int room);  // unown_field.cpp
int PortXD_PlaceVisited(uint32_t floor);                  // stream_overlay_travel.cpp (0.5.9.1)
uint32_t GSflagGet(uint32_t id);
extern void* floor_event_list;  // the rooms' event zones (relglobal.h), among them the planes that lead out of a room
extern uint32_t* floor_event_list_number;
/* 0.5.9.1: Route 1's shadows */
int32_t heroMoveGetLeader(void);
void heroMoveGetResID(uint32_t* group, uint32_t* id, int32_t member);
struct RtVec { float x, y, z; };
void* peopleGet(uint32_t group, uint32_t id);
void* peopleBiosGetModelPtr(void* work);
void GSmodelIterateList(void (*callback)(struct _GSmodel* model, void* arg), void* arg);
void* GSmodelGetBound(void* model);
void GSboundGetMinMax(void* bound, RtVec* min, RtVec* max, bool scale, bool rot, bool trans, bool ignoreRoot);
void GSmodelSetShadowSurface(struct _GSmodel* model, int32_t count, void* surfaces);
void* floorDataBiosGetCurrentPtr(void);
int32_t floorDataBiosGetShadowReciveNum(void* floor);
uint32_t floorDataBiosGetShadowReciveID(void* floor, uint32_t idx);
uint32_t floorDataBiosGetShadowLightID(void* floor);
int32_t GSfloorGetCurrentFloorGroupID(void);
void* GSresGetResource(uint32_t group, uint32_t id);
void GSresRegisterResource(void* mem, uint32_t group, uint32_t id, void* freeFunc);
}

namespace {

namespace fs = std::filesystem;

constexpr const char* kModId = "xdds_routes";
constexpr const char* kModName = "XD: DS routes";
constexpr const char* kRoute = "route_1";
constexpr const char* kBase = "M3_houseA_1F";
constexpr uint32_t kGateon = 0x99, kAgate = 0x84;  // the towns at its ends, each at its main entrance (0) for now
/* the route's own coordinates: z from 500 (south, Gateon) to -500 (north, Agate) along a gently winding path; in the room
   it lies kOff further north, well away from the house it is a copy of (the house is about 80 across, round 0) */
constexpr float kOff = -1200.f;
constexpr float kHalf = 70.f;  // half the walkable width (0.5.9.1: 110 before; it felt like a canyon, Thor Dec 10)
constexpr float kEnd = 488.f;   // past this (either way) the hero leaves for the town at that end
constexpr float kShore = 120.f; // the sea lies east of the route from here south

bool sOn = false;
uint32_t sFloor = 0;
std::string sWhy = "the game has not started yet";  // why there is no Route 1, for the test kit (0.5.9.1)
bool sLeaving = false;

float PathX(float z) { return 45.f * std::sin(z / 170.f); }

/* ---- our own models (glTF 2.0, written here: positions, vertex colours, triangles; unlit, coloured by their corners) ---- */
struct Mesh {
  std::vector<float> pos, col, uv;  // x y z / r g b (0..1) / u v (only when the model wears a picture)
  std::vector<uint8_t> picture;     // that picture (a PNG): the grain below, or the water's ripples
  std::vector<uint16_t> idx;
};

float Mix(float a, float b, float t) { return a + (b - a) * std::clamp(t, 0.f, 1.f); }

/* a grid of rows (south-going) by columns (east-going), its triangles facing up */
void Grid(Mesh& m, int rows, int cols, int first = 0) {
  for (int k = 0; k + 1 < rows; k++)
    for (int c = 0; c + 1 < cols; c++) {
      const auto at = [cols, first](int r, int q) { return static_cast<uint16_t>(first + r * cols + q); };
      m.idx.insert(m.idx.end(), {at(k, c), at(k + 1, c), at(k, c + 1), at(k, c + 1), at(k + 1, c), at(k + 1, c + 1)});
    }
}

/* 0.5.9.1: a small grain picture (our own, made here: light speckles and short strokes, nearly white) that the ground and the
   banks wear under their corner colours, so the sand and the grass are not one flat colour. A PNG with its data stored
   uncompressed (the rooms' reader takes any PNG). */
uint32_t Crc(const uint8_t* p, size_t n, uint32_t c = 0xFFFFFFFFu) {
  for (size_t i = 0; i < n; i++) {
    c ^= p[i];
    for (int k = 0; k < 8; k++) c = (c >> 1) ^ (0xEDB88320u & (0u - (c & 1u)));
  }
  return c;
}
std::vector<uint8_t> Png(int w, int h, const std::vector<uint8_t>& rgb) {
  std::vector<uint8_t> raw;
  for (int y = 0; y < h; y++) raw.push_back(0), raw.insert(raw.end(), rgb.begin() + y * w * 3, rgb.begin() + (y + 1) * w * 3);
  std::vector<uint8_t> z{0x78, 0x01};
  for (size_t at = 0; at < raw.size();) {
    const size_t n = std::min<size_t>(raw.size() - at, 65535);
    z.push_back(at + n == raw.size() ? 1 : 0);
    z.push_back(static_cast<uint8_t>(n)), z.push_back(static_cast<uint8_t>(n >> 8));
    z.push_back(static_cast<uint8_t>(~n)), z.push_back(static_cast<uint8_t>(~n >> 8));
    z.insert(z.end(), raw.begin() + static_cast<long>(at), raw.begin() + static_cast<long>(at + n));
    at += n;
  }
  uint32_t a = 1, b = 0;
  for (uint8_t v : raw) a = (a + v) % 65521u, b = (b + a) % 65521u;
  for (uint32_t v : {b >> 8, b, a >> 8, a}) z.push_back(static_cast<uint8_t>(v));
  std::vector<uint8_t> out{0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A};
  const auto chunk = [&](const char* type, const std::vector<uint8_t>& d) {
    const uint32_t n = static_cast<uint32_t>(d.size());
    for (int i = 3; i >= 0; i--) out.push_back(static_cast<uint8_t>(n >> (8 * i)));
    const size_t from = out.size();
    out.insert(out.end(), type, type + 4);
    out.insert(out.end(), d.begin(), d.end());
    const uint32_t c = ~Crc(out.data() + from, out.size() - from);
    for (int i = 3; i >= 0; i--) out.push_back(static_cast<uint8_t>(c >> (8 * i)));
  };
  std::vector<uint8_t> hdr;
  for (int v : {w, h})
    for (int i = 3; i >= 0; i--) hdr.push_back(static_cast<uint8_t>(v >> (8 * i)));
  hdr.insert(hdr.end(), {8, 2, 0, 0, 0});  // 8 bits, RGB, no interlacing
  chunk("IHDR", hdr), chunk("IDAT", z), chunk("IEND", {});
  return out;
}
constexpr int kGrain = 64;
std::vector<uint8_t> GrainPng() {
  uint32_t seed = 0x5EED5u;
  const auto rnd = [&seed] { seed ^= seed << 13, seed ^= seed >> 17, seed ^= seed << 5; return static_cast<float>(seed % 10000u) / 10000.f; };
  /* soft blotches at three sizes (each repeats evenly across the picture, so the tiles meet without a seam), then a few specks */
  std::vector<float> v(kGrain * kGrain, 0.f);
  const struct { int cells; float amount; } octaves[] = {{4, 0.09f}, {8, 0.06f}, {16, 0.04f}};
  for (const auto& o : octaves) {
    std::vector<float> g(static_cast<size_t>(o.cells * o.cells));
    for (float& x : g) x = rnd();
    const float cell = static_cast<float>(kGrain) / static_cast<float>(o.cells);
    for (int y = 0; y < kGrain; y++)
      for (int x = 0; x < kGrain; x++) {
        const float fx = static_cast<float>(x) / cell, fy = static_cast<float>(y) / cell;
        const int x0 = static_cast<int>(fx), y0 = static_cast<int>(fy);
        float tx = fx - static_cast<float>(x0), ty = fy - static_cast<float>(y0);
        tx = tx * tx * (3.f - 2.f * tx), ty = ty * ty * (3.f - 2.f * ty);
        const auto at = [&](int i, int j) { return g[static_cast<size_t>((j % o.cells) * o.cells + (i % o.cells))]; };
        const float top = Mix(at(x0, y0), at(x0 + 1, y0), tx), bottom = Mix(at(x0, y0 + 1), at(x0 + 1, y0 + 1), tx);
        v[static_cast<size_t>(y * kGrain + x)] += o.amount * Mix(top, bottom, ty);
      }
  }
  for (int s = 0; s < 150; s++) v[static_cast<size_t>(rnd() * kGrain * kGrain) % v.size()] += rnd() < 0.7f ? -0.07f : 0.05f;
  std::vector<uint8_t> rgb;
  for (float x : v) {
    const uint8_t g = static_cast<uint8_t>(std::clamp(0.84f + x, 0.f, 1.f) * 255.f + 0.5f);
    rgb.insert(rgb.end(), {g, g, g});
  }
  return Png(kGrain, kGrain, rgb);
}

std::vector<uint8_t> Glb(const Mesh& m) {
  const bool grain = !m.uv.empty() && !m.picture.empty();
  const std::vector<uint8_t>& pic = m.picture;
  struct View { size_t at, size; };
  std::vector<uint8_t> bin;
  std::vector<View> views;
  const auto add = [&](const void* p, size_t n) {
    views.push_back({bin.size(), n});
    bin.insert(bin.end(), static_cast<const uint8_t*>(p), static_cast<const uint8_t*>(p) + n);  // glTF is little-endian, as is every machine the port runs on
    while (bin.size() % 4) bin.push_back(0);
  };
  add(m.pos.data(), m.pos.size() * 4);
  add(m.col.data(), m.col.size() * 4);
  add(m.idx.data(), m.idx.size() * 2);
  if (grain) add(m.uv.data(), m.uv.size() * 4), add(pic.data(), pic.size());
  float mn[3] = {1e9f, 1e9f, 1e9f}, mx[3] = {-1e9f, -1e9f, -1e9f};
  for (size_t i = 0; i < m.pos.size(); i++) mn[i % 3] = std::min(mn[i % 3], m.pos[i]), mx[i % 3] = std::max(mx[i % 3], m.pos[i]);
  const auto n = [](size_t v) { return std::to_string(v); };
  const auto f = [](float v) { char b[32]; std::snprintf(b, sizeof b, "%g", static_cast<double>(v)); return std::string(b); };
  std::string js = "{\"asset\":{\"version\":\"2.0\"},\"scene\":0,\"scenes\":[{\"nodes\":[0]}],\"nodes\":[{\"mesh\":0}],"
                   "\"meshes\":[{\"primitives\":[{\"attributes\":{\"POSITION\":0,\"COLOR_0\":1" +
                   std::string(grain ? ",\"TEXCOORD_0\":3" : "") + "},\"indices\":2,\"material\":0}]}],\"materials\":[{\"pbrMetallicRoughness\":{\"baseColorFactor\":[1,1,1,1]" +
                   std::string(grain ? ",\"baseColorTexture\":{\"index\":0}" : "") + "}}],";
  if (grain) js += "\"textures\":[{\"source\":0,\"sampler\":0}],\"samplers\":[{\"wrapS\":10497,\"wrapT\":10497}],\"images\":[{\"bufferView\":4,\"mimeType\":\"image/png\"}],";
  js += "\"buffers\":[{\"byteLength\":" + n(bin.size()) + "}],\"bufferViews\":[";
  for (size_t i = 0; i < views.size(); i++) js += (i ? "," : "") + std::string("{\"buffer\":0,\"byteOffset\":") + n(views[i].at) + ",\"byteLength\":" + n(views[i].size) + "}";
  js += "],\"accessors\":[{\"bufferView\":0,\"componentType\":5126,\"count\":" + n(m.pos.size() / 3) + ",\"type\":\"VEC3\",\"min\":[" + f(mn[0]) + "," + f(mn[1]) + "," +
        f(mn[2]) + "],\"max\":[" + f(mx[0]) + "," + f(mx[1]) + "," + f(mx[2]) + "]},{\"bufferView\":1,\"componentType\":5126,\"count\":" + n(m.col.size() / 3) +
        ",\"type\":\"VEC3\"},{\"bufferView\":2,\"componentType\":5123,\"count\":" + n(m.idx.size()) + ",\"type\":\"SCALAR\"}";
  if (grain) js += ",{\"bufferView\":3,\"componentType\":5126,\"count\":" + n(m.uv.size() / 2) + ",\"type\":\"VEC2\"}";
  js += "]}";
  while (js.size() % 4) js += ' ';
  std::vector<uint8_t> out;
  const auto put32 = [&](uint32_t x) { for (int i = 0; i < 4; i++) out.push_back(static_cast<uint8_t>(x >> (8 * i))); };
  put32(0x46546C67), put32(2), put32(static_cast<uint32_t>(12 + 8 + js.size() + 8 + bin.size()));
  put32(static_cast<uint32_t>(js.size())), put32(0x4E4F534A);
  out.insert(out.end(), js.begin(), js.end());
  put32(static_cast<uint32_t>(bin.size())), put32(0x004E4942);
  out.insert(out.end(), bin.begin(), bin.end());
  return out;
}

constexpr float kGrainSize = 48.f;  // the grain repeats every this many units
void Corner(Mesh& m, float x, float y, float z, const float* rgb) {
  m.pos.insert(m.pos.end(), {x, y, z});
  m.col.insert(m.col.end(), {rgb[0], rgb[1], rgb[2]});
  m.uv.insert(m.uv.end(), {x / kGrainSize, z / kGrainSize});
}
/* past the north end the way climbs into a hill (the camera looks north, so it sees far past that end) */
float Cap(float z) {
  const float k = std::clamp((-560.f - z) / 240.f, 0.f, 1.f);
  return 40.f * k * k * (3.f - 2.f * k);
}
/* how much of the ground is sand at z: 0 at z 40 (all grass) .. 1 at z 180 (all sand) */
float Sandy(float z) { return std::clamp((z - 40.f) / 140.f, 0.f, 1.f); }
void GroundColour(float z, int c, float* out) {
  const bool path = c >= 1 && c <= 3;
  const float grass[3] = {path ? 0.70f : 0.40f, path ? 0.62f : 0.58f, path ? 0.42f : 0.28f};
  const float sand[3] = {path ? 0.93f : 0.86f, path ? 0.87f : 0.78f, path ? 0.68f : 0.55f};
  for (int i = 0; i < 3; i++) out[i] = Mix(grass[i], sand[i], Sandy(z));
}
constexpr float kAcross[] = {-kHalf, -16.f, 0.f, 16.f, kHalf};
void GroundRows(Mesh& m, int from, int to) {
  const int first = static_cast<int>(m.pos.size() / 3);
  int rows = 0;
  for (int z = from; z <= to; z += 20, rows++)
    for (int c = 0; c < 5; c++) {
      float rgb[3];
      GroundColour(static_cast<float>(z), c, rgb);
      Corner(m, PathX(static_cast<float>(z)) + kAcross[c], Cap(static_cast<float>(z)), static_cast<float>(z), rgb);
    }
  Grid(m, rows, 5, first);
}

/* 0.5.9.1: the tall grass's own ground: a darker green patch under each patch of route_grass (the Thor's run: the tufts alone
   were thin, with bare ground between them, so where the grass began didn't show). A disc with a slightly wavy edge, dark
   in the middle and fading toward the meadow's own green at its rim, a little above the ground (not walked on; the ground's own rows sit a touch higher than the path's curve). */
std::vector<uint8_t> GrassBedGlb() {
  Mesh m;
  m.picture = GrainPng();
  int n = 0;
  for (const xd::orreds::Grass& g : xd::orreds::Current().routeGrass) {
    if (g.route != kRoute) continue;
    for (const xd::orreds::GrassPatch& p : g.patches) {
      const float z = p.z - kOff, y = Cap(z) + 0.45f, r = p.r + 2.f, seed = static_cast<float>(n++) * 1.7f;
      const float mid[3] = {0.24f, 0.42f, 0.16f}, rim[3] = {0.33f, 0.52f, 0.22f};
      const uint16_t c = static_cast<uint16_t>(m.pos.size() / 3);
      Corner(m, p.x, y, z, mid);
      constexpr int kRim = 28;
      for (int i = 0; i < kRim; i++) {
        const float a = 6.2831853f * static_cast<float>(i) / kRim, w = r * (1.f + 0.09f * std::sin(3.f * a + seed) + 0.05f * std::sin(7.f * a + seed * 2.f));
        Corner(m, p.x + std::cos(a) * w * 0.55f, y, z + std::sin(a) * w * 0.55f, mid);  // the dark middle reaches half way
        Corner(m, p.x + std::cos(a) * w, y, z + std::sin(a) * w, rim);
      }
      for (int i = 0; i < kRim; i++) {
        const uint16_t in0 = static_cast<uint16_t>(c + 1 + 2 * i), out0 = static_cast<uint16_t>(in0 + 1), in1 = static_cast<uint16_t>(c + 1 + 2 * ((i + 1) % kRim)), out1 = static_cast<uint16_t>(in1 + 1);
        m.idx.insert(m.idx.end(), {c, in1, in0, in0, in1, out1, in0, out1, out0});  // facing up
      }
    }
  }
  /* 0.5.9.1: the tall grass itself, made here (the Thor: the HQ Lab's round tufts read as rows of bushes, "we don't need 50+
     bushes"): clumps of three blades every 3.5 units over each patch, each blade a thin leaning triangle, dark at its foot
     and light at its tip, seen from both sides; 4 to 6 units tall (the hero is about 13) */
  uint32_t rs = 0x2545F491u;
  const auto rnd = [&rs] { rs = rs * 1664525u + 1013904223u; return static_cast<float>(rs >> 8) / 16777216.f; };
  const auto blade = [&](float bx, float by, float bz, float ang, float h, float lean, float w, const float* foot, const float* tip) {
    const uint16_t c = static_cast<uint16_t>(m.pos.size() / 3);
    const float ca = std::cos(ang), sa = std::sin(ang), lx = std::cos(ang + 1.5708f) * lean, lz = std::sin(ang + 1.5708f) * lean;
    Corner(m, bx - ca * w, by, bz - sa * w, foot);
    Corner(m, bx + ca * w, by, bz + sa * w, foot);
    Corner(m, bx + lx, by + h, bz + lz, tip);
    m.idx.insert(m.idx.end(), {c, static_cast<uint16_t>(c + 1), static_cast<uint16_t>(c + 2), c, static_cast<uint16_t>(c + 2), static_cast<uint16_t>(c + 1)});
  };
  for (const xd::orreds::Grass& g : xd::orreds::Current().routeGrass) {
    if (g.route != kRoute) continue;
    for (const xd::orreds::GrassPatch& p : g.patches) {
      const float pz = p.z - kOff, r = p.r;
      for (float z = pz - r; z <= pz + r; z += 3.5f)
        for (float x = p.x - r; x <= p.x + r; x += 3.5f) {
          const float cx = x + (rnd() - 0.5f) * 2.4f, cz = z + (rnd() - 0.5f) * 2.4f;
          if ((cx - p.x) * (cx - p.x) + (cz - pz) * (cz - pz) > r * r) continue;
          const float y = Cap(cz) + 0.1f, base = rnd() * 3.1416f;
          for (int b = 0; b < 3; b++) {
            const float shade = 0.85f + 0.3f * rnd();
            const float foot[3] = {0.16f * shade, 0.34f * shade, 0.11f * shade}, tip[3] = {0.50f * shade, 0.72f * shade, 0.28f * shade};
            blade(cx + (rnd() - 0.5f), y, cz + (rnd() - 0.5f), base + b * 1.05f, 4.f + 2.f * rnd(), (rnd() - 0.5f) * 1.6f, 0.45f + 0.2f * rnd(), foot, tip);
          }
        }
    }
  }
  /* and a few flowers in the meadow, off the path and out of the grass: small white, yellow and pink stars in clusters */
  const float petals[3][3] = {{0.95f, 0.95f, 0.92f}, {0.98f, 0.85f, 0.25f}, {0.95f, 0.55f, 0.70f}};
  for (int n = 0; n < 36; n++) {
    const float z = -460.f + 920.f * rnd(), side = rnd() < 0.5f ? -1.f : 1.f, x = PathX(z) + side * (34.f + 28.f * rnd());
    if (Sandy(z) > 0.3f) continue;
    bool inGrass = false;
    for (const xd::orreds::Grass& g : xd::orreds::Current().routeGrass)
      if (g.route == kRoute)
        for (const xd::orreds::GrassPatch& p : g.patches) inGrass = inGrass || std::hypot(x - p.x, z - (p.z - kOff)) < p.r + 4.f;
    if (inGrass) continue;
    const float* col = petals[n % 3];
    for (int f = 0; f < 5; f++) {
      const float fx = x + (rnd() - 0.5f) * 7.f, fz = z + (rnd() - 0.5f) * 7.f, fy = Cap(fz) + 1.6f + 0.6f * rnd();
      const float stem[3] = {0.25f, 0.45f, 0.18f};
      blade(fx, Cap(fz) + 0.1f, fz, rnd() * 3.14f, fy - Cap(fz), 0.f, 0.15f, stem, stem);
      const uint16_t c = static_cast<uint16_t>(m.pos.size() / 3);
      const float s = 0.95f;
      Corner(m, fx - s, fy, fz, col), Corner(m, fx, fy, fz - s, col), Corner(m, fx + s, fy, fz, col), Corner(m, fx, fy, fz + s, col);
      m.idx.insert(m.idx.end(), {c, static_cast<uint16_t>(c + 3), static_cast<uint16_t>(c + 2), c, static_cast<uint16_t>(c + 2), static_cast<uint16_t>(c + 1)});
    }
  }
  if (m.idx.empty()) {  // no grass on this route: one tiny triangle out of sight, so the model is still a model
    const float g[3] = {0.33f, 0.52f, 0.22f};
    Corner(m, 0, -50, 0, g), Corner(m, 0, -50, 1, g), Corner(m, 1, -50, 0, g);
    m.idx.insert(m.idx.end(), {0, 1, 2});
  }
  return Glb(m);
}

/* the walkable ground: sand at the Gateon end, grass towards Agate, a lighter path down the middle (its triangles are the
   room's ground: "collide": "mesh") */
std::vector<uint8_t> GroundGlb() {
  Mesh m;
  m.picture = GrainPng();
  GroundRows(m, -500, 500);
  return Glb(m);
}

/* 0.5.9.1: the land round the route, to look at only ("collide": "none"; the walls keep the hero on the route): banks rising
   from both edges (grass, darker up the slope, bare earth at the top; low dunes along the shore), and the ground and the
   banks going on past both ends, so the room's black never shows round the route. Before this, Mt. Battle's cliff pieces
   stood there and showed as thin dark slabs with black between them (Thor, Dec 10). */
constexpr float kBankOut[] = {0.f, 10.f, 24.f, 42.f, 64.f, 90.f, 120.f, 160.f, 220.f, 320.f, 460.f, 640.f};
constexpr float kFarSouth = 760.f, kFarNorth = 1100.f;  // how far the land goes past the middle (the hero turns back at 488)
float Bump(float a, float b) { return std::sin(a * 0.071f + b * 0.023f) * std::cos(a * 0.031f - b * 0.057f); }
void BankColour(float z, float up, float* out) {
  const float low[3] = {0.40f, 0.58f, 0.28f}, mid[3] = {0.27f, 0.45f, 0.21f}, top[3] = {0.47f, 0.41f, 0.31f};
  const float dune[3] = {0.86f, 0.78f, 0.55f}, duneGrass[3] = {0.64f, 0.67f, 0.42f}, duneTop[3] = {0.47f, 0.57f, 0.31f};
  const float t = Sandy(z);
  for (int i = 0; i < 3; i++) {
    const float g = up < 0.5f ? Mix(low[i], mid[i], up * 2.f) : Mix(mid[i], top[i], (up - 0.5f) * 2.f);
    const float s = up < 0.5f ? Mix(dune[i], duneGrass[i], up * 2.f) : Mix(duneGrass[i], duneTop[i], (up - 0.5f) * 2.f);
    out[i] = Mix(g, s, t);
  }
}
/* the east side's coast: the land north of it, the sea south of it; it leaves the route's edge at the shore and runs away
   north-east, wavering, so the sea's edge is not one straight line */
float CoastZ(float out) { return kShore - 0.45f * out + 18.f * Bump(out, 3.f); }
void Bank(Mesh& m, float side, float zFrom, float zTo, bool coast) {
  const int first = static_cast<int>(m.pos.size() / 3), cols = static_cast<int>(std::size(kBankOut));
  int rows = 0;
  for (float z = zFrom; z <= zTo + 0.1f; z += 20.f, rows++) {
    const float sandy = Sandy(z);
    /* gentle banks, rising and falling slowly along the route (0.5.9.1: 82 tall with a bump every few rows before: it showed
       as jagged slabs up the west side on the Thor); dunes by the sea are low */
    const float tall = Mix(36.f, 16.f, sandy) + 7.f * Bump(z * 0.22f, side * 40.f);
    for (int c = 0; c < cols; c++) {
      const float out = kBankOut[c], k = std::clamp(out / 120.f, 0.f, 1.f), rise = k * k * (3.f - 2.f * k);
      const float inland = coast ? CoastZ(out) - z : 1000.f;  // how far north of the coast (east side only)
      const float fade = std::clamp(inland / 90.f, 0.f, 1.f);
      float y = std::max(Cap(z), tall * rise * fade);
      y = std::max(y, 0.f);  // never below the route (the sea runs under the east bank)
      if (inland < 0.f && c > 0) y = std::max(-6.f, inland * 0.06f);  // into the sea, under the water
      float rgb[3];
      BankColour(z, std::clamp(rise + 0.08f * Bump(out * 0.5f, z * 0.22f), 0.f, 1.f), rgb);
      if (coast) {  // a strip of sand along the water
        const float beach = 1.f - std::clamp(inland / 50.f, 0.f, 1.f), sand[3] = {0.86f, 0.78f, 0.55f};
        for (int i = 0; i < 3; i++) rgb[i] = Mix(rgb[i], sand[i], beach);
      }
      Corner(m, PathX(z) + side * (kHalf + out), y, z, rgb);
    }
  }
  /* the rows go south and, on the east side, the columns go east, so both face up; the west side's columns go west, so its
     triangles are turned round to face up too */
  const size_t from = m.idx.size();
  Grid(m, rows, cols, first);
  if (side < 0)
    for (size_t i = from; i + 2 < m.idx.size(); i += 3) std::swap(m.idx[i + 1], m.idx[i + 2]);
}
std::vector<uint8_t> LandGlb() {
  Mesh m;
  m.picture = GrainPng();
  GroundRows(m, -static_cast<int>(kFarNorth), -500);  // the ground on past both ends (the walkable part is ground.glb)
  GroundRows(m, 500, static_cast<int>(kFarSouth));
  Bank(m, -1.f, -kFarNorth, kFarSouth, false);  // west, the whole way
  Bank(m, 1.f, -kFarNorth, kShore + 20.f, true);  // east, down to its coast (the sea lies east of the sand)
  return Glb(m);
}

/* 0.5.9.1: the water's ripples (our own picture, made here): soft crossing swells, nearly white, with a few bright glints;
   the waves fit the picture a whole number of times, so the tiles meet without a seam */
std::vector<uint8_t> WavesPng() {
  constexpr int n = 64;
  constexpr float tau = 6.2831853f;
  uint32_t seed = 0xC0A57u;
  const auto rnd = [&seed] { seed ^= seed << 13, seed ^= seed >> 17, seed ^= seed << 5; return static_cast<float>(seed % 10000u) / 10000.f; };
  std::vector<float> v(n * n);
  for (int y = 0; y < n; y++)
    for (int x = 0; x < n; x++) {
      const float u = static_cast<float>(x) / n, w = static_cast<float>(y) / n;
      const float a = std::sin(tau * (2.f * w + 0.35f * std::sin(tau * u)));   // long swells across
      const float b = std::sin(tau * (3.f * u + 2.f * w + 0.25f * std::sin(tau * 2.f * w)));  // shorter ones, slanting
      const float crest = std::max(0.f, a * 0.6f + b * 0.4f);
      v[static_cast<size_t>(y * n + x)] = 0.84f + 0.12f * crest * crest + 0.03f * rnd();
    }
  for (int s = 0; s < 40; s++) v[static_cast<size_t>(rnd() * n * n) % v.size()] = 1.f;  // glints
  std::vector<uint8_t> rgb;
  for (float x : v) {
    const uint8_t g = static_cast<uint8_t>(std::clamp(x, 0.f, 1.f) * 255.f + 0.5f);
    rgb.insert(rgb.end(), {g, g, g});
  }
  return Png(n, n, rgb);
}

/* 0.5.9.1: the sky: a ring far round the route, hazy far land at its foot, pale blue at the horizon, deeper blue above (the
   room has no sky of its own: with the nearer camera the horizon shows, and it was black). Its faces look inward. */
std::vector<uint8_t> SkyGlb() {
  Mesh m;
  constexpr int seg = 48;
  constexpr float cz = -200.f, r = 1150.f;
  static constexpr float ys[] = {-60.f, 6.f, 40.f, 160.f, 420.f, 900.f};
  static constexpr float cs[][3] = {{0.42f, 0.56f, 0.40f}, {0.62f, 0.72f, 0.62f}, {0.80f, 0.88f, 0.94f}, {0.62f, 0.78f, 0.94f}, {0.40f, 0.62f, 0.90f}, {0.30f, 0.50f, 0.84f}};
  constexpr int rows = static_cast<int>(std::size(ys));
  for (int k = 0; k <= seg; k++) {
    const float a = 6.2831853f * static_cast<float>(k) / seg, x = r * std::sin(a), z = cz + r * std::cos(a);
    for (int j = 0; j < rows; j++) m.pos.insert(m.pos.end(), {x, ys[j], z}), m.col.insert(m.col.end(), {cs[j][0], cs[j][1], cs[j][2]});
  }
  /* rows of the grid go round the ring, columns up it; Grid's faces would then look out, so each is turned round to look in */
  Grid(m, seg + 1, rows);
  for (size_t i = 0; i + 2 < m.idx.size(); i += 3) std::swap(m.idx[i + 1], m.idx[i + 2]);
  return Glb(m);
}

/* the sea east of the shore, out to the edge of sight (no collision: the route's east wall keeps the hero on the sand): a white
   line of surf on the sand's edge, clear shallows, then deeper and darker blue further out, all wearing the ripples */
std::vector<uint8_t> SeaGlb() {
  Mesh m;
  m.picture = WavesPng();
  static constexpr float out[] = {0.f, 5.f, 16.f, 70.f, 320.f, 1600.f};
  static constexpr float shade[][3] = {{0.93f, 0.97f, 0.97f}, {0.62f, 0.88f, 0.88f}, {0.38f, 0.78f, 0.84f}, {0.18f, 0.56f, 0.74f}, {0.08f, 0.38f, 0.60f}, {0.05f, 0.28f, 0.48f}};
  constexpr int cols = static_cast<int>(std::size(out));
  int rows = 0;
  for (int z = -static_cast<int>(kFarNorth); z <= static_cast<int>(kFarSouth); z += 20, rows++) {  // it starts under the east bank
    const float zf = static_cast<float>(z), x = PathX(zf) + kHalf;
    for (int c = 0; c < cols; c++) {
      const float px = x + out[c];
      m.pos.insert(m.pos.end(), {px, c == 0 ? -0.6f : -1.f, zf});
      m.col.insert(m.col.end(), {shade[c][0], shade[c][1], shade[c][2]});
      m.uv.insert(m.uv.end(), {px / 60.f, zf / 60.f});
    }
  }
  Grid(m, rows, cols);
  return Glb(m);
}

/* ---- the recipe ---- */
std::string Num(float v) {
  char b[32];
  std::snprintf(b, sizeof b, "%.1f", static_cast<double>(v));
  return b;
}
std::string At(float x, float y, float z) { return "[" + Num(x) + ", " + Num(y) + ", " + Num(z + kOff) + "]"; }

uint32_t sSeed = 0x1D5E01u;
float Rand01() {
  sSeed ^= sSeed << 13, sSeed ^= sSeed >> 17, sSeed ^= sSeed << 5;
  return static_cast<float>(sSeed % 10000u) / 10000.f;
}

/* the HQ Lab lawn's grass tufts (the wild grass's, randomizer/orre_ds_data.cpp: M5_out model 6) */

std::string Recipe() {
  sSeed = 0x1D5E01u;  // the same route on every start
  std::vector<std::string> pieces, patches, walls;
  pieces.push_back(R"({ "gltf": "parts/ground.glb", "at": )" + At(0, 0, 0) + R"(, "collide": "mesh" })");
  pieces.push_back(R"({ "gltf": "parts/grassbed.glb", "at": )" + At(0, 0, 0) + R"(, "collide": "none" })");  // 0.5.9.1
  pieces.push_back(R"({ "gltf": "parts/sea.glb", "at": )" + At(0, 0, 0) + R"(, "collide": "none" })");
  pieces.push_back(R"({ "gltf": "parts/land.glb", "at": )" + At(0, 0, 0) + R"(, "collide": "none" })");  // 0.5.9.1: the banks round it
  pieces.push_back(R"({ "gltf": "parts/sky.glb", "at": )" + At(0, 0, 0) + R"(, "collide": "none" })");    // 0.5.9.1: the sky round it
  /* bushes along the meadow's edges (0.5.9.1: Mt. Battle's cliffs and lawn are gone: the cliffs showed as thin dark slabs and
     the lawn brought its own dark shading; the banks and the grain on the ground stand in for them) */
  const int bushes[] = {85, 82, 86, 51};
  for (int i = 0, z = 60; z >= -470; z -= 55, i++) {
    const float zf = static_cast<float>(z), side = (i % 2 == 0) ? -1.f : 1.f;
    pieces.push_back(R"({ "from": "D2_out", "model": 0, "joint": )" + std::to_string(bushes[i % 4]) + R"(, "at": )" +
                     At(PathX(zf) + side * (kHalf - 12.f - 8.f * Rand01()), 0, zf) + R"(, "turn": )" + Num(360.f * Rand01()) +
                     R"(, "scale": 0.9, "group": "bushes" })");
  }
  /* cargo on the sand, out of the path (it stops the hero): the Outskirt Stand's ship's wheel and its neighbour (0.5.9.1: its
     green bin is gone, it looked out of place) */
  pieces.push_back(R"({ "from": "S1_out", "model": 1, "joint": 139, "at": )" + At(PathX(440.f) - 48.f, 0, 440.f) + R"(, "turn": 20, "group": "cargo", "collide": "box" })");
  pieces.push_back(R"({ "from": "S1_out", "model": 1, "joint": 93, "at": )" + At(PathX(330.f) + 50.f, 0, 330.f) + R"(, "group": "cargo", "collide": "box" })");
  /* the grass: made in GrassBedGlb (0.5.9.1: the HQ Lab's round tufts, 500 of them, read as rows of bushes on the Thor) */
  /* walls: both sides (each stops a hero on the route's side), and across both ends just past where the hero leaves */
  const auto wall = [&](float x0, float z0, float x1, float z1) {
    walls.push_back(R"({ "line": [)" + Num(x0) + ", " + Num(z0 + kOff) + ", " + Num(x1) + ", " + Num(z1 + kOff) + R"(], "y": -2, "height": 40 })");
  };
  for (int z = -500; z < 500; z += 40) {
    const float a = static_cast<float>(z), b = static_cast<float>(z + 40);
    wall(PathX(a) - kHalf, a, PathX(b) - kHalf, b);  // west side, going south: stops a hero east of it
    wall(PathX(b) + kHalf, b, PathX(a) + kHalf, a);  // east side, going north: stops a hero west of it
  }
  wall(PathX(505.f) - kHalf, 505.f, PathX(505.f) + kHalf, 505.f);      // the south end, going east: stops a hero north of it
  wall(PathX(-505.f) + kHalf, -505.f, PathX(-505.f) - kHalf, -505.f);  // the north end, going west: stops a hero south of it

  const auto list = [](const std::vector<std::string>& v) {
    std::string s;
    for (size_t i = 0; i < v.size(); i++) s += (i ? ",\n    " : "\n    ") + v[i];
    return s + "\n  ";
  };
  return std::string("{\n  \"format\": \"xd-room\", \"version\": 1,\n  \"name\": \"") + kRoute + "\",\n  \"base\": \"" + kBase + "\",\n" +
         "  \"pieces\": [" + list(pieces) + "],\n" +
         "  \"patches\": [" + list(patches) + "],\n" +
         "  \"walls\": { \"add\": [" + list(walls) + "] },\n" +
         "  \"entrances\": [ { \"x\": " + Num(PathX(470.f)) + ", \"y\": 0, \"z\": " + Num(470.f + kOff) + ", \"angle\": 0 }, { \"x\": " +
         Num(PathX(-470.f)) + ", \"y\": 0, \"z\": " + Num(-470.f + kOff) + ", \"angle\": 180 } ],\n" +
         "  \"camera\": [ { \"kind\": 0, \"x\": 0, \"y\": 0, \"z\": " + Num(kOff) +
         ", \"distance\": 110, \"height\": 55, \"rotY\": 0, \"radius\": 1500, \"ratio\": 1, \"angle\": 0, \"pow\": 1, \"blend\": 30, \"fov\": 35 } ]\n}\n";
}

bool WriteIfChanged(const fs::path& file, const std::string& text) {
  std::error_code ec;
  fs::create_directories(file.parent_path(), ec);
  {
    std::ifstream in(file, std::ios::binary);
    if (in) {
      const std::string old((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
      if (old == text) return true;
    }
  }
  const fs::path tmp = file.string() + ".tmp";
  {
    std::ofstream out(tmp, std::ios::binary | std::ios::trunc);
    if (!out || !out.write(text.data(), static_cast<std::streamsize>(text.size()))) return false;
  }
  fs::rename(tmp, file, ec);
  return !ec;
}
bool WriteIfChanged(const fs::path& file, const std::vector<uint8_t>& bytes) {
  return WriteIfChanged(file, std::string(bytes.begin(), bytes.end()));
}

bool Wanted() {
  if (xd::xg::On()) return false;
  const auto& reg = engine::settings::Global();
  /* 1.0: Route 1 waits for the first update. Until then it is there only with the developer menu on (the secret unlock),
     for testing: for everyone else the setting is hidden and Gateon Port's exit leads to the world map as in the game */
  if (reg.Find("system.dev_menu") == engine::settings::kNoSetting || !reg.Bool("system.dev_menu").Get()) return false;
  return reg.Find("gameplay.routes") != engine::settings::kNoSetting && reg.Bool("gameplay.routes").Get();
}

}  // namespace

namespace xd::routes {

void Prepare(engine::mods::LoadOptions& options) {
  sOn = false, sFloor = 0;
  if (!Wanted()) {
    sWhy = xd::xg::On() ? "this is Pokemon XG" : "Settings > Routes is off (turn it on and restart the game)";
    std::fprintf(stderr, "[routes] Routes are off (Settings > Routes, or Pokemon XG): no Route 1\n");
    return;
  }
  const fs::path folder = xd::SettingsFolder() / "xdds_routes";
  const fs::path room = folder / "rooms" / kRoute;
  const std::string recipe = Recipe();
  if (!WriteIfChanged(room / "room.json", recipe) || !WriteIfChanged(room / "parts" / "ground.glb", GroundGlb()) ||
      !WriteIfChanged(room / "parts" / "grassbed.glb", GrassBedGlb()) ||
      !WriteIfChanged(room / "parts" / "sea.glb", SeaGlb()) || !WriteIfChanged(room / "parts" / "land.glb", LandGlb()) || !WriteIfChanged(room / "parts" / "sky.glb", SkyGlb())) {
    sWhy = "its files could not be written to the game's data folder";
    std::fprintf(stderr, "[routes] Route 1's files could not be written to %s: no Route 1\n", folder.string().c_str());
    return;
  }
  options.builtInFolders[kModId] = folder;
  sOn = true;
  std::fprintf(stderr, "[routes] Route 1: its recipe (%zu bytes) and models are ready in %s\n", recipe.size(), folder.string().c_str());
}

void AddData(std::vector<engine::mods::DataModFile>& out) {
  if (!sOn) return;
  engine::mods::DataModFile d;
  d.mod = kModId;
  d.modName = kModName;
  d.label = "xdds_routes/data/routes.json";
  d.builtIn = true;
  d.text = std::string("{ \"add\": { \"floors\": { \"") + kRoute + "\": { \"copy\": \"" + kBase + "\" } } } }";
  out.push_back(std::move(d));
}

void AfterLoad() {
  if (!sOn) return;
  for (const engine::mods::AddedRow& r : xd::added::Rows())
    if (r.table == "floordata" && r.mod == kModId && r.key == kRoute) sFloor = r.id;
  if (sFloor == 0) {
    sWhy = "its room could not be made (the mods' messages in the session export say why)";
    std::fprintf(stderr, "[routes] Route 1's room was not made (see the mods' messages above): no Route 1\n");
    return;
  }
  std::fprintf(stderr, "[routes] Route 1 is room 0x%X (a copy of %s); Gateon Port 0x%X to the south, Agate Village 0x%X to the north\n",
               static_cast<unsigned>(sFloor), kBase, static_cast<unsigned>(kGateon), static_cast<unsigned>(kAgate));
  PortXD_RouteGrassRoom(kRoute, static_cast<int>(sFloor));
}

}  // namespace xd::routes

extern "C" uint32_t PortXD_RouteFloor(void) { return sFloor; }
extern "C" const char* PortXD_RouteWhy(void) { return sWhy.c_str(); }  // the test kit (0.5.9.1)

/* where the hero stands, for the test kit: "room 0x99 at (x, y, z)" (and in the log) */
extern "C" void PortXD_RouteWhere(char* out, size_t size) {
  struct { float x, y, z; } p{};
  const int32_t room = floordata != nullptr ? GSfloorGetCurrent() : 0;
  if (room != 0) peopleGetPos(0, 0x64, &p);
  std::snprintf(out, size, "room 0x%X at (%.1f, %.1f, %.1f)%s", static_cast<unsigned>(room), static_cast<double>(p.x), static_cast<double>(p.y),
                static_cast<double>(p.z), room != 0 && static_cast<uint32_t>(room) == sFloor ? " (Route 1)" : "");
  std::fprintf(stderr, "[routes] the hero stands in %s\n", out);
}

/* ---- 0.5.9.1: Gateon Port's way out leads to Route 1 ----
   Once Agate Village has been visited (its world-map place marked visited, or the story past the Agate elder, as the
   companion's Gen 3 trade counts Gateon), walking out of Gateon Port goes to Route 1's south end instead of to the world
   map; before that it stays the world map's (the story's road to the Outskirt Stand and Phenac). The world map is still
   one walk away: Route 1's north end is Agate, a place on it. The change is the game's own exit rows of Gateon, set in
   memory while the hero is in Gateon (the rows a mod room's "exits" writes: script 0x05960004 with the room, entrance,
   and 1 for a room or 0 for the world map), and put back as they were when the switch is off or Agate not yet visited. */
struct EventRow {
  uint8_t type, pad;
  uint16_t floor;
  uint32_t arg, script, args[4];
};
static_assert(sizeof(EventRow) == 0x1C, "floor_event_list rows are 0x1C bytes");
constexpr uint32_t kWorldMap = 0x38E, kLeaveScript = 0x05960004u;
bool AgateVisited() {
  static bool seen = false;  // once seen, for this run (the story keeps it from then on anyway)
  seen = seen || GSflagGet(0x3C4) >= 270 || PortXD_PlaceVisited(kAgate) != 0;
  return seen;
}
void GateonWayOut(bool toRoute) {
  if (floor_event_list == nullptr || floor_event_list_number == nullptr) return;
  auto* rows = static_cast<EventRow*>(floor_event_list);
  int changed = 0, found = 0;
  for (uint32_t i = 0; i < *floor_event_list_number; i++) {
    EventRow& e = rows[i];
    if (e.floor != kGateon || e.type != 1 || e.script != kLeaveScript) continue;
    const bool worldMapRow = e.args[0] == kWorldMap && e.args[2] == 0, routeRow = e.args[0] == sFloor && e.args[2] == 1;  // no row of the game leads to our room
    found += worldMapRow || routeRow;
    if (toRoute && worldMapRow) e.args[0] = sFloor, e.args[1] = 0, e.args[2] = 1, changed++;  // Route 1's south end (its entrance 0)
    else if (!toRoute && routeRow) e.args[0] = kWorldMap, e.args[1] = 0, e.args[2] = 0, changed++;
  }
  static bool told = false;
  if (changed != 0) std::fprintf(stderr, "[routes] Gateon Port's way out now leads to %s (%d exit row(s))\n", toRoute ? "Route 1" : "the world map", changed);
  else if (found == 0 && !told) std::fprintf(stderr, "[routes] Gateon Port has no world-map exit row of the kind expected: its way out stays the world map's\n");
  told = told || found == 0;
}

/* each frame (the developer menu's frame, as the Unown's): off either end of Route 1, on to that town.
   Only once the hero has stood on the route for a moment: while the room loads, the game still gives the hero's old place or
   (0, 0, 0), which lies far past the south end, and a warp sent then, in the middle of the room's loading, left the game black
   and stuck (Thor, Dec 10). */
/* 0.5.9.1: shadows on Route 1. The Thor's run showed no shadow under the hero or his Pokemon anywhere on the route, while
   Gateon Port had them. A character's shadow is drawn onto the model the room's data names as its ground (people.cpp,
   _peopleUpdateShadows: the floor's "shadow receive" model for the walk layer he stands on). Route 1 is made on a small
   Agate house, whose data still names the house's own floor model: hidden here, so the shadow fell on nothing. On Route 1
   each frame, right after the game has chosen it, the hero's and his Pokemon's shadow ground is set to the route's own map
   (the room's widest model), before the game draws the shadows. What the room's data says goes to the log once a visit. */
namespace {
struct _GSmodel* sGround = nullptr;
/* the room's shadow ground ids that named nothing, now naming the route's map (taken back when it goes) */
uint32_t sLent[8] = {}, sLentGroup = 0;
int sLentN = 0;
void FindGround(struct _GSmodel* m, void* arg) {
  RtVec mn{}, mx{};
  GSboundGetMinMax(GSmodelGetBound(m), &mn, &mx, false, false, false, false);
  const float w = std::max(mx.x - mn.x, mx.z - mn.z);
  auto* best = static_cast<std::pair<struct _GSmodel*, float>*>(arg);
  if (w > best->second) *best = {m, w};
}
void ShadowHook(struct _GSmodel* model) {
  if (sGround == nullptr || model == sGround || fightIsFight() != 0) return;
  uint32_t hg = 0, hid = 0;
  heroMoveGetResID(&hg, &hid, heroMoveGetLeader());  // the person the player walks as (not always 0x64)
  for (const uint32_t id : {hid, 0x64u, 0x65u, 0x68u, 0x69u}) {  // the hero, then the Pokemon that walk with him
    if (id == 0) continue;
    void* work = peopleGet(id == hid ? hg : 0u, id);
    if (work != nullptr && peopleBiosGetModelPtr(work) == static_cast<void*>(model)) {
      GSmodelSetShadowSurface(model, 1, &sGround);
      return;
    }
  }
}
void ShadowsOn() {
  std::pair<struct _GSmodel*, float> best{nullptr, 0.f};
  GSmodelIterateList(&FindGround, &best);
  if (best.first == nullptr || best.second < 300.f) {
    std::fprintf(stderr, "[routes] Route 1's shadows: no model as wide as the route (widest %.0f): left as they are\n", static_cast<double>(best.second));
    return;
  }
  sGround = best.first;
  const bool hooked = xd::puppet::legs::SetExtraHook(&ShadowHook, 1);
  void* floor = floorDataBiosGetCurrentPtr();
  const int32_t n = floor != nullptr ? floorDataBiosGetShadowReciveNum(floor) : -1;
  std::string ids;
  /* the Thor's report of 12-12: "light 0x0, 1 ground model: 0x1901001 (none)": the house's own floor id names nothing on
     Route 1, so each frame the game gave the shadows no ground at all (after my hook, it seems). Now the route's map is
     registered under that id, so the game's own shadow code finds it (the light: with none named, the game uses its own
     light from above the hero, as in other rooms) */
  sLentGroup = static_cast<uint32_t>(GSfloorGetCurrentFloorGroupID()), sLentN = 0;
  for (int32_t i = 0; i < n && i < 8; i++) {
    const uint32_t id = floorDataBiosGetShadowReciveID(floor, static_cast<uint32_t>(i));
    if (id != 0 && GSresGetResource(sLentGroup, id) == nullptr) {
      GSresRegisterResource(sGround, sLentGroup, id, nullptr);
      sLent[sLentN++] = id;
    }
    void* r = GSresGetResource(static_cast<uint32_t>(GSfloorGetCurrentFloorGroupID()), id);
    char b[64];
    std::snprintf(b, sizeof b, " 0x%X%s", static_cast<unsigned>(id), r == static_cast<void*>(sGround) ? " (the route's map)" : r == nullptr ? " (none)" : " (another model)");
    ids += b;
  }
  std::fprintf(stderr, "[routes] Route 1's shadows: onto the route's map (%.0f wide)%s; the room's data: light 0x%X, %d ground model(s):%s\n",
               static_cast<double>(best.second), hooked ? "" : " (this build has no hook after the animation: not done)",
               static_cast<unsigned>(floor != nullptr ? floorDataBiosGetShadowLightID(floor) : 0), static_cast<int>(n), ids.c_str());
}
void ShadowsOff() {
  if (sGround == nullptr) return;
  for (int i = 0; i < sLentN; i++)  // taken back (the map may go with a battle or the room)
    if (GSresGetResource(sLentGroup, sLent[i]) == static_cast<void*>(sGround)) GSresRegisterResource(nullptr, sLentGroup, sLent[i], nullptr);
  sLentN = 0;
  sGround = nullptr;
  xd::puppet::legs::SetExtraHook(nullptr, 1);
}
}  // namespace

extern "C" void PortXD_RoutesFrame(void) {
  static int steady = 0, tick = 0;
  if (sFloor == 0 || floordata == nullptr) return;
  if (static_cast<uint32_t>(GSfloorGetCurrent()) == kGateon && ++tick % 30 == 1) GateonWayOut(AgateVisited());  // 0.5.9.1
  if (static_cast<uint32_t>(GSfloorGetCurrent()) != sFloor) {
    sLeaving = false, steady = 0;
    ShadowsOff();
    return;
  }
  if (fightIsFight() != 0 || GSfloorIsFloorPushed()) ShadowsOff();  // a battle may load the room again: found anew after it
  else if (sGround == nullptr && steady >= 1) ShadowsOn();
  if (sLeaving || fightIsFight() != 0 || windowGetActiveID() != 0 || GSfloorIsFloorPushed()) return;
  struct { float x, y, z; } p{};
  peopleGetPos(0, 0x64, &p);
  const float z = p.z - kOff;
  if (steady < 30) {  // half a second standing inside the route first
    const bool on = std::fabs(z) < kEnd - 8.f && std::fabs(p.x - PathX(z)) < kHalf + 10.f;
    steady = on ? steady + 1 : 0;
    if (steady == 30) std::fprintf(stderr, "[routes] Route 1: the hero stands on it at (%.0f, %.0f, %.0f)\n", static_cast<double>(p.x), static_cast<double>(p.y), static_cast<double>(p.z));
    return;
  }
  const uint32_t to = z > kEnd ? kGateon : z < -kEnd ? kAgate : 0;
  if (to == 0) return;
  sLeaving = PortXD_DevGameAction(("warp " + std::to_string(to) + " 0").c_str());
  std::fprintf(stderr, "[routes] Route 1: off the %s end at (%.0f, %.0f): on to room 0x%X%s\n", to == kGateon ? "south" : "north",
               static_cast<double>(p.x), static_cast<double>(p.z), static_cast<unsigned>(to), sLeaving ? "" : " (not sent)");
}
