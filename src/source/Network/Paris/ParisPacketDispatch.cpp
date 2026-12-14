#include "stdafx.h"
#include "VoiceProtocol.h"
#include "ItemTraceProtocol.h"
#include "Network/Paris/BossDamageProtocol.h"
#include "Engine/Object/ZzzCharacter.h"
#include "ItemDyeProtocol.h"
#include "Network/Paris/PartyFinderProtocol.h"
#include "Network/Paris/ParisPacketDispatch.h"
#include "Network/Paris/EventTimerState.h"
#include "Network/Paris/AuctionProtocol.h"
#include "Network/Paris/BountyBoardProtocol.h"
#include "Network/Paris/GmEventsProtocol.h"
#include "Network/Paris/MentorProtocol.h"
#include "Network/Paris/ParisBattlePassProtocol.h"
#include "Network/Paris/ParisBattlePassMissionsProtocol.h"
#include "Network/Paris/ResetProtocol.h"
#include "Network/Paris/RankUserProtocol.h"
#include "Network/Paris/CustomRankingProtocol.h"
#include "Network/Paris/RankingInspectionProtocol.h"
#include "Network/Paris/RankedArenaBadges.h"
#include "Network/Paris/RankedArenaClient.h"
#include "Network/Paris/SoulProtocol.h"
#include "Network/Paris/VipProtocol.h"
#include "Network/Paris/ItemRarityProtocol.h"
#include "Network/Paris/WarpRequirements.h"
#include "MUHelper/ParisMuHelperOptions.h"
#include "MUHelper/ParisMuHelperPermissions.h"

#include <mutex>
#include <unordered_map>
#include <utility>
#include <vector>
#include <SDL3/SDL_timer.h>

