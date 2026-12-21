# XD: DS: release notes

The version is in `DS_VERSION`. Each push to `dual-screen` builds that version; its section below becomes the release notes on GitHub. Raise the version for a new release; a rebuild of the same version replaces that release's APK.

## v1.0
### Added
- **Pokémon Follow, built in (Settings › Pokemon Follow, on with Enhanced):** the first Pokémon in your party that can fight walks behind you in the field, with no mod to download. Fish and whales (Magikarp, Wailmer and the like), which can't walk on land, let the next one follow, and so does a fainted lead. Face it and press A to talk to it ("Stay out" or "Come back"); the party menu's FOLLOW picks another one and PUT AWAY puts it in its ball. When the story's partner walks with you, it walks along behind them. A save made with it loads the same without it. If you have a mod with a follower of its own (like the PC port's Follow mod), that mod's follower is used instead, so there are never two.
- **Pokémon scenery (Settings › Pokemon scenery, with Pokemon around Orre):** Pokémon about the towns to make them feel alive, each one you can get in that town (it lives there, bites at its fishing spot, or one of those becomes it): Gateon Port's Wingull circling over the harbour and a Wailord that now and then comes up out of the sea and blows a spout; Lotad floating on Agate's lake by the dock with Pidgey over it; two Beautifly and two Dustox fluttering a loop over both of the HQ Lab's lawns (the upper lawn by the lab and the dome lawn), spread out along it; two Goldeen leaping in Phenac's round fountain, somewhere new round the pool each time, and a Masquerain over the canal; Murkrow on a Pyrite rooftop, a Fearow high over the town and Zubat at night; Pidgeot circling Realgam Tower. Only one in reach battles, never one in the air or on the water: the circling birds now and then land on a free town spot (walk up and press A, as the town's own), and Beautifly, Dustox and Masquerain stop by you when you come close. The splashes use the game's own water pictures.
- **A new look, XD MENUS (⚙ › COMPANION › Look):** the companion dressed like the game's own POKéMON INFO and party screens: dark red with fine stripes, gunmetal frames, black bars with yellow labels, your party in metal pills, gold for what's chosen. CLASSIC keeps the look as it was.
- **Route 1 (a test version, held back for the first update: in this build it is there only with the developer menu on, and Gateon Port's exit leads to the world map as in the game):** a walk between Gateon Port and Agate Village, from the sand by the sea into a meadow, with wild Pokémon in its tall grass (Wingull, Krabby, Marill, Horsea and Slowpoke by the shore; Electrike, Whismur, Nidoran ♂, Oddish, and Hoothoot at night in the meadow; their levels follow the story). Grassy banks rise on both sides, the sea has surf, shallows and ripples, and a ship's wheel lies on the sand. Its ground, banks and sea are XD: DS's own; the bushes, the wheel and the grass tufts come from your own disc when the game starts. Settings › Routes turns it on or off. Once you've been to Agate Village, walking out of Gateon Port takes you onto Route 1 instead of the world map (before that, Gateon's way out stays the world map's, for the story). Walking off its north end brings you to Agate Village, its south end to Gateon Port; the test kit can still take you there (ROOMS › ROUTE 1).
- **Pokémon walk about (a test version, off to begin with):** Settings › Pokemon walk about lets the Pokémon in the towns wander round their spots instead of standing still, with the walk animations the port's Safari Zone uses. They move on the game's own frames, easing into and out of each walk (the first test build had them walking in place, then jumping to where they were going). They never walk through walls or people and wait when you're in the way; press A next to one for a battle, as before. They now wander the town like its people do: strolls of a few legs with short stops, then a rest where they look about, roaming well away from where they first stood. They only walk where the ground stays level, so they no longer wade into Realgam Tower's fountains.

### Changed
- **Wailord swims like it does in the main series:** it used to rise with its whole body out of the water, sit still, and sink straight down with all of it still showing. Now it glides slowly forward the whole time, comes up nose first and settles with only its back out of the water, bobs gently while it blows its spout, then tips its nose down and dives forward, its tail going under last, with rings where its back disappears. How much shows is worked out from its own model. It and the other Pokémon in the water (the Lotad, the Goldeen) are now drawn together with the people of the town, so the town's own sea covers the part of them under the surface instead of them being drawn over the sea.
- **One name, Challenge mode:** the harder difficulty is Challenge mode everywhere: the companion's button (CHALLENGE instead of HARD), its messages and the README.
- **A tidier ABOUT page:** the hint about opening the status screen is gone from ABOUT (the screen still opens the same way).
- **A smaller download:** the APK is about half the size (about 25 MB instead of 51.5 MB). The game's list of drawing settings, which prepares the graphics so battles and new places don't freeze, took 27 MB stored as it is; it is now packed down to under 1 MB in the APK and unpacked once into the app's own storage the first time the app opens after installing or updating (a moment longer on that first start only). The game uses it exactly as before, and the space it takes on the device is the same as before. If it can't be unpacked (a full device), the game reads the packed copy instead. The report says which ("[pipeline list] unpacked …" or "unpacked copy is current").
- **Murkrow you can find in Pyrite Town:** the two Murkrow sat high on a rooftop and were hard to spot. They now circle low over the open square in the middle of the town and now and then land on a free town spot (walk up and press A for a battle, as the circling birds elsewhere).
- **The HQ Lab's bugs spread out:** the two Beautifly and two Dustox flew one loop round both lawns and bunched up as they passed each other. Each now flutters its own part of the lawns (the west and east ends of the upper lawn, the dome lawn and the path between), a little slower, so they are seen all over the lawns instead of together. They still stop by you when you come close.
- **Wailord comes up where you can see it, and no more giant Wingull:** Wailord used to rise at one place out at sea that Gateon's camera never shows; now each time it comes up in open sea in front of the camera, with open water all round it as far as its body reaches, so never by a quay or a pier where it showed through the port's floor (and it waits while the camera looks away from the open sea). Flying Pokémon were sized by the height of their model, which for a Wingull with its wings out is small, so it was doubled; sizes now go by a model's height or three quarters of its longest side, whichever is more, and the scenery Pokémon are sized the same way as the town's.
- **New town Pokémon to go with the scenery:** Pidgey in Agate Village, Wurmple outside the HQ Lab, Spearow in Pyrite Town and, at night, Zubat.
- **Town Pokémon keep walking after a battle:** the room is loaded again after any battle; their walking (and the scenery's) is now started again with it, in case the reload stopped it.
- **More places for town Pokémon:** the HQ Lab and Pyrite Town now have 12 spots each, Gateon Port and Phenac City 8, Agate Village and outside Realgam Tower 6 (31 before, 52 now), picked from each town's own ground and model: open ground under open sky, clear of doors, walls, water and the legendary homes, on ground you can walk to. Each visit still shows 2 or 3, so visits differ more. Three of Gateon's old spots turned out to be over the harbour, on the quay's invisible floor, and one by a sunken square; those and Agate's spot by a door are gone. When a town is entered, spots near where its people stand are left out for that visit. Spots right under where low fliers flutter (the HQ Lab's Beautifly and Dustox) are left out too, so a town Pokémon never stands beneath them.
- **Kaminko's grass on his lawns:** the tall grass by Kaminko's house stood on the paved paths. It is now on the four lawns round the fountain, one patch each, clear of the paths and the rocks (read from the room's own map model).
- **Reports after a crash:** if the app crashed last time, SAVE A REPORT (on the companion's status screen) now also includes the end of that run's log, where the crash and the calls that led to it are written.
- **Fishing splashes with the game's own water:** the float landing, each tug of a bite and the catch now splash with pictures from the game's own Water Gun hit (foam, flying drops and ripple rings spreading on the water), read from your disc the first time you fish (nothing from the game is in the app). While you wait, a ripple spreads from the float now and then. The old drawn ring stays only if the pictures can't be read.
- **Town Pokémon are sized by how big they really are:** the game's battle models come in very different sizes (a Minun as tall as a Tentacool), so each town Pokémon is now sized from its Pokédex height: about as tall next to Michael as it really is, the small ones a little bigger so you can see them (a Pichu or Pikachu comes up to his knee, a Tropius stands taller than him). Each one's size is written to the report so it can be tuned. The legendary homes keep their own sizes.
- **Town Pokémon spots checked against the towns' own models:** every spot was drawn from the game's map models, and the ones standing inside or under something the walls don't block were moved: three at the HQ Lab (one was inside the lab, one on its dome), Phenac's by the canal bridge, Pyrite's under the domed building (now on the open marked square), Realgam's on the fountain and the rim (now on the plaza), and two in Agate (one had almost no room, one stood under a cliff ledge). Regice no longer stands on the Cave Poké Spot's snack rock; it waits in front of it. At the HQ Lab, wandering Pokémon also keep out of the lab, its round wing, the dome and the pond, which have no walls of their own.
- **XD MENUS uses the game's own type and status pills:** with the XD MENUS look, every type label (party, moves, Pokédex, trades, battle, fishing) and the party's status label are the game's own pills, made from your disc with the other pieces the first time the app runs (nothing from the game is in the app). The coloured labels stay in the CLASSIC look and until the pills are made.
- **Fishing like the newer games:** Michael now holds the rod in both hands. The cast swings it up over his shoulder and flicks it forward while the float flies out to the water, and hooking one flings the rod up and back past his head. The line behaves like a real one: it runs from the reel along the rod, pays out behind the float as it flies, hangs with its own weight, and goes tight to yank the float out of the water when you hook one. The Poké Ball float is a little bigger, so you can see it from Gateon's high piers.
- **Unown you can read:** an Unown standing on the floor now turns to face the camera when it appears, so you see its letter instead of a thin black sliver (like D in Phenac's Pokémon Center). The ones hung on walls still face out from the wall.
- **The fishing float is the game's own Poké Ball:** the real ball model from your disc (the one inside the battle's ball effects) now floats on the water instead of a drawn picture. If it can't be read, the drawn one comes back.
- **The float sits on the water, and you cast facing water:** where the water lies in each fishing town (Gateon's sea, Agate's stream and terrace ponds, Phenac's canals and fountains, the HQ Lab shore, Citadark's sea) was read from the towns' own map models, so the float sits on the water instead of hanging against the pier wall, and ⚙ ▸ MINIGAMES ▸ Cast only facing water now works and is on to begin with, as in the main series.
- **More kinds of Pokémon in the towns:** a kind that is already standing in the room is much less likely to come again on the same visit, so Agate Village no longer shows three Lotad as often (a pair still happens).
- **Town Pokémon have shadows everywhere:** in rooms like Pyrite Town, where the hero had a shadow and the town's Pokémon had none, they now get one too.
- **Party cards that fit their names:** the party slots are cards with square corners instead of round pills, and the name now runs the slot's whole width under the picture, so long names like Aerodactyl no longer get cut off.
- **Upright text, as in the game:** the companion's titles and labels no longer lean. XD's own font has no slanted letters, so the phone was slanting them itself; they now stand straight like the game's own screens.
- **Emerald sprites at the Day Care:** ⚙ › MINIGAMES › Day Care pictures shows the two staying there with Emerald's animated sprites (from your Emerald ROM), as Orre Walker can; XD keeps the game's own pictures.
- **Model previews:** a Pokémon's idle animation is made from 40 pictures instead of up to 120, so ▶ PLAY gets it ready about three times sooner with much less lag in the game (the page blends between pictures, so it still moves smoothly; ones made before stay as they are). The still pose now breathes a little instead of standing frozen.
- **A hatchery at the Day Care:** eggs still come by Emerald's rules (a chance every 256 steps), and the Day Care now holds a new egg until you tap TAKE EGG, as the Day Care man does in Emerald. The hatchery keeps up to 6 eggs; each hatches after its own Emerald step count, twice as fast with a Flame Body or Magma Armor Pokémon in your party. HATCH hatches every ready one at once. What each egg takes from its parents (and whether it's shiny) is settled when it's made, so you can swap the parents while eggs wait. An egg already waiting in your save moves to the hatchery with its steps.
- **Pokémon summaries have one BACK:** the one in the top bar (and B); the second one on the page is gone.
- **Minigames have more room:** the row of minigame tabs at the top is gone; a ◀ BACK button in the top bar goes back to the MINIGAMES cards.
- **Fishing works like the main series:** cast (⚙ › MINIGAMES › Cast only facing water, on to begin with, makes CAST wait until you face the water), wait, and when "Oh! A bite!" shows, press A on your controller (or REEL) right away; too early reels in nothing. Magikarp needs one bite hooked, the others two in a row, a rare one three, like the Super Rod in Ruby and Sapphire. A hooked Pokémon starts a real wild battle in your game, on that spot's battle field, so you catch it with your own Poké Balls; caught ones are tagged "Fished in Orre". No more line-tension bar, and no daily limit (the battle is the limit). While your line is out, the controller's A goes to the fishing, not the game. Each bite also shows the game's own "!" over your character on the top screen, with its sound. Your character now fishes on the top screen too: he stands still holding a rod out over the water (a small 3D rod made by XD: DS from its own shapes, lit and shaded: cork grip, glossy yellow rod with line guides, a teal-and-silver spinning reel; the float is a Poké Ball; the parts behind his body are hidden), the line and float sway while you wait, the float dips under on a bite, and the rod pulls up when you hook one.
- **A calmer companion page:** it checks the game's files about 70 times a minute instead of 230 (every half second still in battles), for a little less battery and heat. Nothing on the page changes.
- **The companion's controller button does both, tap and hold:** tap it and the D-pad, A, B, L and R work the bottom screen until you tap it again; hold it and they work the bottom screen only while it's held. The HOLD / SWITCH choice in ⚙ › COMPANION › CONTROLLER is gone (pick the button there as before).
- **Brought up to the PC port's 0.9.0** (from 0.8.13). What it brings to the Thor:
  - Online rooms for up to 4 or 8 people, with their own rules and shareable setups; the online and team pages are drawn as the game's own windows.
  - Battles on one device: two players at one game with two controllers.
  - Auto save (an option, off by default): the game saves by itself at a quiet moment, on reaching a new place, after a catch or every few minutes.
  - Change looks (model sources and per-Pokémon picks) in the middle of a playthrough.
  - New key items with the Gen 5-7 Pokémon: the Reveal Glass and the Rotom Catalog.
  - The port's own screens look like the game's, with sharper text.
  - Mods say when they may be switched, and the optional mods (Pokémon Follow, Co-op: Player 2, Battle Tower, Safari Zone, More Player Models) are separate downloads.
  - Fixes: the stutter on the first start after an update, a freeze when paused while a battle loaded, more memory for big double battles with Gen 4-7 Pokémon, trapping moves with the Gen 5-7 pack, a battle-start freeze on Pokémon without a picture (Unown), Gen 4-7 abilities on Pokémon XG.
  - Built from the newest game source (decompilation of 2026-12-07).

### Fixed
- **The developer options' button sequence only works on the Settings screen:** Up Up Down Down Left Right Left Right showed the developer menu switch from any page.
- **Fast travel while fishing is safe:** travelling from the companion with the line out could leave the fishing pose holding on to the old room's model of your character. The pose now ends the moment the room changes.
- **Fishing goes on after a pause:** leaving the app, or a hold-up of a second or more, ended the fishing pose while the companion still showed the line out. A pause is now left out of its timing, so you pick up where you were.
- **The Day Care uses every PC box:** TAKE BACK, hatching and the Day Care's gifts looked only in the game's first 8 boxes, so with those full it said there was no room even with space in the extra boxes. They now look in all of them.
- **No stutter at the first cast:** the Poké Ball's and the splash's pictures are read from your disc when you enter a town with water, not in the middle of the first cast.
- **Lighter fishing:** the rod, its splash and its pose no longer ask for new memory every frame, and the log no longer gets a "facing water" line every 2 seconds all session (only when the answer changes).
- **No crash after battling an Unown or a legendary:** a battle loads the room again, and the Unown or legendary standing there went with the old room, but the game kept using it to hide it after a win or catch, or to put it back. It is now forgotten when the battle starts: a caught or beaten one stays gone, and one you ran from comes back.
- **Hatched Pokémon going to the PC get their own IVs:** with a full party, the baby was looked up as the PC's last Lv 5 of its kind, so an older one in a later box could take the egg's IVs (and, for a shiny egg, a new nature and gender). The baby is now found in the place it was put.
- **A beaten or caught flier stays gone:** a Wingull, Beautifly or other scenery Pokémon you beat or caught where it landed came back after the battle and hung still in the air for the rest of the visit. It now stays away until you come back.
- **The game keeps going if the bottom screen's page stops:** if Android takes back the companion page's memory, or the page crashes, the whole app used to close with it. The page now opens again by itself and the game goes on.
- **3D models are only drawn when you can see them:** a party or Pokédex model kept animating 60 times a second on every page once one had been shown. It now stops while its page is hidden, for less battery use and heat.
- **No crash after a fishing battle:** when you hooked a Pokémon, its battle started while your character still held the fishing pose; after the battle the town was loaded again, and the pose went on bending his arm through his old model, which was gone, so the game crashed. The pose now ends by itself as soon as the battle takes over, and the next cast starts a fresh one.
- **Less crackle when the sound breaks up:** when the game's sound came late (loading, a busy moment on the phone), it stopped dead and started again mid-wave, and each stop and start was a click. Now it fades out over 5 ms and back in, so a late moment is a short soft gap instead of a crackle. The same goes for the blocks left out when too much sound piles up after a hold-up (a Thor report: 67 in its first minutes): the sound fades out before the gap and back in after it, instead of jumping. A test on a PC with made-up hold-ups (up to 1.3 s, like the Thor's): 10 to 19 clicks before, none after. The report's sound line also counts these fades.
- **No extra silence after a menu or a loading pause:** a pause of more than a second (the save picker, a loading screen) was counted as the phone being too slow, so up to 0.3 s of silence was put in and the sound ran behind the picture for a while afterwards. The PC port's fix from its 0.9.12.
- **Sound effects that buzzed or ended at the wrong time:** a step in the game's sound engine that waits a number of milliseconds set its flag in the wrong place on the phone's processor, so it waited by the music's beat instead. The decompilation's fix of Dec 15 (the PC port's 0.9.12 "a sound effect that buzzed"), added to the game source XD: DS builds from.
- **The fishing float is the game's Poké Ball again, and Wailord splashes:** the two files the app reads from your disc for these (the Poké Ball's effect and Water Gun's splash) were asked for after the app had already put the disc image away at start-up, so they always came back as missing: the float was the drawn stand-in and the town scenery had no splashes (Wailord came up with no splash and no spout, the Lotad had no ripples, the Goldeen no splashes). They are now read the way the game reads its own files while it runs, so the real Poké Ball floats and the splashes use the game's own water pictures. Only if those pictures can't be read are the scenery's splashes drawn as plain drops and rings.
- **Nothing drawn over the picture is left out:** the game's short list of things drawn over the picture each frame had room for 8, and a ninth (the scenery's splashes after fishing, or the fishing rod) was dropped without a word. It has room for 16 now, and the report says so if anything is ever left out.
- **Steady shadows at 60:** at 60 frames a second, shadows no longer jitter under a moving character. The in-between pictures moved the models but left the shadow where the game's own picture had it; the shadow now moves with them, also while you walk (a shadow sliding along under someone walking was taken for a jump and left behind).
- **Shadows on Route 1:** you and your Pokémon now cast shadows on the route (they used to fall on the hidden floor of the house the route is built on).
- **Route 1's tall grass looks like tall grass:** the round tufts (which read as rows of bushes) are gone; each patch you can battle in is now thick blades of grass, dark at the foot and light at the tips, on a darker green bed with a clear edge. A few small clusters of white, yellow and pink flowers dot the meadow.
- **The Day Care card shows the Day Care:** its MINIGAMES card now shows the same desert yard as the Day Care itself (it was plain green), and both follow the time of day on your device: morning, day, evening and a starry night with the moon.
- **Orre Walker's ground looks better:** no more flat bands with scrolling stripes (they shimmered); the ground is smooth with a soft shadow under your pal. Your pal walks on Orre's sandy ground, under the place's picture.
- **Unown on walls sit on the wall:** the eight letters stuck up on a wall (H, W, C, Y, Q, N, L and J) could float a little way off it, where the room's floor map ended rather than where the wall is. Each now finds the real wall behind it when it appears and sits against it, facing out.
- **Route 1 no longer leaves the screen black:** arriving on it no longer sends you straight back to Gateon Port while it is still loading.
- **No crash after a battle in a town with walking Pokémon:** a battle reloads the room, and the town Pokémon's old models went with it; walking about kept moving those old ones and the game crashed. They now load again where they stood after any battle (the caught or beaten one stays gone).
- **Route 1 feels less like a canyon:** the walk is narrower, its banks are low, gentle and smooth (they rose in jagged slabs on the west side), the camera sits lower and nearer, and there's a sky at the horizon instead of black. The grass patches moved to fit.
- **Route 1 looks finished at the edges:** no more black around it, no thin dark cliff slabs, no dark patches on the meadow (the borrowed lawn's own shading), and no green bin on the beach.
- **Contests open again:** since the calmer companion page, the bottom screen could take up to a minute to notice that the game had opened the contest, so the game sat paused and looked frozen. The companion now asks for the contest's answer every second while one is opening or closing, and the game keeps its list of changed files up to date while the contest holds it.
- **Wailmer always comes with its Mystic Water:** if the game's item list isn't ready yet, the gift waits a moment instead of arriving without it.
- **Builds started by hand use the right game source** (the 0.9.0 one).
- **For testing:** the test kit's ROOMS tab has HERO ANIM, which plays one of your character's own animations for 3 seconds, and "Skeleton to report", which writes his skeleton into the report (for a fishing pose made in code). A report now keeps the start of the game's run too (what was made at start-up), and says which threads use the CPU, how even the picture really is (frames in pairs), when the item names are ready, and why Route 1 isn't there when it isn't.
- **Day Care Pokémon can't be lost with the save's extra data:** while a Pokémon stays at the Day Care, the save needs its extra data. If that data can't be written, or is missing or damaged when the save is loaded, the game now says so and refuses, instead of quietly losing the Pokémon.
- **Honest trade tags for XD: DS's own catches:** Pokémon caught in the wild grass, in the towns, as Unown, at the legendary homes, and the Johto starters that visit the Poké Spots are now tagged "XD: DS ONLY: Caught in XD: DS's own wild". Before, some of them (like the towns' Medicham) were judged as if the original XD had made them.
- **Legendary homes saved by species:** the caught legendaries are kept by species, not by their place in the data file's list, and the unlock chains, Duking's letters and the test kit find each legendary by species too. Editing or reordering the list can no longer mix them up. Older saves are read as before.

## v0.5.9
### New
- **Legality tags on the Gen 3 trade page:** every Pokémon on both sides shows LEGAL, XD: DS ONLY or CHECK, with the reason, on its row and its info sheet, and the confirm step says when an XD: DS ONLY or CHECK Pokémon is about to go to your GBA game (it never blocks a trade). XD: DS ONLY: what the companion made (Day Care babies, gifts, fish, revived fossils; marked with the save from now on), XD: DS's new Shadow Pokémon, and Pokémon met in Orre of a family the original XD never gives. CHECK: one of XD's own Shadow Pokémon that is shiny (they never are, without the No shiny lock setting); IVs and a personality that don't come from one run of the game's random numbers, the way every real XD, Colosseum and GBA Pokémon is made (XD/Colosseum's, and the GBA games' methods 1, 2 and 4; not for hatched, event, in-game trade or roaming Pokémon); a GBA Pokémon below the level it was met at; or a move its family can't learn (level-up, TM/HM and tutors, plus egg moves and Emerald's tutors with a GBA ROM picked). A guide, not a full checker.
- **Wailmer comes sooner:** the Wailmer gift now unlocks on your first visit to Gateon Port (it was after the Cipher Key Lair), at Lv 10: it has already taken a shine to you (high friendship), holds a Mystic Water and knows Body Slam, one of Wailmer's egg moves. A P★DA letter from a sender you haven't met yet ("???") tells you about it, and the sailor by Gateon's north docks mentions it after his own words until you have it. Receive it at the port from Rewards ▸ SPECIAL.
- **Unown, properly hidden:** each letter now waits in a spot picked from its room's own floor: tucked into corners, stuck up against walls, in dead-end nooks, and one (E) in a corner of a house in Agate Village. They face out into the room. The test kit's PLACE HERE still moves any of them.
- **Less heat:** the companion's model drawing loop now runs only while a 3D model is on screen (it ran 60 times a second all the time), and its game feeds pause while the screen is off.
- **A tidier side rail:** HOME, PARTY, PURIFY, MAP, REWARDS and MORE. MORE opens big tiles for DEX, MINIGAMES, TRADE and TIPS; its dot lights when something inside needs you, and B from one of them goes back to MORE.
- **"Emerald Added!":** choosing a GBA ROM now shows what it unlocked for that game: contests, its Poké Spot visitors (with their pictures), its Pokédex entries, the Walker's sprites and its Link reward fossil.
- **Orre Walker, where you are:** the world map's own photo of the place you're in pans slowly behind your pal as it walks. Places without a photo keep the green hills.
- **Contest moves come alive:** each appeal now plays the move's own effect from your Emerald ROM on Hoenn TV (Ember's flames fly at the judge, Thunderbolt's sparks and orb, Razor Leaf's leaves and the hit), with the Pokémon's cry. The contest also takes Emerald's pace: the Pokémon comes on, its move runs for as long as it does in Emerald, then the hearts. **FAST** on the contest screen keeps the old quick steps. If you picked your ROM before this build, choose it again in ⚙ DATA ▸ GBA ROM to add the effects.
- **MINIGAMES home:** MINIGAMES opens on four cards (FISHING, CONTESTS, ORRE WALKER, DAY CARE), each with a picture of what it is; ◀ ALL goes back to them.
- **Orre Walker:** pick a party Pokémon to walk with you. Your steps in the field are its steps: every 128 it grows a little closer to you (friendship), and every 500 it may find something (berries, Potions, Poké Balls, now and then a Nugget, PP Up or Rare Candy), up to 3 waiting. COLLECT puts them in your Bag the next time you stand still in the field. It walks on screen with Emerald's animated sprite when your Emerald ROM is in, or XD's own animated box icon: ⚙ COMPANION ▸ MINIGAMES ▸ Orre Walker pictures chooses.
- **Contests (Hoenn TV):** with your own Pokémon Emerald ROM picked in ⚙ DATA ▸ GBA ROM, CONTESTS opens: pick a Pokémon, a category (Cool, Beauty, Cute, Smart, Tough) and a rank (Normal, then Super, Hyper and Master as you win each). The game holds still and the contest plays on the top screen as a Hoenn TV broadcast (Emerald's own crowd, judge, curtain, sprites and ribbons, read from your ROM); you choose each appeal on the bottom screen. Five rounds: every move's appeal, jam and combos are Emerald's own contest data; moves of the contest's category excite the crowd. Win and the Pokémon gets that real ribbon, which trades back to Ruby, Sapphire or Emerald with it (save the game to keep it). Eggs and Shadow Pokémon can't enter; off on Pokémon XG. Without an Emerald ROM, CONTESTS stays locked and says so.
- **Contest music:** XD's own tracks play on Hoenn TV: Battle Bingo's themes for the intro and the rounds, and a result jingle for your place (1st to 4th). The game reads them from your disc the first time you stand still in the field after updating; the game's own sound waits while a contest is on.
- **Contests stay closed when stopped** (build 24): stopping a contest before its results (buttons held 3 seconds, or STOP) left the round's next steps running on the companion, so Hoenn TV came back 2–3 seconds later and could not be closed again. A stopped contest's steps are now dropped, and the TV is taken away whenever the game has no contest running. If the companion page reloads mid-contest (or while ENTER still waits for you to stand still), the game is let go instead of freezing with nobody running the contest.
- **Wild Pokémon in grass (⚙ ENHANCED, build 24):** patches of tall grass in Relic Forest, the Relic Stone clearing, at the foot of Mt. Battle and by Kaminko's house, and dry amber grass at the Outskirt Stand. Walking in them can start a battle with a wild Pokémon of that place (Volbeat, Illumise and Yanma in the forest; Graveler, Torkoal, Medicham and Onix at Mt. Battle; Spoink, Ditto and a rare Castform by Kaminko's; Zigzagoon, Spinda and Cacnea at the Outskirt Stand), with the same menu as the Unown battles (Items, RUN). The grass is made at start-up from your own disc (the HQ Lab lawn's grass and Relic Forest's tall plants); nothing of the game is in the app. Their levels follow the story: a few levels below the strongest Pokémon of the story's next boss (after the end, the final boss's), lowest at the Outskirt Stand and highest at Mt. Battle, so a place met early is easy then and still worth a visit later. The places, patches, Pokémon, levels and the chance per step are in `orre_ds.json` (`wild_grass`). A room a mod already changes keeps the mod's, without grass.
- **Your Emerald ROM, read once more:** picking it now also writes the minigames' pictures and contest data into the companion folder (gbaart/, contestdata.js). If you picked it before this version, pick it again to open CONTESTS. Nothing from the ROM is in the app.
- **MINIGAMES tab:** the Day Care rail button is now MINIGAMES, with FISHING and DAY CARE inside (the Day Care works as before). **Fishing:** at Gateon Port, Agate Village, Phenac City, the Pokémon HQ Lab and Citadark Isle, cast, wait for a bite, tap REEL, then hold REEL to pull and ease off before the line snaps. Each spot has six Pokémon, one of them rare, and a log of what you've found. Keep up to 5 a day: a kept one joins your party (or your PC when the party is full) the next time you stand still in the field. Off on Pokémon XG.
- **Fast travel:** look at a place on MAP (or tap it on Home's world map) and press ✈ FAST TRAVEL to go straight to its main entrance, the way the world map takes you. Only places the in-game world map has unlocked, only while you stand in the field, and not during the story's Citadark Isle part. Open the world map in the game once so the companion knows its places.
- **PURIFY NOW:** when a Shadow Pokémon in your party has a fully open heart, the Purify page shows it with a PURIFY NOW button: the Relic Stone's own purification plays where you stand.
- **POKé SPOTS on MAP:** who is at the Rock, Oasis and Cave spots, their levels, snacks left, how many steps until they leave, when the next visitor may come, and when the last one arrived. The game counts steps, not time.
- **Shiny settings (⚙ ENHANCED):** No shiny lock (Shadow Pokémon, gifts and Poké Spot visitors can be shiny) and Shiny odds 1 in 512. They add to the playthrough's own shiny options.
- **Trading opens at Gateon Port:** the Gen 3 trade opens after your first visit to Gateon Port.
- **18 new Shadow Pokémon** in the story's boss fights (both modes), from Shadow Corphish at the Cipher Lab to Greevil's Shadow Metagross, 101 in all; Naps and Eagun get a normal Slakoth and Plusle. Bosses with a full team swap a member for theirs, and a boss who already has that Pokémon (Zook's Seviper, Ardos's Kingdra, Eldes's Flygon) has his own one turned Shadow instead of a second copy.
- **The game's own art on the companion:** the rail takes the P★DA's colours and panel bars; Purify sits on the menus' blue Poké Ball background and shows the Pokémon of a set that has no Shadow Pokémon; on MAP's ALL PLACES, tapping a place opens a card with the world map's own photo of it, OPEN and FAST TRAVEL. All read from your disc on the device (art/), nothing of the game in the app.
- **Greevil:** his three legendary birds now join Shadow Lugia; his own team gets Shadow Metagross, Heracross and Mantine in their places.
- **Challenge mode (⚙ ENHANCED):** chosen on a new save before its first battle. Trainers +2 levels rising to +5 and Shadow Pokémon +1 to +3; never more than 5 above the team's own best, and a normal Pokémon at most 2 above its team's best Shadow Pokémon, smarter battle choices, held items for the bosses' aces. Can be turned back to Original, never back to Challenge mode.
- **Poké Spots:** the GBA guests that are Shadow Pokémon now (Slakoth, Anorith, Skarmory, Whismur, Absol, Feebas, Corphish, Chinchou, Beldum, Nidoran♂, Aerodactyl, Horsea, Porygon, Lileep, Seviper) leave the spots; Relicanth comes only with Wailord and Unown only around Orre; Jigglypuff moves to FireRed's Rock.
- **Pokémon around Orre (⚙ ENHANCED):** wild Pokémon stand in the towns, 2 or 3 each visit at spots picked from the room maps (away from walls, doors, people, the legendary homes and the Unown): Pichu, Minun and Abra outside the HQ Lab; Wingull and Tentacool at Gateon Port; Pikachu and Lotad in Agate Village; Murkrow, Kecleon and Sneasel in Pyrite Town; Corsola and Barboach in Phenac City; Girafarig, Stantler, Smeargle and a rare Tropius outside Realgam Tower. Walk up and press A: its cry, then a battle with Items and RUN. A caught one is gone for the day; one beaten or run from is back the next time you come in. Levels follow the story like the grass. After the story, the starters turn up as rare ones: Squirtle (Gateon), Bulbasaur (Agate) and Mudkip (Phenac) standing in town, Torchic (Outskirt Stand), Treecko (Relic Forest) and Charmander (Mt. Battle) in the grass. The towns, spots and Pokémon are in `orre_ds.json` (`overworld`). They stand still for now (XD's battle models have no walk).
- **Complete Pokédex (⚙ ENHANCED):** every Pokémon of the GBA games but the 11 that evolve by trading can be found with one GBA game in the slot, any of the five (Emerald alone used to give 295 of the 375). More wild Pokémon: Oddish, Sunkern, Wurmple and a rare Nincada in Relic Forest; Machop and Koffing at Mt. Battle's foot; Nidoran♀, Dunsparce and Plusle at the Outskirt Stand; a rare Delibird by Kaminko's house; Snubbull and Miltank in Agate Village; Jigglypuff, Clefairy and Azurill in Phenac City; Aipom, Chimecho and (at night) Gastly in Pyrite Town; Wobbuffet, Smoochum and Wynaut outside Realgam Tower; Slowpoke (Agate), Qwilfish (Gateon) and Remoraid (HQ Lab) on the line.
- **Kaminko's Fossil Reviver:** XD has no fossils, so XD: DS keeps its own five, one for linking each GBA game: new TRADE achievements for a trade with each game while it's in the GBA slot give the Helix Fossil (FireRed), Dome Fossil (LeafGreen), Root Fossil (Ruby), Claw Fossil (Sapphire) and Old Amber (Emerald). Talk to Kaminko at his manor with one and, after his own words, he offers to revive it, in the game's own message window and YES/NO box: Omanyte, Kabuto, Lileep, Anorith or Aerodactyl at Lv 20 (to your PC if your party is full). With Complete Pokédex on, after the story Kaminko sends a P★DA letter and hands over every fossil you never had. Fossil Pokémon are no longer met in the wild or as FireRed visitors at the Poké Spots.
- **MAP: a picture for each place:** the place you're in (or looking at) shows the world map's own photo of it, from your disc, as a banner behind its name.
- **DEX ▸ WHERE knows XD: DS's places:** wild grass, overworld Pokémon, fishing (with the levels for where you are in the story), the legendaries (where, and what brings them), Mystery Gifts and achievement rewards (what earns them), the Day Care's eggs (on the first of a family) and what it evolves from.
- **Contests: cries and a clean loop:** each Pokémon's own cry plays as it comes out to appeal (the game's sound comes up for the cry alone; its music stays paused for the contest), and the rounds' music goes round from the game's own loop point instead of cutting back to the very start (the music is read again from your disc once, the first time you stand still in the field after updating).
- **Orre Walker walks forward:** the land behind your pal went by the wrong way for the way it faces; it now goes by to the right, so it walks the way it looks.
- **Text:** American spelling throughout (practice, colors, canceled), like the game's own text.
- **WHAT'S NEW is this build's:** it lists only what changed since the last build (not the whole version), and it fits the screen again: it scrolls inside its box, with OK at the bottom and ✕ at the top (it had grown past the screen, with no way out).
- **The title music no longer goes on after a save loads:** XD: DS's Pokémon in the room you load into (the Unown, a legendary, the Pokémon around Orre) now appear 6 seconds in, so the room's own music is read from the disc first.
- **Battle music for XD: DS's battles:** wild Pokémon (grass, the towns) and the Unown battle to the game's usual trainer battle theme instead of the Poké Spots' theme, and the legendaries to the admins' and bosses' theme.
- **Fishing follows the story too:** like the wild grass, a fish's level is a few below the strongest Pokémon of the story's next boss (after the end, the final boss's): Magikarp lowest, the common fish a little higher, each spot's rare one higher still, and Citadark Isle's close to the boss. FISH LOG shows the levels for where you are in the story.
- **Legendaries balanced for when you meet them:** the Regis (after the Cipher Key Lair, before Citadark Isle) are Lv 48, next to Citadark's own Shadow Pokémon. Every other legendary comes only after the story, a little above Greevil's team: Latias and Latios 58, Entei, Raikou and Suicune 60, Groudon, Kyogre and Ho-Oh 62, Rayquaza 66, Mewtwo and Deoxys 70. Jirachi's Mystery Gift (Mt. Battle's 100 in one run) now also waits for the end of the story.
- **Hidden:** the randomizer and More Shadow Pokémon (new game setup), which would change the same teams.
- **XD: DS's own content in one editable file:** the new team members, Greevil's birds, the legendary snag rates, the legendary homes and the Day Care's breeding data now come from `games/xd/data/orre_ds.json` instead of the code (same values as before). Change it without a new build from the companion's ⚙ DATA ▸ XD: DS DATA: SAVE A COPY, edit it, then CHOOSE FILE (like the GBA ROM) and restart the game. The page says whether your file is in use and what it left out; BUILT-IN goes back to the built-in values.
- **Easier legendary snags:** Shadow Articuno, Zapdos and Moltres now have a catch rate of 45 and Shadow Lugia 30 (the game's own is 25 for the birds and 3 for Lugia); Greevil's new Shadow Metagross gets 45 too: still the hardest catches, no longer a long run of failed throws.
- **Straight into the game:** the launcher no longer shows at start once everything is set up; the game starts by itself. Touch the screen or hold a button while the app opens to stay in the launcher, or turn on ⚙ DATA ▸ Open the launcher next start. First-time setup, a disc problem or an update still open the launcher.
- **Legendaries stopped after their cry** (build 14): looking up their battle field ran on the battle's own small thread and never came back, so the legendary cried, then stopped being solid and answering A. The lookup now runs when the legendary appears, and a field thread that never finishes is given up after 20 seconds.
- **Items back in Unown and legendary battles (really, this time):** build 20 still showed FIGHT, GIVE IN, POKéMON: the game picks that forfeit menu from a setting our RUN answer had flipped. These battles now get the menu with Items, and its fourth button says RUN and runs away.
- **Legendary cries:** walk up to a legendary and press A: it cries first, then the battle starts.
- **Legendaries fight on their own ground:** each legendary's battle uses the battle field of a story battle in its place (Groudon at Kaminko's, Ho-Oh in Agate, Raikou at Outskirt Stand and so on); Regice and Suicune now use the Cave and Oasis Poké Spot fields instead of the Rock's. Test kit: Export battle fields lists them all.
- **Tips bar and Tips page:** the Home tip bar lines up with the boxes above it, and badges sit centred on their text.
- **Battle page:** the FIGHT, POKéMON, BAG, SNAG and RUN bars go the whole width of their buttons, with the titles in the middle (on the Thor they stopped just after the word).
- **Lists keep their place:** a scrolled list (Dex, Rewards, settings and the rest) no longer jumps back to the top when the game updates the page.
- **Speed and heat:** the report's [perf] lines now show the game's real work per picture and the busiest threads, to find what heats the phone. Test kit DATA has a speed boost (off by default: it trades heat for fewer late pictures) and Android's steady clocks on or off, to compare.
- **Overworld test (test kit ADD):** up to three Pokémon in a room at once, stepping through their animations, with the game's memory logged before and after each, for the overworld Pokémon plan.
- **Test kit in tabs** (STORY, ADD, LEGENDARIES, UNOWN, ROOMS, DATA), with a Shadow option for the Pokémon adder (any Pokémon XD has as a Shadow Pokémon, into the party at the chosen level), an item adder (any item, ×1 to ×99, into the Bag), one button that unlocks every achievement and then resets them all (tap twice) on this device, and RAISE / LOWER / CLOSER / FARTHER / TURN for the last Unown placed (so Unown can hang on walls) and for the legendary placed in front of you.
- **Test kit:** Export boss teams writes every boss battle's teams to the log, for the coming Challenge mode.
- **Controller button for the bottom screen:** ⚙ ▸ COMPANION ▸ CONTROLLER picks SELECT, L3 or R3, held or as a SWITCH (one press moves the D-pad, A, B, L and R to the bottom screen, the next gives them back; a badge shows while they're there). L3 and R3 aren't used by the game.
- **Developer options hidden:** the developer menu switch and the test kit no longer show in the settings.
- **Reports measure more** (for comparing builds and Thor models): once a minute, the frame pacing (frames shown, the slowest 1% as a "1% low", frames over 20, 33 and 100 ms), the battery (level, temperature, current), Android's thermal status and headroom, the app's memory as Android counts it, the device and its memory size, and what the companion page costs (feed reloads, running animations, long tasks, script memory).
- **Bottom screen works less:** the game now tells the companion which of its files changed (feeds.js), so the page reloads only those, at once, instead of every file every 1 to 3 seconds. Unchanged ones are still refreshed every 15 s as a safety net. In a test, reloads went from about 640 a minute to about 40, plus the small feeds.js check.
### Fixed
- **REWARDS rows overlapped:** a row with a reward (and the Johto starter pick on Hero of Orre) ran over the row below instead of growing to fit. Rows now grow with what they hold.
- **MINIGAMES cards drew no pictures on the Thor:** the cards are no longer buttons (the Thor's WebView drew nothing inside a rounded, clipped button), and the picture keeps its own layer.
- **Mew and Deoxys had no event flag:** the real ones carry it (fateful encounter), and without it Emerald's Mew and Deoxys don't obey and the Gen 3 trade wouldn't send them. The Mystery Gift Mew, a caught Deoxys and ones already on a save now get it.
- **The Wailmer gift card** now says it holds a Mystic Water and knows Body Slam.
- **A small stutter each second:** the Gen 3 trade page's list (about 900 Pokémon from both games) was made again every second on the game's own thread. Each Pokémon is now made again only when it changes, and the GBA game's side only when its save changes.
- **Freezes at battle starts, new rooms and the world map:** the APK never carried the game's shader list, so each new shader was made the moment it was first drawn and the game stopped until it was ready (up to a second). The list is in the APK now: the first start after installing shows "Getting the graphics ready" once (B skips it), and those freezes go away.
- **The CONTESTS card** shows Emerald's own stage (the crowd, the railing, the judge and the floor) from your ROM, as Hoenn TV does, instead of the drawn one.
- **The Wailmer gift could be received again** after loading a save: its "received" mark was dropped on load.
- **MINIGAMES cards showed no pictures on the Thor:** the previews (Gateon's photo, the contest stage, the Walker's hills, the Day Care yard) came out empty. They now stand still, which the Thor's page draws.
- **Symbols on the companion:** ★ ▶ ◀ ⚙ ✓ ♥ ✉ ⇄ and the other symbols the game's own font has no letter for now come from one small font built into the page (DejaVu Sans Bold), so they show the same on every device instead of going missing or mixing styles.
- **Overworld Pokémon stay reachable:** their spots in the HQ Lab, Gateon Port, Agate Village, Pyrite Town, Phenac City and outside Realgam Tower are picked again from each town's own floor. They no longer stand past a warp, on the road out, or behind a fence, and they keep clear of doors, people and the Unown. They still change spots each time you come back.
- CONTINUE with the New Game setup screen off no longer applied the save's setup a second time a few seconds into the game.
- **RUN sent you home:** running from a wild, Unown or legendary battle healed your party and warped you to where you last started the game (the HQ Lab, say), as if you had lost. Running now leaves you where you stood; losing still sends you back.
- **No more wild battles after the first one ended badly:** a battle lends the Rock Poké Spot's setup the place's own field. When the battle ended with a warp (running away did, see above), the setup kept that field, the game no longer found it, and no wild grass, Unown or legendary battle could start until the game restarted. The setup is now found once and kept, and its field is put back even when a battle ends with a warp.
- **The game closed while the companion made a Pokémon picture** (during the intro, opening a summary, or just after loading a save): the game's main drawing list is twice as large (320 KB more memory), pictures wait until a save is playing, and they leave room for the busiest of the game's last frames.
- **Rewards: the Johto starter buttons covered the "Hero of Orre" text**: the choice now sits on its own row.
- **Rewards claimed one after another got lost:** a second CLAIM tapped while the first was waiting replaced it, so only the last one came. Claims now queue and arrive one by one.
- **Some achievement rewards never arrived** (Collector, Big Collection, Pokémon Professor and the other Pokédex ones): their requests were turned away before reaching the game. The companion also says so now if the game hasn't answered a claim after 20 seconds.
- **Exported reports arrived empty or cut off** (0 bytes or 8 KB): the launcher now hands a .zip over only once it is completely written.

## v0.5.8
### New
- **A new look for the companion:** brushed-metal panels on a hex background, and a rail down the left side with every page (Home, Party, Dex, Purify, Day Care, Map, Trade, Rewards, Tips). The settings gear is on every page.
- **Room map:** Home shows your party and a map of the room you're in, with you on it and the way you're facing; the Map page shows it zoomed in above the area's Shadow Pokémon and items. Each room's map is drawn from the game's own collision data the first time you stand in it (a moment), then kept. + / − zoom, ⤢ shows the whole room.
- **Legendaries around Orre:** the 14 rumor legendaries stand in their own places (picked with the test kit): Regirock (Rock Poké Spot), Regice (Cave Poké Spot), Registeel (Cipher Key Lair), Latias then Latios (Phenac City), Groudon (by Kaminko's house), Kyogre (Gateon Port), Rayquaza (Realgam Tower), Ho-Oh (Agate Village), Entei (Pyrite Town), Raikou (Outskirt Stand), Suicune (Oasis Poké Spot), Mewtwo (Cipher Lab), Deoxys (Citadark Isle). Walk up, press A.
- **Unlock chains, without a GBA game:** the Regis after the Cipher Key Lair with a Wailord and a Relicanth of your own in your party; Latias and Latios after the story once the Regis are caught; Groudon after Latias, Kyogre after Latios, Rayquaza after both; Ho-Oh after the story with the three birds purified; the beasts after Ho-Oh; Mewtwo after the beasts and a purified Lugia; Deoxys after all the others. Only a catch in the legendary's own battle counts, so trading one in skips nothing.
- **Wailmer gift:** after the Cipher Key Lair, receive it at Gateon Port (Rewards ▸ SPECIAL). **Relicanth** then comes to the Oasis Poké Spot's snacks every time, until you catch one of your own.
- **Duking's rumors as real P★DA mail** in the game, one letter per legendary when it unlocks (and still on the companion's ✉). New letters for the ten new legendaries; the older four now point to their new places.
- **Day Care:** leave two Pokémon from the companion (they wait in a hidden box kept with your save). Walk around and, if they get along, an egg comes; it hatches after its species' steps, with HATCH. GBA rules: egg groups, genders, Ditto; no legendaries, babies or Shadow Pokémon. TAKE BACK returns them to your party (or PC).
- **Day Care extras:** a baby gets three of its six IVs from its parents (each from one of them, at random), and one in 512 is shiny. Nidoran♀'s eggs are Nidoran♂ half the time, Illumise's are Volbeat half the time (as in the GBA games).
- **Pokémon rewards:** some achievements now give a Pokémon instead of an item. Dockside Treasure (new: open every item box in Gateon Port) gives Krabby Lv 10, Treasure Hunter gives Goldeen Lv 10, Orre Traveler gives Shuckle Lv 20, Champion of Orre gives a shiny Dratini Lv 30, and Battle Hardened (new: win 200 different trainer battles) gives a shiny Larvitar Lv 30.
- **A Legend Stirs (new):** your first letter from Duking about a legendary gives the Master Ball (it was Hero of Orre's reward).
- **Day Care fix:** every button in SEND FROM YOUR PARTY sent the last Pokémon (its picture's placeholder letter covered the other buttons).
- **Party:** tapping a Pokémon on Home opens its summary straight away (it showed the one picked before for a moment), and the summary no longer redraws every second when nothing changed.
- **Tips:** the ITEMS tag sits on its own line again (it floated over the next tip).
- **Strategy Memo:** the filter buttons stay on one line with a GBA ROM loaded (EMERALD and TYPE wrapped onto two lines).
- **Day Care:** the Pokémon there and on the send list use the animated icons, as in the Strategy Memo.
- **Day Care look:** an Orre ranch at dusk (mesas, fence, cacti) with the two Pokémon on a sand ring and the egg in its middle.
- **Rewards:** one page again: the category tabs, with ★ SPECIAL last. SPECIAL scrolls through MYSTERY GIFTS (new cards, with the animated icon) and POST GAME (the legendaries, no spoiler line).
- **Home map:** the Orre world map, zoomed in on where you are (+, − and ◎ to zoom; pinch and drag too). Tap a place to open it on MAP. Room maps are on hold.
- **Pokémon summary:** the side bar hides while a summary is open, and a ◀ BACK button closes it.
- **Legend Chaser:** now catch all 14 legendaries at their homes (was the four rumors).
- **Hero of Orre:** pick one of Chikorita, Cyndaquil or Totodile (Lv 30). The two you don't pick head to the Poké Spots (Chikorita the Oasis, Cyndaquil the Rock, Totodile the Cave), with or without a GBA game in the slot, until you catch them. The claim message and the Tips page say where they went.
- **Poké Spot visitors:** no visitor from a family XD already has as a Shadow Pokémon (Slugma, Magby, Taillow, Electrike, Ponyta, Bagon, Shuppet, Cubone, Ekans, Tyrogue, Doduo, Bellsprout, Staryu are gone). New: Meditite (Ruby, Rock), Volbeat (Ruby, Cave), Nidoran♂ (FireRed, Rock), Magikarp (LeafGreen, Oasis). The rare Dratini visitor is gone (it's a gift now).
- **Purify page:** all nine sets at a glance (gold when ready); tap one for its ring.
- **Rewards:** opens on Achievements and what each gives; a SPECIAL tab holds the Mystery Gifts and the legendaries (??? until caught).
- **Settings ▸ ENHANCED:** switches for the legendaries, Duking's P★DA mail, the Day Care and the GBA visitors.
- **GBA visitors:** FireRed's Cave adds Ditto and a rare Porygon; LeafGreen adds Nidoran♀ at the Rock and a rare Dratini at the Oasis.
- **Test kit:** an unlock button for each legendary and a "Go" button to each home.

### Fixed
- **Crash opening a Pokémon's summary:** if the companion was making a Pokémon picture at that moment, the game's drawing list ran out of room and the game closed. Pictures now wait until there is room.
- **Test kit: unlocking a legendary** now also sends Duking's letter to the P★DA, as the real unlock does.
- **Test kit: forcing a rumor** did nothing while another rumor was live in the save; a forced one now wins.

## v0.5.7.5
### Changed
- **Brought up to the PC port's 0.8.13** (from 0.8.8). What it brings to the Thor:
  - Saves: restoring a save backup is all or nothing.
  - Steadier speed: the phone is asked for sustained performance and a refresh rate that matches the game.
  - Android sound and texture-pack fixes, and letters on Mali phones.
  - The game: Gen 4 heal crash fix, critical snags, the Ability Patch from the bag, gender evolutions (shown in the Pokédex), Mt. Battle desk items in every language, Gen 5-7 TMs, Kyogre / Zygarde / Golett looks, Ho-Oh and Articuno height, Gen 4 shiny models.
  - GBA saves: a damaged newest save slot falls back to the older one and says so (the PC port's own version of this now).
  - Built from the newest game source (decompilation of 2026-12-02).
- **Releases** are named "ORRE - DS v<version>".

## v0.5.7.4
### New
- **Test kit: PLACE HERE** under UNOWN AROUND ORRE: walk to a hiding spot, face it, tap a letter, and that Unown stands five steps in front of you (any room). Places are kept between runs and sent with SAVE A REPORT, to become the real spots. "Undo all places" puts them back.
- **Test kit: ROOMS:** one warp button for every mapped room (33, from the Outskirt Stand to Citadark).
- **Test kit: PLACE A LEGENDARY HERE:** face a spot and tap a legendary; it appears in front of you at the chosen size (×0.5 to ×3), with no battle, so you can judge the fit. "Take it away" removes it. The last place of each is sent with SAVE A REPORT.
- **Placed Unown appear right away** instead of after leaving the room.

### Fixed
- **A beaten Unown or legendary** came straight back after the battle (the battle reloads the room). It now stays away until you've been somewhere else.
- **Move descriptions (and other game text) on the companion:** after the first line they turned into strings of Chinese-looking characters. The game's line breaks are now read the way the game reads them.
- **Running from an Unown or legendary:** the game's menu showed RUN but still did CALL; RUN now gets you away.
- **Legendaries at the Poké Spots:** the spot's Unown (X at the Rock, Q at the Oasis) showed up instead of the legendary. The rumor is read every few seconds and the Unown appeared first; now the Unown makes way as soon as the legendary's rumor is live.
- **Test kit:** a forced rumor shows its legendary even if this save has already caught one.

## v0.5.7.3
### Changed
- **Party:** the six-card view is gone; the Party page opens straight on a Pokémon's summary, with the six along the top.

### New
- **Rumor legendaries stand at their Poké Spot:** when a rumor is live, Groudon, Kyogre, Rayquaza or Ho-Oh is standing at its spot. Walk up and press A; no snacks needed (snacks still bring the usual visitors). Caught: gone for good. Beaten: back the next time you come. Ran: it stays.
- **Duking's rumor mails and tips:** new text throughout. The mail's facts say to walk up to it.
- **Battle page:** each Pokémon gets its face picture (as on the top screen), types and status; your six as Poké Balls; RUN or CALL across the bottom. The COMPANION button is gone.
- **⚔ BATTLE button** in the header on every other page while a battle is on, back to the battle page.
- **Unown faces:** each Unown shows its own letter's face (the "U" placeholder is gone); the Pokédex and other lists show A's.
- **Test kit:** under RUMORS, Go to Rock / Oasis / Cave and legendary SIZE buttons. MAP UNOWN ROOMS also maps the rest of Agate Village and Realgam Tower (places planned for the legendaries).

### Fixed
- **Unown around Orre:** a caught or beaten Unown now goes away after the battle (it stayed, and could be battled again). A beaten one is back the next time you enter its room; a caught one is gone for good. If you run, it stays.
- **Unown around Orre:** it's solid again at the smaller size (at ×1.5 you could walk into it).
- **Unown around Orre:** you can run from an Unown battle (it used the Poké Spot battle setup, which has CALL instead of RUN).
- **Bottom screen battle buttons:** the fourth button now says what the game's menu says, RUN or CALL (it showed RUN in battles where the game had CALL).
- **Unown around Orre:** the A Unown came out as a random letter (its letter's value was 0, which the battle treats as "pick one yourself"). Every letter now comes out right, and the rest of the Unown (nature, gender) varies like a real wild one.

## v0.5.7.2
### Changed
- **Unown around Orre:** the Unown are much smaller (×1.5 instead of ×4); how close you can stand and press A follows the size.

### New
- **Test kit:** MAP UNOWN ROOMS now also records walls, buildings and objects (0.5.7.1 only had the ground), so press it again on this version. The S.S. Libra goes before Mt. Battle.
- **Test kit:** SIZE buttons (×1 to ×4) under UNOWN AROUND ORRE change the Unown in front of you at once; back to ×1.5 when the game closes.

## v0.5.7.1
### New
- **Test kit: MAP UNOWN ROOMS** warps to each room an Unown stands in and records where you can walk, for moving the Unown to quieter spots against walls. SAVE A REPORT afterwards includes the maps. The earlier Unown buttons stay.

### Fixed
- **The game didn't start on 0.5.7:** Unown around Orre looked for its room before the game had loaded any, right at startup. It now waits until you're in the game.
- **Unown around Orre:** leaving a room while its Unown was still appearing could stop Unown from appearing anywhere until a restart.
- **Bottom screen:** it now hides when the app goes to the background or the device sleeps, and comes back on the same page when you return.

## v0.5.7
### New
- **Unown around Orre** (SETTINGS, on in Enhanced; first test): 26 Unown stand in places around Orre, one letter each, from Outskirt Stand to Citadark Isle. Walk up and press A for a wild battle with that letter (levels follow the story, 12 to 55); catch it and it's gone from that save. They're solid: you can't walk through them.
- **Unown Report:** an Unown's summary gets a LETTERS tab: the letters you've found, this Unown's letter, the ones somewhere in the area you're in, and a hint for any letter you tap. ! and ? come once you have all 26.
- **Test kit:** UNOWN AROUND ORRE warps to each Unown's room and shows which letters are caught; ALL BACK puts them back for testing.

## v0.5.6
### Changed
- **Test kit: ROOM SURVEY** remembers the rooms it noted: after a stop, restart the game and start it again, and it goes on where it stopped, leaving out the place where warps stopped working. The S.S. Libra is left out too. FORGET EARLIER RUNS starts over.

## v0.5.5
### Changed
- **Test kit: ROOM SURVEY** leaves out Mt. Battle (the game stopped taking warps there) and stops when warps stop working, instead of skipping every room after.

## v0.5.4
### Changed
- **Test kit: ROOM SURVEY** visits only the rooms you walk in (story-scene rooms left out), skips a room after 6 seconds, shows which room it waits for, and stops with a note when a story scene takes over (run it on a post-game save).

## v0.5.3
### New
- **Test kit: ROOM SURVEY** (developer menu on only): warps through the rooms of the planned overworld Unown areas and notes their entrances, for picking the Unown's spots. The notes go into SAVE A REPORT.

## v0.5.2
### New
- **Cries on the summary** (SETTINGS ▸ Audio, on in Enhanced): a Pokémon's cry when its summary opens and when you switch to another with left/right. The original game plays none there; Original keeps it that way.
- **Smooth box icons** (SETTINGS, right under the cries; on in Enhanced): the companion's box icons play their three frames 1-2-3-2, so they rock back and forth instead of jumping back to the first frame.

- **Test kit:** a FIELD POKéMON TEST that puts a Pokémon's 3D model in the room in front of you (Unown letters, or any Pokémon), for research on Pokémon standing in the field.
- **Mystery Gift Celebi** now asks for every story Shadow Pokémon purified, the same count as the game's own ending; More Shadow Pokémon's Mt. Battle extras have achievements of their own.

### Fixed
- **Box icons flashing:** when the Strategy Memo or the party redrew, the face pictures flashed in for a moment before the icons came back.
- **A crash when picking from a list on the companion** (the Strategy Memo's TYPE filter, and the test kit's Pokémon and level): Android can't open its pop-up lists on the second screen and closed the game. They are lists in the page now.

## v0.5.1
### New
- **Developer menu switch** in ⚙ DATA: turns on the test kit and the game's developer tools from the companion (Android has no launcher). Takes effect the next time you start the game; runs that use it are marked as cheats.

## v0.5.0

### New
- **GBA game in the slot:** Ruby, Sapphire, Emerald, FireRed or LeafGreen can be "in the slot" now: the ROM you picked in ⚙ DATA sends visitors to the Poké Spots.
  - 96 Pokémon in all, none of them ones Pokémon XD gives you, Johto Pokémon like Murkrow, Heracross, Smeargle, Miltank and Unown among them.
  - Two guests a day at each spot. Rare ones (the starters, the fossils and a few more) come about one day in four.
  - Only the game in the slot counts, like a real cartridge.
- **Mystery Gifts:** three big achievements each give a Pokémon (Lv 10, one per save), into your party or your PC.
  - **Jirachi:** win all 100 Mt. Battle battles in one run.
  - **Mew:** catch every Pokémon that Pokémon XD gives.
  - **Celebi:** purify every Shadow Pokémon.
- **Rumors:** with the right game in the slot, Duking sends a P★DA mail about something strange at a Poké Spot, and a legendary waits there until you catch it.
  - **Groudon** (Ruby, after the Snagem Hideout), **Kyogre** (Sapphire, after the Cipher Key Lair), **Rayquaza** (Emerald, after the story), **Ho-Oh** (FireRed, after the story with the three legendary birds purified).
- **REWARDS tab** in Achievements: every Mystery Gift with its progress; rumors stay ??? with a hint until caught.
- **✉ Mail** on Home, a GIFT and a RUMOR line in the tip bar, and 🎁 on the achievements that give a gift.
- **Item rewards:** 40 achievements now give items: Poké Balls, scents, Rare Candies, PP Ups, held items like Leftovers and Choice Band, and the six TMs Pokémon XD never gives. Tap **CLAIM**; the item goes to your Bag when you stand still in the field, once per save.
- **7 new achievements:** Guest Star, Rare Visitor, Cartridge Complete and Five-Game Collector (the GBA guests), Rumor Has It and Legend Chaser (the rumors), and Lucky Star (a shiny in your party).
- **XD's own box icons:** the party, the Strategy Memo and the Mystery Gifts show the animated PC-box icons, read from your disc (normal and shiny).
- **Party:** all six at once as cards; tap one for its summary (moves, stats and the 3D model).
- **Test kit** (with the developer menu on only): story points, unlocks, rumors and Pokémon at the right level for a story point, for testing on a spare save.

### Changed
- **Emerald in the slot** is now **GBA game in the slot**, with a new list of guests for Emerald.
- **Mystery Gift and P★DA mail screens:** bigger text, fitted to what they show, over a dimmed page.

### Notes
- Mystery Gifts, rumors and slot guests are off on Pokémon XG (it has its own Poké Spots).

## v0.4.3

### Changed
- **New name: ORRE DS** (DualScreen). The app, the companion and the releases use it.
- **Widescreen summary:** the bars beside the Pokémon summary are now dark red with stripes, like the summary's banner, instead of plain black.

## v0.4.2

### Fixed
- **Widescreen summary:** the Pokémon summary now stays 4:3 with plain bars at the sides. Its 3D backdrop only covers 4:3, so the widened version showed the field on the left and an uneven patch at the lower right.
- **Home:** long names (like TEDDIURSA) fit on one line.

### New
- **SAVE A REPORT** also includes a picture of the top screen.

## v0.4.1

The companion on Pokémon XG.

### New
- **Pokémon XG:** the companion knows when you play XG.
  - PHYS, SPEC and STATUS tags come from XG's own moves.
  - Fairy has its colour and its place in the Pokédex filter.
  - Battle uses the game's own type chart (also on XD, and with modern types on).
  - XD and XG keep their own achievements, places visited, trades and made faces and models.
- **Achievements** count the real number of Shadow Pokémon in your game (XG has more than 83).

### Changed
- **Gen 3 trade on XG:** a Pokémon that knows a move the GBA games don't have, or that they don't have at all, can't be sent. The trade page says why.
- **Emerald in the slot** is off on XG (XG has its own Poké Spots).

## v0.4.0

### New
- **The companion follows your game's options.** Each change below only shows when that option is on; with them off, nothing changes.
  - **More Shadow Pokémon:** achievements, Home, Purification and TIPS count the real number of Shadow Pokémon in your game. Two Mt. Battle achievements appear when Mt. Battle has Shadow Pokémon.
  - **Level caps:** the cap on Home, and CAP on a Pokémon that has reached it.
  - **Physical/special split:** PHYS, SPEC and STATUS on each move in battle and on the Party page.
  - **Modern types:** Fairy in the Pokédex type filter, and the newer type chart in battle.
  - **Gen 4+ packs:** the Pokédex goes past No. 386, with a GEN 4+ filter.
- **Party:** a STATS tab with IVs, EVs and the nature's raised (red ▲) and lowered (blue ▼) stats; the ability, with HIDDEN when it is one; ★ on shiny Pokémon.
- **Pokédex entries** from Ruby, Sapphire, FireRed or LeafGreen ROMs too. Emerald still adds where-found, egg moves, tutors and the Emerald slot.
- **Settings** are in tabs: COMPANION, DATA and ABOUT.

### Fixed
- **Widescreen summary:** the left side of the background is no longer cut off, and the open lower-right corner is filled.

## v0.3.2

### New
- **App icon:** a new icon, and three more to choose from in ⚙ (App icon): Feathers, Sunset, Eclipse and Calm.
- **What's new:** after an update, the companion shows the new version's notes once. They stay in ⚙ (About).
- **Controller:** Select + the D-pad moves a highlight on the bottom screen, and Select + A taps it.
- **Text size:** Normal or Large, in ⚙.
- **Backup and restore:** settings, achievements, places visited and trades in one file you keep or move to another device.
- **Lighter companion:** checks the game less often and makes no 3D models in the background, to save battery.
- **Credits & notice** in ⚙ (About).

### Fixed
- **Widescreen summary:** the lower half of the background now reaches the edges too.
- **Save states:** loading one cancels a battle choice or trade still on its way, and the page says so. After a trade, the trade page tells you a state load took your XD game back to before it.

### Changed
- Each build checks the companion page and the GBA save code before it is made.

## v0.3.1

A bugfix update.

### Fixed
- **Pokédex search:** the bottom screen can't open the phone's keyboard, so search now has its own letter pad (A–Z, 0–9, . and -). Tap the search bar; DONE or Select+B closes it.
- **Pokédex TYPE menu** no longer snaps shut, and the list no longer jumps to the top: the Pokédex only redraws when it changes.
- **The Orre map** is kept between launches (it was cleared every time the game started). Open the world map once more after updating.
- **Mew's face** on the companion's 3D model was black. Mew's models are made again once.
- **GBA trade:** a save whose newest copy is damaged now uses the older copy, as the GBA game does, instead of being refused. Backups no longer pile up (the newest 10 are kept) and two trades in the same second no longer share one.
- **Widescreen summary:** the header band now reaches the edges. The status screen lists every piece of a full-screen menu, to fix the rest.

### New
- **Battle, top screen:** while the menu is hidden, a small "Choose on the bottom screen" sign shows at the bottom edge, then slides down after 3 seconds. It can be turned off in ⚙ (Battle).
- **SAVE A REPORT** on the status screen: one text file with the status, the app's recent log and any page errors, saved where you choose.
- If something on the bottom screen breaks, the ball gets a small red mark, and the error goes into the report.
- Achievements, trades and places visited are also kept in the companion folder, so they come back if Android clears the companion's storage.
- The version and build number show in ⚙ and on the status screen.

### Changed
- The battle page opens sooner when a battle starts.

## v0.3

### New
- **Emerald in the slot:** like a GBA game in a DS slot. With your Pokémon Emerald ROM picked and the setting on (⚙, off by default), each Poké Spot gets two Hoenn Pokémon you can't find in XD, at 5% each, from the first boss on. They change every day: Anorith, Lileep, Absol, Seviper, Cacnea and Skarmory at the Rock spot; Feebas, Chimecho, Lotad, Luvdisc, Corphish and Relicanth at the Oasis; Bagon, Beldum, Shuppet, Whismur, Torkoal and Clamperl in the Cave (one your disc already has is skipped). Off, the spots are as before.
- **Home:** what's next in the story (tap it for TIPS), live lines on the four tiles, and an "ALMOST" line in the tip bar for achievements you're close to.
- **TIPS:** what's left to do where you are (Shadow Pokémon, item boxes, purification, today's Poké Spot guests), and tips that aren't the ones in the tip bar.
- **Pokédex:** search by name or number, a type filter, and IN EMERALD (found in the wild in Emerald).
- **Battle:** while the game plays a turn, the page shows your choice and the HP each Pokémon lost or gained. In double battles each move has a button per foe, with how well it works on each: one tap picks the move and the target.
- **Gen 3 trade:** a "Trade these two?" step shows both Pokémon and where each one ends up before anything happens.
- **Settings:** in groups, with the version at the bottom.

### Changed
- Pokédex tabs, move tabs and the achievements filter open where you left them.
- The battle data is checked less often outside battles, to save battery.
- Long party names on the home screen go onto two lines instead of getting tiny.

## v0.2

### New
- **15 more achievements (43 in all):** the story (bosses beaten, finishing the game), trainer battles won, the Colosseums, Mt. Battle, Battle CDs, Battle Bingo and the Lucky Egg quest.

### Fixed
- **Home tiles were empty on the device** (Pokédex, Purification, map and trade pictures). The home layout now uses fixed sizes the device's browser handles.
- **TIPS showed internal Japanese place names** (e.g. "アゲトビレッジ2"). It now uses the map's own place name as the game shows it, or none.
- **Widescreen menus:** the backdrop stretch now also covers screens built from several pictures. The status screen shows what a full-screen menu drew ("wide"), to help with any screen it still misses.
- **Snag and purify counts** count the 83 story Shadow Pokémon.
- **Three settings and launcher texts showed a path without its backslash** (and never matched their translations).
- **Battle page:** taps are checked before the game uses them.

## v0.1

The first release of **Pokémon XD Dual Screen**: the Android build of the Pokémon XD PC Port with a companion on the second screen, made for dual-screen handhelds like the AYN Thor. The game runs on the top screen; the bottom screen is a live companion in the native XD style that reads everything from your own game as you play.

### What you need
- A dual-screen Android device (made and tested on the AYN Thor). On a one-screen device the game runs as usual, without the companion.
- Your own Pokémon XD: Gale of Darkness disc. Nothing from the game is in the APK: names, pictures, models and text are all read from your disc while you play.
- Optional: a Pokémon Ruby, Sapphire, Emerald, FireRed or LeafGreen save for trading, and your own Pokémon Emerald ROM for Pokédex entries and the Emerald extras.

### The companion
- **Home:** your party, where you are now (with the Shadow Pokémon still to snag here), the Pokédex, Purification, the Orre map and the Gen 3 trade at a glance, and a tip bar.
- **Party:** each Pokémon's summary in the XD style, with its live 3D model (still pose, idle animation, drag to turn).
- **Pokédex:** National and met order; unseen Pokémon stay hidden. Each entry has stats, evolutions you can tap, and three tabs:
  - **MOVES:** LEVEL-UP, TM / HM, EGG and TUTOR.
  - **WHERE:** in Orre (Shadow Pokémon, Poké Spots) and, with your ROM, in Emerald (routes, method, levels, odds).
  - **ENTRY:** the entry, category, height and weight from your Emerald ROM. ENTRY opens first when there is one.
- **Orre map:** the real map with where you are, every place you can tap, and each area's Shadow Pokémon and item boxes (ticked when opened).
- **Purification:** every Shadow Pokémon's heart gauge as it really is, the Purify Chamber's nine sets, and the Shadow Pokémon in your PC.
- **TIPS:** tap the tip bar. Where you are in the story, where to go next and who you'll face (names from your disc), how far along you are, and tips for the area you're in. NO SPOILERS hides who's next.
- **Battle:** opens by itself in a battle. FIGHT (each move's description, power, accuracy and how well it works on the foe), POKéMON (switch), BAG, SNAG and CALL / RUN. Works in story battles, double battles and battle mode; not in online battles. While it's open, the game's own battle menu on the top screen is hidden (⚙ to keep it).
- **Gen 3 trade:** trade live with your Ruby, Sapphire, Emerald, FireRed or LeafGreen save, while standing in the field:
  - Party or PC boxes on both sides; boxes show as a 6×5 grid like the game's PC.
  - Full summaries of both Pokémon, with the GBA Pokémon's ribbons.
  - Your GBA save is backed up before every trade, gift ribbons are shared both ways, and SAVE GBA COPY puts the traded save back on your device.
- **Achievements:** 28 to earn (snagging, purifying, the Pokédex, Orre, your party, trading), with an unlock pop-up.
- **Settings (⚙):**
  - Make every Pokémon's 3D model in the background.
  - Play idle animations right away.
  - Tips on the home screen.
  - Your Emerald ROM.
  - Hide the top-screen battle menu.

### Controls
- Tap everything on the bottom screen.
- Hold **Select** and press **B** to go back, **L / R** for the previous / next page. The game doesn't see those presses.

### The game
- **Widescreen menus:** full-screen menus like the summary fill the wide screen instead of showing the field at the sides.

### Good to know
- **Back up first:** export your saves before installing a new version.
- **Status screen:** tap the Poké Ball at the top of the companion three times. It's useful in bug reports.
- **Older 3D models:** models made by older test builds may jump in size when their animation starts. Delete the `faces` folder's `*_idle` files to remake them.
- **Not supported yet:** trades that make a Pokémon evolve, and the Japanese Emerald ROM.
