#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace Network::Paris::Market
{
inline constexpr int CatalogPageSize = 12;
inline constexpr std::uint8_t AnyLevel = 0xFF;

struct SearchFilters
{
    std::uint8_t qualityBits = 0;
    std::uint8_t minLevel = AnyLevel;
    std::uint8_t maxLevel = AnyLevel;
    std::uint8_t minExcellent = 0;
    std::uint8_t classFamily = 0xFF;
};

struct Listing
{
    std::array<std::uint8_t, 16> id{};
    std::uint32_t revision = 0;
    std::wstring seller;
    std::uint8_t category = 0;
    std::uint8_t currency = 0;
    std::int32_t amount = 0;
    std::vector<std::uint8_t> itemData;
};

struct Snapshot
{
    bool supported = false;
    bool sellerSearch = false;
    bool currencyPricing = false;
    std::uint16_t page = 0;
    std::int32_t total = 0;
    std::wstring status = L"Mercado sin consultar";
    std::vector<Listing> listings;
};

extern Snapshot Data;
bool Receive(const std::uint8_t* packet, int size);
bool ReadBalances(const std::uint8_t* packet, int size, std::int64_t& zen, std::int64_t& coins);
bool RequestCapability();
bool SupportsAdvancedSearch();
bool RequestSearch(std::uint16_t page, std::uint8_t category, std::uint8_t currency, const std::wstring& query, std::uint8_t sort = 0);
bool RequestSearch(std::uint16_t page, std::uint8_t category, std::uint8_t currency, const std::wstring& query,
    std::uint8_t sort, const SearchFilters& filters);
bool RequestBuy(const Listing& listing);
bool RequestSetPrice(int slot, std::uint8_t currency, int amount);
} // namespace Network::Paris::Market
