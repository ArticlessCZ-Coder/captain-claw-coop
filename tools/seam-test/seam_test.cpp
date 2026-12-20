// Measures how often a running Claw gets stuck on seams in the ground.
//
// Builds Claw's body exactly as ClawPhysics::VAddDynamicActor does (40x90 px,
// head circle, chamfered sole, torso box, foot sensor; gravity scale 4,
// friction 0, density 0.5) and runs him at RunSpeed across a floor of
// separate 64 px boxes, the way the level tiles end up in Box2D. Each run
// uses a different start offset and frame-time jitter, because whether the
// sole catches depends on both. Runs with and without SeamFilter.
//
// Build and run: tools/seam-test/run.sh (see MIYOO_PORT.md, "Seams in the
// ground").

#include <Box2D/Box2D.h>
#include "../../OpenClaw/Engine/Physics/SeamFilter.h"
#include <cstdio>
#include <cstdlib>
#include <vector>

static const float PPM = 75.0f;           // METERS_TO_PIXELS in ClawPhysics.h
static const uint16 CONTROLLER = 0x2;     // CollisionFlag_Controller
static const uint16 SOLID = 0x4;          // any non-player category
static const float RUN_SPEED = 4.5f;      // GlobalOptions::runSpeed (m/s)
static float px(float p) { return p / PPM; }

class Listener : public b2ContactListener
{
public:
    explicit Listener(bool bFilter) : m_bFilter(bFilter), m_Filter(CONTROLLER, PPM) { }
    void PreSolve(b2Contact* c, const b2Manifold*) override { if (m_bFilter) m_Filter.PreSolve(c); }
    void EndContact(b2Contact* c) override { if (m_bFilter) m_Filter.EndContact(c); }
    bool m_bFilter;
    SeamFilter m_Filter;
};

// Copy of ClawPhysics::VAddDynamicActor's shapes for a 40x90 body.
// bOldFoot: the capsule foot used before commit c3e1cc7 (a circle as wide as
// the body), kept to compare how tall a step each shape can climb.
static b2Body* CreateClaw(b2World& world, float xPx, float yPx, bool bOldFoot)
{
    b2Vec2 size(px(40), px(90));
    b2BodyDef bd;
    bd.type = b2_dynamicBody;
    bd.allowSleep = false;
    bd.fixedRotation = true;
    bd.position.Set(px(xPx), px(yPx));
    b2Body* body = world.CreateBody(&bd);
    body->SetGravityScale(4.0f);

    b2FixtureDef fd;
    fd.density = 0.5f;
    fd.friction = 0.0f;
    fd.filter.categoryBits = CONTROLLER;

    b2CircleShape head;
    head.m_p.Set(0, (size.x / 2 - size.y / 2) + px(5));
    head.m_radius = size.x / 2;
    fd.shape = &head;
    body->CreateFixture(&fd);

    if (bOldFoot)
    {
        b2CircleShape foot;
        foot.m_p.Set(0, (size.y / 2 - size.x / 2) + px(10));
        foot.m_radius = size.x / 2;
        fd.shape = &foot;
        body->CreateFixture(&fd);
    }
    const float footTop = (size.y - size.x) / 2;
    const float footBottom = size.y / 2 + px(10);
    const float footHalfWidth = size.x / 2 - px(2);
    const float chamfer = px(8);
    b2Vec2 v[6] = {
        b2Vec2(-footHalfWidth, footTop), b2Vec2(footHalfWidth, footTop),
        b2Vec2(footHalfWidth, footBottom - chamfer), b2Vec2(footHalfWidth - chamfer, footBottom),
        b2Vec2(-footHalfWidth + chamfer, footBottom), b2Vec2(-footHalfWidth, footBottom - chamfer),
    };
    b2PolygonShape poly;
    if (!bOldFoot)
    {
        poly.Set(v, 6);
        fd.shape = &poly;
        body->CreateFixture(&fd);
    }

    poly.SetAsBox(size.x / 2 - px(2), (size.y - size.x) / 2);
    fd.shape = &poly;
    body->CreateFixture(&fd);

    poly.SetAsBox(size.x / 2 - px(2), px(12), b2Vec2(0, size.y / 2 + px(10)), 0);
    fd.shape = &poly;
    fd.isSensor = true;
    body->CreateFixture(&fd);
    return body;
}

