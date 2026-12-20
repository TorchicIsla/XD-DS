/* The Day Care (0.5.8): two Pokémon left from the companion; walking with them away makes eggs, as in the GBA games.

   - Where they stay: a hidden two-slot box kept in the save extension "day_care" (the whole Pokémon record, as it was in the
     party). They leave the party while they are there; TAKE BACK puts them in the party, or the PC if it is full. Without this
     mod they can't be reached (they are not lost: the save extension keeps them).
   - Eggs: GBA rules. Two Pokémon of opposite gender that share an egg group, or one of them a Ditto; never a legendary, a baby
     or a Shadow Pokémon. Every 256 steps walked, the chance of an egg is 70 % (same species, different trainers), 50 % (same
     species same trainer, or different species different trainers) or 20 % (different species, same trainer). The egg is the
     mother's (the non-Ditto one's) earliest form; it hatches after its species' egg cycles (x 256 steps), with HATCH, as a
     Lv 5 Pokémon of the player's own (the same way as the Mystery Gifts).
   - Extras (as the GBA games): three of the baby's six IVs come from the parents (each from one of them, at random), and
     a baby is shiny one time in 512 (rarer in the GBA games, but these eggs are few). Then its stats are worked out again,
     with full HP, the way the game's own debug menu does after changing them.
   - Steps: the hero's walked distance in the field (5 units a step), counted only with Pokémon in the Day Care.
   - The breeding data (egg groups, gender rates, egg cycles, first forms) is day_care_table.inc.
   - 0.5.9.1, the hatchery: as the Day Care man in Emerald, the Day Care holds a new egg until TAKE EGG moves it to the
     hatchery, and makes no other egg meanwhile. The hatchery keeps up to 6 eggs (a party of eggs), each counting the steps
     walked (twice as fast with a Flame Body or Magma Armor Pokémon in the party, as in Emerald); HATCH hatches every ready
     one. The inherited IVs and the shiny roll are settled when the egg is made (from the parents then), not at hatching.
     A save's old single egg (version 1) moves to the hatchery with its steps; it takes its IVs from the parents at hatching. */
#include "xd_day_care.h"
#include "orre_ds_data.h"

#include "xd_save_ext.h"
#include "xd_pc_boxes.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <iterator>
#include <map>
#include <random>
#include <string>
#include <vector>

extern "C" {
uintptr_t heroGetStatus(void* hero, uint32_t selector, uint16_t index);
void* savedataGetStatus(void* save, int32_t kind);
uint8_t pokemonCheckValid(void* pokemon);
uint16_t pokemonBiosGetPokemonDataId(void* pokemon);
uint8_t pokemonBiosGetLevel(void* pokemon);
uint32_t pokemonBiosGetRnd(void* pokemon);
uint32_t pokemonBiosGetCatchTrainerRnd(void* pokemon);
uint8_t pokemonIsDarkPokemon(void* pokemon);
uint8_t pokemonBiosGetTamagoFlag(void* pokemon);
int32_t PortXD_GiftPokemon(int32_t species, int32_t level, int32_t move1, int32_t move2, int32_t move3, int32_t move4, int32_t flags);
int32_t GSfloorGetCurrent(void);
uint8_t fightIsFight(void);
void peopleGetPos(uint32_t groupID, uint32_t peopleID, void* out);
int PortXD_NatOfRow(int row);  // stream_overlay.cpp
int PortXD_RowOfNat(int nat);
uintptr_t pokemonGetStatus(void* pokemon, uint16_t id, uint16_t kind, uint16_t index);
void pokemonSetStatus(void* pokemon, uint32_t id, uint16_t kind, uint32_t index, uint32_t value);
uint32_t pokemonCreateRndFit(void* pokemon, int8_t sex, int8_t nature, int8_t rare, uint32_t trainerRnd);
void pokemonSetTokuseiFlag(void* pokemon, uint32_t flag);
void pokemonGrowBasisStatus(void* pokemon, uint32_t exp);
uint16_t pokemon_GetMaxHp(void* pokemon);
void pokemon_SetHp(void* pokemon, uint16_t hp);
void pokemonBiosSetFriend(void* pokemon, uint16_t value);
void pokemonBiosSetItemDataId(void* pokemon, uint16_t item);
uint16_t pokemon_GetPokemonWazaDataId(void* pokemon, uint32_t slot);
void pokemon_SetPokemonWazaDataId(void* pokemon, uint32_t slot, uint16_t waza);
void pokemon_SetPokemonWazaPp(void* pokemon, uint32_t slot, uint8_t pp);
uint8_t wazaDB_GetPp(uint16_t waza);
uint32_t pokemonGetTokuseiDataId(void* pokemon);  // its ability (the Gen 3 numbers: 40 Magma Armor, 49 Flame Body)
}

