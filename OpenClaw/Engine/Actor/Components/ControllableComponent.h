#ifndef CONTROLLABLECOMPONENT_H_
#define CONTROLLABLECOMPONENT_H_

#include "../../SharedDefines.h"
#include "../ActorComponent.h"
#include "AnimationComponent.h"
#include "ControllerComponents/HealthComponent.h"
#include "../../Util/PrimeSearch.h"

// Goal is to not hard bind claw to be the only controllable character
// It is solved by accessing this partially interface class
// and let concrete classes implement all the details
class ControllableComponent : public ActorComponent
{
public:
    ControllableComponent();

    static const char* g_Name;
    virtual const char* VGetName() const override { return g_Name; }

    virtual bool VInit(TiXmlElement* data) override;
    virtual bool VInitDelegate(TiXmlElement* pData) { return true; }
    virtual TiXmlElement* VGenerateXml() override;
    virtual void VPostInit() override;

    bool IsActive() const { return m_Active; }
    void SetActive(bool active) { m_Active = active; }

    // Interface for subclasses
    virtual void VOnStartFalling() = 0;
    virtual void VOnLandOnGround(float fromHeight) = 0;
    virtual void VOnStartJumping() = 0;
    virtual bool VOnDirectionChange(Direction direction) = 0;
    virtual void VOnStopMoving() = 0;
    virtual void VOnRun() = 0;
    virtual void VOnClimb(bool bIsClimbingUp, bool bIsOnTopEdge) = 0;
    virtual void VOnStopClimbing() = 0;
    virtual void OnAttack() = 0;
    virtual void OnFire(bool outOfAmmo = false) = 0;
    virtual void OnFireEnded() = 0;
    virtual void OnDuck() = 0;
    virtual void OnStand() = 0;
    virtual void VOnAttachedToRope() = 0;
    virtual void VDetachFromRope() = 0;
    virtual bool VIsAttachedToRope() = 0;

    virtual bool CanMove() = 0;

    // Ducking out of an attack animation early - see the Claw implementation.
    // Default false: a controllable with no attack timing has nothing to break.
    virtual bool CanDuckDuringAttack() const { return false; }
    virtual bool IsActorFrozen() = 0;
    virtual bool IsDucking() = 0;

    virtual bool IsDying() = 0;
    virtual bool InPhysicsCapableState() = 0;

    virtual bool IsClimbing() = 0;

    virtual void SetFrozen(bool frozen) { m_bFrozen = frozen; }

    void SetMaxJumpHeight(int maxJumpHeight) { m_MaxJumpHeight = maxJumpHeight; }
    int GetMaxJumpHeight() { return m_MaxJumpHeight; }
    // Per-hero movement: PhysicsComponent multiplies the shared RunSpeed and
    // jump height by these. Claw keeps 1.0 (SCARLET_MECHANICS.md).
    virtual double RunSpeedScale() const { return 1.0; }
    virtual double JumpHeightScale() const { return 1.0; }

    void SetLookingUpTime(int32 msTime) { m_LookingUpTime = msTime; }
    void AddLookingUpTime(int32 msTime) { m_LookingUpTime += msTime; }

    void SetFrozenTime(int32 msTime) { m_FrozenTime = msTime; }
    void AddFrozenTime(int32 msTime) { m_FrozenTime += msTime; }

    void SetDuckingTime(int32 msTime) { m_DuckingTime = msTime; }
    void AddDuckingTime(int32 msTime) { m_DuckingTime += msTime; }

protected:
    bool m_Active;
    bool m_bFrozen;

    int m_DuckingTime;
    int m_LookingUpTime;
    int m_FrozenTime;

    int m_MaxJumpHeight;
};

// How long Claw is immune after being hit. This is what stops an enemy stood
// next to him from landing every single swing - in the 1997 original every
// other one misses, which is precisely what keeps a melee enemy from locking
// the player down.
//
// Measured on the device: a melee enemy swings every 754-788 ms. The old value
// of 500 ms expired before the next swing arrived, so every one of them
// connected. This has to outlast one swing without reaching the one after it,
// which puts it between ~790 and ~1500 ms.
//
// Death tiles (spikes, water) ignore this by design - see HealthComponent.

// Combat diagnostics: [HIT] (every hit on Claw, with its source, gap and
// stance), [SWORD] (every swing and what it was worth) and [TEETER] (how much
// of the sole still has ground under it). They are how the numbers below were
// measured rather than guessed, and they are off in released builds - each
// writes a line to log.txt on the SD card mid-frame, which is the very cost
// the asset warm-up exists to avoid. Define this to bring them back:
//
//   #define CLAW_COMBAT_DIAGNOSTICS

const int TAKE_DAMAGE_INVULNERABILITY_MS = 1000;

// The reach of a sword swing, as a box centred SWORD_AREA_OFFSET_X ahead of
// Claw. These two together decide where the swing does and does not connect:
// it covers from (offset - width/2) behind him to (offset + width/2) in front,
// so -25..+85 px as set here. The forward figure is the reach the engine has
// always had; the rearward one is what stops an enemy that Claw is standing on
// top of from being missed entirely.
const int SWORD_AREA_OFFSET_X = 30;
const int SWORD_AREA_WIDTH = 110;

enum ClawState
{
    ClawState_None,
    ClawState_Standing,
    ClawState_Walking,
    ClawState_Jumping,
    ClawState_Falling,
    ClawState_Climbing,
    ClawState_Ducking,
    ClawState_Shooting,
    ClawState_DuckShooting,
    ClawState_JumpShooting,
    ClawState_Attacking,
    ClawState_DuckAttacking,
    ClawState_JumpAttacking,
    ClawState_TakingDamage,
    ClawState_Dying,
    ClawState_HoldingRope,
    ClawState_Frozen,
    ClawState_Idle
};

