#pragma once
#include "../SharedDefines.h"

// One rack per level, separate from the bullets stored in checkpoints.
// Partial progress survives another throw or a switch to magic or dynamite.
struct ScarletKnives
{
    static constexpr int Capacity = 3;
    static constexpr uint32 IntervalMs = 4000;
    int count = Capacity;
    uint32 elapsedMs = 0;

    // Report count changes so solo only queues HUD updates on a refill.
    bool Advance(uint32 ms)
    {
        if (count == Capacity) return false;
        const int before = count;
        elapsedMs += ms;
        while (elapsedMs >= IntervalMs && count < Capacity)
        {
            ++count;
            elapsedMs -= IntervalMs;
        }
        if (count == Capacity) elapsedMs = 0;
        return before != count;
    }
};
