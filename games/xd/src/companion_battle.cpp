// The dual-screen companion's battle page: battle.js (who is out on each side, whether the game is waiting for your
// command) and taps on the bottom screen turned into the game's own battle choices.
//
// How a tap becomes a choice: while the game's battle command menu (menu 0x3A) waits, the companion moves its cursor to
// FIGHT (or POKéMON, BAG, RUN/CALL) and confirms it, as pressing A would. The battle then asks the port's hook
// PortXD_FightMenuCommand (decomp: fightMenu.cpp) what to do; for a move or a switch the companion answers with the
// same action the game's own move or Pokémon menu would make, after the same checks (PP, disabled moves, fainted or
// already out). Anything else, or anything that doesn't check out, falls back to the game's own menus on the top screen.
// Not in online battles.
//
// Our side and the team come from the battle itself (not the story party), so battle-mode teams work too. The Pokemon
// that is choosing is matched by its place in the battle team (not its nickname). While the page shows the battle, the
// game's own command menu (0x3A) is drawn invisible (settings_menu.cpp asks PortXD_CompanionHidesMenu); it still runs,
// so the controller still works, and it comes back whenever the page hands a choice to the top screen.

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <atomic>
#include <chrono>
#include <fstream>
#include <mutex>
#include <string>

#include <imgui.h>

#include <game/shared/menu_work.h>

#include "xd_pokedex.h"
#include "savestate_features.h"

extern "C" {
int PortXD_UnownBattling(void);
uint8_t fightFloor_GetFightKindNigeruFlag(void* floor); /* 1: this battle can be run from (the menu shows RUN) */
int PortXD_UnownLetterOf(uint32_t rnd);
uint32_t pokemonBiosGetRnd(void*);
void PortVideo_SetFrameDrawer(void (*draw)());
void PortMenu_PictureRect(float* x, float* y, float* scale);
float PortXD_GameTextWidth(const char* text, float scale);
void PortXD_GameText(float x, float y, const char* text, uint8_t r, uint8_t g, uint8_t b, uint8_t a, float scale);
uint8_t fightIsFight(void);
void* fightFloorGetGcHeroFightTrainerPtr(void* floor);
uint16_t fightFloorGetFightTrainerFightOutPokemonPtrAry(void* floor, void* trainer, void** ary, uint8_t ally, uint8_t fightOut);
void* fightOutPokemonGetPokemonPtr(void* fop);
void* fightOutPokemonGetNicknamePtr(void* fop);
uint8_t fightOutPokemonCheckFightOut(void* fop);
uint8_t fightFloorIsNowEncountTuusinTaisen(void* floor);
uint8_t fightKind_CheckFightKind(int32_t kind);
int32_t windowGetActiveID(void);
tagWINDOW_WORK* windowSearchID(int32_t id);
int32_t menuSetCursor(int32_t id, int8_t cursor);
uint8_t fightOutPokemonCheckFightActionWazaSelect(void* fop, int32_t flag);
uint8_t fightOutPokemonCheckCanOutOkWazaBanme(void* fop, uint16_t sel, int32_t flag, uint16_t* other);
uintptr_t pokemonGetStatus(void* p, int32_t a, int32_t what, uint16_t index);
void* fightSeqSelectDefensePokemonPtr(void* fop, uint16_t waza, uint32_t type, void* (*select)(void*, uint16_t, uint32_t), uint8_t random,
                                      uint8_t special, int8_t rangeOverride);
void* fightTargetGetPtr(int32_t kind, void* p, uint16_t id);
uint16_t fightTargetGetTragetPtrToRelativeHostSideFightTargetId(void* target, uint16_t id);
void fightOutPokemonCreateFightActionAttackWaza(void* fop, int32_t a, int32_t b, int32_t c, void* data, uint32_t waza, uint16_t target, int8_t sel,
                                                int32_t d);
void fightOutPokemonCreateFightAction(void* fop, int32_t a, int32_t b, int32_t c, void* data, int32_t arg);
uintptr_t fightTrainerGetStatus(void* trainer, int32_t a, int32_t what, uint16_t index);
uint8_t fightPokemonCheckValid(void* fightPokemon);
void* fightTrainerGetFightPokemonPtrToFightOutPokemonPtr(void* trainer, void* fightPokemon);
void menuFightCloseTop(int32_t wait);
uint16_t pokemonBiosGetPokemonDataId(void* pokemon);
uint8_t pokemonBiosGetLevel(void* pokemon);
uint32_t pokemonGetJoutaiDataId(void* pokemon);
uint8_t pokemonIsDarkPokemon(void* pokemon);
uint32_t pokemon_GetHp(void* pokemon);
uint32_t pokemon_GetMaxHp(void* pokemon);
void* fightPokemon_GetPokemonBuffPtr(void* fightPokemon);
char* pokemonBiosGetNicknamePtr(void* pokemon);
uint16_t pokemonBiosGetPokemonWazaDataId(void* pokemon, uint32_t slot);
int32_t PortXD_MoveCategory(uint16_t waza);
uint8_t pokemonBiosGetPokemonWazaPp(void* pokemon, uint32_t slot);
uint8_t pokemonBiosGetPokemonWazaPpCount(void* pokemon, uint32_t slot);
void* wazaDataBiosGetPtr(uint16_t id);
uint32_t wazaDataBiosGetName(void* waza);
uint16_t* GSmsgGetGSchar(uint32_t msg);
extern uint32_t* waza_data_number;
extern uint8_t fight_action_data_turn[];
extern uint8_t fight_action_data_waza[];
extern int32_t (*PortXD_FightMenuCommand)(void* trainer, void* outPokemon, uint16_t id, int32_t top);
}

