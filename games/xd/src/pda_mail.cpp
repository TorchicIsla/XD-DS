/* Duking's rumors as real P★DA mail (0.5.8). Each legendary home (unown_field.cpp) has a letter from Duking; when its
   legendary is unlocked (stream_overlay.cpp's chains), the letter is put in the P★DA's mailbox like the game's own mail.

   - Texts: added to the game's message bank (added_rows.cpp's PortXD_MsgOpen gathers them), group 0x7D0, ids 0xBD00 up:
     0xBD00 the sender (DUKING; 0xBD01 KAMINKO for his fossils letter; 0xBD02 "???" for the Wailmer letter, the last), then per letter 0xBD10 + 2k the subject and 0xBD11 + 2k the letter itself.
   - Rows: the game's mail table (mailData, MailData rows of text ids) is copied once into a bigger one with 14 rows at its end.
   - Mailbox: mailAddMailbox(id), kept in the save like any mail. Limits of the game's mailbox: 32 letters at most, and the
     "unread" mark exists only for ids below 32, so these arrive already marked read. Without this mod, the letters stay in the
     mailbox but show blank (the rows aren't there).
   - Setting: companion_settings.txt "pdamail=0" turns new letters off (stream_overlay.cpp decides). */
#include "xd_pda_mail.h"

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>

extern "C" {
struct MailRow {
  uint32_t senderName, subject, contents, attachFileGroup, openFlag;
};
extern void* mailData;
extern uint32_t* mailData_number;
int mailAddMailbox(int id);         // PCRET(bool): int on PC
int mailChkReceiveMail(int id);
uint32_t mailGetNbMailInMailbox(void);  // PCRET(u16)
void* PortMem_LowAlloc(size_t size, size_t align);
}

