/* 1.0: the game's own Poke Ball, for the fishing float (the Thor: "use the actual pokeball model instead of the stand in").
   The overworld has no Poke Ball model of its own: the ball lives in the battle's ball effects. The closed ball is the one
   model of wzx_monsterball_open.fsys's effect file that has a mesh (a sphere 0.9 across, its red and white picture and a
   shine map): read from the player's own disc once, its model archive found and read the way the world map reads its
   markers (worldmap_places.cpp), and a model of it made in the room that asks, freed with that room. Nothing of it is
   shipped. */
#include <sdk_port.h>
#include <dolphin/types.h>
#include <game/gcdata.h>
#include <game/pxdvs/app/floor/floorData.h>

#include <gs_formats.h>
#include <port_disc.h>

#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

extern "C" {
void* HSD_ArchiveGetPublicAddress(void* archive, const char* symbol);
s32 HSD_ArchiveParse(void* archive, void* src, u32 size);
void* GSmodelLoad(void* set, void* header);
void GSmodelFree(void* model);
void GSmodelSetVisibility(void* model, u8 visible);
void GSmodelSetRenderLayer(void* model, s32 count, s32* layers);
void GSmodelSetBoundCheck(void* model, u8 enable);
void* GSresGetResource(u32 group, u32 id);
void GSresRegisterResource(void* mem, u32 group, u32 id, u8 (*freeFunc)(void*, u32, u32));
s32 GSfloorGetCurrentFloorGroupID(void);
FloorData* floorDataBiosGetCurrentPtr(void);
}