namespace {

namespace fs = std::filesystem;
constexpr int32_t kTopMenu = 0x3A;

struct Pending {
  char kind = 0; // 'm' move, 's' switch, 't' just pick a top option (bag, run/call)
  int sel = -1;  // move slot 0-3 / party slot 0-5 / top value
  int target = 0;
  int row = 0;   // the Pokemon that should act (its species row)
  long nonce = 0;
  int phase = 0, cursor = 0, frames = 0;
  int want = -1; // the top menu value to reach
};
Pending sPend;
std::string sResult;
int32_t (*sPrevHook)(void*, void*, uint16_t, int32_t) = nullptr;
bool sHooked = false;
int sTargetPick = 0;
bool sPageShown = true;  // the page is on its battle view (it says so with a 'v' line)
bool sHideSetting = true; // companion_settings.txt hidebm=0 turns it off
bool sReveal = false;     // a choice was handed to the top screen: show the menu until it closes
int sMenuGone = 0;
bool sHide = false;
/* the top screen's sign while the menu is hidden ("CHOOSE ON THE BOTTOM SCREEN"): companion_settings.txt bsign=0 turns it
   off. It shows at the bottom edge, then after 3 seconds slides down until only its top shows. Drawn on the render thread. */
bool sSignSetting = true;
std::atomic<bool> sSignOn{false};
std::atomic<long long> sSignSince{0};
std::mutex sSignLock;
std::string sSignName;
long long NowMs() {
  return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
}
void DrawSign() {
  if (!sSignOn.load()) return;
  std::string name;
  {
    std::lock_guard<std::mutex> l(sSignLock);
    name = sSignName;
  }
  float x0 = 0, y0 = 0, sc = 1;
  PortMenu_PictureRect(&x0, &y0, &sc);
  if (sc <= 0.f) return;
  ImDrawList* dl = ImGui::GetForegroundDrawList();
  auto P = [&](float x, float y) { return ImVec2(x0 + x * sc, y0 + y * sc); };
  const char* text = "CHOOSE ON THE BOTTOM SCREEN";
  const float ts = 0.72f, ns = 0.6f;
  const float tw = PortXD_GameTextWidth(text, ts), nw = name.empty() ? 0.f : PortXD_GameTextWidth(name.c_str(), ns);
  const float h = 30.f, tab = name.empty() ? 0.f : nw + 14.f;
  const float w = 6.f + 8.f + tab + (tab > 0.f ? 10.f : 0.f) + tw + 12.f + 12.f + 8.f + 6.f;
  /* 3 s at the bottom edge, then 0.35 s down until 8 units show */
  const float t = static_cast<float>(NowMs() - sSignSince.load()) / 1000.f;
  const float k = t < 3.f ? 0.f : t > 3.35f ? 1.f : (t - 3.f) / 0.35f;
  const float top = 440.f + (472.f - 440.f) * (k * k * (3.f - 2.f * k));
  const float left = 320.f - w * 0.5f;
  dl->AddRectFilled(P(left, top + 2.f), P(left + w, top + h + 2.f), IM_COL32(0, 0, 0, 110), 9.f * sc);           // shadow
  dl->AddRectFilled(P(left, top), P(left + w, top + h), IM_COL32(190, 190, 197, 255), 9.f * sc);           // the game's grey frame
  dl->AddRectFilled(P(left + 4.f, top + 4.f), P(left + w - 4.f, top + h - 4.f), IM_COL32(16, 16, 20, 255), 6.f * sc);
  float x = left + 4.f + 6.f;
  if (tab > 0.f) {
    dl->AddRectFilled(P(x, top + 7.f), P(x + tab, top + h - 7.f), IM_COL32(214, 34, 40, 255), 3.f * sc);
    PortXD_GameText(x + 7.f, top + 8.f, name.c_str(), 255, 255, 255, 255, ns);
    x += tab + 10.f;
  }
  PortXD_GameText(x, top + 6.f, text, 255, 255, 255, 255, ts);
  x += tw + 12.f;
  dl->AddTriangleFilled(P(x, top + 11.f), P(x + 12.f, top + 11.f), P(x + 6.f, top + 19.f), IM_COL32(255, 216, 74, 255));
}
struct SignRegister {
  SignRegister() { PortVideo_SetFrameDrawer(&DrawSign); }
} sSignRegister;

std::string Esc(const std::string& s) {
  std::string o = "\"";
  for (unsigned char c : s) {
    if (c == '"' || c == '\\') o += '\\', o += static_cast<char>(c);
    else if (c >= 0x20) o += static_cast<char>(c);
  }
  return o + "\"";
}

void Done(bool ok, const std::string& msg) {
  if (!ok) sReveal = true; // the top screen takes over: let the player see its menu
  sResult = "{\"n\":" + std::to_string(sPend.nonce) + ",\"ok\":" + (ok ? "1" : "0") + ",\"msg\":" + Esc(msg) + "}";
  std::fprintf(stderr, "[companion battle] %s: %s\n", ok ? "done" : "left to the game", msg.c_str());
  sPend = Pending{};
}

bool SameName(const uint16_t* a, const uint16_t* b) {
  if (a == nullptr || b == nullptr) return false;
  for (int i = 0; i < 11; i++) {
    if (a[i] != b[i]) return false;
    if (a[i] == 0) return true;
  }
  return true;
}

/* the battle team's place 0-5 of a Pokemon that is out (the index the switch uses: status 0x45), or -1 */
int SlotOf(void* trainer, void* fop) {
  if (trainer == nullptr || fop == nullptr) return -1;
  for (uint16_t i = 0; i < 6; i++) {
    void* fp = reinterpret_cast<void*>(fightTrainerGetStatus(trainer, 0, 0x45, i));
    if (fp != nullptr && fightPokemonCheckValid(fp) && fightTrainerGetFightPokemonPtrToFightOutPokemonPtr(trainer, fp) == fop) return i;
  }
  return -1;
}

std::string MonText(void* poke) {
  const char* n = poke != nullptr ? pokemonBiosGetNicknamePtr(poke) : nullptr;
  return n != nullptr ? xd::pokedex::Utf8(reinterpret_cast<const uint16_t*>(n)) : std::string();
}

/* a battle Pokemon's moves: name, type, PP, max PP, description, power, accuracy (power 0: a status move), category (0 status, 1 physical, 2 special) */
std::string MovesJson(void* poke) {
  std::string t = "[";
  for (uint32_t k = 0; k < 4 && poke != nullptr; k++) {
    const uint16_t id = pokemonBiosGetPokemonWazaDataId(poke, k);
    if (id == 0) continue;
    void* w = wazaDataBiosGetPtr(id);
    if (w == nullptr) continue;
    const xd::pokedex::MoveInfo mi = xd::pokedex::MoveInfoOf(id);
    const int base = static_cast<const uint8_t*>(w)[1]; // WazaData::pp
    const int maxPp = base + base * pokemonBiosGetPokemonWazaPpCount(poke, k) / 5;
    const uint16_t* nm = GSmsgGetGSchar(wazaDataBiosGetName(w));
    t += std::string(t.size() > 1 ? "," : "") + "[" + Esc(nm != nullptr ? xd::pokedex::Utf8(nm) : std::string()) + "," + Esc(mi.typeName) + "," +
         std::to_string(pokemonBiosGetPokemonWazaPp(poke, k)) + "," + std::to_string(maxPp) + "," + Esc(mi.text) + "," +
         std::to_string(mi.power) + "," + std::to_string(mi.accuracy) + "," + std::to_string(PortXD_MoveCategory(id)) + "]";
  }
  return t + "]";
}

void* PickTarget(void* p, uint16_t, uint32_t id) {
  void* t = fightTargetGetPtr(sTargetPick == 1 ? 0x10 : 0xF, p, static_cast<uint16_t>(id));
  if (t == nullptr || !fightOutPokemonCheckFightOut(t)) t = fightTargetGetPtr(sTargetPick == 1 ? 0xF : 0x10, p, static_cast<uint16_t>(id));
  return t != nullptr && fightOutPokemonCheckFightOut(t) ? t : nullptr;
}

/* the battle asks what the chosen top option does: answer for the companion's move or switch */
int32_t Hook(void* trainer, void* p, uint16_t id, int32_t top) {
  if (sPrevHook != nullptr) {
    const int32_t r = sPrevHook(trainer, p, id, top);
    if (r >= 0) return r;
  }
  if (sPend.kind == 0 || sPend.phase < 2) return -1;
  if (sPend.row != 0 && SlotOf(trainer, p) + 1 != sPend.row) return -1; // another Pokemon is asking (double battle): the game asks it
  if (sPend.kind == 'm' && top == 0) {
    const int sel = sPend.sel;
    if (fightOutPokemonCheckFightActionWazaSelect(p, 1) != 0) return Done(false, "This Pokemon can't choose a move now."), -1;
    uint16_t other = 0;
    if (fightOutPokemonCheckCanOutOkWazaBanme(p, static_cast<uint16_t>(sel), 1, &other) != 0) return Done(false, "That move can't be used now."), -1;
    void* poke = fightOutPokemonGetPokemonPtr(p);
    const uint16_t waza = static_cast<uint16_t>(pokemonGetStatus(poke, 0, 0x7F, static_cast<uint16_t>(sel)));
    if (waza == 0 || waza_data_number == nullptr || waza >= *waza_data_number || waza == 0x176) return Done(false, "That move can't be used."), -1;
    if (fightKind_CheckFightKind(0xA) || fightKind_CheckFightKind(0x11)) return Done(false, "In this battle the move is picked on the top screen."), -1;
    sTargetPick = sPend.target;
    void* target = fightSeqSelectDefensePokemonPtr(p, waza, id, &PickTarget, 1, 0, -1);
    if (target == nullptr) return Done(false, "No target for that move."), -1;
    const uint16_t rel = fightTargetGetTragetPtrToRelativeHostSideFightTargetId(target, id);
    fightOutPokemonCreateFightActionAttackWaza(p, 0, 0x13, 0, fight_action_data_waza, waza, rel, static_cast<int8_t>(sel), 0);
    Done(true, "Move chosen.");
    return 0;
  }
  if (sPend.kind == 's' && top == 2) {
    const int slot = sPend.sel;
    void* fp = reinterpret_cast<void*>(fightTrainerGetStatus(trainer, 0, 0x45, static_cast<uint16_t>(slot)));
    if (fp == nullptr || !fightPokemonCheckValid(fp)) return Done(false, "That Pokemon can't come out."), -1;
    if (static_cast<bool>(pokemonGetStatus(fp, 0, 0xD2, 0))) return Done(false, "That Pokemon can't battle."), -1;
    if (fightTrainerGetFightPokemonPtrToFightOutPokemonPtr(trainer, fp) != nullptr) return Done(false, "That Pokemon is already out."), -1;
    void* buff = fightPokemon_GetPokemonBuffPtr(fp);
    if (buff != nullptr && (pokemon_GetHp(buff) & 0xFFFF) == 0) return Done(false, "That Pokemon has fainted."), -1;
    const int32_t change = static_cast<int32_t>(pokemonGetStatus(fp, 0, 0xCE, 0));
    fightOutPokemonCreateFightAction(p, 0, 9, 0, fight_action_data_turn, change);
    Done(true, "Switch chosen.");
    return 0;
  }
  return -1;
}

bool Online() { return fightFloorIsNowEncountTuusinTaisen(nullptr) != 0; }

/* drive the game's command menu toward sPend.want, then confirm it */
void Drive() {
  if (sPend.kind == 0) return;
  tagWINDOW_WORK* w = windowGetActiveID() == kTopMenu ? windowSearchID(kTopMenu) : nullptr;
  if (w == nullptr) {
    if (sPend.phase >= 2 && ++sPend.frames > 600) Done(false, "The game didn't take the choice; pick it on the top screen."); // stale
    return;
  }
  if (sPend.phase == 2) { // confirmed, but the menu is back: the game refused (or asked another Pokemon)
    if (++sPend.frames > 30) Done(false, "Pick it on the top screen.");
    return;
  }
  if (sPend.phase == 0) {
    if (++sPend.frames < 20) return; // let the menu finish opening
    sPend.phase = 1, sPend.cursor = 0, sPend.frames = 0;
    menuSetCursor(kTopMenu, 0);
    return;
  }
  /* phase 1: look for the cursor place whose value is the one wanted (the menu updates it each frame) */
  if (++sPend.frames < 3) return;
  sPend.frames = 0;
  static std::string seen;
  if (sPend.cursor == 0) seen.clear();
  seen += (seen.empty() ? "" : " ") + std::to_string(sPend.cursor) + "=" + std::to_string(w->cursor88);
  if (w->cursor88 == sPend.want) {
    sPend.phase = 2;
    w->done = 1;
    return;
  }
  if (++sPend.cursor > 7) {
    std::fprintf(stderr, "[companion battle] wanted menu value %d; the menu's places held: %s\n", sPend.want, seen.c_str());
    Done(false, "That isn't on the game's menu right now.");
    return;
  }
  menuSetCursor(kTopMenu, static_cast<int8_t>(sPend.cursor));
}

}

