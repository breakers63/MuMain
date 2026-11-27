#pragma once

#include <array>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <string>
#include <string_view>

namespace Network::Paris::TowerStatus
{
using Clock = std::chrono::steady_clock;
inline constexpr std::string_view Prefix = "[PARIS-TOWER]";
inline constexpr auto PollInterval = std::chrono::seconds(30);
inline constexpr auto InitialRetryInterval = std::chrono::seconds(3);
inline constexpr int MaximumPrivilegeSeconds = 365 * 24 * 60 * 60;
inline std::string GuildName;
inline std::array<unsigned char, 64> Mark{};
inline Clock::time_point Expires{}, NextPoll{};
inline unsigned Revision = 0;
inline bool Replied = false;

inline int HexDigit(char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    return -1;
}

inline void Clear()
{
    GuildName.clear();
    Mark.fill(0);
    Expires = {};
    ++Revision;
}

inline bool Receive(std::string_view message, Clock::time_point now = Clock::now())
{
    if (message.substr(0, Prefix.size()) != Prefix) return false;
    message.remove_prefix(Prefix.size());
    const auto first = message.find('|');
    if (first == std::string_view::npos || first == 0 || first > 8) return true;
    int seconds = 0;
    for (const char c : message.substr(0, first))
    {
        if (c < '0' || c > '9') return true;
        seconds = seconds * 10 + c - '0';
        if (seconds > MaximumPrivilegeSeconds) return true;
    }
    message.remove_prefix(first + 1);
    const auto second = message.find('|');
    if (second == std::string_view::npos) return true;
    const auto name = message.substr(0, second);
    const auto logo = message.substr(second + 1);
    if (seconds == 0)
    {
        if (name.empty() && logo.empty()) { Clear(); Replied = true; }
        return true;
    }
    if (name.empty() || name.size() > 8 || logo.size() != Mark.size()) return true;
    for (const char c : name) if (c < ' ' || c > '~') return true;
    std::array<unsigned char, 64> mark{};
    for (std::size_t i = 0; i < logo.size(); ++i)
    {
        const int color = HexDigit(logo[i]);
        if (color < 0) return true;
        mark[i] = static_cast<unsigned char>(color);
    }
    GuildName.assign(name);
    Mark = mark;
    Expires = now + std::chrono::seconds(seconds);
    ++Revision;
    Replied = true;
    return true;
}

inline bool Receive(const wchar_t* text)
{
    std::string message;
    for (const auto* p = text; p && *p; ++p)
    {
        if (*p > 127) return false;
        message.push_back(static_cast<char>(*p));
    }
    return Receive(message);
}

inline bool Visible(Clock::time_point now = Clock::now())
{
    return !GuildName.empty() && now < Expires;
}

inline std::string TimeLeft(Clock::time_point now = Clock::now())
{
    const auto milliseconds = std::chrono::duration_cast<std::chrono::milliseconds>(Expires - now).count();
    const auto seconds = milliseconds > 0 ? (milliseconds + 999) / 1000 : 0;
    char text[24]{};
    std::snprintf(text, sizeof(text), "%02lld:%02lld:%02lld", seconds / 3600, seconds / 60 % 60, seconds % 60);
    return text;
}

inline bool ShouldRequest(bool inWorld, Clock::time_point now = Clock::now())
{
    if (!inWorld)
    {
        if (NextPoll != Clock::time_point{}) { Clear(); NextPoll = {}; Replied = false; }
        return false;
    }
    if (NextPoll != Clock::time_point{} && now < NextPoll) return false;
    NextPoll = now + (Replied ? PollInterval : InitialRetryInterval);
    return true;
}
} // namespace Network::Paris::TowerStatus
