/* ORRE DS (0.5.9): battle tweaks of the dual-screen build.
   Catch rates: Lugia and the three legendary birds keep the legendary catch rate of 3 in the original game, so snagging
   them at the end of the story is a long run of failed throws. Here the birds use 45 (the Gen 3 starters' rate) and
   Lugia 30: still the hardest catch, no longer close to impossible. Every save and every mode, read where the game
   reads a Shadow Pokemon's catch rate (fightSeqItemseq.cpp, the thrown ball). */
#include <dolphin/types.h>

#include <algorithm>
#include <cstdio>

extern "C" {
extern u16 darkPokemonList[];
extern u32 darkPokemonList_number;
u8 __real_darkPokemonBiosGetHokakuritu(u16 id);

u8 __wrap_darkPokemonBiosGetHokakuritu(u16 id) {
  const u8 rate = __real_darkPokemonBiosGetHokakuritu(id);
  if (id >= darkPokemonList_number) return rate;
  u8 want = 0;
  switch (darkPokemonList[id]) {
    case 144:  // Articuno
    case 145:  // Zapdos
    case 146:  // Moltres
      want = 45;
      break;
    case 249:  // Lugia
      want = 30;
      break;
    default:
      return rate;
  }
  static u16 told = 0xFFFF;
  if (told != id) {
    told = id;
    std::fprintf(stderr, "[orre ds] Shadow #%u (species %u): catch rate %u instead of %u\n", static_cast<unsigned>(id),
                 static_cast<unsigned>(darkPokemonList[id]), static_cast<unsigned>(std::max(rate, want)), static_cast<unsigned>(rate));
  }
  return std::max(rate, want);
}
}
