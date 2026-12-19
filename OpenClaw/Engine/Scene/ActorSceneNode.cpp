#include "Scene.h"
#include "ActorSceneNode.h"
#ifdef _WIN32
#include "../GameApp/OnlineView.h"
#endif
#include "../Actor/Components/RenderComponent.h"
#include "../Graphics2D/Image.h"
#include "../GameApp/Coop.h"
#include <SDL2/SDL2_gfxPrimitives.h>
#include <cmath>

SDL2ActorSceneNode::SDL2ActorSceneNode(const uint32 actorId,
    BaseRenderComponent* pRenderComponent,
    RenderPass renderPass,
    Point position,
    int32 zCoord)
    : SceneNode(actorId, pRenderComponent, renderPass, position, zCoord)
{
    
}

SDL2ActorSceneNode::~SDL2ActorSceneNode()
{

}

void SDL2ActorSceneNode::VRender(Scene* pScene)
{
    // In Claw every actor is a rectangle which simplifies stuff A LOT. Keep this is mind
    // in case of engine transition to another project.
    ActorRenderComponent* arc = static_cast<ActorRenderComponent*>(m_pRenderComponent);
    
    shared_ptr<Image> actorImage = MakeStrongPtr(arc->DrawImage());
    if (!actorImage)
    {
        LOG_WARNING("Trying to render actor without active image. ActorId: " + ToStr(m_Properties.GetActorId()));
        return;
    }

    if (!arc->IsVisible())
    {
        return;
    }

    shared_ptr<CameraNode> pCamera = pScene->GetCamera();
    if (!pCamera)
    {
        LOG_ERROR("Trying to render without active camera. ActorId: " + ToStr(m_Properties.GetActorId()));
        return;
    }

    //LOG("Rendering actorId: " + ToStr(m_Properties.GetActorId()));

    // Actor rect: Top-Left coordinates of actors rectangle and its width-height. It is up to
    // render component to provide us correct data. This just renders stuff without assuming anything.
    // Also image offset is taken into account when calculating position rect.
    // For more info go to VGetPositionRect()'s definition.
    // const SDL_Rect actorWorldRect = arc->VGetPositionRect();
    const SDL_Rect cameraRect = pCamera->GetCameraRect();
    int32 offsetX = arc->DrawMirrored() ? -actorImage->GetOffsetX() : actorImage->GetOffsetX();
    int32 offsetY = arc->IsInverted() ? -actorImage->GetOffsetY() : actorImage->GetOffsetY();
    SDL_Rect renderRect =
    {
        (int)m_Properties.GetPosition().x - actorImage->GetWidth() / 2  + offsetX - cameraRect.x,
        (int)m_Properties.GetPosition().y - actorImage->GetHeight() / 2 + offsetY - cameraRect.y,
        actorImage->GetWidth(),
        actorImage->GetHeight()
    };

    // Do not render anything which is not seen
    if (renderRect.x > cameraRect.w ||
        renderRect.y > cameraRect.h ||
        renderRect.x + renderRect.w < 0 ||
        renderRect.y + renderRect.h < 0) {
        return;
    }

    SDL_SetTextureAlphaMod(actorImage->GetTexture(), arc->GetAlpha());

    SDL_Color colorMod = arc->GetColorMod();
    SDL_SetTextureColorMod(actorImage->GetTexture(), colorMod.r, colorMod.g, colorMod.b);

    SDL_Renderer* renderer = pScene->GetRenderer();
#ifdef _WIN32
    Online::Record(m_Properties.GetActorId(), actorImage.get(), renderRect, arc->GetPoseAngle(),
        arc->DrawMirrored(), colorMod, arc->GetAlpha());
#endif
    SDL_RenderCopyEx(renderer, actorImage->GetTexture(), NULL, &renderRect, arc->GetPoseAngle(), NULL,
        arc->DrawMirrored() ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE);

    // Co-op: Scarlet floating back to Claw is drawn inside a bubble
    // (COOP.md, "Bublina"). Drawn here, in the same view coordinates as her
    // sprite, so it moves with her exactly. It pulses gently to read as alive.
    const auto& team = Coop();
    if (team.bubble && m_Properties.GetActorId() == team.scarlet)
    {
        const int cx = (int)m_Properties.GetPosition().x - cameraRect.x;
        const int cy = (int)m_Properties.GetPosition().y - cameraRect.y - 6;
        const int radius = 54 + (int)(2.0 * sin(SDL_GetTicks() / 180.0));
        filledCircleRGBA(renderer, cx, cy, radius, 150, 215, 255, 45);
        aacircleRGBA(renderer, cx, cy, radius, 205, 240, 255, 210);
        aacircleRGBA(renderer, cx, cy, radius - 1, 150, 215, 255, 140);
        // The highlight that makes a circle read as a bubble.
        filledCircleRGBA(renderer, cx - radius / 3, cy - radius / 2 + 4, 7, 255, 255, 255, 150);
    }
}
