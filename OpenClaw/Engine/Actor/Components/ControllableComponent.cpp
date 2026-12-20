#include "ControllableComponent.h"
#include "../../GameApp/Solo.h"
#include "../../Graphics2D/Image.h"
#include "ScarletFlip.h"
#include <SDL2/SDL_image.h>
#include "../../GameApp/ScarletVoice.h"
#include "../../GameApp/Coop.h"
#include "../../Events/Events.h"
#include "../../Events/EventMgr.h"
#include "AnimationComponent.h"
#include "PhysicsComponent.h"
#include "RenderComponent.h"
#include "PositionComponent.h"
#include "../ActorTemplates.h"
#include "ControllerComponents/AmmoComponent.h"
#include "ControllerComponents/PowerupComponent.h"
#include "ControllerComponents/HealthComponent.h"
#include "ControllerComponents/LifeComponent.h"
#include "FollowableComponent.h"

#include "../../GameApp/BaseGameApp.h"
#include "../../GameApp/BaseGameLogic.h"
#include "../../UserInterface/HumanView.h"
#include "../../Scene/SceneNodes.h"

#include "../../Util/ClawLevelUtil.h"

const char* ControllableComponent::g_Name = "ControllableComponent";
const char* ClawControllableComponent::g_Name = "ClawControllableComponent";

ControllableComponent::ControllableComponent()
    :
    m_Active(false),
    m_DuckingTime(0),
    m_LookingUpTime(0),
    m_FrozenTime(0),
    m_bFrozen(false),
    m_MaxJumpHeight(0)
{ }

bool ControllableComponent::VInit(TiXmlElement* data)
{
    assert(data != NULL);

    if (TiXmlElement* isActiveElement = data->FirstChildElement("IsActive"))
    {
        m_Active = std::string(isActiveElement->GetText()) == "true";
    }
    else
    {
        m_Active = false;
    }

    return VInitDelegate(data);
}

void ControllableComponent::VPostInit()
{
    shared_ptr<PhysicsComponent> pPhysicsComponent = m_pOwner->GetPhysicsComponent();
    if (pPhysicsComponent)
    {
        pPhysicsComponent->SetControllableComponent(this);
    }

    if (m_Active)
    {
        shared_ptr<EventData_Attach_Actor> pEvent(new EventData_Attach_Actor(m_pOwner->GetGUID()));
        IEventMgr::Get()->VTriggerEvent(pEvent);
    }
}

TiXmlElement* ControllableComponent::VGenerateXml()
{
    TiXmlElement* baseElement = new TiXmlElement(VGetName());

    //

    return baseElement;
}

//=====================================================================================================================

ClawControllableComponent::ClawControllableComponent()
{
    m_pClawAnimationComponent = NULL;
    m_pRenderComponent = NULL;
    m_State = ClawState_None;
    m_LastState = ClawState_None;
    m_Direction = Direction_Right;
    m_IdleTime = 0;
    m_TakeDamageDuration = TAKE_DAMAGE_INVULNERABILITY_MS;
    m_TakeDamageTimeLeftMs = 0;
    m_bIsInBossFight = false;
    m_ThrowingTime = 0;
    m_AttackLockMs = 0;
    m_AttackCooldownMs = 0;

    IEventMgr::Get()->VAddListener(MakeDelegate(this, &ClawControllableComponent::BossFightStartedDelegate), EventData_Boss_Fight_Started::sk_EventType);
    IEventMgr::Get()->VAddListener(MakeDelegate(this, &ClawControllableComponent::BossFightEndedDelegate), EventData_Boss_Fight_Ended::sk_EventType);
}

ClawControllableComponent::~ClawControllableComponent()
{
    IEventMgr::Get()->VRemoveListener(MakeDelegate(this, &ClawControllableComponent::BossFightStartedDelegate), EventData_Boss_Fight_Started::sk_EventType);
    IEventMgr::Get()->VRemoveListener(MakeDelegate(this, &ClawControllableComponent::BossFightEndedDelegate), EventData_Boss_Fight_Ended::sk_EventType);
}

bool ClawControllableComponent::VInitDelegate(TiXmlElement* data)
{
    return true;
}

// The standard player still owns input, combat events and checkpoints.
// Only the drawing follows Scarlet's pose sheet, indexed by the live ANI frame.
struct SoloScarlet
{
    std::vector<shared_ptr<Image>> frames; // Level-local textures, including lift poses.
    unsigned jumps = 0, flipMs = ScarletFlipDuration; // One turn per fourth jump.
    unsigned leftMs = 0, rightMs = 0; // Recent ground movement for a reversal.
    bool backward = false, facingRight = false; // Facing is held through a turn.

    bool Load()
    {
        for (int i = 0; i <= 101; ++i)
        {
            std::string path = "scarlet-frames/" + ToStr(i) + ".png";
            SDL_Texture* texture = IMG_LoadTexture(g_pApp->GetRenderer(), path.c_str());
            if (!texture)
            {
                LOG_ERROR("[SOLO] Could not load " + path + ", falling back to Claw");
                return false;
            }
            frames.push_back(std::make_shared<Image>(texture));
        }
        ScarletVoice::Reset();
        LOG("[SOLO] Scarlet ready");
        return true;
    }

    void Jump(double input, Direction direction)
    {
        backward = (input > 0 && leftMs) || (input < 0 && rightMs);
        facingRight = input == 0 ? direction == Direction_Right : input > 0;
        flipMs = (++jumps % 4 == 0 || backward) ? 0 : ScarletFlipDuration;
        leftMs = rightMs = 0;
    }

    void Draw(ActorRenderComponent* render, Animation* anim, PhysicsComponent* physics, uint32 ms)
    {
        // Per-frame correspondence from the project animation viewer. The
        // engine, not this table, decides duration and when a hit lands.
        static const std::map<std::string, std::vector<int>> poses = {
            {"swipe", {38,39,40,41,28,29,38}},
            {"duckswipe", {43,44,44,45,42}},
            {"jumpswipe", {46,47,48,49}},
            {"uppercut", {26,27,27,26}},
            {"kick", {22,23,24,24,25,22}},
            {"stand", {0,1,2,3,3,2,1,0}},
            {"walk", {4,5,6,7,16,17,18,19,20,21}},
            {"jump", {54,55,56,8,57,56,57,8,57,56,57,56,57,56,57,56,57,56,57,56,57,56,57,56,57,56,57}},
            {"fall", {58,59,60,61}},
            {"duck", {42}},
            {"lookup", {50,51}},
            {"land", {52,53}},
            {"teeter", {62,63,64,65,64,63,62,63}},
            {"idle", {0,66,67,66,1,2,68,66,67,68,69,67,66,67,68,69,68,67,66,67,69,68,67,66,0}},
            {"damage1", {14,53}},
            {"damage2", {14,53}},
            {"highfall", {57}},
            {"spikedeath", {14,15,15}},
            {"climb", {86,86,87,87,88,88,88,88,87,87,86,86}},
            {"climbdown", {88,88,87,87,86,86,86,86,87,87,88,88}},
            {"topclimb", {86,87,88,89,89,53,0}},
            {"topclimbdown", {0,53,89,89,88,87,86}},
            {"swing", {90,91,92,93}},
            {"pistol", {26,26,26,96,96,26,26,26,0}},
            {"duckpistol", {22,22,22,22,45,45,22,22,22,22,42}},
            {"jumppistol", {46,98,98,46}},
            {"magic", {82,82,83}},
            {"jumpmagic", {78,85,85,78}},
            {"duckmagic", {74,84}},
            {"predynamite", {70,94,94,95,95,95,95}},
            {"postdynamite", {96,0}},
            {"duckpredynamite", {97}},
            {"duckpostdynamite", {45}},
            {"jumpdynamite", {98}},
            {"emptypistol", {70,71,71,71,70,0}},
            {"duckemptypistol", {74,75,75,75,74,42,42}},
            {"emptyjumppistol", {79,78}},
            {"emptymagic", {66,0}},
            {"emptyjumpmagic", {55,56,57,56,55}},
            {"duckemptymagic", {42}},
            {"emptydynamite", {70,66,68,0}},
            {"duckemptydynamite", {42}},
            {"emptyjumpdynamite", {8}},
            {"freeze", {0}},
            {"falldeath", {61,15}},
            {"lift", {99,100}},
            {"lift2", {100}},
            {"liftwalk", {100,101,100,101}},
            {"ducklift", {99,100}},
            {"throw", {100,96}},
            {"climbidle", {87,87}},
            {"powerupswipe", {38,39,40,41,41,28,29,38}},
            {"duckpowerupswipe", {43,44,44,44,45,42}},
            {"jumppowerupswipe", {46,47,47,48,49}},
            {"ninjakick", {22,23,24,24,25,22}},
            {"quickland", {53}},
            {"punch", {26,27,26}},
            {"duckattack", {43,44,45,42}},
        };
        auto name = anim ? anim->GetName() : std::string("stand");
        auto clip = poses.find(name);
        int frame = 0;
        if (clip != poses.end() && anim)
        {
            const auto idx = anim->GetCurrentAnimationFrame()->idx;
            frame = idx < clip->second.size() ? clip->second[idx] : clip->second.back();
        }
        leftMs = ms >= leftMs ? 0 : leftMs - ms;
        rightMs = ms >= rightMs ? 0 : rightMs - ms;
        if (name == "walk" && physics->IsOnGround())
        {
            const double vx = physics->GetVelocity().x;
            if (vx < 0) leftMs = 150; // Same turn window as the partner controller.
            if (vx > 0) rightMs = 150;
        }
        if (name != "jump" && name != "fall") flipMs = ScarletFlipDuration;
        int angle = 0;
        bool mirror = !render->IsMirrored();
        if (flipMs < ScarletFlipDuration)
        {
            ScarletFlipPose(flipMs, backward, frame, angle);
            mirror = facingRight;
            flipMs += ms;
        }
        render->SetSoloPose(frames[frame], mirror, angle);
    }
};

