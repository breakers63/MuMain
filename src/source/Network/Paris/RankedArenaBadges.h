#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <map>
#include <span>
#include <string>
#include <string_view>

namespace RankedArenaBadges
{
    inline constexpr std::uint8_t RequestCode = 0x77;
    inline constexpr std::uint8_t ResponseCode = 0x78;
    inline constexpr std::uint8_t Unknown = 0xFF;
    inline constexpr std::uint8_t LastRank = 9;
    inline constexpr std::size_t NameBytes = 11;

    namespace Detail
    {
        constexpr std::uint8_t HeadCode = 0xED;
        constexpr std::uint8_t Version = 1;
        constexpr std::size_t HeaderBytes = 6;
        constexpr std::size_t BatchSize = 16;
        constexpr std::size_t Capacity = 256;
        constexpr std::uint64_t ObservationLifetime = 2000;
        constexpr std::uint64_t RankLifetime = 10000;
        constexpr std::uint64_t MissingRankLifetime = 3500;
        constexpr std::uint64_t RequestInterval = 300;
        constexpr std::uint64_t ResponseTimeout = 2500;
        constexpr std::uint64_t RetryAfterTimeout = 15000;

        struct Entry
        {
            std::uint64_t LastSeen;
            std::uint64_t QueryAfter = 0;
            std::uint8_t Rank = Unknown;
        };

        inline std::map<std::string, Entry, std::less<>> Entries;
        inline std::array<std::array<std::uint8_t, NameBytes>, BatchSize> RequestedNames{};
        inline std::size_t PendingCount = 0;
        inline std::uint64_t LastUpdate = 0;
        inline std::uint64_t NextRequest = 0;
        inline std::uint64_t ReplyDeadline = 0;
    }

    inline void Reset()
    {
        Detail::Entries.clear();
        Detail::PendingCount = 0;
        Detail::LastUpdate = Detail::NextRequest = Detail::ReplyDeadline = 0;
    }

    // Observe a name only when the associated player nameplate is being drawn.
    inline std::uint8_t Observe(std::string_view name)
    {
        using namespace Detail;
        if (name.empty() || name.size() >= NameBytes || name.find('\0') != std::string_view::npos)
        {
            return Unknown;
        }

        if (const auto existing = Entries.find(name); existing != Entries.end())
        {
            existing->second.LastSeen = LastUpdate;
            return existing->second.Rank;
        }

        if (Entries.size() == Capacity)
        {
            const auto oldest = std::min_element(Entries.begin(), Entries.end(), [](const auto& a, const auto& b)
            {
                return a.second.LastSeen < b.second.LastSeen;
            });
            Entries.erase(oldest);
        }

        Entries.emplace(name, Entry{ LastUpdate });
        return Unknown;
    }

    template <typename Send>
    void Update(std::uint64_t now, Send&& send)
    {
        using namespace Detail;
        LastUpdate = now;
        if (PendingCount != 0)
        {
            if (now >= ReplyDeadline)
            {
                PendingCount = 0;
                NextRequest = now + RetryAfterTimeout;
            }
            return;
        }

        if (Entries.empty() || now < NextRequest)
        {
            return;
        }

        NextRequest = now + RequestInterval;
        std::array<std::uint8_t, HeaderBytes + BatchSize * NameBytes> packet{};
        for (auto& [name, entry] : Entries)
        {
            if (entry.LastSeen + ObservationLifetime < now || entry.QueryAfter > now)
            {
                continue;
            }

            auto& requestName = RequestedNames[PendingCount];
            requestName.fill(0);
            std::copy(name.begin(), name.end(), requestName.begin());
            std::copy(requestName.begin(), requestName.end(), packet.begin() + HeaderBytes + PendingCount * NameBytes);
            entry.QueryAfter = now + RankLifetime;
            if (++PendingCount == BatchSize)
            {
                break;
            }
        }

        if (PendingCount != 0)
        {
            const auto bytes = HeaderBytes + PendingCount * NameBytes;
            packet[0] = 0xC1;
            packet[1] = static_cast<std::uint8_t>(bytes);
            packet[2] = HeadCode;
            packet[3] = RequestCode;
            packet[4] = Version;
            packet[5] = static_cast<std::uint8_t>(PendingCount);
            ReplyDeadline = now + ResponseTimeout;
            send(std::span<const std::uint8_t>(packet.data(), bytes));
        }
    }

    inline bool Receive(std::span<const std::uint8_t> packet, std::uint64_t now)
    {
        using namespace Detail;
        constexpr std::size_t RowBytes = NameBytes + 1;
        if (PendingCount == 0 || now >= ReplyDeadline || packet.size() != HeaderBytes + PendingCount * RowBytes
            || packet[0] != 0xC1 || packet[1] != packet.size() || packet[2] != HeadCode
            || packet[3] != ResponseCode || packet[4] != Version || packet[5] != PendingCount)
        {
            return false;
        }

        // Validate the full response before changing any cached rank.
        for (std::size_t index = 0; index < PendingCount; ++index)
        {
            const auto row = packet.subspan(HeaderBytes + index * RowBytes, RowBytes);
            if (!std::equal(RequestedNames[index].begin(), RequestedNames[index].end(), row.begin())
                || (row[NameBytes] > LastRank && row[NameBytes] != Unknown))
            {
                return false;
            }
        }

        for (std::size_t index = 0; index < PendingCount; ++index)
        {
            const auto row = packet.subspan(HeaderBytes + index * RowBytes, RowBytes);
            const auto terminator = std::find(row.begin(), row.begin() + NameBytes, std::uint8_t{ 0 });
            const std::string_view name(reinterpret_cast<const char*>(row.data()), terminator - row.begin());
            if (const auto found = Entries.find(name); found != Entries.end())
            {
                found->second.Rank = row[NameBytes];
                found->second.QueryAfter = now + (row[NameBytes] == Unknown ? MissingRankLifetime : RankLifetime);
            }
        }

        PendingCount = 0;
        return true;
    }
}
