/* XD: DS's routes (0.5.9.1): Route 1, a walk between Gateon Port (south) and Agate Village (north), on the Gateon end by the
   sea, turning into a meadow towards Agate. Settings > Routes (gameplay.routes).

   The route is a NEW room, made the way the 0.9.0 port's mods make theirs (the Safari Zone mod's rooms open on the Thor,
   Dec 9; the earlier tests, before 0.9.0, never managed to open a new room there):
   - a built-in data file adds the floor "route_1", a copy of a small Agate house (M3_houseA_1F: its light, script and text;
     the Safari Zone's rooms are copies of it too);
   - its recipe (rooms/route_1/room.json, written here at start-up into a folder of the player's data, with our own ground
     and sea models) puts the route far north of the house (the house stays where it was, out of sight and out of reach)
     and furnishes it with pieces of the player's own disc: Mt. Battle's cliffs and bushes, the Outskirt Stand's crates, the
     HQ Lab lawn's grass tufts (the pieces the wild grass uses), so nothing of the game is in the program or the APK;
   - its grass parts and Pokemon are orre_ds.json's route_grass (the shore, the meadow), battled as the wild grass is
     (unown_field.cpp, PortXD_RouteGrassRoom);
   - walking off either end takes the hero to that town (each frame here, as the room has no exits of its own there).
   This first version is for testing: the test kit warps in (ROOMS > ROUTE 1) and says where the hero stands, to find the
   place on Gateon's edge where the route will start. */
#include "xd_routes.h"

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
constexpr float kHalf = 110.f;  // half the walkable width
constexpr float kEnd = 488.f;   // past this (either way) the hero leaves for the town at that end
constexpr float kShore = 120.f; // the sea lies east of the route from here south

bool sOn = false;
uint32_t sFloor = 0;
std::string sWhy = "the game has not started yet";  // why there is no Route 1, for the test kit (0.5.9.1)
bool sLeaving = false;

float PathX(float z) { return 45.f * std::sin(z / 170.f); }

/* ---- our own models (glTF 2.0, written here: positions, vertex colours, triangles; unlit, coloured by their corners) ---- */
struct Mesh {
  std::vector<float> pos, col;  // x y z / r g b (0..1)
  std::vector<uint16_t> idx;
};

/* a grid of rows (south-going) by columns (east-going), its triangles facing up */
void Grid(Mesh& m, int rows, int cols) {
  for (int k = 0; k + 1 < rows; k++)
    for (int c = 0; c + 1 < cols; c++) {
      const auto at = [cols](int r, int q) { return static_cast<uint16_t>(r * cols + q); };
      m.idx.insert(m.idx.end(), {at(k, c), at(k + 1, c), at(k, c + 1), at(k, c + 1), at(k + 1, c), at(k + 1, c + 1)});
    }
}