namespace {
/* 1.0: a PC place in any box, the game's 8 and the extra ones XD: DS adds (Settings), which are kept apart from the save's
   own boxes: TAKE BACK, hatching and the gifts looked in the first 8 only, so with those full there was "no room" */
uint8_t* PcSlot(uint8_t* base, int box, int i) {
  if (box < xd::pcboxes::kGameBoxes) return base + static_cast<size_t>(box) * (20 + 30 * 0xC4) + 20 + static_cast<size_t>(i) * 0xC4;
  xd::pcboxes::Box* b = xd::pcboxes::ExtraBox(box);
  return b != nullptr ? b->pokemon[i] : nullptr;
}

struct BreedRow {
  int8_t g1, g2, gender, cycles;
  int16_t base;
};
#include "day_care_table.inc"

constexpr size_t kMaxRec = 0x100;
struct Slot {
  bool used = false;
  uint16_t size = 0;
  uint8_t rec[kMaxRec] = {};
};
/* an egg: its species, the steps it has had, the three stats it takes from the parents (settled when it was made) and
   whether it hatches shiny */
struct Egg {
  uint16_t nat = 0;  // 0: no egg
  uint32_t steps = 0;
  bool hasIv = false;  // false: an egg from a version 1 save (its IVs come from the parents at hatching, as before)
  uint8_t iv[3] = {}, val[3] = {};
  bool shiny = false;
};
constexpr int kHatchery = 6;
struct State {
  Slot slot[2];
  uint32_t steps = 0;      // walked with Pokémon here (for the next egg roll)
  uint32_t walked = 0;     // walked in all, shown on the page
  Egg wait;                // an egg the Day Care holds for the player (0.5.9.1: TAKE EGG moves it to the hatchery)
  Egg hatch[kHatchery];    // the hatchery
  float carry = 0.f;       // part of a step
} S;

struct V3 {
  float x, y, z;
};
V3 sLast{};
int32_t sLastRoom = -1;
std::mt19937 sRng{std::random_device{}()};

size_t RecSize() {
  const uintptr_t a = heroGetStatus(nullptr, 3, 0), b = heroGetStatus(nullptr, 3, 1);
  const size_t d = b > a ? b - a : 0;
  return d >= 0x80 && d <= kMaxRec ? d : 0;
}
void* Rec(Slot& s) { return s.rec; }
int NatOf(void* p) { return p != nullptr ? PortXD_NatOfRow(pokemonBiosGetPokemonDataId(p)) : 0; }
/* the Gen 3 table with ORRE DS's data file's changes (day_care), made on first use */
const BreedRow& Breed(int nat) {
  static const std::vector<BreedRow> table = [] {
    std::vector<BreedRow> t(std::begin(kBreed), std::end(kBreed));
    for (const auto& [n, c] : xd::orreds::Current().dayCare) {
      if (n < 1 || n >= static_cast<int>(t.size())) continue;
      BreedRow& r = t[static_cast<size_t>(n)];
      if (c.hasGroups) r.g1 = c.value.g1, r.g2 = c.value.g2;
      if (c.hasGender) r.gender = c.value.gender;
      if (c.hasCycles) r.cycles = c.value.cycles;
      if (c.hasBase) r.base = c.value.base;
      std::fprintf(stderr, "[day care] species %d: groups %d/%d, females %d/8, %d egg cycles, hatches into %d (ORRE DS's data file)\n", n, r.g1, r.g2, r.gender, r.cycles, r.base);
    }
    return t;
  }();
  return table[nat >= 1 && nat <= 386 ? static_cast<size_t>(nat) : 0];
}
/* 0 male, 1 female, 2 genderless (GBA: the low byte of the personality value against the species' threshold) */
int SexOf(void* p) {
  const BreedRow& b = Breed(NatOf(p));
  if (b.gender < 0) return 2;
  if (b.gender == 0) return 0;
  if (b.gender == 8) return 1;
  const uint32_t threshold = b.gender == 1 ? 31 : b.gender == 2 ? 63 : b.gender == 4 ? 127 : b.gender == 6 ? 191 : 127;
  return (pokemonBiosGetRnd(p) & 0xFF) < threshold ? 1 : 0;
}
/* how well they get along: 0 not at all, else the egg chance (20, 50, 70) */
int Chance() {
  if (!S.slot[0].used || !S.slot[1].used) return 0;
  void* a = Rec(S.slot[0]);
  void* b = Rec(S.slot[1]);
  const int na = NatOf(a), nb = NatOf(b);
  const BreedRow &ba = Breed(na), &bb = Breed(nb);
  if (ba.g1 == 15 || bb.g1 == 15) return 0;
  const bool dittoA = ba.g1 == 13, dittoB = bb.g1 == 13;
  if (dittoA && dittoB) return 0;
  if (!dittoA && !dittoB) {
    const int sa = SexOf(a), sb = SexOf(b);
    if (sa == 2 || sb == 2 || sa == sb) return 0;
    if (ba.g1 != bb.g1 && ba.g1 != bb.g2 && ba.g2 != bb.g1 && ba.g2 != bb.g2) return 0;
  }
  const bool sameOt = pokemonBiosGetCatchTrainerRnd(a) == pokemonBiosGetCatchTrainerRnd(b);
  if (na == nb) return sameOt ? 50 : 70;
  return sameOt ? 20 : 50;
}
int EggNat() {
  void* a = Rec(S.slot[0]);
  void* b = Rec(S.slot[1]);
  const BreedRow& ba = Breed(NatOf(a));
  void* mother = ba.g1 == 13 ? b : Breed(NatOf(b)).g1 == 13 ? a : (SexOf(a) == 1 ? a : b);
  const int base = Breed(NatOf(mother)).base;
  /* as in the GBA games: Nidoran♀'s eggs are Nidoran♂ half the time, Illumise's are Volbeat half the time */
  if ((base == 29 || base == 314) && sRng() % 2 == 0) return base == 29 ? 32 : 313;
  return base;
}
int Count() { return (S.slot[0].used ? 1 : 0) + (S.slot[1].used ? 1 : 0); }

/* 0.5.9: Pokémon the companion made (the trade page's legality tags): personality value -> how it came (1 hatched at the Day
   Care, 2 a gift from the companion, 3 fished, 4 revived from a fossil; 0.5.9.1: 5 caught in one of XD: DS's own battles).
   Kept with the save ("orre_made"). */
std::map<uint32_t, uint8_t> sMade;
struct MadeExt {
  MadeExt() {
    xd::saveext::Handler h;
    h.name = "orre_made";
    h.version = 1;
    h.required = false;
    h.save = [] {
      std::vector<uint8_t> d;
      for (const auto& [pid, kind] : sMade) {
        for (int i = 0; i < 4; i++) d.push_back(static_cast<uint8_t>(pid >> (8 * i)));
        d.push_back(kind);
      }
      return d;
    };
    h.load = [](const uint8_t* d, size_t n, uint16_t v) {
      if (v != 1 || n % 5 != 0) return false;
      sMade.clear();
      for (size_t i = 0; i + 5 <= n; i += 5)
        sMade[static_cast<uint32_t>(d[i]) | static_cast<uint32_t>(d[i + 1]) << 8 | static_cast<uint32_t>(d[i + 2]) << 16 |
              static_cast<uint32_t>(d[i + 3]) << 24] = d[i + 4];
      return true;
    };
    h.reset = [] { sMade.clear(); };
    xd::saveext::Register(h);
  }
} sMadeExt;
void Mark(void* p, int kind) {
  if (p != nullptr && kind > 0) sMade[pokemonBiosGetRnd(p)] = static_cast<uint8_t>(kind);
}

struct SaveExt {
  SaveExt() {
    xd::saveext::Handler h;
    h.name = "day_care";
    h.version = 2;  // 0.5.9.1: the hatchery (version 1: one egg)
    h.required = false;
    /* 0.5.9.1: a Pokémon left here lives only in this section (it left the party), so while one is here the section is
       required: a save whose extension file is missing, damaged or can't be written is refused rather than losing it */
    h.requiredNow = [] {  // (0.5.9.1: eggs too, they live only here as well)
      bool eggs = S.wait.nat != 0;
      for (const Egg& e : S.hatch) eggs = eggs || e.nat != 0;
      return Count() > 0 || eggs;
    };
    h.save = [] {
      std::vector<uint8_t> d;
      const auto u32 = [&](uint32_t v) { for (int i = 0; i < 4; i++) d.push_back(static_cast<uint8_t>(v >> (8 * i))); };
      u32(S.steps), u32(S.walked);
      for (const Slot& s : S.slot) {
        d.push_back(s.used ? 1 : 0);
        d.push_back(static_cast<uint8_t>(s.size)), d.push_back(static_cast<uint8_t>(s.size >> 8));
        d.insert(d.end(), s.rec, s.rec + kMaxRec);
      }
      const auto egg = [&](const Egg& e) {  // 14 bytes
        d.push_back(static_cast<uint8_t>(e.nat)), d.push_back(static_cast<uint8_t>(e.nat >> 8));
        u32(e.steps);
        d.push_back(static_cast<uint8_t>((e.hasIv ? 1 : 0) | (e.shiny ? 2 : 0)));
        d.insert(d.end(), e.iv, e.iv + 3), d.insert(d.end(), e.val, e.val + 3);
        d.push_back(0);
      };
      egg(S.wait);
      for (const Egg& e : S.hatch) egg(e);
      return d;
    };
    h.load = [](const uint8_t* d, size_t n, uint16_t v) {
      const auto u32 = [&](size_t at) { return static_cast<uint32_t>(d[at] | d[at + 1] << 8 | d[at + 2] << 16 | static_cast<uint32_t>(d[at + 3]) << 24); };
      const auto slots = [&](size_t at) {
        for (Slot& s : S.slot) {
          s.used = d[at] != 0;
          s.size = static_cast<uint16_t>(d[at + 1] | d[at + 2] << 8);
          std::memcpy(s.rec, d + at + 3, kMaxRec);
          at += 3 + kMaxRec;
        }
        return at;
      };
      constexpr size_t kSlots = 2 * (3 + kMaxRec), kEgg = 14;
      if (v == 1) {  // one egg: it moves to the hatchery with its steps
        if (n < 16 + kSlots) return false;
        S = State{};
        S.steps = u32(0), S.walked = u32(4);
        const uint16_t nat = static_cast<uint16_t>(u32(8));
        if (nat != 0) S.hatch[0].nat = nat, S.hatch[0].steps = u32(12);
        slots(16);
        return true;
      }
      if (v != 2 || n < 8 + kSlots + (1 + kHatchery) * kEgg) return false;
      S = State{};
      S.steps = u32(0), S.walked = u32(4);
      size_t at = slots(8);
      const auto egg = [&](Egg& e) {
        e.nat = static_cast<uint16_t>(d[at] | d[at + 1] << 8);
        e.steps = u32(at + 2);
        e.hasIv = (d[at + 6] & 1) != 0, e.shiny = (d[at + 6] & 2) != 0;
        std::memcpy(e.iv, d + at + 7, 3), std::memcpy(e.val, d + at + 10, 3);
        at += kEgg;
      };
      egg(S.wait);
      for (Egg& e : S.hatch) egg(e);
      return true;
    };
    h.reset = [] { S = State{}; };
    xd::saveext::Register(h);
  }
} sSaveExt;

void* Party(int i) {
  void* p = reinterpret_cast<void*>(heroGetStatus(nullptr, 3, static_cast<uint16_t>(i)));
  return p != nullptr && (pokemonCheckValid(p) & 0xFF) ? p : nullptr;
}
/* a free place for a returning Pokémon: the party's first empty slot, else the PC's */
void* FreeSlot(bool& toPc) {
  toPc = false;
  for (int i = 0; i < 6; i++) {
    void* p = reinterpret_cast<void*>(heroGetStatus(nullptr, 3, static_cast<uint16_t>(i)));
    if (p != nullptr && !(pokemonCheckValid(p) & 0xFF)) return p;
  }
  if (auto* base = static_cast<uint8_t*>(savedataGetStatus(nullptr, 3)))
    for (int box = 0; box < xd::pcboxes::Count(); box++)
      for (int i = 0; i < 30; i++) {
        uint8_t* p = PcSlot(base, box, i);
        if (p != nullptr && !(pokemonCheckValid(p) & 0xFF)) return toPc = true, p;
      }
  return nullptr;
}

/* a Pokemon just given by PortXD_GiftPokemon: party slot r, or else the PC's last one of that species at that level */
void* GiftedMon(int32_t r, int row, int level) {
  void* p = r >= 0 && r < 6 ? reinterpret_cast<void*>(heroGetStatus(nullptr, 3, static_cast<uint16_t>(r))) : nullptr;
  if (p != nullptr && pokemonBiosGetPokemonDataId(p) == row) return p;
  p = nullptr;
  if (auto* base = static_cast<uint8_t*>(savedataGetStatus(nullptr, 3)))
    for (int box = 0; box < xd::pcboxes::Count(); box++)
      for (int i = 0; i < 30; i++) {
        uint8_t* q = PcSlot(base, box, i);
        if (q != nullptr && (pokemonCheckValid(q) & 0xFF) && pokemonBiosGetPokemonDataId(q) == row && pokemonBiosGetLevel(q) == level) p = q;
      }
  return p;
}
/* a new personality that is shiny for its own trainer (nature and gender picked again) */
void MakeShiny(void* p) { pokemonSetStatus(p, 0, 0x6F, 0, pokemonCreateRndFit(p, -1, -1, 1, pokemonBiosGetCatchTrainerRnd(p))); }
/* stats worked out again after changing IVs or the personality, with full HP (as the game's debug menu does) */
void Refresh(void* p) {
  pokemonSetTokuseiFlag(p, static_cast<uint32_t>(pokemonGetStatus(p, 0, 0xB7, 0)));
  pokemonGrowBasisStatus(p, static_cast<uint32_t>(pokemonGetStatus(p, 0, 0x79, 0)));
  pokemon_SetHp(p, pokemon_GetMaxHp(p));
}

}  // namespace

