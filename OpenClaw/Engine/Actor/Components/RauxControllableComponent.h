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
    virtual void VOnClimb(bool up, bool top) override;
    virtual void VOnStopClimbing() override { m_ClimbPaused = true; }
    virtual void OnAttack() override;
    virtual void OnFire(bool outOfAmmo = false) override { }
    virtual void OnFireEnded() override { }
    virtual void OnDuck() override { m_Ducked = !m_ScarletFrames.empty(); }
    virtual void OnStand() override { m_Ducked = false; }
    bool CanDuckDuringAttack() const override
    {
        return m_State == RauxState_Attacking &&
            (m_AttackAnim == "duckslash" || (m_AttackAnim == "ranged" && m_ShotLow));
    }
    virtual void VOnAttachedToRope() override;
    virtual void VDetachFromRope() override;
    virtual bool VIsAttachedToRope() override { return m_OnRope; }

    virtual bool CanMove() override;
    // Scarlet is quicker and jumps higher than Claw; Le Rauxe keeps his pace.
    double RunSpeedScale() const override;
    double JumpHeightScale() const override;
    virtual bool IsActorFrozen() override { return false; }
    virtual bool IsDucking() override { return m_Ducked; }
    virtual bool IsDying() override { return m_State == RauxState_Dying; }
    virtual bool InPhysicsCapableState() override
    {
        return m_State != RauxState_Dying && m_State != RauxState_TakingDamage;
    }
    virtual bool IsClimbing() override;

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
    // A beaten boss starts a conversation (DIALOGUE_RULES.md, boss_down).
    void BossFightEndedDelegate(IEventDataPtr pEvent);
    // Co-op conversations that come from watching both players each frame:
    // partner_low and personal_space (DIALOGUE_RULES.md).
    void UpdateConversations(uint32 msDiff, Actor* pClaw);
    void ResetRound();

    void UpdateScarlet(uint32 msDiff);
    std::vector<std::shared_ptr<class Image>> m_ScarletFrames;
    RauxState m_LastPoseState = RauxState_Standing;
    uint32 m_PoseMs = 0;
    // Index into the walk cycle at the last update, -1 when not walking, so
    // a footstep plays once as the cycle reaches a step frame.
    int m_StepFrame = -1;
    uint32 m_PartnerId = INVALID_ACTOR_ID;
    // How long Scarlet has been outside the camera view; a bubble starts at
    // OFFSCREEN_BUBBLE_MS.
    uint32 m_SeparatedMs = 0;
    bool m_ShotLow = false;
    bool m_ShotAir = false;
    uint32 m_ChargeMs = 0;
    int m_ShotFrame = 26;
    static constexpr uint32 KnifeIntervalMs = 4000;
    void UpdateRanged(uint32 msDiff, bool pressed, bool held, bool cycle);
    void UpdateCoop(uint32 msDiff);
    void Rejoin(const Point& position, bool revive);

    // Co-op camera (COOP.md, "Camera"): works out Coop().cameraFocus.
    void UpdateCameraFocus(const Point& clawPos, bool clawSteady, bool clawAlive);
    // A spot on the same floor beside the leader where Scarlet can stand,
    // or the leader's own position when none is safe. preferSide: -1 left, 1 right.
    Point FindSpotBeside(const Point& leader, int preferSide);

    // The co-op bubble (COOP.md, "Bubble"): Scarlet floats to Claw with her
    // body switched off in Box2D and pops once he stands on ground.
    void StartBubble(const char* reason, bool revive);
    void UpdateBubble(uint32 msDiff, const Point& clawPos, bool clawGrounded);
    void EndBubble(const Point& spot);
    bool m_Bubble = false;
    uint32 m_BubbleMs = 0;
    // How long the pad has been left alone, for Scarlet's idle line.
    uint32 m_IdleMs = 0;
    // Health of each player at the last frame, -1 before the first one, so
    // partner_low starts when health crosses ScarletVoice::LOW_HEALTH.
    int m_LastClawHealth = -1;
    int m_LastHealth = -1;
    // How long both have been on one rope or ladder; -1 once personal_space
    // has been said, until they part.
    int m_SharedClimbMs = 0;

    // Mario-style vertical lock: the height each player last stood at. The
    // camera follows that, not every jump, and only moves up when a player
    // climbs well above it; a fall below it is followed at once.
    double m_ClawFloorY = 0;
    double m_ScarletFloorY = 0;
    bool m_bFloorsKnown = false;
    bool m_OnRope = false;
    bool m_ClimbPaused = false;
    bool m_ClimbUp = false;
    bool m_ClimbTop = false;
    uint32 m_TraversalMs = 0;
    bool m_Ducked = false;
    bool m_DownHeld = false;
    uint32 m_LookMs = 0;
    uint32 m_LandingMs = 0;
    uint32 m_EdgeMs = 0;
    int StandingPose(uint32 msDiff);
    uint32 m_JumpCount = 0;
    uint32 m_FlipMs = 0;
    uint32 m_AttackMs = 0;
    bool m_Flipping = false;
    bool m_Backflip = false; // Reverse the usual forward rotation on a quick turn.
    bool m_FlipRight = false; // Hold visual facing while air control stays live.
    int m_JumpInputX = 0; // Input is read before physics confirms takeoff.
    uint32 m_RunLeftMs = 0, m_RunRightMs = 0; // Recent ground movement only.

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
