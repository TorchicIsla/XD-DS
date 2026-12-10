/* The companion feed's GBA slot guests, rumors, Mystery Gifts and achievement rewards: split out of stream_overlay.cpp (0.6.0) without changes. */
#include "stream_overlay_in.h"

namespace xd::stream {
namespace in {

/* ---- dual-screen companion 0.5.0: a GBA game in the slot, rumors and Mystery Gifts ----
   GBA game in the slot (companion setting, the GBA ROM the player picked for Pokedex entries, the first boss beaten): each
   Poke Spot's last two rows (added at boot, common_rel.cpp) become two guests from that game, new each day: Pokemon XD itself
   doesn't give. The natives are scaled to 90 and each guest gets 5; a rare guest is one of the day's two about one day in four.
   Rumors: with the right game in the slot and a point in the story reached, a legendary is the next visitor at one spot
   (natives 0, the first guest row 100) until it is caught. Mystery Gifts: three achievements each give one Pokemon, once
   per save, through the game's own gift (PortXD_GiftPokemon), only while the player stands in the field.
   slot.js and rewards.js tell the page; companion_gift.txt is the page asking for a gift. Off on Pokemon XG. */
int LocalDay() {
  const std::time_t now = std::time(nullptr);
  const std::tm* lt = std::localtime(&now);
  if (lt == nullptr) return static_cast<int>(now / 86400);
  int y = lt->tm_year + 1900;
  const int m = lt->tm_mon + 1, d = lt->tm_mday;
  y -= m <= 2;
  const int era = (y >= 0 ? y : y - 399) / 400;
  const int yoe = y - era * 400;
  const int doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  const int doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return era * 146097 + doe - 719468;
}
/* the guests of each game, by Pokedex number; a number + 1000 is a rare guest.
   0.5.8: no guest of a family XD already has as a Shadow Pokemon (Slugma, Magby, Taillow, Electrike, Ponyta, Bagon, Shuppet,
   Cubone, Ekans, Tyrogue, Doduo, Bellsprout, Staryu left); Meditite (Ruby Rock), Volbeat (Ruby Cave), Nidoran♂ (FireRed Rock)
   and Magikarp (LeafGreen Oasis) came in. Krabby, Goldeen, Shuckle, Dratini and Larvitar are achievement gifts instead. */
const SlotGame kSlotGames[5] = {
    {"Ruby",
     {{327, 263, R_ + 255, 190, 307, 0, 0, 0}, {265, 311, 270, 191, 193, 72, 320, 0}, {313, 325, 198, 202, 74, 290, 0, 0}}},
    {"Sapphire",
     {{206, 225, 203, 0, 0, 0, 0, 0}, {278, R_ + 258, 298, 222, 211, 0, 0, 0}, {360, 314, R_ + 351, 92, 109, 95, 0, 0}}},  // 0.5.9: Slakoth, Anorith, Skarmory, Whismur, Heracross (Greevil) are Shadow Pokemon now; Relicanth comes with Wailord
    {"Emerald",
     {{331, 324, 185, 161, 0, 0, 0, 0}, {R_ + 252, 370, 366, 0, 0, 0, 0, 0}, {200, 215, 163, 0, 0, 0, 0, 0}}},  // 0.5.9: Absol, Feebas, Corphish, Chinchou, Beldum, Mantine (Greevil) are Shadow Pokemon now
    {"FireRed",
     {{R_ + 4, 209, 39, 0, 0, 0, 0, 0}, {43, 25, R_ + 1, 79, 172, 0, 0, 0}, {35, 63, 238, 174, 132, 0, 0, 0}}},  // 0.5.9: Nidoran♂, Aerodactyl, Horsea, Porygon are Shadow Pokemon now; Jigglypuff to the Rock; Kabuto, Omanyte only from Kaminko's fossils
    {"LeafGreen",
     {{352, 234, 241, 29, 0, 0, 0, 0}, {R_ + 357, 223, 339, 129, R_ + 7, 0, 0, 0},  // 0.5.9: Lileep, Seviper are Shadow Pokemon now; Unown is found around Orre
      {358, 235, 173, 66, 312, 0, 0, 0}}},
};
/* story steps (speedrun.cpp kSplits): 9 the Snagem boss, 10 the Key Lair admin, 13 Greevil (the end) */
struct RumorDef {
  const char* id;
  int game, nat, spot, level, step;
  bool birds; // the three legendary birds purified first
};
/* the legendary homes (the test kit's ids, names and places; Duking's letters, pda_mail.cpp, are in this order too).
   0.5.9.1: this order is the code's own: a home's place in the data file's list is found by its species (kHomeNats), so the
   list may be reordered or added to without mixing up the chains, the letters or a save's caught marks. */
const int kHomeNats[] = {377, 378, 379, 380, 381, 383, 382, 384, 250, 244, 243, 245, 150, 386};
static_assert(sizeof kHomeNats / sizeof kHomeNats[0] == kHomeIdCount, "one National Dex number per home id");
/* the data file's place of the home with this index here (-1: not in the list), and the reverse (-1: not one of these) */
int HomeListIndexOf(int slot) {
  if (slot < 0 || slot >= kHomeIdCount) return -1;
  const int n = std::min(PortXD_LegendHomeCount(), 32);
  for (int i = 0; i < n; i++)
    if (PortXD_LegendHomeNat(i) == kHomeNats[slot]) return i;
  return -1;
}
int HomeSlotOf(int listIndex) {
  if (listIndex < 0) return -1;
  const int nat = PortXD_LegendHomeNat(listIndex);
  for (int k = 0; k < kHomeIdCount; k++)
    if (kHomeNats[k] == nat) return k;
  return -1;
}
const char* const kHomeIds[] = {"regirock", "regice", "registeel", "latias", "latios", "groudon", "kyogre", "rayquaza", "hooh", "entei", "raikou", "suicune", "mewtwo", "deoxys"};
const char* const kHomeNames[] = {"Regirock", "Regice", "Registeel", "Latias", "Latios", "Groudon", "Kyogre", "Rayquaza", "Ho-Oh", "Entei", "Raikou", "Suicune", "Mewtwo", "Deoxys"};
const char* const kHomePlaces[] = {"Rock Poké Spot", "Cave Poké Spot", "Cipher Key Lair", "Phenac City", "Phenac City, after Latias", "by Kaminko's house", "Gateon Port",
                                   "Realgam Tower", "Agate Village", "Pyrite Town", "Outskirt Stand", "Oasis Poké Spot", "Cipher Lab", "Citadark Isle"};
const RumorDef kRumors[4] = {
    {"groudon", 0, 383, 0, 40, 9, false},
    {"kyogre", 1, 382, 1, 45, 10, false},
    {"rayquaza", 2, 384, 2, 70, 13, false},
    {"hooh", 3, 250, 0, 70, 13, true},
};
struct GiftDef {
  const char* id;
  int nat, level;
};
/* wailmer (0.5.8): the first key for the Regis (level it to Wailord), given at Gateon Port; 0.5.9: unlocked by the first visit there */
constexpr int kGiftCount = 4;
const GiftDef kGifts[kGiftCount] = {{"jirachi", 385, 10}, {"mew", 151, 10}, {"celebi", 251, 10}, {"wailmer", 320, 10}};  // 0.5.9: Lv 10 (it now comes on the first visit to Gateon Port)

/* which gifts this save has received (a section of the save's companion file, kept with the save) */
uint8_t sGiftsGot = 0;
/* 0.5.9: whether Gateon Port's sailor mentions the Wailmer gift (fossils.cpp): unlocked (the first visit) and not received yet */
extern "C" int PortXD_WailmerHintWanted(void) { return !PortXD_IsXG() && !(sGiftsGot & 8u) && GateonVisited() ? 1 : 0; }
struct GiftsSaveExt {
  GiftsSaveExt() {
    xd::saveext::Handler h;
    h.name = "companion_gifts";
    h.version = 1;
    h.required = false;
    h.save = [] { return sGiftsGot != 0 ? std::vector<uint8_t>{sGiftsGot} : std::vector<uint8_t>{}; };
    h.load = [](const uint8_t* d, size_t n, uint16_t v) {
      if (v != 1 || n != 1) return false;
      sGiftsGot = static_cast<uint8_t>(d[0] & 15);  // Jirachi, Mew, Celebi, Wailmer (0.5.9: Wailmer's bit was dropped on load)
      return true;
    };
    h.reset = [] { sGiftsGot = 0; };
    xd::saveext::Register(h);
  }
} sGiftsSaveExt;

/* what the slot, the rumors and the gifts read from the game (RewardsTick fills it; SlotTick uses it) */
RewardWorld sWorld;

std::string SlotGameOfEntries() {
  std::ifstream f(sFolder / "entries.js");
  char head[96] = {};
  if (f) f.read(head, sizeof head - 1);
  const char* g = std::strstr(head, "\"game\":\"");
  if (g == nullptr) return "";
  g += 8;
  const char* e = std::strchr(g, '"');
  return e != nullptr ? std::string(g, e) : "";
}

/* species rows XD itself gives (for Mew): the story's Shadow Pokemon, the Poke Spots' own Pokemon, the gifts and trades */
void XdGives(const RewardWorld& w, std::set<u16>& rows, std::vector<u16>& starters) {
  const auto add = [&](int nat) {
    const auto it = w.rowOf.find(nat);
    if (it != w.rowOf.end()) rows.insert(it->second);
  };
  std::vector<u16> shadows(256);
  const int n = PortXD_StoryShadowSpecies(shadows.data(), static_cast<int>(shadows.size()));
  for (int i = 0; i < n; i++)
    if (shadows[i] != 0 && shadows[i] < *pokemon_data_number) rows.insert(shadows[i]);
  for (int sp = 0; sp < 3; sp++) {
    uint32_t count = 0;
    auto* list = static_cast<SpotRowView*>(PortXD_SpotList(sp, &count));
    if (list == nullptr || count > 64) continue;
    const uint32_t own = count > static_cast<uint32_t>(PortXD_SpotGuestRows()) ? count - PortXD_SpotGuestRows() : count;
    for (uint32_t k = 0; k < own; k++)
      if (list[k].id != 0 && list[k].id < *pokemon_data_number) rows.insert(list[k].id);
  }
  for (int nat : {133, 239, 307, 213, 246, 446, 438}) add(nat); // Eevee, the trades (Elekid, Meditite, Shuckle, Larvitar), Munchlax, Bonsly
  for (int nat : {152, 155, 158}) { // the Mt. Battle prize: one of the three counts
    const auto it = w.rowOf.find(nat);
    if (it != w.rowOf.end()) starters.push_back(it->second);
  }
}

/* 0.5.9: the trade page's legality tags. Whether a Pokémon of this species row (or the earliest form of its family) is one
   the original XD gives outside its Shadow Pokémon: Eevee, the trades (Elekid, Meditite, Shuckle, Larvitar), the Mt. Battle
   prize starters and the Poké Spots' own Pokémon. 1 yes, 0 no, -1 not known yet (the game's tables not read). */
extern "C" int PortXD_XdGivesFamily(uint16_t row) {
  static std::set<u16> roots;
  const auto root = [](u16 r) {
    for (int i = 0; i < 8; i++) {
      const auto* sp = xd::pokedex::Find(r);
      if (sp == nullptr || sp->evolvesFrom == 0 || sp->evolvesFrom == r) break;
      r = sp->evolvesFrom;
    }
    return r;
  };
  if (roots.empty()) {
    if (!sWorld.ok || sWorld.rowOf.empty()) return -1;
    for (int nat : {133, 239, 307, 213, 246, 152, 155, 158}) {
      const auto it = sWorld.rowOf.find(nat);
      if (it != sWorld.rowOf.end()) roots.insert(root(it->second));
    }
    for (int sp = 0; sp < 3; sp++) {
      uint32_t count = 0;
      auto* list = static_cast<SpotRowView*>(PortXD_SpotList(sp, &count));
      if (list == nullptr || count > 64) continue;
      const uint32_t own = count > static_cast<uint32_t>(PortXD_SpotGuestRows()) ? count - PortXD_SpotGuestRows() : count;
      for (uint32_t k = 0; k < own; k++)
        if (list[k].id != 0 && list[k].id < *pokemon_data_number) roots.insert(root(list[k].id));
    }
    if (roots.empty()) return -1;
  }
  return roots.count(root(row)) ? 1 : 0;
}

/* ---- achievement item rewards (0.5.0): CLAIM on the companion, the item goes to the Bag in the field, once per save ----
   The items are found by their names on the player's disc (nothing of the game in the app). */
/* the Johto starters for "Hero of Orre": the claim id is storyend + c / y / t; the two not picked visit the Poke Spots
   (Cyndaquil the Rock, Chikorita the Oasis, Totodile the Cave) until the player catches them */
const int kJohto[3] = {152, 155, 158};
const char kJohtoKey[3] = {'c', 'y', 't'};
const int kJohtoSpot[3] = {1, 0, 2};
int JohtoPick();  // the starter this save picked (0: none yet), from sClaimed
const ClaimDef kClaims[] = {
    {"six", "Great Ball", 5},       {"snag5", "Nest Ball", 10},      {"snag10", "Ultra Ball", 5},      {"story3", "Poke Snack", 20},
    {"visit10", "Shuckle", 1, 213, 20},        {"colo1", "Scope Lens", 1},      {"snag25", "Ultra Ball", 10},     {"pur5", "Joy Scent", 5},
    {"pur10", "Excite Scent", 5},   {"dex100S", "Great Ball", 10},   {"dex50B", "Net Ball", 10},       {"story7", "TM43", 1},
    {"colo2", "Shell Bell", 1},     {"snag50", "Timer Ball", 10},    {"story11", "Ultra Ball", 10},    {"pur25", "Vivid Scent", 5},
    {"lv50", "TM46", 1},            {"win50", "TM37", 1},            {"trade5", "TM07", 1},            {"storyend", "Johto starter", 1, -1, 30},
    {"legend0", "Master Ball", 1},
    {"snag83", "Leftovers", 1},     {"dex100P", "TM21", 1},          {"dex200S", "Rare Candy", 3},     {"visitall", "TM28", 1},
    {"item50", "Nugget", 3},        {"egg", "PP Max", 2},            {"lv100", "Rare Candy", 5},       {"win150", "Choice Band", 1},
    {"colo3", "Dratini", 1, 147, 30, true},      {"cds", "King's Rock", 1},       {"bingo", "Rare Candy", 3},       {"mtsnag", "Ultra Ball", 10},
    {"mtpur", "Rare Candy", 3},     {"guest1", "Poke Snack", 10},    {"rare1", "Ultra Ball", 5},       {"cart", "Rare Candy", 3},
    {"five", "PP Max", 3},          {"rumor1", "Timer Ball", 10},    {"rumor4", "Rare Candy", 5},      {"shiny", "Ultra Ball", 10},
    /* 0.5.9: a fossil for a trade with each GBA game (fossils.cpp; Kaminko revives them) */
    {"linkfr", "Helix Fossil", 1, 0, 0, false, 0},  {"linklg", "Dome Fossil", 1, 0, 0, false, 1}, {"linkru", "Root Fossil", 1, 0, 0, false, 2},
    {"linksa", "Claw Fossil", 1, 0, 0, false, 3},   {"linkem", "Old Amber", 1, 0, 0, false, 4},
    {"dock", "Krabby", 1, 98, 10},  {"item10", "Goldeen", 1, 118, 10}, {"win200", "Larvitar", 1, 246, 30, true},
};
const int kClaimCount = static_cast<int>(sizeof kClaims / sizeof kClaims[0]);

/* letters and digits only, upper case; "TM07" and "TM 7" both become "TM7" (é and other marks drop out on both sides) */
std::string ItemKey(const std::string& name) {
  std::string o;
  for (size_t i = 0; i < name.size(); i++) {
    const unsigned char c = static_cast<unsigned char>(name[i]);
    if (c == 0xC3 && i + 1 < name.size() && (static_cast<unsigned char>(name[i + 1]) == 0xA9 || static_cast<unsigned char>(name[i + 1]) == 0x89)) {
      o += 'E'; // é / É (POKé SNACK)
      i++;
    } else if (c < 0x80 && std::isalnum(c)) {
      o += static_cast<char>(std::toupper(c));
    }
  }
  if (o.size() > 2 && o[0] == 'T' && o[1] == 'M' && std::isdigit(static_cast<unsigned char>(o[2]))) {
    size_t i = 2;
    while (i + 1 < o.size() && o[i] == '0') i++;
    o = "TM" + o.substr(i);
  }
  return o;
}
std::map<std::string, ItemFound> sItemsByKey;
bool sItemsRead = false;
const ItemFound* FindItem(const char* english) {
  if (!sItemsRead) {
    int named = 0;
    for (u16 i = 1; i < 0x400; i++) {
      if (!itemDataCheckValid(i)) continue;
      void* p = itemDataBiosGetPtr(i);
      const u32 key = p != nullptr ? itemDataBiosGetName(p) : 0;
      if (key == 0) continue;
      const std::string name = Utf8Of(GSmsgGetGSchar(key));
      if (name.empty()) continue;
      named++;
      const std::string k = ItemKey(name);
      if (!k.empty() && !sItemsByKey.count(k)) sItemsByKey[k] = ItemFound{i, name};
      /* a TM by its machine number too: the game's TM names aren't "TM07" text (build 17: every TM reward was not found),
         and with TM move names on they are the move's name */
      const u32 machine = itemDataBiosGetWazaMachineNo(p);
      if (machine < 100) sItemsByKey["TM" + std::to_string(machine + 1)] = ItemFound{i, name};
    }
    sItemsRead = named > 50; // the game's text not loaded yet: try again later
    if (!sItemsRead) sItemsByKey.clear();
    else std::fprintf(stderr, "[companion] item names ready: %d of the game's items read (%zu names to look up by)\n", named, sItemsByKey.size());  // 0.5.9.1
  }
  const auto it = sItemsByKey.find(ItemKey(english));
  if (it != sItemsByKey.end()) return &it->second;
  /* not found: say so once per name, with what the game's list holds, and read the list again a little later (it may have
     been read while the game's text was still changing) */
  static std::set<std::string> told;
  static int rereads = 0;
  if (told.insert(english).second) {
    std::string some;
    int n = 0;
    for (const auto& [k, v] : sItemsByKey)
      if (n++ < 12) some += (some.empty() ? "" : ", ") + v.name;
    std::fprintf(stderr, "[companion] reward item \"%s\" (%s) not among the game's %zu item names (%s ...)\n", english, ItemKey(english).c_str(),
                 sItemsByKey.size(), some.c_str());
  }
  if (sItemsRead && rereads < 5) sItemsRead = false, sItemsByKey.clear(), rereads++;
  return nullptr;
}

/* which rewards this save has claimed: achievement ids, kept with the save */
std::set<std::string> sClaimed;
int JohtoPick() {
  for (int nat : kJohto)
    if (sClaimed.count("jstarter" + std::to_string(nat))) return nat;
  return 0;
}
struct ClaimsSaveExt {
  ClaimsSaveExt() {
    xd::saveext::Handler h;
    h.name = "companion_claims";
    h.version = 1;
    h.required = false;
    h.save = [] {
      std::string t;
      for (const std::string& id : sClaimed) t += (t.empty() ? "" : ",") + id;
      return std::vector<uint8_t>(t.begin(), t.end());
    };
    h.load = [](const uint8_t* d, size_t n, uint16_t v) {
      if (v != 1 || n > 4096) return false;
      sClaimed.clear();
      std::string id;
      for (size_t i = 0; i <= n; i++) {
        const char c = i < n ? static_cast<char>(d[i]) : ',';
        if (c == ',') {
          if (!id.empty()) sClaimed.insert(id);
          id.clear();
        } else if (std::isalnum(static_cast<unsigned char>(c)) && id.size() < 16) {
          id += c;
        }
      }
      return true;
    };
    h.reset = [] { sClaimed.clear(); };
    xd::saveext::Register(h);
  }
} sClaimsSaveExt;

/* the test kit's overrides (this session only, never saved): gifts as if unlocked, one rumor forced live */
uint8_t sKitGift = 0;
int sKitRumor = -1;
bool sSlotNow = false, sRewardsNow = false;

std::string sGiftResult, sClaimResult;
std::string sQuietWhy;  // set by CompanionLive each frame
void RewardsTick(int tick, bool quiet) {
  std::error_code ec;
  const fs::path req = sFolder / "companion_gift.txt", claimReq = sFolder / "companion_claim.txt";
  const bool due = tick % 300 == 140 || sRewardsNow; // 440 and 1040: just before SlotTick (450 of each 600)
  if (!due && tick % 30 != 11) return;
  const bool asked = fs::exists(req, ec), claimAsked = fs::exists(claimReq, ec);
  if (!due && !asked && !claimAsked) return;
  sRewardsNow = false;
  if (floordata == nullptr || GSfloorGetCurrent() == 0 || pokemon_data == nullptr || pokemon_data_number == nullptr) return;
  RewardWorld w;
  w.ok = true;
  w.xg = PortXD_IsXG() != 0;
  {
    std::ifstream f(sFolder / "companion_settings.txt");
    std::string line;
    while (f && std::getline(f, line))
      if (line.rfind("slot=1", 0) == 0) w.setting = true;
      else if (line.rfind("legends=0", 0) == 0) w.legends = false;
      else if (line.rfind("pdamail=0", 0) == 0) w.pdamail = false;
      else if (line.rfind("daycare=0", 0) == 0) w.daycare = false;
  }
  const std::string gameName = SlotGameOfEntries();
  for (int g = 0; g < 5; g++)
    if (gameName == kSlotGames[g].name) w.game = g;
  w.boss = PortXD_StoryStep(0, nullptr, nullptr) == 1;
  for (u16 r = 1; r < *pokemon_data_number && r < 0x2000; r++) {
    const int nat = pokemon_data[r].numPokemon;
    if (nat > 0 && !w.rowOf.count(nat)) w.rowOf[nat] = r;
  }
  xd::pokedex::RefreshPlayer();
  const std::set<uint16_t>& caught = xd::pokedex::Player().caught;
  const auto hasCaught = [&](int nat) {
    const auto it = w.rowOf.find(nat);
    return it != w.rowOf.end() && caught.count(it->second) != 0;
  };
  int v[14];
  for (int& x : v) x = -1;
  PortXD_GameProgress(v, 14);
  /* the three legendary birds (Articuno, Zapdos, Moltres): purified Shadow rows of their species */
  int birds = 0;
  for (int nat : {144, 145, 146}) {
    const auto it = w.rowOf.find(nat);
    bool done = false;
    for (uint32_t i = 1; it != w.rowOf.end() && i < darkPokemonList_number && i < 512 && !done; i++)
      done = darkPokemonList[i] == it->second && darkPokemonBiosGetReliveFlag(static_cast<u16>(i));
    birds += done ? 1 : 0;
  }
  /* 0.5.8: the legendary homes (unown_field.cpp) and their chains. Not tied to the GBA game in the slot: only XD's story,
     the chain and the keys. Only a catch in the legendary's own battle counts (unown_field's "legend_homes" marks), so one
     traded in skips nothing. 0.5.9.1: each legendary is found in the list by its species (kHomeNats), not by its place. */
  const int homeCount = std::min(PortXD_LegendHomeCount(), 32);
  uint16_t homeRow[32] = {};
  for (int i = 0; i < homeCount; i++) {
    const auto it = w.rowOf.find(PortXD_LegendHomeNat(i));
    homeRow[i] = it != w.rowOf.end() ? static_cast<uint16_t>(it->second) : 0;
  }
  const uint32_t here = PortXD_LegendHomesCaught();
  const auto got = [&](int i) { return i >= 0 && ((here >> i) & 1) != 0; };  // i: a place in the list (-1: not there)
  /* the keys for the Regis: a Wailord and a Relicanth in the party, both the player's own (their trainer ID) */
  bool wailord = false, relicanth = false, wailordAny = false, relicanthAny = false;  // in the party; anywhere (party or PC)
  if (const Hero* hero = static_cast<const Hero*>(savedataGetStatus(nullptr, 2))) {
    const u32 me = hero->getHeroRnd();
    const auto rowOfNat = [&](int nat) { const auto it = w.rowOf.find(nat); return it != w.rowOf.end() ? it->second : -1; };
    const int wRow = rowOfNat(321), rRow = rowOfNat(369);
    const auto own = [&](void* rec, bool party) {
      if (rec == nullptr || !(pokemonCheckValid(rec) & 0xFF) || pokemonBiosGetCatchTrainerRnd(rec) != me) return;
      const int sp = pokemonBiosGetPokemonDataId(rec);
      if (sp == wRow) wailordAny = true, wailord |= party;
      if (sp == rRow) relicanthAny = true, relicanth |= party;
    };
    for (int slot = 0; slot < 6; slot++) own(reinterpret_cast<void*>(heroGetStatus(nullptr, 3, static_cast<u16>(slot))), true);
    constexpr size_t kBoxBytes = 20 + 30 * 0xC4;  // the PC: 8 boxes of 30 (as pokedex_data.cpp reads them)
    if (uint8_t* base = static_cast<uint8_t*>(savedataGetStatus(nullptr, 3)))
      for (int box = 0; box < 8; box++)
        for (int i = 0; i < 30; i++) own(base + static_cast<size_t>(box) * kBoxBytes + 20 + static_cast<size_t>(i) * 0xC4, false);
  }
  bool lugia = false;
  if (const auto it = w.rowOf.find(249); it != w.rowOf.end())
    for (uint32_t i = 1; i < darkPokemonList_number && i < 512 && !lugia; i++)
      lugia = darkPokemonList[i] == it->second && darkPokemonBiosGetReliveFlag(static_cast<u16>(i));
  const bool afterKeyLair = PortXD_StoryStep(10, nullptr, nullptr) == 1, afterStory = PortXD_StoryStep(13, nullptr, nullptr) == 1;
  w.relicanth = !w.xg && w.legends && wailordAny && !relicanthAny && w.rowOf.count(369) != 0;
  /* the two Johto starters not picked visit their Poke Spots, with or without a GBA game, until caught */
  const int jpick = JohtoPick();
  for (int j = 0; j < 3; j++)
    w.jstarter[kJohtoSpot[j]] = !w.xg && jpick != 0 && kJohto[j] != jpick && w.rowOf.count(kJohto[j]) && !hasCaught(kJohto[j]) ? kJohto[j] : 0;
  uint32_t live = 0;
  const auto unlock = [&](int i, bool yes) { if (i >= 0 && yes) live |= 1u << i; };
  if (!w.xg && w.legends) {
    /* each one's place in the list, by kHomeIds' order (0.5.9.1) */
    const auto at = [](int slot) { return HomeListIndexOf(slot); };
    const int regirock = at(0), regice = at(1), registeel = at(2), latias = at(3), latios = at(4), groudon = at(5), kyogre = at(6),
              rayquaza = at(7), hooh = at(8), entei = at(9), raikou = at(10), suicune = at(11), mewtwo = at(12), deoxys = at(13);
    for (int i : {regirock, regice, registeel}) unlock(i, afterKeyLair && wailord && relicanth);
    for (int i : {latias, latios}) unlock(i, afterStory && got(regirock) && got(regice) && got(registeel));
    unlock(groudon, got(latias));
    unlock(kyogre, got(latios));
    unlock(rayquaza, got(groudon) && got(kyogre));
    unlock(hooh, afterStory && birds >= 3);
    for (int i : {entei, raikou, suicune}) unlock(i, got(hooh));
    unlock(mewtwo, got(entei) && got(raikou) && got(suicune) && lugia);
    bool all = true;  // Deoxys: every other one of these caught
    for (int k = 0; k < kHomeIdCount; k++)
      if (k != 13) all &= got(at(k));
    unlock(deoxys, all);
  }
  const uint32_t chainLive = live;  // unlocked by the chains
  if (sKitRumor >= 0 && sKitRumor < homeCount && !w.xg) live |= 1u << sKitRumor;  // the test kit: even if caught already
  PortXD_LegendHomes(homeRow, live & ~(sKitRumor >= 0 ? here & ~(1u << sKitRumor) : here));
  if (sKitRumor >= 0 && got(sKitRumor)) PortXD_LegendHomesSetCaught(here & ~(1u << sKitRumor));  // forced: back for another test
  /* Duking's letter for each unlocked legendary, as real mail in the P★DA (pda_mail.cpp), once */
  if (w.pdamail && !w.xg)
    for (int i = 0; i < homeCount; i++) {
      const int letter = HomeSlotOf(i);  // 0.5.9.1: the letters are in kHomeIds' order; a home not among them has none
      if (letter >= 0 && ((((chainLive >> i) & 1) && !got(i)) || i == sKitRumor)) PortXD_MailDeliver(letter);  // the test kit's unlock sends its letter too
    }
  /* 0.5.9: Kaminko's letter (Complete Pokedex, after the story, a fossil never had): come to the manor */
  {
    const engine::settings::Registry& reg = engine::settings::Global();
    const size_t ci = reg.Find("gameplay.complete_dex");
    xd::fossils::SetComplete(!w.xg && ci != engine::settings::kNoSetting && reg.ValueOf(ci).i != 0);
  }
  if (w.pdamail && !w.xg && xd::fossils::WantsLetter()) PortXD_MailDeliver(xd::pdamail::KaminkoLetter());
  /* 0.5.9: the Wailmer gift's letter (from "???", Duking not met yet) on the first visit to Gateon Port, until it is received */
  if (w.pdamail && !w.xg && !(sGiftsGot & 8u) && GateonVisited()) PortXD_MailDeliver(xd::pdamail::WailmerLetter());
  /* rumors (the companion: SPECIAL page, Duking's mail on Home): one per home */
  std::string rumors;
  for (int i = 0; i < homeCount; i++) {
    const int slot = HomeSlotOf(i);  // 0.5.9.1: its id by species (a home not among kHomeIds is left out, as before)
    if (slot < 0) continue;
    const int nat = PortXD_LegendHomeNat(i);
    const bool isLive = ((live >> i) & 1) && !got(i);
    for (int k = 0; k < 4; k++)
      if (kRumors[k].nat == nat && isLive && w.rumor < 0) w.rumor = k, w.force = sKitRumor == i;
    rumors += std::string(rumors.empty() ? "" : ",") + "{\"id\":\"" + kHomeIds[slot] + "\",\"nat\":" + JNum(nat) + ",\"row\":" + JNum(homeRow[i]) + ",\"live\":" + (isLive ? "1" : "0") +
              ",\"caught\":" + (got(i) ? "1" : "0") + ",\"test\":" + (sKitRumor == i ? "1" : "0") + ",\"birds\":" + JNum(birds) + ",\"story\":" + (afterStory ? "1" : "0") +
              ",\"keylair\":" + (afterKeyLair ? "1" : "0") + ",\"keys\":" + JNum((wailord ? 1 : 0) + (relicanth ? 2 : 0)) + "}";
  }
  /* gifts: Jirachi (Mt. Battle's 100 in one run), Mew (every Pokemon XD itself gives, caught), Celebi (every Shadow Pokemon purified) */
  std::set<u16> gives;
  std::vector<u16> starters;
  XdGives(w, gives, starters);
  int mewHave = 0;
  for (u16 row : gives) mewHave += caught.count(row) ? 1 : 0;
  bool starter = false;
  for (u16 row : starters) starter = starter || caught.count(row) != 0;
  const int mewNeed = static_cast<int>(gives.size()) + (starters.empty() ? 0 : 1);
  mewHave += starter ? 1 : 0;
  /* Celebi: every story Shadow Pokemon purified, the count XD's own extra ending reads (More Shadow Pokemon's Mt. Battle extras
     have achievements of their own and are left out) */
  const int shadowAll = v[2] > 0 ? v[2] : 0, shadowPur = v[3] > 0 ? v[3] : 0;
  const int have[kGiftCount] = {v[12] == 1 && afterStory ? 1 : 0,  // Jirachi: post-game only, like the legendaries
                                 mewHave, shadowPur, GateonVisited() ? 1 : 0}, need[kGiftCount] = {1, mewNeed, shadowAll, 1};
  bool ready[kGiftCount];
  for (int k = 0; k < kGiftCount; k++) ready[k] = !w.xg && ((need[k] > 0 && have[k] >= need[k]) || ((sKitGift >> k) & 1));
  /* a gift the page asked for: given only in the field (no battle, menu or message box) */
  std::string wait;
  if (asked) {
    std::string line;
    {
      std::ifstream f(req);
      std::getline(f, line);
    }
    char id[16] = {};
    long nonce = 0;
    const bool parsed = std::sscanf(line.c_str(), "%15[a-z],%ld", id, &nonce) == 2;
    const int32_t win = windowGetActiveID();
    const bool safe = quiet && win == 0 && !PortMenu_Active() && !PortMenu_Pending() && !PortXD_PcTradeBusy();
    int k = -1;
    for (int i = 0; i < kGiftCount && parsed; i++)
      if (std::strcmp(id, kGifts[i].id) == 0) k = i;
    const int32_t floorNow = GSfloorGetCurrent();
    std::string msg;
    bool ok = false, done = true;
    if (k < 0) msg = "That gift request could not be read.";
    else if (w.xg) msg = "Mystery Gifts are off on Pokémon XG.";
    else if (sGiftsGot & (1u << k)) msg = "This save already received it.";
    else if (!ready[k]) msg = "Not unlocked yet.";
    else if (k == 3 && !(floorNow >= 0x90 && floorNow <= 0xA2)) msg = "Go to Gateon Port to receive it.";
    else if (!safe) done = false, wait = "Waiting for you to stand still in the field…";
    /* 0.5.9.1: the Wailmer comes with its Mystic Water or not yet (the item list is read from the game's text: until the
       name is found, the request waits instead of giving it without the item) */
    else if (k == 3 && FindItem("Mystic Water") == nullptr) done = false, wait = "Getting its Mystic Water ready…";
    else {
      const auto it = w.rowOf.find(kGifts[k].nat);
      /* 0.5.9: the Wailmer gift has taken a shine to you (friendship 220), holds a Mystic Water and knows Body Slam (34),
         one of Wailmer's own egg moves */
      const ItemFound* water = k == 3 ? FindItem("Mystic Water") : nullptr;
      const int32_t r = it == w.rowOf.end() ? -3
                        : k == 3            ? PortXD_GiftPokemonDressed(it->second, kGifts[k].level, 220, water ? water->id : 0, 34)
                                            : PortXD_GiftPokemonMade(it->second, kGifts[k].level, 2);
      ok = r >= 0 || r == -1;
      if (ok) sGiftsGot = static_cast<uint8_t>(sGiftsGot | (1u << k));
      if (ok) PortXD_MythicalEventFlags();  // 0.5.9: the Mew gift gets its event flag (day_care.cpp)
      msg = r >= 0 ? "It joined your party. Save your game to keep it."
            : r == -1 ? "Your party is full, so it went to your PC. Save your game to keep it."
            : r == -2 ? "There's no room in your party or your PC. Make some room, then try again."
                      : "The game could not make this Pokémon.";
      std::fprintf(stderr, "[companion] Mystery Gift %s: %s (%d)\n", kGifts[k].id, ok ? "given" : "not given", r);
    }
    if (done) {
      fs::remove(req, ec);
      sGiftResult = "{\"n\":" + std::to_string(nonce) + ",\"ok\":" + (ok ? "1" : "0") + ",\"msg\":" + JsonString(msg) + "}";
    }
  }
  /* an item reward the page asked for: in the field, like the gifts; the page only offers it once the achievement is unlocked */
  if (claimAsked) {
    std::string line;
    {
      std::ifstream f(claimReq);
      std::getline(f, line);
    }
    char id[20] = {};
    long nonce = 0;
    const bool parsed = std::sscanf(line.c_str(), "%16[A-Za-z0-9],%ld", id, &nonce) == 2;
    const bool safe = quiet && windowGetActiveID() == 0 && !PortMenu_Active() && !PortMenu_Pending() && !PortXD_PcTradeBusy();
    int k = -1, pick = 0;
    for (int i = 0; i < kClaimCount && parsed; i++)
      if (std::strcmp(id, kClaims[i].ach) == 0) k = i;
    /* Hero of Orre: storyendc / storyendy / storyendt */
    if (k < 0 && parsed && std::strlen(id) == 9 && std::strncmp(id, "storyend", 8) == 0)
      for (int j = 0; j < 3; j++)
        if (id[8] == kJohtoKey[j])
          for (int i = 0; i < kClaimCount; i++)
            if (kClaims[i].nat == -1) k = i, pick = kJohto[j];
    const bool mon = k >= 0 && kClaims[k].nat != 0;
    const int nat = k < 0 ? 0 : kClaims[k].nat == -1 ? pick : kClaims[k].nat;
    const bool fossil = k >= 0 && kClaims[k].fossil >= 0;
    const ItemFound* item = k >= 0 && !mon && !fossil ? FindItem(kClaims[k].item) : nullptr;
    const auto rowIt = w.rowOf.find(nat);
    std::string msg;
    bool ok = false, done = true;
    if (k < 0) msg = "That reward request could not be read.";
    else if (w.xg) msg = "Rewards are off on Pokémon XG.";
    else if (sClaimed.count(kClaims[k].ach)) msg = "This save already claimed it.";
    else if (mon && nat == 0) msg = "Pick one of the three first.";
    else if (mon && rowIt == w.rowOf.end()) msg = "This game has no " + std::string(kClaims[k].item) + ".";
    else if (!mon && !fossil && item == nullptr) msg = "This game has no item called " + std::string(kClaims[k].item) + ".";
    else if (!safe) done = false, wait = "Waiting for you to stand still in the field…";
    else if (fossil) {
      xd::fossils::Give(kClaims[k].fossil);
      sClaimed.insert(kClaims[k].ach);
      ok = true;
      msg = std::string(kClaims[k].item) + " is yours. Kaminko can revive it: talk to him at his manor. Save your game to keep it.";
      std::fprintf(stderr, "[companion] reward %s: %s given\n", kClaims[k].ach, kClaims[k].item);
    } else if (mon) {
      const int32_t r = kClaims[k].shiny ? PortXD_GiftPokemonShiny(rowIt->second, kClaims[k].level) : PortXD_GiftPokemonMade(rowIt->second, kClaims[k].level, 2);
      ok = r >= 0 || r == -1;
      if (ok) {
        sClaimed.insert(kClaims[k].ach);
        if (kClaims[k].nat == -1) sClaimed.insert("jstarter" + std::to_string(nat)), sRewardsNow = true, sSlotNow = true;
      }
      std::string also;
      if (ok && kClaims[k].nat == -1) {
        std::string others;
        for (int j = 0; j < 3; j++)
          if (kJohto[j] != nat) others += std::string(others.empty() ? "" : " and ") + (j == 0 ? "Chikorita" : j == 1 ? "Cyndaquil" : "Totodile");
        also = " " + others + " went off to the Poké Spots: snacks will bring them out.";
      }
      msg = r >= 0 ? "It joined your party." + also + " Save your game to keep it."
            : r == -1 ? "Your party is full, so it went to your PC." + also + " Save your game to keep it."
            : r == -2 ? "There's no room in your party or your PC. Make some room, then try again."
                      : "The game could not make this Pokémon.";
      std::fprintf(stderr, "[companion] reward %s: No. %d Lv %d%s %s (%d)\n", kClaims[k].ach, nat, kClaims[k].level, kClaims[k].shiny ? " shiny" : "", ok ? "given" : "not given", r);
    } else {
      const int32_t left = heroItemAddItemDataId(nullptr, item->id, static_cast<uint32_t>(kClaims[k].count), -1);
      ok = left == 0;
      if (ok) sClaimed.insert(kClaims[k].ach);
      const std::string what = (kClaims[k].count > 1 ? std::to_string(kClaims[k].count) + " × " : std::string()) + item->name;
      msg = ok ? what + " went to your Bag. Save your game to keep it."
            : left > 0 ? "Your Bag has no room for " + what + ". Make some room, then try again."
                       : "The game could not give " + item->name + ".";
      std::fprintf(stderr, "[companion] reward %s: %s x%d %s (%d left)\n", kClaims[k].ach, item->name.c_str(), kClaims[k].count, ok ? "given" : "not given", left);
    }
    if (done && !ok) std::fprintf(stderr, "[companion] reward %s: %s\n", id, msg.c_str());
    if (!done) {
      static std::string lastWait;
      if (lastWait != id) lastWait = id, std::fprintf(stderr, "[companion] reward %s: waiting (%s; window %d, port menu %s%s%s)\n", id,
                                                     quiet ? "standing still in the field" : sQuietWhy.c_str(), static_cast<int>(windowGetActiveID()),
                                                     PortMenu_Active() ? "open" : "closed", PortMenu_Pending() ? ", a menu is pending" : "",
                                                     PortXD_PcTradeBusy() ? ", a PC trade is busy" : "");
    }
    if (done) {
      fs::remove(claimReq, ec);
      sClaimResult = "{\"n\":" + std::to_string(nonce) + ",\"ok\":" + (ok ? "1" : "0") + ",\"msg\":" + JsonString(msg) + "}";
    }
  }
  std::string items;
  /* [ach, name, count, found, claimed, nat, level, shiny, row, picked]; nat -1 is the Johto pick (picked: its Pokedex number, 0 before) */
  for (int k = 0; k < kClaimCount; k++) {
    const int nat = kClaims[k].nat == -1 ? JohtoPick() : kClaims[k].nat;
    const bool mon = kClaims[k].nat != 0;
    const bool fossil = kClaims[k].fossil >= 0;
    const ItemFound* item = mon || fossil ? nullptr : FindItem(kClaims[k].item);
    const int row = nat > 0 && w.rowOf.count(nat) ? w.rowOf.at(nat) : 0;
    const bool found = fossil || (mon ? (kClaims[k].nat == -1 || row != 0) : item != nullptr);
    items += std::string(k ? "," : "") + "[\"" + kClaims[k].ach + "\"," + JsonString(item != nullptr ? item->name : std::string(kClaims[k].item)) + "," +
             JNum(kClaims[k].count) + "," + (found ? "1" : "0") + "," + (sClaimed.count(kClaims[k].ach) ? "1" : "0") + "," + JNum(kClaims[k].nat) + "," +
             JNum(kClaims[k].level) + "," + (kClaims[k].shiny ? "1" : "0") + "," + JNum(row) + "," + JNum(kClaims[k].nat == -1 ? nat : 0) + "]";
  }
  /* the GBA guests caught (for the slot achievements): in all, rare ones, games with one, and the most complete game */
  int guestAll = 0, guestRare = 0, gamesWith = 0, bestHave = 0, bestNeed = 0, bestGame = -1;
  for (int g = 0; g < 5; g++) {
    int have = 0, need = 0;
    for (int sp = 0; sp < 3; sp++)
      for (int x : kSlotGames[g].spots[sp]) {
        if (x == 0) break;
        const int nat = x % R_;
        if (!w.rowOf.count(nat)) continue;
        need++;
        if (!hasCaught(nat)) continue;
        have++;
        guestAll++;
        guestRare += x >= R_ ? 1 : 0;
      }
    gamesWith += have > 0 ? 1 : 0;
    if (need > 0 && (bestGame < 0 || have * bestNeed > bestHave * need)) bestHave = have, bestNeed = need, bestGame = g;
  }
  const int rumorsCaught = __builtin_popcount(PortXD_LegendHomesCaught());  // legendaries caught at their homes
  const std::string guests = "{\"all\":" + JNum(guestAll) + ",\"rare\":" + JNum(guestRare) + ",\"games\":" + JNum(gamesWith) + ",\"best\":[" + JNum(bestHave) + "," +
                             JNum(bestNeed) + "," + JsonString(bestGame >= 0 ? kSlotGames[bestGame].name : "") + "],\"rumors\":" + JNum(rumorsCaught) + "}";
  std::string gifts;
  for (int k = 0; k < kGiftCount; k++)
    gifts += std::string(k ? "," : "") + "{\"id\":\"" + kGifts[k].id + "\",\"nat\":" + JNum(kGifts[k].nat) +
             ",\"row\":" + JNum(w.rowOf.count(kGifts[k].nat) ? w.rowOf[kGifts[k].nat] : 0) + ",\"level\":" + JNum(kGifts[k].level) +
             ",\"have\":" + JNum(have[k]) + ",\"need\":" + JNum(need[k]) + ",\"ready\":" + (ready[k] ? "1" : "0") +
             ",\"got\":" + ((sGiftsGot >> k) & 1 ? "1" : "0") + "}";
  sWorld = w;
  const std::string t = "window.XDRewards&&XDRewards({\"on\":" + std::string(w.xg ? "0" : "1") + ",\"slot\":" + JsonString(w.game >= 0 ? kSlotGames[w.game].name : "") +
                        ",\"setting\":" + (w.setting ? "1" : "0") + ",\"gifts\":[" + gifts + "],\"rumors\":[" + rumors + "],\"wait\":" + JsonString(wait) +
                        ",\"res\":" + (sGiftResult.empty() ? "null" : sGiftResult) + ",\"items\":[" + items + "],\"claim\":" +
                        (sClaimResult.empty() ? "null" : sClaimResult) + ",\"guests\":" + guests + ",\"test\":" + (sKitGift || sKitRumor >= 0 ? "1" : "0") + "});\n";
  static std::string last;
  if (t != last && WriteWhole(sFolder / "rewards.js", t)) last = t;
}

void SlotTick(int tick) {
  if ((tick % 600 != 450 && !sSlotNow) || PortXD_SpotGuestRows() != 2 || !sWorld.ok) return;
  sSlotNow = false;
  static std::vector<u32> original[3];
  static u8 guestLv[3][2][2];
  static bool haveLv[3] = {false, false, false};
  static int lastGame = -2;
  const RewardWorld& w = sWorld;
  const bool rom = w.game >= 0;
  const bool on = w.setting && rom && w.boss && !w.xg;
  /* what XD already gives (Shadow Pokemon, the spots' own rows): those are never guests */
  std::set<int> inXd;
  for (uint32_t i = 1; i < darkPokemonList_number && i < 512; i++)
    if (darkPokemonList[i] != 0 && darkPokemonList[i] < *pokemon_data_number) inXd.insert(pokemon_data[darkPokemonList[i]].numPokemon);
  for (int sp = 0; sp < 3; sp++) {
    uint32_t count = 0;
    auto* rows = static_cast<SpotRowView*>(PortXD_SpotList(sp, &count));
    if (rows == nullptr || count < 3 || count > 64) continue;
    for (uint32_t k = 0; k + 2 < count; k++)
      if (rows[k].id < *pokemon_data_number) inXd.insert(pokemon_data[rows[k].id].numPokemon);
  }
  const int day = LocalDay();
  std::string spots;
  int rumorSpot = -1, rumorNat = 0;
  for (int sp = 0; sp < 3; sp++) {
    uint32_t count = 0;
    auto* rows = static_cast<SpotRowView*>(PortXD_SpotList(sp, &count));
    if (rows == nullptr || count < 3 || count > 64) {
      spots += std::string(spots.empty() ? "" : ",") + "[]";
      continue;
    }
    const uint32_t natives = count - 2;
    if (original[sp].size() != natives) {
      original[sp].clear();
      for (uint32_t k = 0; k < natives; k++) original[sp].push_back(rows[k].prob);
    }
    if (!haveLv[sp]) {
      for (int g = 0; g < 2; g++) guestLv[sp][g][0] = rows[natives + g].minLevel, guestLv[sp][g][1] = rows[natives + g].maxLevel;
      haveLv[sp] = true;
    }
    /* today's two guests: a rare one about one day in four */
    int pick[2] = {0, 0};
    if (on) {
      std::vector<int> common, rare;
      for (int x : kSlotGames[w.game].spots[sp]) {
        if (x == 0) break;
        const int nat = x % R_;
        if (inXd.count(nat) || !w.rowOf.count(nat)) continue;
        (x >= R_ ? rare : common).push_back(nat);
      }
      uint32_t h = static_cast<uint32_t>(day) * 2654435761u ^ static_cast<uint32_t>(sp + 1) * 40503u ^ static_cast<uint32_t>(w.game + 7) * 2246822519u;
      h ^= h >> 15, h *= 2246822519u, h ^= h >> 13;
      if (!common.empty()) {
        pick[0] = common[h % common.size()];
        if (!rare.empty() && (h >> 8) % 4 == 0) pick[1] = rare[(h >> 12) % rare.size()];
        else if (common.size() >= 2) pick[1] = common[(h % common.size() + 1 + (h >> 16) % (common.size() - 1)) % common.size()];
      } else if (!rare.empty()) {
        pick[0] = rare[h % rare.size()];
      }
    }
    /* 0.5.8: Relicanth, the second key for the Regis, comes to the Oasis's snacks every time once the player has a Wailord
       of their own, until they catch a Relicanth of their own (in place of the old rumor's takeover of the snack tray) */
    /* 0.5.8: a Johto starter the player didn't pick takes a guest place here (the second one), GBA game or not */
    if (w.jstarter[sp] != 0) (pick[0] == 0 ? pick[0] : pick[1]) = w.jstarter[sp];
    const bool rumorHere = sp == 1 && w.relicanth;
    const bool live = pick[0] != 0;
    u32 total = 0;
    for (u32 p : original[sp]) total += p;
    const int guests = live ? (pick[1] != 0 ? 2 : 1) : 0;
    const u32 share = 100 - 5 * static_cast<u32>(guests);
    u32 given = 0;
    for (uint32_t k = 0; k < natives; k++) {
      u32 p = original[sp][k];
      if (rumorHere) p = 0;
      else if (guests > 0 && total > 0) p = static_cast<u32>((static_cast<uint64_t>(p) * share + total / 2) / total);
      rows[k].prob = p, given += p;
    }
    if (!rumorHere && guests > 0 && total > 0 && given != share) { // rounding: the largest native takes the difference
      uint32_t big = 0;
      for (uint32_t k = 1; k < natives; k++)
        if (rows[k].prob > rows[big].prob) big = k;
      rows[big].prob = static_cast<u32>(static_cast<int>(rows[big].prob) + static_cast<int>(share) - static_cast<int>(given));
    }
    for (int g = 0; g < 2; g++) {
      SpotRowView& row = rows[natives + g];
      row.minLevel = guestLv[sp][g][0], row.maxLevel = guestLv[sp][g][1];
      if (rumorHere) {
        if (g == 0) {
          row.id = static_cast<u16>(w.rowOf.at(369));
          row.minLevel = 30, row.maxLevel = 35;
          row.prob = 100;
          rumorSpot = sp, rumorNat = 369;
        } else {
          row.prob = 0;
        }
        continue;
      }
      if (live && pick[g] != 0) row.id = w.rowOf.at(pick[g]);
      row.prob = live && pick[g] != 0 ? 5 : 0;
    }
    spots += std::string(spots.empty() ? "" : ",") + "[" + JNum(rumorHere ? 0 : pick[0]) + "," + JNum(rumorHere ? 0 : pick[1]) + "]";
  }
  if (w.game != lastGame) std::fprintf(stderr, "[companion] GBA game in the slot: %s (%s)\n", rom ? kSlotGames[w.game].name : "none", on ? "on" : "off");
  lastGame = w.game;
  const std::string why = !w.setting ? "setting" : w.xg ? "xg" : !rom ? "rom" : !w.boss ? "story" : "";
  const std::string t = "window.XDSlot&&XDSlot({\"on\":" + std::string(on ? "1" : "0") + ",\"why\":\"" + why + "\",\"game\":" +
                        JsonString(rom ? kSlotGames[w.game].name : "") + ",\"day\":" + JNum(day) + ",\"spots\":[" + spots + "],\"rumor\":[" + JNum(rumorSpot) + "," +
                        JNum(rumorNat) + "]});\n";
  static std::string last;
  if (t != last && WriteWhole(sFolder / "slot.js", t)) last = t;
}

}  // namespace in
}  // namespace xd::stream