/* below: gives a gift and finds it in the PC place that was empty before, not an older one of the species */
static void* GiveAndFind(int32_t row, int32_t level, int32_t& r);

namespace xd::daycare {

/* a Flame Body or Magma Armor Pokémon in the party: eggs hatch twice as fast (Emerald) */
bool Warm() {
  for (int i = 0; i < 6; i++) {
    void* p = Party(i);
    if (p == nullptr || (pokemonBiosGetTamagoFlag(p) & 0xFF)) continue;
    const uint32_t a = pokemonGetTokuseiDataId(p);
    if (a == 40 || a == 49) return true;
  }
  return false;
}
int HatchCount() {
  int n = 0;
  for (const Egg& e : S.hatch) n += e.nat != 0;
  return n;
}
/* a new egg, with what it takes from the parents settled now: three different stats, each from a parent picked at random,
   and the shiny roll */
Egg MakeEgg() {
  Egg e;
  e.nat = static_cast<uint16_t>(EggNat());
  int stat[6] = {0, 1, 2, 3, 4, 5};
  for (int i = 5; i > 0; i--) std::swap(stat[i], stat[sRng() % (i + 1)]);
  e.hasIv = true;
  for (int k = 0; k < 3; k++) {
    Slot& from = S.slot[sRng() % 2];
    const uint16_t id = static_cast<uint16_t>(0x93 + stat[k]);
    e.iv[k] = static_cast<uint8_t>(stat[k]);
    e.val[k] = from.used ? static_cast<uint8_t>(pokemonGetStatus(Rec(from), 0, id, 0) & 0x1F) : 0;
  }
  e.shiny = sRng() % 512 == 0;
  return e;
}

/* each frame in the field: steps */
void Frame() {
  if ((Count() == 0 && HatchCount() == 0) || fightIsFight() != 0) {
    sLastRoom = -1;
    return;
  }
  const int32_t room = GSfloorGetCurrent();
  V3 now{};
  peopleGetPos(0, 0x64, &now);
  if (room != sLastRoom || room == 0) {
    sLastRoom = room, sLast = now;
    return;
  }
  const float d = std::hypot(now.x - sLast.x, now.z - sLast.z);
  sLast = now;
  if (d <= 0.01f || d > 30.f) return;  // standing, or a jump (warp, cutscene)
  S.carry += d / 5.f;
  static int warmCheck = 0;
  static bool warm = false;
  if (warmCheck-- <= 0) warm = Warm(), warmCheck = 120;  // the party doesn't change while walking
  while (S.carry >= 1.f) {
    S.carry -= 1.f;
    if (Count() > 0) S.walked++;
    for (Egg& e : S.hatch)
      if (e.nat != 0) e.steps += warm ? 2 : 1;
    if (Count() == 0) continue;
    if (++S.steps >= 256) {
      S.steps = 0;
      const int chance = Chance();
      if (S.wait.nat == 0 && chance > 0 && static_cast<int>(sRng() % 100) < chance) {  // none while the Day Care holds one
        S.wait = MakeEgg();
        std::fprintf(stderr, "[daycare] an egg (No. %u)%s: the Day Care holds it for TAKE EGG\n", static_cast<unsigned>(S.wait.nat), S.wait.shiny ? " (shiny)" : "");
      }
    }
  }
}

/* "send k", "take", "hatch": done says the request is finished (else it waits for the field) */
std::string Do(const std::string& cmd, bool safe, bool& ok, bool& done) {
  ok = false, done = true;
  if (!safe) return done = false, "Waiting for you to stand still in the field…";
  const size_t size = RecSize();
  if (size == 0) return "The game isn't ready yet.";
  if (cmd.rfind("send ", 0) == 0) {
    const int k = cmd[5] - '0';
    void* p = k >= 0 && k < 6 ? Party(k) : nullptr;
    if (p == nullptr) return "There's no Pokémon in that party slot.";
    if (Count() >= 2) return "The Day Care already has two Pokémon.";
    if (pokemonIsDarkPokemon(p) & 0xFF) return "A Shadow Pokémon can't stay at the Day Care.";
    if (pokemonBiosGetTamagoFlag(p) & 0xFF) return "An egg can't stay at the Day Care.";
    int others = 0;
    for (int i = 0; i < 6; i++) others += i != k && Party(i) != nullptr;
    if (others == 0) return "That's your last Pokémon: keep at least one with you.";
    Slot& s = S.slot[S.slot[0].used ? 1 : 0];
    s.used = true, s.size = static_cast<uint16_t>(size);
    std::memset(s.rec, 0, kMaxRec);
    std::memcpy(s.rec, p, size);
    /* the party closes up behind it */
    for (int i = k; i < 5; i++)
      std::memcpy(reinterpret_cast<void*>(heroGetStatus(nullptr, 3, static_cast<uint16_t>(i))), reinterpret_cast<void*>(heroGetStatus(nullptr, 3, static_cast<uint16_t>(i + 1))), size);
    std::memset(reinterpret_cast<void*>(heroGetStatus(nullptr, 3, 5)), 0, size);
    S.steps = 0;
    std::fprintf(stderr, "[daycare] party slot %d left at the Day Care (No. %d)\n", k, NatOf(s.rec));
    ok = true;
    return "It's at the Day Care now. Save your game to keep it there.";
  }
  if (cmd == "take") {
    int back = 0, pc = 0;
    for (Slot& s : S.slot) {
      if (!s.used) continue;
      bool toPc = false;
      void* to = FreeSlot(toPc);
      if (to == nullptr || s.size != size) break;
      std::memcpy(to, s.rec, size);
      s = Slot{};
      back++, pc += toPc;
    }
    if (back == 0) return Count() ? "There's no room in your party or your PC." : "The Day Care is empty.";
    S.steps = 0;
    ok = true;
    return Count() ? "One came back; there's no room for the other." : pc ? "They're back (the party was full, so some went to your PC). Save your game to keep it."
                                                                           : "They're back in your party. Save your game to keep it.";
  }
  if (cmd == "egg") {  // 0.5.9.1: the Day Care's egg into the hatchery
    if (S.wait.nat == 0) return "The Day Care has no egg for you yet.";
    for (Egg& e : S.hatch)
      if (e.nat == 0) {
        e = S.wait, e.steps = 0;
        S.wait = Egg{};
        ok = true;
        std::fprintf(stderr, "[daycare] the egg (No. %u) went to the hatchery (%d there now)\n", static_cast<unsigned>(e.nat), HatchCount());
        return "The egg is in the hatchery. Walk to hatch it, and save your game to keep it.";
      }
    return "The hatchery is full: hatch an egg first.";
  }
  if (cmd == "hatch") {  // every ready egg in the hatchery
    int hatched = 0, toPc = 0, shinies = 0;
    std::string why;
    for (Egg& e : S.hatch) {
      if (e.nat == 0 || static_cast<int>(e.steps) < Breed(e.nat).cycles * 256) continue;
      const int row = PortXD_RowOfNat(e.nat);
      /* 1.0: found where it was put (GiveAndFind): with a full party, "the PC's last Lv 5 of the species" could be an older
         one in a later box, which then took the egg's IVs (and, shiny, a new personality) instead of the baby */
      int32_t r = -3;
      void* baby = row > 0 ? GiveAndFind(row, 5, r) : nullptr;
      if (r == -2) { why = "There's no room in your party or your PC for more. Make some room, then hatch the rest."; break; }
      if (r < -1) { why = "The game could not make one of them."; continue; }
      if (baby != nullptr) {
        if (e.hasIv) {
          for (int k = 0; k < 3; k++) pokemonSetStatus(baby, 0, static_cast<uint16_t>(0x93 + e.iv[k]), 0, e.val[k]);
        } else {  // an egg from an older save: from the parents here now, as before
          int stat[6] = {0, 1, 2, 3, 4, 5};
          for (int i = 5; i > 0; i--) std::swap(stat[i], stat[sRng() % (i + 1)]);
          for (int k = 0; k < 3; k++) {
            Slot& from = S.slot[sRng() % 2];
            if (!from.used) continue;
            const uint16_t id = static_cast<uint16_t>(0x93 + stat[k]);
            pokemonSetStatus(baby, 0, id, 0, static_cast<uint32_t>(pokemonGetStatus(Rec(from), 0, id, 0) & 0x1F));
          }
          e.shiny = sRng() % 512 == 0;
        }
        if (e.shiny) MakeShiny(baby), shinies++;
        Refresh(baby);
        Mark(baby, 1);
      }
      std::fprintf(stderr, "[daycare] hatched No. %u%s%s\n", static_cast<unsigned>(e.nat), e.hasIv ? " (IVs from its parents)" : " (an older egg)", e.shiny ? ", shiny!" : "");
      e = Egg{};
      hatched++, toPc += r == -1;
    }
    if (hatched == 0) return why.empty() ? "No egg is ready yet: keep walking." : why;
    ok = true;
    std::string msg = hatched == 1 ? "It hatched" : std::to_string(hatched) + " hatched";
    msg += shinies ? (shinies == 1 ? "! A shiny one!" : "! " + std::to_string(shinies) + " shiny ones!") : "!";
    msg += toPc ? (toPc == hatched ? " Your party was full, so they went to your PC." : " Some went to your PC (the party was full).") : " They joined your party.";
    if (hatched == 1 && !toPc) msg = std::string("It hatched and joined your party!") + (shinies ? " A shiny one!" : "");
    return msg + (why.empty() ? "" : " " + why) + " Save your game to keep them.";
  }
  return "That request could not be read.";
}

/* the page's view */
std::string Json() {
  std::string j = "{\"n\":" + std::to_string(Count()) + ",\"p\":[";
  bool first = true;
  for (Slot& s : S.slot) {
    if (!s.used) continue;
    void* p = Rec(s);
    j += std::string(first ? "" : ",") + "{\"row\":" + std::to_string(pokemonBiosGetPokemonDataId(p)) + ",\"nat\":" + std::to_string(NatOf(p)) +
         ",\"lv\":" + std::to_string(pokemonBiosGetLevel(p)) + ",\"sex\":" + std::to_string(SexOf(p)) + "}";
    first = false;
  }
  j += "],\"chance\":" + std::to_string(Chance()) + ",\"walked\":" + std::to_string(S.walked) + ",\"egg\":" +
       (S.wait.nat ? "{\"nat\":" + std::to_string(S.wait.nat) + ",\"row\":" + std::to_string(PortXD_RowOfNat(S.wait.nat)) + "}" : std::string("null")) +
       ",\"hmax\":" + std::to_string(kHatchery) + ",\"warm\":" + (Warm() ? "1" : "0") + ",\"hatch\":[";
  bool firstEgg = true;
  for (const Egg& e : S.hatch) {
    if (e.nat == 0) continue;
    j += std::string(firstEgg ? "" : ",") + "{\"nat\":" + std::to_string(e.nat) + ",\"row\":" + std::to_string(PortXD_RowOfNat(e.nat)) + ",\"steps\":" +
         std::to_string(e.steps) + ",\"need\":" + std::to_string(Breed(e.nat).cycles * 256) + "}";
    firstEgg = false;
  }
  j += "]}";
  return j;
}

}  // namespace xd::daycare

