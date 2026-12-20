#include "RauxControllableComponent.h"
#ifdef _WIN32
#include "../../GameApp/OnlineView.h"
#endif
#include "ScarletFlip.h"
#include "PhysicsComponent.h"
#include "RenderComponent.h"
#include "../../Graphics2D/Image.h"
#include <SDL2/SDL_image.h>
#include "PositionComponent.h"
#include "ControllerComponents/AmmoComponent.h"
#include "ControllerComponents/PowerupComponent.h"
#include "../ActorTemplates.h"
#include "../../Events/Events.h"
#include "../../GameApp/BaseGameApp.h"
#include "../../GameApp/BaseGameLogic.h"
#include "../../GameApp/PvP.h"
#include "../../GameApp/Coop.h"
#include "../../Util/Gamepad.h"
#include "../../GameApp/ScarletVoice.h"
#include "../../UserInterface/HumanView.h"
#include "../../Scene/SceneNodes.h"

const char* RauxControllableComponent::g_Name = "RauxControllableComponent";

namespace
{
    // The same walking pace and jump input the keyboard gives Claw (see
    // ActorController), so neither fighter outruns the other.
    const float MOVE_SPEED = 0.36f;

    // Scarlet: agile but fragile (SCARLET_MECHANICS.md). She outruns and
    // outjumps Claw by 15 % (RunSpeed 4.5 -> 5.2 m/s, jump 155 -> 178 px)
    // and takes three quarters of his punishment before going down.
    const double SCARLET_RUN_SCALE = 1.15;
    const double SCARLET_JUMP_SCALE = 1.15;
    const int SCARLET_MAX_HEALTH = 75;

    // Le Rauxe's sword, as the boss swings it in LEVEL2_LARAUX.XML: a 130 px
    // reach and 10 damage. The stab trades speed for force.
    const int STRIKE_DAMAGE = 10;
    const int STAB_DAMAGE = 15;

    // End times (ms) and sprite indices. Nonuniform durations follow CLAW/ANIS.
    struct Pose { uint32 end; int image; };
    template<size_t N>
    int PoseAt(const Pose (&poses)[N], uint32 time)
    {
        for (const auto& pose : poses)
            if (time < pose.end) return pose.image;
        return poses[N - 1].image;
    }
    const Pose thrustFrames[] = {{50,38},{100,12},{275,13},{325,40},{375,38}};
    const Pose slashFrames[] = {{25,38},{50,39},{75,40},{200,41},{235,28},{260,29},{285,38}};
    const Pose duckFrames[] = {{50,43},{100,44},{300,44},{325,45},{365,42}};
    const Pose airFrames[] = {{50,46},{175,47},{250,48},{325,49}};
    const Pose kickFrames[] = {{25,22},{50,23},{75,24},{125,24},{175,25},{225,22}};
    const Pose punchFrames[] = {{35,26},{60,27},{210,27},{275,26}};
    const Pose fallFrames[] = {{65,58},{145,59},{225,60},{305,61}};
    struct ScarletMove
    {
        uint32 hitMs, endMs;
        int damage, width, offsetX, offsetY;
    };
    const ScarletMove* GetMove(const std::string& name)
    {
        static const ScarletMove thrust = { 100, 375, STAB_DAMAGE, 130, 45, 0 };
        if (name == "thrust") return &thrust;
        static const ScarletMove punch = { 35, 275, 8, 52, 23, -5 };
        static const ScarletMove kick = { 50, 225, 14, 72, 30, -10 };
        static const ScarletMove slash = { 75, 285, 10, 78, 29, 6 };
        static const ScarletMove low = { 50, 365, 5, 85, 32, 35 };
        static const ScarletMove air = { 50, 325, 20, 85, 32, 10 };
        if (name == "duckslash") return &low;
        if (name == "airslash") return &air;
        if (name == "punch") return &punch;
        if (name == "kick") return &kick;
        if (name == "slash") return &slash;
        return nullptr;
    }
    const int ATTACK_AREA_WIDTH = 130;
    const int ATTACK_AREA_HEIGHT = 50;
    const int ATTACK_AREA_OFFSET_X = 45;

    // Long enough that one of Claw's swings cannot land twice, short enough
    // that the next one can.
    const int RAUX_INVULNERABILITY_MS = 350;

    // How long the loser lies there before the next round.
    const int ROUND_RESET_DELAY_MS = 3000;

    const char* RAUX_DEATH_SOUND = "/LEVEL2/SOUNDS/RAUX/00840005.WAV";
    const char* RAUX_BLOCK_SOUND = "/LEVEL2/SOUNDS/RAUX/BLOCK1.WAV";

    // Scarlet's attack effects. Claw gets his from the sound events in his
    // animation frames (CLAW/ANIS/*.ANI, played by Animation::PlayFrameSound),
    // but Scarlet draws her own frames and runs the "idle" animation while
    // attacking, so nothing would play them. These are the same files his
    // SWIPE, PUNCH, KICK, PISTOL, MAGIC, POSTDYNAMITE, EMPTYPISTOL and
    // EMPTYMAGIC animations use. Lower case, the way Animation.cpp builds
    // frame sound paths: ScarletVoice::IsClawLine matches only upper-case
    // /CLAW/SOUNDS/ paths, so 1002.wav (the magic claw) counts as an effect
    // here too and is never held back as one of Claw's lines.
    const char* SFX_SWORD = "/claw/sounds/swordswish.wav";
    const char* SFX_PUNCH = "/claw/sounds/leftswing1.wav";
    const char* SFX_KICK = "/claw/sounds/uppercut1.wav";
    const char* SFX_MAGIC = "/claw/sounds/1002.wav";
    const char* SFX_DYNAMITE = "/claw/sounds/dynathrw.wav";
    const char* SFX_EMPTY_MAGIC = "/claw/sounds/emptymagic.wav";
    // WALK.ANI frames 4 and 9, LAND.ANI frame 1. A short drop plays a single
    // footstep at volume 150 instead, as ClawControllableComponent does.
    const char* SFX_LEFT_FOOT = "/claw/sounds/leftfoot1.wav";
    const char* SFX_RIGHT_FOOT = "/claw/sounds/rightfoot1.wav";
    const char* SFX_LAND = "/claw/sounds/land.wav";
    const int SHORT_LANDING_VOLUME = 150;

    // Plays an effect from Scarlet's position, with the same distance
    // falloff as animation frame sounds.
    void PlayEffect(const char* sound, const Point& at, int volume = 100)
    {
        SoundInfo soundInfo(sound);
        soundInfo.soundVolume = volume;
        soundInfo.setDistanceEffect = true;
        soundInfo.soundSourcePosition = at;
        IEventMgr::Get()->VTriggerEvent(IEventDataPtr(
            new EventData_Request_Play_Sound(soundInfo)));
    }

    //-----------------------------------------------------------------------------------------------------------------
    // Co-op camera and bubble (COOP.md, "Camera" and "Bubble"). The rules
    // follow the co-op cameras of modern 2D Mario games: one shared view,
    // the leader is never pushed out of it, the view holds its height while
    // players jump, and a player who drops out of it is carried back in a
    // bubble instead of dying or being teleported out of sight.
    //-----------------------------------------------------------------------------------------------------------------

    // Claw stays at least this far inside the edges of the view (world px),
    // however far away Scarlet is. Both players fit while they are less than
    // about a screen width minus twice this apart.
    const double LEADER_MARGIN_X = 96;
    const double LEADER_MARGIN_Y = 80;

    // How far above the floor a player last stood (as a share of the screen
    // height) the camera lets them climb or jump before it follows upwards.
    const double FLOOR_LOCK_BAND = 0.22;

    // Scarlet may sit this far beyond the view's edge (part of her sprite
    // still shows) before she counts as off-screen.
    const int OFFSCREEN_TOLERANCE_X = 24;
    const int OFFSCREEN_TOLERANCE_Y = 48;
    // Off-screen this long and she goes into a bubble. A second is enough to
    // forgive a jump that peeks above the view, not long enough to stall.
    const uint32 OFFSCREEN_BUBBLE_MS = 1000;

    // A bubble starts this far inside the view, so it is seen arriving.
    const int BUBBLE_ENTRY_INSET = 48;
    // Speed toward Claw (px per ms): a base plus a share of the distance, so
    // a long trip takes about as long as a short one.
    const double BUBBLE_BASE_SPEED = 0.22;
    const double BUBBLE_DISTANCE_SPEED = 0.003;
    // While Claw is in the air the bubble hovers behind him and above.
    const double BUBBLE_HOVER_X = 56;
    const double BUBBLE_HOVER_Y = -70;
    // The bubble lasts at least this long and pops within this distance of
    // the spot beside Claw.
    const uint32 BUBBLE_MIN_MS = 600;
    const double BUBBLE_POP_DISTANCE = 20;
    // Protection after a pop, so she does not land in a hit.
    const int BUBBLE_POP_INVULNERABILITY_MS = 1000;
    // How see-through Scarlet is inside the bubble (0-255).
    const int BUBBLE_ALPHA = 190;
}