namespace {
u32 Rd(const void* p, u32 at) { return gc_rd32(static_cast<const u8*>(p) + at); }
void* At(u32 address) { return address != 0 ? pc_ptr32(address) : nullptr; }

constexpr size_t kRecord = 0x80;   // the archive's own record, before its data (as the world map's markers)
constexpr u32 kResId = 0x7F5BA110;  // the model's name among the room's resources (no file of the game uses it)
void* sSet = nullptr;               // the ball's model set, read once
bool sTried = false;
void* sModel = nullptr;             // the ball made in this room (gone with the room)

/* 1.1: a file of the disc by its name, wherever it is. The Thor's report of 12-19 (build 65, a USA disc that checks out)
   said "wzx_monsterball_open.fsys not on the disc" and the same for the splash's file, so the float was the drawn one and
   the scenery had no splashes: the disc's own listing doesn't give them under that exact name at its top. Asked for by the
   name alone first; then looked up in the disc's listing by the file's name in any folder and in any capitals; when it
   still isn't there, the report gets the disc's files whose names come closest, to find it. */
struct NameHunt {
  std::string want, found;
  std::vector<std::string> near;
  std::string key;
};
std::string Lower(std::string t) {
  for (char& c : t) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  return t;
}
void HuntOne(const char* path, uint32_t, void* user) {
  auto* h = static_cast<NameHunt*>(user);
  const std::string full = path != nullptr ? path : "";
  const size_t slash = full.find_last_of('/');
  const std::string base = Lower(slash == std::string::npos ? full : full.substr(slash + 1));
  if (h->found.empty() && base == h->want) h->found = full;
  else if (h->near.size() < 8 && !h->key.empty() && base.find(h->key) != std::string::npos) h->near.push_back(full);
}
uint8_t* ReadDiscFile(const char* name, const char* key, size_t* size) {
  if (uint8_t* direct = PortDisc_ReadOriginalFile(name, size)) return direct;
  NameHunt h;
  h.want = Lower(name), h.key = key != nullptr ? Lower(key) : std::string();
  PortDisc_ListFiles(&HuntOne, &h);
  if (!h.found.empty()) {
    std::fprintf(stderr, "[fishing] %s: found on the disc as %s\n", name, h.found.c_str());
    return PortDisc_ReadOriginalFile(h.found.c_str(), size);
  }
  std::string list;
  for (const std::string& n : h.near) list += (list.empty() ? "" : ", ") + n;
  std::fprintf(stderr, "[fishing] %s: not on the disc under any folder; files with \"%s\" in their names: %s\n", name, key != nullptr ? key : "",
               list.empty() ? "none" : list.c_str());
  return nullptr;
}

/* the archive's root joint, when its first model set has a mesh on it */
void* SetWithMesh(void* archive) {
  void* scene = HSD_ArchiveGetPublicAddress(archive, "scene_data");
  void* sets = scene != nullptr ? At(Rd(scene, 0)) : nullptr;
  void* set = sets != nullptr ? At(Rd(sets, 0)) : nullptr;
  void* joint = set != nullptr ? At(Rd(set, 0)) : nullptr;
  return joint != nullptr && Rd(joint, 0x10) != 0 ? set : nullptr;
}

void ReadBall() {
  sTried = true;
  size_t size = 0;
  uint8_t* file = ReadDiscFile("wzx_monsterball_open.fsys", "monsterball", &size);
  if (file == nullptr) {
    std::fprintf(stderr, "[fishing] the Poke Ball: wzx_monsterball_open.fsys not on the disc; the drawn float instead\n");
    return;
  }
  FsysArchive fsys{};
  uint32_t n = 0;
  uint8_t* wzx = Fsys_Open(file, size, &fsys) && fsys.count > 0 ? Fsys_Extract(&fsys, 0, &n) : nullptr;
  std::free(file);
  if (wzx == nullptr) {
    std::fprintf(stderr, "[fishing] the Poke Ball: its effect file could not be read; the drawn float instead\n");
    return;
  }
  /* the effect file holds several model archives (each "scene_data"); the ball is the one with a mesh */
  int seen = 0;
  for (uint32_t o = 0; o + 0x20 < n && sSet == nullptr; o += 4) {
    const u32 fs = gc_rd32(wzx + o), ds = gc_rd32(wzx + o + 4), nr = gc_rd32(wzx + o + 8), np = gc_rd32(wzx + o + 12), ne = gc_rd32(wzx + o + 16);
    if (fs <= 0x40 || fs > n - o || ds >= fs || nr > 200000 || np == 0 || np > 20 || ne > 20) continue;
    const u64 table = u64(o) + 0x20 + ds + u64(nr) * 4, strings = table + u64(np + ne) * 8;
    if (strings >= u64(o) + fs) continue;
    bool scene = false;
    for (u32 k = 0; k < np && !scene; k++) {
      const u64 at = strings + gc_rd32(wzx + table + k * 8 + 4);
      scene = at + 11 <= u64(o) + fs && std::memcmp(wzx + at, "scene_data", 11) == 0;
    }
    if (!scene) continue;
    seen++;
    auto* archive = static_cast<uint8_t*>(PortMem_LowAlloc(kRecord + fs, 32));
    if (archive == nullptr) break;
    std::memset(archive, 0, kRecord);
    std::memcpy(archive + kRecord, wzx + o, fs);
    if (HSD_ArchiveParse(archive, archive + kRecord, fs) == 0) sSet = SetWithMesh(archive);
    if (sSet != nullptr) std::fprintf(stderr, "[fishing] the Poke Ball: model archive %d of its effect file (at 0x%X, %u bytes)\n", seen, static_cast<unsigned>(o), static_cast<unsigned>(fs));
    /* past this archive, on to the next 4-byte step (a model archive left unused stays in the arena: a few KB, once).
       (1.0, the Thor still showed the drawn float: the first archive is 1343 bytes, so stepping on from its end missed
       the 4-byte steps the others start on, and the ball, the third, was never found) */
    o = ((o + fs + 3u) & ~3u) - 4u;
  }
  std::free(wzx);
  if (sSet == nullptr) std::fprintf(stderr, "[fishing] the Poke Ball: none of %d model archives had a mesh; the drawn float instead\n", seen);
}

/* 1.0: the splash's pictures, from Water Gun's hit (wzx_mizudeppou_damage.fsys): its particle file's textures ("GPT1",
   its texture block: a count of groups, each a count, a GX format, 0, width, height, 0 and that many pictures). Six of
   its 8-bit pictures (I8): a foam cloud and a soft puff, a drop and a streak, a double ripple ring and a thin one. Read
   from the player's own disc once; nothing of it is shipped. */
struct SplashPicture {
  int w = 0, h = 0;
  std::vector<uint8_t> rgba;  // white, the picture's brightness as its alpha
};
constexpr int kSplashGroup[6] = {0, 0, 0, 0, 1, 1}, kSplashFrame[6] = {6, 0, 13, 14, 9, 3};
SplashPicture sSplash[6];
bool sSplashTried = false, sSplashOk = false;

void ReadSplash() {
  sSplashTried = true;
  size_t size = 0;
  uint8_t* file = ReadDiscFile("wzx_mizudeppou_damage.fsys", "mizudeppou", &size);
  if (file == nullptr) {
    std::fprintf(stderr, "[fishing] the splash: wzx_mizudeppou_damage.fsys not on the disc; a drawn ring instead\n");
    return;
  }
  FsysArchive fsys{};
  uint32_t n = 0;
  uint8_t* wzx = Fsys_Open(file, size, &fsys) && fsys.count > 0 ? Fsys_Extract(&fsys, 0, &n) : nullptr;
  std::free(file);
  if (wzx == nullptr) {
    std::fprintf(stderr, "[fishing] the splash: its effect file could not be read; a drawn ring instead\n");
    return;
  }
  const uint8_t* g = nullptr;
  for (uint32_t o = 0; o + 16 <= n; o += 4)
    if (std::memcmp(wzx + o, "GPT1", 4) == 0) {
      g = wzx + o;
      break;
    }
  bool ok = g != nullptr;
  const u64 left = g != nullptr ? u64(wzx + n - g) : 0;
  const u32 tex = ok ? gc_rd32(g + 8) : 0, texSize = ok ? gc_rd32(g + 12) : 0;
  ok = ok && u64(tex) + texSize <= left && texSize >= 8;
  const uint8_t* t = ok ? g + tex : nullptr;
  const u32 groups = ok ? gc_rd32(t) : 0;
  for (int i = 0; i < 6 && ok; i++) {
    ok = static_cast<u32>(kSplashGroup[i]) < groups && u64(4 + 4 * groups) <= texSize;
    const u32 go = ok ? gc_rd32(t + 4 + 4 * kSplashGroup[i]) : 0;
    ok = ok && u64(go) + 24 <= texSize;
    const u32 count = ok ? gc_rd32(t + go) : 0, fmt = ok ? gc_rd32(t + go + 4) : 0, w = ok ? gc_rd32(t + go + 12) : 0, h = ok ? gc_rd32(t + go + 16) : 0;
    ok = ok && fmt == 1 && static_cast<u32>(kSplashFrame[i]) < count && u64(go) + 24 + 4 * u64(count) <= texSize && w >= 8 && h >= 4 && w <= 256 && h <= 256 &&
         w % 8 == 0 && h % 4 == 0;
    const u32 at = ok ? gc_rd32(t + go + 24 + 4 * kSplashFrame[i]) : 0;
    ok = ok && u64(at) + u64(w) * h <= texSize;
    if (!ok) break;
    SplashPicture& p = sSplash[i];
    p.w = static_cast<int>(w), p.h = static_cast<int>(h), p.rgba.assign(size_t(w) * h * 4, 255);
    const uint8_t* src = t + at;
    for (u32 by = 0; by < h; by += 4)  // I8: blocks of 8 by 4
      for (u32 bx = 0; bx < w; bx += 8)
        for (u32 y = 0; y < 4; y++)
          for (u32 x = 0; x < 8; x++) p.rgba[(size_t(by + y) * w + bx + x) * 4 + 3] = *src++;
  }
  std::free(wzx);
  sSplashOk = ok;
  std::fprintf(stderr, ok ? "[fishing] the splash: six pictures from Water Gun's hit\n" : "[fishing] the splash: its pictures were not where they should be; a drawn ring instead\n");
}

u8 Unload(void* model, u32, u32) {
  if (model == sModel) sModel = nullptr;
  GSmodelFree(model);
  return 1;
}
}  // namespace