/* settings_menu.cpp: draw the game's battle command menu invisible? */
extern "C" int PortXD_CompanionHidesMenu(int32_t menuID) { return sHide && menuID == kTopMenu ? 1 : 0; }

/* a save state loaded: a tap that was on its way belongs to another moment of the battle, so it is dropped (the page is
   told), and the top screen's menu and sign start over. Nothing is kept in the state itself. */
namespace {
const xd::savestate::BytesFeature sCompanionBattleState(
    "companion_battle", [](portstate::Out&) {},
    [](portstate::In&) {
      if (sPend.kind != 0) {
        sResult = "{\"n\":" + std::to_string(sPend.nonce) + ",\"ok\":0,\"msg\":" + Esc("A save state was loaded, so that choice wasn't sent.") + "}";
        sPend = Pending{};
      }
      sReveal = false, sMenuGone = 0;
      sSignOn.store(false);
      return true;
    });
}

/* an Unown's letter (0 A .. 27 ?), for its face picture on the companion */
std::string LetterJson(uint16_t row, void* poke) {
  if (row != 201 || poke == nullptr) return "";
  return ",\"letter\":" + std::to_string(PortXD_UnownLetterOf(pokemonBiosGetRnd(poke)));
}

extern "C" void PortXD_CompanionBattle(const char* dirText, int tick) {
  if (dirText == nullptr || dirText[0] == 0) return;
  if (!sHooked) {
    sHooked = true;
    sPrevHook = PortXD_FightMenuCommand;
    PortXD_FightMenuCommand = &Hook;
  }
  const fs::path dir(dirText);
  std::error_code ec;
  const bool fight = fightIsFight() != 0;
  void* hero = fight ? fightFloorGetGcHeroFightTrainerPtr(nullptr) : nullptr;
  const bool online = fight && Online();
  /* a tap from the page */
  const fs::path req = dir / "companion_battle.txt";
  if (fs::exists(req, ec)) {
    std::string line;
    {
      std::ifstream f(req);
      std::getline(f, line);
    }
    fs::remove(req, ec);
    char kind = 0;
    int sel = -1, target = 0, row = 0;
    long nonce = 0;
    if (std::sscanf(line.c_str(), "%c,%d,%d,%d,%ld", &kind, &sel, &target, &row, &nonce) == 5 && kind == 'v') {
      sPageShown = sel != 0; // the page left or came back to its battle view
    } else if (std::sscanf(line.c_str(), "%c,%d,%d,%d,%ld", &kind, &sel, &target, &row, &nonce) == 5 && hero != nullptr && !online &&
               (kind == 'm' ? sel >= 0 && sel < 4 : kind == 's' ? sel >= 0 && sel < 6 : true) && target >= 0 && target < 2 && row >= 0 && row <= 6) {
      sPend = Pending{};
      sPend.kind = kind, sPend.sel = sel, sPend.target = target, sPend.row = row, sPend.nonce = nonce;
      sPend.want = kind == 'm' ? 0 : kind == 's' ? 2 : sel; // 't': 1 bag, 3 run or call
      if (kind == 'x') Done(false, "Cancelled.");
    } else if (nonce != 0) {
      sPend.nonce = nonce;
      Done(false, online ? "Not in online battles." : "Not in a battle.");
    }
  }
  if (!fight || hero == nullptr) {
    if (sPend.kind != 0) Done(false, "The battle ended.");
  } else {
    Drive();
    if (sPend.kind == 't' && sPend.phase == 2) Done(true, "Opened on the top screen.");
  }
  if (tick % 300 == 140) {
    std::ifstream f(dir / "companion_settings.txt");
    std::string line;
    sHideSetting = true, sSignSetting = true;
    while (f && std::getline(f, line)) {
      if (line.rfind("hidebm=0", 0) == 0) sHideSetting = false;
      if (line.rfind("bsign=0", 0) == 0) sSignSetting = false;
    }
  }
  {
    const bool menuUp = fight && windowGetActiveID() == kTopMenu;
    if (!menuUp) {
      if (++sMenuGone > 30) sReveal = false; // the menu closed: next time it is the page's again
    } else {
      sMenuGone = 0;
    }
    sHide = fight && hero != nullptr && !online && sHideSetting && sPageShown && !sReveal;
    const bool sign = sHide && sSignSetting && menuUp && sPend.kind == 0;
    if (sign && !sSignOn.load()) sSignSince.store(NowMs());
    sSignOn.store(sign);
  }
  if (tick % 10 != 3 && !(sPend.kind == 0 && !sResult.empty() && tick % 2 == 0)) return;
  std::string t = "window.XDBattle&&XDBattle({\"on\":" + std::string(fight && hero != nullptr ? "1" : "0");
  if (fight && hero != nullptr) {
    tagWINDOW_WORK* w = windowGetActiveID() == kTopMenu ? windowSearchID(kTopMenu) : nullptr;
    const bool waiting = w != nullptr && !online;
    t += ",\"online\":" + std::string(online ? "1" : "0") + ",\"wait\":" + (waiting ? "1" : "0");
    void* ours[8] = {};
    void* foes[8] = {};
    const uint16_t nOurs = fightFloorGetFightTrainerFightOutPokemonPtrAry(nullptr, hero, ours, 1, 1);
    const uint16_t nFoes = fightFloorGetFightTrainerFightOutPokemonPtrAry(nullptr, hero, foes, 0, 1);
    int ask = 0;
    if (waiting && w->params[0] != 0) {
      /* the menu's work starts with the asking Pokemon's nickname: the same memory as one of ours, else the same name */
      const auto* name = reinterpret_cast<const uint16_t*>(w->params[0]);
      for (uint16_t i = 0; i < nOurs && i < 8 && ask == 0; i++)
        if (static_cast<const void*>(fightOutPokemonGetNicknamePtr(ours[i])) == static_cast<const void*>(name)) ask = SlotOf(hero, ours[i]) + 1;
      for (uint16_t i = 0; i < nOurs && i < 8 && ask == 0; i++)
        if (SameName(name, static_cast<const uint16_t*>(fightOutPokemonGetNicknamePtr(ours[i])))) ask = SlotOf(hero, ours[i]) + 1;
      for (uint16_t i = 0; i < nOurs && i < 8; i++) // the sign's name tab: the Pokemon that is choosing
        if (ask != 0 && SlotOf(hero, ours[i]) + 1 == ask)
          if (void* p = fightOutPokemonGetPokemonPtr(ours[i])) {
            std::lock_guard<std::mutex> l(sSignLock);
            sSignName = MonText(p);
          }
      /* the fourth button is RUN when the battle's kind allows running, else CALL (the menu's own byte here, 0x16, is the
         other way round, and showed RUN where the game showed CALL) */
      t += ",\"run\":" + std::to_string(fightFloor_GetFightKindNigeruFlag(nullptr) == 1 ? 1 : 0);
      t += ",\"wild\":" + std::to_string(PortXD_UnownBattling());  // an Unown or legendary battle: no BAG, GIVE IN for RUN
    }
    t += ",\"ask\":" + std::to_string(ask) + ",\"ours\":[";
    for (uint16_t i = 0, n = 0; i < nOurs && i < 8; i++) {
      const int k = SlotOf(hero, ours[i]);
      if (k >= 0) t += std::string(n++ ? "," : "") + std::to_string(k + 1);
    }
    /* the battle team (battle mode teams too): place k = the switch index */
    t += "],\"team\":[";
    for (uint16_t k = 0, n = 0; k < 6; k++) {
      void* fp = reinterpret_cast<void*>(fightTrainerGetStatus(hero, 0, 0x45, k));
      if (fp == nullptr || !fightPokemonCheckValid(fp)) continue;
      void* poke = fightPokemon_GetPokemonBuffPtr(fp);
      if (poke == nullptr) continue;
      const uint16_t row = pokemonBiosGetPokemonDataId(poke);
      if (row == 0) continue;
      const bool out = fightTrainerGetFightPokemonPtrToFightOutPokemonPtr(hero, fp) != nullptr;
      const bool cant = static_cast<bool>(pokemonGetStatus(fp, 0, 0xD2, 0));
      char b[160];
      std::snprintf(b, sizeof b, "{\"k\":%u,\"row\":%u,\"lv\":%u,\"hp\":%u,\"max\":%u,\"st\":%u,\"shadow\":%d,\"out\":%d,\"cant\":%d,\"name\":",
                    k + 1, row, pokemonBiosGetLevel(poke), pokemon_GetHp(poke) & 0xFFFF, pokemon_GetMaxHp(poke) & 0xFFFF,
                    pokemonGetJoutaiDataId(poke), pokemonIsDarkPokemon(poke) != 0 ? 1 : 0, out ? 1 : 0, cant ? 1 : 0);
      t += std::string(n++ ? "," : "") + b + Esc(MonText(poke)) + ",\"mv\":" + MovesJson(poke) + LetterJson(row, poke) + "}";
    }
    t += "],\"foes\":[";
    for (uint16_t i = 0; i < nFoes && i < 8; i++) {
      void* p = fightOutPokemonGetPokemonPtr(foes[i]);
      if (p == nullptr) continue;
      char b[200];
      std::snprintf(b, sizeof b, "%s{\"row\":%u,\"lv\":%u,\"hp\":%u,\"max\":%u,\"shadow\":%d,\"st\":%u}", t.back() == '[' ? "" : ",",
                    pokemonBiosGetPokemonDataId(p), pokemonBiosGetLevel(p), pokemon_GetHp(p) & 0xFFFF, pokemon_GetMaxHp(p) & 0xFFFF,
                    pokemonIsDarkPokemon(p) != 0 ? 1 : 0, pokemonGetJoutaiDataId(p));
      t += b;
      if (pokemonBiosGetPokemonDataId(p) == 201) t.insert(t.size() - 1, LetterJson(201, p));
    }
    t += "]";
    if (sPend.kind != 0) t += ",\"busy\":" + std::to_string(sPend.nonce);
  }
  if (!sResult.empty()) t += ",\"res\":" + sResult;
  t += "});\n";
  static std::string last;
  if (t == last) return;
  const fs::path part = dir / "battle.js.part";
  {
    std::ofstream f(part, std::ios::binary | std::ios::trunc);
    f << t;
  }
  fs::rename(part, dir / "battle.js", ec);
  last = t;
}