void ClawControllableComponent::VPostInit()
{
    ControllableComponent::VPostInit();

    m_pRenderComponent = MakeStrongPtr(m_pOwner->GetComponent<ActorRenderComponent>(ActorRenderComponent::g_Name)).get();
    m_pClawAnimationComponent = MakeStrongPtr(m_pOwner->GetComponent<AnimationComponent>(AnimationComponent::g_Name)).get();
    m_pPositionComponent = m_pOwner->GetPositionComponent().get();
    m_pAmmoComponent = MakeStrongPtr(m_pOwner->GetComponent<AmmoComponent>(AmmoComponent::g_Name)).get();
    m_pPowerupComponent = MakeStrongPtr(m_pOwner->GetComponent<PowerupComponent>(PowerupComponent::g_Name)).get();
    m_pHealthComponent = MakeStrongPtr(m_pOwner->GetComponent<HealthComponent>(HealthComponent::g_Name)).get();
    m_pExclamationMark = MakeStrongPtr(m_pOwner->GetComponent<FollowableComponent>()).get();
    assert(m_pClawAnimationComponent);
    assert(m_pRenderComponent);
    assert(m_pPositionComponent);
    assert(m_pAmmoComponent);
    assert(m_pPowerupComponent);
    assert(m_pHealthComponent);
    assert(m_pExclamationMark);
    m_pClawAnimationComponent->AddObserver(this);

    auto pHealthComponent = MakeStrongPtr(m_pOwner->GetComponent<HealthComponent>(HealthComponent::g_Name));
    pHealthComponent->AddObserver(this);

    m_pPhysicsComponent = m_pOwner->GetPhysicsComponent().get();
    if (SelectedHero() == SoloHero::Scarlet)
    {
        m_SoloScarlet.reset(new SoloScarlet());
        if (!m_SoloScarlet->Load())
        {
            m_SoloScarlet.reset();
            SelectedHero() = SoloHero::Claw;
        }
        else
        {
            ScarletVoice::SetSpeaker(m_pOwner->GetGUID());
            m_SoloScarlet->Draw(m_pRenderComponent, nullptr, m_pPhysicsComponent, 0);
        }
    }

    // Sounds that play when claw takes some damage
    m_TakeDamageSoundList.push_back(SOUND_CLAW_TAKE_DAMAGE1);
    m_TakeDamageSoundList.push_back(SOUND_CLAW_TAKE_DAMAGE2);
    m_TakeDamageSoundList.push_back(SOUND_CLAW_TAKE_DAMAGE3);
    m_TakeDamageSoundList.push_back(SOUND_CLAW_TAKE_DAMAGE4);

    // Sounds that play when claw is idle for some time
    m_IdleQuoteSoundList.push_back(SOUND_CLAW_IDLE1);
    // "Mirror, mirror..." was left out upstream. In co-op Scarlet has an
    // answer to it (DIALOGUES.md, idle_reply_01), so there it is back.
    if (Coop().enabled) m_IdleQuoteSoundList.push_back(SOUND_CLAW_IDLE2);
    m_IdleQuoteSoundList.push_back(SOUND_CLAW_IDLE3);
    m_IdleQuoteSoundList.push_back(SOUND_CLAW_IDLE4);
    m_IdleQuoteSoundList.push_back(SOUND_CLAW_IDLE5);
    m_IdleQuoteSoundList.push_back(SOUND_CLAW_IDLE6);
    m_IdleQuoteSoundList.push_back(SOUND_CLAW_IDLE7);
    m_IdleQuoteSoundList.push_back(SOUND_CLAW_IDLE8);
    m_IdleQuoteSoundList.push_back(SOUND_CLAW_IDLE9);
    m_IdleQuoteSoundList.push_back(SOUND_CLAW_IDLE10);
    m_IdleQuoteSoundList.push_back(SOUND_CLAW_IDLE11);
    m_IdleQuoteSoundList.push_back(SOUND_CLAW_IDLE12);

    m_pIdleQuotesSequence.reset(new PrimeSearch(m_IdleQuoteSoundList.size()));

    // No existing animation for the top-ladder climb...
    {
        std::vector<AnimationFrame> climbAnimFrames;
        climbAnimFrames.reserve(389 - 383 + 1);
        for (int i = 0, climbImageId = 383; climbImageId <= 389; climbImageId++, i++)
        {
            AnimationFrame frame;
            frame.idx = i;
            frame.imageId = climbImageId;
            frame.imageName = "frame" + ToStr(climbImageId);
            frame.duration = 55;
            climbAnimFrames.push_back(frame);
        }
        std::shared_ptr<Animation> pClimbAnim = Animation::CreateAnimation(climbAnimFrames, "topclimb", m_pClawAnimationComponent);
        assert(pClimbAnim);
        DO_AND_CHECK(m_pClawAnimationComponent->AddAnimation("topclimb", pClimbAnim));
    }

    {
        std::vector<AnimationFrame> climbAnimFrames;
        climbAnimFrames.reserve(389 - 383 + 1);
        for (int i = 0, climbImageId = 389; climbImageId >= 383; climbImageId--, i++)
        {
            AnimationFrame frame;
            frame.idx = i;
            frame.imageId = climbImageId;
            frame.imageName = "frame" + ToStr(climbImageId);
            frame.duration = 55;
            climbAnimFrames.push_back(frame);
        }
        std::shared_ptr<Animation> pClimbAnim = Animation::CreateAnimation(climbAnimFrames, "topclimbdown", m_pClawAnimationComponent);
        assert(pClimbAnim);
        DO_AND_CHECK(m_pClawAnimationComponent->AddAnimation("topclimbdown", pClimbAnim));
    }

    {
        AnimationFrame frame;
        frame.idx = 0;
        frame.imageId = 100;
        frame.imageName = "frame100";
        frame.duration = 500;
        std::vector<AnimationFrame> freezeAnimFrames = {frame};

        std::shared_ptr<Animation> pFreezeAnim = Animation::CreateAnimation(freezeAnimFrames, "freeze", m_pClawAnimationComponent);
        assert(pFreezeAnim);
        DO_AND_CHECK(m_pClawAnimationComponent->AddAnimation("freeze", pFreezeAnim));
    }

    {
        AnimationFrame frame;
        frame.idx = 0;
        frame.imageId = 401;
        frame.imageName = "frame401";
        frame.duration = 2000;
        std::vector<AnimationFrame> highFallAnimFrames = {frame};

        std::shared_ptr<Animation> pHighFallAnim = Animation::CreateAnimation(highFallAnimFrames, "highfall", m_pClawAnimationComponent);
        assert(pHighFallAnim);
        DO_AND_CHECK(m_pClawAnimationComponent->AddAnimation("highfall", pHighFallAnim));
    }
}

void ClawControllableComponent::VPostPostInit()
{
    // So that Claw can attach to rope
    ActorFixtureDef fixtureDef;
    fixtureDef.collisionShape = "Rectangle";
    fixtureDef.fixtureType = FixtureType_RopeSensor;
    fixtureDef.size = Point(25, 25);
    fixtureDef.collisionMask = CollisionFlag_Rope;
    fixtureDef.collisionFlag = CollisionFlag_RopeSensor;
    fixtureDef.isSensor = true;

    g_pApp->GetGameLogic()->VGetGamePhysics()->VAddActorFixtureToBody(m_pOwner->GetGUID(), &fixtureDef);
}

