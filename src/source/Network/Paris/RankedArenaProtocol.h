#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

namespace Network::Paris::RankedArena
{
    constexpr std::uint8_t HeadCode = 0xED;
    constexpr std::uint8_t RequestCode = 0x75;
    constexpr std::uint8_t ResponseCode = 0x76;
    constexpr std::uint8_t Version = 4;
    constexpr std::uint8_t UnknownRank = 255;
    constexpr std::size_t PageSize = 8;

    enum class Action : std::uint8_t { Status, Join, Leave };
    enum class Status : std::uint8_t { Ready, Queued, Matched, Unavailable, Ineligible, StoreError };
    enum class MapPreference : std::uint8_t { Lorencia = 0, Tarkan = 1, Atlans = 2, Devias = 3, Any = 255 };

    constexpr bool CanCancel(Status status, bool inLobby)
    {
        return status == Status::Queued || (status == Status::Matched && inLobby);
    }

    struct Standing
    {
        std::array<char, 11> Name{};
        std::uint32_t Points{};
        std::uint32_t Wins{};
        std::uint32_t Losses{};
        std::uint8_t Rank{ UnknownRank };
    };

    struct Snapshot
    {
        Status QueueStatus{};
        std::uint8_t Page{};
        std::uint8_t PageCount{};
        std::uint32_t Points{};
        std::uint32_t Wins{};
        std::uint32_t Losses{};
        std::uint32_t Resets{};
        std::uint8_t Rank{ UnknownRank };
        std::uint16_t Streak{};
        std::uint8_t Count{};
        std::array<Standing, PageSize> Standings{};
    };

    std::array<std::uint8_t, 8> BuildRequest(Action action, std::uint8_t page, MapPreference map = MapPreference::Any);
    std::optional<Snapshot> Decode(std::span<const std::uint8_t> packet);
}
