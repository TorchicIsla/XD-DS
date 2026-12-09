#ifndef XD_FOSSILS_H
#define XD_FOSSILS_H

/* Fossils and Kaminko's Fossil Reviver (0.5.9, fossils.cpp) */
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace xd::fossils {

struct Fossil {
  const char* name;     // for the log and the companion
  const char* upper;    // in the game's messages
  const char* article;  // "A" / "an"
  const char* mon;      // what it revives into, in the game's messages
  int nat;
  const char* game;     // the GBA game whose TRADE achievement gives it
};
constexpr int kCount = 5;
constexpr Fossil kFossils[kCount] = {
    {"Helix Fossil", "HELIX FOSSIL", "A", "OMANYTE", 138, "FireRed"},
    {"Dome Fossil", "DOME FOSSIL", "A", "KABUTO", 140, "LeafGreen"},
    {"Root Fossil", "ROOT FOSSIL", "A", "LILEEP", 345, "Ruby"},
    {"Claw Fossil", "CLAW FOSSIL", "A", "ANORITH", 347, "Sapphire"},
    {"Old Amber", "OLD AMBER", "Some", "AERODACTYL", 142, "Emerald"},
};

void Give(int k);           // a fossil into your keeping (an achievement's reward)
uint8_t Have();             // bit per fossil: in your keeping
uint8_t Ever();             // bit per fossil: ever had
bool WantsLetter();         // Complete Pokedex, after the story, a fossil never had: Kaminko's letter and gift
void SetComplete(bool on);  // Complete Pokedex is on (stream_overlay.cpp reads the setting)
void AppendTexts(std::vector<std::pair<uint32_t, std::string>>& texts);
bool IsKaminkoTalk(uint32_t group, uint32_t id);
void TalkNow();
bool IsWailmerHintTalk(uint32_t group, uint32_t id);  // 0.5.9: Gateon Port's sailor and the Wailmer gift
void WailmerHintNow();

}  // namespace xd::fossils

#endif
