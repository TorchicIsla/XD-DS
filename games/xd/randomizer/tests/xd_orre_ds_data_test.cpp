/* ORRE DS's data file (games/xd/data/orre_ds.json, randomizer/orre_ds_data.cpp): the built-in file gives exactly the
   values the code had before the file existed, and a file of changes changes only what it names. */
#include <orre_ds_data.h>
#include <xd_learnsets.h>

#include <cstdio>
#include <string>

namespace od = xd::orreds;

static bool sOk = true;
static void check(bool cond, const std::string& what) {
  std::printf("%s %s\n", cond ? "ok  " : "FAIL", what.c_str());
  if (!cond) sOk = false;
}

/* the tables as they were written in the code (0.5.9, before the data file): species are the game's rows */
struct OldMember {
  uint32_t trainer, species, level;
  bool shadow;
  od::How how;
  uint32_t old;
  const char* who;
};
static const OldMember kOldMembers[] = {
    {17, 364, 13, false, od::How::Add, 0, "Naps"},
    {28, 353, 12, false, od::How::Add, 0, "Eagun"},
    {61, 326, 22, true, od::How::Add, 0, "Lovrina (Cipher Lab)"},
    {72, 33, 22, true, od::How::Add, 0, "Miror B. (Poke Spot)"},
    {87, 227, 25, true, od::How::Add, 0, "Exol"},
    {104, 376, 28, true, od::How::Add, 0, "Snattle (Phenac)"},
    {124, 137, 27, true, od::How::Add, 0, "Chobin"},
    {125, 137, 27, true, od::How::Add, 0, "Chobin"},
    {127, 137, 27, true, od::How::Add, 0, "Chobin"},
    {128, 171, 28, true, od::How::Add, 0, "Smarton"},
    {147, 379, 31, true, od::How::Become, 379, "Zook"},  // 0.5.9: his own Seviper becomes Shadow (was a second, added Seviper)
    {134, 365, 29, true, od::How::Add, 0, "Miror B. (Outskirt)"},
    {145, 142, 33, true, od::How::Add, 0, "Gonzap"},
    {165, 391, 37, true, od::How::Replace, 342, "Gorigan (Key Lair)"},
    {173, 329, 39, true, od::How::Add, 0, "Lovrina (Citadark)"},
    {191, 389, 44, true, od::How::Replace, 195, "Snattle (Citadark)"},
    {194, 372, 45, true, od::How::Replace, 217, "Gorigan (Citadark)"},
    {193, 230, 46, true, od::How::Become, 230, "Ardos"},
    {196, 334, 50, true, od::How::Become, 334, "Eldes"},  // 0.5.9: his own Flygon becomes Shadow (was Shadow Dragonite in place of Ninjask)
};
static const uint32_t kOldBirds[] = {146, 144, 145};
static const OldMember kOldGreevil[] = {{200, 400, 50, true, od::How::Add, 0, "Greevil"}, {200, 214, 48, true, od::How::Add, 0, "Greevil"},
                                        {200, 226, 48, true, od::How::Add, 0, "Greevil"}};
static const od::Home kOldHomes[] = {
    {377, 0x5A, -4.35f, 0.00f, -64.71f, -0.0011f, 1.0f, 48},  {378, 0x5C, 0.43f, 0.00f, 17.00f, 6.2322f, 1.0f, 48},
    {379, 0x40, 92.33f, 0.00f, -180.26f, 0.0004f, 1.0f, 48},  {380, 0x64, 0.86f, 66.05f, -203.08f, 0.0005f, 1.0f, 58},
    {381, 0x64, 0.86f, 66.05f, -203.08f, 0.0005f, 1.0f, 58},  {383, 0xAD, -3.71f, -0.29f, -66.81f, 0.3143f, 1.0f, 62},
    {382, 0x99, -17.31f, -58.00f, 40.40f, 1.5833f, 3.0f, 62}, {384, 0x3A, 0.17f, -14.50f, 101.83f, 6.2525f, 1.6f, 66},
    {250, 0x84, 296.24f, 160.00f, -120.62f, 5.5704f, 1.0f, 62}, {244, 0x77, 7.38f, 0.00f, 216.29f, 6.2601f, 1.0f, 60},
    {243, 0xA3, 63.01f, 0.00f, -15.63f, 0.1588f, 1.0f, 60},   {245, 0x5B, 1.38f, 0.12f, -34.97f, 6.2258f, 1.0f, 60},
    {150, 0x0A, 150.19f, 0.00f, 76.56f, 4.7124f, 1.0f, 70},   {386, 0x53, -3.17f, 0.00f, 81.82f, 3.5304f, 1.0f, 70},
};

