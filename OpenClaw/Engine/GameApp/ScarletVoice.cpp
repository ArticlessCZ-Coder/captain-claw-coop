#include "ScarletVoice.h"
#include "Solo.h"
#include "../SoundStrings.h"
#include "../Events/EventMgr.h"
#include "../Events/Events.h"
#include "../Util/Util.h"
#include "../Resource/Loaders/WavLoader.h"
#include "BaseGameApp.h"
#include "BaseGameLogic.h"
#include "../Actor/Actor.h"
#include "../Actor/Components/FollowableComponent.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL_mixer.h>
#include <vector>
#include <string>

namespace
{
    // File name prefix of each line, in the order of ScarletVoice::Line.
    // Must match the names listed in SCARLET_HLASKY.md.
    const char* LINE_NAMES[ScarletVoice::Line_Count] =
    {
        "kill", "pistol", "dynamite", "magic",
        "sword_fire", "sword_frost", "sword_lightning",
        "joy", "hurt", "refuse", "idle",
        "coop_bubble", "coop_taxi", "coop_revive", "coop_pop", "coop_claw_down",
        "coop_treasure", "coop_snatched", "coop_boss", "coop_checkpoint",
        "coop_level_start", "coop_level_end"
    };

    const char* VOICE_DIR = "scarlet-voice/";
    // Takes are looked for up to this number: kill_01 ... kill_20.
    const int MAX_TAKES = 20;
    // A little louder than effects, like Claw's lines (he uses 200-260).
    const int VOICE_VOLUME = 220;

    std::vector<std::string> g_Takes[ScarletVoice::Line_Count];
    int g_LastTake[ScarletVoice::Line_Count];
    bool g_Scanned = false;

    // Time (SDL_GetTicks) until which she is speaking, and Claw.
    uint32 g_SpeakingUntil = 0;
    uint32 g_ClawSpeakingUntil = 0;
    // One delayed line.
    int g_PendingLine = -1;
    uint32 g_PendingAt = 0;
    // A delayed line still waiting for silence this long after its time is
    // dropped: by then the moment it was about has passed.
    const uint32 PENDING_GIVE_UP_MS = 4000;
    // A short gap between one speaker and the other, so the lines read as
    // an exchange rather than a collision.
    const uint32 TURN_GAP_MS = 250;

    uint32 g_SpeakerId = INVALID_ACTOR_ID;

    bool After(uint32 time) { return (int32)(SDL_GetTicks() - time) >= 0; }
    bool ClawSpeaking() { return !After(g_ClawSpeakingUntil + TURN_GAP_MS); }

    // Claw's voice clips are the numbered files in /CLAW/SOUNDS/ (1001.WAV
    // ... 1110064.WAV); the effects there have names (GUNSHOT.WAV, ...).
    bool IsClawLine(const std::string& sound)
    {
        const std::string dir = "/CLAW/SOUNDS/";
        return sound.compare(0, dir.size(), dir) == 0 && sound.size() > dir.size() &&
            sound[dir.size()] >= '0' && sound[dir.size()] <= '9';
    }
    // His pain grunts (SOUND_CLAW_TAKE_DAMAGE1-4) are feedback for a hit and
    // always play.
    bool IsClawGrunt(const std::string& sound)
    {
        return sound == "/CLAW/SOUNDS/1110048.WAV" || sound == "/CLAW/SOUNDS/1110049.WAV" ||
            sound == "/CLAW/SOUNDS/1110050.WAV" || sound == "/CLAW/SOUNDS/1110051.WAV";
    }

    void ShowExclamation(uint32 durationMs)
    {
        if (g_SpeakerId == INVALID_ACTOR_ID || !g_pApp->GetGameLogic()) return;
        StrongActorPtr pActor = MakeStrongPtr(g_pApp->GetGameLogic()->VGetActor(g_SpeakerId));
        if (!pActor) return;
        if (auto pMark = MakeStrongPtr(pActor->GetComponent<FollowableComponent>()))
            pMark->Activate((int)durationMs);
    }

    bool FileExists(const std::string& path)
    {
        SDL_RWops* pFile = SDL_RWFromFile(path.c_str(), "rb");
        if (!pFile) return false;
        SDL_RWclose(pFile);
        return true;
    }

    // Looks for the takes of every line once, at the first line said.
    void Scan()
    {
        g_Scanned = true;
        int total = 0;
        for (int line = 0; line < ScarletVoice::Line_Count; ++line)
        {
            g_LastTake[line] = -1;
            const std::string base = std::string(VOICE_DIR) + LINE_NAMES[line];
            if (FileExists(base + ".wav")) g_Takes[line].push_back(base + ".wav");
            for (int take = 1; take <= MAX_TAKES; ++take)
            {
                const std::string path = base + (take < 10 ? "_0" : "_") + std::to_string(take) + ".wav";
                if (FileExists(path)) g_Takes[line].push_back(path);
            }
            total += (int)g_Takes[line].size();
        }
        LOG("[VOICE] Scarlet has " + ToStr(total) + " recorded lines in " + VOICE_DIR);
    }