void ClawControllableComponent::UpdateTeeterState()
{
    // Standing still on the ground only. Teetering must not fight a jump, an
    // attack or a death animation.
    const bool canTeeter =
        ((m_State == ClawState_Standing) || (m_State == ClawState_Idle) || m_bIsTeetering) &&
        m_pPhysicsComponent->IsOnGround() &&
        !m_bFrozen;

    bool isOverEdge = false;

    if (canTeeter)
    {
        double groundLeft = 0.0;
        double groundRight = 0.0;

        if (m_pPhysicsComponent->GetGroundExtent(groundLeft, groundRight))
        {
            // How much of the sole still has ground under it. Measuring the
            // overlap rather than comparing the centre against the lip is what
            // makes this reachable at all: the chamfer on the sole (added so
            // Claw can cross the seams between ground tiles) slides him off as
            // soon as he is far enough out for a centre test to fire, so that
            // pose never lasted a frame.
            const double centreX = m_pPositionComponent->GetPosition().x;
            const double halfWidth = m_pPhysicsComponent->GetBodyWidth() / 2.0;
            const double soleLeft = centreX - halfWidth;
            const double soleRight = centreX + halfWidth;

            // Written out rather than with std::min/std::max: SharedDefines.h
            // defines a max() macro, which breaks those at the call site.
            const double overlapRight = (soleRight < groundRight) ? soleRight : groundRight;
            const double overlapLeft = (soleLeft > groundLeft) ? soleLeft : groundLeft;
            const double supported = overlapRight - overlapLeft;
            const double supportedFraction = supported / (halfWidth * 2.0);

            // Enter with half the sole hanging, leave once clearly back on -
            // one threshold makes the animation restart every few frames right
            // at the lip, which is the arm-wave that gave up immediately.
            const double enterBelow = 0.55;
            const double leaveAbove = 0.75;

            isOverEdge = m_bIsTeetering
                ? (supportedFraction < leaveAbove)
                : (supportedFraction < enterBelow);

#ifdef CLAW_COMBAT_DIAGNOSTICS
            // Rate-limited, and only near an edge: enough to check the numbers
            // on device without writing a line every frame.
            {
                static uint32 s_LastLogMs = 0;
                const uint32 nowMs = SDL_GetTicks();

                if ((supportedFraction < 0.9) && ((nowMs - s_LastLogMs) > 400))
                {
                    s_LastLogMs = nowMs;
                    LOG("[TEETER] supported " + ToStr((int)(supportedFraction * 100)) + "%" +
                        ", centre " + ToStr((int)centreX) +
                        ", ground " + ToStr((int)groundLeft) + ".." + ToStr((int)groundRight) +
                        ", teetering " + std::string(m_bIsTeetering ? "yes" : "no"));
                }
            }
#endif
        }
    }

    if (isOverEdge)
    {
        // Hold him there. The chamfered sole turns the lip into a slope and
        // gravity walks him off it, so without this the wobble is not a pose
        // the player can stand in - it ends by itself, sideways, which is
        // exactly what it did. Zeroing only the horizontal velocity leaves the
        // fall itself untouched, and any input from the player overwrites it.
        const Point velocity = m_pPhysicsComponent->GetVelocity();
        if (fabs(velocity.x) > DBL_EPSILON)
        {
            m_pPhysicsComponent->SetVelocity(Point(0.0, velocity.y));
        }
    }

    if (isOverEdge == m_bIsTeetering)
    {
        return;
    }

    m_bIsTeetering = isOverEdge;

    if (isOverEdge)
    {
        // The "woow" rides along in the ani's frames - see the note in
        // SoundStrings.h about Claw's sounds living in the anis.
        m_pClawAnimationComponent->SetAnimation("teeter");
    }
    else if ((m_State == ClawState_Standing) || (m_State == ClawState_Idle))
    {
        m_pClawAnimationComponent->SetAnimation("stand");
    }
}

void ClawControllableComponent::VUpdate(uint32 msDiff)
{
    if (m_SoloScarlet)
    {
        ScarletVoice::Update();
        m_SoloScarlet->Draw(m_pRenderComponent, m_pClawAnimationComponent->GetCurrentAnimation().get(), m_pPhysicsComponent, msDiff);
    }
    UpdateTeeterState();

    if (m_State == ClawState_Standing ||
        m_State == ClawState_Idle)
    {
        // Teetering is its own idle: hold the timer so an idle quote does not
        // cut across the wobble. Only this branch is skipped - the damage and
        // powerup timers below still have to run.
        if (m_bIsTeetering)
        {
            m_IdleTime = 0;
        }
        else
        {
        m_IdleTime += msDiff;
        // Co-op: while Scarlet talks he waits, and speaks once she is done.
        if (m_IdleTime > g_pApp->GetGlobalOptions()->idleSoundQuoteIntervalMs && !ScarletVoice::IsSpeaking())
        {
            // This is to prevent the same sound to play multiple times in a row
            int idleQuoteSoundIdx = m_pIdleQuotesSequence->GetNext();
            if (idleQuoteSoundIdx == -1)
            {
                idleQuoteSoundIdx = m_pIdleQuotesSequence->GetNext(true);
            }

            SoundInfo soundInfo(m_IdleQuoteSoundList[idleQuoteSoundIdx]);
            IEventMgr::Get()->VTriggerEvent(IEventDataPtr(
                new EventData_Request_Play_Sound(soundInfo)));

            m_pExclamationMark->Activate(2000);

            m_pClawAnimationComponent->SetAnimation("idle");

            m_State = ClawState_Idle;
            m_IdleTime = 0;
        }
        }
    }
    else
    {
        m_IdleTime = 0;
    }

    // Check if invulnerability caused by previously taking damage is gone
    if (m_TakeDamageTimeLeftMs > 0)
    {
        m_TakeDamageTimeLeftMs -= msDiff;
        if (m_TakeDamageTimeLeftMs <= 0)
        {
            if (!m_pPowerupComponent->HasPowerup(PowerupType_Invulnerability))
            {
                m_pHealthComponent->SetInvulnerable(false);
            }
            m_TakeDamageTimeLeftMs = 0;
        }
    }

    assert(g_pApp->GetHumanView() && g_pApp->GetHumanView()->GetCamera());
    shared_ptr<CameraNode> pCamera = g_pApp->GetHumanView()->GetCamera();

    if (m_DuckingTime > g_pApp->GetGlobalOptions()->startLookUpOrDownTime)
    {
        if (pCamera->GetCameraOffsetY() < g_pApp->GetGlobalOptions()->maxLookUpOrDownDistance)
        {
            // Pixels per milisecond
            double cameraOffsetSpeed = g_pApp->GetGlobalOptions()->lookUpOrDownSpeed / 1000.0;
            pCamera->AddCameraOffsetY(cameraOffsetSpeed * msDiff);
        }
    }
    else if (m_LookingUpTime > g_pApp->GetGlobalOptions()->startLookUpOrDownTime)
    {
        if (pCamera->GetCameraOffsetY() > -1.0 * g_pApp->GetGlobalOptions()->maxLookUpOrDownDistance)
        {
            // Pixels per milisecond
            double cameraOffsetSpeed = -1.0 * (g_pApp->GetGlobalOptions()->lookUpOrDownSpeed / 1000.0);
            pCamera->AddCameraOffsetY(cameraOffsetSpeed * msDiff);
        }
        m_pClawAnimationComponent->SetAnimation("lookup");
    }
    else
    {
        if (m_State != ClawState_Ducking)
        {
            m_DuckingTime = 0;
        }
        if (m_State != ClawState_Standing)
        {
            m_LookingUpTime = 0;
        }

        if (fabs(pCamera->GetCameraOffsetY()) > DBL_EPSILON)
        {
            double cameraOffsetSpeed = ((double)g_pApp->GetGlobalOptions()->lookUpOrDownSpeed * 2.0) / 1000.0;
            if (pCamera->GetCameraOffsetY() > DBL_EPSILON)
            {
                // Camera should move back up
                double cameraMovePx = -1.0 * cameraOffsetSpeed * msDiff;
                pCamera->AddCameraOffsetY(cameraMovePx);
                if (pCamera->GetCameraOffsetY() < DBL_EPSILON)
                {
                    pCamera->SetCameraOffsetY(0.0);
                }
            }
            else if (pCamera->GetCameraOffsetY() < (-1.0 * DBL_EPSILON))
            {
                // Camera should move back down
                double cameraMovePx = cameraOffsetSpeed * msDiff;
                pCamera->AddCameraOffsetY(cameraMovePx);
                if (pCamera->GetCameraOffsetY() > DBL_EPSILON)
                {
                    pCamera->SetCameraOffsetY(0.0);
                }
            }
        }
    }

    if (m_bFrozen)
    {
        m_pClawAnimationComponent->SetAnimation("stand");
        m_IdleTime = 0;
        m_LookingUpTime = 0;
        m_DuckingTime = 0;
    }

    if (m_State == ClawState_HoldingRope)
    {
        m_IdleTime = 0;
        m_LookingUpTime = 0;
        m_DuckingTime = 0;
    }

    if (m_pPhysicsComponent->IsFalling() && 
        m_pClawAnimationComponent->GetCurrentAnimationName() == "fall" &&
        m_pPhysicsComponent->GetFallHeight() > g_pApp->GetGlobalOptions()->clawMinFallHeight)
    {
        m_pClawAnimationComponent->SetAnimation("highfall");
    }

    if (m_pClawAnimationComponent->GetCurrentAnimationName().find("predynamite") != std::string::npos ||
        m_pClawAnimationComponent->GetCurrentAnimationName().find("postdynamite") != std::string::npos)
    {
        if (m_pClawAnimationComponent->GetCurrentAnimationName().find("predynamite") != std::string::npos)
        {
            m_ThrowingTime += msDiff;
            if (m_ThrowingTime >= 2000)
            {
                if (IsDucking())
                {
                    m_pClawAnimationComponent->SetAnimation("duckpostdynamite");
                }
                else
                {
                    m_pClawAnimationComponent->SetAnimation("postdynamite");
                }
            }
        }
    }
    else
    {
        m_ThrowingTime = 0;
    }

    if (m_AttackCooldownMs > 0)
    {
        m_AttackCooldownMs = (msDiff >= m_AttackCooldownMs) ? 0 : (m_AttackCooldownMs - msDiff);
    }

    // The lock has to run down too. It was set at the start of an attack and
    // then never ticked, so IsAttackControlLocked() stayed true for the whole
    // animation and only cleared when the *next* attack reset it - which is
    // the entire reason ducking out of a shot never worked, through every
    // version of this. The cooldown beside it was ticking all along, which is
    // why the rate of attack behaved and the release did not.
    if (m_AttackLockMs > 0)
    {
        m_AttackLockMs = (msDiff >= m_AttackLockMs) ? 0 : (m_AttackLockMs - msDiff);
    }

    //LOG("State: " + ToStr((int)m_State));

    m_LastState = m_State;
}

