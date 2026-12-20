#pragma once
#include <SDL2/SDL.h>
namespace Online
{
    // Windows room UI and companion lifetime. All calls run on the game thread.
    void OpenRoom(bool host, int device);
    void EndRoom();
    void PumpRoom();
    bool LeaveGuest();
    bool WaitingForInput();
    void DrawConnection(SDL_Renderer* renderer);
    bool StatsEvent(const SDL_Event& event);
    unsigned RoundTrip();
    bool MissingPeer();
    bool HostIdle();
    bool RoomVisible();
    bool RoomEvent(const SDL_Event& event);
    void DrawRoom(SDL_Renderer* renderer);
    int LocalPort();
    void ResetTransport();
    int ReceivedLevel();
}