    void Play(int line)
    {
        const std::vector<std::string>& takes = g_Takes[line];
        if (takes.empty()) return;

        // Never the same take twice in a row when there is a choice.
        int take = Util::GetRandomNumber(0, (int)takes.size() - 1);
        if (takes.size() > 1 && take == g_LastTake[line])
            take = (take + 1) % (int)takes.size();
        g_LastTake[line] = take;

        shared_ptr<Mix_Chunk> pSound = WavResourceLoader::LoadAndReturnSound(takes[take].c_str());
        if (!pSound) return;
        const uint32 durationMs = (uint32)Util::GetSoundDurationMs(pSound.get());
        g_SpeakingUntil = SDL_GetTicks() + durationMs;
        ShowExclamation(durationMs);

        SoundInfo soundInfo(takes[take]);
        soundInfo.soundVolume = VOICE_VOLUME;
        IEventMgr::Get()->VTriggerEvent(IEventDataPtr(new EventData_Request_Play_Sound(soundInfo)));
        LOG("[VOICE] " + ToStr(SDL_GetTicks()) + " ms Scarlet: " + takes[take] + " (" + ToStr(durationMs) + " ms)");
    }

}

namespace ScarletVoice
{
    bool Say(Line line, int chancePercent, uint32 delayMs)
    {
        if (line < 0 || line >= Line_Count) return false;
        if (!g_Scanned) Scan();
        if (g_Takes[line].empty()) return false;
        if (chancePercent < 100 && !Util::RollDice(chancePercent)) return false;
        // A delayed line may be queued while someone talks; it waits.
        if (delayMs == 0 && (IsSpeaking() || ClawSpeaking())) return false;

        if (delayMs > 0)
        {
            if (g_PendingLine != -1) return false;
            g_PendingLine = line;
            g_PendingAt = SDL_GetTicks() + delayMs;
            return true;
        }
        Play(line);
        return true;
    }

    void Update()
    {
        if (g_PendingLine == -1 || !After(g_PendingAt)) return;
        if (After(g_PendingAt + PENDING_GIVE_UP_MS))
        {
            g_PendingLine = -1;
            return;
        }
        if (IsSpeaking() || ClawSpeaking()) return; // wait for silence
        const int line = g_PendingLine;
        g_PendingLine = -1;
        Play(line);
    }

    void Reset()
    {
        g_PendingLine = -1;
        g_SpeakingUntil = g_ClawSpeakingUntil = 0;
    }

    void SetSpeaker(uint32 actorId)
    {
        g_SpeakerId = actorId;
    }

    bool IsSpeaking()
    {
        return !After(g_SpeakingUntil + TURN_GAP_MS);
    }

    bool NoteSoundPlayed(const std::string& sound, Mix_Chunk* pSound)
    {
        if (!IsClawLine(sound)) return true;
        const bool bGrunt = IsClawGrunt(sound);
        // Keep environmental sounds and weapon effects. Substitute only
        // spoken lines, without letting Claw speak through the solo fox.
        if (SelectedHero() == SoloHero::Scarlet)
        {
            if (bGrunt) Say(Line_Hurt);
            else if (sound == SOUND_CLAW_KILL_PISTOL1) Say(Line_Pistol);
            else if (sound == SOUND_CLAW_MAGIC_CLAW) Say(Line_Magic);
            else if (sound == SOUND_CLAW_SCREW_ALL_THIS) Say(Line_Dynamite);
            else if (sound == SOUND_CLAW_PICKUP_FIRE_SWORD) Say(Line_SwordFire);
            else if (sound == SOUND_CLAW_PICKUP_FROST_SWORD) Say(Line_SwordFrost);
            else if (sound == SOUND_CLAW_PICKUP_LIGHTNING_SWORD) Say(Line_SwordLightning);
            else if (sound == SOUND_CLAW_KILL_MELEE1 || sound == SOUND_CLAW_KILL_MELEE2 ||
                     sound == SOUND_CLAW_KILL_MELEE3 || sound == SOUND_CLAW_KILL_MELEE4 ||
                     sound == SOUND_CLAW_KILL_MELEE5 || sound == SOUND_CLAW_KILL_MELEE6 ||
                     sound == SOUND_CLAW_LAND_LOVER1_SHORT || sound == SOUND_CLAW_LAND_LOVER2_LONG)
                Say(Line_Kill);
            else if (sound == SOUND_CLAW_WOOHOO || sound == SOUND_CLAW_YES_LONG ||
                     sound == SOUND_CLAW_YES_SHORT || sound == SOUND_CLAW_HAHA) Say(Line_Joy);
            else if (sound == SOUND_CLAW_NOT_THIS_CAT_JACK) Say(Line_Refuse);
            else Say(Line_Idle);
            return false;
        }
        if (!bGrunt && IsSpeaking())
        {
            LOG("[VOICE] Claw held back while Scarlet speaks: " + sound);
            return false;
        }
        const uint32 durationMs = pSound ? (uint32)Util::GetSoundDurationMs(pSound) : 0;
        if (!bGrunt) LOG("[VOICE] " + ToStr(SDL_GetTicks()) + " ms Claw: " + sound + " (" + ToStr(durationMs) + " ms)");
        const uint32 until = SDL_GetTicks() + durationMs;
        if ((int32)(until - g_ClawSpeakingUntil) > 0) g_ClawSpeakingUntil = until;
        return true;
    }
}
