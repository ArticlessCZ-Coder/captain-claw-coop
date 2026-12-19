#ifndef __PVP_H__
#define __PVP_H__

#include "../SharedDefines.h"

// Claw versus Le Rauxe in the level 2 boss arena, two people at one computer.
//
// Turned on with --pvp on the command line. The level loads straight away (no
// menu), the boss himself is left out of the level and replaced by a Le Rauxe
// the second player drives with a gamepad - see RauxControllableComponent.
// Claw keeps the keyboard and only his sword.
struct PvPState
{
    bool bEnabled = false;
    bool scarletPreview = false;

    // The level the arena is in, and the boss whose place player two takes.
    int arenaLevel = 2;
    std::string replacedBossLogic = "Raux";

    // Where the boss stood in the level; filled in while the level is
    // converted. Claw is placed this far to the left of him.
    bool bHasArena = false;
    Point rauxSpawn;
    Point clawSpawn;
    double clawDistanceFromBoss = 300.0;

    int clawWins = 0;
    int rauxWins = 0;
};

inline PvPState& GetPvPState()
{
    static PvPState s_State;
    return s_State;
}

inline bool IsPvP() { return GetPvPState().bEnabled; }

#endif
