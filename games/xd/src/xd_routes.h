#pragma once
/* XD: DS's routes (0.5.9.1, routes.cpp): Route 1 between Gateon Port and Agate Village, a new room made at start-up the way
   the port's mods make theirs. mods_boot.cpp calls these around the mods' loading. */
#include <mods.h>

#include <vector>

namespace xd::routes {

/* before the mods load: with Settings > Routes on, writes the route's recipe and models into the player's data folder and
   names that folder as a built-in mod's (options.builtInFolders) */
void Prepare(engine::mods::LoadOptions& options);
/* in the mods' generateData: the built-in data file that adds the route's floor */
void AddData(std::vector<engine::mods::DataModFile>& out);
/* after the mods loaded (xd::added::Install): finds the route's room and gives its grass to the wild grass's battles */
void AfterLoad();

}  // namespace xd::routes
