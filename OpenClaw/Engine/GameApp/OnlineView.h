#pragma once
#include <memory>
#include <SDL2/SDL.h>
class Image;
class ScreenElementHUD;

// Loopback view prototype. Only asset IDs and draw parameters cross the wire.
namespace Online
{
    bool StartViewer(const char* port);
    bool Viewer();
    void TickViewer();
    void CloseViewer();
    void TagPid(const std::shared_ptr<Image>& image, const char* path);
    void TagScarlet(const std::shared_ptr<Image>& image, unsigned pose);
    void Record(unsigned id, const Image* image, const SDL_Rect& rect, int angle, bool mirror, SDL_Color tint, int alpha);
    void FinishView();
    void DrawActors(SDL_Renderer* renderer);
    bool Camera(int& x, int& y);
    void UpdateHud(ScreenElementHUD* hud);
}
