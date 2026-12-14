#include "stdafx.h"

#include "Network/Paris/RankedArenaClient.h"
#include "Network/Paris/RankedArenaBadges.h"
#include "Network/Server/WSclient.h"

#include <SDL3/SDL_timer.h>

namespace Network::Paris::RankedArena
{
namespace
{
std::optional<Snapshot> standings;
std::uint64_t revision = 0;
bool wasConnected = false;
}

bool Request(Action action, std::uint8_t page, MapPreference map)
{
    if (!SocketClient || !SocketClient->IsConnected()) return false;
    const auto packet = BuildRequest(action, page, map);
    SocketClient->Send(packet.data(), packet.size());
    return true;
}

bool ReceiveStandings(std::span<const std::uint8_t> packet)
{
    auto response = Decode(packet);
    if (!response) return false;
    standings = std::move(response);
    ++revision;
    return true;
}

const Snapshot* Current()
{
    return standings ? &*standings : nullptr;
}

std::uint64_t Revision()
{
    return revision;
}

void PollBadges()
{
    if (!SocketClient || !SocketClient->IsConnected())
    {
        if (wasConnected) ResetSession();
        return;
    }

    wasConnected = true;
    RankedArenaBadges::Update(SDL_GetTicks(), [](std::span<const std::uint8_t> packet)
    {
        SocketClient->Send(packet.data(), packet.size());
    });
}

void ResetSession()
{
    RankedArenaBadges::Reset();
    standings.reset();
    ++revision;
    wasConnected = false;
}
}