// Interface for subclasses
void ClawControllableComponent::VOnStartFalling()
{
    // Dying has to be checked here, like OnAttack, OnFire and CanMove already
    // do. These are physics callbacks and they fire while Claw is drowning -
    // the death sets ClawState_Dying, then the body shifts, this runs, and both
    // the animation and the state are back to a living Claw. The player then
    // kept running around inside the water, and the death never completed:
    // logged as a second "health below zero" arriving with state=Falling.
    if (m_State == ClawState_JumpShooting ||
        m_State == ClawState_JumpAttacking ||
        m_State == ClawState_Dying)
    {
        return;
    }

    m_pClawAnimationComponent->SetAnimation("fall");
    m_State = ClawState_Falling;
}

void ClawControllableComponent::VOnLandOnGround(float fromHeight)
{
    // Same reason as VOnStartFalling: a landing reported mid-death would undo
    // it and hand the controls back.
    if (m_State == ClawState_Dying)
    {
        return;
    }

    // An attack pressed in the last moments of a fall started its animation and
    // was then wiped by this landing before ever reaching its hit frame: no
    // swing, no hitbox, no sound - the press simply vanished. That is the window
    // where attacking "does nothing", and it is entirely a matter of how close
    // to the ground the button was pressed.
    //
    // The swing itself is still owed to the player, so it is carried over and
    // finished on the ground rather than dropped. m_AttackLockMs is what says
    // the hit frame has not happened yet; once it has, the attack has done its
    // work and an ordinary landing is correct.
    const bool bCarryOverUnlandedAttack =
        (m_State == ClawState_JumpAttacking) && (m_AttackLockMs > 0);

    if (bCarryOverUnlandedAttack)
    {
        m_pClawAnimationComponent->SetAnimation("swipe");
        m_State = ClawState_Attacking;
        BeginAttackTiming();
        return;
    }

    if (fromHeight > g_pApp->GetGlobalOptions()->clawMinFallHeight)
    {
        m_pClawAnimationComponent->SetAnimation("land");
    }
    else
    {
        m_pClawAnimationComponent->SetAnimation("stand");

        SoundInfo soundInfo(SOUND_CLAW_LAND_SHORT);
        soundInfo.soundVolume = 150;
        IEventMgr::Get()->VTriggerEvent(IEventDataPtr(
            new EventData_Request_Play_Sound(soundInfo)));
    }

    // Landing replaces whatever animation was running, an unfinished jumpswipe
    // included - but its timers were sized for the full animation and kept
    // counting down against an attack that no longer exists. The first press
    // after touching down was then swallowed by the leftover cooldown, and only
    // the second one swung. The swing ended with the landing, so its clocks do
    // too.
    //
    // This is not the movement case, which deliberately keeps the cooldown:
    // walking out of a swipe is what made the sword spammable once control came
    // back mid-animation. Here the attack is over, not merely interrupted.
    m_AttackLockMs = 0;
    m_AttackCooldownMs = 0;

    m_State = ClawState_Standing;
}

void ClawControllableComponent::VOnStartJumping()
{
    if (m_State == ClawState_JumpShooting ||
        m_State == ClawState_JumpAttacking ||
        m_State == ClawState_Dying ||
        m_bFrozen)
    {
        return;
    }

    if (m_SoloScarlet && m_State != ClawState_Jumping)
        m_SoloScarlet->Jump(m_pPhysicsComponent->RequestedHorizontalSpeed(), m_Direction);
    m_pClawAnimationComponent->SetAnimation("jump");
    m_State = ClawState_Jumping;
}

bool ClawControllableComponent::VOnDirectionChange(Direction direction)
{
    if (m_bFrozen/* || (IsAttackingOrShooting() && fabs(m_pPhysicsComponent->GetVelocity().x) < DBL_EPSILON)*/)
    {
        return false;
    }

    m_pRenderComponent->SetMirrored(direction == Direction_Left);
    m_Direction = direction;

    return true;
}

void ClawControllableComponent::VOnStopMoving()
{
    // The ClawState_Shooting bail-out used to be unreachable - CanMove() was
    // false throughout, so this was never called while shooting. Now that
    // control returns once the shot is away, it is reachable, and taking it
    // would leave Claw moving with no matching animation. Only keep it while
    // the shot has yet to leave the gun.
    if ((m_State == ClawState_Shooting && IsAttackControlLocked()) ||
        m_State == ClawState_Idle ||
        IsDucking())
    {
        return;
    }

    // Teetering is excepted for the same reason "land" is: this runs from the
    // physics poll on every frame Claw is stood still on the ground, so it
    // overwrites any animation that is supposed to hold while he stands. It is
    // what made the wobble invisible - and holding him on the lip (zeroing his
    // horizontal velocity) made it worse, because that guarantees the "stopped
    // and on ground" test fires every single frame.
    if ((m_pClawAnimationComponent->GetCurrentAnimationName() != "land") &&
        !m_bIsTeetering)
    {
        m_pClawAnimationComponent->SetAnimation("stand");
    }

    m_State = ClawState_Standing;
}

void ClawControllableComponent::VOnRun()
{
    // Same as VOnStopMoving: this bail-out was dead code until control started
    // coming back mid-animation. Leaving it in place is what made Claw slide
    // sideways still holding the firing pose, with no walk animation under him.
    if ((m_State == ClawState_Shooting && IsAttackControlLocked()) ||
        m_pClawAnimationComponent->GetCurrentAnimationName() == "land")
    {
        return;
    }
    m_pClawAnimationComponent->SetAnimation("walk");
    m_LookingUpTime = 0;
    m_DuckingTime = 0;
    m_State = ClawState_Walking;
}