class PositionComponent;
class PhysicsComponent;
class ActorRenderComponent;
class AnimationComponent;
class AmmoComponent;
class PowerupComponent;
class HealthComponent;
class FollowableComponent;
class ClawControllableComponent : 
    public ControllableComponent, 
    public AnimationObserver, 
    public HealthObserver
{
public:
    ClawControllableComponent();
    virtual ~ClawControllableComponent();

    static const char* g_Name;
    virtual const char* VGetName() const override { return g_Name; }

    virtual bool VInitDelegate(TiXmlElement* data) override;
    virtual void VPostInit() override; 
    virtual void VPostPostInit() override;
    virtual void VUpdate(uint32 msDiff) override;

    // Interface for subclasses
    virtual void VOnStartFalling() override;
    virtual void VOnLandOnGround(float fromHeight) override;
    virtual void VOnStartJumping() override;
    virtual bool VOnDirectionChange(Direction direction) override;
    virtual void VOnStopMoving() override;
    virtual void VOnRun() override;
    virtual void VOnClimb(bool bIsClimbingUp, bool bIsOnTopEdge) override;
    virtual void VOnStopClimbing() override;
    virtual void OnAttack() override;
    virtual void OnFire(bool outOfAmmo = false) override;
    virtual void OnFireEnded() override;
    virtual void OnDuck() override;

    virtual void VOnAttachedToRope() override;
    virtual void VDetachFromRope() override;
    virtual bool VIsAttachedToRope() override { return m_State == ClawState_HoldingRope; }

    virtual bool CanMove() override;

    // Ducking is the one input that may break an attack animation early, and
    // only once the shot or swing has actually landed. Holding left or right
    // does not: the original plays the firing animation out. Separate from
    // CanMove for exactly that reason.
    virtual bool CanDuckDuringAttack() const override
    {
        return !IsAttackControlLocked() &&
            ((m_State == ClawState_Shooting) ||
             (m_State == ClawState_Attacking) ||
             (m_State == ClawState_DuckAttacking) ||
             (m_State == ClawState_DuckShooting));
    }
    virtual bool IsActorFrozen() override;
    virtual bool IsDucking() override;
    virtual void OnStand() override;

    virtual bool IsDying() override { return m_State == ClawState_Dying; }
    virtual bool InPhysicsCapableState() override { return (m_State != ClawState_Dying && m_State != ClawState_TakingDamage); }

    // Feels abit hacky
    virtual bool IsClimbing() override;

    bool IsHoldingRope() { return m_State == ClawState_HoldingRope; }

    void OnClawKilledEnemy(DamageType killDamageType, Actor* pKilledEnemyActor);

    // AnimationObserver API
    virtual void VOnAnimationFrameChanged(Animation* pAnimation, AnimationFrame* pLastFrame, AnimationFrame* pNewFrame) override;
    virtual void VOnAnimationLooped(Animation* pAnimation) override;

    // HealthObserver API
    virtual void VOnHealthBelowZero(DamageType damageType, int sourceActorId) override;
    virtual void VOnHealthChanged(int32 oldHealth, int32 newHealth, DamageType damageType, Point impactPoint, int sourceActorId) override;

private:
    void BossFightStartedDelegate(IEventDataPtr pEvent);
    void BossFightEndedDelegate(IEventDataPtr pEvent);

    void SetCurrentPhysicsState();

    // The 1997 original wobbles ("teeter") when Claw stops with half of himself
    // hanging over the lip of a platform, and holds that pose until the player
    // steps back or drops off. The animation and its sound are in CLAW.REZ and
    // already loaded; nothing ever played them.
    void UpdateTeeterState();

    bool m_bIsTeetering = false;
    bool IsAttackingOrShooting();

    bool m_bIsInBossFight;

    int m_TakeDamageDuration;
    int m_TakeDamageTimeLeftMs;

    int m_ThrowingTime;

    // Optional presentation for the solo player, owned only for this level.
    shared_ptr<struct SoloScarlet> m_SoloScarlet;
    ClawState m_State;
    ClawState m_LastState;

    // An attack has two independent clocks, and conflating them is what the
    // engine used to do - a single m_State meant "still attacking", so control
    // and rate of attack came back at the same moment, at the end of the
    // animation. Kept apart here:
    //
    //   m_AttackLockMs      - how long the player stays locked out of moving
    //   m_AttackCooldownMs  - how long until another attack may start
    //
    // The cooldown cannot be derived from m_State any more, because moving
    // overwrites it; that is precisely how the sword became spammable once
    // control was handed back early.
    uint32 m_AttackLockMs;
    uint32 m_AttackCooldownMs;

    void BeginAttackTiming();
    bool IsAttackControlLocked() const { return m_AttackLockMs > 0; }

    std::vector<std::string> m_TakeDamageSoundList;
    std::vector<std::string> m_IdleQuoteSoundList;
    uint32 m_IdleTime;

    unique_ptr<PrimeSearch> m_pIdleQuotesSequence;

    Direction m_Direction;
    PhysicsComponent* m_pPhysicsComponent;
    AnimationComponent* m_pClawAnimationComponent;
    ActorRenderComponent* m_pRenderComponent;
    PositionComponent* m_pPositionComponent;
    AmmoComponent* m_pAmmoComponent;
    PowerupComponent* m_pPowerupComponent;
    HealthComponent* m_pHealthComponent;
    FollowableComponent* m_pExclamationMark;
};

#endif
