/* ORRE DS: the dual-screen build's own content, read from a JSON file instead of tables in the code.

   The built-in copy is games/xd/data/orre_ds.json (built into the program). A file orre_ds.json in the game's data
   folder changes parts of it on the device (src/orre_ds_data_load.cpp reads it at start-up). Species are written by
   name; here they are kept both as the national Pokedex number and as the game's own row. */
#ifndef XD_ORRE_DS_DATA_H
#define XD_ORRE_DS_DATA_H

#include <array>
#include <cstdint>
#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace xd::orreds {

enum class How { Add, Replace, Become };

struct Member {
  uint32_t trainer = 0;
  uint32_t species = 0;  // the game's row
  uint32_t level = 0;
  bool shadow = false;
  How how = How::Add;
  uint32_t old = 0;  // Replace: the member it takes the place of (the game's row); Become: the species itself
  std::string who;
};

struct Greevil {
  uint32_t lugiaFight = 199, team = 200;
  std::vector<uint32_t> birds;  // the game's rows, in order
  std::vector<Member> places;   // the new Shadow Pokemon in the birds' places, in the same order
};

struct Home {
  int nat = 0;  // national Pokedex number
  uint16_t room = 0;
  float x = 0, y = 0, z = 0, face = 0, size = 1;
  uint8_t level = 0;
};

/* the Day Care's breeding row of one species (day_care.cpp's BreedRow) */
struct Breed {
  int8_t g1 = 0, g2 = 0, gender = 0, cycles = 0;
  int16_t base = 0;
};
/* a change to one species' row: only the parts given (has*) */
struct BreedChange {
  bool hasGroups = false, hasGender = false, hasCycles = false, hasBase = false;
  Breed value;
};

/* wild grass (0.5.9): patches of tall grass in a room, made at start-up from pieces of the player's own disc (the HQ Lab
   lawn's grass tufts and Relic Forest's tall plants; GrassRecipe), and the wild Pokemon met by walking in them
   (unown_field.cpp). */
struct GrassPatch {
  float x = 0, y = 0, z = 0, r = 16;  // the middle, the ground's height there and the radius
};
struct GrassMon {
  int nat = 0;
  uint32_t row = 0;  // the game's row
  uint8_t low = 1, high = 1;
  uint16_t weight = 1;
  bool afterStory = false;  // after_story: met only once the story is over (the post-game starters)
  bool rare = false;        // rare (overworld): only in a room's rare slot, about 1 visit in 10
  bool complete = false;    // complete: only with Settings > Enhanced > Complete Pokedex (the ones that make one GBA game enough)
  bool night = false;       // night: only from 7 in the evening to 6 in the morning (the device's clock)
};
struct Grass {
  std::string place;    // for the log and the companion
  std::string archive;  // the room's archive on the disc, without .fsys (M3_cave_1F_1)
  uint16_t room = 0;    // its floor number (the test kit shows it)
  /* route_grass (0.5.9.1): the XD: DS route this part of grass is on ("route_1"); the room number is known only once the
     route's room is made at start-up (routes.cpp), and the route draws its own grass, so room and archive are not given */
  std::string route;
  uint8_t rate = 10;    // chance of a wild battle per step in the grass, in percent
  std::vector<std::string> field;  // words that find the place's own battle field (as the legendary homes'); none: the Rock Poke Spot's
  bool hasTint = false;            // the grass's colour (dry grass in the desert): what mid-grey becomes, red, green, blue
  uint8_t tint[3] = {128, 128, 128};
  /* story_levels: the levels follow the story, [lowest, highest] next to the strongest Pokemon of the story's next boss
     (after the end, the final boss's): [-10, -6] is 10 to 6 below it. Without it, or when the story can't be read, each
     Pokemon's own levels */
  bool story = false;
  int8_t storyLow = 0, storyHigh = 0;
  std::vector<GrassPatch> patches;
  std::vector<GrassMon> pokemon;
};

/* overworld Pokemon (0.5.9): Pokemon standing in a town's main room, 2 or 3 a visit, each at one of the room's spots (found
   from the room maps, away from walls, doors, people, the legendary homes and the Unown). Walk up and press A for a battle
   (unown_field.cpp). Caught: gone for the day; beaten or fled: back the next time you come in. */