void ClawControllableComponent::VOnClimb(bool bIsClimbingUp, bool bIsOnTopEdge)
{
    // TODO: Decide whether to keep it
    static bool useAlternativeClimbAnim = true;
    if (bIsOnTopEdge && useAlternativeClimbAnim)
    {
        if (!bIsClimbingUp)
        {
            m_pClawAnimationComponent->SetAnimation("topclimbdown");
        }
        else
        {
            m_pClawAnimationComponent->SetAnimation("topclimb");
        }
    }
    else
    {
        if (!bIsClimbingUp)
        {
            m_pClawAnimationComponent->SetAnimation("climbdown");
        }
        else
        {
            m_pClawAnimationComponent->SetAnimation("climb");
        }
    }
    
    m_pClawAnimationComponent->ResumeAnimation();
    m_State = ClawState_Climbing;
}

void ClawControllableComponent::VOnStopClimbing()
{
    m_pClawAnimationComponent->PauseAnimation();
}

void ClawControllableComponent::OnAttack()
{
    // The state check below is no longer enough on its own: control now comes
    // back mid-animation, and moving overwrites m_State, so without this the
    // sword could be swung again the instant the player nudged the stick.
    if (m_AttackCooldownMs > 0)
    {
        return;
    }

    if (IsAttackingOrShooting() ||
        m_State == ClawState_Climbing ||
        m_State == ClawState_TakingDamage ||
        m_State == ClawState_Frozen ||
        m_State == ClawState_Dying ||
        m_State == ClawState_HoldingRope ||
        m_bFrozen)
    {
        return;
    }

    if (m_State == ClawState_Falling ||
        m_State == ClawState_Jumping)
    {
        m_pClawAnimationComponent->SetAnimation("jumpswipe");
        m_State = ClawState_JumpAttacking;
    }
    else if (IsDucking())
    {
        m_pClawAnimationComponent->SetAnimation("duckswipe");
        m_State = ClawState_DuckAttacking;
    }
    else
    {
        // Fire/Ice/Lightning sword powerups have always swipe anim
        if (m_pPowerupComponent->HasPowerup(PowerupType_FireSword) ||
            m_pPowerupComponent->HasPowerup(PowerupType_FrostSword) ||
            m_pPowerupComponent->HasPowerup(PowerupType_LightningSword))
        {
            m_pClawAnimationComponent->SetAnimation("swipe");
        }
        else
        {
            int attackType = rand() % 5;
            if (attackType == 0)
            {
                m_pClawAnimationComponent->SetAnimation("kick");
            }
            else if (attackType == 1)
            {
                m_pClawAnimationComponent->SetAnimation("uppercut");
            }
            else
            {
                m_pClawAnimationComponent->SetAnimation("swipe");
            }
        }
        
        m_State = ClawState_Attacking;
    }

    // If its one of the magic swords, play its corresponding sound

    if (m_pPowerupComponent->HasPowerup(PowerupType_FireSword))
    {
        SoundInfo soundInfo(SOUND_CLAW_FIRE_SWORD);
        IEventMgr::Get()->VTriggerEvent(IEventDataPtr(
            new EventData_Request_Play_Sound(soundInfo)));
    }
    else if (m_pPowerupComponent->HasPowerup(PowerupType_FrostSword))
    {
        SoundInfo soundInfo(SOUND_CLAW_FROST_SWORD);
        IEventMgr::Get()->VTriggerEvent(IEventDataPtr(
            new EventData_Request_Play_Sound(soundInfo)));
    }
    else if (m_pPowerupComponent->HasPowerup(PowerupType_LightningSword))
    {
        SoundInfo soundInfo(SOUND_CLAW_LIGHTNING_SWORD);
        IEventMgr::Get()->VTriggerEvent(IEventDataPtr(
            new EventData_Request_Play_Sound(soundInfo)));
    }

    BeginAttackTiming();
}

void ClawControllableComponent::OnFire(bool outOfAmmo)
{
    // See OnAttack: m_State alone cannot gate the rate of fire any more.
    if (m_AttackCooldownMs > 0)
    {
        return;
    }

    if (IsAttackingOrShooting() ||
        m_State == ClawState_Climbing ||
        m_State == ClawState_Dying || 
        m_State == ClawState_TakingDamage ||
        m_State == ClawState_Frozen ||
        m_State == ClawState_HoldingRope ||
        m_bFrozen)
    {
        return;
    }

    AmmoType activeAmmoType = m_pAmmoComponent->GetActiveAmmoType();
    if (m_SoloScarlet && activeAmmoType == AmmoType_Pistol && !m_pAmmoComponent->CanFire()) return;
    if (m_State == ClawState_Falling ||
        m_State == ClawState_Jumping)
    {
        if (activeAmmoType == AmmoType_Pistol)
        {
            if (m_pAmmoComponent->CanFire())
            {
                m_pClawAnimationComponent->SetAnimation("jumppistol");
            }
            else
            {
                m_pClawAnimationComponent->SetAnimation("emptyjumppistol");
            }
        }
        else if (activeAmmoType == AmmoType_Magic)
        {
            if (m_pAmmoComponent->CanFire())
            {
                m_pClawAnimationComponent->SetAnimation("jumpmagic");
            }
            else
            {
                m_pClawAnimationComponent->SetAnimation("emptyjumpmagic");
            }
        }
        else if (activeAmmoType == AmmoType_Dynamite)
        {
            if (m_pAmmoComponent->CanFire())
            {
                m_pClawAnimationComponent->SetAnimation("jumpdynamite");
            }
            else
            {
                m_pClawAnimationComponent->SetAnimation("emptyjumpdynamite");
            }
        }
        m_State = ClawState_JumpShooting;
    }
    else if (IsDucking())
    {
        if (activeAmmoType == AmmoType_Pistol)
        {
            if (m_pAmmoComponent->CanFire())
            {
                m_pClawAnimationComponent->SetAnimation("duckpistol");
            }
            else
            {
                m_pClawAnimationComponent->SetAnimation("duckemptypistol");
            }
        }
        else if (activeAmmoType == AmmoType_Magic)
        {
            if (m_pAmmoComponent->CanFire())
            {
                m_pClawAnimationComponent->SetAnimation("duckmagic");
            }
            else
            {
                m_pClawAnimationComponent->SetAnimation("duckemptymagic");
            }
        }
        else if (activeAmmoType == AmmoType_Dynamite)
        {
            if (m_pAmmoComponent->CanFire())
            {
                m_pClawAnimationComponent->SetAnimation("duckpredynamite");
            }
            else
            {
                m_pClawAnimationComponent->SetAnimation("duckemptydynamite");
            }
        }
        m_State = ClawState_DuckAttacking;
    }
    else
    {
        if (activeAmmoType == AmmoType_Pistol)
        {
            if (m_pAmmoComponent->CanFire())
            {
                m_pClawAnimationComponent->SetAnimation("pistol");
            }
            else
            {
                m_pClawAnimationComponent->SetAnimation("emptypistol");
            }
        }
        else if (activeAmmoType == AmmoType_Magic)
        {
            if (m_pAmmoComponent->CanFire())
            {
                m_pClawAnimationComponent->SetAnimation("magic");
            }
            else
            {
                m_pClawAnimationComponent->SetAnimation("emptymagic");
            }
        }
        else if (activeAmmoType == AmmoType_Dynamite)
        {
            if (m_pAmmoComponent->CanFire())
            {
                m_pClawAnimationComponent->SetAnimation("predynamite");
            }
            else
            {
                m_pClawAnimationComponent->SetAnimation("emptydynamite");
            }
        }
        m_State = ClawState_Shooting;
    }

    BeginAttackTiming();
}

void ClawControllableComponent::OnFireEnded()
{
    if (m_pClawAnimationComponent->GetCurrentAnimationName().find("predynamite") != std::string::npos)
    {
        if (IsDucking())
        {
            m_pClawAnimationComponent->SetAnimation("duckpostdynamite");
        }
        else
        {
            m_pClawAnimationComponent->SetAnimation("postdynamite");
        }
    }
}