/* gives a gift and finds it: party slot r, or the PC place that was empty before (not an older one of the species) */
static void* GiveAndFind(int32_t row, int32_t level, int32_t& r) {
  auto* base = static_cast<uint8_t*>(savedataGetStatus(nullptr, 3));
  std::vector<uint8_t*> empty;
  if (base != nullptr)
    for (int box = 0; box < xd::pcboxes::Count(); box++)
      for (int i = 0; i < 30; i++) {
        uint8_t* q = PcSlot(base, box, i);
        if (q != nullptr && !(pokemonCheckValid(q) & 0xFF)) empty.push_back(q);
      }
  r = PortXD_GiftPokemon(row, level, 0, 0, 0, 0, 0);
  void* p = nullptr;
  if (r >= 0 && r < 6) p = GiftedMon(r, row, level);
  else if (r == -1)
    for (uint8_t* q : empty)
      if ((pokemonCheckValid(q) & 0xFF) && pokemonBiosGetPokemonDataId(q) == row) p = q;
  return p;
}
/* marked after any change to its personality value (a shiny one gets a new one) */
static void MarkMade(void* p, int kind) { Mark(p, kind); }

/* a gift that is always shiny (0.5.8 achievement gifts); returns as PortXD_GiftPokemon does */
extern "C" int32_t PortXD_GiftPokemonShiny(int32_t row, int32_t level) {
  int32_t r = 0;
  void* p = GiveAndFind(row, level, r);
  if (p != nullptr) MakeShiny(p), Refresh(p), MarkMade(p, 2);
  std::fprintf(stderr, "[gift] shiny row %d Lv %d: %s (%d)\n", row, level, p ? "made shiny" : "not found", r);
  return r;
}

