#pragma once
struct GamepadState;

// Experimental loopback transport only. No listener in normal game modes.
namespace Online
{
    bool StartHost();
    void Poll(bool playing);
    bool ReadPartner(GamepadState& pad);
    void Publish();
}