//
// Measures the attack animation that has just been set, and uses its own length
// as the cooldown until the next attack.
//
// The engine used to express "cannot attack again yet" purely as "m_State is
// still Attacking/Shooting", and reset that state at the last animation frame.
// That coupling is what made handing control back early break the rate of
// attack: moving overwrites m_State, so the sword could be swung again
// immediately, over and over. Reading the length off the animation keeps the
// original rhythm exactly - it is the same duration the state used to occupy -
// while leaving the player free to move during it.
//
// Dynamite is skipped: its charge is held by the player, so the animation
// length means nothing there, and it keeps the old state-based gating.
//
void ClawControllableComponent::BeginAttackTiming()
{
    std::shared_ptr<Animation> pAnim = m_pClawAnimationComponent->GetCurrentAnimation();
    if (!pAnim)
    {
        return;
    }

    const std::string animName = pAnim->GetName();
    if (animName.find("dynamite") != std::string::npos)
    {
        m_AttackLockMs = 0;
        m_AttackCooldownMs = 0;
        return;
    }

    const std::vector<AnimationFrame>& frames = pAnim->GetAnimFrames();

    uint32 totalMs = 0;
    uint32 msToHit = 0;
    int hitFrameIdx = -1;
    for (size_t i = 0; i < frames.size(); i++)
    {
        totalMs += frames[i].duration;

        // Where the shot or the hitbox is actually produced. "swipe" also
        // triggers on frame 3 without carrying an event - see the handler in
        // VOnAnimationFrameChanged, which this has to agree with.
        const bool bIsHitFrame = frames[i].hasEvent ||
            (animName == "swipe" && frames[i].idx == 3);
        if (bIsHitFrame && hitFrameIdx < 0)
        {
            hitFrameIdx = (int)i;
            msToHit = totalMs;
        }
    }

    m_AttackCooldownMs = totalMs;

    // Exactly up to the hit, with no floor under it. The original's rule is
    // simply "the projectile exists, so Claw may duck", and a minimum lock -
    // which this used to have, from back when the lock gated movement as well -
    // delays that by a fixed slice of the animation and breaks the mechanic.
    // Movement is no longer gated by this at all: holding a direction lets the
    // animation play out, which is what the original does.
    m_AttackLockMs = msToHit;
}

bool ClawControllableComponent::CanMove()
{
    // A standing shot used to hold the controls for the whole firing animation,
    // long after the bullet had left - so seeing an incoming shot and ducking
    // under it was impossible, however early the player reacted. The frames
    // after the shot are follow-through and decide nothing.
    //
    // Release control there instead. The animation is deliberately not cut
    // short here: it plays on and finishes normally if the player does nothing,
    // so idle firing looks exactly as before. Only an actual input interrupts
    // it, which is what any other animation already does. Re-firing stays gated
    // on m_State via IsAttackingOrShooting(), so the rate of fire is unchanged.
    //
    // Ducking has always worked this way for shots (see where the projectile is
    // spawned) - this extends the same treatment to standing, and to melee,
    // where the swing holds the controls well past the point the hitbox was
    // created and no case released early at all.
    // Corrected against the original: releasing *all* control here let a held
    // left or right cut the firing animation short and drop Claw into a walk.
    // The 1997 game plays that animation out when the player holds a direction
    // and only lets ducking break it, the moment the bullet is away. So the
    // early release is for ducking alone - see CanDuckDuringAttack, which the
    // duck path uses instead of this.

    if ((m_State == ClawState_Shooting && m_pClawAnimationComponent->GetCurrentAnimationName() != "predynamite") ||
        m_State == ClawState_Attacking ||
        m_State == ClawState_Dying ||
        m_State == ClawState_DuckAttacking ||
        m_State == ClawState_DuckShooting ||
        m_State == ClawState_TakingDamage ||
        m_State == ClawState_Frozen ||
        m_pClawAnimationComponent->GetCurrentAnimationName() == "land" ||
        (m_LookingUpTime > g_pApp->GetGlobalOptions()->startLookUpOrDownTime) ||
        m_bFrozen)
    {
        return false;
    }

    return true;
}

bool ClawControllableComponent::IsActorFrozen()
{
    if (m_FrozenTime && m_FrozenTime < g_pApp->GetGlobalOptions()->freezeTime)
    {
        return true;
    }

    if (m_State == ClawState_Frozen)
    {
        m_State = ClawState_None;
    }

    return false;
}

void ClawControllableComponent::SetCurrentPhysicsState()
{
    if (m_pPhysicsComponent->IsFalling())
    {
        m_pClawAnimationComponent->SetAnimation("fall");
        m_State = ClawState_Falling;
    }
    else if (m_pPhysicsComponent->IsJumping())
    {
        m_pClawAnimationComponent->SetAnimation("jump");
        m_State = ClawState_Jumping;
    }
    else if (IsDucking())
    {
        m_pClawAnimationComponent->SetAnimation("duck");
        m_State = ClawState_Ducking;
    }
    else if (m_pPhysicsComponent->IsOnGround())
    {
        m_pClawAnimationComponent->SetAnimation("stand");
        m_State = ClawState_Standing;
    }
    else if (m_State == ClawState_HoldingRope)
    {
        m_pClawAnimationComponent->SetAnimation("swing");
        m_pPhysicsComponent->SetGravityScale(0.0f);
        return;
    }
    else
    {
        m_pClawAnimationComponent->SetAnimation("fall");
        m_State = ClawState_Standing;
        //LOG_ERROR("Unknown physics state. Assume falling");
    }

    m_pPhysicsComponent->RestoreGravityScale();
}

