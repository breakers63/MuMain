#include "stdafx.h"
#include "Data/Translation/ParisMarketText.h"
#include "GameLogic/Items/MarketPrice.h"
#include "Network/Paris/MarketProtocol.h"
#include "Network/Server/ExtendedItemData.h"

#include "Network/Server/SocketSystem.h"
#include "Network/Server/WSclient.h"

#include <algorithm>
#include <cstring>
#include <objbase.h>
#include <span>

namespace Network::Paris::Market
{
namespace Text = Data::Translation::ParisMarket;
using Text::Label;
namespace
{
constexpr std::uint8_t Head = 0xFA;
constexpr std::uint8_t Version = 1;
constexpr std::uint8_t Capability = 0xE2;
constexpr std::uint8_t Search = 0xE4;
constexpr std::uint8_t SearchResults = 0xE5;
constexpr std::uint8_t Buy = 0xE6;
constexpr std::uint8_t BuyResult = 0xE7;
constexpr std::uint8_t SetPrice = 0xE8;
constexpr std::uint8_t SetPriceResult = 0xE9;
constexpr std::uint8_t Balances = 0xEA;
constexpr std::uint8_t Error = 0xEB;
constexpr std::uint8_t SellerSearch = 0xEC;
constexpr std::uint8_t SellerSearchResults = 0xED;
constexpr std::uint8_t SellerItems = 0xEE;
constexpr std::uint8_t SellerItemResults = 0xEF;
constexpr std::uint8_t WalletRequest = 0xF0;
constexpr std::uint8_t WalletResult = 0xF1;
constexpr std::uint8_t AnyFilter = 0xFF;
constexpr int ListingHeaderSize = 54;
constexpr std::uint8_t AdvancedSearchCapability = 0x04;
constexpr std::uint8_t MultiFilterCapability = 0x08;
constexpr std::uint8_t RarityCapability = 0x10;
constexpr std::uint8_t FilterMetadataCapability = 0x20;
constexpr std::uint8_t WalletCapability = 0x40;
constexpr std::uint8_t FilterMetadataVersion = 1;
constexpr std::uint8_t SellerClassResponseVersion = 3;
constexpr int MaximumFilterTextBytes = 64;
constexpr int MaximumResults = 1000000;
constexpr DWORD PriceReplyTimeoutMs = 15000;
constexpr DWORD SearchReplyTimeoutMs = 5000;
struct PendingPrice
{
    std::uint8_t currency;
    DWORD sentAt;
};
std::array<std::optional<PendingPrice>, 256> g_pendingPrices;
std::uint32_t g_nextSearchId = 0, g_pendingSearchId = 0;
SearchView g_pendingSearch = SearchView::Listings;
std::optional<DWORD> g_searchSentAt;
bool g_searchFailed = false;
std::optional<GUID> g_pendingBuyId;
std::optional<Listing> g_pendingBuyListing;
DWORD g_buySentAt = 0;

bool Connected()
{
    return SocketClient && SocketClient->IsConnected();
}

bool ReadUtf8(const std::uint8_t* data, int size, std::wstring& output)
{
    if (!data || size <= 0)
        return false;
    int textSize = 0;
    while (textSize < size && data[textSize] != 0)
        ++textSize;
    if (textSize == 0)
        return false;
    const int length = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS,
        reinterpret_cast<const char*>(data), textSize, nullptr, 0);
    if (length <= 0 || length > 64)
        return false;
    output.resize(static_cast<std::size_t>(length));
    return MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS,
        reinterpret_cast<const char*>(data), textSize, output.data(), length) == length;
}

std::optional<std::string> WriteUtf8(const std::wstring& text)
{
    if (text.empty()) return std::string{};
    if (text.size() > MaximumFilterTextBytes || text.find(L'\0') != std::wstring::npos) return std::nullopt;
    const int length = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, text.data(),
        static_cast<int>(text.size()), nullptr, 0, nullptr, nullptr);
    if (length <= 0 || length > MaximumFilterTextBytes) return std::nullopt;
    std::string result(static_cast<std::size_t>(length), '\0');
    if (WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, text.data(), static_cast<int>(text.size()),
        result.data(), length, nullptr, nullptr) != length) return std::nullopt;
    return result;
}