/* 0.5.9: a gift with something of its own (the Wailmer gift): friendship, a held item (0: none) and one extra move (0: none),
   put in the first empty move place, or the last place when all four are taken. Returns as PortXD_GiftPokemon does. */
extern "C" int32_t PortXD_GiftPokemonDressed(int32_t row, int32_t level, int32_t friendship, int32_t item, int32_t move) {
  int32_t r = 0;
  void* p = GiveAndFind(row, level, r);
  if (p != nullptr) {
    MarkMade(p, 2);
    if (friendship > 0) pokemonBiosSetFriend(p, static_cast<uint16_t>(friendship > 255 ? 255 : friendship));
    if (item > 0) pokemonBiosSetItemDataId(p, static_cast<uint16_t>(item));
    if (move > 0) {
      uint32_t at = 3;
      for (uint32_t i = 0; i < 4; i++)
        if (pokemon_GetPokemonWazaDataId(p, i) == 0) {
          at = i;
          break;
        }
      pokemon_SetPokemonWazaDataId(p, at, static_cast<uint16_t>(move));
      pokemon_SetPokemonWazaPp(p, at, wazaDB_GetPp(static_cast<uint16_t>(move)));
    }
  }
  std::fprintf(stderr, "[gift] row %d Lv %d: friendship %d, item %d, move %d: %s (%d)\n", row, level, friendship, item, move,
               p ? "set" : "not found", r);
  return r;
}

