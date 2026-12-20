#ifndef __HUDSCENENODE_H__
#define __HUDSCENENODE_H__

#include "../SharedDefines.h"
#include "../Scene/SceneNodes.h"

class SDL2HUDSceneNode : public SceneNode
{
public:
    SDL2HUDSceneNode(const uint32 actorId,
        BaseRenderComponent* pRenderComponent,
        RenderPass renderPass,
        Point position,
        bool visible);

    virtual ~SDL2HUDSceneNode();

    // Interface overrides
    virtual void VRender(Scene* pScene);
    // Draw the same animation for the partner, independent of P1 weapon visibility.
    void DrawIcon(SDL_Renderer* renderer, CameraNode* camera, bool partner, bool lives = false);
    // Move the shared 144-pixel treasure counter and stopwatch together.
    static int SharedOffset(int width) { return (width - 144) / 2; }
    // The pistol sprite includes the gold plate behind the ammo digits.
    void SetPistolIcon() { m_PistolIcon = true; }
    void SetLivesIcon() { m_LivesIcon = true; }
    void SetSharedCounter() { m_SharedCounter = true; }
    virtual bool IsVisible(Scene* pScene) const { return m_IsActive; }
    virtual void SetVisible(bool visible) { m_IsActive = visible; }

protected:
    bool m_PistolIcon = false;
    bool m_LivesIcon = false; // Allows a different portrait on the multiplier plate.
    bool m_IsActive;
    bool m_SharedCounter = false; // Only the score and stopwatch share the center.
};

#endif