// The dual-screen companion's Gen 3 trade: a Game Boy Advance save (Ruby, Sapphire, Emerald, FireRed, LeafGreen) that
// the player picked on the phone sits at <companion folder>/gba/current.sav (the app's Java side copies it there).
// This file lists both sides for the page (gba.js) and does a trade the page asks for (companion_trade.txt) while the
// game is quiet in the field: the received Pokemon goes straight into the running game (party or PC box, the way the
// online PC trade puts it there), the sent one into the GBA save's party or PC box. The GBA save is backed up first and the new
// one is written as current.sav; the page's SAVE GBA COPY button hands it back to the phone. The XD side lives in the
// game until the player saves (not saving undoes it).
//
// The conversion and the rules are the launcher's GBA trade (games/xd/gba): no trade evolutions, no Shadow Pokemon that
// are not purified. GBA box Pokemon carry no level, stats or HP (the GBA works them out when they leave the box), so
// they are worked out here from their experience, the same way, with full HP.

#include "xd_pc_boxes.h"
#include "xd_pokedex.h"
#include "savestate_features.h"
#include "xd_pidiv.h"

#include <gen3_save.h>
#include <xd_gba.h>
#include <xd_gba_disc.h>
#include <xd_save.h>

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <map>
#include <memory>
#include <string>
#include <vector>

struct Pokemon;
enum darkPokemonWhere { place0, place1, place2, place3, place4, place5, place6 };
struct DarkPokemon {
  void setPlace(darkPokemonWhere, unsigned char);
  bool isRelive() const;
};
struct PCBOX {
  static PCBOX* getPointer();
  bool setPokemon(Pokemon*, signed char, signed char);
  Pokemon* getPokemon(signed char, signed char);
};
extern "C" {
int32_t PortXD_MadeKind(uint32_t pid);           // day_care.cpp (0.5.9)
int PortXD_XdGivesFamily(uint16_t row);           // stream_overlay_rewards.cpp (0.5.9)
int PortXD_IsXG(void);
uintptr_t heroGetStatus(void* hero, uint32_t selector, uint16_t index);
void* savedataGetStatus(void* save, int32_t kind); // kind 16: the gift (event) ribbons
DarkPokemon* darkPokemonGetDarkPokemon(uint32_t id);
void pokemonBiosCopy(void* dst, const void* src);
void pokemonBiosSetFriend(void* pokemon, uint16_t value);
void memoDataSet(int32_t kind, void* pokemon);
bool PortMenu_Active(void);
void* wazaDataBiosGetPtr(uint16_t id);
uint32_t wazaDataBiosGetName(void* waza);
void* itemDataBiosGetPtr(uint16_t id);
uint32_t itemDataBiosGetName(void* item);
void* pokemonSeikakuDataBiosGetPtr(uint32_t id);
uint16_t* GSmsgGetGSchar(uint32_t key);
int32_t windowGetActiveID(void); // the game's own menus and message boxes (0: none open)
bool PortMenu_Pending(void);
}
bool PortXD_PcTradeBusy(void);
extern "C" int PortXD_CompanionSpeciesName(int row, char* out, int size);
extern "C" int PortXD_IsXG(void);
static std::string SpName(int row) {
  char b[64];
  return PortXD_CompanionSpeciesName(row, b, sizeof b) ? std::string(b) : std::string("#") + std::to_string(row);
}
extern "C" uint8_t pokemon_grow_data[];       // the game's experience tables (main.dol, compiled into the port)
extern "C" uint32_t pokemon_grow_data_number;
extern const uint16_t lbl_802F2B88[256];      // the game's GBA letters (western; GSmsg.cpp)

