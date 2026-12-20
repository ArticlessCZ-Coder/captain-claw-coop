#ifndef __PHYSICSCONTACTLISTENER_H__
#define __PHYSICSCONTACTLISTENER_H__

#include <Box2D/Box2D.h>
#include "SeamFilter.h"

class PhysicsContactListener : public b2ContactListener
{
public:
    PhysicsContactListener();

    virtual void BeginContact(b2Contact* pContact) override;
    virtual void EndContact(b2Contact* pContact) override;

    virtual void PreSolve(b2Contact* pContact, const b2Manifold* pOldManifold) override;
    virtual void PostSolve(b2Contact* pContact, const b2ContactImpulse* pImpulse) override;

    SeamFilter& GetSeamFilter() { return m_SeamFilter; }

private:
    // Steps players over small lips between tiles (SeamFilter.h, PHYSICS.md).
    SeamFilter m_SeamFilter;
};

#endif