#pragma once

#include "Network/Paris/RankedArenaProtocol.h"

namespace Network::Paris::RankedArena
{
bool Request(Action action, std::uint8_t page, MapPreference map = MapPreference::Any);
bool ReceiveStandings(std::span<const std::uint8_t> packet);
const Snapshot* Current();
std::uint64_t Revision();
void PollBadges();
void ResetSession();
}