static bool Same(const od::Member& m, const OldMember& o) {
  return m.trainer == o.trainer && m.species == o.species && m.level == o.level && m.shadow == o.shadow && m.how == o.how && m.old == o.old && m.who == o.who;
}
static bool Same(const od::Home& a, const od::Home& b) {
  return a.nat == b.nat && a.room == b.room && a.x == b.x && a.y == b.y && a.z == b.z && a.face == b.face && a.size == b.size && a.level == b.level;
}

int main() {
  check(od::NationalOf("Absol") == 359 && od::NationalOf("ABSOL") == 359 && od::NationalOf("mr mime") == 122 && od::NationalOf("Ho-Oh") == 250,
        "species names: capitals, spaces and signs do not count");
  check(od::NationalOf("Nidoran\xE2\x99\x80") == 29 && od::NationalOf("Nidoran F") == 29 && od::NationalOf("Nidoran M") == 32 && od::NationalOf("Missingno") == 0,
        "Nidoran: the sign or F / M; an unknown name is 0");

  od::Data d;
  std::string error;
  check(od::Parse(od::BuiltInText(), d, error), "the built-in file reads (" + error + ")");

  constexpr size_t kOldCount = sizeof kOldMembers / sizeof kOldMembers[0];
  bool members = d.members.size() == kOldCount;
  for (size_t i = 0; members && i < kOldCount; i++) members = Same(d.members[i], kOldMembers[i]);
  check(members, "new_members: the 19 members of the code, the same order, species rows and levels");

  bool greevil = d.greevil.lugiaFight == 199 && d.greevil.team == 200 && d.greevil.birds.size() == 3 && d.greevil.places.size() == 3;
  for (size_t i = 0; greevil && i < 3; i++) greevil = d.greevil.birds[i] == kOldBirds[i] && Same(d.greevil.places[i], kOldGreevil[i]);
  check(greevil, "greevil: Moltres, Articuno, Zapdos to the Lugia fight; Shadow Metagross 50, Heracross 48, Mantine 48 in their places");

  check(d.catchRates.size() == 5 && d.catchRates.at(144) == 45 && d.catchRates.at(145) == 45 && d.catchRates.at(146) == 45 && d.catchRates.at(249) == 30 &&
            d.catchRates.at(400) == 45,
        "catch_rates: the birds 45, Lugia 30, Metagross 45 (and nothing else)");

  constexpr size_t kHomes = sizeof kOldHomes / sizeof kOldHomes[0];
  bool homes = d.homes.size() == kHomes;
  for (size_t i = 0; homes && i < kHomes; i++) homes = Same(d.homes[i], kOldHomes[i]);
  check(homes, "legendary_homes: the 14 homes, the same order and the very same numbers (floats bit for bit)");
  check(d.dayCare.empty() && d.notes.empty(), "day_care: no changes built in; no notes");

  {  // a device file with only a few changes
    od::Data c = d;
    const char* text = R"({
      "catch_rates": {"Lugia": 60, "Absol": 90, "Pikachoo": 5, "Zapdos": 300},
      "legendary_homes": [{"species": "Kyogre", "size": 2.5, "level": 65}, {"species": "Celebi", "room": "0x10"}],
      "day_care": {"Absol": {"egg_cycles": 20, "hatches_into": "Absol", "egg_groups": "Field"}, "Eevee": {"females": "genderless"},
                   "Ditto": {"egg_groups": ["Bogus"]}},
      "colour": 3
    })";
    check(od::ApplyChanges(text, c, error), "a file of changes reads");
    check(c.members.size() == d.members.size() && c.greevil.birds == d.greevil.birds, "parts it does not name stay as built in");
    check(c.catchRates.at(249) == 60 && c.catchRates.at(od::NationalOf("Absol") == 359 ? xd::learnsets::GameRow(359) : 0) == 90 && c.catchRates.at(145) == 45 &&
              c.catchRates.size() == 6,
          "catch_rates: Lugia 60, Absol 90 added (its game row), the bad name and the rate past 255 refused, Zapdos kept");
    od::Home kyogre = d.homes[6];
    kyogre.size = 2.5f, kyogre.level = 65;
    check(Same(c.homes[6], kyogre) && c.homes.size() == 14 && Same(c.homes[5], d.homes[5]), "legendary_homes: Kyogre's size and level only; a home cannot be added");
    check(c.dayCare.size() == 2 && c.dayCare.at(359).hasCycles && c.dayCare.at(359).value.cycles == 20 && c.dayCare.at(359).value.base == 359 &&
              c.dayCare.at(359).value.g1 == 5 && c.dayCare.at(359).value.g2 == 5 && !c.dayCare.at(359).hasGender && c.dayCare.at(133).value.gender == -1,
          "day_care: Absol and Eevee changed, the bad egg group refused");
    check(c.notes.size() == 5, "five notes for the log (" + std::to_string(c.notes.size()) + "): Pikachoo, Zapdos 300, Celebi, Ditto, colour");
    for (const std::string& n : c.notes) std::printf("     note: %s\n", n.c_str());
  }
  {  // a mistake in a whole part leaves that part as it was
    od::Data c = d;
    check(od::ApplyChanges(R"({"new_members": [{"trainer": 17, "species": "Slakoth", "level": 500}], "greevil": {"birds": ["Moltres"], "in_their_places": []}})", c, error) &&
              c.members.size() == d.members.size() && c.greevil.places.size() == 3 && c.notes.size() == 2,
          "new_members with a level of 500 and a greevil with uneven lists: both left as built in, two notes");
    od::Data e = d;
    check(od::ApplyChanges(R"({"new_members": [{"who": "Naps", "trainer": 17, "species": "Eevee", "level": 15}]})", e, error) && e.members.size() == 1 &&
              e.members[0].species == 133 && e.members[0].how == od::How::Add && !e.members[0].shadow,
          "new_members given: the file's list replaces the built-in one");
    od::Data f = d;
    check(!od::ApplyChanges("{ not json", f, error) && !error.empty(), "not JSON: refused with the reason (" + error + ")");
  }

  {  // wild grass (0.5.9): the four places, their rooms and Pokemon, and the room recipe they make
    check(d.grass.size() == 5 && d.grass[0].room == 0x7D && d.grass[0].archive == "M3_cave_1F_1" && d.grass[1].room == 0x7E && d.grass[2].room == 0x14 &&
              d.grass[2].archive == "D2_out" && d.grass[3].room == 0xAD && d.grass[3].patches.size() == 4 && d.grass[3].patches[0].x == -90.f && d.grass[4].room == 0xA3 && d.grass[4].archive == "S1_out",
          "wild_grass: Relic Forest 0x7D, the Relic Stone clearing 0x7E, Mt. Battle's foot 0x14 (D2_out), Kaminko's house 0xAD (four patches, one on each lawn), the Outskirt Stand 0xA3");
    check(!d.grass[0].hasTint && d.grass[4].hasTint && d.grass[4].tint[0] == 200 && d.grass[4].tint[1] == 148 && d.grass[4].tint[2] == 66,
          "wild_grass: only the Outskirt Stand's grass is tinted (dry, amber)");
    const std::string dry = od::GrassRecipe(d.grass[4]);
    check(dry.find("\"tint\": [200, 148, 66]") != std::string::npos && od::GrassRecipe(d.grass[0]).find("tint") == std::string::npos,
          "GrassRecipe: the tint goes on the Outskirt Stand's pieces, and only there");
    bool mons = true;
    for (const od::Grass& g : d.grass) {
      mons = mons && !g.patches.empty() && !g.pokemon.empty() && g.rate == 10;
      for (const od::GrassMon& m : g.pokemon) mons = mons && m.row == xd::learnsets::GameRow(static_cast<uint16_t>(m.nat)) && m.low <= m.high && m.weight > 0;
    }
    check(mons, "wild_grass: every place has patches, Pokemon with their game rows and levels, and a rate of 10% a step");
    check(d.grass[0].pokemon[0].nat == 313 && d.grass[0].pokemon[0].low == 16 && d.grass[0].pokemon[0].high == 20 && d.grass[3].pokemon[2].nat == 351,
          "wild_grass: Relic Forest's Volbeat Lv 16-20; Kaminko's rare Castform");
    check(d.overworld.size() == 6 && d.overworld[0].room == 0x8F && d.overworld[2].room == 0x84 && d.overworld[5].room == 0x3A &&
              d.overworld[1].spots.size() == 8 && d.overworld[0].spots.size() == 12 && d.overworld[1].pokemon[2].nat == 7 && d.overworld[1].pokemon[2].rare && d.overworld[1].pokemon[2].afterStory &&
              d.overworld[5].pokemon[3].nat == 357 && d.overworld[5].pokemon[3].rare && !d.overworld[5].pokemon[3].afterStory && d.overworld[3].storyLow == -10,
          "overworld: six towns (the HQ Lab to Realgam), their spots and Pokemon; Squirtle a post-game rare at Gateon, Tropius rare at Realgam");
    check(d.overworld[1].scenery.size() == 2 && d.overworld[1].scenery[0].nat == 278 && !d.overworld[1].scenery[0].surface && d.overworld[1].scenery[0].count == 3 &&
              d.overworld[1].scenery[1].nat == 321 && d.overworld[1].scenery[1].surface && d.overworld[1].scenery[1].rise == 47.f && d.overworld[0].keepOut.size() == 4 &&
              d.overworld[1].scenery[0].lands && !d.overworld[1].scenery[1].lands && d.overworld[0].scenery[0].hover && d.overworld[0].scenery[0].minLevel == 10 &&
              d.overworld[0].scenery[0].kind == od::Overworld::Scenery::Kind::kRoam && d.overworld[0].scenery[0].path.size() == 3 && d.overworld[0].scenery.size() == 4 &&
              d.overworld[0].scenery[0].x == 38.f && d.overworld[0].scenery[1].count == 1 && d.overworld[0].scenery[1].hover &&
              d.overworld[4].scenery[0].kind == od::Overworld::Scenery::Kind::kLeap && d.overworld[4].scenery[0].radius == 36.f && d.overworld[4].scenery[0].count == 2 && d.overworld[3].scenery[0].kind == od::Overworld::Scenery::Kind::kCircle && d.overworld[3].scenery[0].lands &&
              d.overworld[5].scenery[0].nat == 18 && d.overworld[5].scenery[0].lands,
          "overworld: the scenery (Gateon's Wingull land, Wailord comes up; two Beautifly and two Dustox, each on its own part of the lawns, stop by you; Goldeen leap round Phenac's fountain; Murkrow circle low over Pyrite's square and land; Pidgeot land at Realgam); the HQ Lab's keep-out places");
    {
      int complete = 0, night = 0;
      for (const auto& g : d.grass) for (const auto& m : g.pokemon) complete += m.complete;
      for (const auto& o : d.overworld) for (const auto& m : o.pokemon) complete += m.complete, night += m.night && m.nat == 92;
      check(complete == 21 && night == 1 && d.grass[4].pokemon[4].nat == 29, "Complete Pokedex: 21 more wild Pokemon (Nidoran F at the Outskirt Stand), Gastly at night in Pyrite");
    }
    check(d.grass[4].pokemon[3].nat == 255 && d.grass[4].pokemon[3].afterStory && !d.grass[4].pokemon[0].afterStory,
          "wild_grass: Torchic comes to the Outskirt Stand after the story");
    {
      od::Data b = d;
      std::string err;
      od::ApplyChanges(R"({"overworld": [{"place": "X", "room": "0x84", "spots": [[0, 0, 0]], "pokemon": [{"species": "Pikachu", "levels": [5, 6]}]}]})", b, err);
      check(b.overworld.size() == 6 && !b.notes.empty(), "overworld: a place with one spot is refused and the list kept");
    }
    check(d.grass[0].story && d.grass[0].storyLow == -10 && d.grass[0].storyHigh == -6 && d.grass[2].storyLow == -6 && d.grass[4].storyLow == -12,
          "wild_grass: the levels follow the story (Relic Forest 10 to 6 below the next boss, Mt. Battle 6 to 2, the Outskirt Stand 12 to 8)");
    const std::string r = od::GrassRecipe(d.grass[0]);
    size_t pieces = 0, grouped = 0;
    for (size_t at = r.find("\"from\""); at != std::string::npos; at = r.find("\"from\"", at + 1)) pieces++;
    for (size_t at = r.find("\"group\": \"grass\""); at != std::string::npos; at = r.find("\"group\": \"grass\"", at + 1)) grouped++;
    check(r.find("\"base\": \"M3_cave_1F_1\"") != std::string::npos && pieces > 100 && pieces <= 240 && grouped == pieces,
          "GrassRecipe: Relic Forest's own room, " + std::to_string(pieces) + " pieces (at most 240), all in one group");
    check(od::GrassRecipe(d.grass[0]) == r, "GrassRecipe: the same grass on every start");
    od::Data c = d;
    check(od::ApplyChanges(R"({"wild_grass": [{"place": "Test", "room": "0x84", "archive": "M3_out", "patches": [{"x": 0, "z": 0, "r": 12}],
                                "pokemon": [{"species": "Pikachu", "levels": [14, 18]}]}]})", c, error) &&
              c.grass.size() == 1 && c.grass[0].room == 0x84 && c.grass[0].rate == 10 && c.grass[0].pokemon[0].weight == 1 && c.notes.empty(),
          "wild_grass given: the file's list replaces the built-in one (rate and weight have defaults)");
    od::Data e = d;
    check(od::ApplyChanges(R"({"wild_grass": [{"room": "0x84", "archive": "M3_out", "patches": [{"x": 0, "z": 0, "r": 99}], "pokemon": [{"species": "Pikachu", "levels": [18, 14]}]}]})", e, error) &&
              e.grass.size() == 5 && e.notes.size() == 1,
          "wild_grass with a radius of 99: left as built in, one note");
    od::Data t = d;
    check(od::ApplyChanges(R"({"wild_grass": [{"room": "0x84", "archive": "M3_out", "tint": [200, 148], "patches": [{"x": 0, "z": 0}], "pokemon": [{"species": "Pikachu", "levels": [14, 18]}]}]})", t, error) &&
              t.grass.size() == 5 && t.notes.size() == 1,
          "wild_grass with a tint of two numbers: left as built in, one note");
    od::Data f = d;
    check(od::ApplyChanges(R"({"wild_grass": [{"room": "0x84", "archive": "M3_out.fsys", "patches": [{"x": 0, "z": 0}], "pokemon": [{"species": "Pikachu", "levels": [14, 18]}]}]})", f, error) &&
              f.grass.size() == 5 && f.notes.size() == 1,
          "wild_grass with \"M3_out.fsys\" (not an archive name): left as built in, one note");
  }
  {
    /* route_grass (0.5.9.1): Route 1's shore and meadow, by route instead of room */
    const auto& r = d.routeGrass;
    bool ok = r.size() == 2 && r[0].route == "route_1" && r[1].route == "route_1" && r[0].room == 0 && r[0].archive.empty() &&
              r[0].patches.size() == 2 && r[1].patches.size() == 3 && r[0].story && r[0].storyLow == -12 && r[0].storyHigh == -8 &&
              r[0].field.size() == 1 && r[0].field[0] == "Gateon" && r[1].field[0] == "Agate";
    for (const auto& g : r)
      for (const auto& m : g.pokemon) ok = ok && m.nat > 0 && m.row > 0 && m.low <= m.high;
    ok = ok && r[0].pokemon.front().nat == 278 && r[1].pokemon.front().nat == 309;  // Wingull, Electrike
    check(ok, "route_grass: Route 1's shore (2 patches) and meadow (3), by route, every species known, the story's levels");
    for (const auto& g : d.grass) check(g.route.empty(), "wild_grass places name no route (" + g.place + ")");
    od::Data b = d;
    check(od::ApplyChanges(R"({"route_grass": [{"route": "Route 1", "patches": [{"x": 0, "z": 0}], "pokemon": [{"species": "Pikachu", "levels": [14, 18]}]}]})", b, error) &&
              b.routeGrass.size() == 2 && b.notes.size() == 1,
          "route_grass with a route of capitals and a space: left as built in, one note");
    od::Data two = d;
    check(od::ApplyChanges(R"({"route_grass": [{"route": "route_2", "patches": [{"x": 0, "z": 0}], "pokemon": [{"species": "Pikachu", "levels": [14, 18]}]},
                                                {"route": "route_2", "patches": [{"x": 50, "z": 0}], "pokemon": [{"species": "Pichu", "levels": [4, 8]}]}]})", two, error) &&
              two.routeGrass.size() == 2 && two.routeGrass[0].place == "route_2" && two.notes.empty() && two.grass.size() == d.grass.size(),
          "route_grass given: two parts of one route are fine; wild_grass is not touched");
  }

  std::printf(sOk ? "all passed\n" : "SOME FAILED\n");
  return sOk ? 0 : 1;
}
