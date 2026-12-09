/* Fossils and Kaminko's Fossil Reviver (0.5.9).

   XD has no fossil items (the disc's item list ends its Gen 3 part without them), so ORRE DS keeps the five fossils itself, in
   the save extension "fossils": the ones in your keeping, and the ones you have ever had.

   - Getting them: a TRADE achievement for each GBA game (the companion's rewards; stream_overlay.cpp's claims call
     xd::fossils::Give): FireRed the Helix Fossil, LeafGreen the Dome Fossil, Ruby the Root Fossil, Sapphire the Claw Fossil,
     Emerald the Old Amber. With Complete Pokedex on, after the story Kaminko hands over the ones you never had (and a P*DA
     letter from him says so, pda_mail.cpp).
   - Reviving: talk to Kaminko (whoever the game names KAMINKO, in any room). After his own words, while you keep a fossil, he
     offers to revive it, in the game's own message window and YES/NO box: YES gives its Pokemon (Lv 20, to the party or the
     PC), NO keeps the fossil. One fossil per talk.
   - How: floorExecScriptRes runs a person's talk script when the hero talks to them (heroMove.cpp); wrapped
     (-Wl,--wrap=floorExecScriptRes), after the real script, still on the hero's game thread, we talk on with the game's own
     winMsgOpenField / menuSubOpenYesNoField, and the texts are ours in the message bank (group 0x7D0, 0xBE40 up; added_rows.cpp
     gathers them). Not on Pokemon XG. */
#include "xd_fossils.h"

#include "xd_learnsets.h"
#include "xd_save_ext.h"

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <utility>
#include <vector>

extern "C" {
int32_t peopleGetTalkSctID(uint32_t group, uint32_t id);
void* floorCharacterBiosFindByResID(uint32_t group, uint32_t id);
uint32_t floorCharacterBiosGetNameID(void* ch);  // PCRET(u16)
uint32_t charNameBiosGetNameID(uint16_t id);
uint16_t* GSmsgGetGSchar(uint32_t key);
int32_t winMsgOpenField(void* msg, bool a, bool b);
void winMsgClose(int32_t a);
int8_t menuSubOpenYesNoField(void);
int32_t soundOpenPlayME(uint32_t id, int32_t time, int32_t vol);
int32_t PortXD_GiftPokemon(int32_t species, int32_t level, int32_t move1, int32_t move2, int32_t move3, int32_t move4, int32_t flags);
int32_t PortXD_GiftPokemonMade(int32_t species, int32_t level, int32_t kind);  // day_care.cpp (0.5.9)
int PortXD_StoryStep(int i, unsigned* battle, unsigned* story);
int PortXD_IsXG(void);
uint8_t fightIsFight(void);
int32_t GSfloorGetCurrent(void);
int PortXD_WailmerHintWanted(void);  // stream_overlay_rewards.cpp (0.5.9)
}