namespace {

namespace fs = std::filesystem;
namespace g3 = engine::gen3;
using xd::gba::XdMon;
using xd::gba::State;
using xd::save::ByteOrder;

constexpr size_t kRec = xd::save::kPokemonSize;
constexpr uint16_t kEverstoneEffect = 0x26;
constexpr uint16_t kAbilityQuirkSpecies = 0x181;

std::unique_ptr<xd::gba::DiscRules> sRules;
std::string sRulesError;
g3::Save sGba;
bool sGbaOk = false;
std::string sGbaError, sGbaName;
fs::file_time_type sGbaTime{};
std::string sResult; // {"n":..,"ok":..,"msg":..}
std::string sLast;
fs::path sDir;              // the companion folder (for a save state load)
bool sTradedThisRun = false;  // a trade happened since the game started
std::string sStateNote;       // shown on the trade page after a save state load

uint8_t* PartyPtr(int i) { return reinterpret_cast<uint8_t*>(heroGetStatus(nullptr, 3, static_cast<uint16_t>(i))); }
uint8_t* BoxPtr(int b, int s) {
  PCBOX* pc = PCBOX::getPointer();
  return pc != nullptr ? reinterpret_cast<uint8_t*>(pc->getPokemon(static_cast<signed char>(b), static_cast<signed char>(s))) : nullptr;
}
bool IsEmptyRec(const uint8_t* p) { return p == nullptr || (p[0] == 0 && p[1] == 0); }

std::string Esc(const std::string& s) {
  std::string o = "\"";
  for (unsigned char c : s) {
    if (c == '"' || c == '\\') o += '\\', o += static_cast<char>(c);
    else if (c < 0x20) o += ' ';
    else o += static_cast<char>(c);
  }
  return o + "\"";
}

bool WriteAtomic(const fs::path& to, const void* data, size_t size) {
  const fs::path part = to.string() + ".part";
  {
    std::ofstream f(part, std::ios::binary | std::ios::trunc);
    if (!f) return false;
    f.write(static_cast<const char*>(data), static_cast<std::streamsize>(size));
    if (!f) return false;
  }
  std::error_code ec;
  fs::rename(part, to, ec);
  return !ec;
}

bool Rules() {
  if (sRules) return true;
  auto r = std::make_unique<xd::gba::DiscRules>();
  {
    /* main.dol is not kept once the game runs: its GBA letters and experience tables from the game's own code */
    xd::gba::DiscRules::RunningTables t;
    t.charsWestern = lbl_802F2B88;
    t.groups = pokemon_grow_data_number > 0 && pokemon_grow_data_number <= 8 ? pokemon_grow_data_number : 6;
    auto at = [](const uint8_t* p, bool big) {
      return big ? (uint32_t(p[0]) << 24 | uint32_t(p[1]) << 16 | uint32_t(p[2]) << 8 | p[3]) : (uint32_t(p[3]) << 24 | uint32_t(p[2]) << 16 | uint32_t(p[1]) << 8 | p[0]);
    };
    bool big = true;
    for (int l = 1; l <= 100; l++)
      if (at(pokemon_grow_data + l * 4, true) < at(pokemon_grow_data + (l - 1) * 4, true)) { big = false; break; }
    for (uint32_t i = 0; i < t.groups * 101; i++) t.grow.push_back(at(pokemon_grow_data + i * 4, big));
    xd::gba::DiscRules::SetRunningTables(t);
  }
  std::string err;
  if (!r->Load(std::string(), err)) {
    sRulesError = err;
    return false;
  }
  sRules = std::move(r);
  sRulesError.clear();
  return true;
}

XdMon Live(const uint8_t* p) {
  XdMon m;
  m.order = ByteOrder::PC;
  if (p != nullptr) std::memcpy(m.raw.data(), p, kRec);
  return m;
}

int ShadowStatusOf(const XdMon& m) {
  const uint16_t sid = m.ShadowId();
  if (sid == 0 || sid >= xd::save::kShadowEntries) return -1;
  DarkPokemon* d = darkPokemonGetDarkPokemon(sid);
  return d != nullptr && d->isRelive() ? 4 : 0;
}

std::string Why(State s) {
  switch (s) {
  case State::Egg: return "eggs cannot travel";
  case State::BadEgg: return "a bad egg";
  case State::Shadow: return "Shadow: purify it first";
  case State::ItemNotAllowed: return "its held item cannot go";
  case State::NoEventFlag: return "this one cannot travel";
  case State::Impossible: return "the game says it is not legal";
  default: return xd::gba::StateText(s);
  }
}

/* Pokemon XG: its Pokemon can know later moves or be species and forms the GBA games don't have. Empty: it can go. */
std::string XgWhy(const XdMon& m) {
  if (!PortXD_IsXG() || m.Species() == 0) return std::string();
  const xd::save::Pokemon p = xd::save::ParsePokemon(m.raw.data(), m.order);
  if (p.species > 411 || (p.species >= 252 && p.species <= 276)) return "the GBA games don't have this Pokemon";
  for (const auto& mv : p.moves)
    if (mv.id > 354) return "it knows a move the GBA games don't have";
  return std::string();
}

State OutState(const XdMon& m) {
  const State st = xd::gba::TradeState(m, xd::gba::Side::Xd, ShadowStatusOf(m), *sRules);
  return st == State::Tradeable && !XgWhy(m).empty() ? State::Impossible : st;
}

/* a GBA Pokemon as XD data; a box record has no level, stats or HP yet */
XdMon FromG(const g3::PlainMon& g, bool box) {
  XdMon m = xd::gba::FromGba(g, *sRules, ByteOrder::PC);
  if (box && !g.IsEmpty() && m.Species() != 0) xd::gba::ResetStats(m, *sRules);
  return m;
}

uint16_t TradeEvolves(const XdMon& m) {
  if (m.Species() == 0 || !sRules->SpeciesValid(m.Species())) return 0;
  if (m.Item() != 0 && sRules->ItemKnown(m.Item()) && sRules->ItemHoldEffect(m.Item()) == kEverstoneEffect) return 0;
  const uint16_t to = sRules->TradeEvolution(m.Species(), m.Item());
  return to == 0xFFFF ? 0 : to;
}

/* 0.5.9: the legality tag ("lg": ok, orre or chk) and its reason ("lw"). A guide, not a full checker: Pokémon the companion
   made (marked with the save), XD: DS's new Shadow Pokémon (Shadow rows from 128 up), XD-made Pokémon of a family the original
   XD never gives, and GBA Pokémon below the level they were met at. The page adds a check of the moves. */
/* whether the personality fits the IVs (xd_pidiv.h); cached, as the page asks again and again */
bool Fits(bool gameCube, uint32_t pid, const std::array<uint8_t, 6>& ivs) {
  static std::map<uint64_t, bool> cache;
  const uint16_t w1 = xd::pidiv::IvWord1(ivs.data()), w2 = xd::pidiv::IvWord2(ivs.data());
  const uint64_t key = static_cast<uint64_t>(pid) << 32 | static_cast<uint64_t>(w1) << 16 | w2 | (gameCube ? 1ull << 15 : 0);
  const auto it = cache.find(key);
  if (it != cache.end()) return it->second;
  if (cache.size() > 4000) cache.clear();
  const bool fits = gameCube ? xd::pidiv::FitsGameCube(pid, w1, w2) : xd::pidiv::FitsGba(pid, w1, w2) != 0;
  return cache[key] = fits;
}

std::string LegalJson(const XdMon& m, int level, const std::array<uint8_t, 6>& ivs, bool shiny) {
  if (PortXD_IsXG() != 0) return "";
  const uint8_t origin = m.U8(0x34);  // XD's game of origin: 8 Sapphire, 9 Ruby, 10 Emerald, 1 FireRed, 2 LeafGreen, 11 Colosseum/XD
  const auto tag = [](const char* lg, const std::string& why) { return std::string(",\"lg\":\"") + lg + "\",\"lw\":" + Esc(why); };
  if (origin == 11) {
    switch (PortXD_MadeKind(m.Pid())) {
    case 1: return tag("orre", "Hatched at the Day Care");
    case 2: return tag("orre", "A gift from XD: DS");
    case 3: return tag("orre", "Fished in Orre");
    case 4: return tag("orre", "Revived by Kaminko");
    case 5: return tag("orre", "Caught in XD: DS's own wild");  // 0.5.9.1
    default: break;
    }
    const uint16_t shadow = m.ShadowId();
    if (shadow >= 128) return tag("orre", "One of XD: DS's new Shadow Pokémon");
    const char* const kNotXdRandom = "Its IVs and personality don't come from XD's own random numbers (made by XD: DS, or edited)";
    if (shadow != 0) {
      if (shiny) return tag("chk", "XD's Shadow Pokémon are never shiny (the No shiny lock setting)");
      if (!Fits(true, m.Pid(), ivs)) return tag("chk", kNotXdRandom);
      return tag("ok", "Snagged from a Cipher trainer");
    }
    const int fam = PortXD_XdGivesFamily(m.Species());
    if (fam == 1) return Fits(true, m.Pid(), ivs) ? tag("ok", "A Pokémon the original XD gives") : tag("chk", kNotXdRandom);
    if (fam == 0) return tag("orre", "Met in Orre, where the original XD never had it");
    return "";
  }
  const char* game = origin == 8 ? "Sapphire" : origin == 9 ? "Ruby" : origin == 10 ? "Emerald" : origin == 1 ? "FireRed" : origin == 2 ? "LeafGreen" : nullptr;
  if (game == nullptr) return tag("chk", "Its game of origin isn't a real one");
  const int metLevel = m.U8(0x0E) & 0x7F;
  if (metLevel > 0 && level < metLevel) return tag("chk", "Its level is below the level it was met at");
  /* the GBA games' own random numbers: not for hatched Pokémon (met at level 0), events (fateful encounter), in-game trades
     and gift eggs (met places 253 to 255), or the roaming legendaries (the games keep only part of their IVs) */
  const uint8_t met = static_cast<uint8_t>(m.U16(0x08) & 0xFF);
  const auto* sp = xd::pokedex::Find(m.Species());
  const int nat = sp != nullptr ? sp->national : 0;
  const bool roamer = nat == 243 || nat == 244 || nat == 245 || nat == 380 || nat == 381;
  if (metLevel > 0 && m.U32(0x30) == 0 && met < 253 && !roamer && !Fits(false, m.Pid(), ivs))
    return tag("chk", "Its IVs and personality don't come from the GBA games' own random numbers");
  return tag("ok", std::string("From ") + game);
}

std::string MonJson(const std::string& where, const XdMon& m, State st) {
  const xd::save::Pokemon p = xd::save::ParsePokemon(m.raw.data(), m.order);
  const std::string species = SpName(p.species);
  const std::string nick = xd::save::ToUtf8(p.nickname);
  std::string ok = st == State::Tradeable ? "1" : "0";
  std::string j = "{\"w\":" + Esc(where) + ",\"sp\":" + std::to_string(p.species) + ",\"n\":" + Esc(species) +
                  ",\"lv\":" + std::to_string(p.level) + ",\"egg\":" + (st == State::Egg ? "1" : "0") + ",\"ok\":" + ok;
  if (!nick.empty() && nick != species) j += ",\"nick\":" + Esc(nick);
  if (st != State::Tradeable) j += ",\"why\":" + Esc(st == State::Impossible && !XgWhy(m).empty() ? XgWhy(m) : Why(st));
  if (st == State::Tradeable && TradeEvolves(m) != 0) j += ",\"why\":" + Esc("would evolve in the trade (not yet)") + ",\"ok\":0";
  /* the summary: moves, nature, item, trainer, stats */
  auto text = [](uint32_t key) { return key != 0 ? xd::pokedex::Utf8(GSmsgGetGSchar(key)) : std::string(); };
  if (st != State::Egg && st != State::Empty) j += LegalJson(m, p.level, p.ivs, p.IsShiny());
  if (st != State::Egg && st != State::Empty) {
    j += ",\"mv\":[";
    bool f = true;
    for (const auto& mv : p.moves) {
      if (mv.id == 0) continue;
      void* w = wazaDataBiosGetPtr(mv.id);
      if (w == nullptr) continue;
      const int base = static_cast<const uint8_t*>(w)[1];
      j += std::string(f ? "" : ",") + "[" + Esc(text(wazaDataBiosGetName(w))) + "," + Esc(xd::pokedex::MoveInfoOf(mv.id).typeName) + "," +
           std::to_string(mv.pp) + "," + std::to_string(base + base * mv.ppUps / 5) + "]";
      f = false;
    }
    j += "]";
    if (const void* n = pokemonSeikakuDataBiosGetPtr(p.Nature())) {
      uint32_t key;
      std::memcpy(&key, static_cast<const uint8_t*>(n) + 0x14, 4);
      j += ",\"nat\":" + Esc(text(key));
    }
    if (p.heldItem != 0)
      if (void* it = itemDataBiosGetPtr(p.heldItem)) j += ",\"item\":" + Esc(text(itemDataBiosGetName(it)));
    j += ",\"ot\":" + Esc(xd::save::ToUtf8(p.otName)) + ",\"id\":" + std::to_string(p.OtTrainerId()) + ",\"ab2\":" + (p.SecondAbility() ? "1" : "0") +
         ",\"shiny\":" + (p.IsShiny() ? "1" : "0") + ",\"st\":[";
    for (int k = 0; k < 6; k++) j += std::string(k ? "," : "") + std::to_string(p.stats[k]);
    j += "],\"iv\":[";
    for (int k = 0; k < 6; k++) j += std::string(k ? "," : "") + std::to_string(p.ivs[k]);
    j += "]";
  }
  return j + "}";
}

void LoadGba(const fs::path& dir) {
  const fs::path f = dir / "gba" / "current.sav";
  std::error_code ec;
  if (!fs::exists(f, ec)) {
    sGbaOk = false;
    sGbaError.clear();
    sGbaTime = {};
    return;
  }
  const auto t = fs::last_write_time(f, ec);
  if (ec || (t == sGbaTime && (sGbaOk || !sGbaError.empty()))) return;
  sGbaTime = t;
  std::ifstream in(f, std::ios::binary);
  std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
  std::vector<std::string> warnings;
  g3::Save s;
  std::string err;
  sGbaOk = g3::ReadSave(bytes, g3::Game::Unknown, s, err, warnings);
  sGbaError = sGbaOk ? std::string() : (err.empty() ? std::string("not a GBA Pokemon save") : err);
  if (sGbaOk) sGba = std::move(s);
  std::ifstream nm(dir / "gba" / "name.txt");
  sGbaName.clear();
  if (nm) std::getline(nm, sGbaName);
}

/* 0.5.9 (speed): the trade page's list is made once a second on the game's own thread, about 900 Pokémon (both games' party
   and boxes, each read, checked and written out). The likely cause of a small stutter each second. Now each XD Pokémon's text
   is made again only when its record (or its Shadow state) changes, and the GBA game's part only when its save file changes.
   Everything is made fresh every 30 times anyway (the game's tables coming in, the companion's marks on its own Pokémon). */
struct JsonMemo {
  std::array<uint8_t, kRec> raw{};
  int extra = 0;
  std::string json;
};
std::map<std::string, JsonMemo> sXdMemo;
std::string sGbaPart;
fs::file_time_type sGbaPartTime{};
bool sGbaPartValid = false;
int sMemoAge = 0;
void ForgetMemos() { sXdMemo.clear(), sGbaPartValid = false, sMemoAge = 0; }
/* an XD Pokémon's text, made again only when it changed */
const std::string& XdMonJson(const std::string& where, const uint8_t* p) {
  JsonMemo& memo = sXdMemo[where];
  const XdMon m = Live(p);
  const int extra = ShadowStatusOf(m) + 8 * static_cast<int>(PortXD_MadeKind(m.Pid()));
  if (memo.json.empty() || memo.extra != extra || std::memcmp(memo.raw.data(), p, kRec) != 0) {
    std::memcpy(memo.raw.data(), p, kRec);
    memo.extra = extra;
    memo.json = MonJson(where, m, OutState(m));
  }
  return memo.json;
}

std::string Status(const fs::path& dir, const std::string& wait) {
  if (++sMemoAge >= 30) ForgetMemos();
  std::string t = "window.XDGba&&XDGba({";
  const bool have = fs::exists(dir / "gba" / "current.sav");
  t += "\"have\":" + std::string(have ? "1" : "0") + ",\"file\":" + Esc(sGbaName);
  if (!sRules) {
    t += ",\"err\":" + Esc("the game's tables are not ready (" + sRulesError + ")");
  } else if (have && !sGbaOk) {
    t += ",\"err\":" + Esc(sGbaError);
  }
  if (sRules && sGbaOk) {
    if (!sGbaPartValid || sGbaPartTime != sGbaTime) {
      std::string part;
      const std::u16string trainer = xd::gba::GbaToText(*sRules, sGba.TrainerName(), 7, 2);
      part += ",\"game\":" + Esc(g3::GameName(sGba.game)) + ",\"trainer\":" + Esc(xd::save::ToUtf8(trainer));
      part += ",\"gp\":[";
      const int count = sGba.PartyCount();
      std::vector<XdMon> mons;
      for (int i = 0; i < count && i < 6; i++) {
        g3::PlainMon g = sGba.PartyMon(i);
        XdMon m = xd::gba::FromGba(g, *sRules, ByteOrder::PC);
        State st = g.checksumOk ? xd::gba::TradeState(m, xd::gba::Side::Gba, -1, *sRules) : State::BadEgg;
        std::string j = MonJson("p" + std::to_string(i), m, st);
        j.insert(j.size() - 1, ",\"rib\":" + std::to_string(g.Get32(0x4C))); // the GBA ribbons (misc block)
        part += std::string(i ? "," : "") + j;
      }
      part += "],\"gb\":[";
      bool first = true;
      for (int b = 0; b < g3::kBoxCount; b++)
        for (int s = 0; s < g3::kBoxSlots; s++) {
          const g3::PlainMon g = sGba.BoxMon(b, s);
          if (g.IsEmpty()) continue;
          XdMon m = FromG(g, true);
          const State st = g.checksumOk ? xd::gba::TradeState(m, xd::gba::Side::Gba, -1, *sRules) : State::BadEgg;
          std::string j = MonJson("b" + std::to_string(b) + "s" + std::to_string(s), m, st);
          j.insert(j.size() - 1, ",\"box\":1,\"rib\":" + std::to_string(g.Get32(0x4C)));
          part += std::string(first ? "" : ",") + j;
          first = false;
        }
      part += "]";
      sGbaPart = std::move(part), sGbaPartTime = sGbaTime, sGbaPartValid = true;
    }
    t += sGbaPart;
  }
  if (sRules) {
    t += ",\"xp\":[";
    for (int i = 0; i < 6; i++) {
      const uint8_t* p = PartyPtr(i);
      if (IsEmptyRec(p)) continue;
      t += std::string(t.back() == '[' ? "" : ",") + XdMonJson("p" + std::to_string(i), p);
    }
    t += "],\"xb\":[";
    const int boxes = xd::pcboxes::Count();
    for (int b = 0; b < boxes; b++)
      for (int s = 0; s < xd::pcboxes::kSlots; s++) {
        const uint8_t* p = BoxPtr(b, s);
        if (IsEmptyRec(p)) continue;
        t += std::string(t.back() == '[' ? "" : ",") + XdMonJson("b" + std::to_string(b) + "s" + std::to_string(s), p);
      }
    t += "],\"boxes\":" + std::to_string(boxes);
  }
  if (!wait.empty()) t += ",\"wait\":" + Esc(wait);
  if (!sStateNote.empty()) t += ",\"note\":" + Esc(sStateNote);
  if (!sResult.empty()) t += ",\"res\":" + sResult;
  return t + "});\n";
}

bool Battleable(const XdMon& m, State st) { return st != State::Empty && st != State::BadEgg && st != State::Egg && m.Hp() != 0; }

std::string Stamp() {
  const std::time_t now = std::time(nullptr);
  std::tm tm{};
  localtime_r(&now, &tm);
  char b[32];
  std::strftime(b, sizeof b, "%Y%m%d-%H%M%S", &tm);
  return b;
}

/* xb < 0: XD party slot xs; else XD box xb, place xs. gs: GBA party slot 0-5, or 100 + box * 30 + place for a GBA box. */
bool Trade(const fs::path& dir, int xb, int xs, int gs, std::string& msg) {
  if (!sRules || !sGbaOk) return msg = "Pick a GBA save first.", false;
  uint8_t* mine = xb < 0 ? (xs >= 0 && xs < 6 ? PartyPtr(xs) : nullptr) : (xb < xd::pcboxes::Count() && xs >= 0 && xs < 30 ? BoxPtr(xb, xs) : nullptr);
  if (IsEmptyRec(mine)) return msg = "That Pokemon is no longer there.", false;
  if (xb >= 0 && PCBOX::getPointer() == nullptr) return msg = "The PC boxes are not ready.", false;
  const int count = sGba.PartyCount();
  const bool gBox = gs >= 100;
  const int gb = gBox ? (gs - 100) / g3::kBoxSlots : -1, gp = gBox ? (gs - 100) % g3::kBoxSlots : gs;
  if (gBox ? gb >= g3::kBoxCount : (gs < 0 || gs >= count)) return msg = "Pick a Pokemon on the GBA side.", false;
  if (gBox && sGba.BoxMon(gb, gp).IsEmpty()) return msg = "That GBA box place is empty now.", false;
  XdMon out = Live(mine);
  const State outSt = OutState(out);
  if (outSt != State::Tradeable) return msg = "Your Pokemon can't go: " + (XgWhy(out).empty() ? Why(outSt) : XgWhy(out)) + ".", false;
  const g3::PlainMon gMon = gBox ? sGba.BoxMon(gb, gp) : sGba.PartyMon(gs);
  if (!gMon.checksumOk) return msg = "The GBA Pokemon's data is damaged.", false;
  XdMon in = FromG(gMon, gBox);
  const State inSt = xd::gba::TradeState(in, xd::gba::Side::Gba, -1, *sRules);
  if (inSt != State::Tradeable) return msg = "The GBA Pokemon can't come: " + Why(inSt) + ".", false;
  if (TradeEvolves(out) != 0 || TradeEvolves(in) != 0) return msg = "One of them would evolve in the trade. That isn't supported yet, so nothing was changed.", false;
  /* each party keeps one that can battle */
  bool xdAble = xb >= 0;
  for (int i = 0; i < 6 && !xdAble; i++) {
    const uint8_t* p = PartyPtr(i);
    if (IsEmptyRec(p)) continue;
    const XdMon m = i == xs ? in : Live(p);
    xdAble = Battleable(m, xd::gba::TradeState(m, xd::gba::Side::Xd, ShadowStatusOf(m), *sRules));
  }
  if (!xdAble) return msg = "Your party would have no Pokemon left that can battle.", false;
  bool gbaAble = gBox; // a box trade leaves the GBA party as it is
  for (int i = 0; i < count && i < 6 && !gbaAble; i++) {
    if (i == gs) continue;
    const g3::PlainMon g = sGba.PartyMon(i);
    const XdMon m = xd::gba::FromGba(g, *sRules, ByteOrder::PC);
    gbaAble = Battleable(m, xd::gba::TradeState(m, xd::gba::Side::Gba, -1, *sRules));
  }
  if (!gbaAble) return msg = "The GBA party would have no Pokemon left that can battle.", false;

  /* the GBA side first (nothing in the game changes until it is safely written) */
  XdMon sent = out;
  sent.SetU16(0x06, 0x46);
  if (sent.Species() == kAbilityQuirkSpecies) {
    const bool on = sRules->SecondAbility(sent.Species()) != 0 && sent.AbilityBit();
    const bool flip = !on && sRules->SecondAbility(sent.Species()) != 0;
    sent.SetU8(0x1D, static_cast<uint8_t>(flip ? (sent.U8(0x1D) | 0x40) : (sent.U8(0x1D) & ~0x40)));
  }
  const g3::PlainMon rec = xd::gba::ToGba(sent, *sRules);
  g3::Save next = sGba;
  if (gBox) next.SetBoxMon(gb, gp, rec);
  else next.SetPartyMon(gs, rec);
  /* gift ribbons, as the link trade does: each side takes the ones it doesn't have (XD from the GBA first) */
  uint8_t* xdGift = static_cast<uint8_t*>(savedataGetStatus(nullptr, 16));
  uint8_t xdGiftAfter[g3::kGiftRibbons] = {};
  int ribbonsIn = 0, ribbonsOut = 0;
  if (xdGift != nullptr) {
    const uint8_t* gbaGift = sGba.GiftRibbons();
    for (int i = 0; i < g3::kGiftRibbons; i++) {
      xdGiftAfter[i] = xdGift[i] == 0 && gbaGift[i] != 0 ? gbaGift[i] : xdGift[i];
      ribbonsIn += xdGift[i] == 0 && gbaGift[i] != 0 ? 1 : 0;
    }
    uint8_t* giftOut = next.GiftRibbons();
    for (int i = 0; i < g3::kGiftRibbons; i++)
      if (giftOut[i] == 0 && xdGiftAfter[i] != 0) giftOut[i] = xdGiftAfter[i], ribbonsOut++;
  }
  if (!rec.IsEgg()) {
    const uint16_t nat = sRules->NationalDex(rec.Species());
    if (nat != 0) next.RegisterInDex(nat, rec.Pid());
  }
  std::string err;
  const std::vector<uint8_t> bytes = g3::WriteSave(next, err);
  if (bytes.empty()) return msg = "The new GBA save could not be made (" + err + ").", false;
  {
    g3::Save check;
    std::vector<std::string> warnings;
    if (!g3::ReadSave(bytes, next.game, check, err, warnings) || (gBox ? check.BoxMon(gb, gp) : check.PartyMon(gs)).Pid() != rec.Pid())
      return msg = "The new GBA save did not check out, so nothing was changed.", false;
  }
  const fs::path gdir = dir / "gba", cur = gdir / "current.sav";
  std::error_code ec;
  fs::path backup = gdir / ("backup_" + Stamp() + ".sav");
  for (int k = 2; fs::exists(backup, ec) && k < 100; k++) backup = gdir / ("backup_" + Stamp() + "_" + std::to_string(k) + ".sav"); // never over an older one
  fs::copy_file(cur, backup, fs::copy_options::none, ec);
  if (ec) return msg = "The GBA save could not be backed up, so nothing was changed.", false;
  { /* keep the newest 10 backups (128 KB each) */
    std::vector<fs::path> old;
    for (const auto& e : fs::directory_iterator(gdir, ec))
      if (e.path().filename().string().rfind("backup_", 0) == 0 && e.path().extension() == ".sav") old.push_back(e.path());
    std::sort(old.begin(), old.end());
    for (size_t k = 0; k + 10 < old.size(); k++) fs::remove(old[k], ec);
    ec.clear();
  }
  if (!WriteAtomic(cur, bytes.data(), bytes.size())) return msg = "The new GBA save could not be written, so nothing was changed.", false;

  /* the XD side: as the online PC trade puts a received Pokemon into the game */
  alignas(16) uint8_t incoming[0xD0] = {};
  in.SetU16(0x06, 0x46);
  std::memcpy(incoming, in.raw.data(), kRec);
  incoming[0xBA] = incoming[0xBB] = 0;
  const uint16_t sid = out.ShadowId();
  if (sid != 0 && sid < xd::save::kShadowEntries) {
    if (DarkPokemon* d = darkPokemonGetDarkPokemon(sid)) d->setPlace(place5, 0);
  }
  bool placed = true;
  if (xb < 0) pokemonBiosCopy(mine, incoming);
  else placed = PCBOX::getPointer()->setPokemon(reinterpret_cast<Pokemon*>(incoming), static_cast<signed char>(xb), static_cast<signed char>(xs));
  if (!placed) {
    fs::copy_file(backup, cur, fs::copy_options::overwrite_existing, ec); // put the GBA save back as it was
    return msg = "The PC box would not take the Pokemon, so nothing was changed.", false;
  }
  if (xdGift != nullptr) std::memcpy(xdGift, xdGiftAfter, g3::kGiftRibbons);
  uint8_t* got = xb < 0 ? PartyPtr(xs) : BoxPtr(xb, xs);
  if (got != nullptr) {
    pokemonBiosSetFriend(got, 0x46);
    memoDataSet(0, got);
  }
  sTradedThisRun = true;
  msg = SpName(out.Species()) + " went to " + g3::GameName(sGba.game) + ", " + SpName(in.Species()) +
        " arrived." + (ribbonsIn + ribbonsOut ? " Gift ribbons shared: " + std::to_string(ribbonsIn) + " to XD, " + std::to_string(ribbonsOut) + " to the GBA." : std::string()) +
        " Save your game to keep it, then tap SAVE GBA COPY.";
  return true;
}

}