void ClawControllableComponent::VOnAnimationFrameChanged(Animation* pAnimation, AnimationFrame* pLastFrame, AnimationFrame* pNewFrame)
{
    const std::string animName = pAnimation->GetName();

    if (animName.find("predynamite") != std::string::npos && pAnimation->IsAtLastAnimFrame())
    {
        pAnimation->Pause();
        return;
    }

    // Shooting, only magic and pistol supported at the moment
    if (((animName.find("pistol") != std::string::npos) && pNewFrame->hasEvent) ||
        ((animName.find("magic") != std::string::npos) && pNewFrame->hasEvent) ||
        ((animName.find("dynamite") != std::string::npos) && pNewFrame->hasEvent))
    {
        if (m_pAmmoComponent->CanFire())
        {
            AmmoType projectileType = m_pAmmoComponent->GetActiveAmmoType();
            int32 offsetX = 50;
            if (m_Direction == Direction_Left) { offsetX *= -1; }
            int32 offsetY = -20;
            if (IsDucking()) { offsetY += 40; }

            // Dynamite hacks
            Point initialImpulse(0, 0);
            if (animName.find("postdynamite") != std::string::npos)
            {
                initialImpulse.Set(10, -10);
                float factor = (float)m_ThrowingTime / (float)2000.0f;
                initialImpulse.x *= factor;
                initialImpulse.y *= factor;
            }
            else if (animName == "jumpdynamite")
            {
                initialImpulse.Set(3.2, 0);
            }

            // The pistol ANI still times the release. A slot change during
            // wind-up must never turn another projectile into a knife.
            const bool knife = m_SoloScarlet && projectileType == AmmoType_Pistol;
            if (m_SoloScarlet && knife != (animName.find("pistol") != std::string::npos)) return;
            if (knife)
                ActorTemplates::CreateScarletKnife(m_Direction,
                    Point(m_pPositionComponent->GetX() + offsetX, m_pPositionComponent->GetY() + offsetY),
                    m_pOwner->GetGUID());
            else ActorTemplates::CreateClawProjectile(
                projectileType, 
                m_Direction, 
                Point(m_pPositionComponent->GetX() + offsetX, 
                m_pPositionComponent->GetY() + offsetY),
                m_pOwner->GetGUID(),
                initialImpulse);

            int soundPlayChance = 33;
            if (!knife && !m_pExclamationMark->IsActive() && !ScarletVoice::IsSpeaking() &&
                Util::RollDice(soundPlayChance) &&
                animName.find("duck") == std::string::npos &&
                animName.find("jump") == std::string::npos)
            {
                if (projectileType == AmmoType_Pistol)
                {
                    SoundInfo soundInfo(SOUND_CLAW_KILL_PISTOL1);
                    soundInfo.soundVolume = 200;
                    IEventMgr::Get()->VTriggerEvent(IEventDataPtr(
                        new EventData_Request_Play_Sound(soundInfo)));
                    m_pExclamationMark->Activate(Util::GetSoundDurationMs(SOUND_CLAW_KILL_PISTOL1));
                }
                else if ((projectileType == AmmoType_Dynamite) && Util::RollDice(soundPlayChance))
                {
                    SoundInfo soundInfo(SOUND_CLAW_SCREW_ALL_THIS);
                    soundInfo.soundVolume = 200;
                    IEventMgr::Get()->VTriggerEvent(IEventDataPtr(
                        new EventData_Request_Play_Sound(soundInfo)));
                    m_pExclamationMark->Activate(Util::GetSoundDurationMs(SOUND_CLAW_SCREW_ALL_THIS));
                }
            }

            if (IsDucking())
            {
                SetCurrentPhysicsState();
            }

            if (!g_pApp->GetGameCheats()->clawInfiniteAmmo)
            {
                // TODO: Better name of this method ? 
                m_pAmmoComponent->OnFired();
            }
        }
    }

    if (((animName.find("pistol") != std::string::npos) ||
        (animName.find("magic") != std::string::npos) ||
        (animName.find("dynamite") != std::string::npos))
        && pAnimation->IsAtLastAnimFrame())
    {
        SetCurrentPhysicsState();
    }
    else if ((animName == "swipe" ||
            animName == "kick" ||
            animName == "uppercut" ||
            animName == "jumpswipe" ||
            animName == "duckswipe"))
    {
        if (pAnimation->GetCurrentAnimationFrame()->hasEvent ||
            (animName == "swipe" && pNewFrame->idx == 3))
        {
            Point position = m_pPositionComponent->GetPosition();
            Point positionOffset(60, 20);
            if (animName == "jumpswipe")
            {
                positionOffset.y -= 10;
                positionOffset.x += 5;
            }
            if (m_Direction == Direction_Left)
            {
                positionOffset = Point(-1.0 * positionOffset.x, positionOffset.y);
            }
            position += positionOffset;

            // The plain sword's damage area sits closer in than this; the magic
            // swords keep the 60 px offset above, because that is where their
            // projectile leaves Claw's hand and moving it would move the sprite.
            Point swordAreaPosition = m_pPositionComponent->GetPosition();
            swordAreaPosition.y += positionOffset.y;
            swordAreaPosition.x += (m_Direction == Direction_Left)
                ? -SWORD_AREA_OFFSET_X : SWORD_AREA_OFFSET_X;

            if (m_pPowerupComponent->HasPowerup(PowerupType_FireSword))
            {
                ActorTemplates::CreateActor_Projectile(
                    ActorPrototype_FireSwordProjectile,
                    position,
                    m_Direction,
                    m_pOwner->GetGUID());
            }
            else if (m_pPowerupComponent->HasPowerup(PowerupType_FrostSword))
            {
                ActorTemplates::CreateActor_Projectile(
                    ActorPrototype_FrostSwordProjectile,
                    position,
                    m_Direction,
                    m_pOwner->GetGUID());
            }
            else if (m_pPowerupComponent->HasPowerup(PowerupType_LightningSword))
            {
                ActorTemplates::CreateActor_Projectile(
                    ActorPrototype_LightningSwordProjectile,
                    position,
                    m_Direction,
                    m_pOwner->GetGUID());
            }
            else
            {
                int damage = 10;

                // The stance the swing comes from decides its force, as in the
                // 1997 original: half damage crouched, double in the air. The
                // engine only ever had the crouched case - a jumping swipe was
                // scored exactly like one from standing, and only its hitbox
                // moved (see the offset above).
                if (IsDucking())
                {
                    damage = 5;
                }
                else if (animName == "jumpswipe")
                {
                    damage = 20;
                }
                if (m_pPowerupComponent->HasPowerup(PowerupType_Catnip))
                {
                    damage = 100;
                }

#ifdef CLAW_COMBAT_DIAGNOSTICS
                LOG("[SWORD] " + animName + ", damage " + ToStr(damage));
#endif

                // The swing used to be a 50 px box centred 60 px ahead, so it
                // covered 35..85 px in front of Claw and nothing nearer. An
                // enemy body is 40 px wide, so once Claw was stood on top of one
                // - his axis through its middle - that body spanned -20..20 and
                // the box began 15 px past it: the swing passed straight through
                // and hit nothing. Being too close was a way to miss.
                //
                // The box now starts at Claw's own body and keeps the same reach
                // (SWORD_AREA_OFFSET_X - SWORD_AREA_WIDTH/2 = -25 behind,
                // + width/2 = +85 in front), so the near gap is gone. For scale,
                // the level 1 soldier swings a 110x40 area of his own; Claw's
                // 50x25 was the smaller of the two.
                ActorTemplates::CreateAreaDamage(
                    swordAreaPosition,
                    Point(SWORD_AREA_WIDTH, 25),
                    damage,
                    CollisionFlag_ClawAttack,
                    "Rectangle",
                    DamageType_MeleeAttack,
                    m_Direction,
                    m_pOwner->GetGUID());
            }

        }
        if (pAnimation->IsAtLastAnimFrame())
        {
            SetCurrentPhysicsState();
        }
    }

    if (animName == "lookup" && pAnimation->IsAtLastAnimFrame())
    {
        pAnimation->Pause();
    }
}

void ClawControllableComponent::VOnAnimationLooped(Animation* pAnimation)
{
    std::string animName = pAnimation->GetName();
    if (pAnimation->GetName().find("death") != std::string::npos)
    {
        shared_ptr<LifeComponent> pClawLifeComponent = MakeStrongPtr(m_pOwner->GetComponent<LifeComponent>());
        assert(pClawLifeComponent != nullptr);

        const int32 remainingLives = pClawLifeComponent->GetLives() - 1;

        shared_ptr<EventData_Claw_Died> pEvent(new EventData_Claw_Died(
            m_pOwner->GetGUID(),
            m_pPositionComponent->GetPosition(),
            remainingLives));
        IEventMgr::Get()->VTriggerEvent(pEvent);

        if (remainingLives < 0)
        {
            // Game over: the level stays on screen with the GAME OVER menu
            // drawn over it, so there is no respawn to prepare for. Skipping
            // the animation reset below leaves Claw on the last frame of the
            // death animation, instead of standing back up the moment the
            // caption appears, and leaves him hidden if a special death effect
            // (tar, water) hid him on the way out.
            //
            // m_State deliberately stays ClawState_Dying: he is dead, and the
            // GAME OVER menu only offers "end game", which tears the level down
            // and builds a fresh Claw. Setting it back to standing was an
            // attempt to keep the state machine unwedged, but the wedge came
            // from somewhere else (see ClawGameLogic::ClawDiedDelegate, which
            // used to respawn even on the last life), and a live state here
            // just let the update loop put him back on his feet.
            m_pPhysicsComponent->RestoreGravityScale();
            pAnimation->Pause();
            return;
        }

        SetCurrentPhysicsState();
        m_pPhysicsComponent->RestoreGravityScale();
        m_pRenderComponent->SetVisible(true);
    }
    else if (animName == "damage1" ||
             animName == "damage2")
    {
        SetCurrentPhysicsState();
    }
    else if (animName == "land")
    {
        m_pClawAnimationComponent->SetAnimation("stand");
    }
}

bool ClawControllableComponent::IsAttackingOrShooting()
{
    if (m_State == ClawState_Shooting ||
        m_State == ClawState_JumpShooting ||
        m_State == ClawState_DuckShooting ||
        m_State == ClawState_Attacking ||
        m_State == ClawState_DuckAttacking ||
        m_State == ClawState_JumpAttacking)
    {
        return true;
    }

    return false;
}

void ClawControllableComponent::VOnHealthBelowZero(DamageType damageType, int sourceActorId)
{
#ifdef MIYOO_MINI
    // The death path has now produced two separate "the second death does
    // nothing" reports, and the log said nothing either time because a death
    // is not recorded anywhere. These three lines make it decidable: whether
    // the notification even arrives, what state it finds, and whether it is
    // dropped by the guard below.
    {
        shared_ptr<HealthComponent> pHealth = MakeStrongPtr(m_pOwner->GetComponent<HealthComponent>());

        LOG("[DEATH] health below zero: damageType=" + ToStr((int)damageType) +
            ", state=" + ToStr((int)m_State) +
            ", health=" + ToStr(pHealth ? pHealth->GetHealth() : -999));
    }
#endif

    if (m_State == ClawState_Dying)
    {
#ifdef MIYOO_MINI
        // If this ever shows up outside a game over, the state machine is
        // wedged and no further death can happen - that is the bug where Claw
        // keeps running around on the spikes.
        LOG_WARNING("[DEATH] ignored - already in ClawState_Dying");
#endif
        return;
    }

    IEventMgr::Get()->VQueueEvent(IEventDataPtr(new EventData_Claw_Health_Below_Zero(m_pOwner->GetGUID())));

    // Co-op: whatever the two were saying stops; a death tile (a fall, tar,
    // water) gets its own exchange (DIALOGUE_RULES.md, claw_fell).
    if (Coop().enabled) ScarletVoice::NoteClawDeath(damageType == DamageType_DeathTile);

    // TODO: Track how exactly claw died
    //
    // This used to be conditional on the current animation not already being
    // "spikedeath", which is a fragile way to ask "am I already dying?" and had
    // a nasty failure mode: nothing resets the animation name when Claw
    // respawns, so a later death-tile hit could find "spikedeath" still set,
    // skip this whole block, and therefore never set ClawState_Dying, never
    // play the animation and never let it loop. The loop is what fires
    // EventData_Claw_Died, so the death simply never completed - Claw stayed
    // fully controllable, standing on spikes, and the game-over that should
    // have followed his last life never happened.
    //
    // "Am I already dying?" is exactly what the m_State check at the top of
    // this function already answers, so just do the work unconditionally here.
    {
        m_pClawAnimationComponent->SetAnimation("spikedeath");
        m_pPhysicsComponent->SetGravityScale(0.0f);
        m_State = ClawState_Dying;

        std::string deathSound = SOUND_CLAW_DEATH_SPIKES;

        // TODO: When claw dies, in the original game he falls off the screen and respawns
        if (damageType == DamageType_DeathTile)
        {
            int currentLevel = g_pApp->GetGameLogic()->GetCurrentLevelData()->GetLevelNumber();

            // Sound should be always like this
            deathSound = "/LEVEL" + ToStr(currentLevel) + "/SOUNDS/DEATHTILE.WAV";

            // Check if we fell into some stuff (tar, water) - if yes, hide Claw's body since he is underwater 
            // or something similar
            if (ClawLevelUtil::CreateSpecialDeathEffect(m_pPositionComponent->GetPosition(), currentLevel) != nullptr)
            {
                m_pRenderComponent->SetVisible(false);
            }
        }
        
        SoundInfo soundInfo(deathSound);
        IEventMgr::Get()->VTriggerEvent(IEventDataPtr(
            new EventData_Request_Play_Sound(soundInfo)));
    }

    if (m_bIsInBossFight)
    {
        IEventMgr::Get()->VQueueEvent(IEventDataPtr(new EventData_Boss_Fight_Ended(false)));
    }
}

