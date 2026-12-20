#ifndef __DEBUG_PROBE_H__
#define __DEBUG_PROBE_H__

#include "../SharedDefines.h"

// Lets a developer (or an agent) look into the running game and steer it
// through two files next to the executable, without a debugger or a network
// port. See PHYSICS.md, "Live debugging".
//
// - Write commands to debug-request.txt. About twice a second the game reads
//   the file, runs every line, writes the answers to debug-reply.txt and
//   deletes the request. Commands: state, seam on, seam off,
//   cmd <console command>.
// - Independently, a stuck detector writes the full state of a player to
//   log.txt ([PHYS] Stuck) when the player asks to run, stands on ground and
//   has not moved for STUCK_MS.
//
// The request file is the only way in, so a normal game does nothing but one
// file check per poll.
namespace DebugProbe
{
    // Call once per frame after the game logic update.
    void Update(uint32 msDiff);
}

#endif