template<class T> T Read(const std::uint8_t* bytes)
{
    T result{};
    std::memcpy(&result, bytes, sizeof(result));
    return result;
}

bool AppendFilters(std::vector<std::uint8_t>& packet, const SearchFilters& filters, std::uint8_t category)
{
    if (!SupportsAdvancedSearch()) return true;
    const auto& limits = Data.filterLimits;
    if ((filters.qualityBits & ~limits.qualities) != 0
        || (filters.minLevel != AnyLevel && filters.minLevel > limits.level)
        || (filters.maxLevel != AnyLevel && filters.maxLevel > limits.level)
        || (filters.minLevel != AnyLevel && filters.maxLevel != AnyLevel && filters.minLevel > filters.maxLevel)
        || filters.minExcellent > limits.excellent || (filters.classFamily != AnyFilter && filters.classFamily > 6)
        || (filters.classMask & 0x80) != 0
        || (filters.rarity != AnyFilter && (!Data.rarityFilter || filters.rarity > 3 || !(limits.rarities & (1u << filters.rarity)))))
        return false;
    if (Data.multiFilter)
    {
        const auto classes = filters.classMask ? filters.classMask
            : static_cast<std::uint8_t>(filters.classFamily == AnyFilter ? 0 : 1u << filters.classFamily);
        const auto categories = filters.categoryMask ? filters.categoryMask
            : static_cast<std::uint16_t>(category == AnyFilter ? 0 : 1u << category);
        packet[8] = AnyFilter;
        packet.insert(packet.end(), {static_cast<std::uint8_t>(Data.rarityFilter ? 3 : 2), filters.qualityBits,
            filters.minLevel, filters.maxLevel, filters.minExcellent, classes,
            static_cast<std::uint8_t>(categories), static_cast<std::uint8_t>(categories >> 8)});
        if (Data.rarityFilter) packet.push_back(filters.rarity);
    }
    else
    {
        packet.insert(packet.end(), {1, filters.qualityBits, filters.minLevel, filters.maxLevel, filters.minExcellent});
        if (filters.classFamily != AnyFilter) packet.push_back(filters.classFamily);
    }
    return true;
}

std::uint8_t SearchSubcode(SearchView view)
{
    return view == SearchView::Sellers ? SellerSearch : view == SearchView::SellerItems ? SellerItems : Search;
}

bool SendSearch(SearchView view, const std::wstring& seller, std::uint16_t page, std::uint8_t category,
    std::uint8_t currency, const std::wstring& query, std::uint8_t sort, const SearchFilters& filters)
{
    if (IsSearchPending() || !Connected() || !Data.supported || (view != SearchView::Listings && !Data.sellerSearch)
        || sort > (SupportsAdvancedSearch() ? 2 : 1) || (category != AnyFilter && category > 15)
        || (currency != AnyFilter && std::find(WalletCurrencies.begin(), WalletCurrencies.end(), currency) == WalletCurrencies.end()))
        return false;
    const auto text = WriteUtf8(query);
    const auto sellerName = WriteUtf8(seller);
    if (!text || !sellerName || (view == SearchView::SellerItems && sellerName->empty())) return false;
    std::vector<std::uint8_t> packet{0xC1, 0, Head, SearchSubcode(view), Version,
        static_cast<std::uint8_t>(page), static_cast<std::uint8_t>(page >> 8),
        static_cast<std::uint8_t>(view == SearchView::Sellers ? SellerPageSize : CatalogPageSize), category, currency,
        sort, static_cast<std::uint8_t>(text->size())};
    std::uint32_t requestId = 0;
    if (view != SearchView::Listings)
    {
        requestId = ++g_nextSearchId;
        if (requestId == 0) requestId = ++g_nextSearchId;
        for (int shift = 0; shift < 32; shift += 8) packet.push_back(static_cast<std::uint8_t>(requestId >> shift));
    }
    if (view == SearchView::SellerItems)
    {
        packet.push_back(static_cast<std::uint8_t>(sellerName->size()));
        packet.insert(packet.end(), sellerName->begin(), sellerName->end());
    }
    packet.insert(packet.end(), text->begin(), text->end());
    if (!AppendFilters(packet, filters, category)) return false;
    packet[1] = static_cast<std::uint8_t>(packet.size());
    g_pendingSearch = view;
    g_pendingSearchId = requestId;
    g_searchSentAt = GetTickCount();
    g_searchFailed = false;
    SocketClient->Send(packet.data(), static_cast<int>(packet.size()));
    Data.status = view == SearchView::Sellers ? Text::Get(Label::SearchSellers) : Text::Get(Label::SearchListings);
    return true;
}

} // namespace

