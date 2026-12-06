# ORRE DS — plan for 0.5.9 (agreed Dec 3, 2026)

Nothing here is built yet. Mockups were approved in chat for every companion screen below.
Standing rules: no builds or pushes until the user says so, mockups first, native XD look, no game assets in the APK.

## 1. Fast travel (MAP page)
- Looking at a place on MAP (or tapping it on Home's world map) shows a gold **✈ FAST TRAVEL** button next to BACK TO LIVE.
- Places come from the game's own world-map table (`worldmapXD_data`: floor id + unlock flag; the page already gets it
  as XDOrre). Only places the in-game world map has unlocked; others show a grey "🔒 NOT ON THE WORLD MAP YET".
- The jump is the world map's own: `floorLink(floorID, 0)` = the area's main entrance (Mt. Battle → its entrance, never a
  floor). Mark the place visited with the world map's flag (`SetFlagData`: flag = 2).
- Only when quiet in the field (the test kit's `safe` check) and not in a pushed room (`GSfloorIsFloorPushed`).
- A new non-cheat action (the dev-menu queue's "warp" today needs the developer menu).
- **Block list (story safety):** no fast travel out of a place the story keeps you in: Citadark Isle before the end,
  Cipher Key Lair, the S.S. Libra and Realgam Tower during their story parts, and any room the world map can't be
  reached from at that story point. Work out the story values with the test kit before shipping.

## 2. PURIFY NOW (PURIFY page)
- Gold banner above the nine sets when a party Shadow Pokémon has a fully open heart: faces, "N IN YOUR PARTY ARE READY",
  **PURIFY NOW**.
- Runs the game's own Relic Stone purification: `preReliveSetParameter(0, 0, 1)` → `preReliveMain` (the game's message,
  its party menu to pick, the ceremony room 0x385, back). Party only, as the game allows; Chamber/PC ones must be
  taken into the party first. Only when quiet in the field.

## 3. POKé SPOTS tracker (MAP sub-page)
- A **POKé SPOTS** button after ALL PLACES in MAP's bottom row; three cards (Rock, Oasis, Cave).
- The game counts **steps, not time** (`esaba.cpp`): with snacks out and no visitor, one may come after `limitA` steps and
  surely by `limitB` (`flag4` = steps so far); a visitor eats one snack every `rate` steps (`flag8`) and leaves when they
  run out. Show: visitor, level range, snacks left, steps until it leaves, the next-visitor window, and when it
  arrived (the companion notes the time it first saw it). Our own visitors (Johto starters, Relicanth, legendaries,
  GBA guests) are rows of the same table.

## 4 + 5. Shiny settings (companion ENHANCED tab only, not the game's Settings)
- **No shiny lock** (on/off) and **Shiny odds** (1 IN 8192 / 1 IN 512). Day Care eggs stay 1 in 512.
- XD makes Pokémon with `pokemonCreateRndFit(..., rare, ...)`: rare 0 = never shiny (the lock), -1 = any, 1 = shiny.
  The port's XG mode already passes -1. Wrap it (`-Wl,--wrap=pokemonCreateRndFit`, C linkage, called across files):
  lock off → 0 becomes -1; odds 1/512 → when -1, roll 1 in 512 and ask for 1.
- Ordinary Poké Spot visitors get their PID from `pokemonCreateRnd` inside `esaba.cpp`: reroll it from the companion's
  spot code when a new visitor appears (1 in 512 → a shiny PID for the player's ID).
- **Legality:** `xd_legality.cpp` calls any shiny Shadow Pokémon illegal ("shiny.shadow"). With No shiny lock on, mark
  the save and let the GBA trade and online rooms accept them (or show why not) — otherwise the user's own shinies get
  refused.

## 7. Trading lock (GEN 3 TRADE page)
- The companion trade has no lock today. New: closed until the first visit to Gateon Port (world-map flag or the
  visited list), with the lock card from the mockup ("TRADING OPENS AT GATEON PORT"). The game's own HQ Lab GBA trade is
  untouched (needs a real GBA; post-game script lock).

## ★ Shiny star in the game itself
- Gold ★ after the name, before ♂/♀, on: the summary (the game already colours a shiny's name yellow,
  `menuPokemonStatus.cpp`), each party-menu row, the top-right of a PC box slot, and both battle HP boxes (foe's too).
- Mockup layout: Lv on its own summary line, a shorter party HP bar, so 10-letter names (MASQUERAIN) fit with the star.
  Check spacing on the real screens.

## Challenge mode (Hard)
- Companion ENHANCED tab: **ORIGINAL / HARD**. Pick Hard only on a new save, before its first battle; it can be turned
  back to Original at any time, never to Hard again. Kept in the save (save extension), so reinstalling can't undo it.
  Text: "Can be turned off later, but not back on."
- **Levels:** trainer Pokémon +2 at the start rising to +5 by the end; Shadow Pokémon +1 rising to +3 (story value
  0x3C4 scales it). Reuse the randomizer's trainer-level code path (`trainer_levels`, `level_caps.cpp`).
- **Safeguards:** (a) nothing more than 5 levels above the game's own curve for that story point; (b) a boss's new
  Shadow Pokémon gets the boost once, on its base level; (c) in a team, a normal Pokémon ends at most 2 levels above the
  team's highest Shadow Pokémon. Catch odds are Gen 3's (HP %, ball, status), so the Shadow boost doesn't lower them.
- **AI:** every trainer gets a strong AI profile (`DeckTrainer::getAIID`); find which ids the strong trainers use.
- **Moves/items:** bosses get hand-picked held items (Sitrus early; Leftovers/type boosters mid; Lum, Choice Band,
  Focus Band late) and level-up moves true to Gen 3.
- **First:** a test-kit button that writes every boss team (species, level, moves, items, free slots) to the report, so
  the existing bosses' new moves/items are picked from real data, not memory.
- Hard + the Level cap option can make bosses unbeatable: warn on the setting.

## 16 new Shadow Pokémon — both modes (Hard adds only its levels, AI and items)
From the GBA-slot Poké Spot guests, one family per boss, a stage that suits the level; each leaves the Poké Spots.
Uses the spare Shadow rows (`xd_extra_shadows.cpp`, 256 rows) — share them with "More Shadow Pokémon".

Placed from the real boss teams (test kit export, Dec 3): "free" = empty team places. Levels follow each boss's own team.

| Boss (story) | Free | Extra | Lv |
|---|---|---|---|
| Naps, HQ Lab (100) | 5 | **normal** Slakoth | 13 |
| Eagun, Agate (270) | 5 | **normal** Plusle (his Pikachu is Lv 12) | 12 |
| Lovrina, Cipher Lab (350) | 2 | Shadow Corphish | 22 |
| Miror B., Poké Spot (480) | 2 | Shadow Nidorino | 22 |
| Exol, Pyrite (490) | 2 | Shadow Skarmory | 25 |
| Snattle, Phenac Stadium (580) | 1 | Shadow Absol | 28 |
| Chobin, the robot (680, all three fights) | 2+ | Shadow Porygon | 27 |
| Smarton, S.S. Libra (730) | 2 | Shadow Lanturn | 28 |
| Zook (751, rematch 810) | 1 | his Seviper **becomes** Shadow Seviper (his Zangoose's rival; Dec 5: no second Seviper) | 31 |
| Miror B., Outskirt (770) | 1 | Shadow Vigoroth | 29 |
| Gonzap, Snagem (800) | 1 | Shadow Aerodactyl | 33 |
| Gorigan, Key Lair (860) | 0 | Shadow Armaldo **in place of** his Sealeo | 37 |
| Lovrina, Citadark (900) | 1 | Shadow Milotic | 39 |
| Snattle, Citadark (900) | 0 | Shadow Cradily **in place of** his Quagsire | 44 |
| Gorigan, Citadark (940) | 0 | Shadow Exploud **in place of** his Ursaring | 45 |
| Ardos (940) | 0 | his Kingdra **becomes** Shadow Kingdra | 46 |
| Eldes (940) | 0 | his Flygon **becomes** Shadow Flygon (Dec 5: was Shadow Dragonite in place of his Ninjask) | 50 |
| Greevil, team fight (960) | 3 once the birds move | Shadow Metagross, Shadow Heracross, Shadow Mantine | 50 / 48 / 48 |
| Greevil, Lugia fight (960) | 5 | Moltres, Articuno, Zapdos move here from his team (Lv 50 as now) | — |

**Greevil: still two fights.** His team becomes Rhydon, Exeggutor, Tauros (his own) + Metagross, Heracross, Mantine
(Fighting and Water/Flying fill gaps in the team); the birds join Lugia. Read which fight comes first before building.
**Catch rates (all modes):** the three birds 45, Lugia 30 (both up from the legendary 3). Gen 3 odds with an Ultra Ball:
birds about 33% at red HP and 70% asleep at 1 HP; Lugia about 22% and 47%. Heracross and Mantine leave the overworld
rares (Relic Forest and Phenac City keep their regulars).
The full boss data (teams, moves, items, AI ids) is in the Dec 3 report; it is the base for Hard's moves and items.
Shadow moves grow with the story: Shadow Rush early; Shadow Break / Shadow Wave mid; Shadow End / Shadow Storm late.
Check: XD already has a Shadow in the Dratini family (that's why the rare Dratini visitor was removed in 0.5.8), so
Dec 5: the user changed their mind; Eldes's own Flygon turns Shadow instead, so no new Shadow doubles one XD already has.

## Wild grass (Dec 6, build 24)
Tall grass made from the player's disc at start-up (mods_boot.cpp AddGrassRooms, a room recipe per place from
orre_ds.json's `wild_grass`: HQ Lab lawn tufts M5_out model 6, Relic Forest tall plants M3_cave_1F_1 model 1, all in one
model set per room, the "group" the recipes gained for it, since a map holds at most 64). Places, from the mockups of Dec 6:
Relic Forest 0x7D, Relic Stone clearing 0x7E, Mt. Battle's foot 0x14 (D2_out; confirmed in common.rel's floor table),
Kaminko's house 0xAD. Each step (10 units walked with the stick or pad) in a patch: 10% a battle, then 4 calm steps;
battles run in unown_field.cpp (kGrass) for the Unown battles' menu and the place's field. Setting gameplay.wild_grass.
Dec 6, later: the Outskirt Stand 0xA3 (S1_out) has dry grass: recipe pieces gained "tint" (the pictures' colours turned
to the tint keeping light and shade; CMPR by its block colours). Mt. Battle's patches moved onto its lawns (radius 10, the
lawn strips are narrow), Kaminko's patch off the stone ledge. Still to do: the rare slots (Relic Forest) are open.

## Later: overworld Pokémon (visible, walk up to battle)
Built like the legendary homes / Unown / the test kit's field Pokémon. Respawn later or on a new day. Towns and open
places only: none in villain bases or dungeons (Cipher Lab, Snagem Hideout, S.S. Libra, Cipher Key Lair, Citadark Isle).
Keep them out of the legendary-home and Unown rooms.

- Outskirt Stand (5–9): Zigzagoon, Spinda, Cacnea
- Pokémon HQ Lab (8–12): Pichu, Minun, Abra
- Gateon Port (10–14): Wingull, Tentacool
- Agate Village (14–18): Pikachu, Lotad
- Relic Forest (16–20): Volbeat, Illumise, Yanma · rare Heracross
- Pyrite Town (20–26): Murkrow, Kecleon, Sneasel
- Phenac City (26–32): Corsola, Barboach · rare Mantine
- Kaminko's house, outside (28–32): Spoink, Ditto · rare Castform
- Mt. Battle (40–50): Graveler, Torkoal, Medicham, Onix
- Realgam Tower (44–50): Girafarig, Stantler, Smeargle · rare Tropius
- **Starters:** Torchic, Treecko, Mudkip, Bulbasaur, Charmander, Squirtle stay rare Poké Spot guests during the main
  story; after the post-game unlocks they leave the spots and appear as rare spawns, first stage, about Lv 30:
  Torchic (Outskirt Stand), Squirtle (Gateon Port), Bulbasaur (Agate Village), Treecko (Relic Forest),
  Mudkip (Phenac City), Charmander (Mt. Battle).

### Research (Dec 4): how overworld Pokémon would work
- **What already exists:** the Unown and legendary homes show a Pokémon's battle model in a room, keep it solid, battle
  it with A (the Poké Spot wild setup) and hide it once caught or beaten. The test kit's field Pokémon shows any species.
  The room maps (MAP UNOWN ROOMS: 33 rooms mapped) say where the ground and walls are.
- **What is new:**
  1. More than one per room: today the field code shows one Pokémon per room (one state). Overworld needs 2-3 slots
     per room, each with its own model, place, level and caught/beaten state.
  2. Spawn points: random points on the room map's ground, away from walls, doors, the legendary homes and the Unown
     spots, and out of the player's path at the room's entrance.
  3. Movement: XD's battle models have no walking animation (they idle, attack, get hit, faint). Options: stand and
     idle, turn toward the player when close, or drift a few steps between pauses (sliding, as some Pokémon float).
     Standing and turning is the safe first step; the test kit can try each animation number on a model first.
  4. Encounters: walk up and press A, as with Unown (no surprise battles); its cry first, like the legendaries.
  5. Respawning: a caught one is gone for the day; a beaten or fled one comes back on re-entering the room. A new set
     each in-game day (the Poké Spot day clock).
  6. Levels and odds: each area's level range, a rare slot about 1 in 10 per room visit; Hard adds its +2 to +5.
  7. Companion: MAP lists each place's overworld Pokémon (caught ticked); DEX WHERE says "Overworld: <place>".
- **Limits to watch:**
  - Memory: each model is loaded into the game's own memory (the GameCube's 24 MB). Two or three per room should fit;
    the busiest rooms (Pyrite, Phenac) need a check with the test kit before shipping.
  - Heat: each model is drawn every frame. Two or three small models are a small cost; models only load in the room
    you are in, and none while the GPU is busy with a battle.
  - The Items/RUN battle menu fix must land first (today these battles have no Items slot, so nothing can be caught).
- **Build order:** (a) Items/RUN fix; (b) a test kit tool to show 3 Pokémon at once and step through animations;
  (c) multi-slot field code with standing Pokémon; (d) spawn tables, day respawn, companion pages; (e) movement.
- **To decide:** Heracross and Mantine are now on Greevil's team, so Relic Forest and Phenac City need new rare
  overworld Pokémon (not one XD already has as a Shadow Pokémon).

## Problems found while checking the plan, and the fixes
1. **Poké Spots running dry** (each spot needs two guests a day). Fixed so every spot keeps at least two regular guests:
   - Back in their spots (out of the overworld): Hoothoot and Misdreavus (Emerald Cave), Luvdisc and Clamperl (Emerald
     Oasis), Magikarp and Remoraid (LeafGreen Oasis), Miltank (LeafGreen Rock), Oddish (FireRed Oasis), Snubbull
     (FireRed Rock), Koffing (Sapphire Cave).
   - Base forms stay in spots, evolved forms in the overworld: Meditite (Ruby Rock) / Medicham, Geodude (Ruby Cave) /
     Graveler, Machop (LeafGreen Cave); Machoke and Weezing are dropped with Snagem Hideout.
   - Gastly back to Sapphire Cave and Wobbuffet back to Ruby Cave (the S.S. Libra has no spawns).
   - Shifted: Jigglypuff moves from FireRed Cave to FireRed Rock.
   - Result: Ruby Rock Aipom, Meditite · Ruby Oasis Wurmple, Plusle, Sunkern, Wailmer · Ruby Cave Geodude, Nincada, Wobbuffet ·
     Sapphire Rock Dunsparce, Delibird · Sapphire Oasis Azurill, Qwilfish · Sapphire Cave Wynaut, Koffing, Gastly · Emerald Rock
     Sudowoodo, Sentret · Emerald Oasis Luvdisc, Clamperl · Emerald Cave Misdreavus, Hoothoot · FireRed Rock Snubbull,
     Jigglypuff · FireRed Oasis Oddish, Slowpoke · FireRed Cave Clefairy, Smoochum, Igglybuff · LeafGreen Rock Miltank,
     Nidoran♀ · LeafGreen Oasis Remoraid, Magikarp · LeafGreen Cave Chimecho, Cleffa, Machop. Plus the rares
     (the starters during the story; Kabuto and Omanyte at FireRed Rock; Sapphire Cave's Castform moves to the overworld).
2. **Fast travel skipping story locks.** Only from a room that belongs to a place the world map has unlocked, never from
   a pushed room, and not inside the story windows of Citadark Isle, Cipher Key Lair, the S.S. Libra and Realgam Tower
   (story values to be read with the test kit before shipping).
3. **Shiny Shadow Pokémon "illegal".** A save with No shiny lock on is marked. The companion's GBA trade and casual
   online rooms accept its shiny Shadow Pokémon; competitive rooms refuse them with that reason, as they do cheats.
4. **Overlaps removed:**
   - Overworld families no longer doubled by Snagem: Koffing and Machop live only in the Poké Spots.
   - Unown left LeafGreen Cave's guests: Unown around Orre is the way to get them (its letters list).
   - Relicanth left Sapphire Oasis's guests: our Relicanth visitor (needs your own Wailord) is part of the Regi chain.
   - Shadow Porygon (the robot) and the FireRed Cave rare Porygon: the spot one is gone.
5. **Overlaps kept on purpose (noted):** (Shadow Dragonite, which doubled a family XD already has as a Shadow Pokémon,
   is gone since Dec 5: Eldes's Flygon turns Shadow instead.) Dratini is already the Champion of Orre reward. Wailmer is both Duking's gift and a Ruby Oasis guest. Day Care
   Nidoran♀ eggs also give Nidoran♂, besides the Shadow Nidorino.
6. **Placement:** Outskirt Stand, Gateon Port, Agate Village, Pyrite Town, Phenac City, Kaminko's house and Realgam
   Tower also hold legendary homes, and every overworld area has Unown rooms: overworld spawns must stand away from
   those exact spots (the homes' and Unown spots' positions are in unown_field.cpp).
7. The count is 16 new Shadow Pokémon (not 17: Slakoth and Plusle are normal).

## Still open
- Point 6 is Challenge mode (above). The "Add" note on the user's third card is still blank.
- From the Discord list, not picked: battle fast-forward, a Miror B. tracker, Shadow Pokémon moved earlier from
  Citadark, the game's own GBA trade with our save.

## Planned, waiting for the user's go (Dec 3)
- **Unown like the legendaries** (after the user's Unown test with the scroll fix): an Unown's cry before its battle
  (the same 1.4 s pause), and its room's battle field when the room has a story battle (the same lookup as the
  legendaries, by the room's place name). Rooms with no battle keep the Cave Poké Spot field.
- **Unown on walls (tools in this build):** the test kit's PLACE HERE puts a letter in a spot and it shows there; RAISE /
  LOWER / CLOSER / FARTHER move it a step at a time, and the spot is saved for the report. Still to do: the user picks
  wall spots, then they become the real spots. Original note: place some Unown against a wall, facing out from it, instead of standing on the floor. Needs a
  height and a facing per spot (picked with the test kit, as the legendary homes were); talking reach stays the
  distance on the ground. The room maps already know where the walls are.
- **Difficulty on the game's NEW GAME setup screen:** a row "Difficulty: Original / Hard" right after "Play the
  original game", with the companion's rules (Hard only on a new save, can go back to Original, never back to
  Hard). Mockup first.
  What it needs:
  - The row: a new `Kind::Difficulty` after "Play the original game" in `games/xd/src/settings_menu.cpp` (the row
    list is built near line 2692; labels, the value shown and left/right input are in RowLabel and the handlers
    below it).
  - The stored choice: a difficulty field in the setup struct, set in `s` and copied wherever `setup.pcBoxes` is.
  - Applying it: after the new save starts, `PortXD_OrreHardSet(1)` if Hard was picked. The "orre_ds" save
    extension's reset (`h.reset`, `orre_ds_battle.cpp` line 54) sets `sHard = 0` on a new game, so the call must
    come after that reset, and before the first battle (`PortXD_OrreHardOpen`).
  - Visibility: "Play the original game" starts at once with the plain rules, so the row only applies to Start.
    Challenge mode is ORRE DS's own (it loads under any engine), so decide whether Original should still allow it
    or lock it to Original.
- **Battle page bars:** the red bars the full width of each button, titles centered (mockup sent, waiting for OK).
- **Companion BAG / RUN in Unown battles:** match what the game's menu holds (GIVE IN, no BAG) once a log shows the
  menu's values.

## What the next report should show (logs added for it)
- Reward claims: `[companion] reward <id>: ...` for every result, `waiting (<why>)` while it waits, and
  `reward item "<name>" not among the game's item names` if a name is missing.
- Test kit actions that wait: `[companion] test kit: <request> waits (<why>)`.
- Companion BAG / RUN not on the menu: `[companion battle] wanted menu value N; the menu's places held: ...`.
- Legendary battles: `[legend] cry ...`, `[legend] battle field N (name)`, `[legend] the battle is over: result ...`,
  `[legend] after the battle: ...`. Unown battles the same with `[unown]`.
- Battle fields: test kit DATA ▸ Export battle fields (`[fields] ...`).
- Placed spots: `[unown] X moved to ...`, `[legend] preview moved to ...`, and unown_places.txt / legend_places.txt.
- Overworld test (test kit ADD): `[field mon] slot N ... loaded in X ms`, `memory before / after` (the game's heaps),
  `animation N on ...` (what each animation number does: tell me with photos).
- Unown and legendary battles: `[unown] RUN chosen: running away`.
- Speed: `[perf] game thread ...` and `[perf] threads ...` once a minute.
- Launcher: `[launcher] auto start on` and the launcher's own `auto start: ...` lines.

## Speed on the Thor (Dec 4)
- Thor Base, Pro and Max share one chip (Snapdragon 8 Gen 2: 3 x A510 2.0 GHz, 4 x A715/A710 2.8 GHz, 1 x X3 3.2 GHz;
  Adreno 740); they differ only in memory and storage. The Lite is a Snapdragon 865.
- Dec 3 report: the GPU used 7-9 ms of each 16.7 ms frame. The "CPU record" figure (16.6 ms) runs from frame start
  to frame end, waits included, so it was not the game's real work; in menus it read 7.5 ms. Clocks ran at about
  80-90% of their top (sustained mode and the governor). The sound thread ran on cores 0-4 and 6, slow cores included.
- Goal (the user, Dec 4): less heat, not more speed. The boost is a test choice, off by default. Heat levers to
  try once [perf] numbers are in: Performance mode (native 640x480, no in-between pictures), Frame rate 30, a lower
  Resolution, keeping steady clocks on, the companion's lighter mode, fewer companion picture/feed writes.
- Added for the next report: [perf] game thread work per picture (average, 95%, worst, over one / two fields, cores
  used) and the busiest threads; the speed boost (game thread off the slowest cores, Android performance hints);
  test kit DATA toggles for the boost and for sustained mode, to compare.