RauxControllableComponent::RauxControllableComponent()
    :
    m_State(RauxState_Standing),
    m_Direction(Direction_Left),
    m_bAttackHitDone(false),
    m_bAirAttack(false),
    m_InvulnerableMs(0),
    m_RoundResetMs(0),
    m_pAnimationComponent(NULL),
    m_pRenderComponent(NULL),
    m_pPositionComponent(NULL),
    m_pPhysicsComponent(NULL),
    m_pHealthComponent(NULL)
{
    IEventMgr::Get()->VAddListener(MakeDelegate(this, &RauxControllableComponent::ClawDiedDelegate), EventData_Claw_Died::sk_EventType);
    IEventMgr::Get()->VAddListener(MakeDelegate(this, &RauxControllableComponent::BossFightEndedDelegate), EventData_Boss_Fight_Ended::sk_EventType);
}

RauxControllableComponent::~RauxControllableComponent()
{
    if (Coop().IsPartner(m_PartnerId)) Coop().ResetLevel();
    IEventMgr::Get()->VRemoveListener(MakeDelegate(this, &RauxControllableComponent::ClawDiedDelegate), EventData_Claw_Died::sk_EventType);
    IEventMgr::Get()->VRemoveListener(MakeDelegate(this, &RauxControllableComponent::BossFightEndedDelegate), EventData_Boss_Fight_Ended::sk_EventType);
}

bool RauxControllableComponent::VInitDelegate(TiXmlElement* pData)
{
    return true;
}

void RauxControllableComponent::VPostInit()
{
    ControllableComponent::VPostInit();

    m_pAnimationComponent = MakeStrongPtr(m_pOwner->GetComponent<AnimationComponent>(AnimationComponent::g_Name)).get();
    m_pRenderComponent = MakeStrongPtr(m_pOwner->GetComponent<ActorRenderComponent>(ActorRenderComponent::g_Name)).get();
    m_pHealthComponent = MakeStrongPtr(m_pOwner->GetComponent<HealthComponent>(HealthComponent::g_Name)).get();
    m_pPositionComponent = m_pOwner->GetPositionComponent().get();
    m_pPhysicsComponent = m_pOwner->GetPhysicsComponent().get();
    assert(m_pAnimationComponent && m_pRenderComponent && m_pHealthComponent &&
        m_pPositionComponent && m_pPhysicsComponent);

    m_pAnimationComponent->AddObserver(this);
    m_pHealthComponent->AddObserver(this);

    m_pAnimationComponent->SetAnimation("idle");

    if (Coop().enabled) Coop().scarlet = m_PartnerId = m_pOwner->GetGUID();
    if (Coop().enabled || GetPvPState().scarletPreview)
    {
        const int spriteCount = Coop().enabled ? 99 : 94; // dynamite uses frames 94-98
        for (int i = 0; i < spriteCount; ++i)
        {
            std::string path = "scarlet-frames/" + std::to_string(i) + ".png";
            SDL_Texture* texture = IMG_LoadTexture(g_pApp->GetRenderer(), path.c_str());
            if (!texture)
            {
                LOG_WARNING("Using Le Rauxe, failed to load " + path + ": " + IMG_GetError());
                m_ScarletFrames.clear();
                break;
            }
            auto pose = std::make_shared<Image>(texture);
            // 160x128 frames, pivot (80,124), painted floor 60 px below body center.
            pose->SetOffset(0, 0);
#ifdef _WIN32
            Online::TagScarlet(pose, i);
#endif
            m_ScarletFrames.push_back(pose);
        }
        UpdateScarlet(0);
        if (!m_ScarletFrames.empty()) ScarletVoice::SetSpeaker(m_pOwner->GetGUID());
        if (!m_ScarletFrames.empty())
        {
            // Saves restore her health later through SetCurrentHealth, which
            // clamps to this ceiling, so older saves with 100 still fit.
            m_pHealthComponent->SetMaxHealthLimit(SCARLET_MAX_HEALTH);
            m_pHealthComponent->SetMaxHealth();
            LOG("[SCARLET] Agile build: max health " + ToStr(SCARLET_MAX_HEALTH) +
                ", run x" + ToStr(SCARLET_RUN_SCALE) + ", jump x" + ToStr(SCARLET_JUMP_SCALE));
        }
    }

    // He starts on the right of the arena, so facing Claw means facing left.
    // Both sets of sprites face left: mirrored means facing right.
    VOnDirectionChange(Direction_Left);
}

void RauxControllableComponent::VPostPostInit()
{
    // Claw's sword only hits what sits in the enemy collision layer, and this
    // body is in the player one (it has to be, to run on the player physics).
    // A separate enemy-layer sensor below lets Claw hurt either character.
    if (!m_ScarletFrames.empty())
    {
        m_pPhysicsComponent->EnableClimbing();
        ActorFixtureDef rope;
        rope.collisionShape = "Rectangle";
        rope.fixtureType = FixtureType_RopeSensor;
        rope.size = Point(25, 25);
        rope.collisionMask = CollisionFlag_Rope;
        rope.collisionFlag = CollisionFlag_RopeSensor;
        rope.isSensor = true;
        g_pApp->GetGameLogic()->VGetGamePhysics()->VAddActorFixtureToBody(m_pOwner->GetGUID(), &rope);
    }

    // In the campaign she only has the player fixtures. Friendly swords
    // and shots use CollisionFlag_ClawAttack and must never see a PvP sensor.
    if (Coop().enabled) return;
    ActorFixtureDef hurtBox;
    hurtBox.collisionShape = "Rectangle";
    hurtBox.fixtureType = FixtureType_EnemyAI;
    hurtBox.size = Point(50, 100);
    hurtBox.collisionFlag = CollisionFlag_DynamicActor;
    hurtBox.collisionMask = CollisionFlag_ClawAttack | CollisionFlag_Explosion;
    hurtBox.isSensor = true;

    g_pApp->GetGameLogic()->VGetGamePhysics()->VAddActorFixtureToBody(m_pOwner->GetGUID(), &hurtBox);

    SendHealthToHud();
}

//---------------------------------------------------------------------------------------------------------------------
// Input
//---------------------------------------------------------------------------------------------------------------------

void RauxControllableComponent::Rejoin(const Point& position, bool revive)
{
    VDetachFromRope();
    m_State = RauxState_Standing;
    m_Ducked = m_DownHeld = m_Flipping = false;
    m_RunLeftMs = m_RunRightMs = 0;
    m_JumpInputX = 0;
    m_SeparatedMs = m_LookMs = m_LandingMs = 0;
    m_pPhysicsComponent->SetCurrentSpeed(Point(0, 0));
    m_pPhysicsComponent->SetVelocity(Point(0, 0));
    m_pPhysicsComponent->RestoreGravityScale();
    m_pAnimationComponent->SetAnimation("idle");
    if (revive) m_pHealthComponent->SetMaxHealth();
    if (revive)
    {
        m_pHealthComponent->SetInvulnerable(true);
        m_InvulnerableMs = 1200;
    }
    IEventMgr::Get()->VTriggerEvent(IEventDataPtr(
        new EventData_Teleport_Actor(m_pOwner->GetGUID(), position)));
    Coop().regroup = false;
    Coop().position = position;
    SendHealthToHud();
    LOG(std::string("[COOP] Scarlet ") + (revive ? "revived" : "regrouped") + " at " + Coop().position.ToString());
}

// A spot on Claw's own floor where Scarlet can stand: no wall between them
// and solid ground under all of her feet. Prefers the side she comes from.
// Falls back to the exact leader position on a narrow lip instead of
// guessing across a gap.
Point RauxControllableComponent::FindSpotBeside(const Point& leader, int preferSide)
{
    auto physics = g_pApp->GetGameLogic()->VGetGamePhysics();
    const uint32 mask = CollisionFlag_Solid | CollisionFlag_Ground | CollisionFlag_All;
    for (int distance : {68, 48, 96})
    {
        for (int side : {preferSide, -preferSide})
        {
            Point candidate(leader.x + side * distance, leader.y);
            if (physics->VRayCast(leader, candidate + Point(20 * side, 0), mask).foundIntersection)
                continue;
            bool safe = true;
            for (int x : {-16, 0, 16})
            {
                auto floor = physics->VRayCast(candidate + Point(x, -44), candidate + Point(x, 76), mask);
                if (!floor.foundIntersection || floor.deltaY < 91 || floor.deltaY > 115) safe = false;
            }
            if (safe) return candidate;
        }
    }
    return leader;
}