std::vector<uint8_t> Glb(const Mesh& m) {
  std::vector<uint8_t> bin(m.pos.size() * 4 + m.col.size() * 4 + m.idx.size() * 2);
  std::memcpy(bin.data(), m.pos.data(), m.pos.size() * 4);  // glTF is little-endian, as is every machine the port runs on
  std::memcpy(bin.data() + m.pos.size() * 4, m.col.data(), m.col.size() * 4);
  std::memcpy(bin.data() + (m.pos.size() + m.col.size()) * 4, m.idx.data(), m.idx.size() * 2);
  while (bin.size() % 4) bin.push_back(0);
  float mn[3] = {1e9f, 1e9f, 1e9f}, mx[3] = {-1e9f, -1e9f, -1e9f};
  for (size_t i = 0; i < m.pos.size(); i++) mn[i % 3] = std::min(mn[i % 3], m.pos[i]), mx[i % 3] = std::max(mx[i % 3], m.pos[i]);
  const size_t posBytes = m.pos.size() * 4, colBytes = m.col.size() * 4;
  char json[1800];
  std::snprintf(json, sizeof json,
                "{\"asset\":{\"version\":\"2.0\"},\"scene\":0,\"scenes\":[{\"nodes\":[0]}],\"nodes\":[{\"mesh\":0}],"
                "\"meshes\":[{\"primitives\":[{\"attributes\":{\"POSITION\":0,\"COLOR_0\":1},\"indices\":2,\"material\":0}]}],"
                "\"materials\":[{\"pbrMetallicRoughness\":{\"baseColorFactor\":[1,1,1,1]}}],\"buffers\":[{\"byteLength\":%zu}],"
                "\"bufferViews\":[{\"buffer\":0,\"byteOffset\":0,\"byteLength\":%zu},{\"buffer\":0,\"byteOffset\":%zu,\"byteLength\":%zu},"
                "{\"buffer\":0,\"byteOffset\":%zu,\"byteLength\":%zu}],"
                "\"accessors\":[{\"bufferView\":0,\"componentType\":5126,\"count\":%zu,\"type\":\"VEC3\",\"min\":[%g,%g,%g],\"max\":[%g,%g,%g]},"
                "{\"bufferView\":1,\"componentType\":5126,\"count\":%zu,\"type\":\"VEC3\"},"
                "{\"bufferView\":2,\"componentType\":5123,\"count\":%zu,\"type\":\"SCALAR\"}]}",
                bin.size(), posBytes, posBytes, colBytes, posBytes + colBytes, m.idx.size() * 2, m.pos.size() / 3, mn[0], mn[1], mn[2], mx[0], mx[1],
                mx[2], m.col.size() / 3, m.idx.size());
  std::string js = json;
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

float Mix(float a, float b, float t) { return a + (b - a) * std::clamp(t, 0.f, 1.f); }

/* the walkable ground: sand at the Gateon end, grass towards Agate, a lighter path down the middle (its triangles are the
   room's ground: "collide": "mesh") */
std::vector<uint8_t> GroundGlb() {
  Mesh m;
  const float across[] = {-kHalf, -22.f, 0.f, 22.f, kHalf};
  int rows = 0;
  for (int z = -500; z <= 500; z += 20, rows++) {
    const float t = (static_cast<float>(z) - 40.f) / 140.f;  // 0 at z 40 (all grass) .. 1 at z 180 (all sand)
    for (int c = 0; c < 5; c++) {
      const bool path = c >= 1 && c <= 3;
      const float grass[3] = {path ? 0.70f : 0.40f, path ? 0.62f : 0.58f, path ? 0.42f : 0.28f};
      const float sand[3] = {path ? 0.93f : 0.86f, path ? 0.87f : 0.78f, path ? 0.68f : 0.55f};
      m.pos.insert(m.pos.end(), {PathX(static_cast<float>(z)) + across[c], 0.f, static_cast<float>(z)});
      for (int i = 0; i < 3; i++) m.col.push_back(Mix(grass[i], sand[i], t));
    }
  }
  Grid(m, rows, 5);
  return Glb(m);
}

/* the sea east of the shore (no collision: the route's east wall keeps the hero on the sand) */
std::vector<uint8_t> SeaGlb() {
  Mesh m;
  int rows = 0;
  for (int z = static_cast<int>(kShore); z <= 500; z += 20, rows++) {
    const float x = PathX(static_cast<float>(z)) + kHalf;
    const float near = std::clamp((static_cast<float>(z) - kShore) / 60.f, 0.f, 1.f);  // the water starts where the sand does
    m.pos.insert(m.pos.end(), {x, -1.f, static_cast<float>(z), x + 320.f, -1.f, static_cast<float>(z)});
    m.col.insert(m.col.end(), {Mix(0.40f, 0.46f, near), Mix(0.62f, 0.76f, near), Mix(0.45f, 0.82f, near), 0.10f, 0.40f, 0.56f});
  }
  Grid(m, rows, 2);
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
constexpr const char* kLabMap = "8d64621d9c1a8dcefd62ebe33df84250bee09cc1";
constexpr int kTufts[] = {243, 244, 246, 238, 240, 241, 250, 254, 311};

std::string Recipe() {
  sSeed = 0x1D5E01u;  // the same route on every start
  std::vector<std::string> pieces, patches, walls;
  pieces.push_back(R"({ "gltf": "parts/ground.glb", "at": )" + At(0, 0, 0) + R"(, "collide": "mesh" })");
  pieces.push_back(R"({ "gltf": "parts/sea.glb", "at": )" + At(0, 0, 0) + R"(, "collide": "none" })");
  /* Mt. Battle's cliffs along both sides (the east side only north of the shore) */
  for (int z = 470; z >= -470; z -= 70) {
    const float zf = static_cast<float>(z);
    pieces.push_back(R"({ "from": "D2_out", "model": 0, "joint": 84, "at": )" + At(PathX(zf) - kHalf - 45.f - 25.f * Rand01(), -6, zf) +
                     R"(, "turn": )" + Num(-6.f + 12.f * Rand01()) + R"(, "scale": )" + Num(0.33f + 0.05f * Rand01()) + R"(, "group": "cliffs" })");
    if (zf < kShore - 30.f)
      pieces.push_back(R"({ "from": "D2_out", "model": 0, "joint": 84, "at": )" + At(PathX(zf) + kHalf + 40.f + 25.f * Rand01(), -6, zf) +
                       R"(, "turn": )" + Num(-6.f + 12.f * Rand01()) + R"(, "scale": )" + Num(0.33f + 0.05f * Rand01()) + R"(, "group": "cliffs" })");
  }
  /* bushes along the meadow's edges, the lawn's flat green under two of the meadow's patches */
  const int bushes[] = {85, 82, 86, 51};
  for (int i = 0, z = 60; z >= -470; z -= 55, i++) {
    const float zf = static_cast<float>(z), side = (i % 2 == 0) ? -1.f : 1.f;
    pieces.push_back(R"({ "from": "D2_out", "model": 0, "joint": )" + std::to_string(bushes[i % 4]) + R"(, "at": )" +
                     At(PathX(zf) + side * (kHalf - 12.f - 8.f * Rand01()), 0, zf) + R"(, "turn": )" + Num(360.f * Rand01()) +
                     R"(, "scale": 0.9, "group": "bushes" })");
  }
  pieces.push_back(R"({ "from": "D2_out", "model": 1, "joint": 15, "at": )" + At(PathX(-250.f) - 40.f, 1.2f, -250.f) + R"(, "group": "lawn" })");
  pieces.push_back(R"({ "from": "D2_out", "model": 1, "joint": 15, "at": )" + At(PathX(-420.f) + 30.f, 1.2f, -420.f) + R"(, "group": "lawn" })");
  /* crates on the sand, out of the path (they stop the hero) */
  pieces.push_back(R"({ "from": "S1_out", "model": 1, "joint": 139, "at": )" + At(PathX(440.f) - 80.f, 0, 440.f) + R"(, "turn": 20, "group": "cargo", "collide": "box" })");
  pieces.push_back(R"({ "from": "S1_out", "model": 1, "joint": 93, "at": )" + At(PathX(330.f) + 85.f, 0, 330.f) + R"(, "group": "cargo", "collide": "box" })");
  pieces.push_back(R"({ "from": "S1_out", "model": 1, "joint": 145, "at": )" + At(PathX(180.f) - 85.f, 0, 180.f) + R"(, "group": "cargo", "collide": "box" })");
  /* the grass: two kinds of tuft over each patch of route_grass (the patches battled in), from a fixed seed */
  int k = 0;
  for (const xd::orreds::Grass& g : xd::orreds::Current().routeGrass) {
    if (g.route != kRoute) continue;
    for (const xd::orreds::GrassPatch& p : g.patches)
      for (int t = 0; t < 2; t++, k++)
        patches.push_back(R"({ "from": "M5_out", "hash": ")" + std::string(kLabMap) + R"(", "model": 6, "joint": )" + std::to_string(kTufts[k % 9]) +
                          R"(, "circle": [)" + Num(p.x) + ", " + Num(p.z) + ", " + Num(std::max(4.f, p.r - 2.f)) + R"(], "y": )" + Num(p.y) +
                          R"(, "spacing": 9, "jitter": 0.4, "scale": 1.6, "scale_jitter": 0.2, "seed": )" + std::to_string(k + 1) + " }");
  }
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
         ", \"distance\": 150, \"height\": 100, \"rotY\": 0, \"radius\": 1500, \"ratio\": 1, \"angle\": 0, \"pow\": 1, \"blend\": 30, \"fov\": 35 } ]\n}\n";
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
      !WriteIfChanged(room / "parts" / "sea.glb", SeaGlb())) {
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

/* each frame (the developer menu's frame, as the Unown's): off either end of Route 1, on to that town.
   Only once the hero has stood on the route for a moment: while the room loads, the game still gives the hero's old place or
   (0, 0, 0), which lies far past the south end, and a warp sent then, in the middle of the room's loading, left the game black
   and stuck (Thor, Dec 10). */
extern "C" void PortXD_RoutesFrame(void) {
  static int steady = 0;
  if (sFloor == 0 || floordata == nullptr) return;
  if (static_cast<uint32_t>(GSfloorGetCurrent()) != sFloor) {
    sLeaving = false, steady = 0;
    return;
  }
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
