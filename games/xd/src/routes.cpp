/* SHELVED (Dec 2026): this file is NOT built (it is left out of games/xd/CMakeLists.txt) and nothing calls it.
   Kept for future route work. To bring it back: add it to the source list, the dev_menu include property and the
   route_1.json embed again, call AddRoutes from mods_boot.cpp and PortXD_RoutesFrame from dev_menu.cpp. */
/* ORRE DS's routes (0.6.0): new rooms between the towns, walked instead of jumping on the world map.

   A route is built over one of the game's unused rooms, in place, the way ORRE DS's wild grass changes its rooms (the path
   that works on the Thor): the last of the developers' empty test rooms, TEST004 (a floor no player ever reaches) is rebuilt at start-up
   from a recipe (data/routes/route_1.json, built into the program: names of rooms and pieces of the player's own disc) plus
   a walkable ground strip made here (parts/ground.glb). No room is added and no room changes number, so saves are not
   touched. (Tests 1-3 added a NEW room the way a mod does; the game never managed to open its new archive on the Thor.)

   The test room keeps its own entrance and camera: on arrival the hero is put at the route's south end.

   Route 1 runs from Gateon Port (south end) to Agate Village (north end). This first version is for testing: the test kit
   warps in, and walking off either end takes you to that town's main entrance. */
#include "data/xd_toc.h"
#include "xd_user_folder.h"

#include <port_disc.h>
#include "xd_xg.h"

#include "data/xd_room_lib.h"

#include <game/pxdvs/app/floor/floorData.h>

#include <mods.h>

#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

extern const char kRoute1RecipeText[];
extern const unsigned long kRoute1RecipeText_size;

extern "C" {
int32_t GSfloorGetCurrent(void);
bool GSfloorIsFloorPushed(void);
uint8_t fightIsFight(void);
int32_t windowGetActiveID(void);
void peopleGetPos(uint32_t groupID, uint32_t peopleID, void* out);
void peopleSetPos(uint32_t groupID, uint32_t peopleID, void* pos);
extern void* floordata;
extern int32_t* floordata_number;
bool PortXD_DevGameAction(const char* action);
int32_t DVDConvertPathToEntrynum(const char* path);
}

namespace {

struct RouteVec { float x, y, z; };
constexpr float kEnd = 462.f;  // past this (either way along z) the route ends; the canyon runs from z 470 (south) to -470 (north)
constexpr uint32_t kGateon = 0x99, kAgate = 0x84;

using FloorRow = FloorData;  // decomp: floorData.h (the port's own layout of the rows)

constexpr float kRouteX = 0.f;
constexpr const char* kRouteRoom = "TEST004";  // the unused room the route is built over (0.6.0 test 5: not TEST000, which the
                                               // game may read at start-up: test 4 crashed while booting)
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

uint32_t sRouteFloor = 0;
bool sLooked = false;

/* the archive list as the game reads it (GSfsys.toc): group number -> archive name */
bool ReadToc(std::vector<uint8_t>& bytes, xd::toc::Toc& t) {
  size_t size = 0;
  uint8_t* raw = PortDisc_ReadFile("GSfsys.toc", &size);
  if (raw == nullptr) return false;
  bytes.assign(raw, raw + size);
  PortDisc_Free(raw);
  return xd::toc::Read(bytes, t);
}

bool sBuilt = false;

/* the route's floor: the room whose archive is TEST000 */
uint32_t RouteFloor() {
  if (!sBuilt) return 0;
  if (sLooked || floordata == nullptr || floordata_number == nullptr) return sRouteFloor;
  sLooked = true;
  std::vector<uint8_t> bytes;
  xd::toc::Toc t;
  if (!ReadToc(bytes, t)) {
    std::fprintf(stderr, "[routes] the archive list could not be read: no Route 1\n");
    return 0;
  }
  const FloorRow* rows = static_cast<const FloorRow*>(floordata);
  for (int32_t i = 0; i < *floordata_number && sRouteFloor == 0; i++)
    if (rows[i].groupID[0] != 0 && xd::toc::Name(bytes, t, rows[i].groupID[0]) == kRouteRoom) sRouteFloor = rows[i].floorID;
  std::fprintf(stderr, "[routes] Route 1 is room 0x%X (%s)%s\n", static_cast<unsigned>(sRouteFloor), kRouteRoom, sRouteFloor == 0 ? ": the game has no such room" : "");
  return sRouteFloor;
}

}  // namespace