namespace
{
    double Clamp(double value, double low, double high)
    {
        return value < low ? low : (value > high ? high : value);
    }
}

void RauxControllableComponent::UpdateCameraFocus(const Point& clawPos, bool clawSteady, bool clawAlive)
{
    auto& team = Coop();
    if (!clawAlive)
    {
        // Claw's death and respawn: the original camera takes over.
        team.cameraFocusValid = false;
        m_bFloorsKnown = false;
        return;
    }

    const Point screen = g_pApp->GetWindowSizeScaled();
    const Point me = m_pPositionComponent->GetPosition();
    const bool meSteady = m_pPhysicsComponent->IsOnGround() || m_OnRope || IsClimbing();
    if (!m_bFloorsKnown)
    {
        m_ClawFloorY = clawPos.y;
        m_ScarletFloorY = me.y;
        m_bFloorsKnown = true;
    }

    // Floor lock: a player who stands (or hangs on a rope or ladder) sets
    // the height. A jump changes nothing, a fall below it is followed at
    // once, a climb is followed once it gets a band above.
    const double band = screen.y * FLOOR_LOCK_BAND;
    auto follow = [band](double& floorY, double y, bool steady)
    {
        if (steady || y > floorY) floorY = y;
        else if (y < floorY - band) floorY = y + band;
    };
    follow(m_ClawFloorY, clawPos.y, clawSteady);
    follow(m_ScarletFloorY, me.y, meSteady);

    // Scarlet only pulls the view while she plays: not in a bubble, not
    // while down, not during a boss intro (that camera belongs to Claw).
    const bool withScarlet = !m_Bubble && m_State != RauxState_Dying && !team.bossIntro && team.health > 0;
    Point focus(clawPos.x, m_ClawFloorY);
    if (withScarlet)
        focus = Point((clawPos.x + me.x) / 2, (m_ClawFloorY + m_ScarletFloorY) / 2);

    // The leader is never pushed out of the view: past this point Scarlet
    // is the one who leaves it, and gets carried back in a bubble.
    const double maxX = screen.x / 2 - LEADER_MARGIN_X;
    const double maxY = screen.y / 2 - LEADER_MARGIN_Y;
    focus.x = Clamp(focus.x, clawPos.x - maxX, clawPos.x + maxX);
    focus.y = Clamp(focus.y, clawPos.y - maxY, clawPos.y + maxY);

    team.cameraFocus = focus;
    team.cameraFocusValid = true;
}

void RauxControllableComponent::StartBubble(const char* reason, bool revive)
{
    if (m_Bubble) return;
    auto& team = Coop();

    VDetachFromRope();
    m_State = RauxState_Jumping;
    m_Ducked = m_DownHeld = m_Flipping = false;
    m_RunLeftMs = m_RunRightMs = 0;
    m_JumpInputX = 0;
    m_LookMs = m_LandingMs = m_SeparatedMs = 0;
    team.charging = false;
    m_pPhysicsComponent->SetCurrentSpeed(Point(0, 0));
    m_pPhysicsComponent->SetVelocity(Point(0, 0));
    // An inactive Box2D body has no contacts at all: no walls, no enemies,
    // no pickups, no death tiles. Teleports still move it.
    g_pApp->GetGameLogic()->VGetGamePhysics()->VDeactivate(m_pOwner->GetGUID());

    // Enter from the edge of the view, so the trip is seen.
    Point start = m_pPositionComponent->GetPosition();
    if (auto pHumanView = g_pApp->GetHumanView())
    {
        if (auto pCamera = pHumanView->GetCamera())
        {
            const SDL_Rect view = pCamera->GetCameraRect();
            start.x = Clamp(start.x, view.x + BUBBLE_ENTRY_INSET, view.x + view.w - BUBBLE_ENTRY_INSET);
            start.y = Clamp(start.y, view.y + BUBBLE_ENTRY_INSET, view.y + view.h - BUBBLE_ENTRY_INSET);
        }
    }
    IEventMgr::Get()->VTriggerEvent(IEventDataPtr(new EventData_Teleport_Actor(m_pOwner->GetGUID(), start)));

    if (revive) m_pHealthComponent->SetMaxHealth();
    m_pHealthComponent->SetInvulnerable(true);
    m_pRenderComponent->SetAlpha(BUBBLE_ALPHA);
    m_Bubble = team.bubble = true;
    m_BubbleMs = 0;
    SendHealthToHud();
    const std::string why(reason);
    ScarletVoice::Say(why == "button" ? ScarletVoice::Line_CoopTaxi :
        why == "revive" ? ScarletVoice::Line_CoopRevive : ScarletVoice::Line_CoopBubble);
    LOG(std::string("[COOP] Scarlet bubble (") + reason + ") at " + start.ToString());
}

void RauxControllableComponent::UpdateBubble(uint32 msDiff, const Point& clawPos, bool clawGrounded)
{
    m_BubbleMs += msDiff;
    const Point pos = m_pPositionComponent->GetPosition();
    const int side = pos.x < clawPos.x ? -1 : 1;

    // Hover by Claw while he is in the air; once he stands, head for a spot
    // beside him and pop there.
    const Point goal = clawGrounded ? FindSpotBeside(clawPos, side) :
        Point(clawPos.x + side * BUBBLE_HOVER_X, clawPos.y + BUBBLE_HOVER_Y);
    const Point d = goal - pos;
    const double dist = sqrt(d.x * d.x + d.y * d.y);
    if (clawGrounded && m_BubbleMs >= BUBBLE_MIN_MS && dist <= BUBBLE_POP_DISTANCE)
    {
        EndBubble(goal);
        return;
    }
    if (dist > 0.5)
    {
        double step = (BUBBLE_BASE_SPEED + dist * BUBBLE_DISTANCE_SPEED) * msDiff;
        if (step > dist) step = dist;
        const Point next(pos.x + d.x * step / dist, pos.y + d.y * step / dist);
        IEventMgr::Get()->VTriggerEvent(IEventDataPtr(new EventData_Teleport_Actor(m_pOwner->GetGUID(), next)));
    }
    VOnDirectionChange(clawPos.x >= pos.x ? Direction_Right : Direction_Left);
}

void RauxControllableComponent::EndBubble(const Point& spot)
{
    g_pApp->GetGameLogic()->VGetGamePhysics()->VActivate(m_pOwner->GetGUID());
    m_Bubble = Coop().bubble = false;
    m_pRenderComponent->SetAlpha(255);
    Rejoin(spot, false);
    m_pHealthComponent->SetInvulnerable(true);
    m_InvulnerableMs = BUBBLE_POP_INVULNERABILITY_MS;
    ScarletVoice::Say(ScarletVoice::Line_CoopPop, 50);
    Point at = spot; // Point::ToString is not const
    LOG("[COOP] Scarlet bubble popped at " + at.ToString());
}

