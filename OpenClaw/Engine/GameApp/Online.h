#pragma once
#include <string>
struct SoundProperties;
struct GamepadState;

// Experimental loopback transport only. No listener in normal game modes.
namespace Online
{
    bool StartHost();
    void Poll(bool playing);
    bool ReadPartner(GamepadState& pad);
    // Replicate one-shot effects after the host has applied voice and distance rules.
    void QueueSound(const std::string& path,const SoundProperties& props);
    void Publish();
}