namespace xd::routes {

/* called after the mods load (mods_boot.cpp, next to the wild grass): TEST000.fsys rebuilt as Route 1 */
/* Routes are shelved for a later update (0.6.0): the developers' test rooms load with no control of the player, a new room's
   archive was never opened on the Thor, and the usable unused rooms (Realgam's outside, the Pyrite Cave) need the route
   trimmed under the room size limit. See the project's routes-research notes. Off: no room is rebuilt. */
constexpr bool kRoutesOn = false;

void AddRoutes(engine::mods::LoadResult& result, const engine::mods::DiscView& disc) {
  if (!kRoutesOn) return;
  if (xd::xg::On()) return;  // XD's rooms only
  const std::string file = xd::rooms::FindArchiveFile(disc.files, kRouteRoom);
  if (file.empty()) {
    std::fprintf(stderr, "[routes] the disc has no %s.fsys: no Route 1\n", kRouteRoom);
    return;
  }
  for (const engine::mods::Replacement& r : result.files)
    if (r.discPath == file) {
      std::fprintf(stderr, "[routes] a mod changes %s: no Route 1\n", file.c_str());
      return;
    }
  const std::vector<uint8_t> glb = GroundGlb();
  const auto read = [&](const std::string& path, std::vector<uint8_t>& out) { return disc.read && disc.read(path, out); };
  const auto part = [&](const std::string& path, std::vector<uint8_t>& out) {
    if (path != "parts/ground.glb") return false;
    out = glb;
    return true;
  };
  std::fprintf(stderr, "[routes] Route 1: building over %s\n", file.c_str());
  const auto t0 = std::chrono::steady_clock::now();
  xd::rooms::BuiltRoom room;
  if (!xd::rooms::BuildRoom(std::string(kRoute1RecipeText, kRoute1RecipeText_size), kRouteRoom, read, disc.files, room, part)) {
    for (const std::string& why : room.problems) std::fprintf(stderr, "[routes] Route 1: %s\n", why.c_str());
    std::fprintf(stderr, "[routes] Route 1 could not be made\n");
    return;
  }
  const long long ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0).count();
  std::fprintf(stderr, "[routes] Route 1 (Gateon Port to Agate Village) built over %s: %d pieces, %zu KB, %lld ms\n", file.c_str(), room.out.pieces,
               room.archive.size() >> 10, ms);
  engine::mods::Replacement r;
  r.discPath = file;
  r.data = std::move(room.archive);
  r.rebuilt = true;
  r.from = "ORRE DS routes";
  result.files.push_back(std::move(r));
  sBuilt = true;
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
  if (!xd::routes::kRoutesOn) return;  // shelved: and the floors are not up yet on the first frames, so nothing here may ask for them
  static int wait = 0;
  if (wait > 0) {
    wait--;
    return;
  }
  static int32_t lastFloor = -1;
  static int arrive = 0;
  const uint32_t route = RouteFloor();
  if (route == 0) return;  // no Route 1 room built: nothing to watch
  const int32_t cur = GSfloorGetCurrent();
  if (cur != lastFloor) {
    lastFloor = cur;
    arrive = route != 0 && cur == static_cast<int32_t>(route) ? 20 : 0;  // a few frames in, the room is up
  }
  if (route == 0 || cur != static_cast<int32_t>(route)) return;
  if (fightIsFight() != 0 || GSfloorIsFloorPushed() || windowGetActiveID() != 0) return;
  RouteVec p{};
  peopleGetPos(0, 0x64, &p);
  if (arrive > 0 && --arrive == 0) {  // the test room's own entrance is at its middle: the route starts at its south end
    RouteVec start{PathX(440.f), 0.f, 440.f};
    std::fprintf(stderr, "[routes] Route 1: arrived at (%.0f, %.0f, %.0f): put at the south end\n", p.x, p.y, p.z);
    peopleSetPos(0, 0x64, &start);
    return;
  }
  if (arrive > 0) return;
  const uint32_t to = p.z > kEnd ? kGateon : p.z < -kEnd ? kAgate : 0;
  if (to == 0) return;
  std::fprintf(stderr, "[routes] Route 1: off the %s end at (%.0f, %.0f): to room 0x%X\n", to == kGateon ? "south" : "north", p.x, p.z, static_cast<unsigned>(to));
  PortXD_DevGameAction(("warp " + std::to_string(to) + " 0").c_str());
  wait = 120;  // the warp takes a moment; ask once
}