/* the room's map model, by its resource number's top half (fishing_field.cpp's water table is by it) */
extern "C" uint32_t PortXD_FloorMapId(void) {
  FloorData* fd = floorDataBiosGetCurrentPtr();
  return fd != nullptr ? (fd->mapResID >> 16) & 0xFFFFu : 0u;
}

/* the ball in the current room, made on its first call there (from a thread of the room, so it goes with the room);
   nullptr when it can't be had (the drawn float is used then) */
extern "C" void* PortXD_FishBallModel(void) {
  if (!sTried) ReadBall();
  if (sSet == nullptr) return nullptr;
  const u32 group = static_cast<u32>(GSfloorGetCurrentFloorGroupID());
  if (sModel != nullptr && GSresGetResource(group, kResId) == sModel) return sModel;
  sModel = GSmodelLoad(sSet, nullptr);
  if (sModel == nullptr) {
    std::fprintf(stderr, "[fishing] the Poke Ball: its model could not be made\n");
    return nullptr;
  }
  GSresRegisterResource(sModel, group, kResId, Unload);
  s32 layer[1] = {0};
  GSmodelSetRenderLayer(sModel, 1, layer);
  GSmodelSetBoundCheck(sModel, 1);
  GSmodelSetVisibility(sModel, 0);
  std::fprintf(stderr, "[fishing] the Poke Ball: made in this room\n");
  return sModel;
}

/* 1.0: the splash's pictures (above), read on the first call; nullptr while they can't be had */
extern "C" const uint8_t* PortXD_FishSplashPicture(int i, int* w, int* h) {
  if (!sSplashTried) ReadSplash();
  if (!sSplashOk || i < 0 || i >= 6) return nullptr;
  *w = sSplash[i].w, *h = sSplash[i].h;
  return sSplash[i].rgba.data();
}