Snapshot Data;

bool RequestCapability()
{
    constexpr std::uint8_t packet[] = {0xC1, 6, Head, Capability, Version, FilterMetadataVersion};
    g_pendingSearch = SearchView::Listings;
    g_pendingSearchId = 0;
    g_searchSentAt.reset();
    g_searchFailed = false;
    if (!Connected())
    {
        Data.status = Text::Get(Label::NoConnection);
        return false;
    }
    Data = {};
    Data.status = Text::Get(Label::Connecting);
    SocketClient->Send(packet, sizeof(packet));
    return true;
}

bool IsSearchPending()
{
    if (!g_searchSentAt) return false;
    if (Connected() && GetTickCount() - *g_searchSentAt < SearchReplyTimeoutMs) return true;
    g_searchSentAt.reset();
    g_searchFailed = true;
    Data.status = Text::Get(Label::SearchTimeout);
    return false;
}

bool HasSearchFailed()
{
    return g_searchFailed;
}

bool RequestSearch(std::uint16_t page, std::uint8_t category, std::uint8_t currency, const std::wstring& query, std::uint8_t sort)
{
    return RequestSearch(page, category, currency, query, sort, {});
}

bool SupportsAdvancedSearch()
{
    return Data.supported && Data.advancedSearch;
}

bool RequestWallet()
{
    if (!Connected() || !Data.supported || !Data.walletSupported) return false;
    constexpr std::uint8_t packet[] = {0xC1, 5, Head, WalletRequest, Version};
    SocketClient->Send(packet, sizeof(packet));
    return true;
}

std::optional<std::int64_t> WalletBalance(std::uint8_t currency)
{
    const auto it = std::find(WalletCurrencies.begin(), WalletCurrencies.end(), currency);
    return it == WalletCurrencies.end() ? std::nullopt : Data.wallet[it - WalletCurrencies.begin()];
}

bool RequestSearch(std::uint16_t page, std::uint8_t category, std::uint8_t currency, const std::wstring& query,
    std::uint8_t sort, const SearchFilters& filters)
{
    return SendSearch(SearchView::Listings, {}, page, category, currency, query, sort, filters);
}

bool RequestSellerSearch(SearchView view, const std::wstring& seller, std::uint16_t page,
    std::uint8_t category, std::uint8_t currency, const std::wstring& query, std::uint8_t sort, const SearchFilters& filters)
{
    return SendSearch(view, seller, page, category, currency, query, sort, filters);
}

bool RequestBuy(const Listing& listing)
{
    if (!Connected() || !Data.supported || IsBuyPending() || listing.amount <= 0)
        return false;
    GUID requestId{};
    if (FAILED(CoCreateGuid(&requestId)))
        return false;
    std::uint8_t packet[41] = {0xC1, 41, Head, Buy, Version};
    std::memcpy(packet + 5, &requestId, sizeof(requestId));
    std::memcpy(packet + 21, listing.id.data(), listing.id.size());
    std::memcpy(packet + 37, &listing.revision, sizeof(listing.revision));
    g_pendingBuyId = requestId;
    g_pendingBuyListing = listing;
    g_buySentAt = GetTickCount();
    SocketClient->Send(packet, sizeof(packet));
    Data.status = Text::Get(Label::BuySent);
    return true;
}

