#ifndef XD_CHALLENGES_H
#define XD_CHALLENGES_H

#include <string>
#include <vector>

namespace xd::challenges {

struct Rule {
  const char* id;
  const char* (*label)();
  const char* (*info)();
};

const std::vector<Rule>& Rules();
const Rule* Find(const std::string& id);
const char* Requires(const std::string& id);

std::vector<std::string> TestSwitch();

void SetActive(const std::vector<std::string>& ids, const char* why);
bool Active(const char* id);
bool AnyActive();
std::string ActiveIds();

bool RefusePress(const void* activeWindow, unsigned newButtons, std::string& message);

void PurifyChamberOpen(void* state);
void PurifyChamberClosed();
std::string DevMarkLost(unsigned species);

void Frame();

std::vector<std::string> TakeLog();

std::vector<std::string> State();
void SetState(const std::vector<std::string>& lines, const char* why);

int LevelCapAt(unsigned story, unsigned* bossBattle);
/* wild grass (0.5.9): the strongest level of the story's next boss (after the end, the final boss's), or 0 when unknown */
int StoryBossLevel(unsigned story);
int BattleMaxLevel(unsigned battle, std::string* who);
void LogLevelCaps();
int SpotLevelCap();

/* the companion test kit's boss-team export (0.5.9): every boss battle's opposing trainers, read from the disc's decks */
struct TeamSlot {
  bool shadow = false;
  unsigned shadowId = 0, row = 0, level = 0, item = 0, moves[4] = {0, 0, 0, 0}, shadowMoves[4] = {0, 0, 0, 0};
};
struct BossTrainer {
  unsigned after = 0, battle = 0, place = 0, trainer = 0, ai = 0, nameKey = 0;
  std::string file;
  std::vector<TeamSlot> team;  // the six places, empty ones as row 0
};
std::vector<BossTrainer> BossTeams();

/* battle fields (0.5.9): a field's name; the first field whose name, or one of whose battles' opponents, holds one of the
   keys (in order; case ignored), -1 if none; and every field and battle as text (the test kit's Export battle fields) */
std::string FieldName(unsigned field);
int FieldFor(const std::vector<std::string>& keys);
std::string FieldList();

}

#endif
