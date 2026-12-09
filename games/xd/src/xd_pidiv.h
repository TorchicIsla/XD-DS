/* 0.5.9: does a Pokémon's personality value fit its IVs the way the real games make them? (the trade page's legality tags)
   Every real Gen 3 and XD/Colosseum Pokémon gets its IVs and personality from one run of the game's random numbers, so a
   Pokémon whose IVs were changed afterwards, or whose personality was picked again, no longer fits. Header-only.

   IV words as the games make them: iv1 = HP | Atk << 5 | Def << 10, iv2 = Spe | SpA << 5 | SpD << 10 (15 bits each).

   - XD and Colosseum (GameCube random numbers, s * 0x343FD + 0x269EC3): iv1, iv2, the ability, then the personality's high
     and low halves. Shadow Pokémon and some gifts pick their personality again (locks against shiny, gender or nature), so the
     personality is looked for among the next few hundred pairs after the IVs.
   - Ruby, Sapphire, Emerald, FireRed, LeafGreen (GBA random numbers, s * 0x41C64E6D + 0x6073): the personality's low then high
     half, then the IVs: right after (method 1), with one call skipped before both (method 2) or between them (method 4). */
#pragma once

#include <cstdint>

namespace xd::pidiv {

inline uint32_t NextGc(uint32_t s) { return s * 0x343FDu + 0x269EC3u; }
inline uint32_t NextGba(uint32_t s) { return s * 0x41C64E6Du + 0x6073u; }

inline uint16_t IvWord1(const uint8_t ivs[6]) { return static_cast<uint16_t>((ivs[0] & 31) | (ivs[1] & 31) << 5 | (ivs[2] & 31) << 10); }
/* ivs in XD's order: HP, Atk, Def, SpA, SpD, Spe */
inline uint16_t IvWord2(const uint8_t ivs[6]) { return static_cast<uint16_t>((ivs[5] & 31) | (ivs[3] & 31) << 5 | (ivs[4] & 31) << 10); }

/* XD / Colosseum: any seed giving these two IV words, then this personality within `window` pairs after them */
inline bool FitsGameCube(uint32_t pid, uint16_t iv1, uint16_t iv2, int window = 300) {
  for (uint32_t top = 0; top < 2; top++)
    for (uint32_t low = 0; low < 0x10000u; low++) {
      const uint32_t a = (top << 31) | (static_cast<uint32_t>(iv1 & 0x7FFF) << 16) | low;
      const uint32_t b = NextGc(a);
      if (((b >> 16) & 0x7FFF) != (iv2 & 0x7FFFu)) continue;
      uint32_t s = b;
      for (int k = 0; k < window; k++) {
        const uint32_t hi = NextGc(s), lo = NextGc(hi);
        if (((hi >> 16) << 16 | (lo >> 16)) == pid) return true;
        s = hi;
      }
    }
  /* the other order (the personality first, then the IVs a few calls later), as some gifts and Colosseum's own Pokémon may
     be made; accepting it too keeps a real Pokémon from being flagged for the order alone */
  for (uint32_t low = 0; low < 0x10000u; low++) {
    const uint32_t hi = (pid & 0xFFFF0000u) | low, lo = NextGc(hi);
    if ((lo >> 16) != (pid & 0xFFFFu)) continue;
    uint32_t s = lo;
    for (int k = 0; k < 8; k++) {
      const uint32_t x = NextGc(s), y = NextGc(x);
      if (((x >> 16) & 0x7FFF) == (iv1 & 0x7FFFu) && ((y >> 16) & 0x7FFF) == (iv2 & 0x7FFFu)) return true;
      s = x;
    }
  }
  return false;
}

/* GBA games: method 1, 2 or 4 (0: none) */
inline int FitsGba(uint32_t pid, uint16_t iv1, uint16_t iv2) {
  for (uint32_t low = 0; low < 0x10000u; low++) {
    const uint32_t a = (pid & 0xFFFFu) << 16 | low;
    const uint32_t b = NextGba(a);
    if ((b >> 16) != (pid >> 16)) continue;
    const uint32_t c = NextGba(b), d = NextGba(c), e = NextGba(d);
    const uint32_t C = (c >> 16) & 0x7FFF, D = (d >> 16) & 0x7FFF, E = (e >> 16) & 0x7FFF;
    if (C == (iv1 & 0x7FFFu) && D == (iv2 & 0x7FFFu)) return 1;
    if (D == (iv1 & 0x7FFFu) && E == (iv2 & 0x7FFFu)) return 2;
    if (C == (iv1 & 0x7FFFu) && E == (iv2 & 0x7FFFu)) return 4;
  }
  return 0;
}

}  // namespace xd::pidiv
