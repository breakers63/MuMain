#include "RankedArenaProtocol.h"

#include <algorithm>
#include <cstring>

namespace Network::Paris::RankedArena
{
    namespace
    {
        constexpr std::uint8_t LegacyVersion = 1;
        constexpr std::uint8_t FirstRankedVersion = 2;
        constexpr std::size_t LegacyHeaderSize = 25;
        constexpr std::size_t ResponseHeaderSize = 28;
        constexpr std::size_t LegacyStandingSize = 23;
        constexpr std::size_t StandingSize = 24;
        constexpr std::uint8_t LastRank = 9;

        bool ValidRank(std::uint8_t rank) { return rank <= LastRank || rank == UnknownRank; }

        std::uint32_t ReadUInt32(const std::uint8_t* value)
        {
            return static_cast<std::uint32_t>(value[0])
                | (static_cast<std::uint32_t>(value[1]) << 8)
                | (static_cast<std::uint32_t>(value[2]) << 16)
                | (static_cast<std::uint32_t>(value[3]) << 24);
        }

        bool ReadStanding(Standing& standing, const std::uint8_t* data)
        {
            std::memcpy(standing.Name.data(), data, standing.Name.size());
            if (standing.Name.front() == 0
                || std::ranges::find(standing.Name, 0) == standing.Name.end())
            {
                return false;
            }
            standing.Points = ReadUInt32(data + 11);
            standing.Wins = ReadUInt32(data + 15);
            standing.Losses = ReadUInt32(data + 19);
            return true;
        }
    }

    std::array<std::uint8_t, 8> BuildRequest(Action action, std::uint8_t page, MapPreference map)
    {
        if (action != Action::Join || map > MapPreference::Devias)
            map = MapPreference::Any;
        return { 0xC1, 8, HeadCode, RequestCode, Version, static_cast<std::uint8_t>(action), page,
                 static_cast<std::uint8_t>(map) };
    }

    std::optional<Snapshot> Decode(std::span<const std::uint8_t> packet)
    {
        if (packet.size() < LegacyHeaderSize || packet[0] != 0xC1 || packet[1] != packet.size()
            || packet[2] != HeadCode || packet[3] != ResponseCode
            || packet[4] < LegacyVersion || packet[4] > Version
            || packet[5] > static_cast<std::uint8_t>(Status::StoreError))
        {
            return std::nullopt;
        }

        const bool ranked = packet[4] >= FirstRankedVersion;
        const std::size_t headerSize = ranked ? ResponseHeaderSize : LegacyHeaderSize;
        const std::size_t entrySize = ranked ? StandingSize : LegacyStandingSize;
        if (packet.size() < headerSize || (ranked && !ValidRank(packet[24]))) return std::nullopt;

        Snapshot result{};
        result.QueueStatus = static_cast<Status>(packet[5]);
        result.Page = packet[6];
        result.PageCount = packet[7];
        result.Points = ReadUInt32(packet.data() + 8);
        result.Wins = ReadUInt32(packet.data() + 12);
        result.Losses = ReadUInt32(packet.data() + 16);
        result.Resets = ReadUInt32(packet.data() + 20);
        result.Count = packet[headerSize - 1];
        if (result.Count > PageSize || packet.size() != headerSize + result.Count * entrySize
            || (result.PageCount == 0 ? result.Page != 0 || result.Count != 0 : result.Page >= result.PageCount))
        {
            return std::nullopt;
        }
        if (ranked)
        {
            result.Rank = packet[24];
            result.Streak = static_cast<std::uint16_t>(packet[25] | (static_cast<unsigned>(packet[26]) << 8));
        }
        for (std::size_t index = 0; index < result.Count; ++index)
        {
            const auto* data = packet.data() + headerSize + index * entrySize;
            auto& standing = result.Standings[index];
            if (!ReadStanding(standing, data) || (ranked && !ValidRank(data[LegacyStandingSize])))
            {
                return std::nullopt;
            }
            if (ranked) standing.Rank = data[LegacyStandingSize];
        }
        return result;
    }
}