namespace xd::fossils {
namespace {

constexpr uint32_t kBank = 0x7D0u << 20;
constexpr uint32_t kText = 0xBE40;  // 0xBE40 + k: "A HELIX FOSSIL!"; 0xBE48 + k: revived; 0xBE50 + k: received; 0xBE58 up: the rest
constexpr uint32_t kAsk = 0xBE58, kStandBack = 0xBE59, kLookAfter = 0xBE5A, kNo = 0xBE5B, kNoRoom = 0xBE5C, kToPc = 0xBE5D,
                   kFound = 0xBE5E, kOhHo = 0xBE5F, kReviver = 0xBE60;
constexpr uint32_t kWailmerHint = 0xBE61, kWailmerHint2 = 0xBE62;  // 0.5.9: a Gateon Port sailor's word about the Wailmer gift
constexpr uint32_t kRevivedMe = 0x3C7, kReceivedMe = 0x3C8;  // the game's own jingles: evolving's, and getting something
constexpr int kLevel = 20;

uint8_t sHave = 0, sEver = 0;  // bit per fossil (Fossil order): in your keeping / ever had
bool sCompleteGift = false;    // set by the companion side once a frame: Complete Pokedex on (the setting is read there)

struct SaveExt {
  SaveExt() {
    xd::saveext::Handler h;
    h.name = "fossils";
    h.version = 1;
    h.required = false;
    h.save = [] { return std::vector<uint8_t>{sHave, sEver}; };
    h.load = [](const uint8_t* d, size_t n, uint16_t v) {
      if (v != 1 || n < 2) return false;
      sHave = d[0] & 0x1F, sEver = d[1] & 0x1F;
      return true;
    };
    h.reset = [] { sHave = 0, sEver = 0; };
    xd::saveext::Register(h);
  }
} sSaveExt;

uint32_t Msg(uint32_t id) { return kBank | id; }
void Say(uint32_t id) {
  winMsgOpenField(reinterpret_cast<void*>(static_cast<uintptr_t>(Msg(id))), true, false);
}
bool Ask(uint32_t id) {
  winMsgOpenField(reinterpret_cast<void*>(static_cast<uintptr_t>(Msg(id))), true, false);
  const bool yes = menuSubOpenYesNoField() == 0;  // 0: YES (as the game's own questions)
  winMsgClose(1);
  return yes;
}

/* the person the hero talks to is KAMINKO: by the name the game gives them (the disc's character names) */
bool IsKaminko(uint32_t group, uint32_t id) {
  void* ch = floorCharacterBiosFindByResID(group, id);
  if (ch == nullptr) return false;
  const uint32_t name = charNameBiosGetNameID(static_cast<uint16_t>(floorCharacterBiosGetNameID(ch) & 0xFFFF));
  const uint16_t* s = name != 0 ? GSmsgGetGSchar(name) : nullptr;
  if (s == nullptr) return false;
  const char* want = "KAMINKO";
  for (int i = 0; want[i] != 0; i++) {
    uint16_t c = s[i];
    if (c >= 'a' && c <= 'z') c = static_cast<uint16_t>(c - 'a' + 'A');
    if (c != static_cast<uint16_t>(want[i])) return false;
  }
  return s[7] == 0;
}

bool StoryOver() { return PortXD_StoryStep(13, nullptr, nullptr) == 1; }

/* 0.5.9: the Wailmer gift's hint. The sailor standing alone by the north docks of Gateon Port (room 0x99, the disc's
   sailor1_0100 at x -231, z 235) adds a line after his own words while the gift waits (stream_overlay_rewards.cpp). Found by
   room and place: the people of a room keep their places from the disc. */
float BeF32(const uint8_t* p) {
  const uint32_t v = static_cast<uint32_t>(p[0]) << 24 | static_cast<uint32_t>(p[1]) << 16 | static_cast<uint32_t>(p[2]) << 8 | p[3];
  float f;
  std::memcpy(&f, &v, 4);
  return f;
}
bool IsHintSailor(uint32_t group, uint32_t id) {
  if (GSfloorGetCurrent() != 0x99) return false;
  const auto* ch = static_cast<const uint8_t*>(floorCharacterBiosFindByResID(group, id));
  if (ch == nullptr) return false;
  const float x = BeF32(ch + 0x18), z = BeF32(ch + 0x20);  // floorCharacter: x, y, z at 0x18 (as the disc keeps them)
  return x > -236.0f && x < -226.0f && z > 230.0f && z < 240.0f;
}

/* after his own words: the missing fossils (Complete Pokedex, after the story), then one fossil to revive */
void TalkOn() {
  if (sCompleteGift && StoryOver() && (sEver & 0x1F) != 0x1F) {
    Say(kOhHo);
    Say(kFound);
    for (int k = 0; k < kCount; k++) {
      if (sEver & (1u << k)) continue;
      sHave |= static_cast<uint8_t>(1u << k), sEver |= static_cast<uint8_t>(1u << k);
      soundOpenPlayME(kReceivedMe, 0, 0xFF);
      Say(kText + 0x10 + static_cast<uint32_t>(k));
      std::fprintf(stderr, "[fossils] Kaminko gave the %s (Complete Pokedex)\n", kFossils[k].name);
    }
  }
  int k = 0;
  while (k < kCount && !(sHave & (1u << k))) k++;
  if (k == kCount) return;
  Say(kText + static_cast<uint32_t>(k));
  Say(kReviver);
  if (!Ask(kAsk)) {
    Say(kNo);
    return;
  }
  const uint32_t row = xd::learnsets::GameRow(static_cast<uint16_t>(kFossils[k].nat));
  Say(kStandBack);
  const int32_t r = row != 0 ? PortXD_GiftPokemonMade(static_cast<int32_t>(row), kLevel, 4) : -3;
  if (r >= 0 || r == -1) {
    sHave &= static_cast<uint8_t>(~(1u << k));
    soundOpenPlayME(kRevivedMe, 0, 0xFF);
    Say(kText + 8 + static_cast<uint32_t>(k));
    if (r == -1) Say(kToPc);
    Say(kLookAfter);
  } else {
    Say(kNoRoom);
  }
  std::fprintf(stderr, "[fossils] Kaminko revived the %s: %s (%d)\n", kFossils[k].name, r >= 0 || r == -1 ? "given" : "not given", r);
}

}  // namespace

void Give(int k) {
  if (k < 0 || k >= kCount) return;
  sHave |= static_cast<uint8_t>(1u << k), sEver |= static_cast<uint8_t>(1u << k);
}
uint8_t Have() { return sHave; }
uint8_t Ever() { return sEver; }
bool WantsLetter() { return sCompleteGift && StoryOver() && (sEver & 0x1F) != 0x1F; }
void SetComplete(bool on) { sCompleteGift = on; }

void AppendTexts(std::vector<std::pair<uint32_t, std::string>>& texts) {
  for (int k = 0; k < kCount; k++) {
    texts.emplace_back(Msg(kText + k), std::string("Oh-ho! What's this?{00}") + kFossils[k].article + " " + kFossils[k].upper + "!");
    texts.emplace_back(Msg(kText + 8 + k), std::string("Success! ") + kFossils[k].mon + "{00}has come back to life!");
    texts.emplace_back(Msg(kText + 0x10 + k), std::string("You received the{00}") + kFossils[k].upper + "!");
  }
  texts.emplace_back(Msg(kReviver), "My Fossil Reviver can bring the{00}Pokémon inside back to life!");
  texts.emplace_back(Msg(kAsk), "Shall I try?");
  texts.emplace_back(Msg(kStandBack), "Stand back! ...Whirr...{00}...Clank... ...Bzzzt...");
  texts.emplace_back(Msg(kLookAfter), "Look after it! It waited a very,{00}very long time for you.");
  texts.emplace_back(Msg(kNo), "Hmph! Come back when you're{00}ready to witness genius!");
  texts.emplace_back(Msg(kNoRoom), "Oh dear! You have no room for it.{00}Make some room, then come back.");
  texts.emplace_back(Msg(kToPc), "Your party is full, so it went{00}to your PC.");
  texts.emplace_back(Msg(kOhHo), "Oh-ho! You came! Splendid!");
  texts.emplace_back(Msg(kFound), "While digging out back, I found{00}these. Take them, take them!");
  texts.emplace_back(Msg(kWailmerHint), "Oh, and one more thing! Somebody{00}at the port has a Wailmer looking");
  texts.emplace_back(Msg(kWailmerHint2), "for a Trainer. Keep an eye on{00}your P★DA!");
}

}  // namespace xd::fossils