namespace Network::Paris
{
namespace
{
struct Registration
{
    std::uint8_t head = 0;
    std::uint8_t subcode = 0;
    PacketHandler handler;
};

std::mutex g_handlerMutex;
std::unordered_map<std::uint64_t, Registration> g_handlers;
std::unordered_map<std::uint64_t, TextHandler> g_textHandlers;
std::uint64_t g_nextRegistration = 1;

constexpr std::uint8_t HelperPlayerDrops = 0xF3;
constexpr std::uint8_t HelperPlayerDropsVersion = 1;
constexpr int HelperPlayerDropHeaderSize = 7;
constexpr int HelperPlayerDropEntrySize = 2;

void ReceiveHelperPlayerDrops(std::span<const std::uint8_t> packet)
{
    if (packet.size() < HelperPlayerDropHeaderSize || packet[5] != HelperPlayerDropsVersion)
        return;

    const auto drops = packet.subspan(HelperPlayerDropHeaderSize);
    if (drops.size() != packet[6] * HelperPlayerDropEntrySize)
        return;

    for (std::size_t index = 0; index < drops.size(); index += HelperPlayerDropEntrySize)
    {
        const auto id = (static_cast<unsigned>(drops[index]) << 8) | drops[index + 1];
        MUHelper::MarkParisHelperPlayerDrop(id);
    }
}
} // namespace

std::uint64_t RegisterHandler(std::uint8_t head, std::uint8_t subcode, PacketHandler handler)
{
    if (!handler || (head != 0xED && head != 0xFA))
        return 0;

    std::lock_guard lock(g_handlerMutex);
    const std::uint64_t registration = g_nextRegistration++;
    g_handlers.emplace(registration, Registration{head, subcode, std::move(handler)});
    return registration;
}

void UnregisterHandler(std::uint64_t registration)
{
    if (registration == 0)
        return;

    std::lock_guard lock(g_handlerMutex);
    g_handlers.erase(registration);
}

std::uint64_t RegisterTextHandler(TextHandler handler)
{
    if (!handler)
        return 0;

    std::lock_guard lock(g_handlerMutex);
    const std::uint64_t registration = g_nextRegistration++;
    g_textHandlers.emplace(registration, std::move(handler));
    return registration;
}

void UnregisterTextHandler(std::uint64_t registration)
{
    if (registration == 0)
        return;

    std::lock_guard lock(g_handlerMutex);
    g_textHandlers.erase(registration);
}

bool DispatchText(std::wstring_view text)
{
    if (EventTimers.Receive(std::wstring(text).c_str(), timeGetTime()))
        return true;
    std::vector<TextHandler> handlers;
    {
        std::lock_guard lock(g_handlerMutex);
        handlers.reserve(g_textHandlers.size());
        for (const auto& [id, handler] : g_textHandlers)
        {
            (void)id;
            handlers.push_back(handler);
        }
    }

    for (const TextHandler& handler : handlers)
        if (handler(text))
            return true;
    return false;
}

void Dispatch(const std::uint8_t* packet, int size)
{
    if (packet == nullptr || size < 4)
        return;

    const bool shortPacket = packet[0] == 0xC1 || packet[0] == 0xC3;
    const bool longPacket = packet[0] == 0xC2 || packet[0] == 0xC4;
    if (!shortPacket && !longPacket)
        return;

    const int declaredSize = shortPacket ? packet[1] : (packet[1] << 8) | packet[2];
    const int headOffset = shortPacket ? 2 : 3;
    const int subcodeOffset = headOffset + 1;
    if (declaredSize != size || size <= subcodeOffset)
        return;

    const std::uint8_t head = packet[headOffset];
    if (head != 0xED && head != 0xFA)
        return;

    const std::uint8_t subcode = packet[subcodeOffset];
    if (head == RankedArena::HeadCode && shortPacket && subcode == RankedArena::ResponseCode)
    {
        (void)RankedArena::ReceiveStandings({packet, static_cast<std::size_t>(size)});
        return;
    }
    if (head == RankedArena::HeadCode && shortPacket && subcode == RankedArenaBadges::ResponseCode)
    {
        (void)RankedArenaBadges::Receive({packet, static_cast<std::size_t>(size)}, SDL_GetTicks());
        return;
    }
    if (head == 0xFA && shortPacket && subcode == MUHelper::ParisPermissions::ReplyCode)
    {
        MUHelper::ParisPermissions::Receive(packet, size);
        return;
    }
    if (head == 0xFA && longPacket && subcode == HelperPlayerDrops)
    {
        ReceiveHelperPlayerDrops(std::span(packet, static_cast<std::size_t>(size)));
        return;
    }
    if (longPacket && head == 0xFA && subcode == 0xEC)
    {
        (void)BossDamage::Receive(packet, size);
        return;
    }
    if (shortPacket && head == 0xFA && subcode == 0xE1 && size >= 6 && packet[4] == 1)
    {
        const int count = packet[5];
        if (size != 6 + count * 3) return;
        for (int entry = 0; entry < count; ++entry)
        {
            const int offset = 6 + entry * 3;
            const int key = packet[offset] | (packet[offset + 1] << 8);
            const int index = FindCharacterIndex(key);
            if (index < 0 || index >= MAX_CHARACTERS_CLIENT || packet[offset + 2] > 250) continue;
            CHARACTER* character = &CharactersClient[index];
            if (character->Object.Live && character->Object.Kind == KIND_MONSTER)
                character->HealthStatus = static_cast<float>(packet[offset + 2]) / 250.f;
        }
        return;
    }
    if (head == 0xFA && subcode == 0xDD)
    {
        (void)ItemTrace::Receive(packet, size);
        return;
    }
    if (head == 0xED && subcode == 0x67)
        (void)ItemRarity::Receive(packet, size);
    if (head == 0xFA)
    {
        // Keep the data snapshots current even when a custom panel is closed. RmlUi views can
        // then reopen without losing the response that arrived while the player was elsewhere.
        switch (subcode)
        {
        case 0xDA: Voice::Receive(packet, size); break;
        case 0xC1:
            (void)Warp::Receive(std::span<const std::uint8_t>(packet, size));
            break;
        case 0xE1: (void)PartyFinder::Receive(packet, size); break;
        case 0xB1:
            if (auto snapshot = BattlePass::Decode(std::span<const BYTE>(packet, static_cast<std::size_t>(size))))
            {
                BattlePass::Data = std::move(*snapshot);
                BattlePass::Received = timeGetTime();
            }
            break;
        case 0xC9:
            if (auto snapshot = BattlePass::DecodeMissions(std::span<const BYTE>(packet, static_cast<std::size_t>(size))))
            {
                BattlePass::Missions = std::move(snapshot);
                BattlePass::MissionsReceived = timeGetTime();
            }
            break;
        case 0xB3:
            (void)Vip::Receive(packet, size);
            break;
        case 0xC3:
            (void)RankUser::Receive(packet, size);
            break;
        case 0xD1:
            (void)GmEvents::Receive(packet, size);
            break;
        case 0xD3:
            (void)Mentor::Receive(packet, size);
            break;
        case 0xD6:
            (void)Auctions::Receive(packet, size);
            break;
        case 0xCF:
            (void)BountyBoard::Receive(packet, size);
            break;
        case 0xE9:
            (void)ItemDye::Receive(packet, size);
            break;
        case 0xD8:
            (void)Soul::Receive(packet, size);
            break;
        case 0xC7:
            (void)Reset::Receive(packet, size);
            break;
        default:
            break;
        }
    }
    else if (head == 0xED && (subcode == 0x51 || subcode == 0x53 || subcode == 0x59))
    {
        (void)CustomRanking::Receive(packet, size);
    }
    if (head == 0xED) (void)RankingInspection::Receive(packet, size);
    std::vector<PacketHandler> handlers;
    {
        std::lock_guard lock(g_handlerMutex);
        for (const auto& [id, registration] : g_handlers)
        {
            (void)id;
            if (registration.head == head && registration.subcode == subcode)
                handlers.push_back(registration.handler);
        }
    }

    for (const PacketHandler& handler : handlers)
        handler(packet, size);
}
} // namespace Network::Paris
