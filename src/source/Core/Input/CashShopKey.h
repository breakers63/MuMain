#pragma once

#include <utility>

namespace Core::Input::CashShopKey
{
    // A tap can start and finish between two input scans.
    inline bool pending = false;

    inline bool TakePress()
    {
        return std::exchange(pending, false);
    }
}