void RauxControllableComponent::UpdateCoop(uint32 msDiff)
{
    auto& team = Coop();
    if (!team.ready) return;
    if (m_InvulnerableMs > 0 || m_State == RauxState_Dying || m_Bubble) m_pHealthComponent->SetInvulnerable(true);
    team.position = m_pPositionComponent->GetPosition();
    if (team.reviveMs > 0)
    {
        team.reviveMs -= (int)msDiff;
        if (team.reviveMs < 0) team.reviveMs = 0;
    }
    auto claw = g_pApp->GetGameLogic()->GetClawActor();
    if (!claw)
    {
        team.cameraFocusValid = false;
        return;
    }
    auto hp = MakeStrongPtr(claw->GetComponent<HealthComponent>());
    const bool clawAlive = hp && hp->GetHealth() > 0;
    const Point target = claw->GetPositionComponent()->GetPosition();
    auto clawPhysics = claw->GetPhysicsComponent();
    const bool clawGrounded = clawPhysics->IsOnGround();
    UpdateCameraFocus(target, clawGrounded || clawPhysics->IsClimbing(), clawAlive);
    // While Claw dies and respawns the game moves him; everything waits.
    if (!clawAlive) return;

    if (team.initialSpawn && clawGrounded)
    {
        team.initialSpawn = false;
        team.regroup = true;
        // A conversation when one is recorded, her own line otherwise.
        if (!ScarletVoice::Converse(ScarletVoice::Duo_LevelStart, ScarletVoice::Speaker_Any, 100, 800))
            ScarletVoice::Say(ScarletVoice::Line_CoopLevelStart, 100, 800);
    }

    const bool dead = m_State == RauxState_Dying;
    UpdateConversations(msDiff, claw.get());

    // A cut (level start, warp, Claw's death, boss intro): straight to his
    // side once he stands, bubble or not.
    if (team.regroup && team.reviveMs == 0 && clawGrounded)
    {
        const Point spot = FindSpotBeside(target, -1);
        if (m_Bubble) EndBubble(spot);
        else Rejoin(spot, dead);
        VOnDirectionChange(spot.x <= target.x ? Direction_Right : Direction_Left);
        return;
    }

    // Down: once the revive delay is over she comes back in a bubble.
    if (dead)
    {
        if (team.reviveMs == 0) StartBubble("revive", true);
        return;
    }

    if (m_Bubble)
    {
        UpdateBubble(msDiff, target, clawGrounded);
        return;
    }

    // Left behind outside the shared view for too long: bubble.
    if (auto pHumanView = g_pApp->GetHumanView())
    {
        if (auto pCamera = pHumanView->GetCamera())
        {
            const SDL_Rect view = pCamera->GetCameraRect();
            const Point& p = team.position;
            const bool outside =
                p.x < view.x - OFFSCREEN_TOLERANCE_X || p.x > view.x + view.w + OFFSCREEN_TOLERANCE_X ||
                p.y < view.y - OFFSCREEN_TOLERANCE_Y || p.y > view.y + view.h + OFFSCREEN_TOLERANCE_Y;
            m_SeparatedMs = outside ? m_SeparatedMs + msDiff : 0;
            if (m_SeparatedMs >= OFFSCREEN_BUBBLE_MS) StartBubble("off-screen", false);
        }
    }
}

void RauxControllableComponent::VUpdate(uint32 msDiff)
{
    // Only Scarlet talks; Le Rauxe in the PvP arena stays as he was.
    if (!m_ScarletFrames.empty()) ScarletVoice::Update();
    if (m_State == RauxState_TakingDamage && !m_ScarletFrames.empty() &&
        m_LastPoseState == RauxState_TakingDamage && m_PoseMs >= 350)
        ReturnToPhysicsState();
    if (m_InvulnerableMs > 0)
    {
        m_InvulnerableMs -= msDiff;
        if (m_InvulnerableMs <= 0)
        {
            m_InvulnerableMs = 0;
            m_pHealthComponent->SetInvulnerable(Coop().enabled && Coop().powerup == PowerupType_Invulnerability);
        }
    }

    if (Coop().enabled)
    {
        // Tick in simulation time even with magic or dynamite equipped.
        if (Coop().knives < CoopSession::KnifeCapacity)
        {
            Coop().knifeRefillMs += msDiff;
            while (Coop().knifeRefillMs >= KnifeIntervalMs && Coop().knives < CoopSession::KnifeCapacity)
            {
                ++Coop().knives;
                Coop().knifeRefillMs -= KnifeIntervalMs;
            }
            if (Coop().knives == CoopSession::KnifeCapacity) Coop().knifeRefillMs = 0;
        }
        if (Coop().weapon == AmmoType_Pistol) Coop().ammo = Coop().knives;
        if (m_State != RauxState_Attacking) Coop().charging = false;
        UpdateCoop(msDiff);
    }

    if (m_RoundResetMs > 0)
    {
        m_RoundResetMs -= msDiff;
        if (m_RoundResetMs <= 0)
        {
            m_RoundResetMs = 0;
            ResetRound();
        }
    }

    if (m_State == RauxState_Attacking)
    {
        if (const ScarletMove* move = GetMove(m_AttackAnim))
        {
            m_AttackMs += msDiff;
            if (!m_bAttackHitDone && m_AttackMs >= move->hitMs) SpawnAttackDamage();
            if (m_AttackMs >= move->endMs) ReturnToPhysicsState();
        }
    }
    ReadInput(msDiff);
    UpdateScarlet(msDiff);
}

int RauxControllableComponent::StandingPose(uint32 msDiff)
{
    if (m_DownHeld || m_Ducked) return 42;
    const auto* options = g_pApp->GetGlobalOptions();
    const uint32 lookDelay = options->startLookUpOrDownTime;
    if (m_LookMs > lookDelay) return m_LookMs < lookDelay + 100 ? 50 : 51;

    double left, right;
    const double width = m_pPhysicsComponent->GetBodyWidth();
    if (width > 0 && m_pPhysicsComponent->IsOnGround() &&
        m_pPhysicsComponent->GetGroundExtent(left, right))
    {
        const double x = m_pPositionComponent->GetX();
        const double l = x - width / 2, r = x + width / 2;
        const double support = (r < right ? r : right) - (l > left ? l : left);
        if (support < width * (m_EdgeMs ? 0.75 : 0.55))
        {
            static const int edge[] = {62,63,64,65,64,63,62,63};
            m_EdgeMs += msDiff;
            return edge[(m_EdgeMs / 65) % 8];
        }
    }
    m_EdgeMs = 0;
    static const int stand[] = {0,1,2,3,3,2,1,0};
    static const Pose idle[] = {{500,0},{700,66},{1700,67},{1900,66},{1900,1},{1900,2},{2900,68},{3250,66},{3550,67},{3800,68},{4070,69},{4270,67},{4520,66},{4670,67},{4870,68},{5020,69},{5220,68},{5370,67},{5570,66},{5720,67},{7520,69},{7620,68},{7820,67},{7920,66},{8420,0}};
    const uint32 wait = options->idleSoundQuoteIntervalMs;
    const uint32 elapsed = m_PoseMs % (wait + idle[sizeof(idle) / sizeof(idle[0]) - 1].end);
    return elapsed < wait ? stand[(elapsed / 110) % 8] : PoseAt(idle, elapsed - wait);
}

void RauxControllableComponent::UpdateScarlet(uint32 msDiff)
{
    if (m_ScarletFrames.empty()) return;
    m_PoseMs = (m_State == m_LastPoseState) ? m_PoseMs + msDiff : 0;
    m_LastPoseState = m_State;

    if (m_State != RauxState_Standing) m_EdgeMs = 0;
    if (m_State != RauxState_Walking) m_StepFrame = -1;
    // Match CLAW/ANIS/WALK.ANI: two five-frame steps, 80 ms per frame.
    // Keep the existing jump and combat frame IDs (8 through 15).
    static const int run[] = { 4, 5, 6, 7, 16, 17, 18, 19, 20, 21 };
    int frame = 0;
    switch (m_State)
    {
        case RauxState_Standing: frame = StandingPose(msDiff); break;
        case RauxState_Walking:
        {
            const int step = (int)((m_PoseMs / 80) % 10);
            frame = run[step];
            // Feet touch down where WALK.ANI has its sounds: frames 4 and 9.
            if (step != m_StepFrame && (step == 4 || step == 9))
                PlayEffect(step == 4 ? SFX_LEFT_FOOT : SFX_RIGHT_FOOT, m_pPositionComponent->GetPosition());
            m_StepFrame = step;
            break;
        }
        case RauxState_Jumping:
        {
            static const int rise[] = {54,55,56,8,57,56,57,8,57};
            frame = m_PoseMs < 495 ? rise[m_PoseMs / 55] : ((m_PoseMs - 495) / 80 % 2 ? 57 : 56);
            break;
        }
        case RauxState_Falling:
            frame = m_pPhysicsComponent->GetFallHeight() > g_pApp->GetGlobalOptions()->clawMinFallHeight
                ? 57 : PoseAt(fallFrames, m_PoseMs);
            break;
        case RauxState_Blocking:
            frame = m_pAnimationComponent->GetCurrentAnimationName() == "blocklow" ? 11 : 10;
            break;
        case RauxState_Attacking:
            if (m_AttackAnim == "ranged") frame = m_ShotFrame;
            else if (m_AttackAnim == "kick") frame = PoseAt(kickFrames, m_AttackMs);
            else if (m_AttackAnim == "punch") frame = PoseAt(punchFrames, m_AttackMs);
            else if (m_AttackAnim == "thrust") frame = PoseAt(thrustFrames, m_AttackMs);
            else if (m_AttackAnim == "slash") frame = PoseAt(slashFrames, m_AttackMs);
            else if (m_AttackAnim == "duckslash") frame = PoseAt(duckFrames, m_AttackMs);
            else if (m_AttackAnim == "airslash") frame = PoseAt(airFrames, m_AttackMs);
            else frame = m_bAttackHitDone ? 13 : 12;
            break;
        case RauxState_TakingDamage: frame = m_PoseMs < 150 ? 14 : 53; break;
        case RauxState_Dying: frame = m_PoseMs < 140 ? 14 : 15; break;
    }
    if (m_LandingMs && m_State == RauxState_Standing && !m_DownHeld)
    {
        frame = m_LandingMs > 300 ? 52 : 53;
        m_LandingMs = msDiff >= m_LandingMs ? 0 : m_LandingMs - msDiff;
    }
    // In the bubble: the top of the jump, swaying between its two frames.
    if (m_Bubble) frame = (m_BubbleMs / 240) % 2 ? 57 : 56;
    else m_LandingMs = 0;
    // Keep spinning across the apex. Attacks and hits interrupt the flip.
    if (m_State != RauxState_Jumping && m_State != RauxState_Falling) m_Flipping = false;
    int angle = 0;
    bool mirror = m_Direction == Direction_Right;
    if (m_Flipping)
    {
        ScarletFlipPose(m_FlipMs, m_Backflip, frame, angle);
        mirror = m_FlipRight;
        m_FlipMs += msDiff;
        if (m_FlipMs >= ScarletFlipDuration) m_Flipping = false;
    }
    if (m_OnRope || IsClimbing())
    {
        static const int climb[] = {86,86,87,87,88,88,88,88,87,87,86,86};
        static const int top[] = {86,87,88,89,89,53,0};
        if (m_OnRope) frame = 90 + (m_TraversalMs / 75) % 4;
        else if (m_ClimbTop)
        {
            const int step = m_TraversalMs < 385 ? m_TraversalMs / 55 : 6;
            frame = top[m_ClimbUp ? step : 6 - step];
        }
        else
        {
            const int step = (m_TraversalMs / 35) % 12;
            frame = climb[m_ClimbUp ? step : (step + 6) % 12];
        }
        if (m_OnRope || !m_ClimbPaused) m_TraversalMs += msDiff;
        m_Flipping = false;
        angle = 0;
    }
    else m_TraversalMs = 0;
    if ((size_t)frame >= m_ScarletFrames.size())
    {
        LOG_ERROR("Missing Scarlet pose " + ToStr(frame));
        frame = 0;
    }
    m_pRenderComponent->SetMirrored(mirror);
    m_pRenderComponent->SetPoseOverride(m_ScarletFrames[frame], angle);
}

