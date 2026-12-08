/* ORRE DS's routes (0.6.0): new rooms between the towns, walked instead of jumping on the world map.

   A route is a NEW room of the game, made the way a mod makes one (docs/modding/rooms.md): ORRE DS hands the mods' loader a
   built-in data file that adds the room ("floors": a copy of S2_out_2, a small outdoor room with no people, its own pieces
   hidden and the route laid 1500 to the east of them) and a folder with
   the room's recipe (data/routes/route_1.json, built into the program: names of rooms and pieces of the player's own disc)
   and its walkable ground (a flat strip, parts/ground.glb, written here). The game builds the room from the player's disc
   at start-up. The new room comes after every room of the game, so no room of the game changes number.

   Route 1 runs from Gateon Port (south end) to Agate Village (north end). This first version is for testing: the test kit
   warps in, and walking off either end takes you to that town's main entrance. */
#include "data/xd_toc.h"
#include "xd_user_folder.h"

#include <port_disc.h>
#include "xd_xg.h"

#include <data_mods.h>
#include <mods.h>

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

extern const char kRoute1RecipeText[];
extern const unsigned long kRoute1RecipeText_size;

namespace fs = std::filesystem;

extern "C" {
int32_t GSfloorGetCurrent(void);
bool GSfloorIsFloorPushed(void);
uint8_t fightIsFight(void);
int32_t windowGetActiveID(void);
void peopleGetPos(uint32_t groupID, uint32_t peopleID, void* out);
extern void* floordata;
extern int32_t* floordata_number;
bool PortXD_DevGameAction(const char* action);
int32_t DVDConvertPathToEntrynum(const char* path);
}

