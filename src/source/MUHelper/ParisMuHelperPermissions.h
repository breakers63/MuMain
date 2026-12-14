#pragma once

#include <cstddef>
#include <cstdint>

namespace MUHelper::ParisPermissions
{
    enum class Feature : std::uint64_t
    {
        AutoPickup = 1ull << 0,
        PickupNearby = 1ull << 1,
        PickupSelected = 1ull << 2,
        PickupPlayerDrops = 1ull << 3,
        PickupSet = 1ull << 4,
        PickupCommonRarity = 1ull << 5,
        PickupRareRarity = 1ull << 6,
        PickupEpicRarity = 1ull << 7,
        PickupLegendaryRarity = 1ull << 8,
        PickupNamed = 1ull << 9,
        Repair = 1ull << 10,
        Resupply = 1ull << 11,
        EquipWings = 1ull << 12,
        EquipPet = 1ull << 13,
        TownOnDeath = 1ull << 14,
        TownWhenFull = 1ull << 15,
        ReturnGate = 1ull << 16,
        MovementRadius = 1ull << 17,
        MapDelay = 1ull << 18,
        SkillPause = 1ull << 19,
        MinimizeOnStart = 1ull << 20,
        Notifications = 1ull << 21,
        SaveOnExit = 1ull << 22,
        AutoAcceptFriend = 1ull << 23,
        AutoAcceptGuild = 1ull << 24,
        SelfDefense = 1ull << 25,
        HealthPotion = 1ull << 26,
        ManaPotion = 1ull << 27,
        AutoHeal = 1ull << 28,
        DrainLife = 1ull << 29,
        Buffs = 1ull << 30,
        PartySupport = 1ull << 31,
        BasicAttackFallback = 1ull << 32,
        ConditionalSkills = 1ull << 33,
        Combo = 1ull << 34,
        LongRangeCounterAttack = 1ull << 35,
        ReturnToOriginalPosition = 1ull << 36,
        DarkRaven = 1ull << 37,
    };

    enum class Category : std::uint8_t
    {
        Zen = 1 << 0,
        Jewels = 1 << 1,
        Common = 1 << 2,
        Excellent = 1 << 3,
        Ancient = 1 << 4,
        Other = 1 << 5,
        Enabled = 1 << 6,
    };

    inline constexpr std::uint8_t RequestCode = 0xf4;
    inline constexpr std::uint8_t ReplyCode = 0xf5;
    inline constexpr std::uint8_t Version = 1;
    inline constexpr std::uint8_t AutomaticRepair = 0x81;
    inline constexpr std::size_t ReplySize = 23;

    struct Rules
    {
        std::uint64_t Features = (1ull << 38) - 1;
        std::uint8_t Categories = 0x7f;

        bool Allows(Feature feature) const
        {
            return Allows(Category::Enabled) && (Features & static_cast<std::uint64_t>(feature)) != 0;
        }

        bool Allows(Category category) const
        {
            const auto mask = static_cast<std::uint8_t>(category) | static_cast<std::uint8_t>(Category::Enabled);
            return (Categories & mask) == mask;
        }
    };

    struct Policy
    {
        Rules Online;
        Rules Offline;
        bool Received = false;
    };

    inline auto ReadMask(const std::uint8_t* data)
    {
        std::uint64_t mask = 0;
        for (unsigned byte = 0; byte < 8; ++byte)
            mask |= static_cast<std::uint64_t>(data[byte]) << (8 * byte);
        return mask;
    }

    inline bool ReadReply(Policy& policy, const std::uint8_t* data, std::size_t size)
    {
        if (size != ReplySize || data[0] != 0xc1 || data[1] != ReplySize
            || data[2] != 0xfa || data[3] != ReplyCode || data[4] != Version) return false;

        policy = {{ReadMask(data + 5), data[21]}, {ReadMask(data + 13), data[22]}, true};
        return true;
    }

    const Policy& Current();
    void Reset();
    void Refresh();
    void Receive(const std::uint8_t* data, std::size_t size);

    inline Feature Rarity(unsigned index)
    {
        return static_cast<Feature>(static_cast<std::uint64_t>(Feature::PickupCommonRarity) << index);
    }
}