// Magic and dynamite live on Claw so checkpoints and the existing pickup logic
// stay authoritative. Never change his selected weapon when Scarlet fires.
void RauxControllableComponent::UpdateRanged(uint32 msDiff, bool pressed, bool held, bool cycle)
{
    auto leader = g_pApp->GetGameLogic()->GetClawActor();
    if (!leader) return;
    auto ammo = MakeStrongPtr(leader->GetComponent<AmmoComponent>());
    if (!ammo) return;
    auto& team = Coop();
    if (cycle && m_State != RauxState_Attacking)
        team.weapon = (team.weapon + 1) % AmmoType_Max;
    const auto type = static_cast<AmmoType>(team.weapon);
    const bool knife = type == AmmoType_Pistol;
    team.ammo = knife ? team.knives : ammo->GetRemainingAmmo(type);
    if (knife && !team.knives && m_State != RauxState_Attacking) return;

    if (pressed && m_State != RauxState_Attacking)
    {
        m_ShotAir = m_bAirAttack = m_pPhysicsComponent->IsInAir();
        m_ShotLow = !m_ShotAir && m_DownHeld;
        m_State = RauxState_Attacking;
        m_AttackAnim = "ranged";
        m_bAttackHitDone = false;
        m_AttackMs = m_ChargeMs = 0;
        team.charging = type == AmmoType_Dynamite && !m_ShotAir && team.ammo > 0;
        m_pAnimationComponent->SetAnimation("idle");
    }
    else if (m_State != RauxState_Attacking || m_AttackAnim != "ranged") return;
    else m_AttackMs += msDiff;

    if (team.charging)
    {
        if (m_ChargeMs < 2000) m_ChargeMs += msDiff;
        m_ShotFrame = m_ShotLow ? 97 : (m_ChargeMs < 225 ? 94 : 95);
        if (held) return;
        team.charging = false;
        m_AttackMs = 0;
    }

    const uint32 hit = type == AmmoType_Pistol ? (m_ShotLow ? 275 : m_ShotAir ? 50 : 150) :
        type == AmmoType_Magic ? (m_ShotLow ? 200 : m_ShotAir ? 50 : 175) : 0;
    const uint32 end = type == AmmoType_Pistol ? (m_ShotLow ? 825 : m_ShotAir ? 275 : 650) :
        type == AmmoType_Magic ? (m_ShotLow ? 400 : m_ShotAir ? 350 : 425) :
        (m_ShotLow ? 200 : m_ShotAir ? 160 : 275);
    if (!m_bAttackHitDone && m_AttackMs >= hit)
    {
        m_bAttackHitDone = true;
        // Recheck at contact: the other player could have used the last round.
        if (team.ammo > 0)
        {
            Point impulse(0,0);
            if (type == AmmoType_Dynamite)
            {
                const double power = 2.0 + 8.0 * m_ChargeMs / 2000.0;
                impulse = m_ShotAir ? Point(3.2,0) : Point(power, -power);
            }
            const Point offset(m_Direction == Direction_Left ? -50 : 50, m_ShotLow ? 20 : -20);
            if (knife)
                ActorTemplates::CreateScarletKnife(m_Direction,
                    m_pPositionComponent->GetPosition() + offset, m_pOwner->GetGUID());
            else ActorTemplates::CreateClawProjectile(type, m_Direction,
                m_pPositionComponent->GetPosition() + offset, m_pOwner->GetGUID(), impulse);
            PlayEffect(knife ? SFX_SWORD : type == AmmoType_Magic ? SFX_MAGIC : SFX_DYNAMITE,
                m_pPositionComponent->GetPosition());
            if (!g_pApp->GetGameCheats()->clawInfiniteAmmo)
            {
                if (knife) --team.knives;
                else ammo->AddAmmo(type, -1);
            }
            team.ammo = knife ? team.knives : ammo->GetRemainingAmmo(type);
            LOG("[COOP] Scarlet fired " + ToStr(team.weapon) + ", remaining " + ToStr(team.ammo));
            // The chances Claw has (ControllableComponent::OnFire): a third
            // of the standing shots, dynamite a third of that.
            if (!m_ShotLow && !m_ShotAir)
            {
                if (type == AmmoType_Magic) ScarletVoice::Say(ScarletVoice::Line_Magic, 33);
                else if (!knife) ScarletVoice::Say(ScarletVoice::Line_Dynamite, 11);
            }
        }
        else
        {
            m_ShotFrame = m_ShotLow ? 74 : m_ShotAir ? 78 : 70;
            // Claw's EMPTYDYNAMITE animation has no sound either.
            if (type == AmmoType_Magic)
                PlayEffect(SFX_EMPTY_MAGIC,
                    m_pPositionComponent->GetPosition());
            ScarletVoice::Say(ScarletVoice::Line_Refuse, 50);
            ReturnToPhysicsState();
            return;
        }
    }

    if (type == AmmoType_Pistol)
    {
        // Hold the extended arm for 145 ms so the release reads even in a jump.
        const bool release = m_AttackMs >= hit && m_AttackMs < hit + 145;
        m_ShotFrame = m_ShotAir ? (release ? 98 : 46) :
            m_ShotLow ? (release ? 45 : 22) : (release ? 96 : 26);
    }
    else if (type == AmmoType_Magic)
        m_ShotFrame = m_AttackMs < hit ? (m_ShotLow ? 74 : m_ShotAir ? 78 : 82) :
            (m_ShotLow ? 84 : m_ShotAir ? 85 : 83);
    else m_ShotFrame = m_ShotAir ? 98 : m_ShotLow ? 45 : 96;
    if (m_AttackMs >= end) ReturnToPhysicsState();
}

