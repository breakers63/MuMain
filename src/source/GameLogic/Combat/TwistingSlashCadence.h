#pragma once

#include <chrono>

namespace GameLogic::Combat
{
    // Both local cast paths run on the game thread and share this deadline.
    inline bool TryStartTwistingSlash(std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now())
    {
        constexpr auto minimumInterval = std::chrono::milliseconds(110);
        static auto nextCast = std::chrono::steady_clock::time_point::min();
        if (now < nextCast)
            return false;

        nextCast = now + minimumInterval;
        return true;
    }
}
