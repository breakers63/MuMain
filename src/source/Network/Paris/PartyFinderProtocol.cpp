#include "stdafx.h"
#include "Network/Paris/PartyFinderProtocol.h"
#include "Network/Server/WSclient.h"
#include "../../../ThirdParty/json.hpp"
#include <algorithm>
#include <cstring>
#include <limits>
namespace Network::Paris::PartyFinder
{
Snapshot Data;
std::vector<Entry> Listings;
std::uint32_t Received = 0, ListRevision = 0;
namespace
{
int sequence = 0, listRequest = 0, writeRequest = 0, acknowledgedWrite = 0, writeStatus = 0;
constexpr int RequestSize = 43, RulesRequestSize = 49, MaximumSnapshot = 60006;
constexpr std::uint8_t PublishRules = 16, JoinRules = 17, UpdateListingRules = 18;
constexpr std::size_t RuleFlagsOffset = 43, ClassMaskOffset = 44, PinOffset = 45;

int NextSequence()
{
    sequence = sequence == std::numeric_limits<int>::max() ? 1 : sequence + 1;
    return sequence;
}

int SendRules(std::uint8_t operation, std::string_view identity, const Rules& rules, std::string_view pin)
{
    if (!Data.supportsRules || !SocketClient || !SocketClient->IsConnected() || identity.size() > 32
        || rules.classMask < 0 || rules.classMask > AllClassesMask || (!pin.empty() && !ValidPin(pin))) return 0;
    const auto request = NextSequence();
    writeRequest = request;
    BYTE packet[RulesRequestSize] = {0xC1, RulesRequestSize, 0xFA, 0xE0, 2, operation};
    std::memcpy(packet + 6, &request, sizeof(request));
    if (!identity.empty()) std::memcpy(packet + 10, identity.data(), identity.size());
    packet[RuleFlagsOffset] = (rules.requiresPin ? 1 : 0) | (rules.guildOnly ? 2 : 0) | (rules.similarResets ? 4 : 0);
    packet[ClassMaskOffset] = static_cast<BYTE>(rules.classMask);
    if (!pin.empty()) std::memcpy(packet + PinOffset, pin.data(), pin.size());
    SocketClient->Send(packet, sizeof(packet));
    return request;
}

int ReadResetBound(const nlohmann::json& rules, const char* property)
{
    const auto value = rules.find(property);
    return value != rules.end() && value->is_number_integer() ? std::max(0, value->get<int>()) : 0;
}

Rules ReadRules(const nlohmann::json& value)
{
    if (!value.is_object()) return {};
    return {
        value.value("requiresPin", false), value.value("guildOnly", false), value.value("similarResets", false),
        std::clamp(value.value("classMask", 0), 0, AllClassesMask),
        ReadResetBound(value, "minimumResets"), ReadResetBound(value, "maximumResets"),
    };
}
}
int Request(std::uint8_t operation, const std::string& identity)
{
    if (!SocketClient || !SocketClient->IsConnected() || operation > 15 || identity.size() > 32) return 0;
    NextSequence();
    if (operation == 0) listRequest = sequence;
    else if (operation != 6) writeRequest = sequence;
    BYTE packet[RequestSize] = {0xC1, RequestSize, 0xFA, 0xE0, 1, operation};
    std::memcpy(packet + 6, &sequence, sizeof(sequence));
    std::memcpy(packet + 10, identity.data(), identity.size());
    SocketClient->Send(packet, sizeof(packet));
    return sequence;
}
bool ValidPin(std::string_view pin)
{
    return pin.size() == 4 && std::all_of(pin.begin(), pin.end(), [](char digit) { return digit >= '0' && digit <= '9'; });
}

int RequestRules(const Rules& rules, std::string_view pin)
{
    if (rules.requiresPin != !pin.empty()) return 0;
    return SendRules(PublishRules, {}, rules, pin);
}

int UpdateRules(const Rules& rules, std::string_view pin)
{
    if (!Data.supportsRuleUpdates || (!rules.requiresPin && !pin.empty())) return 0;
    if (rules.requiresPin && pin.empty() && !Data.ownRules.requiresPin) return 0;
    return SendRules(UpdateListingRules, {}, rules, pin);
}

int JoinWithPin(const std::string& identity, std::string_view pin)
{
    if (identity.size() != 32 || !ValidPin(pin)) return 0;
    return SendRules(JoinRules, identity, {}, pin);
}

bool Receive(const std::uint8_t* packet, int size)
{
    if (!packet || size < 8 || size > MaximumSnapshot || packet[0] != 0xC2
        || ((packet[1] << 8) | packet[2]) != size || packet[3] != 0xFA || packet[4] != 0xE1 || packet[5] != 1) return false;
    try
    {
        const auto json = nlohmann::json::parse(packet + 6, packet + size);
        Snapshot next;
        next.request = json.at("request"); next.status = json.at("status"); next.isPublic = json.at("isPublic");
        next.followEnabled = json.value("followEnabled", true);
        next.autoAcceptParty = json.value("autoAcceptParty", false);
        next.showBuffs = json.value("showBuffs", true);
        next.blockSummon = json.value("blockSummon", false);
        const int rulesVersion = json.value("rulesVersion", 0);
        next.supportsRules = rulesVersion >= 1;
        next.supportsRuleUpdates = rulesVersion >= 2
            || (next.supportsRules && json.value("supportsRuleUpdates", false));
        if (next.supportsRules)
            next.ownRules = ReadRules(json.value("ownRules", nlohmann::json{}));
        if (json.contains("members") && !json["members"].is_null())
        {
            const auto& members = json["members"];
            if (!members.is_array() || members.size() > 16) return false;
            for (const auto& value : members)
            {
                MemberStatus member{value.at("name"), value.at("level"), value.at("resets"), value.at("health"),
                    value.at("maximumHealth"), value.at("mana"), value.at("maximumMana"), value.at("buffs").get<std::vector<int>>(),
                    value.value("shield", 0), value.value("maximumShield", 0), value.value("classMask", 0)};
                if (member.name.empty() || member.name.size() > 32 || member.level < 0 || member.resets < 0
                    || member.health < 0 || member.maximumHealth < 0 || member.mana < 0 || member.maximumMana < 0
                    || member.shield < 0 || member.maximumShield < 0 || member.buffs.size() > 8) return false;
                for (int id : member.buffs) if (id < 1 || id > 160) return false;
                for (const auto& previous : next.members) if (previous.name == member.name) return false;
                next.members.push_back(std::move(member));
            }
        }
        const auto& parties = json.at("parties");
        if (next.request <= 0 || next.status < 0 || next.status > (next.supportsRules ? 9 : 6) || !parties.is_array() || parties.size() > 128) return false;
        for (const auto& row : parties)
        {
            Entry entry{row.at("id"), row.at("leader"), row.at("map"), row.at("members"), row.at("capacity"), {}, {}, {}};
            if (next.supportsRules)
            {
                entry.rules = ReadRules(row.value("rules", nlohmann::json{}));
                if (const auto classes = row.find("memberClasses"); classes != row.end() && classes->is_array() && classes->size() <= 5)
                    entry.memberClasses = classes->get<std::vector<int>>();
                if (const auto canEnter = row.find("canEnterMap"); canEnter != row.end() && canEnter->is_boolean())
                    entry.canEnterMap = canEnter->get<bool>();
                entry.leaderX = row.value("leaderX", -1);
                entry.leaderY = row.value("leaderY", -1);
            }
            if (entry.id.size() != 32 || entry.leader.empty() || entry.leader.size() > 32
                || entry.map < 0 || entry.map > 65535 || entry.members < 1 || entry.capacity < entry.members || entry.capacity > 255) return false;
            next.parties.push_back(std::move(entry));
        }
        if (!json.at("target").is_null())
        {
            const auto& target = json.at("target");
            next.hasTarget = true; next.targetName = target.at("name"); next.targetMap = target.at("map");
            next.targetX = target.at("x"); next.targetY = target.at("y");
            if (next.targetName.empty() || next.targetName.size() > 32 || next.targetMap < 0 || next.targetMap > 65535
                || next.targetX < 0 || next.targetX > 255 || next.targetY < 0 || next.targetY > 255) return false;
        }
        if (next.request == listRequest)
        {
            Listings = next.parties;
            ++ListRevision;
        }
        if (next.request == writeRequest)
        {
            acknowledgedWrite = next.request;
            writeStatus = next.status;
        }
        Data = std::move(next); Received = timeGetTime(); return true;
    }
    catch (const std::exception&) { return false; }
}
const MemberStatus* FindMember(const std::string& name)
{
    for (const auto& member : Data.members) if (member.name == name) return &member;
    return nullptr;
}
std::optional<int> WriteStatus(int request)
{
    if (request != 0 && request == acknowledgedWrite) return writeStatus;
    return std::nullopt;
}

void Reset()
{
    Data = {};
    Listings.clear();
    ++ListRevision;
    listRequest = writeRequest = acknowledgedWrite = 0;
    Received = 0;
}
}