void RauxControllableComponent::ReadInput(uint32 msDiff)
{
    // Allow a short neutral stick crossing, but never count aerial steering.
    m_RunLeftMs = msDiff >= m_RunLeftMs ? 0 : m_RunLeftMs - msDiff;
    m_RunRightMs = msDiff >= m_RunRightMs ? 0 : m_RunRightMs - msDiff;
    m_JumpInputX = 0;
    GamepadState pad = Gamepad::Read(0);
    if (Coop().enabled)
    {
        Coop().connected = pad.bConnected;
        // Back: float to Claw in a bubble (COOP.md, "Bubble").
        if (pad.bRegroupPressed && Coop().ready && !m_Bubble && m_State != RauxState_Dying)
            StartBubble("button", false);
        if (Coop().bossIntro) pad = GamepadState();
        if (m_Bubble)
        {
            m_pPhysicsComponent->SetCurrentSpeed(Point(0, 0));
            return;
        }

        // Idle line: the pad is plugged in but left alone while she stands,
        // as long as Claw waits for his (idleSoundQuoteIntervalMs, 15 s).
        const bool bAnyInput = pad.moveX || pad.moveY || pad.bJump || pad.bAttack ||
            pad.bStab || pad.bBlock || pad.bNextWeapon || pad.bRegroup;
        if (!pad.bConnected || bAnyInput || m_State != RauxState_Standing || m_ScarletFrames.empty())
        {
            m_IdleMs = 0;
        }
        else if ((m_IdleMs += msDiff) > g_pApp->GetGlobalOptions()->idleSoundQuoteIntervalMs)
        {
            m_IdleMs = 0;
            // Every other time in co-op she gets Claw talking instead.
            if (!ScarletVoice::Converse(ScarletVoice::Duo_IdleBanter, ScarletVoice::Speaker_Scarlet, 50))
                ScarletVoice::Say(ScarletVoice::Line_Idle);
        }
    }

    if (m_State == RauxState_Dying || m_State == RauxState_TakingDamage)
    {
        m_pPhysicsComponent->SetCurrentSpeed(Point(0, 0));
        return;
    }

    const bool bOnGround = !m_pPhysicsComponent->IsInAir();

    if (!m_ScarletFrames.empty())
    {
        m_DownHeld = bOnGround && pad.moveY > 0 && !pad.bBlock;
        m_LookMs = bOnGround && pad.moveY < 0 && !pad.moveX && !pad.bBlock &&
            m_State == RauxState_Standing ? m_LookMs + msDiff : 0;
        if (pad.moveY && !pad.bBlock && !m_OnRope && m_State != RauxState_Attacking &&
            m_State != RauxState_Blocking)
            m_pPhysicsComponent->RequestClimb(Point(0, 5 * pad.moveY));
        else if (CanDuckDuringAttack())
            m_pPhysicsComponent->RequestClimb(Point(0, 5));
        if (IsClimbing() || m_OnRope)
        {
            m_DownHeld = false;
            m_LookMs = 0;
            m_pPhysicsComponent->SetCurrentSpeed(Point(0, pad.bJump ? -MOVE_SPEED * msDiff : 0));
            return;
        }
        if (m_DownHeld && pad.moveX) VOnDirectionChange(pad.moveX < 0 ? Direction_Left : Direction_Right);
    }

    // Blocking is held, not pressed, and only on the ground. Holding down as
    // well lowers the guard.
    if (pad.bBlock && bOnGround && m_State != RauxState_Attacking)
    {
        m_State = RauxState_Blocking;
        m_pAnimationComponent->SetAnimation(pad.moveY > 0 ? "blocklow" : "blockhigh");
        if (pad.moveX != 0)
        {
            VOnDirectionChange(pad.moveX < 0 ? Direction_Left : Direction_Right);
        }
        m_pPhysicsComponent->SetCurrentSpeed(Point(0, 0));
        return;
    }
    else if (m_State == RauxState_Blocking)
    {
        ReturnToPhysicsState();
    }

    if (Coop().enabled && !m_ScarletFrames.empty())
        UpdateRanged(msDiff, pad.bStabPressed, pad.bStab, pad.bNextWeaponPressed);

    // In PvP only Le Rauxe uses Y.
    if (m_ScarletFrames.empty() && pad.bStabPressed)
    {
        StartAttack("stab");
    }
    else if (pad.bAttackPressed)
    {
        OnAttack();
    }

    if (!m_ScarletFrames.empty() && bOnGround && !m_DownHeld)
    {
        // Roughly two 80 ms running poses to reverse and press jump.
        constexpr uint32 turnWindowMs = 150;
        if (m_State == RauxState_Walking)
        {
            const double vx = m_pPhysicsComponent->GetVelocity().x;
            if (vx < 0) m_RunLeftMs = turnWindowMs;
            if (vx > 0) m_RunRightMs = turnWindowMs;
        }
        if (pad.bJump) m_JumpInputX = pad.moveX;
    }
    Point move(0, 0);
    move.x = pad.moveX * MOVE_SPEED * (float)msDiff;
    if (pad.bJump && !m_DownHeld)
    {
        move.y = -MOVE_SPEED * (float)msDiff;
    }
    m_pPhysicsComponent->SetCurrentSpeed(move);
}

//---------------------------------------------------------------------------------------------------------------------
// Physics callbacks
//---------------------------------------------------------------------------------------------------------------------

bool RauxControllableComponent::IsClimbing()
{
    return m_pPhysicsComponent && m_pPhysicsComponent->IsClimbing();
}

void RauxControllableComponent::VOnClimb(bool up, bool top)
{
    if (m_ClimbTop != top || m_ClimbUp != up) m_TraversalMs = 0;
    m_ClimbTop = top;
    m_ClimbUp = up;
    m_ClimbPaused = false;
    m_Ducked = false;
}

void RauxControllableComponent::VOnAttachedToRope()
{
    m_OnRope = true;
    m_TraversalMs = 0;
    m_State = RauxState_Standing;
    m_pPhysicsComponent->SetGravityScale(0.0f);
    m_pPhysicsComponent->OnAttachedToRope();
}

void RauxControllableComponent::VDetachFromRope()
{
    if (!m_OnRope) return;
    m_OnRope = false;
    m_pPhysicsComponent->RestoreGravityScale();
    m_pPhysicsComponent->OnDetachedFromRope();
    ReturnToPhysicsState();
}

void RauxControllableComponent::VOnStartFalling()
{
    // Inside the bubble the body is switched off; contact changes it
    // reports are not real falls or landings.
    if (m_Bubble) return;
    if (m_State == RauxState_Attacking || m_State == RauxState_Dying || m_State == RauxState_TakingDamage)
    {
        return;
    }

    m_pAnimationComponent->SetAnimation("fall");
    m_State = RauxState_Falling;
}

void RauxControllableComponent::VOnLandOnGround(float fromHeight)
{
    // Inside the bubble the body is switched off; contact changes it
    // reports are not real falls or landings.
    if (m_Bubble) return;
    if (m_State == RauxState_Dying || m_State == RauxState_TakingDamage)
    {
        return;
    }

    if (!m_ScarletFrames.empty() && fromHeight > g_pApp->GetGlobalOptions()->clawMinFallHeight)
    {
        m_LandingMs = 400;
        PlayEffect(SFX_LAND, m_pPositionComponent->GetPosition());
    }
    else if (!m_ScarletFrames.empty())
        PlayEffect(SFX_LEFT_FOOT, m_pPositionComponent->GetPosition(), SHORT_LANDING_VOLUME);

    // A swing started in the air carries on to its end on the ground.
    if (m_State == RauxState_Attacking)
    {
        m_bAirAttack = false;
        return;
    }

    m_pAnimationComponent->SetAnimation("idle");
    m_State = RauxState_Standing;
}

void RauxControllableComponent::VOnStartJumping()
{
    // Inside the bubble the body is switched off; contact changes it
    // reports are not real falls or landings.
    if (m_Bubble) return;
    if (m_State == RauxState_Attacking || m_State == RauxState_Dying || m_State == RauxState_TakingDamage)
    {
        return;
    }

    if (!m_ScarletFrames.empty() && m_State != RauxState_Jumping)
    {
        m_Backflip = (m_JumpInputX > 0 && m_RunLeftMs) || (m_JumpInputX < 0 && m_RunRightMs);
        m_Flipping = (++m_JumpCount % 4 == 0) || m_Backflip;
        m_FlipRight = m_JumpInputX ? m_JumpInputX > 0 : m_Direction == Direction_Right;
        m_RunLeftMs = m_RunRightMs = 0;
        if (m_Flipping)
            LOG(std::string("[SCARLET] ") + (m_Backflip ? "Backflip" : "Front flip") + (m_FlipRight ? " right" : " left"));
        m_FlipMs = 0;
    }
    m_pAnimationComponent->SetAnimation("jump");
    m_State = RauxState_Jumping;
}

bool RauxControllableComponent::VOnDirectionChange(Direction direction)
{
    if (m_State == RauxState_Dying)
    {
        return false;
    }

    m_Direction = direction;
    m_pRenderComponent->SetMirrored(m_Flipping ? m_FlipRight : direction == Direction_Right);
    return true;
}

