#pragma once

#include <cstdint>

namespace Network::Paris
{
struct MuHelperStatusFlags
{
    bool consumesMoney;
    bool pickupPolicySupported;
};

constexpr MuHelperStatusFlags DecodeMuHelperStatusFlags(std::uint32_t value)
{
    constexpr std::uint32_t ConsumeMoneyMask = 0xFF;
    constexpr std::uint32_t PickupPolicySignature = 0x314850; // ASCII PH1 in bytes 1-3.
    return { (value & ConsumeMoneyMask) != 0, (value >> 8) == PickupPolicySignature };
}
} // namespace Network::Paris
