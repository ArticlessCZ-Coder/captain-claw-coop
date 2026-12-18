#include "RauxControllableComponent.h"
#include "PhysicsComponent.h"
#include "RenderComponent.h"
#include "PositionComponent.h"
#include "../ActorTemplates.h"
#include "../../Events/Events.h"
#include "../../GameApp/BaseGameApp.h"
#include "../../GameApp/BaseGameLogic.h"
#include "../../GameApp/PvP.h"
#include "../../Util/Gamepad.h"

const char* RauxControllableComponent::g_Name = "RauxControllableComponent";

namespace
{
    // The same walking pace and jump input the keyboard gives Claw (see
    // ActorController), so neither fighter outruns the other.
    const float MOVE_SPEED = 0.36f;

    // Le Rauxe's sword, as the boss swings it in LEVEL2_LARAUX.XML: a 130 px
    // reach and 10 damage. The stab trades speed for force.
    const int STRIKE_DAMAGE = 10;
    const int STAB_DAMAGE = 15;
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
}

RauxControllableComponent::~RauxControllableComponent()
{
    IEventMgr::Get()->VRemoveListener(MakeDelegate(this, &RauxControllableComponent::ClawDiedDelegate), EventData_Claw_Died::sk_EventType);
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

    // He starts on the right of the arena, so facing Claw means facing left.
    // The boss sprites are drawn facing left: mirrored means facing right.
    VOnDirectionChange(Direction_Left);
}

void RauxControllableComponent::VPostPostInit()
{
    // Claw's sword only hits what sits in the enemy collision layer, and this
    // body is in the player one (it has to be, to run on the player physics).
    // A sensor in the enemy layer is what lets Claw hurt him.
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

void RauxControllableComponent::VUpdate(uint32 msDiff)
{
    if (m_InvulnerableMs > 0)
    {
        m_InvulnerableMs -= msDiff;
        if (m_InvulnerableMs <= 0)
        {
            m_InvulnerableMs = 0;
            m_pHealthComponent->SetInvulnerable(false);
        }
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

    ReadInput(msDiff);
}

void RauxControllableComponent::ReadInput(uint32 msDiff)
{
    GamepadState pad = Gamepad::Read(0);

    if (m_State == RauxState_Dying || m_State == RauxState_TakingDamage)
    {
        m_pPhysicsComponent->SetCurrentSpeed(Point(0, 0));
        return;
    }

    const bool bOnGround = !m_pPhysicsComponent->IsInAir();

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

    if (pad.bStabPressed)
    {
        StartAttack("stab");
    }
    else if (pad.bAttackPressed)
    {
        StartAttack("strike");
    }

    Point move(0, 0);
    move.x = pad.moveX * MOVE_SPEED * (float)msDiff;
    if (pad.bJump)
    {
        move.y = -MOVE_SPEED * (float)msDiff;
    }
    m_pPhysicsComponent->SetCurrentSpeed(move);
}

//---------------------------------------------------------------------------------------------------------------------
// Physics callbacks
//---------------------------------------------------------------------------------------------------------------------

void RauxControllableComponent::VOnStartFalling()
{
    if (m_State == RauxState_Attacking || m_State == RauxState_Dying || m_State == RauxState_TakingDamage)
    {
        return;
    }

    m_pAnimationComponent->SetAnimation("fall");
    m_State = RauxState_Falling;
}

void RauxControllableComponent::VOnLandOnGround(float fromHeight)
{
    if (m_State == RauxState_Dying || m_State == RauxState_TakingDamage)
    {
        return;
    }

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
    if (m_State == RauxState_Attacking || m_State == RauxState_Dying || m_State == RauxState_TakingDamage)
    {
        return;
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
    m_pRenderComponent->SetMirrored(direction == Direction_Right);
    return true;
}

void RauxControllableComponent::VOnStopMoving()
{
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
    if (m_State == RauxState_Attacking || m_State == RauxState_Blocking ||
        m_State == RauxState_Dying || m_State == RauxState_TakingDamage)
    {
        return;
    }

    m_pAnimationComponent->SetAnimation("fastadvance");
    m_State = RauxState_Walking;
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
    m_bAttackHitDone = false;
    m_State = RauxState_Attacking;
    m_pAnimationComponent->SetAnimation(animName);
}

void RauxControllableComponent::SpawnAttackDamage()
{
    m_bAttackHitDone = true;

    Point areaPosition = m_pPositionComponent->GetPosition();
    areaPosition.x += (m_Direction == Direction_Left) ? -ATTACK_AREA_OFFSET_X : ATTACK_AREA_OFFSET_X;

    ActorTemplates::CreateAreaDamage(
        areaPosition,
        Point(ATTACK_AREA_WIDTH, ATTACK_AREA_HEIGHT),
        (m_AttackAnim == "stab") ? STAB_DAMAGE : STRIKE_DAMAGE,
        CollisionFlag_EnemyAIAttack,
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

    if ((animName == "hithigh" || animName == "hitlow") && pAnimation->IsAtLastAnimFrame() &&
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
    if (m_State != RauxState_Blocking)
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

    m_pAnimationComponent->SetAnimation((rand() % 2) ? "hithigh" : "hitlow");
    m_State = RauxState_TakingDamage;

    m_pHealthComponent->SetInvulnerable(true);
    m_InvulnerableMs = RAUX_INVULNERABILITY_MS;

    ActorTemplates::CreateSingleAnimation(impactPoint, AnimationType_RedHitPoint);
    Util::PlayRandomHitSound();
}

void RauxControllableComponent::VOnHealthBelowZero(DamageType damageType, int sourceActorId)
{
    if (m_State == RauxState_Dying)
    {
        return;
    }

    m_State = RauxState_Dying;
    m_pAnimationComponent->SetAnimation("dead");
    m_pPhysicsComponent->SetCurrentSpeed(Point(0, 0));
    Util::PlaySimpleSound(RAUX_DEATH_SOUND);

    PvPState& pvp = GetPvPState();
    pvp.clawWins++;
    LOG("[PVP] Claw wins the round. Claw " + ToStr(pvp.clawWins) + " : " + ToStr(pvp.rauxWins) + " Le Rauxe");

    m_RoundResetMs = ROUND_RESET_DELAY_MS;
}

void RauxControllableComponent::SendHealthToHud()
{
    // The boss health bar under the HUD is his health bar.
    const int maxHealth = 100;
    const int health = (m_pHealthComponent->GetHealth() > 0) ? (int)m_pHealthComponent->GetHealth() : 0;
    IEventMgr::Get()->VQueueEvent(IEventDataPtr(
        new EventData_Boss_Health_Changed((health * 100) / maxHealth, health)));
}

//---------------------------------------------------------------------------------------------------------------------
// Rounds
//---------------------------------------------------------------------------------------------------------------------

void RauxControllableComponent::ClawDiedDelegate(IEventDataPtr pEvent)
{
    // The game puts Claw back at his spawn point with full health on its own;
    // Le Rauxe only has to go back to his corner.
    PvPState& pvp = GetPvPState();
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