void RauxControllableComponent::VOnStopMoving()
{
    // Inside the bubble the body is switched off; contact changes it
    // reports are not real falls or landings.
    if (m_Bubble) return;
    if (m_State == RauxState_Attacking || m_State == RauxState_Blocking ||
        m_State == RauxState_Dying || m_State == RauxState_TakingDamage)
    {
        return;
    }

    m_pAnimationComponent->SetAnimation("idle");
    m_State = RauxState_Standing;
}

void RauxControllableComponent::VOnRun()
{
    // Inside the bubble the body is switched off; contact changes it
    // reports are not real falls or landings.
    if (m_Bubble) return;
    if (m_State == RauxState_Attacking || m_State == RauxState_Blocking ||
        m_State == RauxState_Dying || m_State == RauxState_TakingDamage)
    {
        return;
    }

    m_pAnimationComponent->SetAnimation("fastadvance");
    m_State = RauxState_Walking;
}

double RauxControllableComponent::RunSpeedScale() const
{
    return m_ScarletFrames.empty() ? 1.0 : SCARLET_RUN_SCALE;
}

double RauxControllableComponent::JumpHeightScale() const
{
    return m_ScarletFrames.empty() ? 1.0 : SCARLET_JUMP_SCALE;
}

bool RauxControllableComponent::CanMove()
{
    // A swing in the air keeps its momentum; one on the ground plants him.
    if (m_State == RauxState_Attacking)
    {
        return m_bAirAttack;
    }

    return m_State != RauxState_Blocking &&
        m_State != RauxState_Dying &&
        m_State != RauxState_TakingDamage;
}

//---------------------------------------------------------------------------------------------------------------------
// Attacks
//---------------------------------------------------------------------------------------------------------------------

void RauxControllableComponent::OnAttack()
{
    StartAttack("strike");
}

void RauxControllableComponent::StartAttack(const std::string& animName)
{
    if (m_State == RauxState_Attacking || m_State == RauxState_Blocking ||
        m_State == RauxState_Dying || m_State == RauxState_TakingDamage)
    {
        return;
    }

    m_bAirAttack = m_pPhysicsComponent->IsInAir();
    m_AttackAnim = animName;
    if (!m_ScarletFrames.empty() && m_bAirAttack)
        m_AttackAnim = "airslash";
    else if (!m_ScarletFrames.empty() && m_DownHeld)
        m_AttackAnim = "duckslash";
    else if (!m_ScarletFrames.empty() && animName == "strike")
    {
        // Roll once per accepted standing attack.
        const int roll = rand() % 20;
        if (roll < 8) m_AttackAnim = "slash";
        else if (roll < 13) m_AttackAnim = "thrust";
        else if (roll < 16) m_AttackAnim = "punch";
        else m_AttackAnim = "kick";
    }
    if (Coop().enabled && !m_bAirAttack && !m_DownHeld &&
        (Coop().powerup == PowerupType_FireSword || Coop().powerup == PowerupType_FrostSword ||
         Coop().powerup == PowerupType_LightningSword))
        m_AttackAnim = "slash";
    m_AttackMs = 0;
    m_bAttackHitDone = false;
    m_State = RauxState_Attacking;
    m_pAnimationComponent->SetAnimation(GetMove(m_AttackAnim) ? "idle" : m_AttackAnim);

    // Le Rauxe's own animations (PvP) carry their sounds; Scarlet's moves
    // do not. Blades swish as the swing starts, like Claw's SWIPE frame 0;
    // punch and kick sound on contact (SpawnAttackDamage).
    if (GetMove(m_AttackAnim) && m_AttackAnim != "punch" && m_AttackAnim != "kick")
        PlayEffect(SFX_SWORD, m_pPositionComponent->GetPosition());
    // A magic sword also plays its element on every swing, as for Claw
    // (ClawControllableComponent::OnAttack).
    if (Coop().enabled && GetMove(m_AttackAnim))
    {
        const auto power = Coop().powerup;
        const char* element = power == PowerupType_FireSword ? SOUND_CLAW_FIRE_SWORD :
            power == PowerupType_FrostSword ? SOUND_CLAW_FROST_SWORD :
            power == PowerupType_LightningSword ? SOUND_CLAW_LIGHTNING_SWORD : nullptr;
        if (element) Util::PlaySimpleSound(element);
    }
}

void RauxControllableComponent::SpawnAttackDamage()
{
    m_bAttackHitDone = true;
    UpdateScarlet(0);

    Point areaPosition = m_pPositionComponent->GetPosition();
    const ScarletMove* move = GetMove(m_AttackAnim);
    const int offset = move ? move->offsetX : ATTACK_AREA_OFFSET_X;
    if (m_AttackAnim == "punch") PlayEffect(SFX_PUNCH, m_pPositionComponent->GetPosition());
    else if (m_AttackAnim == "kick") PlayEffect(SFX_KICK, m_pPositionComponent->GetPosition());
    areaPosition.x += (m_Direction == Direction_Left) ? -offset : offset;
    if (move) areaPosition.y += move->offsetY;

    if (Coop().enabled)
    {
        auto power = Coop().powerup;
        if (power == PowerupType_FireSword || power == PowerupType_FrostSword ||
            power == PowerupType_LightningSword)
        {
            auto proto = power == PowerupType_FireSword ? ActorPrototype_FireSwordProjectile :
                power == PowerupType_FrostSword ? ActorPrototype_FrostSwordProjectile : ActorPrototype_LightningSwordProjectile;
            ActorTemplates::CreateActor_Projectile(proto, areaPosition, m_Direction, m_pOwner->GetGUID());
            return;
        }
    }

    ActorTemplates::CreateAreaDamage(
        areaPosition,
        Point(move ? move->width : ATTACK_AREA_WIDTH, ATTACK_AREA_HEIGHT),
        Coop().enabled && Coop().powerup == PowerupType_Catnip ? 100 :
            move ? move->damage : (m_AttackAnim == "stab" ? STAB_DAMAGE : STRIKE_DAMAGE),
        Coop().enabled ? CollisionFlag_ClawAttack : CollisionFlag_EnemyAIAttack,
        "Rectangle",
        DamageType_MeleeAttack,
        m_Direction,
        m_pOwner->GetGUID());
}

void RauxControllableComponent::VOnAnimationFrameChanged(Animation* pAnimation, AnimationFrame* pLastFrame, AnimationFrame* pNewFrame)
{
    const std::string animName = pAnimation->GetName();

    if (m_State == RauxState_Attacking && animName == m_AttackAnim)
    {
        // The frame that carries the sound event is the one where the blade
        // connects; failing that, the middle of the swing.
        const int frameCount = (int)pAnimation->GetAnimFrames().size();
        const bool bIsHitFrame = pNewFrame->hasEvent || ((int)pNewFrame->idx == frameCount / 2);
        if (!m_bAttackHitDone && bIsHitFrame)
        {
            SpawnAttackDamage();
        }

        if (pAnimation->IsAtLastAnimFrame())
        {
            ReturnToPhysicsState();
        }
        return;
    }

    if (m_ScarletFrames.empty() && (animName == "hithigh" || animName == "hitlow") && pAnimation->IsAtLastAnimFrame() &&
        m_State == RauxState_TakingDamage)
    {
        ReturnToPhysicsState();
        return;
    }

    if (animName == "dead" && pAnimation->IsAtLastAnimFrame())
    {
        pAnimation->Pause();
    }
}

void RauxControllableComponent::VOnAnimationLooped(Animation* pAnimation)
{
    if (m_State == RauxState_Attacking && (GetMove(m_AttackAnim) || m_AttackAnim == "ranged")) return;
    if (m_State == RauxState_TakingDamage && !m_ScarletFrames.empty()) return;
    // Safety net for animations short enough to loop before a frame change
    // at their last frame was seen.
    if (m_State == RauxState_Attacking || m_State == RauxState_TakingDamage)
    {
        ReturnToPhysicsState();
    }
}

void RauxControllableComponent::ReturnToPhysicsState()
{
    if (m_State == RauxState_Dying)
    {
        return;
    }

    if (m_pPhysicsComponent->IsFalling())
    {
        m_pAnimationComponent->SetAnimation("fall");
        m_State = RauxState_Falling;
    }
    else if (m_pPhysicsComponent->IsJumping())
    {
        m_pAnimationComponent->SetAnimation("jump");
        m_State = RauxState_Jumping;
    }
    else
    {
        m_pAnimationComponent->SetAnimation("idle");
        m_State = RauxState_Standing;
    }
}

//---------------------------------------------------------------------------------------------------------------------
// Taking hits
//---------------------------------------------------------------------------------------------------------------------