bool IsBuyPending()
{
    constexpr DWORD TimeoutMs = 15000;
    if (!g_pendingBuyId) return false;
    if (Connected() && GetTickCount() - g_buySentAt < TimeoutMs) return true;
    g_pendingBuyId.reset();
    g_pendingBuyListing.reset();
    Data.status = Text::Get(Label::BuyTimeout);
    return false;
}

bool RequestSetPrice(int slot, std::uint8_t currency, int amount)
{
    if (!Connected() || !Data.supported || !Data.currencyPricing || slot < 0 || slot > 255
        || !GameLogic::Items::MarketPrice::ToPrice(currency, amount)) return false;
    std::uint8_t packet[11] = {0xC1, 11, Head, SetPrice, Version, static_cast<std::uint8_t>(slot), currency};
    const auto value = static_cast<std::uint32_t>(amount);
    std::memcpy(packet + 7, &value, sizeof(value));
    g_pendingPrices[slot] = PendingPrice{currency, GetTickCount()};
    SocketClient->Send(packet, sizeof(packet));
    Data.status = Text::Get(Label::SavingPrice);
    return true;
}

bool ReadBalances(const std::uint8_t* packet, int size, std::int64_t& zen, std::int64_t& coins)
{
    constexpr int HeaderSize = 5;
    constexpr int PacketSize = HeaderSize + 2 * sizeof(std::int64_t);
    if (!packet || size != PacketSize || packet[0] != 0xC1 || packet[1] != PacketSize
        || packet[2] != Head || packet[3] != Balances || packet[4] != Version)
        return false;
    std::memcpy(&zen, packet + HeaderSize, sizeof(zen));
    std::memcpy(&coins, packet + HeaderSize + sizeof(zen), sizeof(coins));
    return zen >= 0 && coins >= 0;
}

