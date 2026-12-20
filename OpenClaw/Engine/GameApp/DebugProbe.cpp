#include "DebugProbe.h"
#include "BaseGameApp.h"
#include "BaseGameLogic.h"
#include "CommandHandler.h"
#include "Coop.h"
#include "../UserInterface/HumanView.h"
#include "../Physics/ClawPhysics.h"
#include "../Physics/SeamFilter.h"
#include "../Actor/Actor.h"
#include "../Actor/Components/PositionComponent.h"
#include "../Actor/Components/PhysicsComponent.h"
#include "../Actor/Components/AnimationComponent.h"

#include <cstdio>
#include <fstream>
#include <sstream>

namespace
{
    const char* REQUEST_FILE = "debug-request.txt";
    const char* REPLY_FILE = "debug-reply.txt";
    // How often the request file is checked. One failed fopen per poll.
    const uint32 POLL_MS = 500;
    // Holding a direction on the ground without moving this long is "stuck".
    // Longer than a turn-around or an attack that stops the run.
    const uint32 STUCK_MS = 500;
    // Below this many pixels per frame the player counts as not moving.
    const double STILL_PX = 0.3;

    uint32 g_SincePoll = 0;
    uint32 g_Frame = 0;
    uint32 g_GameMs = 0;

    // Stuck detector state per player slot (0 = Claw, 1 = second player).
    struct Watch
    {
        uint32 actorId = INVALID_ACTOR_ID;
        double lastX = 0;
        uint32 stillMs = 0;
        bool reported = false;
    };
    Watch g_Watch[2];

    ClawPhysics* Physics()
    {
        BaseGameLogic* pLogic = g_pApp ? g_pApp->GetGameLogic() : nullptr;
        if (!pLogic)
            return nullptr;
        return dynamic_cast<ClawPhysics*>(pLogic->VGetGamePhysics().get());
    }

    StrongActorPtr PlayerActor(int slot)
    {
        BaseGameLogic* pLogic = g_pApp->GetGameLogic();
        if (slot == 0)
            return pLogic->GetClawActor();
        if (Coop().scarlet == INVALID_ACTOR_ID)
            return nullptr;
        return MakeStrongPtr(pLogic->VGetActor(Coop().scarlet));
    }

    // Everything about one player that explains how it moves.
    std::string DescribePlayer(StrongActorPtr pActor)
    {
        std::ostringstream out;
        out << pActor->GetName() << " (actor " << pActor->GetGUID() << ")\n";
        if (auto pPos = MakeStrongPtr(pActor->GetComponent<PositionComponent>()))
        {
            out << "  position " << pPos->GetX() << ", " << pPos->GetY() << " px\n";
        }
        if (auto pPhys = MakeStrongPtr(pActor->GetComponent<PhysicsComponent>()))
        {
            Point v = pPhys->GetVelocity();
            out << "  velocity " << v.x << ", " << v.y << " m/s, run intent " << pPhys->LastRunIntent() << "\n";
            out << "  onGround " << pPhys->IsOnGround() << " falling " << pPhys->IsFalling()
                << " jumping " << pPhys->IsJumping() << " climbing " << pPhys->IsClimbing()
                << " onLadder " << pPhys->IsOnLadder() << " forcedUp " << pPhys->GetIsForcedUp() << "\n";
            // Foot contacts include one-way grounds; a ground listed with no
            // touching contact below is stale bookkeeping (SeamFilter.h).
            out << "  footContacts " << pPhys->FootContactCount()
                << " oneWayGrounds " << pPhys->OverlappingGroundCount() << "\n";
        }
        if (auto pAnim = MakeStrongPtr(pActor->GetComponent<AnimationComponent>()))
        {
            if (pAnim->GetCurrentAnimation())
                out << "  animation " << pAnim->GetCurrentAnimationName() << "\n";
        }
        if (ClawPhysics* pPhysics = Physics())
        {
            out << "  contacts:\n" << pPhysics->DescribeContacts(pActor->GetGUID());
        }
        return out.str();
    }