bool RauxControllableComponent::VCanResistDamage(DamageType damageType, Point impactPoint)
{
    if (damageType == DamageType_DeathTile || m_State != RauxState_Blocking)
    {
        return false;
    }

    // Only a guard that faces the blow stops it.
    const double myX = m_pPositionComponent->GetX();
    return (m_Direction == Direction_Left) ? (impactPoint.x <= myX) : (impactPoint.x >= myX);
}

void RauxControllableComponent::VOnResistDamage(DamageType damageType, Point impactPoint)
{
    Util::PlaySimpleSound(RAUX_BLOCK_SOUND);
}

void RauxControllableComponent::VOnHealthChanged(int32 oldHealth, int32 newHealth, DamageType damageType, Point impactPoint, int sourceActorId)
{
    SendHealthToHud();

    if (newHealth <= 0 || newHealth >= oldHealth)
    {
        return;
    }

    LOG("[PVP] Le Rauxe hit: " + ToStr(oldHealth) + " -> " + ToStr(newHealth));

    if (Coop().enabled && !Coop().ready) return;
    m_pAnimationComponent->SetAnimation((rand() % 2) ? "hithigh" : "hitlow");
    VDetachFromRope();
    m_Ducked = m_DownHeld = false;
    m_LookMs = 0;
    m_State = RauxState_TakingDamage;

    m_pHealthComponent->SetInvulnerable(true);
    m_InvulnerableMs = RAUX_INVULNERABILITY_MS;

    ActorTemplates::CreateSingleAnimation(impactPoint, AnimationType_RedHitPoint);
    Util::PlayRandomHitSound();
    if (!m_ScarletFrames.empty()) ScarletVoice::Say(ScarletVoice::Line_Hurt, 60);
}

void RauxControllableComponent::VOnHealthBelowZero(DamageType damageType, int sourceActorId)
{
    if (m_State == RauxState_Dying)
    {
        return;
    }

    VDetachFromRope();
    m_State = RauxState_Dying;
    m_pAnimationComponent->SetAnimation("dead");
    m_pPhysicsComponent->SetCurrentSpeed(Point(0, 0));
    Util::PlaySimpleSound(RAUX_DEATH_SOUND);

    if (Coop().enabled)
    {
        Coop().health = 0;
        Coop().reviveMs = 2500;
        m_pHealthComponent->SetInvulnerable(true);
        ScarletVoice::CancelConversation();
        LOG("[COOP] Scarlet down");
        return;
    }
    PvPState& pvp = GetPvPState();
    pvp.clawWins++;
    LOG("[PVP] Claw wins the round. Claw " + ToStr(pvp.clawWins) + " : " + ToStr(pvp.rauxWins) + " Le Rauxe");

    m_RoundResetMs = ROUND_RESET_DELAY_MS;
}

void RauxControllableComponent::SendHealthToHud()
{
    if (Coop().enabled)
    {
        Coop().health = m_pHealthComponent->GetHealth() > 0 ? m_pHealthComponent->GetHealth() : 0;
        return;
    }
    // The boss health bar under the HUD is his health bar.
    const int maxHealth = 100;
    const int health = (m_pHealthComponent->GetHealth() > 0) ? (int)m_pHealthComponent->GetHealth() : 0;
    IEventMgr::Get()->VQueueEvent(IEventDataPtr(
        new EventData_Boss_Health_Changed((health * 100) / maxHealth, health)));
}

//---------------------------------------------------------------------------------------------------------------------
// Rounds
//---------------------------------------------------------------------------------------------------------------------

void RauxControllableComponent::BossFightEndedDelegate(IEventDataPtr pEvent)
{
    shared_ptr<EventData_Boss_Fight_Ended> pEnded = static_pointer_cast<EventData_Boss_Fight_Ended>(pEvent);
    // After the boss's own death sound.
    if (Coop().enabled && Coop().IsPartner(m_pOwner->GetGUID()) && pEnded->GetIsBossDead())
        ScarletVoice::Converse(ScarletVoice::Duo_BossDown, ScarletVoice::Speaker_Any, 100, 1200);
}

void RauxControllableComponent::UpdateConversations(uint32 msDiff, Actor* pClaw)
{
    if (m_ScarletFrames.empty()) return;

    // partner_low: whoever is still fine opens. Only on the way down, and
    // not for a death (health 0 or less is handled by the death lines).
    const int low = ScarletVoice::LOW_HEALTH;
    auto pClawHealth = MakeStrongPtr(pClaw->GetComponent<HealthComponent>());
    const int clawHealth = pClawHealth ? pClawHealth->GetHealth() : -1;
    const int health = m_pHealthComponent->GetHealth();
    if (m_LastClawHealth >= low && clawHealth > 0 && clawHealth < low)
        ScarletVoice::Converse(ScarletVoice::Duo_PartnerLow, ScarletVoice::Speaker_Scarlet);
    else if (m_LastHealth >= low && health > 0 && health < low && m_State != RauxState_Dying)
        ScarletVoice::Converse(ScarletVoice::Duo_PartnerLow, ScarletVoice::Speaker_Claw);
    m_LastClawHealth = clawHealth;
    m_LastHealth = health;

    // personal_space: both hanging on ropes or climbing ladders this close
    // for a second. Said once until they part.
    const int SHARED_CLIMB_MS = 1000;
    const double SHARED_CLIMB_DX = 64, SHARED_CLIMB_DY = 160;
    auto pClawControl = MakeStrongPtr(pClaw->GetComponent<ClawControllableComponent>());
    const bool clawClimbs = (pClawControl && pClawControl->IsHoldingRope()) || pClaw->GetPhysicsComponent()->IsClimbing();
    const bool climbs = m_OnRope || IsClimbing();
    const Point delta = pClaw->GetPositionComponent()->GetPosition() - m_pPositionComponent->GetPosition();
    if (!clawClimbs || !climbs || std::abs(delta.x) > SHARED_CLIMB_DX || std::abs(delta.y) > SHARED_CLIMB_DY)
        m_SharedClimbMs = 0;
    else if (m_SharedClimbMs >= 0 && (m_SharedClimbMs += (int)msDiff) >= SHARED_CLIMB_MS)
    {
        ScarletVoice::Converse(ScarletVoice::Duo_PersonalSpace);
        m_SharedClimbMs = -1;
    }
}

void RauxControllableComponent::ClawDiedDelegate(IEventDataPtr pEvent)
{
    if (Coop().enabled)
    {
        // ClawGameLogic queues the actual checkpoint teleport after this event.
        Coop().regroup = true;
        Coop().bossIntro = false;
        // After Claw's own death cry, unless the claw_fell conversation
        // (started when he hit the death tile) already covers it.
        if (!ScarletVoice::InConversation())
            ScarletVoice::Say(ScarletVoice::Line_CoopClawDown, 100, 900);
        return;
    }
    // The game puts Claw back at his spawn point with full health on its own;
    // Le Rauxe only has to go back to his corner.
    PvPState& pvp = GetPvPState();
    VDetachFromRope();
    pvp.rauxWins++;
    LOG("[PVP] Le Rauxe wins the round. Claw " + ToStr(pvp.clawWins) + " : " + ToStr(pvp.rauxWins) + " Le Rauxe");

    m_RoundResetMs = 0;
    m_State = RauxState_Standing;

    m_pHealthComponent->SetMaxHealth();
    m_pHealthComponent->SetInvulnerable(false);
    m_InvulnerableMs = 0;
    m_pAnimationComponent->SetAnimation("idle");
    VOnDirectionChange(Direction_Left);

    IEventMgr::Get()->VQueueEvent(IEventDataPtr(
        new EventData_Teleport_Actor(m_pOwner->GetGUID(), pvp.rauxSpawn)));
    SendHealthToHud();
}

void RauxControllableComponent::ResetRound()
{
    PvPState& pvp = GetPvPState();

    m_State = RauxState_Standing;
    m_pHealthComponent->SetMaxHealth();
    m_pHealthComponent->SetInvulnerable(false);
    m_InvulnerableMs = 0;
    m_pAnimationComponent->SetAnimation("idle");
    VOnDirectionChange(Direction_Left);

    IEventMgr::Get()->VQueueEvent(IEventDataPtr(
        new EventData_Teleport_Actor(m_pOwner->GetGUID(), pvp.rauxSpawn)));

    if (StrongActorPtr pClaw = g_pApp->GetGameLogic()->GetClawActor())
    {
        IEventMgr::Get()->VQueueEvent(IEventDataPtr(
            new EventData_Modify_Player_Stat(pClaw->GetGUID(), PlayerStat_Health, 1000, true)));
        IEventMgr::Get()->VQueueEvent(IEventDataPtr(
            new EventData_Teleport_Actor(pClaw->GetGUID(), pvp.clawSpawn)));
    }

    SendHealthToHud();
}