/* the hero's talk with a person (heroMove.cpp): the real script, then Kaminko talks on about fossils. Link-time wrap: not on
   MSVC or Apple (as unown_field.cpp's), where the reviver is not there. */
#if !defined(_MSC_VER) && !defined(__APPLE__)
extern "C" uint32_t __real_floorExecScriptRes(int32_t func, uint32_t group, uint32_t id);  // PCRET(u8)
extern "C" uint32_t __wrap_floorExecScriptRes(int32_t func, uint32_t group, uint32_t id) {
  const uint32_t r = __real_floorExecScriptRes(func, group, id);
  /* cheapest first: a fossil to talk about, then whether it is Kaminko, then that this is his talk (not one of his story scripts) */
  if (func != 0 && !PortXD_IsXG() && fightIsFight() == 0 && xd::fossils::IsKaminkoTalk(group, id) && peopleGetTalkSctID(group, id) == func)
    xd::fossils::TalkNow();
  else if (func != 0 && !PortXD_IsXG() && fightIsFight() == 0 && xd::fossils::IsWailmerHintTalk(group, id) && peopleGetTalkSctID(group, id) == func)
    xd::fossils::WailmerHintNow();
  return r;
}
#endif

namespace xd::fossils {
bool IsKaminkoTalk(uint32_t group, uint32_t id) { return (sHave != 0 || WantsLetter()) && IsKaminko(group, id); }
bool IsWailmerHintTalk(uint32_t group, uint32_t id) { return PortXD_WailmerHintWanted() != 0 && IsHintSailor(group, id); }
void WailmerHintNow() { Say(kWailmerHint), Say(kWailmerHint2); }
void TalkNow() { TalkOn(); }
}  // namespace xd::fossils