namespace {
constexpr uint32_t kBank = 0x7D0u << 20;
constexpr uint32_t kSender = 0xBD00, kSenderKaminko = 0xBD01, kSenderUnknown = 0xBD02, kFirst = 0xBD10;

struct Letter {
  const char* subject;
  const char* text;
  int from = 0;  // 0 DUKING, 1 KAMINKO, 2 a sender not named yet ("???": Duking, before the player has met him)
};
/* in unown_field.cpp's kHomes order. The texts are the player's own (2026-12-02), the older four with their places moved to
   the legendaries' new homes. */
const Letter kLetters[] = {
    {"Markings at the Rock Poké Spot",
     "My friend, I've stumbled across something quite extraordinary! Strange dotted markings have appeared among the rocks at the Rock Poké Spot! They look almost like some sort of ancient message! I've been trying to make sense of them, but I reckon there's something buried deeper than anyone realizes! Take a good look around, mate. You might just uncover something marvelous!"},
    {"A chill at the Cave Poké Spot",
     "Hey, my friend! I've heard something mighty unusual about the Cave Poké Spot! Apparently, the temperature has dropped terribly, and folks are reporting an icy presence deeper inside the cave! Now, that's a curious thing in a place like Orre! Could there be an ancient Ice-type Pokémon hiding in there? I'd certainly like to find out! Have a look around, mate, and bring plenty of Poké Balls!"},
    {"Noises in the Cipher Key Lair",
     "All right, my friend! I've got another curious report for you! There's been some strange metallic clanging coming from the Cipher Key Lair! Folks say it sounds like something enormous shifting about deep inside! Now, considering the strange markings we've been finding, I wonder if this could be connected! You should investigate, mate. I have a feeling we're getting closer to something extraordinary!"},
    {"A red blur in Phenac City",
     "Hey there, my friend! There's something rather special happening around Phenac City! A few folks have reported seeing a little red Pokémon darting about, moving so quickly that nobody can get a proper look! Now, that sounds like a fascinating Pokémon to me! I reckon there's more to this than meets the eye. Have a wander around Phenac, mate, and see if you can spot it!"},
    {"A blue blur in Phenac City",
     "All right, my friend! Remember that unusual red Pokémon folks were spotting around Phenac? Well, there's more! Now people are reporting a blue Pokémon darting around the very same place! Can you believe it? I wonder if the two are related! You'd better head back to Phenac and have another look around, mate. Something tells me there's quite a pair of discoveries waiting for us!"},
    {"Rumbling by Kaminko's house",
     "All right, my friend! I've got quite a discovery for you! The ground around Kaminko's house keeps rumbling, and it's hotter than ever out there! One young fellow swears he spotted something enormous and red as lava snoozing right out back! Now, I don't know about you, but that's not something you see every day! Just bring along your best Poké Balls!"},
    {"A storm over Gateon Port",
     "Hey there, my friend! Something mighty strange is happening at Gateon Port! A storm keeps swirling around the place, and nowhere else! The water's risen right past the docks, and folks are saying they've spotted an enormous blue shape moving beneath the surface! Now, isn't that something? Keep your eyes peeled! You won't want to miss this one!"},
    {"Something fell on Realgam Tower",
     "All right, my friend! You're going to love this one! Last night, something came falling right out of the sky and landed on Realgam Tower! Folks say it's green, longer than a whole train, and the entire tower's been humming ever since! I've never seen anything like it, and I reckon this one's no ordinary Orre Pokémon! Bring your best Poké Balls along! What a discovery!"},
    {"A rainbow over Agate Village",
     "Hey, my friend! Have I got some wonderful news for you! Ever since those three Legendary Birds were set free, a rainbow has been appearing over Agate Village every single morning! And wouldn't you know it? Someone claims to have spotted a magnificent bird with seven different colors perched high above the village! Now, that's a sight I'd love to see myself! You've done so much for Pokémon already, so I'd say you've earned a closer look!"},
    {"Fire in Pyrite Town",
     "Hey there, my friend! Pyrite Town's got quite a story to tell! Several folks have reported seeing a blazing Pokémon racing through the streets! They say it moves like a bolt of fire and disappears before anyone can get close! Now, isn't that something? I'd wager it's no ordinary Pokémon! Why don't you take a look around town, mate? Just be ready for a speedy encounter!"},
    {"Thunder at Outskirt Stand",
     "All right, my friend! There's been some rather shocking news from Outskirt Stand! Travelers have been talking about strange flashes of lightning and a Pokémon moving faster than the eye can follow! Some reckon they've heard thunder even when the skies are clear! Now, that's worth investigating! Have a good look around the place, mate. You might find something truly electrifying!"},
    {"Clear water at the Oasis",
     "All right, my friend! You'll never guess what's happened at the Oasis Poké Spot! The water's turned so clear overnight that you can see right through to the bottom! I've never known anything like it! Some folks reckon a very special Pokémon must have passed through there. Now, wouldn't that be something? Put out some Poké Snacks and take a good look around, mate. There may be more to see than you think!"},
    {"Something in the Cipher Lab",
     "Hey there, my friend! I've received a rather unsettling report from the Cipher Lab! Apparently, there's something inside that's giving everyone the creeps! Folks say the air feels heavy, and that whatever's hiding in there has an incredible presence! Now, I've never been one to shy away from a Pokémon discovery, but I'd certainly take care going in! Bring your best Poké Balls, mate. You may need them!"},
    {"Energy on Citadark Isle",
     "All right, my friend! I've saved a particularly strange discovery for you! There's been word of an unusual energy coming from Citadark Isle, and nobody seems to know what to make of it! Some reckon it might be connected to something that came from beyond our world! Now, that's a discovery worth investigating! Head over there, mate, and see what's waiting. I have a feeling this one's going to be extraordinary!"},
    /* 0.5.9: not a home's: Kaminko's, after the story with Complete Pokedex while a fossil is missing (fossils.cpp), last */
    {"Fossils at the manor",
     "Oh-ho! Kaminko here, inventor of genius! While digging out back of my manor to bury a... small mistake, I found fossils! Real, ancient ones! My Fossil Reviver is itching to bring the Pokémon inside back to life, and who better to look after them than you? Do stop by the manor soon! Chobin will tidy up. Probably.",
     1},
    /* 0.5.9: the Wailmer gift, on the first visit to Gateon Port (stream_overlay_rewards.cpp). From "???": it is Duking, but the
       player hasn't met him yet; "my friend" gives him away later. Last, so the letters before keep their mail ids. */
    {"A gift at the port",
     "Ahoy there, young Trainer! You don't know me yet, but word travels fast around Gateon Port. One of the Wailmer I look after has taken a real shine to you, and it's itching to see the world! It's waiting for you right here at the port. Take good care of it, my friend!",
     2},
};
constexpr int kCount = static_cast<int>(sizeof kLetters / sizeof kLetters[0]);
int sFirstRow = 0;      // the mail id of letter 0 once the table is grown
void* sRows = nullptr;  // our copy (if the game loads its table again, it is grown again)

/* the game's text boxes don't wrap by themselves: a line break ({00}) about every 34 letters, between words */
std::string Wrap(const char* text) {
  std::string out, line, word;
  const auto letters = [](const std::string& s) {
    size_t n = 0;
    for (unsigned char c : s) n += (c & 0xC0) != 0x80;
    return n;
  };
  const auto flush = [&] {
    if (word.empty()) return;
    if (!line.empty() && letters(line) + 1 + letters(word) > 34) out += line + "{00}", line.clear();
    line += (line.empty() ? "" : " ") + word;
    word.clear();
  };
  for (const char* p = text; *p; p++) {
    if (*p == ' ') flush();
    else word += *p;
  }
  flush();
  return out + line;
}
}

