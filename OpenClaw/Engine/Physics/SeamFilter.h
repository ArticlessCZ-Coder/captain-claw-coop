#ifndef __SEAM_FILTER_H__
#define __SEAM_FILTER_H__

// Lets a running player step over small lips in the level geometry instead
// of running on the spot against them.
//
// The ground is a grid of separate axis-aligned boxes: one per tile collision
// rectangle, merged only along runs of the same tile (BaseGameLogic::
// CollideableTileCreatedDelegate). Neighbouring tiles often differ in height
// by a few pixels. Claw's old foot was a circle as wide as his body, and a
// circle rides up any lip lower than about its radius: tools/seam-test
// measured it climbing 17 px and stopping at 18 px. The flat, chamfered sole
// in ClawPhysics::VAddDynamicActor (it stops him sliding off platform edges)
// climbs only what its 8 px chamfer covers. From 9 px up Box2D picks the
// next box's vertical side as the contact face, the normal is horizontal,
// the solver cancels the run speed, and he is stuck in front of a step that
// is too small to see. That is the "invisible obstacle".
//
// The filter turns such a contact off for as long as it stays a side contact
// against a lip no taller than SEAM_MAX_STEP_PX. The body keeps standing on
// the box it is on. As the sole moves over the next box, Box2D switches to
// its top face, the contact is turned back on and lifts the player onto it,
// so the sole climbs what the old circle climbed and still stands flat on
// edges.
//
// Only the lowest solid fixture of a player body (the sole) is filtered,
// only against static or kinematic geometry, and only while the player is
// not moving fast vertically, so falls, jumps and real walls behave as
// before.
//
// This copy of Box2D keeps a contact's enabled flag between steps (the
// re-enable in b2Contact::Update is commented out, the one-way platforms in
// PhysicsContactListener::BeginContact rely on it). That is why the filter
// remembers which contacts it turned off and turns back on only those.
//
// Pure Box2D on purpose: tools/seam-test builds it outside the game to
// measure it. See PHYSICS.md.

#include <Box2D/Box2D.h>
#include <cmath>
#include <unordered_set>

// Tallest lip the sole steps over: what the old round foot climbed
// (tools/seam-test: 17 px passes, 18 px stops both shapes).
const float SEAM_MAX_STEP_PX = 16.0f;
// Above this vertical speed (m/s) the player is jumping or falling, and a
// side contact is a real collision with a ledge, not a seam.
const float SEAM_MAX_VERTICAL_SPEED = 1.0f;
// A normal at least this far from vertical counts as a side contact. The
// 45 degree chamfer gives 0.707.
const float SEAM_MIN_SIDE_NORMAL = 0.5f;

class SeamFilter
{
public:
    // playerCategory: the collision category bits of player bodies.
    // pixelsPerMeter: the world scale, to convert SEAM_MAX_STEP_PX.
    SeamFilter(uint16 playerCategory, float pixelsPerMeter)
        : m_PlayerCategory(playerCategory),
          m_MaxStep(SEAM_MAX_STEP_PX / pixelsPerMeter),
          m_IgnoredCount(0) { }

    // Call from b2ContactListener::PreSolve.
    void PreSolve(b2Contact* pContact)
    {
        bool bSeam = IsSeamContact(pContact);
        bool bIgnoredByUs = m_Ignored.count(pContact) > 0;
        if (bSeam && pContact->IsEnabled())
        {
            pContact->SetEnabled(false);
            m_Ignored.insert(pContact);
            m_IgnoredCount++;
        }
        else if (!bSeam && bIgnoredByUs)
        {
            pContact->SetEnabled(true);
            m_Ignored.erase(pContact);
        }
    }

    // Call from b2ContactListener::EndContact: Box2D reuses contact memory.
    void EndContact(b2Contact* pContact)
    {
        m_Ignored.erase(pContact);
    }

    // How many times a seam contact was turned off, for logs and tests.
    unsigned GetIgnoredCount() const { return m_IgnoredCount; }

private:
    static b2Fixture* LowestSolidFixture(b2Body* pBody)
    {
        b2Fixture* pLowest = nullptr;
        for (b2Fixture* f = pBody->GetFixtureList(); f; f = f->GetNext())
        {
            if (f->IsSensor())
                continue;
            if (!pLowest || f->GetAABB(0).upperBound.y > pLowest->GetAABB(0).upperBound.y)
                pLowest = f;
        }
        return pLowest;
    }

    bool IsSeamContact(b2Contact* pContact) const
    {
        b2Fixture* pA = pContact->GetFixtureA();
        b2Fixture* pB = pContact->GetFixtureB();
        if (pA->IsSensor() || pB->IsSensor())
            return false;

        // Which fixture is the player's sole, and which the level geometry.
        b2Fixture* pSole = nullptr;
        b2Fixture* pOther = nullptr;
        float normalSign = 1.0f; // world normal points from A to B
        if (IsPlayerSole(pA) && pB->GetBody()->GetType() != b2_dynamicBody)
        {
            pSole = pA; pOther = pB;
        }
        else if (IsPlayerSole(pB) && pA->GetBody()->GetType() != b2_dynamicBody)
        {
            pSole = pB; pOther = pA; normalSign = -1.0f;
        }
        else
        {
            return false;
        }

        if (std::fabs(pSole->GetBody()->GetLinearVelocity().y) > SEAM_MAX_VERTICAL_SPEED)
            return false;

        b2WorldManifold manifold;
        pContact->GetWorldManifold(&manifold);
        b2Vec2 normal = normalSign * manifold.normal; // from the sole outwards
        if (std::fabs(normal.x) < SEAM_MIN_SIDE_NORMAL)
            return false;

        // AABBs include each shape's skin radius; take it off both.
        float sole = pSole->GetAABB(0).upperBound.y - pSole->GetShape()->m_radius;
        float top = pOther->GetAABB(0).lowerBound.y + pOther->GetShape()->m_radius;
        float lip = sole - top; // y grows downwards: positive = top above sole
        return lip >= -m_MaxStep && lip <= m_MaxStep;
    }

    bool IsPlayerSole(b2Fixture* pFixture) const
    {
        b2Body* pBody = pFixture->GetBody();
        return pBody->GetType() == b2_dynamicBody &&
            (pFixture->GetFilterData().categoryBits & m_PlayerCategory) != 0 &&
            LowestSolidFixture(pBody) == pFixture;
    }

    uint16 m_PlayerCategory;
    float m_MaxStep;
    unsigned m_IgnoredCount;
    std::unordered_set<b2Contact*> m_Ignored;
};

#endif
