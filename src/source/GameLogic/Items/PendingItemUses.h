#pragma once

#include <algorithm>
#include <cstdint>
#include <deque>
#include <optional>

namespace GameLogic::Items
{
// Refusals have no slot in the protocol. Match them in the order the requests were sent.
class PendingItemUses
{
    struct Use
    {
        int source;
        std::optional<int> target;
        std::uint64_t id;
    };

    std::deque<Use> uses;
    std::uint64_t nextId = 1;

public:
    std::uint64_t Add(int source, std::optional<int> target)
    {
        if (uses.size() >= 32)
            uses.pop_front();
        const auto id = nextId++;
        uses.push_back({source, target, id});
        return id;
    }

    std::uint64_t Refused()
    {
        if (uses.empty())
            return 0;
        const auto id = uses.front().id;
        uses.pop_front();
        return id;
    }

    std::uint64_t Answered(int slot)
    {
        auto i = std::find_if(uses.begin(), uses.end(), [slot](const Use& use)
                              { return use.source == slot || use.target == slot; });
        if (i == uses.end())
            return 0;
        const auto id = i->id;
        uses.erase(i);
        return id;
    }

    void Clear() { uses.clear(); }
};

inline PendingItemUses& HeroPendingItemUses()
{
    static PendingItemUses pending;
    return pending;
}
}
