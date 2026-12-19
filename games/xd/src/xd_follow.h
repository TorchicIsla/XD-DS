#ifndef XD_FOLLOW_H
#define XD_FOLLOW_H

#include <mods.h>

/* 1.1: Pokemon Follow, built in (follow_builtin.cpp) */
namespace xd::follow {

/* with Settings > Pokemon Follow on and no installed mod that has a follower of its own, adds XD: DS's follower script to
   the mods' scripts as the built-in mod "xdds-follow"; call before xd::scripts::Install(result) */
void AddScript(engine::mods::LoadResult& result);

}  // namespace xd::follow

#endif