/* a save state loaded: a trade the page asked for and the game hadn't done yet is cancelled; a trade done earlier keeps its
   GBA side (that file is already written) while the game goes back to before it, so the page says so */
namespace {
const xd::savestate::BytesFeature sCompanionGbaState(
    "companion_gba", [](portstate::Out&) {},
    [](portstate::In&) {
      std::error_code ec;
      if (!sDir.empty() && fs::exists(sDir / "companion_trade.txt", ec)) {
        std::string line;
        {
          std::ifstream f(sDir / "companion_trade.txt");
          std::getline(f, line);
        }
        int a = 0, b = 0, c = 0;
        long n = 0;
        if (std::sscanf(line.c_str(), "%d,%d,%d,%ld", &a, &b, &c, &n) == 4)
          sResult = "{\"n\":" + std::to_string(n) + ",\"ok\":0,\"msg\":" + Esc("A save state was loaded, so the trade wasn't made.") + "}";
        fs::remove(sDir / "companion_trade.txt", ec);
      }
      if (sTradedThisRun)
        sStateNote = "A save state was loaded after a trade: your XD game went back to before it, but the GBA save keeps what it received.";
      sLast.clear();
      return true;
    });
}

/* Called by the stream overlay's companion every frame while the game runs. quiet: the player stands in the field. */
extern "C" int PortXD_TradeOpen(void); // stream_overlay.cpp (0.5.9): after the first visit to Gateon Port
extern "C" void PortXD_CompanionGba(const char* dirText, int tick, int quiet) {
  if (dirText == nullptr || dirText[0] == 0) return;
  const fs::path dir(dirText);
  sDir = dir;
  std::error_code ec;
  const fs::path req = dir / "companion_trade.txt";
  const bool asked = fs::exists(req, ec);
  if (tick % 60 != 7 && !asked) return;
  if (!fs::exists(dir / "gba" / "current.sav", ec) && !asked && !sRules) return; // nothing to do until a save is picked
  Rules();
  LoadGba(dir);
  std::string wait;
  if (asked) {
    std::string line;
    {
      std::ifstream f(req);
      std::getline(f, line);
    }
    int cx = 0, cs = 0, cg = 0;
    long cn = 0;
    const bool cancel = std::sscanf(line.c_str(), "%d,%d,%d,%ld", &cx, &cs, &cg, &cn) == 4 && cg == 9; // the page's CANCEL
    /* only in the field: no battle, no world map, no menu or message box of the game's or the port's */
    const int32_t win = windowGetActiveID();
    const bool safe = quiet && win == 0 && !PortMenu_Active() && !PortMenu_Pending() && !PortXD_PcTradeBusy();
    if (cancel) {
      fs::remove(req, ec);
      sResult = "{\"n\":" + std::to_string(cn) + ",\"ok\":0,\"msg\":" + Esc("Canceled. Nothing was changed.") + "}";
    } else if (!PortXD_TradeOpen()) {
      fs::remove(req, ec);
      sResult = "{\"n\":" + std::to_string(cn) + ",\"ok\":0,\"msg\":" + Esc("Trading opens after your first visit to Gateon Port.") + "}";
    } else if (!safe) {
      wait = win != 0 ? "Waiting: close the game's menu or message box (window " + std::to_string(win) + ")…"
                      : "Waiting for you to stand still in the field…";
    } else {
      fs::remove(req, ec);
      int xb = -9, xs = -1, gs = -1;
      long nonce = 0;
      std::string msg;
      bool ok = false;
      if (std::sscanf(line.c_str(), "%d,%d,%d,%ld", &xb, &xs, &gs, &nonce) == 4) ok = Trade(dir, xb, xs, gs, msg);
      else msg = "The trade request could not be read.";
      sResult = "{\"n\":" + std::to_string(nonce) + ",\"ok\":" + (ok ? "1" : "0") + ",\"msg\":" + Esc(msg) + "}";
      std::fprintf(stderr, "[companion gba] trade %s: %s\n", ok ? "done" : "refused", msg.c_str());
      sGbaTime = {};
      ForgetMemos();  // 0.5.9: both games' lists made fresh after a trade
      LoadGba(dir);
    }
  }
  const std::string t = Status(dir, wait);
  if (t != sLast && WriteAtomic(dir / "gba.js", t.data(), t.size())) sLast = t;
}