struct OverworldSpot {
  float x = 0, y = 0, z = 0;
};
struct Overworld {
  std::string place;
  uint16_t room = 0;
  std::vector<std::string> field;  // as wild_grass
  bool story = false;              // story_levels, as wild_grass
  int8_t storyLow = 0, storyHigh = 0;
  std::vector<OverworldSpot> spots;
  std::vector<GrassMon> pokemon;   // the rare ones (rare: true) only in the rare slot
  float wander = 0.f;              // 1.0: how far from its spot one walks about (0: the usual 60)
  bool lowWalls = false;           // 1.0: low rims (fountains, planters) stop its walks too
  /* 1.0: places its walks keep out of, for parts of the town's model the collision does not block (the HQ Lab's round
     building and dome): a circle {x, z, r, 0} or a box {x0, z0, x1, z1, 1} */
  struct KeepOut { float a = 0.f, b = 0.f, c = 0.f, d = 0.f; bool box = false; };
  std::vector<KeepOut> keepOut;
  /* 1.0: Pokemon there only to be seen (no battle, nothing to say): birds circling ("circle": round "at", "radius" across,
     "height" over it, "speed" turns a second, "count" of them) or a big one coming up out of the water now and then
     ("surface": "at" on the water, coming up "rise" units, back under after a while) */
  struct Scenery {
    int nat = 0;
    uint32_t row = 0;
    enum class Kind { kCircle, kSurface, kDrift, kPerch, kLeap, kRoam } kind = Kind::kCircle;
    bool surface = false;  // (kind == kSurface)
    float x = 0.f, y = 0.f, z = 0.f, radius = 30.f, height = 15.f, speed = 0.5f, rise = 40.f, size = 1.f;
    float dirX = 0.f, dirZ = 1.f, span = 14.f, every = 3.f;  // leap: its way, how far, how often (s)
    std::vector<std::array<float, 4>> perches;               // perch: x, y, z, the way it faces (one per count)
    std::vector<std::array<float, 3>> path;                  // roam: the loop's points, x, y (the ground), z (2 to 12)
    int count = 1;
    bool day = false, night = false;  // only by day (6 am to 7 pm) / only at night
    /* 1.0: in reach, a battle: "lands" (a circling bird now and then lands on a free spot of the place) or "hover" (a low
       one stops by the player); levels as the place's Pokemon, never under min_level (an evolved one) */
    bool lands = false, hover = false;
    uint8_t low = 5, high = 5, minLevel = 1;
  };
  std::vector<Scenery> scenery;
};

struct Data {
  std::vector<Member> members;
  Greevil greevil;
  std::map<uint32_t, uint8_t> catchRates;  // the game's row -> the lowest snag rate
  std::vector<Home> homes;
  std::map<int, BreedChange> dayCare;      // national number -> change
  std::vector<Grass> grass;                // wild grass, by room
  std::vector<Grass> routeGrass;           // 0.5.9.1: the grass of XD: DS's routes, by route and part (route_grass)
  std::vector<Overworld> overworld;        // overworld Pokemon, by room
  std::vector<std::string> notes;          // what was refused or left out, for the log
};

/* the room recipe (engine/rooms, docs/modding/room-format.md) that puts this place's grass into its room: the same
   tufts in the same places on every start (scattered from a fixed seed) */
std::string GrassRecipe(const Grass& g);
/* how far a step is, for counting steps in the grass (the hero walks about this far per step) */
constexpr float kGrassStep = 10.f;

/* the built-in file's text (games/xd/data/orre_ds.json) */
std::string_view BuiltInText();

/* Reads a whole file into out (the built-in one). False with error when the file cannot be used at all. */
bool Parse(std::string_view text, Data& out, std::string& error);

/* Changes base with a file of changes: each part the file has replaces (new_members, greevil, wild_grass, route_grass, overworld) or changes
   (catch_rates, legendary_homes by species, day_care) that part of base. A part with a mistake is left as it was, with a note in
   base.notes. False with error only when the text is not JSON at all. */
bool ApplyChanges(std::string_view text, Data& base, std::string& error);

/* The data the game uses: the built-in file with the device's orre_ds.json applied, read once on the first call
   (src/orre_ds_data_load.cpp, in the game only). */
const Data& Current();

/* a species name -> national number (0: unknown). Capitals, spaces and signs do not count. */
int NationalOf(std::string_view name);

}  // namespace xd::orreds

#endif
