#pragma once

#include <algorithm>
#include <array>
#include <cstdint>

namespace MUHelper::ParisOptions
{
    enum class Behavior : std::uint16_t
    {
        Resupply = 1 << 0,
        EquipWings = 1 << 1,
        EquipPet = 1 << 2,
        TownOnDeath = 1 << 3,
        TownWhenFull = 1 << 4,
        ReturnGate = 1 << 5,
        MinimizeOnStart = 1 << 6,
        Notifications = 1 << 7,
        SaveOnExit = 1 << 8,
    };

    enum class Pickup : std::uint8_t
    {
        Enabled = 1 << 0,
        Normal = 1 << 1,
        Player = 1 << 2,
        Set = 1 << 3,
        Other = 1 << 4,
    };

    inline constexpr int MaxMovementRadius = 15;
    inline constexpr int MaxMapDelaySeconds = 60;
    inline constexpr int MaxSkillPauseMs = 5000;
    inline constexpr unsigned LiveClientMarkerIndex = 14;
    inline constexpr std::uint8_t LiveClientMarker = 0xa1;

    struct Options
    {
        bool Present = false;
        std::uint16_t Behaviors = static_cast<std::uint16_t>(Behavior::Notifications);
        std::uint8_t Pickups = static_cast<std::uint8_t>(Pickup::Enabled);
        std::uint8_t Rarities = 0;
        int MovementRadius = 0;
        int MapDelaySeconds = 0;
        int SkillPauseMs = 0;

        bool Has(Behavior option) const { return (Behaviors & static_cast<std::uint16_t>(option)) != 0; }
        bool Has(Pickup option) const { return (Pickups & static_cast<std::uint8_t>(option)) != 0; }

        void Set(Behavior option, bool value)
        {
            const auto bit = static_cast<std::uint16_t>(option);
            Behaviors = static_cast<std::uint16_t>(value ? Behaviors | bit : Behaviors & ~bit);
        }

        void Set(Pickup option, bool value)
        {
            const auto bit = static_cast<std::uint8_t>(option);
            Pickups = static_cast<std::uint8_t>(value ? Pickups | bit : Pickups & ~bit);
        }
    };

    inline constexpr std::array<std::uint8_t, 4> Signature{'P', 'H', 'O', '1'};

    template<typename Config>
    Options Read(const Config& config)
    {
        const auto& data = config.aUnusedBytes;
        Options options;
        if (!std::equal(Signature.begin(), Signature.end(), data.begin())) return options;

        options.Present = true;
        options.Behaviors = static_cast<std::uint16_t>((data[4] | (data[5] << 8)) & 0x01ff);
        options.Pickups = static_cast<std::uint8_t>(data[6] & 0x1f);
        options.Rarities = static_cast<std::uint8_t>(data[7] & 0x0f);
        options.MovementRadius = std::min<int>(data[8], MaxMovementRadius);
        options.MapDelaySeconds = std::min<int>(data[9], MaxMapDelaySeconds);
        options.SkillPauseMs = std::min<int>(data[10] | (data[11] << 8), MaxSkillPauseMs);
        return options;
    }

    template<typename Config>
    void Write(Config& config, const Options& options)
    {
        auto& data = config.aUnusedBytes;
        std::copy(Signature.begin(), Signature.end(), data.begin());
        data[4] = static_cast<std::uint8_t>(options.Behaviors & 0xff);
        data[5] = static_cast<std::uint8_t>((options.Behaviors >> 8) & 1);
        data[6] = static_cast<std::uint8_t>(options.Pickups & 0x1f);
        data[7] = static_cast<std::uint8_t>(options.Rarities & 0x0f);
        data[8] = static_cast<std::uint8_t>(std::clamp(options.MovementRadius, 0, MaxMovementRadius));
        data[9] = static_cast<std::uint8_t>(std::clamp(options.MapDelaySeconds, 0, MaxMapDelaySeconds));
        const auto pause = std::clamp(options.SkillPauseMs, 0, MaxSkillPauseMs);
        data[10] = static_cast<std::uint8_t>(pause & 0xff);
        data[11] = static_cast<std::uint8_t>(pause >> 8);
        data[12] = data[13] = 0;
    }
}

namespace MUHelper
{
    void MarkParisHelperPlayerDrop(unsigned id);
}
