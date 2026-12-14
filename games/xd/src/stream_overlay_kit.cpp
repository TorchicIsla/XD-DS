/* The companion feed's test kit (a TEST page on the companion, with the developer menu on) and the room maps of Home and
   Map: split out of stream_overlay.cpp (0.6.0) without changes. */
#include "stream_overlay_in.h"

namespace xd::stream {
namespace in {


/* ---- the test kit (0.5.0): a TEST page on the companion, only with the developer menu on (system.dev_menu). It changes the
   loaded save through the developer menu's own actions (story points, flags, Pokemon), so test on a spare save. The gift and
   rumor overrides last this session only. companion_kit.txt: "nonce verb args"; kit.js tells the page. */
/* ---- the test kit's room survey (overworld Unown spots, 2026-12): warps through the rooms of the areas below, one by one,
   and notes each room's entrances (position and facing) as the game lists them. Spots for the Unown are picked from these.
   The notes go to survey.js (the page adds them to SAVE A REPORT) and to the log as "[survey]". */
struct SurveyState {
  bool on = false;
  std::vector<uint32_t> rooms;
  size_t next = 0;
  uint32_t waiting = 0, home = 0;
  int since = 0, wait = 0, skips = 0;
  uint32_t skipRoom = 0;
  std::string text;
  bool written = true;
};
SurveyState sSurvey;
const char* const kSurveyAreas[] = {"outskirt", "hq lab", "gateon", "agate", "cipher lab", "pyrite", "rock", "oasis", "cave",
                                    "phenac", "kaminko", "snagem", "realgam", "key lair", "colosseum", "citadark"};
std::string Lower(std::string t) {
  for (char& c : t) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  return t;
}
/* survey_notes.txt in the companion folder keeps the rooms noted ("0x..: ...") and the rooms to leave out ("bad 0x..")
   across restarts: a run that had to stop goes on where the last one stopped */
void SurveyKeep(const std::string& line) {
  std::ofstream f(sFolder / "survey_notes.txt", std::ios::app);
  f << line << "\n";
}
void SurveyNote(const std::string& line) {
  if (line.rfind("0x", 0) == 0 && line.find(" skipped") == std::string::npos) SurveyKeep(line);
  sSurvey.text += line + "\n";
  sSurvey.written = false;
  std::fprintf(stderr, "[survey] %s\n", line.c_str());
}
void SurveyStart() {
  SurveyState& sv = sSurvey;
  sv = SurveyState{};
  sv.home = static_cast<uint32_t>(GSfloorGetCurrent());
  std::string all, earlier;
  std::set<uint32_t> done;
  {
    std::ifstream f(sFolder / "survey_notes.txt");
    std::string line;
    while (f && std::getline(f, line)) {
      unsigned id = 0;
      if (std::sscanf(line.c_str(), "bad 0x%X", &id) == 1 || std::sscanf(line.c_str(), "0x%X", &id) == 1) done.insert(id);
      if (line.rfind("0x", 0) == 0) earlier += line + "\n";
    }
  }
  for (uint32_t id = 1; id < 0x400; id++) {
    const uint8_t* fd = static_cast<const uint8_t*>(floorDataBiosGetPtr(id));
    if (fd == nullptr) continue;
    const u32 key = floorGetPlaceName(id);
    const std::string place = key != 0 ? Utf8Of(GSmsgGetGSchar(key)) : std::string();
    char b[96];
    std::snprintf(b, sizeof b, "room 0x%X area %u kind %u: ", id, fd[0], fd[1]);
    all += b + (place.empty() ? std::string("-") : place) + "\n";
    const std::string low = Lower(place);
    /* kind 1 = the rooms you walk in; kind 2 are scene rooms (story events), left out, except the Orre Colosseum */
    if (fd[1] != 1 && low.find("colosseum") == std::string::npos) continue;
    if (done.count(id)) continue; // noted by an earlier run, or left out
    for (const char* a : kSurveyAreas)
      if (!place.empty() && low.find(a) != std::string::npos) {
        sv.rooms.push_back(id);
        break;
      }
  }
  sv.on = !sv.rooms.empty();
  sv.text = "ROOMS\n" + all + (earlier.empty() ? std::string() : "EARLIER RUNS\n" + earlier) + "SURVEY (" + std::to_string(sv.rooms.size()) + " rooms)\n";
  sv.written = false;
  std::fprintf(stderr, "[survey] %zu rooms to visit, starting from 0x%X\n", sv.rooms.size(), static_cast<unsigned>(sv.home));
}
/* each frame while on: warp to the next room, wait for it (up to 10 s), note its entrances, go on; at the end, home */
void SurveyTick(int tick) {
  SurveyState& sv = sSurvey;
  if ((!sv.written || (sv.on && tick % 60 == 29)) && tick % 30 == 29) {
    std::string t = "window.XDSurvey&&XDSurvey(" + JsonString(sv.text) + "," + (sv.on ? "1" : "0") + "," + JNum(static_cast<int>(sv.next)) + "," +
                    JNum(static_cast<int>(sv.rooms.size())) + "," + JNum(static_cast<int>(sv.waiting)) + "," + JNum(sv.wait / 60) + ");\n";
    if (WriteWhole(sFolder / "survey.js", t)) sv.written = true;
  }
  if (!sv.on) return;
  if (fightIsFight() != 0) {
    SurveyNote("stopped: a battle started");
    sv.on = false;
    return;
  }
  const uint32_t cur = static_cast<uint32_t>(GSfloorGetCurrent());
  if (sv.waiting == 0) {
    if (sv.next >= sv.rooms.size()) {
      SurveyNote("done");
      sv.on = false;
      if (sv.home != 0) PortXD_DevKitAction(("warp " + std::to_string(sv.home) + " 0").c_str());
      return;
    }
    sv.waiting = sv.rooms[sv.next++];
    sv.since = 0, sv.wait = 0;
    if (!PortXD_DevKitAction(("warp " + std::to_string(sv.waiting) + " 0").c_str())) {
      SurveyNote("stopped: the developer menu is off");
      sv.on = false;
    }
    return;
  }
  sv.wait++;
  sv.since = cur == sv.waiting ? sv.since + 1 : 0;
  if (sv.since >= 90) { // in the room for 1.5 s: note its entrances
    const u32 key = floorGetPlaceName(cur);
    std::string line = "0x" + [&] { char b[12]; std::snprintf(b, sizeof b, "%X", static_cast<unsigned>(cur)); return std::string(b); }() + " " +
                       (key != 0 ? Utf8Of(GSmsgGetGSchar(key)) : std::string("-")) + ":";
    for (uint32_t i = 0; i < 64; i++) {
      float pos[3] = {}, ang = 0.f;
      if (!floorDataBiosGetPosListData(i, pos, &ang)) break;
      char b[80];
      std::snprintf(b, sizeof b, " [%u %.1f %.1f %.1f %.2f]", static_cast<unsigned>(i), pos[0], pos[1], pos[2], ang);
      line += b;
    }
    SurveyNote(line);
    sv.waiting = 0, sv.skips = 0;
  } else if (sv.wait > 360 && GSfloorIsFloorPushed()) {
    /* a story scene took over (a room put on top of the room, like the Hexagon Brothers' scenes): every warp is refused
       until it ends, so stop here */
    SurveyNote("stopped: a story scene started (in 0x" + [&] { char b[12]; std::snprintf(b, sizeof b, "%X", static_cast<unsigned>(cur)); return std::string(b); }() +
               "). Finish the scene, or run the survey on a post-game save.");
    sv.on = false;
  } else if (sv.wait > 360) {
    SurveyNote("0x" + [&] { char b[12]; std::snprintf(b, sizeof b, "%X", static_cast<unsigned>(sv.waiting)); return std::string(b); }() + " skipped (no warp in 6 s; now in 0x" +
               [&] { char b[12]; std::snprintf(b, sizeof b, "%X", static_cast<unsigned>(cur)); return std::string(b); }() + ")");
    /* three skips in a row in the same room: the game stopped taking warps there (Mt. Battle did that), so stop */
    sv.skips = sv.skipRoom == cur ? sv.skips + 1 : 1;
    sv.skipRoom = cur;
    if (sv.skips >= 3) {
      /* leave this room's whole place out of later runs (Mt. Battle and the S.S. Libra did this) */
      const u32 key = floorGetPlaceName(cur);
      std::string left;
      for (uint32_t id = 1; id < 0x400 && key != 0; id++)
        if (floorGetPlaceName(id) == key) SurveyKeep("bad 0x" + [&] { char b[12]; std::snprintf(b, sizeof b, "%X", static_cast<unsigned>(id)); return std::string(b); }()), left = Utf8Of(GSmsgGetGSchar(key));
      SurveyNote("stopped: warps stopped working in this room. Restart the game and start the survey again: it goes on from here and leaves out " +
                 (left.empty() ? std::string("this room") : left) + ".");
      sv.on = false;
    }
    sv.waiting = 0;
  }
}


/* ---- the test kit's MAP UNOWN ROOMS (2026-12): warps to each room an Unown stands in and records where you can walk, from
   the game's own collision data (GScolsys2WalkGetHeight: the ground under a point), on a grid around the room's entrances.
   Each room becomes one line of unown_maps.txt in the companion folder, which SAVE A REPORT adds; rooms already there are
   left out (a run that had to stop goes on). Line: MAP 0x77 x0 z0 cell nx nz yref | entrances | base64(zlib(grid)), the grid
   one byte per cell, row by row (z from z0 up): 0 no ground, 1 ground with a wall or object on it, else 128 + (ground height
   nearest yref - yref) / 2 (2..255). MAP2 (0.5.7.2): the walk mesh alone (MAP, 0.5.7.1) has no buildings, which are the
   room's hit models, so each ground cell is also tested against them (GScolsys2HitCollision, a ball at waist height). */
struct MapRun {
  bool on = false;
  std::vector<uint32_t> rooms;
  size_t next = 0;
  uint32_t waiting = 0, home = 0;
  int since = 0, wait = 0, skips = 0;
  uint32_t skipRoom = 0;
  bool raster = false;
  float x0 = 0, z0 = 0, cell = 2, yref = 0;
  int nx = 0, nz = 0, row = 0;
  std::vector<uint8_t> grid;
  std::string entr;
  std::string text;
  int mapped = 0;
  bool written = true;
};
MapRun sMaps;
std::string Base64(const uint8_t* d, size_t n) {
  static const char* k = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
  std::string o;
  o.reserve((n + 2) / 3 * 4);
  for (size_t i = 0; i < n; i += 3) {
    const uint32_t v = (static_cast<uint32_t>(d[i]) << 16) | (i + 1 < n ? static_cast<uint32_t>(d[i + 1]) << 8 : 0) | (i + 2 < n ? d[i + 2] : 0);
    o += k[(v >> 18) & 63];
    o += k[(v >> 12) & 63];
    o += i + 1 < n ? k[(v >> 6) & 63] : '=';
    o += i + 2 < n ? k[v & 63] : '=';
  }
  return o;
}
std::string Hex(uint32_t v) {
  char b[12];
  std::snprintf(b, sizeof b, "%X", static_cast<unsigned>(v));
  return b;
}
void MapNote(const std::string& line) {
  sMaps.text += line + "\n";
  sMaps.written = false;
  std::fprintf(stderr, "[maps] %s\n", line.c_str());
}
std::set<uint32_t> MapsDone() {
  std::set<uint32_t> done;
  std::ifstream f(sFolder / "unown_maps.txt");
  std::string line;
  unsigned id = 0;
  while (f && std::getline(f, line))
    if (std::sscanf(line.c_str(), "MAP2 0x%X", &id) == 1) done.insert(id);
  return done;
}
void MapStart() {
  MapRun& mr = sMaps;
  mr = MapRun{};
  mr.home = static_cast<uint32_t>(GSfloorGetCurrent());
  const std::set<uint32_t> done = MapsDone();
  std::vector<uint32_t> last;  // Mt. Battle and the S.S. Libra: warps stopped working there in the survey, so they go last
  int room = 0, ent = 0;
  char c = 0;
  for (int i = 0; PortXD_UnownSpot(i, &room, &ent, &c); i++) {
    const uint32_t id = static_cast<uint32_t>(room);
    if (done.count(id) || std::find(mr.rooms.begin(), mr.rooms.end(), id) != mr.rooms.end() || std::find(last.begin(), last.end(), id) != last.end()) continue;
    (id == 0x0D || id == 0x24 ? last : mr.rooms).push_back(id);
  }
  /* 0.5.8 legendaries in the field: the rest of Agate Village (the Relic Stone) and the walkable floors of Realgam Tower;
     the other rooms they may use (Pyrite, Gateon, Phenac, Outskirt, Cipher Lab, Citadark, the Poké Spots) are Unown rooms */
  for (uint32_t id : {0x7Du, 0x7Eu, 0x7Fu, 0x80u, 0x81u, 0x82u, 0x83u, 0x85u, 0x86u, 0x87u, 0x39u, 0x3Au, 0x3Bu, 0x3Cu, 0x3Du})
    if (!done.count(id) && std::find(mr.rooms.begin(), mr.rooms.end(), id) == mr.rooms.end()) mr.rooms.push_back(id);
  std::sort(last.begin(), last.end(), [](uint32_t a, uint32_t b) { return a == 0x24 && b != 0x24; });  // the S.S. Libra, then Mt. Battle
  mr.rooms.insert(mr.rooms.end(), last.begin(), last.end());
  mr.mapped = static_cast<int>(done.size());
  mr.on = !mr.rooms.empty();
  mr.text = "MAP UNOWN ROOMS: " + std::to_string(done.size()) + " mapped earlier, " + std::to_string(mr.rooms.size()) + " to go\n";
  mr.written = false;
}
/* the grid around the room's entrances (150 units past them), at most 400 cells a side */
void MapBegin(uint32_t cur) {
  MapRun& mr = sMaps;
  float lo[2] = {1e9f, 1e9f}, hi[2] = {-1e9f, -1e9f};
  mr.entr.clear();
  for (uint32_t i = 0; i < 64; i++) {
    float pos[3] = {}, ang = 0.f;
    if (!floorDataBiosGetPosListData(i, pos, &ang)) break;
    lo[0] = std::min(lo[0], pos[0]), hi[0] = std::max(hi[0], pos[0]);
    lo[1] = std::min(lo[1], pos[2]), hi[1] = std::max(hi[1], pos[2]);
    char b[80];
    std::snprintf(b, sizeof b, "%s[%u %.1f %.1f %.1f %.2f]", i ? " " : "", static_cast<unsigned>(i), pos[0], pos[1], pos[2], ang);
    mr.entr += b;
  }
  struct V { float x, y, z; } hero{};
  peopleGetPos(0, 0x64, &hero);
  if (lo[0] > hi[0]) lo[0] = hi[0] = hero.x, lo[1] = hi[1] = hero.z;
  mr.x0 = lo[0] - 150.f, mr.z0 = lo[1] - 150.f;
  const float span = std::max(hi[0] - lo[0], hi[1] - lo[1]) + 300.f;
  mr.cell = std::max(2.f, std::ceil(span / 400.f * 2.f) / 2.f);
  mr.nx = static_cast<int>(std::ceil((hi[0] - lo[0] + 300.f) / mr.cell));
  mr.nz = static_cast<int>(std::ceil((hi[1] - lo[1] + 300.f) / mr.cell));
  mr.yref = hero.y;
  mr.grid.assign(static_cast<size_t>(mr.nx) * mr.nz, 0);
  mr.row = 0, mr.raster = true;
  (void)cur;
}
/* a few rows a frame; true when the room is done */
bool MapRows() {
  MapRun& mr = sMaps;
  int budget = 2000;
  const float r = std::max(1.5f, mr.cell * 0.75f);
  PortXD_WalkHit hits[8];
  while (mr.row < mr.nz && budget > 0) {
    const float z = mr.z0 + (mr.row + 0.5f) * mr.cell;
    for (int x = 0; x < mr.nx; x++) {
      float p[3] = {mr.x0 + (x + 0.5f) * mr.cell, mr.yref, z};
      const int n = GScolsys2WalkGetHeight(p, hits);
      if (n <= 0) continue;
      float best = hits[0].height;
      for (int k = 1; k < n && k < 8; k++)
        if (std::fabs(hits[k].height - mr.yref) < std::fabs(best - mr.yref)) best = hits[k].height;
      const int q = static_cast<int>(std::lround((best - mr.yref) / 2.f)) + 128;
      float ball[3] = {p[0], best + r + 6.f, p[2]};
      const bool wall = GScolsys2HitCollision(ball, ball, r, nullptr);
      mr.grid[static_cast<size_t>(mr.row) * mr.nx + x] = wall ? 1 : static_cast<uint8_t>(std::clamp(q, 2, 255));
    }
    budget -= mr.nx;
    mr.row++;
  }
  return mr.row >= mr.nz;
}
void MapFinish(uint32_t cur) {
  MapRun& mr = sMaps;
  uLongf len = compressBound(static_cast<uLong>(mr.grid.size()));
  std::vector<uint8_t> z(len);
  if (compress2(z.data(), &len, mr.grid.data(), static_cast<uLong>(mr.grid.size()), 9) != Z_OK) len = 0;
  size_t ground = 0, walls = 0;
  for (uint8_t b : mr.grid) ground += b != 0, walls += b == 1;
  char head[160];
  std::snprintf(head, sizeof head, "MAP2 0x%X %.1f %.1f %.1f %d %d %.1f | ", static_cast<unsigned>(cur), mr.x0, mr.z0, mr.cell, mr.nx, mr.nz, mr.yref);
  {
    std::ofstream f(sFolder / "unown_maps.txt", std::ios::app);
    f << head << mr.entr << " | " << Base64(z.data(), len) << "\n";
  }
  const u32 key = floorGetPlaceName(cur);
  MapNote("0x" + Hex(cur) + " " + (key != 0 ? Utf8Of(GSmsgGetGSchar(key)) : std::string("-")) + ": " + std::to_string(mr.nx) + "×" + std::to_string(mr.nz) +
          " cells of " + std::to_string(static_cast<int>(mr.cell)) + ", ground in " + std::to_string(ground * 100 / std::max<size_t>(1, mr.grid.size())) + "%, walls on " +
          std::to_string(walls * 100 / std::max<size_t>(1, ground)) + "% of it");
  mr.mapped++;
  mr.raster = false;
  mr.grid.clear();
  mr.grid.shrink_to_fit();
}
/* 0.5.8: the companion's room map (Home and Map pages): the room the player is in, drawn by the page from the same scan as the
   test kit's maps (walk mesh + walls), made once per room the first time the player stands in it and kept in the companion
   folder (rooms/<id>.js); here.js says where the player is, a few times a second. Nothing from the disc is copied: it is a
   grid of "ground / wall / height" read from the room's collision data. */
struct RoomScan {
  uint32_t room = 0;
  float x0 = 0, z0 = 0, cell = 2, yref = 0;
  int nx = 0, nz = 0, row = 0;
  std::vector<uint8_t> grid;
  std::string ents;
  bool on = false;
} sRoom;
void RoomMapTick(int tick, bool quiet) {
  if (floordata == nullptr || sMaps.on) return;
  const uint32_t cur = static_cast<uint32_t>(GSfloorGetCurrent());
  if (tick % 6 == 3 && cur != 0) {  /* where the player is */
    struct { float x, y, z; } pos{}, rot{};
    peopleGetPos(0, 0x64, &pos);
    if (void* hero = peopleSearchID(reinterpret_cast<void*>(static_cast<uintptr_t>(peopleGetHumanID(0, 0x64))))) peopleBiosGetRot(hero, &rot);
    char b[160];
    std::snprintf(b, sizeof b, "window.XDHere&&XDHere({\"room\":\"%X\",\"x\":%.1f,\"z\":%.1f,\"a\":%.3f});\n", static_cast<unsigned>(cur), pos.x, pos.z, rot.y);
    static std::string last;
    if (last != b && WriteWhole(sFolder / "here.js", b)) last = b;
  }
  if (sRoom.on && sRoom.room != cur) sRoom.on = false;  // left before it was done: made again next time
  if (!sRoom.on) {
    if (!quiet || cur == 0 || fightIsFight() != 0 || tick % 30 != 17) return;
    std::error_code ec;
    if (fs::exists(sFolder / "rooms" / (Hex(cur) + ".js"), ec)) return;
    /* the grid around the room's entrances, as the test kit's MapBegin */
    float lo[2] = {1e9f, 1e9f}, hi[2] = {-1e9f, -1e9f};
    sRoom = RoomScan{};
    for (uint32_t i = 0; i < 64; i++) {
      float pos[3] = {}, ang = 0.f;
      if (!floorDataBiosGetPosListData(i, pos, &ang)) break;
      lo[0] = std::min(lo[0], pos[0]), hi[0] = std::max(hi[0], pos[0]);
      lo[1] = std::min(lo[1], pos[2]), hi[1] = std::max(hi[1], pos[2]);
      char b[48];
      std::snprintf(b, sizeof b, "%s[%.1f,%.1f]", i ? "," : "", pos[0], pos[2]);
      sRoom.ents += b;
    }
    struct { float x, y, z; } hero{};
    peopleGetPos(0, 0x64, &hero);
    if (lo[0] > hi[0]) lo[0] = hi[0] = hero.x, lo[1] = hi[1] = hero.z;
    lo[0] = std::min(lo[0], hero.x), hi[0] = std::max(hi[0], hero.x), lo[1] = std::min(lo[1], hero.z), hi[1] = std::max(hi[1], hero.z);
    sRoom.room = cur, sRoom.x0 = lo[0] - 150.f, sRoom.z0 = lo[1] - 150.f;
    const float span = std::max(hi[0] - lo[0], hi[1] - lo[1]) + 300.f;
    sRoom.cell = std::max(2.f, std::ceil(span / 400.f * 2.f) / 2.f);
    sRoom.nx = static_cast<int>(std::ceil((hi[0] - lo[0] + 300.f) / sRoom.cell));
    sRoom.nz = static_cast<int>(std::ceil((hi[1] - lo[1] + 300.f) / sRoom.cell));
    sRoom.yref = hero.y;
    sRoom.grid.assign(static_cast<size_t>(sRoom.nx) * sRoom.nz, 0);
    sRoom.on = true;
    return;
  }
  if (fightIsFight() != 0) return;
  int budget = 1500;
  const float r = std::max(1.5f, sRoom.cell * 0.75f);
  PortXD_WalkHit hits[8];
  while (sRoom.row < sRoom.nz && budget > 0) {
    const float z = sRoom.z0 + (sRoom.row + 0.5f) * sRoom.cell;
    for (int x = 0; x < sRoom.nx; x++) {
      float p[3] = {sRoom.x0 + (x + 0.5f) * sRoom.cell, sRoom.yref, z};
      const int n = GScolsys2WalkGetHeight(p, hits);
      if (n <= 0) continue;
      float best = hits[0].height;
      for (int k = 1; k < n && k < 8; k++)
        if (std::fabs(hits[k].height - sRoom.yref) < std::fabs(best - sRoom.yref)) best = hits[k].height;
      const int q = static_cast<int>(std::lround((best - sRoom.yref) / 2.f)) + 128;
      float ball[3] = {p[0], best + r + 6.f, p[2]};
      const bool wall = GScolsys2HitCollision(ball, ball, r, nullptr);
      sRoom.grid[static_cast<size_t>(sRoom.row) * sRoom.nx + x] = wall ? 1 : static_cast<uint8_t>(std::clamp(q, 2, 255));
    }
    budget -= sRoom.nx;
    sRoom.row++;
  }
  if (sRoom.row < sRoom.nz) return;
  uLongf len = compressBound(static_cast<uLong>(sRoom.grid.size()));
  std::vector<uint8_t> zb(len);
  if (compress2(zb.data(), &len, sRoom.grid.data(), static_cast<uLong>(sRoom.grid.size()), 9) != Z_OK) len = 0;
  char head[200];
  std::snprintf(head, sizeof head, "window.XDRoomMap&&XDRoomMap({\"room\":\"%X\",\"x0\":%.1f,\"z0\":%.1f,\"cell\":%.2f,\"nx\":%d,\"nz\":%d,\"e\":[",
                static_cast<unsigned>(sRoom.room), sRoom.x0, sRoom.z0, sRoom.cell, sRoom.nx, sRoom.nz);
  std::error_code ec;
  fs::create_directories(sFolder / "rooms", ec);
  if (len > 0) WriteWhole(sFolder / "rooms" / (Hex(sRoom.room) + ".js"), std::string(head) + sRoom.ents + "],\"g\":\"" + Base64(zb.data(), len) + "\"});\n");
  std::fprintf(stderr, "[room map] 0x%X: %dx%d cells of %.1f\n", static_cast<unsigned>(sRoom.room), sRoom.nx, sRoom.nz, sRoom.cell);
  sRoom = RoomScan{};
}
void MapTick(int tick) {
  MapRun& mr = sMaps;
  if ((!mr.written || (mr.on && tick % 60 == 29)) && tick % 30 == 29) {
    std::string t = "window.XDMaps&&XDMaps(" + JsonString(mr.text) + "," + (mr.on ? "1" : "0") + "," + JNum(mr.mapped) + "," +
                    JNum(static_cast<int>(mr.next)) + "," + JNum(static_cast<int>(mr.rooms.size())) + "," + JNum(mr.raster && mr.nz > 0 ? mr.row * 100 / mr.nz : -1) + ");\n";
    if (WriteWhole(sFolder / "maps.js", t)) mr.written = true;
  }
  if (!mr.on) return;
  if (fightIsFight() != 0) {
    MapNote("stopped: a battle started");
    mr.on = false, mr.raster = false;
    return;
  }
  const uint32_t cur = static_cast<uint32_t>(GSfloorGetCurrent());
  if (mr.raster) {
    if (cur != mr.waiting) {
      MapNote("0x" + Hex(mr.waiting) + ": left the room while mapping it; run it again for this room");
      mr.raster = false, mr.waiting = 0;
      return;
    }
    if (MapRows()) MapFinish(cur), mr.waiting = 0, mr.skips = 0;
    return;
  }
  if (mr.waiting == 0) {
    if (mr.next >= mr.rooms.size()) {
      MapNote("done: " + std::to_string(mr.mapped) + " rooms mapped. SAVE A REPORT and send it.");
      mr.on = false;
      if (mr.home != 0) PortXD_DevKitAction(("warp " + std::to_string(mr.home) + " 0").c_str());
      return;
    }
    mr.waiting = mr.rooms[mr.next++];
    mr.since = 0, mr.wait = 0;
    if (!PortXD_DevKitAction(("warp " + std::to_string(mr.waiting) + " 0").c_str())) {
      MapNote("stopped: the developer menu is off");
      mr.on = false;
    }
    return;
  }
  mr.wait++;
  mr.since = cur == mr.waiting ? mr.since + 1 : 0;
  if (mr.since >= 90) {  // in the room for 1.5 s: map it
    MapBegin(cur);
  } else if (mr.wait > 360 && GSfloorIsFloorPushed()) {
    MapNote("stopped: a story scene started (in 0x" + Hex(cur) + "). Finish the scene, or use a post-game save.");
    mr.on = false;
  } else if (mr.wait > 360) {
    MapNote("0x" + Hex(mr.waiting) + " skipped (no warp in 6 s; now in 0x" + Hex(cur) + ")");
    mr.skips = mr.skipRoom == cur ? mr.skips + 1 : 1;
    mr.skipRoom = cur;
    if (mr.skips >= 2) {
      MapNote("stopped: warps stopped working here. Restart the game and press MAP UNOWN ROOMS again: it goes on with the rooms left.");
      mr.on = false;
    }
    mr.waiting = 0;
  }
}

/* the test kit's PLACE HERE: unown_places.txt in the companion folder, one line per placed letter (index room x y z face),
   read once at the first tick and written after each change; SAVE A REPORT sends it */
int sLastPlaced = -1;
int sLastLegendNat = 0;  // the test kit's last PLACE A LEGENDARY HERE (its national number)  // the test kit's last PLACE HERE letter (RAISE / LOWER move it)
void PlacesSave() {
  std::string t;
  int room = 0;
  float x = 0, y = 0, z = 0, f = 0;
  for (int i = 0; i < 26; i++)
    if (PortXD_UnownPlaced(i, &room, &x, &y, &z, &f)) {
      char b[128];
      std::snprintf(b, sizeof b, "%d 0x%X %.2f %.2f %.2f %.4f\n", i, static_cast<unsigned>(room), x, y, z, f);
      t += b;
    }
  std::error_code ec;
  if (t.empty()) fs::remove(sFolder / "unown_places.txt", ec);
  else WriteWhole(sFolder / "unown_places.txt", t);
}
void PlacesLoad() {
  std::ifstream f(sFolder / "unown_places.txt");
  std::string line;
  while (f && std::getline(f, line)) {
    int i = -1;
    unsigned room = 0;
    float x = 0, y = 0, z = 0, a = 0;
    if (std::sscanf(line.c_str(), "%d 0x%X %f %f %f %f", &i, &room, &x, &y, &z, &a) == 6) PortXD_UnownSetPlaced(i, static_cast<int>(room), x, y, z, a);
  }
}

/* 1.0: the test kit's FISHING WATER: fish_water.txt in the companion folder, one line per room (room y), sent with reports */
void WaterSave() {
  std::string t;
  int room = 0;
  float y = 0;
  for (int i = 0; PortXD_FishWaterAt(i, &room, &y); i++) {
    char b[48];
    std::snprintf(b, sizeof b, "0x%X %.2f\n", static_cast<unsigned>(room), static_cast<double>(y));
    t += b;
  }
  std::error_code ec;
  if (t.empty()) fs::remove(sFolder / "fish_water.txt", ec);
  else WriteWhole(sFolder / "fish_water.txt", t);
}
void WaterLoad() {
  std::ifstream f(sFolder / "fish_water.txt");
  std::string line;
  while (f && std::getline(f, line)) {
    unsigned room = 0;
    float y = 0;
    if (std::sscanf(line.c_str(), "0x%X %f", &room, &y) == 2 && room != 0) PortXD_FishWaterSet(static_cast<int>(room), y);
  }
}

std::string sKitResult;
void KitTick(int tick, bool quiet) {
  static bool placesRead = false;
  if (!placesRead) placesRead = true, PlacesLoad(), WaterLoad();
  SurveyTick(tick);
  MapTick(tick);
  std::error_code ec;
  const fs::path req = sFolder / "companion_kit.txt";
  const bool dev = PortXD_DevMenuOn();
  if (tick % 30 == 17 && fs::exists(req, ec)) {
    std::string line;
    {
      std::ifstream f(req);
      std::getline(f, line);
    }
    char verb[16] = {}, a[16] = {}, b[16] = {}, c[16] = {};
    long nonce = 0;
    const int got = std::sscanf(line.c_str(), "%ld %15s %15s %15s %15s", &nonce, verb, a, b, c);
    const bool safe = quiet && windowGetActiveID() == 0 && !PortMenu_Active() && !PortMenu_Pending() && !PortXD_PcTradeBusy() &&
                      floordata != nullptr && GSfloorGetCurrent() != 0;
    const std::string v = got >= 2 ? verb : "";
    const bool field = v == "uwarp" || v == "uplace" || v == "rwarp" || v == "lplace" || v == "survey" || v == "maps" || v == "route" || v == "story" || v == "mt100" || v == "caughtxd" || v == "give" || v == "guest" || v == "fieldmon" || v == "unown" || v == "additem" || v == "fieldadd" || v == "fieldanim" || v == "shadow" || v == "heroanim" || v == "herojoints";
    std::string msg;
    bool ok = false, done = true;
    const auto send = [&](const std::string& action) {
      ok = PortXD_DevKitAction(action.c_str());
      if (!ok) msg = "The developer menu is off.";
    };
    if (!dev) msg = "Turn on ⚙ DATA ▸ Developer menu, then restart the game.";
    else if (got < 2) msg = "That test request could not be read.";
    else if (field && !safe) {
      done = false;
      static long lastNonce = 0;
      if (lastNonce != nonce) lastNonce = nonce, std::fprintf(stderr, "[companion] test kit: %s waits (%s; window %d, port menu %s)\n", line.c_str(),
                                                             quiet ? "standing still in the field" : sQuietWhy.c_str(), static_cast<int>(windowGetActiveID()),
                                                             PortMenu_Active() ? "open" : "closed");
    } else if (v == "story") {
      const long after = std::strtol(a, nullptr, 10);
      if (after < 0 || after > 2000) msg = "No such story point.";
      else send("kstory " + std::to_string(after)), msg = ok ? "Story point sent to the game. The map reloads there." : msg;
      sRewardsNow = sSlotNow = true;
    } else if (v == "mt100") {
      send("flag 1469 1");
      if (ok) msg = "Mt. Battle's 100 in one run: marked done.";
      sRewardsNow = true;
    } else if (v == "caughtxd") {
      std::set<u16> rows;
      std::vector<u16> starters;
      XdGives(sWorld, rows, starters);
      if (!starters.empty()) rows.insert(starters[0]);
      std::string action = "caughtlist";
      for (u16 r : rows) action += " " + std::to_string(r);
      if (rows.empty()) msg = "The game's lists aren't read yet. Try again in a moment.";
      else send(action), msg = ok ? std::to_string(rows.size()) + " species marked caught (every Pokémon XD gives)." : msg;
      sRewardsNow = true;
    } else if (v == "give" || v == "guest") {
      long row = std::strtol(a, nullptr, 10), level = std::strtol(b, nullptr, 10);
      const bool shiny = std::strcmp(c, "shiny") == 0;
      if (v == "guest") { // a guest of that game: "guest <game 0-4> <level> [rare]"
        const long g = row;
        row = 0;
        for (int sp = 0; sp < 3 && g >= 0 && g < 5 && row == 0; sp++)
          for (int x : kSlotGames[g].spots[sp]) {
            if (x == 0) break;
            if ((x >= R_) != (std::strcmp(c, "rare") == 0)) continue; // "rare": a rare guest
            const auto it = sWorld.rowOf.find(x % R_);
            if (it != sWorld.rowOf.end() && !xd::pokedex::Player().caught.count(it->second)) { row = it->second; break; }
          }
        if (row == 0) msg = "Every guest of that kind is already caught (or the game isn't read yet).";
      }
      if (row > 0 && (row >= static_cast<long>(*pokemon_data_number) || level < 1 || level > 100)) msg = "No such Pokémon or level.", row = 0;
      if (row > 0) {
        send("give " + std::to_string(row) + " " + std::to_string(level) + (v == "give" && shiny ? " shiny" : " normal"));
        if (ok) msg = "Sent to the game: to your party, or your PC if the party is full.";
      }
      sRewardsNow = true;
    } else if (v == "uwarp") {
      int room = 0, entrance = 0;
      char letter = 0;
      const int i = static_cast<int>(std::strtol(a, nullptr, 10));
      if (!PortXD_UnownSpot(i, &room, &entrance, &letter)) msg = "No such Unown spot.";
      else if (GSfloorGetCurrent() == room) {  // 1.0: already in its room: only the steps to it
        PortXD_UnownGoTo(i, 0);
        ok = true, msg = std::string("Unown ") + letter + " is in this room: you're put in front of it.";
      } else {
        send("warp " + std::to_string(room) + " " + std::to_string(entrance));
        if (ok) PortXD_UnownGoTo(i, 1), msg = std::string("Warped to Unown ") + letter + "'s room: once it has loaded you're put in front of it.";
      }
    } else if (v == "rwarp") {  // a mapped room (the kit's ROOMS list), by its id
      const long room = std::strtol(a, nullptr, 10);
      if (room <= 0 || room > 0x1F3) msg = "No such room.";
      else send("warp " + std::to_string(room) + " 0"), msg = ok ? "Warped to room 0x" + Hex(static_cast<uint32_t>(room)) + "." : msg;
    } else if (v == "lplace") {  // PLACE A LEGENDARY HERE: by national number; "off" takes it away
      if (std::strcmp(a, "off") == 0) {
        int room = 0;
        float x, y, z, f;
        PortXD_LegendPreviewHere(0, &room, &x, &y, &z, &f);
        ok = true, msg = "The legendary is gone.";
      } else {
        const int nat = static_cast<int>(std::strtol(a, nullptr, 10));
        int row = 0;
        for (u16 r = 1; pokemon_data != nullptr && r < *pokemon_data_number && r < 0x2000 && row == 0; r++)
          if (pokemon_data[r].numPokemon == nat) row = r;
        int room = 0;
        float x = 0, y = 0, z = 0, f = 0;
        if (row == 0 || !PortXD_LegendPreviewHere(row, &room, &x, &y, &z, &f)) msg = "Couldn't show that one here.";
        else {
          /* legend_places.txt: the last place per legendary (nat room x y z face size), sent with reports */
          std::map<int, std::string> lines;
          {
            std::ifstream in(sFolder / "legend_places.txt");
            std::string line;
            while (in && std::getline(in, line)) {
              int n = 0;
              if (std::sscanf(line.c_str(), "%d", &n) == 1) lines[n] = line;
            }
          }
          sLastLegendNat = nat;
          char b[160];
          std::snprintf(b, sizeof b, "%d 0x%X %.2f %.2f %.2f %.4f x%.1f", nat, static_cast<unsigned>(room), x, y, z, f, PortXD_LegendScaleTenths() / 10.0);
          lines[nat] = b;
          std::string t;
          for (const auto& kv : lines) t += kv.second + "\n";
          WriteWhole(sFolder / "legend_places.txt", t);
          ok = true, msg = "It's standing in front of you (no battle). Change its size below; the place is kept for the report.";
        }
      }
    } else if (v == "steady") {
      /* 0.5.9: Android's sustained performance mode (steady, capped clocks) off or on for the next start, to compare */
      const bool off = std::strcmp(a, "off") == 0;
      if (off) WriteWhole(sFolder / "sustained_off.txt", "off\n");
      else fs::remove(sFolder / "sustained_off.txt", ec);
      ok = true, msg = std::string("Steady clocks ") + (off ? "off" : "on") + " from the next start. Play a few minutes, then SAVE A REPORT.";
    } else if (v == "perf") {
      /* 0.5.9: the game thread's boost (platform/sdk/game_thread_perf.cpp) off or on for the next start, to compare */
      const bool off = std::strcmp(a, "off") == 0;
      if (!off) WriteWhole(sFolder / "perf_on.txt", "on\n");
      else fs::remove(sFolder / "perf_on.txt", ec);
      ok = true, msg = std::string("Speed boost ") + (off ? "off" : "on") + " from the next start. Play a few minutes, then SAVE A REPORT: the [perf] lines compare.";
    } else if (v == "additem") {
      /* 0.5.9: any item into the Bag, for testing (the item list: kit_items.js) */
      const long id = std::strtol(a, nullptr, 10), n = std::clamp(std::strtol(b, nullptr, 10), 1L, 99L);
      void* p = id > 0 && id < 0x400 && itemDataCheckValid(static_cast<u16>(id)) ? itemDataBiosGetPtr(static_cast<u16>(id)) : nullptr;
      const std::string name = p != nullptr ? Utf8Of(GSmsgGetGSchar(itemDataBiosGetName(p))) : std::string();
      if (name.empty()) msg = "No such item.";
      else {
        const int32_t left = heroItemAddItemDataId(nullptr, static_cast<u32>(id), static_cast<u32>(n), -1);
        ok = left == 0;
        msg = ok ? std::to_string(n) + " × " + name + " went to your Bag." : left > 0 ? "Your Bag has no room for " + name + "." : "The game could not give " + name + ".";
        std::fprintf(stderr, "[companion] test kit: item %ld (%s) x%ld: %s\n", id, name.c_str(), n, ok ? "given" : "not given");
      }
    } else if (v == "lnudge") {
      /* 0.5.9: the legendary shown with PLACE A LEGENDARY HERE: up, down, closer, farther, or turned 15 degrees */
      const std::string d = a;
      const float dy = d == "up" ? 1.f : d == "down" ? -1.f : 0.f, ahead = d == "out" ? 1.f : d == "in" ? -1.f : 0.f,
                  turn = d == "left" ? 0.2617994f : d == "right" ? -0.2617994f : 0.f;
      int row = 0, room = 0;
      float x = 0, y = 0, z = 0, f = 0;
      if (sLastLegendNat == 0 || !PortXD_LegendNudge(dy, ahead, turn, &row, &room, &x, &y, &z, &f)) msg = "Place a legendary here first, then move it.";
      else {
        std::map<int, std::string> lines;
        {
          std::ifstream in(sFolder / "legend_places.txt");
          std::string line;
          while (in && std::getline(in, line)) {
            int n = 0;
            if (std::sscanf(line.c_str(), "%d", &n) == 1) lines[n] = line;
          }
        }
        char b[160];
        std::snprintf(b, sizeof b, "%d 0x%X %.2f %.2f %.2f %.4f x%.1f", sLastLegendNat, static_cast<unsigned>(room), x, y, z, f, PortXD_LegendScaleTenths() / 10.0);
        lines[sLastLegendNat] = b;
        std::string t;
        for (const auto& kv : lines) t += kv.second + "\n";
        WriteWhole(sFolder / "legend_places.txt", t);
        char h[48];
        std::snprintf(h, sizeof h, "height %.1f, facing %d°", y, static_cast<int>(std::lround(f * 57.29578f + 360.f)) % 360);
        ok = true, msg = std::string(turn != 0 ? "Turned " : "Moved ") + (dy > 0 ? "up" : dy < 0 ? "down" : ahead > 0 ? "away from you" : ahead < 0 ? "toward you" : turn > 0 ? "left" : "right") +
                         " (" + h + "). Saved for the report.";
      }
    } else if (v == "fwater") {
      /* 1.0: this room's water for the fishing float: up or down a step (1, or 0.25 for the fine ones), or forgotten */
      const std::string d = a;
      const float dy = d == "up" ? 1.f : d == "down" ? -1.f : d == "upf" ? 0.25f : d == "downf" ? -0.25f : 0.f;
      int room = 0;
      float y = 0;
      if (!PortXD_FishWaterNudge(dy, d == "clear" ? 1 : 0, &room, &y)) msg = "Stand in the room first.";
      else {
        WaterSave();
        if (d != "clear" && windowGetActiveID() == 0 && !PortMenu_Active()) PortXD_FishFx("cast");  // the rod and float out for 15 s, to see it
        char h[64];
        std::snprintf(h, sizeof h, "room 0x%X, water at %.2f", static_cast<unsigned>(room), static_cast<double>(y));
        ok = true, msg = d == "clear" ? std::string("This room's water is forgotten (the float hangs at your feet again).")
                                      : std::string("The float's water: ") + h + ". Saved for the report.";
      }
    } else if (v == "unudge") {
      /* 0.5.9: the last placed Unown up, down, closer or farther (Unown on walls) */
      float y = 0;
      const std::string d = a;
      const float dy = d == "up" ? 1.f : d == "down" ? -1.f : 0.f, ahead = d == "out" ? 1.f : d == "in" ? -1.f : 0.f,
                  turn = d == "left" ? 0.2617994f : d == "right" ? -0.2617994f : 0.f;  // 15 degrees a tap
      if (sLastPlaced < 0) msg = "Place an Unown first (PLACE HERE), then move it.";
      else if (!PortXD_UnownNudge(sLastPlaced, dy, ahead, turn, &y)) msg = "That Unown has no place of its own yet.";
      else {
        PlacesSave();
        char h[32];
        std::snprintf(h, sizeof h, "%.1f", y);
        ok = true, msg = std::string("Unown ") + static_cast<char>("OHIGWAECPYXQVMBFNDLKSRTUJZ"[sLastPlaced]) + " moved " +
                         (turn != 0 ? "turned " : "moved ") + (dy > 0 ? "up" : dy < 0 ? "down" : ahead > 0 ? "away from you" : ahead < 0 ? "toward you" : turn > 0 ? "left" : "right") + " (height " + h + "). Saved for the report.";
      }
    } else if (v == "uplace") {
      if (std::strcmp(a, "clear") == 0) {
        PortXD_UnownSetPlaced(-1, 0, 0, 0, 0, 0), PlacesSave();
        ok = true, msg = "Every Unown is back at its first spot.";
      } else {
        int room = 0, entrance = 0;
        float x = 0, y = 0, z = 0, f = 0;
        char letter = 0;
        const int i = static_cast<int>(std::strtol(a, nullptr, 10));
        if (!PortXD_UnownSpot(i, &room, &entrance, &letter) || !PortXD_UnownPlaceHere(i, &room, &x, &y, &z, &f)) msg = "Couldn't place that Unown here.";
        else sLastPlaced = i, PlacesSave(), ok = true,
             msg = std::string("Unown ") + letter + (PortXD_UnownIsCaught(i) ? " is placed here, but this save caught it: press All back to see it." : " now stands here (in front of you). It's saved for the next report.");
      }
    } else if (v == "lsize") {
      PortXD_LegendSetScale(static_cast<int>(std::strtol(a, nullptr, 10)));
      const int t = PortXD_LegendScaleTenths();
      ok = true, msg = "Legendary size ×" + std::to_string(t / 10) + (t % 10 ? "." + std::to_string(t % 10) : "") + " (until the game closes).";
      std::fprintf(stderr, "[legend] size x%.1f\n", t / 10.0);
    } else if (v == "usize") {
      PortXD_UnownSetScale(static_cast<int>(std::strtol(a, nullptr, 10)));
      const int t = PortXD_UnownScaleTenths();
      ok = true, msg = "Unown size ×" + std::to_string(t / 10) + (t % 10 ? "." + std::to_string(t % 10) : "") + " (until the game closes).";
      std::fprintf(stderr, "[unown] size x%.1f\n", t / 10.0);
    } else if (v == "ureset") {
      PortXD_UnownSetCaughtMask(0);
      ok = true, msg = "Every Unown is back (save the game to keep that).";
    } else if (v == "maps") {
      if (std::strcmp(a, "stop") == 0) sMaps.on = false, sMaps.raster = false, ok = true, msg = "Mapping stopped.";
      else if (std::strcmp(a, "forget") == 0) fs::remove(sFolder / "unown_maps.txt", ec), ok = true, msg = "Earlier maps forgotten.";
      else if (sSurvey.on) msg = "The room survey is running; stop it first.";
      else MapStart(), ok = sMaps.on, msg = ok ? "Mapping " + std::to_string(sMaps.rooms.size()) + " rooms, about " + std::to_string(sMaps.rooms.size() * 5 / 60 + 1) + " min. Don't touch the controls; it comes back here at the end." : "Every Unown room is mapped already (FORGET EARLIER MAPS to start over).";
    } else if (v == "route") {
      /* 0.5.9.1: Route 1 for testing: "route go" warps to its south end; "route here" says (and logs) where the hero stands,
         to find the place on Gateon's edge where the route will start */
      if (std::strcmp(a, "here") == 0) {
        char where[160];
        PortXD_RouteWhere(where, sizeof where);
        ok = true, msg = std::string("You stand in ") + where + ". It's in the report too.";
      } else if (PortXD_RouteFloor() == 0) {
        msg = std::string("Route 1 is not there: ") + PortXD_RouteWhy() + ".";
      } else {
        send("warp " + std::to_string(PortXD_RouteFloor()) + " 0"), msg = ok ? "To Route 1's south end. Walk north to Agate Village, south to Gateon Port." : msg;
      }
    } else if (v == "survey") {
      if (std::strcmp(a, "stop") == 0) sSurvey.on = false, ok = true, msg = "Survey stopped.";
      else if (std::strcmp(a, "forget") == 0) fs::remove(sFolder / "survey_notes.txt", ec), ok = true, msg = "Earlier survey runs forgotten.";
      else SurveyStart(), ok = sSurvey.on, msg = ok ? "Survey started: " + std::to_string(sSurvey.rooms.size()) + " rooms, about " + std::to_string(sSurvey.rooms.size() * 3 / 60 + 1) + " min. Don't touch the controls; it comes back here at the end." : "No rooms found for the survey.";
    } else if (v == "shadow") {
      /* 0.5.9: one of the game's Shadow Pokemon into the party, at a level ("shadow <Shadow row> <level>") */
      const long id = std::strtol(a, nullptr, 10), lv = std::clamp(std::strtol(b, nullptr, 10), 1L, 100L);
      if (id < 1 || static_cast<uint32_t>(id) >= darkPokemonList_number) msg = "No such Shadow Pokémon.";
      else send("giveshadow " + std::to_string(id) + " " + std::to_string(lv)), msg = ok ? "Sent: the Shadow Pokémon joins your party (it needs a free party slot)." : msg;
    } else if (v == "herojoints") {  // 0.5.9.1: the hero's skeleton into the log (fishing_field.cpp), for a fishing pose made in code
      msg = PortXD_HeroJoints();
      ok = msg.rfind("Your character", 0) == 0;
    } else if (v == "heroanim") {  // 0.5.9.1: one of the hero's own animations for 3 s (fishing_field.cpp), to pick a fishing pose
      msg = PortXD_HeroAnimTest(static_cast<int>(std::strtol(a, nullptr, 10)));
      ok = msg.rfind("Animation ", 0) == 0;
    } else if (v == "fieldadd" || v == "fieldanim") {
      /* 0.5.9, overworld research: "fieldadd <row> <scale x10>" one more Pokemon beside the shown ones (up to three, the
         game's memory logged before and after each); "fieldanim <n>" plays animation n on them all */
      const long n = std::strtol(a, nullptr, 10), scale = std::clamp(std::strtol(b, nullptr, 10), 1L, 100L);
      if (v == "fieldanim") send("fieldanim " + std::to_string(std::clamp(n, 0L, 40L))), msg = ok ? "Animation " + std::to_string(n) + " on the shown Pokémon. Note what it does." : msg;
      else if (n <= 0 || (pokemon_data_number != nullptr && n >= static_cast<long>(*pokemon_data_number))) msg = "Pick a Pokémon in ADD first.";
      else send("fieldadd " + std::to_string(n) + " " + std::to_string(scale)), msg = ok ? "Sent: one more should stand beside the others (up to three)." : msg;
    } else if (v == "fieldmon" || v == "unown") {
      /* the field Pokemon test (overworld Unown research): "unown <letter 0-27> <scale x10>", "fieldmon <row> <scale x10>",
         "fieldmon 0" removes it */
      long row = std::strtol(a, nullptr, 10), variant = 0, scale = std::strtol(b, nullptr, 10);
      if (v == "unown") {
        variant = row;
        const auto it = sWorld.rowOf.find(201);
        row = it != sWorld.rowOf.end() ? it->second : 201;
      }
      if (scale < 1 || scale > 100) scale = 10;
      if (row < 0 || (pokemon_data_number != nullptr && row >= static_cast<long>(*pokemon_data_number)) || variant < 0 || variant > 27) msg = "No such Pokémon.";
      else send("fieldmon " + std::to_string(row) + " " + std::to_string(variant) + " " + std::to_string(scale)),
             msg = ok ? (row ? "Sent: the Pokémon should stand in front of you. Tell me what you see." : "Removed.") : msg;
    } else if (v == "forcegift") {
      const std::string id = a;
      sKitGift = id == "off" ? 0 : static_cast<uint8_t>(sKitGift | (id == "jirachi" ? 1 : id == "mew" ? 2 : id == "celebi" ? 4 : id == "wailmer" ? 8 : 0));
      ok = true, msg = id == "off" ? "Gift overrides off." : "That gift counts as unlocked this session.";
      sRewardsNow = true;
    } else if (v == "forcerumor") {
      const std::string id = a;
      sKitRumor = -1;
      int slot = -1;
      for (int k = 0; k < kHomeIdCount; k++)
        if (id == kHomeIds[k]) slot = k, sKitRumor = HomeListIndexOf(k);  // 0.5.9.1: its place in the list, by species
      ok = true, msg = sKitRumor >= 0 ? std::string(kHomeNames[slot]) + " is unlocked at its home this session (" + kHomePlaces[slot] + ")."
                       : slot >= 0   ? std::string(kHomeNames[slot]) + " has no home in this data file."
                                     : "Legendary override off.";
      sRewardsNow = sSlotNow = true;
    } else if (v == "bossteams") {
      /* 0.5.9: every boss battle's opposing teams, from the disc, into boss_teams.txt and the log (for Challenge mode) */
      const auto mon = [](unsigned row) { int nat = 0; std::string nm; if (row != 0 && row < 0x2000) SpeciesInfo(static_cast<uint16_t>(row), nat, nm); return nm.empty() ? "row " + std::to_string(row) : nm; };
      const auto item = [](unsigned id) { void* p = id != 0 ? itemDataBiosGetPtr(static_cast<u16>(id)) : nullptr; return p != nullptr ? Utf8Of(GSmsgGetGSchar(itemDataBiosGetName(p))) : std::string(); };
      const auto move = [](unsigned id) { void* w = id != 0 ? wazaDataBiosGetPtr(static_cast<u16>(id)) : nullptr; return w != nullptr ? Utf8Of(GSmsgGetGSchar(wazaDataBiosGetName(w))) : std::string(); };
      std::string out = "# boss teams (story value, battle, trainer, AI id, empty places; then each place)\n";
      int trainers = 0;
      for (const xd::challenges::BossTrainer& t : xd::challenges::BossTeams()) {
        int empty = 0;
        for (const auto& m : t.team) empty += m.row == 0 ? 1 : 0;
        out += "\n[" + std::to_string(t.after) + "] battle " + std::to_string(t.battle) + " · " + Utf8Of(GSmsgGetGSchar(t.nameKey)) + " (" + t.file + " #" +
               std::to_string(t.trainer) + ") AI " + std::to_string(t.ai) + " · " + std::to_string(empty) + " empty\n";
        for (size_t k = 0; k < t.team.size(); k++) {
          const auto& m = t.team[k];
          if (m.row == 0) continue;
          std::string mv;
          for (unsigned w : m.moves) if (w != 0) mv += (mv.empty() ? "" : " / ") + move(w);
          std::string sm;
          for (unsigned w : m.shadowMoves) if (w != 0) sm += (sm.empty() ? "" : " / ") + move(w);
          out += "  " + std::to_string(k + 1) + ". " + (m.shadow ? "SHADOW " : "") + mon(m.row) + " Lv " + std::to_string(m.level) +
                 (m.item ? " @ " + item(m.item) : std::string()) + " · " + mv + (sm.empty() ? "" : " · shadow: " + sm) + "\n";
        }
        trainers++;
      }
      WriteWhole(sFolder / "boss_teams.txt", out);
      for (size_t at = 0; at < out.size();) {
        const size_t nl = out.find('\n', at);
        std::fprintf(stderr, "[boss teams] %s\n", out.substr(at, nl == std::string::npos ? std::string::npos : nl - at).c_str());
        at = nl == std::string::npos ? out.size() : nl + 1;
      }
      ok = trainers > 0, msg = ok ? std::to_string(trainers) + " boss trainers written to the log: export a report and send it." : "The disc's trainer data could not be read.";
    } else if (v == "fields") {
      /* 0.5.9: every battle field and every battle's field, for the legendaries' own fields (field_list.txt and the log) */
      const std::string out = xd::challenges::FieldList();
      WriteWhole(sFolder / "field_list.txt", out);
      int lines = 0;
      for (size_t at = 0; at < out.size(); lines++) {
        const size_t nl = out.find('\n', at);
        std::fprintf(stderr, "[fields] %s\n", out.substr(at, nl == std::string::npos ? std::string::npos : nl - at).c_str());
        at = nl == std::string::npos ? out.size() : nl + 1;
      }
      ok = lines > 3, msg = ok ? "Battle fields written to the log: export a report and send it." : "The disc's battle data could not be read.";
    } else if (v == "reset") {
      sGiftsGot = 0;
      sClaimed.clear();
      sKitGift = 0, sKitRumor = -1;
      ok = true, msg = "This save's gifts and rewards can be received again (save the game to keep that). Overrides off.";
      sRewardsNow = sSlotNow = true;
    } else {
      msg = "Unknown test request.";
    }
    if (done) {
      fs::remove(req, ec);
      sKitResult = "{\"n\":" + std::to_string(nonce) + ",\"ok\":" + (ok ? "1" : "0") + ",\"msg\":" + JsonString(msg) + "}";
      std::fprintf(stderr, "[companion] test kit: %s -> %s\n", line.c_str(), msg.c_str());
    }
  }
  /* the companion's Developer menu switch (⚙ DATA): settings.ini's system.dev_menu, for the next start (Android has no launcher) */
  const fs::path devReq = sFolder / "companion_devmenu.txt";
  if (tick % 30 == 19 && fs::exists(devReq, ec)) {
    std::string want;
    {
      std::ifstream f(devReq);
      std::getline(f, want);
    }
    fs::remove(devReq, ec);
    engine::settings::Registry& reg = engine::settings::Global();
    const bool set = reg.SetBool("system.dev_menu", want == "1");
    const xd::SettingsSave saved = set ? xd::SaveSettings(reg) : xd::SettingsSave::Failed;
    std::fprintf(stderr, "[companion] developer menu %s for the next start: %s\n", want == "1" ? "on" : "off",
                 !set ? "not allowed here" : saved == xd::SettingsSave::Failed ? "settings.ini not written" : "saved");
  }
  if (tick % 60 != 23) return;
  /* 0.5.9: the test kit's item adder: every item the game has, once (kit_items.js) */
  static bool itemsWritten = false;
  /* only once a room is loaded: the Shadow Pokemon's records (darkPokemonBios) aren't there before a save is running, and
     asking for them crashed build 17 while a save was loading */
  const bool roomLoaded = floordata != nullptr && GSfloorGetCurrent() != 0;
  if (dev && !itemsWritten && roomLoaded) {
    std::string list;
    int n = 0;
    for (u16 i = 1; i < 0x400; i++) {
      if (!itemDataCheckValid(i)) continue;
      void* p = itemDataBiosGetPtr(i);
      const std::string name = p != nullptr ? Utf8Of(GSmsgGetGSchar(itemDataBiosGetName(p))) : std::string();
      if (name.empty()) continue;
      list += std::string(n++ ? "," : "") + "[" + std::to_string(i) + "," + JsonString(name) + "]";
    }
    /* and the game's Shadow Pokemon (the test kit's ADD ▸ SHADOW): [Shadow row, species row, snagged] */
    std::string shadows;
    for (uint32_t i = 1; i < darkPokemonList_number && i < 512; i++)
      if (darkPokemonList[i] != 0)
        shadows += std::string(shadows.empty() ? "" : ",") + "[" + std::to_string(i) + "," + std::to_string(darkPokemonList[i]) + "," +
                   (darkPokemonBiosGetSnatchSuccessFlag(static_cast<u16>(i)) ? "1" : "0") + "]";
    if (n > 50) itemsWritten = WriteWhole(sFolder / "kit_items.js", "window.XDKitItems&&XDKitItems({\"items\":[" + list + "],\"shadows\":[" + shadows + "]});\n");
  }
  const bool devNext = engine::settings::Global().Bool("system.dev_menu").Get();
  std::string t = "window.XDKit&&XDKit({\"on\":" + std::string(dev ? "1" : "0") + ",\"next\":" + (devNext ? "1" : "0");
  t += std::string(",\"steadyoff\":") + (fs::exists(sFolder / "sustained_off.txt", ec) ? "1" : "0");
  t += std::string(",\"perfoff\":") + (fs::exists(sFolder / "perf_on.txt", ec) ? "0" : "1");
  t += std::string(",\"lnext\":") + (fs::exists(sFolder / "companion_launcher.txt", ec) ? "1" : "0");  // ORRE DS: the launcher at the next start
  if (dev) {
    unsigned story = 0;
    PortXD_StoryStep(0, nullptr, &story);
    std::string items;
    for (int k = 0; k < kClaimCount; k++) {
      bool seen = false;
      for (int j = 0; j < k && !seen; j++) seen = std::strcmp(kClaims[j].item, kClaims[k].item) == 0;
      if (seen || kClaims[k].nat != 0 || kClaims[k].fossil >= 0) continue;  // Pokemon rewards and fossils are not items
      const ItemFound* it = FindItem(kClaims[k].item);
      items += std::string(items.empty() ? "" : ",") + "[" + JsonString(kClaims[k].item) + "," + (it ? "1" : "0") + "," + JsonString(it ? it->name : std::string()) + "]";
    }
    const char* last = PortXD_DevMenuLastStatus();
    t += ",\"story\":" + JNum(static_cast<int>(story)) + ",\"icons\":{\"state\":" + JNum(sIcons.state) + ",\"made\":" + JNum(sIcons.made + sIcons.have) +
         ",\"failed\":" + JNum(sIcons.failed) + ",\"note\":" + JsonString(sIcons.note) + "},\"items\":[" + items + "],\"gift\":" + JNum(sKitGift) +
         ",\"rumor\":" + JsonString(HomeSlotOf(sKitRumor) >= 0 ? kHomeIds[HomeSlotOf(sKitRumor)] : "") + ",\"last\":" + JsonString(last ? last : "") +
         ",\"res\":" + (sKitResult.empty() ? "null" : sKitResult) + ",\"unown\":" + JNum(static_cast<int>(PortXD_UnownCaughtMask())) + ",\"usize\":" + JNum(PortXD_UnownScaleTenths()) + ",\"fwater\":" + [] {
           float y = 0;
           char b[24];
           if (!PortXD_FishWaterHere(&y)) return std::string("null");
           std::snprintf(b, sizeof b, "%.2f", static_cast<double>(y));
           return std::string(b);
         }() + ",\"uplaced\":" + JNum([] {
           int m = 0, room = 0;
           float x, y, z, f;
           for (int i = 0; i < 26; i++)
             if (PortXD_UnownPlaced(i, &room, &x, &y, &z, &f)) m |= 1 << i;
           return m;
         }()) + ",\"lsize\":" + JNum(PortXD_LegendScaleTenths()) + ",\"uletters\":\"" +
         [] { std::string l; int room = 0, ent = 0; char c = 0; for (int i = 0; PortXD_UnownSpot(i, &room, &ent, &c); i++) l += c; return l; }() + "\"";
  }
  t += "});\n";
  static std::string lastT;
  if (t != lastT && WriteWhole(sFolder / "kit.js", t)) lastT = t;
}

}  // namespace in
}  // namespace xd::stream
