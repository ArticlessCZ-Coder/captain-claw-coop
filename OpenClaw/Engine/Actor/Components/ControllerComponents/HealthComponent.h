#ifndef ___HEALTHCOMPONENT_H__
#define ___HEALTHCOMPONENT_H__

#include "../../ActorComponent.h"
#include "../../../Util/Subject.h"

class HealthObserver;
class HealthSubject : public Subject<HealthObserver>
{
public:
    void NotifyHealthChanged(int32 oldHealth, int32 newHealth, DamageType damageType, Point impactPoint, int sourceActorId);
    void NotifyHealthBelowZero(DamageType damageType, int sourceActorId);
    bool AskCanResistDamage(DamageType damageType, Point impactPoint);
    void NotifyResistDamage(DamageType damageType, Point impactPoint);
};

class HealthObserver
{
public:
    virtual void VOnHealthChanged(int32 oldHealth, int32 newHealth, DamageType damageType, Point impactPoint, int sourceActorId) { }
    virtual void VOnHealthBelowZero(DamageType damageType, int sourceActorId) { }
    virtual bool VCanResistDamage(DamageType damageType, Point impactPoint) { return false; }
    virtual void VOnResistDamage(DamageType damageType, Point impactPoint) { }
};

class HealthComponent : public ActorComponent, public HealthSubject
{
public:
    HealthComponent();

    static const char* g_Name;
    virtual const char* VGetName() const override { return g_Name; }

    virtual bool VInit(TiXmlElement* data) override;
    virtual void VPostInit() override;
    virtual TiXmlElement* VGenerateXml() override;

    int32 GetHealth() { return m_CurrentHealth; }
    int GetMaxHealth() { return m_MaxHealth; }

    void AddHealth(int32 health, DamageType damageType, Point impactPoint, int sourceActorId);
    void SetCurrentHealth(int32 health);
    int32 GetCurrentHealth() { return m_CurrentHealth; }
    bool HasMaxHealth() { return m_CurrentHealth >= m_MaxHealth; }
    void SetMaxHealth() { SetCurrentHealth(m_MaxHealth); }
    // Changes the ceiling itself (Scarlet has less than the XML's 100) and
    // clamps the current health to it.
    void SetMaxHealthLimit(int32 maxHealth) { m_MaxHealth = maxHealth; if (m_CurrentHealth > m_MaxHealth) m_CurrentHealth = m_MaxHealth; }

    bool IsInvulnerable() { return m_bInvulnerable; }
    void SetInvulnerable(bool invulnerable) { m_bInvulnerable = invulnerable; }

private:
    void BroadcastHealthChanged(int32 oldHealth, int32 newHealth, DamageType damageType, Point impactPoint, int sourceActorId, bool isInitial = false);

    bool m_IsController;
    bool m_bInvulnerable;

    // An enemy hurts you two ways: its swing (DamageType_MeleeAttack) and the
    // damage aura it carries (DamageType_None), which pulses on its own clock.
    // The aura therefore fires the instant the post-hit invulnerability expires,
    // so a single enemy lands two hits in quick succession where the original
    // lands one. An aura tick from an actor that has already hurt you is ignored
    // until its next attack cycle would have come round anyway.
    int m_LastDamageSourceActorId;
    uint32 m_LastDamageTimeMs;

    int32 m_MaxHealth;
    int32 m_CurrentHealth;
};

#endif
