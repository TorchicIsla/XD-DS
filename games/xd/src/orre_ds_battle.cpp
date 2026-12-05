/* ORRE DS (0.5.9): battle tweaks of the dual-screen build.

   Catch rates: on the disc the three legendary birds have a snag rate of 25 and Lugia 3, so snagging them at the end of
   the story is a long run of failed throws. Here the birds use 45 (the Gen 3 starters' rate), Greevil's new Shadow
   Metagross 45 too (25 from its own rate of 3) and Lugia 30: still the hardest catch, no longer close to impossible.
   Every save and every mode, read where the game reads a Shadow Pokemon's catch rate (the thrown ball). The rates are ORRE DS's data file's (catch_rates).

   Challenge mode (Hard): chosen on the companion for a new save, before its first battle won; it can be turned back to
   Original, never to Hard again (kept in the save, section "orre_ds"). Its levels and items are worked out at start-up
   from the story deck (xd_randomizer.cpp GenerateOrreDsShadows) and given here as entry -> level / item; the game reads
   a story trainer Pokemon's level and item through DeckPokemon, and a trainer's AI row through DeckTrainer. */
#include "orre_ds_data.h"
#include "xd_battles_won.h"
#include "xd_save_ext.h"

#include <dolphin/types.h>

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <map>
#include <utility>
#include <vector>

extern "C" {
extern u16 darkPokemonList[];
extern u32 darkPokemonList_number;
u8 __real_darkPokemonBiosGetHokakuritu(u16 id);
void* _ZN11DeckPokemon17getDeckPokemonObjEj(u32 index);  // DeckPokemon::getDeckPokemonObj (the deck now loaded)
u8 __real__ZNK11DeckPokemon8getLevelEv(const void* self);
u16 __real__ZNK11DeckPokemon11getHoldItemEv(const void* self);
u16 __real__ZNK11DeckTrainer7getAIIDEv(const void* self);
}

namespace {

/* 0 = Original (never Hard), 1 = Hard, 2 = was Hard, turned back to Original (never Hard again) */
uint8_t sHard = 0;
uint32_t sEntries = 0;
std::map<uint32_t, uint32_t> sLevels, sItems;
constexpr u16 kHardAI = 196;  // Eldes's AI row (the story's last admins): the strongest choices of the story deck

struct SaveExt {
  SaveExt() {
    xd::saveext::Handler h;
    h.name = "orre_ds";
    h.version = 1;
    h.save = [] { return std::vector<uint8_t>{sHard}; };
    h.load = [](const uint8_t* d, size_t n, uint16_t v) {
      if (v != 1 || n < 1 || d[0] > 2) return false;
      sHard = d[0];
      if (sHard == 1) std::fprintf(stderr, "[orre ds] this save plays Challenge mode (Hard)\n");
      return true;
    };
    h.reset = [] { sHard = 0; };
    xd::saveext::Register(h);
  }
} sSaveExt;

/* the story deck is the one loaded (same number of entries as at start-up), and this is one of its entries */
bool StoryEntry(const void* self, uint32_t& entry) {
  if (sHard != 1 || sEntries < 2 || self == nullptr) return false;
  const auto* first = static_cast<const uint8_t*>(_ZN11DeckPokemon17getDeckPokemonObjEj(0));
  const auto* second = static_cast<const uint8_t*>(_ZN11DeckPokemon17getDeckPokemonObjEj(1));
  if (first == nullptr || second == nullptr || second <= first) return false;
  if (_ZN11DeckPokemon17getDeckPokemonObjEj(sEntries - 1) == nullptr || _ZN11DeckPokemon17getDeckPokemonObjEj(sEntries) != nullptr) return false;
  const auto* p = static_cast<const uint8_t*>(self);
  const size_t stride = static_cast<size_t>(second - first);
  if (p < first || static_cast<size_t>(p - first) % stride != 0) return false;
  entry = static_cast<uint32_t>(static_cast<size_t>(p - first) / stride);
  return entry < sEntries;
}

}  // namespace

