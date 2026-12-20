#pragma once
#include "../SharedDefines.h"

// Local co-op campaign: Claw leads, Scarlet uses RauxControllableComponent.
// Either player can claim a controller or the keyboard. See COOP.md.
//
// Everything the engine needs to know about the second player lives here, so
// that an online mode later has a single struct to replicate.
// Only IDs and snapshots: a level unload must not retain actors or textures.
struct CoopSession
{
    // Set once from the command line (--coop, --coop-menu, --coop-continue)
    // and kept for the whole run.
    bool enabled = false;
    // --coop-continue: start from the furthest checkpoint in COOP-SAVES.XML.
    bool resume = false;
    // Claw's active powerup (PowerupType, -1 = PowerupType_None), mirrored
    // onto Scarlet.
    int powerup = -1;
    // Both players exist in the current level and are linked up. Co-op logic
    // (regroup, camera, friendly fire) does nothing until this is set.
    bool ready = false;
    // Scarlet's assigned input is available (the HUD shows "PAD" when it is not).
    bool connected = false;
    // Actor IDs of the campaign leader and the partner in the current level.
    uint32 claw = INVALID_ACTOR_ID;
    uint32 scarlet = INVALID_ACTOR_ID;
    // Scarlet's position, updated every frame.
    Point position;
    // Where the shared co-op camera should be centred (world pixels), worked
    // out by RauxControllableComponent::UpdateCameraFocus each logic frame
    // and smoothed by CameraNode. Invalid: the camera follows Claw alone, as
    // in the single-player game. See COOP.md, "Camera".
    Point cameraFocus;
    bool cameraFocusValid = false;
    // Scarlet's health as the HUD shows it; 0 while she is down.
    int health = 100;
    // Time left before a downed Scarlet comes back (in a bubble).
    int reviveMs = 0;
    // Scarlet floats back to Claw in a bubble: no collisions, no damage, no
    // input, until she pops next to him. Started by leaving the screen, by
    // the Back button and by a revive.
    bool bubble = false;
    // Request to put Scarlet next to Claw at once, as soon as he stands on
    // ground. Used where the view cuts anyway (warp, Claw's death, boss
    // intro, level start), so floating across the map would make no sense.
    bool regroup = false;
    // Level start: regroup once Claw first lands.
    bool initialSpawn = true;
    // Scarlet's selected ranged weapon (an AmmoType, cycled with LB; saved in
    // checkpoints) and its visible count. Only magic and dynamite are shared.
    int weapon = 0;
    static constexpr int KnifeCapacity = 3;
    int ammo = KnifeCapacity;
    int knives = KnifeCapacity;
    uint32 knifeRefillMs = 0;
    // Scarlet is holding fire to charge dynamite.
    bool charging = false;
    // A boss intro is playing: the camera stays on Claw and Scarlet's input is ignored.
    bool bossIntro = false;

    bool IsPartner(uint32 id) const { return enabled && id != INVALID_ACTOR_ID && id == scarlet; }

    // Called on every level load: forget the old level's actors but keep the
    // mode the game was started in.
    void ResetLevel()
    {
        const bool active = enabled;
        const bool keepResume = resume;
        *this = CoopSession();
        enabled = active;
        resume = keepResume;
    }
};

inline CoopSession& Coop()
{
    static CoopSession session;
    return session;
}