    std::string DescribeState()
    {
        std::ostringstream out;
        for (int slot = 0; slot < 2; slot++)
        {
            if (StrongActorPtr pActor = PlayerActor(slot))
                out << DescribePlayer(pActor);
        }
        if (ClawPhysics* pPhysics = Physics())
        {
            SeamFilter& filter = pPhysics->GetSeamFilter();
            out << "seam filter " << (filter.IsActive() ? "on" : "off")
                << ", contacts ignored so far " << filter.GetIgnoredCount() << "\n";
        }
        return out.str();
    }

    std::string RunCommand(const std::string& line)
    {
        if (line == "state")
            return DescribeState();
        if (line == "seam on" || line == "seam off")
        {
            ClawPhysics* pPhysics = Physics();
            if (!pPhysics)
                return "no physics\n";
            pPhysics->GetSeamFilter().SetActive(line == "seam on");
            LOG("[PHYS] Seam filter " + std::string(line == "seam on" ? "on" : "off") + " (debug probe)");
            return "seam filter " + line.substr(5) + "\n";
        }
        if (line.compare(0, 4, "cmd ") == 0)
        {
            HumanView* pView = g_pApp->GetHumanView();
            if (!pView || !pView->GetConsole())
                return "no console\n";
            CommandHandler::HandleCommand(line.substr(4).c_str(), (void*)pView->GetConsole().get());
            return "ran console command: " + line.substr(4) + " (output goes to the in-game console)\n";
        }
        return "unknown command: " + line + " (state, seam on, seam off, cmd <console command>)\n";
    }

    void PollRequests()
    {
        std::ifstream request(REQUEST_FILE);
        if (!request.is_open())
            return;
        std::ostringstream reply;
        reply << "frame " << g_Frame << ", game time " << g_GameMs << " ms\n";
        std::string line;
        while (std::getline(request, line))
        {
            if (!line.empty() && line.back() == '\r')
                line.pop_back();
            if (line.empty())
                continue;
            reply << "> " << line << "\n" << RunCommand(line);
        }
        request.close();
        std::remove(REQUEST_FILE);

        // Write a temporary file first, so a reader never sees half a reply.
        std::string tmp = std::string(REPLY_FILE) + ".tmp";
        {
            std::ofstream out(tmp, std::ios::trunc);
            out << reply.str();
        }
        std::remove(REPLY_FILE);
        std::rename(tmp.c_str(), REPLY_FILE);
    }

    void WatchForStuck(uint32 msDiff)
    {
        for (int slot = 0; slot < 2; slot++)
        {
            Watch& w = g_Watch[slot];
            StrongActorPtr pActor = PlayerActor(slot);
            auto pPos = pActor ? MakeStrongPtr(pActor->GetComponent<PositionComponent>()) : nullptr;
            auto pPhys = pActor ? MakeStrongPtr(pActor->GetComponent<PhysicsComponent>()) : nullptr;
            if (!pPos || !pPhys)
            {
                w = Watch();
                continue;
            }
            if (w.actorId != pActor->GetGUID())
            {
                w = Watch();
                w.actorId = pActor->GetGUID();
                w.lastX = pPos->GetX();
            }
            double x = pPos->GetX();
            bool bTrying = std::fabs(pPhys->LastRunIntent()) > 0 && pPhys->IsOnGround() && !pPhys->IsClimbing();
            if (bTrying && std::fabs(x - w.lastX) < STILL_PX)
            {
                w.stillMs += msDiff;
                if (w.stillMs >= STUCK_MS && !w.reported)
                {
                    w.reported = true;
                    LOG("[PHYS] Stuck: running without moving for " + ToStr(w.stillMs) + " ms\n" + DescribePlayer(pActor));
                }
            }
            else
            {
                if (w.reported)
                    LOG("[PHYS] Moving again: " + pActor->GetName());
                w.stillMs = 0;
                w.reported = false;
            }
            w.lastX = x;
        }
    }
}

void DebugProbe::Update(uint32 msDiff)
{
    BaseGameLogic* pLogic = g_pApp ? g_pApp->GetGameLogic() : nullptr;
    if (!pLogic)
        return;
    g_Frame++;
    g_GameMs += msDiff;

    bool bInGame = pLogic->GetGameState() == GameState_IngameRunning;
    if (bInGame)
        WatchForStuck(msDiff);

    g_SincePoll += msDiff;
    if (g_SincePoll >= POLL_MS)
    {
        g_SincePoll = 0;
        if (bInGame)
            PollRequests();
    }
}
