#pragma once
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>
namespace Network::Paris::PartyFinder
{
constexpr int PageSize = 4;
constexpr int AllClassesMask = 127;
struct Rules
{
    bool requiresPin = false, guildOnly = false, similarResets = false;
    int classMask = 0, minimumResets = 0, maximumResets = 0;
};
struct Entry
{
    std::string id, leader;
    int map = 0, members = 0, capacity = 0;
    Rules rules;
    std::vector<int> memberClasses;
    std::optional<bool> canEnterMap;
    int leaderX = -1, leaderY = -1;
};
struct MemberStatus
{
    std::string name;
    int level = 0, resets = 0, health = 0, maximumHealth = 0, mana = 0, maximumMana = 0;
    std::vector<int> buffs;
    int shield = 0, maximumShield = 0;
    int classMask = 0;
};
struct Snapshot
{
    int request = 0, status = 0;
    bool isPublic = false, hasTarget = false, followEnabled = true, autoAcceptParty = false;
    bool showBuffs = true, blockSummon = false;
    std::vector<MemberStatus> members;
    std::string targetName;
    int targetMap = 0, targetX = 0, targetY = 0;
    std::vector<Entry> parties;
    bool supportsRules = false, supportsRuleUpdates = false;
    Rules ownRules;
};
extern Snapshot Data;
extern std::vector<Entry> Listings;
extern std::uint32_t Received;
extern std::uint32_t ListRevision;
std::optional<int> WriteStatus(int request);
bool Receive(const std::uint8_t* packet, int size);
int Request(std::uint8_t operation, const std::string& identity = {});
bool ValidPin(std::string_view pin);
int RequestRules(const Rules& rules, std::string_view pin);
int UpdateRules(const Rules& rules, std::string_view pin);
int JoinWithPin(const std::string& identity, std::string_view pin);
const MemberStatus* FindMember(const std::string& name);
void Reset();
}