/* 0.5.9: Mew and Deoxys get the event flag (fateful encounter) the real ones carry. Without it Emerald's Mew and Deoxys
   don't obey, and the Gen 3 trade won't send them. Set on each one in the party and the PC that lacks it: the Mystery Gift
   Mew, the Citadark Deoxys, and ones already on a save. Returns how many were set. */
extern "C" int PortXD_MythicalEventFlags(void) {
  int n = 0;
  const auto fix = [&n](uint8_t* q) {
    if (q == nullptr || !(pokemonCheckValid(q) & 0xFF)) return;
    const uint16_t row = pokemonBiosGetPokemonDataId(q);
    if (row != 0x97 && row != 0x19A) return;           // Mew, Deoxys (the game's rows)
    if (q[0x30] | q[0x31] | q[0x32] | q[0x33]) return;  // has it already
    q[0x30] = 1;                                        // 32 bits, in the port's own (little-endian) order
    n++;
  };
  for (uint16_t i = 0; i < 6; i++) fix(reinterpret_cast<uint8_t*>(heroGetStatus(nullptr, 3, i)));
  if (auto* base = static_cast<uint8_t*>(savedataGetStatus(nullptr, 3)))
    for (int box = 0; box < xd::pcboxes::Count(); box++)
      for (int i = 0; i < 30; i++)
        if (uint8_t* q = PcSlot(base, box, i)) fix(q);
  if (n > 0) std::fprintf(stderr, "[gift] event flag set on %d Mew/Deoxys\n", n);
  return n;
}

/* 0.5.9: a Pokémon the companion gives, marked as made by it (kind as in sMade: 2 a gift, 3 fished, 4 revived) */
extern "C" int32_t PortXD_GiftPokemonMade(int32_t row, int32_t level, int32_t kind) {
  int32_t r = 0;
  void* p = GiveAndFind(row, level, r);
  MarkMade(p, kind);
  return r;
}
/* 0.5.9.1: a Pokémon caught in one of XD: DS's own battles (kind 5), marked by the catch hook (unown_field.cpp) */
extern "C" void PortXD_MarkMade(void* pokemon, int32_t kind) { MarkMade(pokemon, kind); }
/* how the companion made a Pokémon (its personality value), 0: not by the companion (as far as this save knows) */
extern "C" int32_t PortXD_MadeKind(uint32_t pid) {
  const auto it = sMade.find(pid);
  return it == sMade.end() ? 0 : it->second;
}
