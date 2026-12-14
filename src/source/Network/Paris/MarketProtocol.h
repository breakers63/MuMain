#pragma once

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace Network::Paris::Market
{
inline constexpr int CatalogPageSize = 12;
inline constexpr int SellerPageSize = 4;
inline constexpr std::uint8_t AnyLevel = 0xFF;
inline constexpr std::array<std::uint8_t, 7> WalletCurrencies{0, 1, 2, 3, 4, 5, 9};

enum class SearchView { Listings, Sellers, SellerItems };

struct SearchFilters
{
    std::uint8_t qualityBits = 0;
    std::uint8_t minLevel = AnyLevel;
    std::uint8_t maxLevel = AnyLevel;
    std::uint8_t minExcellent = 0;
    std::uint8_t classFamily = 0xFF;
    std::uint8_t classMask = 0;
    std::uint16_t categoryMask = 0;
    std::uint8_t rarity = 0xFF;
};

struct FilterLimits
{
    std::uint8_t level = 15;
    std::uint8_t excellent = 3;
    std::uint8_t qualities = 0x3F;
    std::uint8_t rarities = 0x0F;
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
    bool advancedSearch = false;
    bool multiFilter = false;
    bool rarityFilter = false;
    bool walletSupported = false;
    FilterLimits filterLimits;
    SearchView view = SearchView::Listings;
    std::uint16_t page = 0;
    std::int32_t total = 0;
    std::wstring status;
    std::vector<Listing> listings;
    struct Seller { std::wstring name; std::uint8_t characterClass = 0xFF; };
    std::vector<Seller> sellers;
    std::array<std::optional<std::int64_t>, WalletCurrencies.size()> wallet;
};

extern Snapshot Data;
bool Receive(const std::uint8_t* packet, int size);
bool ReadBalances(const std::uint8_t* packet, int size, std::int64_t& zen, std::int64_t& coins);
bool RequestCapability();
bool IsSearchPending();
bool HasSearchFailed();
bool RequestWallet();
std::optional<std::int64_t> WalletBalance(std::uint8_t currency);
bool SupportsAdvancedSearch();
bool RequestSearch(std::uint16_t page, std::uint8_t category, std::uint8_t currency, const std::wstring& query, std::uint8_t sort = 0);
bool RequestSearch(std::uint16_t page, std::uint8_t category, std::uint8_t currency, const std::wstring& query,
    std::uint8_t sort, const SearchFilters& filters);
bool RequestSellerSearch(SearchView view, const std::wstring& seller, std::uint16_t page,
    std::uint8_t category, std::uint8_t currency, const std::wstring& query, std::uint8_t sort,
    const SearchFilters& filters);
bool RequestBuy(const Listing& listing);
bool IsBuyPending();
bool RequestSetPrice(int slot, std::uint8_t currency, int amount);
} // namespace Network::Paris::Market