void ClawControllableComponent::VOnHealthChanged(int32 oldHealth, int32 newHealth, DamageType damageType, Point impactPoint, int sourceActorId)
{
    // If claw still has health
    if (newHealth <= 0) {
        return;
    } 

    if (damageType == DamageType_SirenProjectile) {
        m_pClawAnimationComponent->SetAnimation("freeze");
        AddFrozenTime(1);
        m_State = ClawState_Frozen;
        // Since this is abit hacky, return as soon as possible into the method
        return;
    }

    // When claw takes damage but does not actually die
    if (oldHealth > newHealth)
    {

        // When Claw is holding rope his animation does not change
        if (m_State != ClawState_HoldingRope)
        {
            if (Util::GetRandomNumber(0, 1) == 0)
            {
                m_pClawAnimationComponent->SetAnimation("damage1");
            }
            else
            {
                m_pClawAnimationComponent->SetAnimation("damage2");
            }
        }

        if (damageType == DamageType_Trident) {
            Point explosionPoint(m_pPositionComponent->GetX() + 50, m_pPositionComponent->GetY());
            ActorTemplates::CreateSingleAnimation(explosionPoint, AnimationType_TridentExplosion);
        }

        // Play random "take damage" sound
        int takeDamageSoundIdx = Util::GetRandomNumber(0, m_TakeDamageSoundList.size() - 1);
        SoundInfo soundInfo(m_TakeDamageSoundList[takeDamageSoundIdx]);
        IEventMgr::Get()->VTriggerEvent(IEventDataPtr(
            new EventData_Request_Play_Sound(soundInfo)));

        Point knockback(-10, 0);
        if (m_pRenderComponent->IsMirrored())
        {
            knockback = Point(knockback.x * -1.0, knockback.y);
        }

        // TODO: How to make this work well with enemy damage auras ?
        /*m_pPositionComponent->SetPosition(m_pPositionComponent->GetX() + knockback.x, m_pPositionComponent->GetY() + knockback.y);

        shared_ptr<EventData_Teleport_Actor> pEvent(new EventData_Teleport_Actor
            (m_pOwner->GetGUID(), m_pPositionComponent->GetPosition()));
        IEventMgr::Get()->VQueueEvent(pEvent);*/

#ifdef CLAW_COMBAT_DIAGNOSTICS
        // The window after a hit is what stops an enemy stood next to Claw from
        // landing every swing - in the original every other one misses, which
        // is what keeps a melee enemy from locking the player down. Ours let
        // them all through, so the window is shorter than their swing cadence.
        // Log the gap between hits: the value below should be tuned to it, not
        // guessed at.
        {
            static uint32 s_LastHitMs = 0;
            const uint32 nowMs = SDL_GetTicks();

            LOG("[HIT] damage " + ToStr(oldHealth - newHealth) +
                ", type " + ToStr((int)damageType) +
                ", " + ToStr(s_LastHitMs ? (int)(nowMs - s_LastHitMs) : -1) + " ms since previous" +
                ", invulnerable for " + ToStr(m_TakeDamageDuration) + " ms" +
                ", state " + ToStr((int)m_State) +
                (m_pPhysicsComponent->IsOnGround() ? ", on ground" : ", airborne") +
                ", from actor " + ToStr(sourceActorId));
            s_LastHitMs = nowMs;
        }
#endif

        m_pHealthComponent->SetInvulnerable(true);
        m_TakeDamageTimeLeftMs = m_TakeDamageDuration;
        m_pPhysicsComponent->SetGravityScale(0.0f);
        
        if (m_State != ClawState_HoldingRope)
        {
            m_State = ClawState_TakingDamage;
        }

        // Spawn graphics in the hit point
        ActorTemplates::CreateSingleAnimation(impactPoint, AnimationType_BlueHitPoint);
        Util::PlayRandomHitSound();
    }
}

bool ClawControllableComponent::IsDucking()
{
    return (m_State == ClawState_Ducking ||
        m_State == ClawState_DuckAttacking ||
        m_State == ClawState_DuckShooting);
}

void ClawControllableComponent::OnDuck()
{
    // Ducking is allowed to break an attack animation - it is the only input
    // that may, and the reason the follow-through frames stopped holding the
    // controls at all. Not before the shot or swing has landed, though: until
    // then the attack is in its committed frames.
    if (IsAttackingOrShooting() && !CanDuckDuringAttack())
    {
        return;
    }

    if (!IsDucking())
    {
        m_pClawAnimationComponent->SetAnimation("duck");
        m_State = ClawState_Ducking;
    }
}

void ClawControllableComponent::OnStand()
{
    m_State = ClawState_Standing;
    SetCurrentPhysicsState();
}

bool ClawControllableComponent::IsClimbing()
{
    return m_pClawAnimationComponent->GetCurrentAnimationName().find("climb") != std::string::npos &&
        !m_pClawAnimationComponent->GetCurrentAnimation()->IsPaused();
}

void ClawControllableComponent::VOnAttachedToRope()
{
    m_pClawAnimationComponent->SetAnimation("swing");
    m_pPhysicsComponent->SetGravityScale(0.0f);

    m_State = ClawState_HoldingRope;

    m_pPhysicsComponent->OnAttachedToRope();
}

void ClawControllableComponent::VDetachFromRope()
{
    m_State = ClawState_Jumping;
    m_pPhysicsComponent->RestoreGravityScale();

    SetCurrentPhysicsState();

    m_pPhysicsComponent->OnDetachedFromRope();
}

void ClawControllableComponent::BossFightStartedDelegate(IEventDataPtr pEvent)
{
    m_TakeDamageDuration = TAKE_DAMAGE_INVULNERABILITY_MS;

    m_bIsInBossFight = true;
}

void ClawControllableComponent::BossFightEndedDelegate(IEventDataPtr pEvent)
{
    m_TakeDamageDuration = TAKE_DAMAGE_INVULNERABILITY_MS;

    m_bIsInBossFight = false;
}

void ClawControllableComponent::OnClawKilledEnemy(DamageType killDamageType, Actor* pKilledEnemyActor)
{
    assert(pKilledEnemyActor != NULL);

    static std::vector<std::string> s_OnEnemyKillSoundList =
    {
        SOUND_CLAW_KILL_MELEE1,
        SOUND_CLAW_KILL_MELEE2,
        SOUND_CLAW_KILL_MELEE3,
        SOUND_CLAW_KILL_MELEE4,
        SOUND_CLAW_KILL_MELEE5,
        SOUND_CLAW_KILL_MELEE6,
        SOUND_CLAW_LAND_LOVER1_SHORT,
        SOUND_CLAW_LAND_LOVER2_LONG
    };

    int soundPlayChance = 36;
    if ((killDamageType == DamageType_MeleeAttack) && 
        !m_pExclamationMark->IsActive() && !ScarletVoice::IsSpeaking() &&
        Util::RollDice(soundPlayChance))
    {
        std::string snd = Util::PlayRandomSoundFromList(s_OnEnemyKillSoundList, 260);
        m_pExclamationMark->Activate(Util::GetSoundDurationMs(snd));
    }
}