struct Result { int runs = 0; int stuck = 0; unsigned ignored = 0; };

// lipPx: each next box is this much higher (positive) or lower (negative).
static Result RunScenario(bool bFilter, bool bOldFoot, float lipPx, int runs)
{
    Result r;
    for (int run = 0; run < runs; run++)
    {
        b2World world(b2Vec2(0, 9.8f));
        Listener listener(bFilter);
        world.SetContactListener(&listener);

        // Floor: 40 separate 64x64 boxes, like unmerged tiles.
        const int boxes = 40;
        float top = 600;
        for (int i = 0; i < boxes; i++)
        {
            b2BodyDef bd;
            b2Body* ground = world.CreateBody(&bd);
            b2PolygonShape box;
            box.SetAsBox(px(32), px(32), b2Vec2(px(i * 64 + 32), px(top + 32)), 0);
            b2FixtureDef fd;
            fd.shape = &box;
            fd.friction = 0.18f;
            fd.filter.categoryBits = SOLID;
            ground->CreateFixture(&fd);
            top -= lipPx;
        }

        // Start somewhere over the first two boxes, standing.
        srand(run * 7919 + 17);
        float startX = 40 + (rand() % 6400) / 100.0f;
        b2Body* claw = CreateClaw(world, startX, 600 - 55 - 2, bOldFoot);
        for (int i = 0; i < 60; i++)
            world.Step(1.0f / 60, 10, 8);

        // Run right. Frame time 12-22 ms, like the variable step in VOnUpdate.
        float lastX = claw->GetPosition().x;
        int stillFrames = 0;
        bool bStuck = false;
        float endX = px((boxes - 3) * 64);
        for (int frame = 0; frame < 4000 && claw->GetPosition().x < endX; frame++)
        {
            b2Vec2 vel = claw->GetLinearVelocity();
            if (vel.y < -2) vel.y = -2; // PhysicsComponent caps upward speed
            claw->SetLinearVelocity(b2Vec2(RUN_SPEED, vel.y));
            float dt = (12 + rand() % 11) / 1000.0f;
            world.Step(dt, 10, 8);

            float x = claw->GetPosition().x;
            stillFrames = (x - lastX < px(0.5f)) ? stillFrames + 1 : 0;
            lastX = x;
            if (stillFrames > 20) { bStuck = true; break; }
        }
        r.runs++;
        if (bStuck) r.stuck++;
        r.ignored += listener.m_Filter.GetIgnoredCount();
    }
    return r;
}

int main()
{
    const float lips[] = { 0, 0.5f, 1, 2, 4, 6, 8, 9, 10, 12, 14, 15, 16, 17, 18, 20, 24, -4, -8, -16 };
    const int runs = 200;
    int failures = 0;
    printf("Stuck runs out of %d. Positive lip = each next box is higher.\n", runs);
    printf("lip px | old round foot | flat sole | flat sole + filter (max %.0f px) | contacts ignored\n", SEAM_MAX_STEP_PX);
    for (float lip : lips)
    {
        Result old = RunScenario(false, true, lip, runs);
        Result off = RunScenario(false, false, lip, runs);
        Result on = RunScenario(true, false, lip, runs);
        printf("%6.1f | %4d | %4d | %4d | %u\n", lip, old.stuck, off.stuck, on.stuck, on.ignored);
        // Every lip the filter covers must let him through.
        if (lip <= SEAM_MAX_STEP_PX && on.stuck > 0) failures++;
    }
    printf(failures ? "FAIL\n" : "PASS\n");
    return failures ? 1 : 0;
}
