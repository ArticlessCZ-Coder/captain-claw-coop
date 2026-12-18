#ifndef __RAUX_CONTROLLABLE_COMPONENT_H__
#define __RAUX_CONTROLLABLE_COMPONENT_H__

#include "ControllableComponent.h"
#include "AnimationComponent.h"
#include "ControllerComponents/HealthComponent.h"
#include "../../Events/EventMgr.h"

// Le Rauxe driven by a person with a gamepad, for the PvP arena (see PvP.h).
//
// He moves on exactly the same physics as Claw: the body is built the same
// way and PhysicsComponent drives him through the ControllableComponent
// interface, so running, jumping and falling behave identically. What this
// class adds is his own moveset, taken from the boss's animations in
// /LEVEL2/ANIS/RAUX: advance, jump, fall, strike, stab, block and the hit and
// death poses. He cannot climb, duck or shoot - those animations do not exist.
//
// It also keeps score: a round ends when either fighter dies, and both are put
// back at their starting places with full health.
enum RauxState
{
    RauxState_Standing,
    RauxState_Walking,
    RauxState_Jumping,
    RauxState_Falling,
    RauxState_Attacking,
    RauxState_Blocking,
    RauxState_TakingDamage,
    RauxState_Dying,
};

class PositionComponent;
class PhysicsComponent;
class ActorRenderComponent;

class RauxControllableComponent :
    public ControllableComponent,
    public AnimationObserver,
    public HealthObserver
{
public:
    RauxControllableComponent();
    virtual ~RauxControllableComponent();

    static const char* g_Name;
    virtual const char* VGetName() const override { return g_Name; }

    virtual bool VInitDelegate(TiXmlElement* pData) override;
    virtual void VPostInit() override;
    virtual void VPostPostInit() override;
    virtual void VUpdate(uint32 msDiff) override;

    // ControllableComponent API, called by PhysicsComponent
    virtual void VOnStartFalling() override;
    virtual void VOnLandOnGround(float fromHeight) override;
    virtual void VOnStartJumping() override;
    virtual bool VOnDirectionChange(Direction direction) override;
    virtual void VOnStopMoving() override;
    virtual void VOnRun() override;
    virtual void VOnClimb(bool bIsClimbingUp, bool bIsOnTopEdge) override { }
    virtual void VOnStopClimbing() override { }
    virtual void OnAttack() override;
    virtual void OnFire(bool outOfAmmo = false) override { }
    virtual void OnFireEnded() override { }
    virtual void OnDuck() override { }
    virtual void OnStand() override { }
    virtual void VOnAttachedToRope() override { }
    virtual void VDetachFromRope() override { }
    virtual bool VIsAttachedToRope() override { return false; }

    virtual bool CanMove() override;
    virtual bool IsActorFrozen() override { return false; }
    virtual bool IsDucking() override { return false; }
    virtual bool IsDying() override { return m_State == RauxState_Dying; }
    virtual bool InPhysicsCapableState() override
    {
        return m_State != RauxState_Dying && m_State != RauxState_TakingDamage;
    }
    virtual bool IsClimbing() override { return false; }

    // AnimationObserver API
    virtual void VOnAnimationFrameChanged(Animation* pAnimation, AnimationFrame* pLastFrame, AnimationFrame* pNewFrame) override;
    virtual void VOnAnimationLooped(Animation* pAnimation) override;

    // HealthObserver API
    virtual void VOnHealthChanged(int32 oldHealth, int32 newHealth, DamageType damageType, Point impactPoint, int sourceActorId) override;
    virtual void VOnHealthBelowZero(DamageType damageType, int sourceActorId) override;
    virtual bool VCanResistDamage(DamageType damageType, Point impactPoint) override;
    virtual void VOnResistDamage(DamageType damageType, Point impactPoint) override;

private:
    void ReadInput(uint32 msDiff);
    void StartAttack(const std::string& animName);
    void SpawnAttackDamage();
    void ReturnToPhysicsState();
    void SendHealthToHud();

    void ClawDiedDelegate(IEventDataPtr pEvent);
    void ResetRound();

    RauxState m_State;
    Direction m_Direction;

    // The attack currently playing, and whether its blow has been dealt yet.
    std::string m_AttackAnim;
    bool m_bAttackHitDone;
    bool m_bAirAttack;

    int m_InvulnerableMs;
    int m_RoundResetMs;

    AnimationComponent* m_pAnimationComponent;
    ActorRenderComponent* m_pRenderComponent;
    PositionComponent* m_pPositionComponent;
    PhysicsComponent* m_pPhysicsComponent;
    HealthComponent* m_pHealthComponent;
};

#endif