namespace
{
bool ReadCapability(std::span<const std::uint8_t> payload)
{
    if (payload.size() < 2) return false;
    const auto flags = payload.size() >= 3 ? payload[2] : 0;
    Data.supported = payload[1] != 0;
    Data.sellerSearch = Data.supported && (flags & 1) != 0;
    Data.currencyPricing = Data.supported && (flags & 2) != 0;
    Data.advancedSearch = Data.supported && (flags & AdvancedSearchCapability) != 0;
    Data.multiFilter = Data.advancedSearch && (flags & MultiFilterCapability) != 0;
    Data.rarityFilter = Data.multiFilter && (flags & RarityCapability) != 0;
    Data.walletSupported = Data.supported && (flags & WalletCapability) != 0;
    Data.filterLimits = {};
    if (payload.size() >= 8 && (flags & FilterMetadataCapability) != 0 && payload[3] == FilterMetadataVersion
        && payload[4] <= 15 && payload[5] <= 6 && !(payload[6] & ~0x3F) && !(payload[7] & ~0x0F))
        Data.filterLimits = {payload[4], payload[5], payload[6], payload[7]};
    Data.status = Data.supported ? Text::Get(Label::MarketAvailable) : Text::Get(Label::MarketUnavailable);
    return true;
}

bool ReadListings(std::span<const std::uint8_t> payload, SearchView view)
{
    if (!g_searchSentAt || g_pendingSearch != view) return false;
    if (view == SearchView::SellerItems)
    {
        if (payload.size() < 13 || Read<std::uint32_t>(payload.data() + 1) != g_pendingSearchId) return false;
        payload = payload.subspan(4);
    }
    if (payload.size() < 9 || payload[3] < 1 || payload[3] > CatalogPageSize || payload[8] > payload[3]) return false;
    const auto total = Read<std::int32_t>(payload.data() + 4);
    if (total < 0 || total > MaximumResults) return false;
    const auto page = Read<std::uint16_t>(payload.data() + 1);
    const int count = payload[8];
    payload = payload.subspan(9);
    std::vector<Listing> listings;
    listings.reserve(count);
    for (int index = 0; index < count; ++index)
    {
        if (payload.size() < ListingHeaderSize) return false;
        Listing listing;
        std::copy_n(payload.begin(), listing.id.size(), listing.id.begin());
        listing.revision = Read<std::uint32_t>(payload.data() + 16);
        if (!ReadUtf8(payload.data() + 36, 10, listing.seller)) listing.seller = Text::Get(Label::Seller);
        listing.category = payload[47];
        listing.currency = payload[48];
        listing.amount = Read<std::int32_t>(payload.data() + 49);
        const int itemLength = payload[53];
        payload = payload.subspan(ListingHeaderSize);
        if (listing.amount < 0 || itemLength < 5 || itemLength > 32
            || static_cast<std::size_t>(itemLength) > payload.size()) return false;
        const auto item = payload.first(itemLength);
        if (!Network::Items::ExtendedItemLength(item)) return false;
        listing.itemData.assign(item.begin(), item.end());
        listings.push_back(std::move(listing));
        payload = payload.subspan(itemLength);
    }
    if (!payload.empty()) return false;
    Data.view = view;
    Data.page = page;
    Data.total = total;
    Data.listings = std::move(listings);
    Data.sellers.clear();
    Data.status = Data.listings.empty() ? Text::Get(Label::NoListings) : Text::Get(Label::ListingsUpdated);
    g_searchSentAt.reset();
    return true;
}

bool ReadSellers(std::span<const std::uint8_t> payload)
{
    if (!g_searchSentAt || g_pendingSearch != SearchView::Sellers || payload.size() < 13
        || Read<std::uint32_t>(payload.data() + 1) != g_pendingSearchId) return false;
    const bool hasClasses = payload[0] == SellerClassResponseVersion;
    const auto page = Read<std::uint16_t>(payload.data() + 5);
    const auto total = Read<std::int32_t>(payload.data() + 8);
    const int count = payload[12];
    if (total < 0 || total > MaximumResults || count > SellerPageSize) return false;
    payload = payload.subspan(13);
    std::vector<Snapshot::Seller> sellers;
    sellers.reserve(count);
    for (int index = 0; index < count; ++index)
    {
        if (payload.empty()) return false;
        const auto length = payload.front();
        payload = payload.subspan(1);
        if (length == 0 || length > MaximumFilterTextBytes
            || payload.size() < static_cast<std::size_t>(length + (hasClasses ? 1 : 0))) return false;
        Snapshot::Seller seller;
        if (!ReadUtf8(payload.data(), length, seller.name)) return false;
        if (hasClasses) seller.characterClass = payload[length];
        payload = payload.subspan(length + (hasClasses ? 1 : 0));
        sellers.push_back(std::move(seller));
    }
    if (!payload.empty()) return false;
    Data.view = SearchView::Sellers;
    Data.page = page;
    Data.total = total;
    Data.sellers = std::move(sellers);
    Data.listings.clear();
    Data.status = Data.sellers.empty() ? Text::Get(Label::NoSellers) : Text::Get(Label::SellersUpdated);
    g_searchSentAt.reset();
    return true;
}

bool ReadWallet(std::span<const std::uint8_t> payload)
{
    if (!Data.walletSupported || payload.size() != 1 + Data.wallet.size() * sizeof(std::int64_t)) return false;
    for (std::size_t index = 0; index < Data.wallet.size(); ++index)
    {
        const auto balance = Read<std::int64_t>(payload.data() + 1 + index * sizeof(std::int64_t));
        Data.wallet[index] = balance >= 0 ? std::optional{balance} : std::nullopt;
    }
    return true;
}

bool ReadBuyResult(std::span<const std::uint8_t> payload)
{
    if (!g_pendingBuyId || !g_pendingBuyListing || payload.size() < 38
        || std::memcmp(&*g_pendingBuyId, payload.data() + 2, sizeof(GUID)) != 0
        || !std::equal(g_pendingBuyListing->id.begin(), g_pendingBuyListing->id.end(), payload.begin() + 18))
        return false;
    Data.status = payload[1] <= 1 ? I18N::Game::PurchaseCompleted : Text::Get(Label::BuyRejected);
    if (payload[1] == 4)
    {
        const auto currency = g_pendingBuyListing->currency;
        const auto match = std::find(WalletCurrencies.begin(), WalletCurrencies.end(), currency);
        if (payload.size() >= 43 && payload[38] == currency && match != WalletCurrencies.end())
        {
            const auto missing = Read<std::int32_t>(payload.data() + 39);
            if (missing > 0)
                Data.status = std::wstring(Text::Get(Label::MissingCurrency)) + L" " + std::to_wstring(missing)
                    + L" " + Text::CurrencyName(*match);
        }
        else Data.status = Text::Get(Label::InsufficientBalance);
    }
    g_pendingBuyId.reset();
    g_pendingBuyListing.reset();
    return true;
}
} // namespace

