#ifndef __SCARLET_VOICE_H__
#define __SCARLET_VOICE_H__

#include "../SharedDefines.h"
#include <string>

struct Mix_Chunk;

// Scarlet's voice lines (SCARLET_HLASKY.md). The recordings are WAV files in
// scarlet-voice/ next to the game, outside CLAW.REZ, in the format of Claw's
// own lines: 8-bit unsigned PCM, mono, 22 050 Hz. tools/convert_scarlet_voice.py
// makes them from the MP3 sources in assets-src/scarlet-voice/.
//
// A line has several takes: kill_01.wav, kill_02.wav, ... (or one file named
// after the line, sword_fire.wav). Missing files are fine: a line with no
// takes simply stays silent, so the game runs before anything is recorded.
//
// Turn taking: Claw and Scarlet never talk over each other. Claw's lines are
// noticed as they are played (NoteSoundPlayed, from HumanView), and Claw's
// own chance lines check IsSpeaking() before they start. Only Claw's short
// pain grunts may still fall into a line, as feedback for the hit.
namespace ScarletVoice
{
    enum Line
    {
        Line_Kill,            // melee kill
        Line_Pistol,          // pistol shot
        Line_Dynamite,        // dynamite throw
        Line_Magic,           // magic shot
        Line_SwordFire,       // fire sword powerup
        Line_SwordFrost,      // frost sword powerup
        Line_SwordLightning,  // lightning sword powerup
        Line_Joy,             // she picked something up
        Line_Hurt,            // she was hit
        Line_Refuse,          // fire pressed with no ammo
        Line_Idle,            // the pad was left alone
        Line_CoopBubble,      // left behind, bubble
        Line_CoopTaxi,        // bubble from the Back button
        Line_CoopRevive,      // back after going down
        Line_CoopPop,         // bubble popped next to Claw
        Line_CoopClawDown,    // Claw died
        Line_CoopTreasure,    // Claw picked up treasure
        Line_CoopSnatched,    // Claw picked up treasure right next to her
        Line_CoopBoss,        // boss intro
        Line_CoopCheckpoint,  // checkpoint flag
        Line_CoopLevelStart,  // level start
        Line_CoopLevelEnd,    // level end
        Line_Count
    };

    // Says a random take of the line, with the given chance in percent,
    // unless she or Claw is speaking. delayMs puts the line off (one line can
    // wait at a time); a delayed line then waits until both are quiet, up to
    // PENDING_GIVE_UP_MS, and is dropped after that.
    // Returns true when the line was played or queued.
    bool Say(Line line, int chancePercent = 100, uint32 delayMs = 0);

    // The actor whose exclamation mark (FollowableComponent) shows while she
    // speaks. Set by RauxControllableComponent when Scarlet is created.
    void SetSpeaker(uint32 actorId);

    // True while one of Scarlet's lines is playing. Claw waits for it.
    bool IsSpeaking();

    // Every sound the game plays passes here (HumanView). One of Claw's
    // voice lines keeps Scarlet quiet for its length. Returns false when
    // the sound must not play: a Claw line other than a pain grunt that
    // would start in the middle of one of hers.
    bool NoteSoundPlayed(const std::string& sound, Mix_Chunk* pSound);

    // Plays a queued line once its delay is over. Call once a frame.
    void Update();

    // Forget a queued line, e.g. on a level change.
    void Reset();
}

#endif
