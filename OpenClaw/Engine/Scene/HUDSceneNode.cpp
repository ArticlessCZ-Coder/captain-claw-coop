#include "Scene.h"
#include "HUDSceneNode.h"
#include "../GameApp/Coop.h"
#include "../GameApp/Solo.h"
#include "../Actor/Components/RenderComponent.h"
#include "../Graphics2D/Image.h"
#include "../GameApp/BaseGameApp.h"

SDL2HUDSceneNode::SDL2HUDSceneNode(const uint32 actorId,
    BaseRenderComponent* pRenderComponent,
    RenderPass renderPass,
    Point position,
    bool visible)
    : SceneNode(actorId, pRenderComponent, renderPass, position, 0)
{
    m_IsActive = visible;
}

SDL2HUDSceneNode::~SDL2HUDSceneNode()
{

}

void SDL2HUDSceneNode::VRender(Scene* pScene)
{
    if (!IsVisible(pScene))
    {
        return;
    }

    DrawIcon(pScene->GetRenderer(), pScene->GetCamera().get(), false);
}

void SDL2HUDSceneNode::DrawIcon(SDL_Renderer* renderer, CameraNode* camera, bool partner, bool lives)
{
    const int width = (int)(camera->GetWidth() / g_pApp->GetScale().x);
    HUDRenderComponent* hrc = static_cast<HUDRenderComponent*>(m_pRenderComponent);

    shared_ptr<Image> actorImage = MakeStrongPtr(hrc->GetCurrentImage());
    if (!actorImage)
    {
        LOG_WARNING("Trying to render actor without active image. ActorId: " + ToStr(m_Properties.GetActorId()));
        return;
    }

    int offsetX = hrc->IsMirrored() ? -actorImage->GetOffsetX() : actorImage->GetOffsetX();
    int offsetY = hrc->IsInverted() ? -actorImage->GetOffsetY() : actorImage->GetOffsetY();

    int x = (int32)(m_Properties.GetPosition().x - actorImage->GetWidth() / 2 + offsetX);
    if (hrc->IsAnchoredRight())
    {
        x += width;
    }
    int32 y = (int)(m_Properties.GetPosition().y - actorImage->GetHeight() / 2 + offsetY);
    if (hrc->IsAnchoredBottom())
    {
        y += (int)((camera->GetHeight()) / g_pApp->GetScale().y);
    }

    // HACK: Pistol and magic first frame has incorrect offset...
    if (hrc->IsAnchoredRight() && actorImage->GetWidth() == 52 && actorImage->GetHeight() == 14 && actorImage->GetOffsetY() == 1)
    {
        y += 2;
    }
    else if (hrc->IsAnchoredRight() && actorImage->GetWidth() == 52 && actorImage->GetHeight() == 21 && actorImage->GetOffsetY() == -2)
    {
        y += 2;
    }

    SDL_Rect renderRect =
    {
        x,
        y,
        actorImage->GetWidth(),
        actorImage->GetHeight()
    };

    SDL_Rect source = { 0, 0, renderRect.w, renderRect.h };
    // Keep the 26-pixel counter half of the 52-pixel pistol PID for knives.
    if (m_PistolIcon && (partner || SelectedHero() == SoloHero::Scarlet))
    {
        // Mirror the same rounded end beneath the blade, without stretching
        // the border pixels or copying any of the original pistol.
        source.w = renderRect.w = 26;
        SDL_Rect blade = renderRect;
        blade.x = partner ? width - x - 2 * source.w : x + source.w;
        SDL_RenderCopyEx(renderer, actorImage->GetTexture(), &source, &blade, 0, nullptr,
            partner ? SDL_FLIP_NONE : SDL_FLIP_HORIZONTAL);
    }
    if (partner)
    {
        // Keep only the gold multiplier plate, leaving the head to Scarlet.
        if (lives) source.w = renderRect.w = 21;
        renderRect.x = width - x - renderRect.w;
    }
    else if (m_LivesIcon && SelectedHero() == SoloHero::Scarlet)
        source.w = renderRect.w = 21; // Keep only the original gold plate.
    else if (m_SharedCounter && Coop().enabled) renderRect.x += SharedOffset(width);
    SDL_RenderCopyEx(renderer, actorImage->GetTexture(), &source, &renderRect, 0, NULL,
        hrc->IsMirrored() != partner ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE);
}