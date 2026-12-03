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

| Boss (story value) | Extra | Lv |
|---|---|---|
| HQ Lab kidnapper (100) | **normal** Slakoth (no snag this early) | 13 |
| Agate elder (270) | **normal** Plusle (not Cipher) | 17 |
| Cipher Lab admin (350) | Shadow Corphish | 22 |
| Poké Spot dancer (480) | Shadow Nidorino | 24 |
| Pyrite agent (490) | Shadow Skarmory | 27 |
| Phenac Stadium admin (580) | Shadow Absol | 30 |
| The robot (680) | Shadow Porygon | 34 |
| S.S. Libra boss (730) | Shadow Lanturn | 36 |
| Outskirt dancer (770) | Shadow Seviper + Shadow Vigoroth (Libra boss gets Vigoroth if no room) | 38 / 37 |
| Snagem boss (800) | Shadow Aerodactyl | 42 |
| Key Lair admin (860) | Shadow Armaldo | 46 |
| Citadark admins (900) | Shadow Milotic, Shadow Cradily | 50 |
| Citadark trio (940) | Shadow Dragonite, Shadow Kingdra, Shadow Exploud | 55 / 54 / 53 |
| Greevil (960) | Shadow Metagross | 55 |

Shadow moves grow with the story: Shadow Rush early; Shadow Break / Shadow Wave mid; Shadow End / Shadow Storm late.
Check: XD already has a Shadow in the Dratini family (that's why the rare Dratini visitor was removed in 0.5.8), so
Shadow Dragonite doubles a family — the user asked for it; keep unless they change their mind.

## Later: overworld Pokémon (visible, walk up to battle)
Built like the legendary homes / Unown / the test kit's field Pokémon. Respawn later or on a new day. Not in Cipher bases.
Keep them out of the legendary-home and Unown rooms.

- Outskirt Stand (5–9): Zigzagoon, Spinda, Cacnea
- Pokémon HQ Lab (8–12): Pichu, Minun, Abra, Snubbull
- Gateon Port (10–14): Wingull, Tentacool, Magikarp, Remoraid, Luvdisc
- Agate Village (14–18): Pikachu, Oddish, Hoothoot, Lotad, Jigglypuff
- Relic Forest (16–20): Volbeat, Illumise, Yanma · rare Heracross
- Pyrite Town (20–26): Murkrow, Koffing, Kecleon, Sneasel
- Phenac City (26–32): Corsola, Clamperl, Barboach · rare Mantine
- Kaminko's house, outside (28–32): Spoink, Ditto · rare Castform
- S.S. Libra (32–36): Gastly, Misdreavus, Wobbuffet
- Snagem Hideout (38–42): Machoke, Weezing
- Mt. Battle (40–50): Graveler, Torkoal, Medicham, Onix
- Realgam Tower (44–50): Girafarig, Stantler, Miltank, Smeargle · rare Tropius
- **Starters:** Torchic, Treecko, Mudkip, Bulbasaur, Charmander, Squirtle stay rare Poké Spot guests during the main
  story; after the post-game unlocks they leave the spots and appear as rare spawns, first stage, about Lv 30:
  Torchic (Outskirt Stand), Squirtle (Gateon Port), Bulbasaur (Agate Village), Treecko (Relic Forest),
  Mudkip (Phenac City), Charmander (Mt. Battle).

## Problems found while checking the plan
1. **Poké Spots would run dry.** Each spot needs two guests a day, but moving all of the above out leaves: Emerald Cave
   none; Emerald Oasis and LeafGreen Oasis only their rare starter (none after the post-game); Ruby Cave, Sapphire Cave
   and LeafGreen Rock one each. Keep at least two regular guests per spot per game (choose which overworld species
   stay at their spot too).
2. **Fast travel can skip story locks** (see the block list in 1).
3. **Shiny Shadow Pokémon are "illegal"** to the port's legality check (see 4 + 5).
4. Overworld families appear at two stages in different places (Pichu/Pikachu, Koffing/Weezing, Machop spot/Machoke,
   Geodude spot/Graveler, Meditite spot/Medicham): fine like routes in other games, but each **species** is in one
   place only.
5. The count is 16 new Shadow Pokémon (not 17: Slakoth and Plusle are normal).

## Still open
- Point 6 is Challenge mode (above). The "Add" note on the user's third card is still blank.
- From the Discord list, not picked: battle fast-forward, a Miror B. tracker, Shadow Pokémon moved earlier from
  Citadark, the game's own GBA trade with our save.