namespace xd::pdamail {

int Count() { return kCount; }
int KaminkoLetter() { return kCount - 2; }
int WailmerLetter() { return kCount - 1; }

void AppendTexts(std::vector<std::pair<uint32_t, std::string>>& texts) {
  texts.emplace_back(kBank | kSender, "DUKING");
  texts.emplace_back(kBank | kSenderKaminko, "KAMINKO");
  texts.emplace_back(kBank | kSenderUnknown, "???");
  for (int k = 0; k < kCount; k++) {
    texts.emplace_back(kBank | (kFirst + 2u * static_cast<uint32_t>(k)), kLetters[k].subject);
    texts.emplace_back(kBank | (kFirst + 2u * static_cast<uint32_t>(k) + 1u), Wrap(kLetters[k].text));
  }
}

}

/* the game's mail table, once it is loaded: copied into one with our letters at its end */
extern "C" int PortXD_MailInstall(void) {
  if (sFirstRow != 0 && mailData == sRows) return 1;
  sFirstRow = 0;
  if (mailData == nullptr || mailData_number == nullptr || *mailData_number == 0 || *mailData_number > 4000) return 0;
  const uint32_t n = *mailData_number;  // rows 1..n (row 0 unused)
  auto* rows = static_cast<MailRow*>(PortMem_LowAlloc(sizeof(MailRow) * (n + 1 + kCount), 16));
  if (rows == nullptr) return 0;
  std::memcpy(rows, mailData, sizeof(MailRow) * (n + 1));
  for (int k = 0; k < kCount; k++) {
    MailRow& r = rows[n + 1 + k];
    r.senderName = kBank | (kLetters[k].from == 1 ? kSenderKaminko : kLetters[k].from == 2 ? kSenderUnknown : kSender);
    r.subject = kBank | (kFirst + 2u * static_cast<uint32_t>(k));
    r.contents = kBank | (kFirst + 2u * static_cast<uint32_t>(k) + 1u);
    r.attachFileGroup = 0, r.openFlag = 0;
  }
  mailData = rows;
  sRows = rows;
  *mailData_number = n + kCount;
  sFirstRow = static_cast<int>(n + 1);
  std::fprintf(stderr, "[mail] Duking's letters added as mail %d to %d\n", sFirstRow, sFirstRow + kCount - 1);
  return 1;
}

/* letter k (a home) into the P★DA's mailbox, once; 1 when it is there */
extern "C" int PortXD_MailDeliver(int k) {
  if (k < 0 || k >= kCount || !PortXD_MailInstall()) return 0;
  const int id = sFirstRow + k;
  if (mailChkReceiveMail(id) & 1) return 1;
  if ((mailGetNbMailInMailbox() & 0xFFFF) >= 32) return 0;
  const bool ok = (mailAddMailbox(id) & 1) != 0;
  std::fprintf(stderr, "[mail] letter %d (mail %d): %s\n", k, id, ok ? "in the mailbox" : "not added");
  return ok ? 1 : 0;
}
