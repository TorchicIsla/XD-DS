/* XD: DS 1.1: Pokemon Follow, built in (Settings > Pokemon Follow).
   1.0 had a Pokemon walking behind the hero only with the PC port's separate Follow mod. The port's follower engine
   (script_follower.cpp: the Pokemon model, its legs, the ball, talking to it, FOLLOW / PUT AWAY in the party menu, the
   story's partner winning the slot, the follower left out of the save) is already in the app; what the mod adds is a short
   script that picks the Pokemon and asks for it in every room. That script is here, XD: DS's own, and joins the mods'
   scripts at start-up as the built-in mod "xdds-follow" (the same path a downloaded mod's script takes, so the engine runs
   it exactly as it ran the Follow mod on the Thor on Dec 9).
   If an installed mod already asks for a follower (the PC port's Follow mod, or any other), that mod's own follower is
   kept and the built-in one stays out, so there are never two. */
#include <mods.h>
#include <settings.h>

#include <cstdio>
#include <string>
#include <vector>

namespace xd::follow {

namespace {

constexpr char kModId[] = "xdds-follow";

/* the script: the party's first Pokemon that can fight (not an egg, not fainted, not one that lives in water) walks behind
   the hero; the party menu's FOLLOW picks another one, PUT AWAY puts it in its ball (both kept by the engine). */
constexpr char kScript[] = R"LUAU(
-- XD: DS's built-in Pokemon Follow (1.1)
-- Fish and whales have no way to walk on land, so the next Pokemon that can fight follows instead.
local NO_FOLLOWER = {
  "Magikarp", "Goldeen", "Seaking", "Horsea", "Seadra", "Chinchou", "Lanturn", "Qwilfish", "Remoraid",
  "Octillery", "Mantine", "Carvanha", "Sharpedo", "Wailmer", "Wailord", "Barboach", "Whiscash", "Feebas",
  "Luvdisc", "Clamperl", "Huntail", "Gorebyss", "Relicanth",
}

local skip = {}
for _, name in ipairs(NO_FOLLOWER) do
  local n = find("species", name)
  if n then skip[n] = true end
end

local function lead()
  for _, p in ipairs(party()) do
    if p.egg == 0 and p.hp > 0 and not skip[p.species] then return p.species end
  end
  return 0
end

-- every room hides the follower again, so it is asked for in each one (the engine waits while the story's partner walks)
on_room_ready(function(floor, mode)
  local f = follower_get()
  local species = f.chosen
  if species == nil or species == 0 then species = lead() end
  if species == 0 then
    if f.mine == 1 then follower_clear() end
    return
  end
  follower_set(1, {pokemon = species, talk = true})
end)
)LUAU";

bool SettingOn() {
  const auto& reg = engine::settings::Global();
  return reg.Find("gameplay.follow") != engine::settings::kNoSetting && reg.Bool("gameplay.follow").Get();
}

}  // namespace

/* mods_boot.cpp and mods_reload.cpp: before the scripts are installed */
void AddScript(engine::mods::LoadResult& result) {
  if (!SettingOn()) {
    std::fprintf(stderr, "[follow] Settings > Pokemon Follow is off: no built-in follower\n");
    return;
  }
  for (const engine::mods::ScriptFile& f : result.scripts) {
    if (f.modId != kModId && f.text.find("follower_set") != std::string::npos) {
      std::fprintf(stderr, "[follow] the mod \"%s\" has its own follower: the built-in one stays out\n", f.modId.c_str());
      return;
    }
  }
  for (const engine::mods::ScriptFile& f : result.scripts)
    if (f.modId == kModId) return;
  result.scripts.push_back({kModId, "scripts/main.luau", kScript});
  std::fprintf(stderr, "[follow] built-in Pokemon Follow is on (mod \"%s\")\n", kModId);
}

}  // namespace xd::follow