namespace xd::orreds {
void SetHard(uint32_t entries, const std::vector<std::pair<uint32_t, uint32_t>>& levels, const std::vector<std::pair<uint32_t, uint32_t>>& items) {
  sEntries = entries;
  sLevels.clear(), sItems.clear();
  for (const auto& e : levels) sLevels[e.first] = e.second;
  for (const auto& e : items) sItems[e.first] = e.second;
  std::fprintf(stderr, "[orre ds] Challenge mode ready: %zu story entries raised, %zu boss items (used on a Hard save)\n", sLevels.size(), sItems.size());
}
}  // namespace xd::orreds

extern "C" {

u8 __wrap_darkPokemonBiosGetHokakuritu(u16 id) {
  const u8 rate = __real_darkPokemonBiosGetHokakuritu(id);
  if (id >= darkPokemonList_number) return rate;
  /* the lowest snag rate of this species (ORRE DS's data file: catch_rates; the birds and Metagross 45, Lugia 30 built in) */
  static const std::map<uint32_t, uint8_t>& rates = xd::orreds::Current().catchRates;
  const auto it = rates.find(darkPokemonList[id]);
  if (it == rates.end()) return rate;
  const u8 want = it->second;
  static u16 told = 0xFFFF;
  if (told != id) {
    told = id;
    std::fprintf(stderr, "[orre ds] Shadow #%u (species %u): catch rate %u instead of %u\n", static_cast<unsigned>(id),
                 static_cast<unsigned>(darkPokemonList[id]), static_cast<unsigned>(std::max(rate, want)), static_cast<unsigned>(rate));
  }
  return std::max(rate, want);
}

u8 __wrap__ZNK11DeckPokemon8getLevelEv(const void* self) {
  const u8 level = __real__ZNK11DeckPokemon8getLevelEv(self);
  uint32_t entry = 0;
  if (!StoryEntry(self, entry)) return level;
  const auto it = sLevels.find(entry);
  return it != sLevels.end() && it->second > level ? static_cast<u8>(it->second) : level;
}

u16 __wrap__ZNK11DeckPokemon11getHoldItemEv(const void* self) {
  const u16 item = __real__ZNK11DeckPokemon11getHoldItemEv(self);
  uint32_t entry = 0;
  if (item != 0 || !StoryEntry(self, entry)) return item;
  const auto it = sItems.find(entry);
  return it != sItems.end() ? static_cast<u16>(it->second) : item;
}

u16 __wrap__ZNK11DeckTrainer7getAIIDEv(const void* self) {
  const u16 ai = __real__ZNK11DeckTrainer7getAIIDEv(self);
  uint32_t entry = 0;
  if (sHard != 1 || ai == 0 || ai == kHardAI) return ai;
  /* only for the story deck (its first entry tells): another deck's AI rows are numbered for that deck */
  if (!StoryEntry(_ZN11DeckPokemon17getDeckPokemonObjEj(0), entry)) return ai;
  return kHardAI;
}

/* the companion (stream_overlay.cpp): 0 Original, 1 Hard, 2 was Hard; whether Hard can still be chosen */
int PortXD_OrreHard(void) { return sHard; }
int PortXD_OrreHardOpen(void) { return sHard == 0 && xd::battles::List().empty() ? 1 : 0; }
/* want 1: Hard (a new save only); want 0: back to Original (for good). The save keeps it at its next save. */
int PortXD_OrreHardSet(int want) {
  if (want == 1) {
    if (sHard != 0 || !xd::battles::List().empty()) return 0;
    sHard = 1;
    std::fprintf(stderr, "[orre ds] Challenge mode (Hard) chosen for this save\n");
    return 1;
  }
  if (sHard == 1) {
    sHard = 2;
    std::fprintf(stderr, "[orre ds] Challenge mode turned back to Original, for good\n");
  }
  return 1;
}
}