namespace {

struct RouteVec { float x, y, z; };
constexpr const char* kMod = "orreds_routes";
constexpr float kEnd = 462.f;  // past this (either way along z) the route ends; the canyon runs from z 470 (south) to -470 (north)
constexpr uint32_t kGateon = 0x99, kAgate = 0x84;

/* FloorData (decomp: floorData.h), only as far as needed */
struct FloorRow {
  uint8_t area, kind;
  uint16_t floorID;
  uint32_t mapResID;
  uint32_t gfx, chars, positions, fieldCamera, placeName, preFunc, mainFunc, postFunc, offscreen;
  uint32_t groupID[5];
};

/* 0.6.0 test 2: the route is a copy of S2_out_2, not of the empty test room TEST000 (the warp into a copy of that never
   finished, most likely because it has no script); the copied room's own walls and exits stay where they were, 1500 west
   of the route, out of reach */
constexpr float kRouteX = 1500.f;
float PathX(float z) { return kRouteX + 45.f * std::sin(z / 170.f); }

/* the route's walkable ground: a strip 220 wide along the path, 20 long a step, as glTF (the room builder makes its triangles
   the room's ground; the sand floor drawn on top hides it) */
std::vector<uint8_t> GroundGlb() {
  std::vector<float> v;
  std::vector<uint16_t> idx;
  int rows = 0;
  for (int z = -500; z <= 500; z += 20, rows++) {
    const float c = PathX(static_cast<float>(z));
    v.insert(v.end(), {c - 110.f, -0.3f, static_cast<float>(z), c + 110.f, -0.3f, static_cast<float>(z)});
  }
  for (int k = 0; k + 1 < rows; k++) {
    const uint16_t a = static_cast<uint16_t>(2 * k);
    idx.insert(idx.end(), {a, static_cast<uint16_t>(a + 2), static_cast<uint16_t>(a + 1), static_cast<uint16_t>(a + 1), static_cast<uint16_t>(a + 2),
                           static_cast<uint16_t>(a + 3)});
  }
  float mn[3] = {1e9f, 1e9f, 1e9f}, mx[3] = {-1e9f, -1e9f, -1e9f};
  for (size_t i = 0; i < v.size(); i++) mn[i % 3] = std::min(mn[i % 3], v[i]), mx[i % 3] = std::max(mx[i % 3], v[i]);
  std::vector<uint8_t> bin(v.size() * 4 + idx.size() * 2);
  std::memcpy(bin.data(), v.data(), v.size() * 4);  // glTF is little-endian, as is every machine the port runs on
  std::memcpy(bin.data() + v.size() * 4, idx.data(), idx.size() * 2);
  while (bin.size() % 4) bin.push_back(0);
  char json[1400];
  std::snprintf(json, sizeof json,
                "{\"asset\":{\"version\":\"2.0\"},\"scene\":0,\"scenes\":[{\"nodes\":[0]}],\"nodes\":[{\"mesh\":0}],"
                "\"meshes\":[{\"primitives\":[{\"attributes\":{\"POSITION\":0},\"indices\":1,\"material\":0}]}],"
                "\"materials\":[{\"pbrMetallicRoughness\":{\"baseColorFactor\":[0.87,0.85,0.6,1]}}],\"buffers\":[{\"byteLength\":%zu}],"
                "\"bufferViews\":[{\"buffer\":0,\"byteOffset\":0,\"byteLength\":%zu},{\"buffer\":0,\"byteOffset\":%zu,\"byteLength\":%zu}],"
                "\"accessors\":[{\"bufferView\":0,\"componentType\":5126,\"count\":%zu,\"type\":\"VEC3\",\"min\":[%g,%g,%g],\"max\":[%g,%g,%g]},"
                "{\"bufferView\":1,\"componentType\":5123,\"count\":%zu,\"type\":\"SCALAR\"}]}",
                bin.size(), v.size() * 4, v.size() * 4, idx.size() * 2, v.size() / 3, mn[0], mn[1], mn[2], mx[0], mx[1], mx[2], idx.size());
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

bool WriteIfChanged(const fs::path& p, const void* data, size_t size) {
  {
    std::ifstream in(p, std::ios::binary);
    if (in) {
      std::string old((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
      if (old.size() == size && std::memcmp(old.data(), data, size) == 0) return true;
    }
  }
  std::error_code ec;
  fs::create_directories(p.parent_path(), ec);
  std::ofstream out(p, std::ios::binary | std::ios::trunc);
  out.write(static_cast<const char*>(data), static_cast<std::streamsize>(size));
  return static_cast<bool>(out);
}

uint32_t sRouteFloor = 0;
bool sLooked = false;

/* the route's floor: a new room gets a number above every room of the game (the log's "floordata #4002"), so it is the
   highest; the game's own rooms stay below 0x400. (0.6.0 test 1 looked for an archive group above 5000 instead, and found a
   room of the game: the title screen's demo.) */
uint32_t RouteFloor() {
  if (sLooked || floordata == nullptr || floordata_number == nullptr) return sRouteFloor;
  sLooked = true;
  const FloorRow* rows = static_cast<const FloorRow*>(floordata);
  for (int32_t i = 0; i < *floordata_number; i++)
    if (rows[i].floorID >= 0x400 && rows[i].floorID > sRouteFloor) sRouteFloor = rows[i].floorID;
  std::fprintf(stderr, "[routes] Route 1 is room 0x%X%s\n", static_cast<unsigned>(sRouteFloor), sRouteFloor == 0 ? " (not made: see the [mods] lines)" : "");
  return sRouteFloor;
}

}  // namespace

namespace xd::routes {

/* called while the mods load (mods_boot.cpp): the built-in data file and folder of the routes */
void Prepare(engine::mods::LoadOptions& options, std::vector<engine::mods::DataModFile>& files) {
  if (xd::xg::On()) return;  // XD's rooms only
  const fs::path folder = xd::SettingsFolder() / L"cache" / L"orreds_routes";
  const fs::path room = folder / L"rooms" / L"route_1";
  const std::vector<uint8_t> glb = GroundGlb();
  if (!WriteIfChanged(room / L"room.json", kRoute1RecipeText, kRoute1RecipeText_size) ||
      !WriteIfChanged(room / L"parts" / L"ground.glb", glb.data(), glb.size())) {
    std::fprintf(stderr, "[routes] could not write the routes' files in %s: no routes\n", folder.string().c_str());
    return;
  }
  engine::mods::DataModFile d;
  d.mod = kMod;
  d.builtIn = true;
  d.modName = "ORRE DS routes";
  d.label = "orreds_routes/data/story_rooms.json";
  d.text = "{ \"add\": { \"floors\": { \"route_1\": { \"copy\": \"S2_out_2\" } } } }";
  files.push_back(std::move(d));
  options.builtInFolders[kMod] = folder;
  std::fprintf(stderr, "[routes] Route 1 (Gateon Port to Agate Village) handed to the room builder\n");
}

}  // namespace xd::routes

/* 0.6.0 test 3: before the warp, what the game will need to open the room, in the log: its row's archive groups, their
   names in the archive list (GSfsys.toc, as the game reads it, with the mods' changes) and whether the disc finds each file.
   (Test 2 and 3 never got there: the game kept failing to open a file.) */
extern "C" void PortXD_RouteCheck(void) {
  const uint32_t route = RouteFloor();
  if (route == 0 || floordata == nullptr || floordata_number == nullptr) return;
  const FloorRow* rows = static_cast<const FloorRow*>(floordata);
  const FloorRow* row = nullptr;
  for (int32_t i = 0; i < *floordata_number; i++)
    if (rows[i].floorID == route) row = &rows[i];
  if (row == nullptr) {
    std::fprintf(stderr, "[routes] check: no row for room 0x%X among %d\n", static_cast<unsigned>(route), static_cast<int>(*floordata_number));
    return;
  }
  std::fprintf(stderr, "[routes] check: room 0x%X (row %d of %d): area %u kind %u map 0x%X groups %u %u %u %u %u\n", static_cast<unsigned>(route),
               static_cast<int>(row - rows), static_cast<int>(*floordata_number), row->area, row->kind, static_cast<unsigned>(row->mapResID),
               static_cast<unsigned>(row->groupID[0]), static_cast<unsigned>(row->groupID[1]), static_cast<unsigned>(row->groupID[2]),
               static_cast<unsigned>(row->groupID[3]), static_cast<unsigned>(row->groupID[4]));
  size_t size = 0;
  uint8_t* raw = PortDisc_ReadFile("GSfsys.toc", &size);
  std::vector<uint8_t> toc;
  if (raw != nullptr) toc.assign(raw, raw + size), PortDisc_Free(raw);
  xd::toc::Toc t;
  if (!xd::toc::Read(toc, t)) {
    std::fprintf(stderr, "[routes] check: GSfsys.toc not read (%zu bytes)\n", size);
    return;
  }
  for (uint32_t g : row->groupID) {
    if (g == 0) continue;
    const std::string name = xd::toc::Name(toc, t, g);
    const std::string file = name + ".fsys";
    std::fprintf(stderr, "[routes] check: group %u = \"%s\" (%u groups in the list): disc entry %d\n", static_cast<unsigned>(g), name.c_str(),
                 static_cast<unsigned>(t.count), name.empty() ? -1 : static_cast<int>(DVDConvertPathToEntrynum(file.c_str())));
  }
}

/* the test kit's ROUTE 1: "warp <floor> 0" (0 when the route was not made) */
extern "C" uint32_t PortXD_RouteFloor(void) { return RouteFloor(); }

/* each frame: on the route, walking off an end goes to that town's main entrance (Gateon Port south, Agate Village north) */
extern "C" void PortXD_RoutesFrame(void) {
  static int wait = 0;
  if (wait > 0) {
    wait--;
    return;
  }
  const uint32_t route = RouteFloor();
  if (route == 0 || GSfloorGetCurrent() != static_cast<int32_t>(route)) return;
  if (fightIsFight() != 0 || GSfloorIsFloorPushed() || windowGetActiveID() != 0) return;
  RouteVec p{};
  peopleGetPos(0, 0x64, &p);
  const uint32_t to = p.z > kEnd ? kGateon : p.z < -kEnd ? kAgate : 0;
  if (to == 0) return;
  std::fprintf(stderr, "[routes] Route 1: off the %s end at (%.0f, %.0f): to room 0x%X\n", to == kGateon ? "south" : "north", p.x, p.z, static_cast<unsigned>(to));
  PortXD_DevGameAction(("warp " + std::to_string(to) + " 0").c_str());
  wait = 120;  // the warp takes a moment; ask once
}
