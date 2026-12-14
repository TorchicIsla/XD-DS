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

#include <cstdio>
#include <cstdlib>
#include <cstring>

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
  uint8_t* file = PortDisc_ReadOriginalFile("wzx_monsterball_open.fsys", &size);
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
    o += fs - 4;  // past this archive (a model archive left unused stays in the arena: a few KB, once)
  }
  std::free(wzx);
  if (sSet == nullptr) std::fprintf(stderr, "[fishing] the Poke Ball: none of %d model archives had a mesh; the drawn float instead\n", seen);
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
