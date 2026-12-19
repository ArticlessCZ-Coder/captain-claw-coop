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
#include "../Actor/Components/ControllerComponents/HealthComponent.h"
#include "Coop.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL_mixer.h>
#include <cstdio>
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
    // Her own voice only; ScarletVoice::IsSpeaking also counts a running
    // conversation.
    bool SheSpeaking() { return !After(g_SpeakingUntil + TURN_GAP_MS); }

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

    void ShowExclamation(uint32 durationMs, uint32 actorId = g_SpeakerId)
    {
        if (actorId == INVALID_ACTOR_ID || !g_pApp->GetGameLogic()) return;
        StrongActorPtr pActor = MakeStrongPtr(g_pApp->GetGameLogic()->VGetActor(actorId));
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

    //-----------------------------------------------------------------------------------------------------------------
    // Conversations (ScarletVoice.h, DIALOGY_PRAVIDLA.md)
    //-----------------------------------------------------------------------------------------------------------------

    using ScarletVoice::Duo;
    using ScarletVoice::Speaker;
    using ScarletVoice::Speaker_Claw;
    using ScarletVoice::Speaker_Scarlet;

    // File name prefix of each scenario, in the order of ScarletVoice::Duo.
    // Must match DIALOGY.md and DUOS in tools/convert_scarlet_voice.py.
    const char* DUO_NAMES[ScarletVoice::Duo_Count] =
    {
        "idle_reply", "idle_banter", "level_start", "level_end", "claw_fell",
        "boss_down", "saved", "kill_steal", "combo", "partner_low", "personal_space"
    };
    const char* DUO_DIR = "duo-voice/";

    // One line of an exchange. `original` is one of Claw's own lines in
    // CLAW.REZ; without it the line is a recording in DUO_DIR.
    struct Part
    {
        Speaker who;
        const char* original;
    };
    struct Exchange
    {
        Duo duo;
        int nn;
        Part first, second;
    };

    const Part SCARLET = { Speaker_Scarlet, nullptr };
    const Part CLAW = { Speaker_Claw, nullptr };

    // Every exchange of DIALOGY.md. The opener of each row is what
    // Converse's `first` picks by (see DIALOGY_PRAVIDLA.md).
    const Exchange EXCHANGES[] =
    {
        { ScarletVoice::Duo_IdleReply, 1, { Speaker_Claw, SOUND_CLAW_IDLE2 }, SCARLET },   // "Mirror, mirror..."
        { ScarletVoice::Duo_IdleReply, 2, { Speaker_Claw, SOUND_CLAW_IDLE8 }, SCARLET },   // "...from the kitchen"
        { ScarletVoice::Duo_IdleReply, 3, { Speaker_Claw, SOUND_CLAW_IDLE4 }, SCARLET },   // "I don't have all day"
        { ScarletVoice::Duo_IdleReply, 4, { Speaker_Claw, SOUND_CLAW_IDLE7 }, SCARLET },   // "...not getting any younger"
        { ScarletVoice::Duo_IdleReply, 5, { Speaker_Claw, SOUND_CLAW_IDLE12 }, SCARLET },  // "The amulet awaits"
        { ScarletVoice::Duo_IdleReply, 6, { Speaker_Claw, SOUND_CLAW_IDLE3 }, SCARLET },   // "...middle of an adventure"
        { ScarletVoice::Duo_IdleBanter, 1, SCARLET, CLAW },
        { ScarletVoice::Duo_IdleBanter, 2, SCARLET, CLAW },
        { ScarletVoice::Duo_IdleBanter, 3, SCARLET, CLAW },
        { ScarletVoice::Duo_LevelStart, 1, SCARLET, CLAW },
        { ScarletVoice::Duo_LevelStart, 2, CLAW, SCARLET },
        { ScarletVoice::Duo_LevelStart, 3, SCARLET, CLAW },
        { ScarletVoice::Duo_LevelEnd, 1, SCARLET, CLAW },
        { ScarletVoice::Duo_LevelEnd, 2, SCARLET, CLAW },
        { ScarletVoice::Duo_ClawFell, 1, SCARLET, CLAW },
        { ScarletVoice::Duo_ClawFell, 2, SCARLET, CLAW },
        { ScarletVoice::Duo_BossDown, 1, SCARLET, { Speaker_Claw, SOUND_CLAW_HAHA } },
        { ScarletVoice::Duo_BossDown, 2, SCARLET, CLAW },
        { ScarletVoice::Duo_Saved, 1, SCARLET, CLAW },  // Scarlet saved Claw
        { ScarletVoice::Duo_Saved, 2, SCARLET, CLAW },
        { ScarletVoice::Duo_Saved, 3, CLAW, SCARLET },  // Claw saved Scarlet
        { ScarletVoice::Duo_Saved, 4, CLAW, SCARLET },
        { ScarletVoice::Duo_KillSteal, 1, SCARLET, { Speaker_Claw, SOUND_CLAW_KILL_MELEE5 } },  // Claw stole, "Touche!"
        { ScarletVoice::Duo_KillSteal, 2, SCARLET, CLAW },
        { ScarletVoice::Duo_KillSteal, 3, CLAW, SCARLET },  // Scarlet stole
        { ScarletVoice::Duo_Combo, 1, SCARLET, { Speaker_Claw, SOUND_CLAW_HAHA } },
        { ScarletVoice::Duo_Combo, 2, SCARLET, CLAW },
        { ScarletVoice::Duo_PartnerLow, 1, SCARLET, CLAW },  // Claw is low
        { ScarletVoice::Duo_PartnerLow, 2, SCARLET, CLAW },
        { ScarletVoice::Duo_PartnerLow, 3, CLAW, SCARLET },  // Scarlet is low
        { ScarletVoice::Duo_PersonalSpace, 1, SCARLET, CLAW },
    };
    const int EXCHANGE_COUNT = (int)(sizeof(EXCHANGES) / sizeof(EXCHANGES[0]));

    // How long after one of its conversations a scenario may start again.
    // Combat comes round often, the rest would grate if it repeated.
    const uint32 COMBAT_COOLDOWN_MS = 30000;
    const uint32 OTHER_COOLDOWN_MS = 60000;
    // Between the starts of any two conversations that are not events.
    const uint32 GLOBAL_GAP_MS = 20000;
    // A line that cannot start for this long after its time is dropped with
    // the rest of the conversation.
    const uint32 DUO_GIVE_UP_MS = 4000;
    // Claw's answer to a fall waits for his respawn, which takes a while
    // (death animation, fade, checkpoint).
    const uint32 RESPAWN_GIVE_UP_MS = 15000;
    // New recordings as loud as Scarlet's lines; Claw's own lines at the 200
    // his kill quotes use.
    const int ORIGINAL_VOLUME = 200;

    bool IsEvent(Duo duo)
    {
        return duo == ScarletVoice::Duo_LevelStart || duo == ScarletVoice::Duo_LevelEnd ||
            duo == ScarletVoice::Duo_ClawFell || duo == ScarletVoice::Duo_BossDown;
    }
    bool IsCombat(Duo duo)
    {
        return duo == ScarletVoice::Duo_Saved || duo == ScarletVoice::Duo_KillSteal ||
            duo == ScarletVoice::Duo_Combo;
    }

    std::string PartPath(const Exchange& ex, const Part& part)
    {
        if (part.original) return part.original;
        char nn[4];
        snprintf(nn, sizeof(nn), "%02d", ex.nn);
        return std::string(DUO_DIR) + DUO_NAMES[ex.duo] + "_" + nn + "_" +
            (part.who == Speaker_Claw ? "claw" : "scarlet") + ".wav";
    }

    // Which exchanges have all their recordings, looked up once.
    bool g_DuoScanned = false;
    bool g_Available[EXCHANGE_COUNT];

    void ScanDuo()
    {
        g_DuoScanned = true;
        int count = 0;
        for (int i = 0; i < EXCHANGE_COUNT; ++i)
        {
            const Exchange& ex = EXCHANGES[i];
            g_Available[i] = (ex.first.original || FileExists(PartPath(ex, ex.first))) &&
                (ex.second.original || FileExists(PartPath(ex, ex.second)));
            if (g_Available[i]) count++;
        }
        LOG("[VOICE] " + ToStr(count) + " of " + ToStr(EXCHANGE_COUNT) + " conversations recorded in " + DUO_DIR);
    }

    // The running conversation.
    int g_Conv = -1;            // index into EXCHANGES, -1 for none
    int g_ConvStep = 0;         // 0 = first line next, 1 = second line next
    uint32 g_ConvAt = 0;        // the next line not before this
    uint32 g_ConvGiveUp = 0;    // dropped if the next line has not started by then
    uint32 g_ConvEndsAt = 0;    // end of the last line played
    // Per scenario: when it last ran and which exchange, so the same one
    // does not come twice in a row.
    uint32 g_DuoLastAt[ScarletVoice::Duo_Count];
    int g_DuoLastNN[ScarletVoice::Duo_Count];
    bool g_DuoEverRan[ScarletVoice::Duo_Count];
    uint32 g_LastConvAt = 0;
    bool g_AnyConvRan = false;
    // Lets one of Claw's own lines through NoteSoundPlayed while a
    // conversation (which counts as speaking) plays it.
    bool g_PlayingOwnClawLine = false;

    bool ClawStandsAgain()
    {
        if (!g_pApp->GetGameLogic()) return false;
        StrongActorPtr pClaw = MakeStrongPtr(g_pApp->GetGameLogic()->VGetActor(Coop().claw));
        if (!pClaw) return false;
        auto pHealth = MakeStrongPtr(pClaw->GetComponent<HealthComponent>());
        return pHealth && pHealth->GetHealth() > 0;
    }

    void PlayPart(const Exchange& ex, const Part& part)
    {
        const std::string path = PartPath(ex, part);
        shared_ptr<Mix_Chunk> pSound = WavResourceLoader::LoadAndReturnSound(path.c_str());
        if (!pSound)
        {
            g_Conv = -1;
            return;
        }
        const uint32 durationMs = (uint32)Util::GetSoundDurationMs(pSound.get());
        const uint32 until = SDL_GetTicks() + durationMs;
        const bool bClaw = part.who == Speaker_Claw;
        if (bClaw) g_ClawSpeakingUntil = until;
        else g_SpeakingUntil = until;
        g_ConvEndsAt = until;
        ShowExclamation(durationMs, bClaw ? Coop().claw : g_SpeakerId);

        SoundInfo soundInfo(path);
        soundInfo.soundVolume = part.original ? ORIGINAL_VOLUME : VOICE_VOLUME;
        g_PlayingOwnClawLine = part.original != nullptr;
        IEventMgr::Get()->VTriggerEvent(IEventDataPtr(new EventData_Request_Play_Sound(soundInfo)));
        g_PlayingOwnClawLine = false;
        LOG("[VOICE] " + ToStr(SDL_GetTicks()) + " ms " + (bClaw ? "Claw" : "Scarlet") +
            " (" + DUO_NAMES[ex.duo] + "): " + path + " (" + ToStr(durationMs) + " ms)");
    }

    // Picks an exchange and makes it the running conversation, starting at
    // `step` (1 when the opener has already been said, Duo_IdleReply).
    bool StartConversation(Duo duo, Speaker first, const char* opener, int chancePercent, uint32 delayMs, int step)
    {
        if (!Coop().enabled || duo < 0 || duo >= ScarletVoice::Duo_Count) return false;
        if (!g_DuoScanned) ScanDuo();

        std::vector<int> candidates;
        for (int i = 0; i < EXCHANGE_COUNT; ++i)
        {
            const Exchange& ex = EXCHANGES[i];
            if (ex.duo != duo || !g_Available[i]) continue;
            if (first != ScarletVoice::Speaker_Any && ex.first.who != first) continue;
            if (opener && (!ex.first.original || std::string(ex.first.original) != opener)) continue;
            candidates.push_back(i);
        }
        if (candidates.empty()) return false;

        const bool bEvent = IsEvent(duo);
        if (!bEvent)
        {
            if (ScarletVoice::InConversation() || SheSpeaking() || g_PendingLine != -1) return false;
            // Idle replies start while Claw is still saying his line.
            if (step == 0 && ClawSpeaking()) return false;
            const uint32 cooldown = IsCombat(duo) ? COMBAT_COOLDOWN_MS : OTHER_COOLDOWN_MS;
            if (g_DuoEverRan[duo] && !After(g_DuoLastAt[duo] + cooldown)) return false;
            if (g_AnyConvRan && !After(g_LastConvAt + GLOBAL_GAP_MS)) return false;
        }
        if (chancePercent < 100 && !Util::RollDice(chancePercent)) return false;

        // Not the exchange this scenario used last time, when there is another.
        int pick = candidates[Util::GetRandomNumber(0, (int)candidates.size() - 1)];
        if (candidates.size() > 1 && g_DuoEverRan[duo] && EXCHANGES[pick].nn == g_DuoLastNN[duo])
        {
            for (int candidate : candidates)
                if (EXCHANGES[candidate].nn != g_DuoLastNN[duo]) { pick = candidate; break; }
        }

        // An event replaces what was going on, including a delayed line.
        if (bEvent) g_PendingLine = -1;
        g_Conv = pick;
        g_ConvStep = step;
        g_ConvAt = SDL_GetTicks() + delayMs;
        // An idle reply waits for Claw to finish the line it answers.
        g_ConvGiveUp = (step == 1 ? g_ClawSpeakingUntil : g_ConvAt) + DUO_GIVE_UP_MS;
        g_ConvEndsAt = g_ConvAt;
        g_DuoLastAt[duo] = SDL_GetTicks();
        g_DuoLastNN[duo] = EXCHANGES[pick].nn;
        g_DuoEverRan[duo] = true;
        // Events are not chatter and do not hold the rest back.
        if (!bEvent)
        {
            g_LastConvAt = SDL_GetTicks();
            g_AnyConvRan = true;
        }
        LOG(std::string("[VOICE] conversation ") + DUO_NAMES[duo] + "_" + ToStr(EXCHANGES[pick].nn));
        return true;
    }

    void UpdateConversation()
    {
        if (g_Conv == -1) return;
        const Exchange& ex = EXCHANGES[g_Conv];
        if (g_ConvStep > 1)
        {
            // Both lines said; the conversation lasts until the last ends,
            // plus the usual gap before anyone else speaks.
            if (After(g_ConvEndsAt + TURN_GAP_MS)) g_Conv = -1;
            return;
        }
        if (!After(g_ConvAt)) return;
        const Part& part = g_ConvStep == 0 ? ex.first : ex.second;
        const bool bWaitRespawn = ex.duo == ScarletVoice::Duo_ClawFell && part.who == Speaker_Claw;
        if (SheSpeaking() || ClawSpeaking() || (bWaitRespawn && !ClawStandsAgain()))
        {
            if (After(g_ConvGiveUp))
            {
                LOG(std::string("[VOICE] conversation ") + DUO_NAMES[ex.duo] + " dropped, the moment passed");
                g_Conv = -1;
            }
            return;
        }
        PlayPart(ex, part);
        if (g_Conv == -1) return;
        g_ConvStep++;
        g_ConvAt = SDL_GetTicks();
        g_ConvGiveUp = g_ConvEndsAt + (ex.duo == ScarletVoice::Duo_ClawFell ? RESPAWN_GIVE_UP_MS : DUO_GIVE_UP_MS);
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
        UpdateConversation();
        if (InConversation()) return; // her other lines wait for the end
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
        g_Conv = -1;
        g_SpeakingUntil = g_ClawSpeakingUntil = 0;
    }

    void SetSpeaker(uint32 actorId)
    {
        g_SpeakerId = actorId;
    }

    bool IsSpeaking()
    {
        return SheSpeaking() || InConversation();
    }

    bool Converse(Duo duo, Speaker first, int chancePercent, uint32 delayMs)
    {
        return StartConversation(duo, first, nullptr, chancePercent, delayMs, 0);
    }

    bool InConversation()
    {
        return g_Conv != -1;
    }

    void CancelConversation()
    {
        if (g_Conv != -1) LOG(std::string("[VOICE] conversation ") + DUO_NAMES[EXCHANGES[g_Conv].duo] + " cancelled");
        g_Conv = -1;
    }

    void NoteClawDeath(bool bDeathTile)
    {
        CancelConversation();
        // After his death cry.
        if (bDeathTile) Converse(Duo_ClawFell, Speaker_Any, 100, 700);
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
        if (!bGrunt && IsSpeaking() && !g_PlayingOwnClawLine)
        {
            LOG("[VOICE] Claw held back while Scarlet speaks: " + sound);
            return false;
        }
        const uint32 durationMs = pSound ? (uint32)Util::GetSoundDurationMs(pSound) : 0;
        if (!bGrunt) LOG("[VOICE] " + ToStr(SDL_GetTicks()) + " ms Claw: " + sound + " (" + ToStr(durationMs) + " ms)");
        const uint32 until = SDL_GetTicks() + durationMs;
        if ((int32)(until - g_ClawSpeakingUntil) > 0) g_ClawSpeakingUntil = until;
        // One of his idle lines in co-op: Scarlet may answer it, once he is
        // done (the conversation waits for him to finish).
        if (Coop().enabled && !g_PlayingOwnClawLine)
            StartConversation(Duo_IdleReply, Speaker_Claw, sound.c_str(), 60, 0, 1);
        return true;
    }
}