bool Receive(const std::uint8_t* packet, int size)
{
    if (!packet || size < 5) return false;
    const bool longHeader = packet[0] == 0xC2 || packet[0] == 0xC4;
    const bool shortHeader = packet[0] == 0xC1 || packet[0] == 0xC3;
    if (!longHeader && !shortHeader) return false;
    const int headOffset = longHeader ? 3 : 2;
    const int subOffset = headOffset + 1;
    const int payloadOffset = subOffset + 1;
    const int declaredSize = longHeader ? (packet[1] << 8) | packet[2] : packet[1];
    if (declaredSize != size || size <= payloadOffset || packet[headOffset] != Head) return false;
    const auto subcode = packet[subOffset];
    const std::span payload(packet + payloadOffset, static_cast<std::size_t>(size - payloadOffset));
    if (payload[0] != Version && !(Data.rarityFilter && subcode == SellerSearchResults && payload[0] == SellerClassResponseVersion))
        return false;
    switch (subcode)
    {
    case Capability: return ReadCapability(payload);
    case SearchResults: return ReadListings(payload, SearchView::Listings);
    case SellerSearchResults: return ReadSellers(payload);
    case SellerItemResults: return ReadListings(payload, SearchView::SellerItems);
    case WalletResult: return ReadWallet(payload);
    case BuyResult: return ReadBuyResult(payload);
    default: break;
    }
    if (subcode == SetPriceResult)
    {
        if (packet[0] != 0xC1 || payload.size() != 4) return false;
        auto& pending = g_pendingPrices[payload[2]];
        if (!pending || pending->currency != payload[3] || GetTickCount() - pending->sentAt >= PriceReplyTimeoutMs)
            return false;
        pending.reset();
        Data.status = payload[1] == 1 ? Text::Get(Label::PriceSaved) : Text::Get(Label::PriceRejected);
        return true;
    }
    if (subcode == Error)
    {
        if (packet[0] != 0xC1 || payload.size() != 3 || payload[1] < 1 || payload[1] > 3) return false;
        const auto request = payload[2];
        if (g_searchSentAt && request == SearchSubcode(g_pendingSearch))
        {
            g_searchSentAt.reset();
            g_searchFailed = true;
            Data.status = Text::Get(Label::SearchRejected);
            return true;
        }
        if (request == Buy && g_pendingBuyId)
        {
            g_pendingBuyId.reset();
            g_pendingBuyListing.reset();
            Data.status = Text::Get(Label::BuyRequestRejected);
            return true;
        }
        if (request != SetPrice) return false;
        Data.status = Text::Get(Label::PriceRequestRejected);
        return true;
    }
    return false;
}
} // namespace Network::Paris::Market
