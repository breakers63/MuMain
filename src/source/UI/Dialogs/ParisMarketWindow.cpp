#include "stdafx.h"
#include "ParisWindowGroup.h"
#include "Render/Items/ItemPreviewFit.h"
#include "UI/Dialogs/ParisMarketWindow.h"

#include "Character/CharacterManager.h"
#include "Data/Translation/ParisMarketText.h"
#include "GameLogic/Items/ItemCategories.h"
#include "GameLogic/Items/ItemRarityConfig.h"
#include "I18N/All.h"
#include "Network/Paris/ItemRarityProtocol.h"
#include "Network/Paris/ParisPacketDispatch.h"
#include "Core/Platform/PathResolve.h"
#include "Core/Utilities/StringUtils.h"
#include "UI/Core/WindowManager.h"
#include "UI/Core/WindowSystem.h"
#include "UI/Inventory/ItemMng.h"
#include "Engine/Object/ZzzInventory.h"
#include "GameShop/InGameShopSystem.h"
#include "Network/Server/WSclient.h"
#include "UI/Core/WindowCommon.h"
#include "UI/RmlBridge/RmlColor.h"
#include "UI/RmlBridge/RmlPointer.h"
#include "UI/Tooltip/ItemTooltipText.h"
#include "UI/Tooltip/LegacyTextListTooltip.h"

#include <RmlUi/Core/DataModelHandle.h>
#include <RmlUi/Core/Context.h>
#include <RmlUi/Core/Event.h>
#include <RmlUi/Core/Input.h>

#include <algorithm>
#include <bit>
#include <filesystem>
#include <limits>
#include <string>
#include <string_view>

namespace mu::ui::window
{
namespace
{
constexpr DWORD InterfaceId = 0x504D4B54u;
namespace Market = Network::Paris::Market;
namespace Text = Data::Translation::ParisMarket;
using Text::Label;
constexpr int PageSize = Network::Paris::Market::CatalogPageSize;
constexpr int AnyFilter = 255;
constexpr char ReferenceArtPath[] = "Data/Interface/MarketParis_VulkanAtlas.OZT";
constexpr int CategoryOrder[]{7, 8, 9, 10, 11, 13, 0, 2, 5, 4, 3, 6, 12, 1, 14, 15};
constexpr const char* ClassNames[]{"Dark Wizard", "Dark Knight", "Elf", "Magic Gladiator", "Dark Lord", "Summoner", "Rage Fighter"};
constexpr const char* ClassCaptions[]{"DW", "DK", "EL", "MG", "DL", "SU", "RF"};

constexpr std::pair<const char*, Label> MarketLabels[]{
    {"mkt_market_title", Label::MarketTitle},
    {"mkt_explore", Label::Explore},
    {"mkt_my_listings", Label::MyListings},
    {"mkt_sellers", Label::Sellers},
    {"mkt_sell", Label::Sell},
    {"mkt_list_item", Label::ListItem},
    {"mkt_balance", Label::Balance},
    {"mkt_search_name", Label::SearchName},
    {"mkt_item_name", Label::ItemName},
    {"mkt_category", Label::Category},
    {"mkt_currency", Label::Currency},
    {"mkt_text", Label::Text},
    {"mkt_remove_filter", Label::RemoveFilter},
    {"mkt_more", Label::More},
    {"mkt_clear", Label::Clear},
    {"mkt_clear_filters", Label::ClearFilters},
    {"mkt_no_filters", Label::NoFilters},
    {"mkt_any", Label::Any},
    {"mkt_or_more", Label::OrMore},
    {"mkt_excellent_options", Label::ExcellentOptions},
    {"mkt_rarity", Label::Rarity},
    {"mkt_all_rarities", Label::AllRarities},
    {"mkt_sort", Label::Sort},
    {"mkt_lowest_price", Label::LowestPrice},
    {"mkt_highest_price", Label::HighestPrice},
    {"mkt_newest", Label::Newest},
    {"mkt_searching", Label::Searching},
    {"mkt_empty_listings", Label::EmptyListings},
    {"mkt_empty_sellers", Label::EmptySellers},
    {"mkt_filters_unavailable", Label::FiltersUnavailable},
    {"mkt_buy_item", Label::BuyItem},
    {"mkt_purchase_details", Label::PurchaseDetails},
    {"mkt_seller", Label::Seller},
    {"mkt_price", Label::Price},
    {"mkt_item_options", Label::ItemOptions},
    {"mkt_no_options", Label::NoOptions},
    {"mkt_ancient", Label::Ancient},
    {"mkt_luck", Label::Luck},
    {"mkt_skill", Label::Skill},
    {"mkt_sockets", Label::Sockets},
    {"mkt_bless", Label::Bless},
    {"mkt_soul", Label::Soul},
    {"mkt_life", Label::Life},
    {"mkt_creation", Label::Creation},
    {"mkt_chaos", Label::Chaos},
};
constexpr std::pair<const char*, const wchar_t* const*> SharedLabels[]{
    {"mkt_close", &I18N::Game::Close},
    {"mkt_search", &I18N::Game::PartyFinderSearchTab},
    {"mkt_level", &I18N::Game::Level},
    {"mkt_previous", &I18N::Game::Previous},
    {"mkt_next", &I18N::Game::Next},
    {"mkt_page", &I18N::Game::Page},
    {"mkt_confirm_purchase", &I18N::Game::ConfirmPurchase},
    {"mkt_cancel", &I18N::Game::Cancel},
    {"mkt_excellent", &I18N::Game::Excellent},
    {"mkt_harmony", &I18N::Game::Harmony},
    {"mkt_zen", &I18N::Game::Zen},
};

Rml::String Localized(Label label)
{
    return StringUtils::WideToNarrow(Text::Get(label));
}

Rml::String ClassFilterLabel(int family)
{
    constexpr const char* SpanishShortNames[]{"Mago", "Caballero", "Elfa", "Gladiador"};
    const char* locale = I18N::GetCurrentLocale();
    if (locale && std::string_view(locale) == "es" && family < static_cast<int>(std::size(SpanishShortNames)))
        return SpanishShortNames[family];
    const auto* label = gCharacterManager.GetCharacterClassText(static_cast<CLASS_TYPE>(family));
    return label && *label ? StringUtils::WideToNarrow(label) : ClassNames[family];
}

CLASS_TYPE SellerCharacterClass(std::uint8_t code)
{
    constexpr SERVER_CLASS_TYPE supported[]{DarkWizard, SoulMaster, GrandMaster, DarkKnight, BladeKnight,
        BladeMaster, FairyElf, MuseElf, HighElf, MagicGladiator, DuelMaster, DarkLord, LordEmperor,
        Summoner, BloodySummoner, DimensionMaster, RageFighter, FistMaster};
    const auto type = static_cast<SERVER_CLASS_TYPE>(code);
    if (std::find(std::begin(supported), std::end(supported), type) == std::end(supported))
        return CLASS_UNDEFINED;
    return gCharacterManager.ChangeServerClassTypeToClientClassType(type);
}

Rml::String CategoryName(int category, bool compact = false)
{
    constexpr Label names[]{Label::Swords, Label::Axes, Label::Maces, Label::Spears, Label::Bows, Label::Staves,
        Label::Shields, Label::Helms, Label::Armor, Label::Pants, Label::Gloves, Label::Boots, Label::Wings,
        Label::Accessories, Label::Jewels, Label::Scrolls};
    if (category < 0 || category >= static_cast<int>(std::size(names)))
        return {};
    std::wstring name = Text::Get(names[category]);
    if (compact && name.size() > 2)
        name.resize(2);
    return StringUtils::WideToNarrow(name.c_str());
}

Rml::String FormatAmount(std::int64_t amount)
{
    Rml::String text = std::to_string(amount);
    constexpr int GroupDigits = 3;
    for (int position = static_cast<int>(text.size()) - GroupDigits; position > 0; position -= GroupDigits)
        text.insert(position, ",");
    return text;
}

Rml::String CurrencyName(std::uint8_t currency, bool compact = false)
{
    return StringUtils::WideToNarrow(Text::CurrencyName(currency, compact));
}

Rml::String CurrencyIcon(std::uint8_t currency)
{
    return "market-currency-icon market-currency-" + std::to_string(currency);
}
} // namespace

CParisMarketWindow* g_pParisMarketWindow = nullptr;

CParisMarketWindow::~CParisMarketWindow()
{
    Release();
}

bool CParisMarketWindow::Create(CManager* manager)
{
    if (!manager)
        return false;
    m_manager = manager;
    m_capabilityHandler = Network::Paris::RegisterHandler(0xFA, 0xE2,
        [this](const std::uint8_t* packet, int size) { ReceivePacket(packet, size); });
    m_resultsHandler = Network::Paris::RegisterHandler(0xFA, 0xE5,
        [this](const std::uint8_t* packet, int size) { ReceivePacket(packet, size); });
    constexpr std::uint8_t extendedResponses[]{0xED, 0xEF, 0xF1};
    for (std::size_t i = 0; i < m_extendedHandlers.size(); ++i)
        m_extendedHandlers[i] = Network::Paris::RegisterHandler(0xFA, extendedResponses[i],
            [this](const std::uint8_t* packet, int size) { ReceivePacket(packet, size); });
    m_buyHandler = Network::Paris::RegisterHandler(0xFA, 0xE7,
        [this](const std::uint8_t* packet, int size) { ReceivePacket(packet, size); });
    m_errorHandler = Network::Paris::RegisterHandler(0xFA, 0xEB,
        [this](const std::uint8_t* packet, int size) { ReceivePacket(packet, size); });
    m_priceHandler = Network::Paris::RegisterHandler(0xFA, 0xE9,
        [](const std::uint8_t* packet, int size) { Network::Paris::Market::Receive(packet, size); });
    m_balanceHandler = Network::Paris::RegisterHandler(0xFA, 0xEA, [](const std::uint8_t* packet, int size)
    {
        std::int64_t zen, coins;
        if (!Network::Paris::Market::ReadBalances(packet, size, zen, coins)) return;
        if (CharacterMachine && zen <= (std::numeric_limits<DWORD>::max)())
            CharacterMachine->Gold = static_cast<DWORD>(zen);
        g_InGameShopSystem->SetCashCreditCard(static_cast<double>(coins));
    });
    manager->AddUIObj(InterfaceId, this);
    CObject::Show(false);
    return true;
}

void CParisMarketWindow::Release()
{
    Network::Paris::UnregisterHandler(m_capabilityHandler);
    Network::Paris::UnregisterHandler(m_resultsHandler);
    Network::Paris::UnregisterHandler(m_buyHandler);
    Network::Paris::UnregisterHandler(m_errorHandler);
    Network::Paris::UnregisterHandler(m_priceHandler);
    Network::Paris::UnregisterHandler(m_balanceHandler);
    for (const auto handler : m_extendedHandlers) Network::Paris::UnregisterHandler(handler);
    m_extendedHandlers.fill(0);
    m_balanceHandler = 0;
    m_priceHandler = 0;
    m_capabilityHandler = m_resultsHandler = m_buyHandler = m_errorHandler = 0;
    for (auto& target : m_itemTargets) target->Disable();
    ClearTooltipItems();
    m_RmlView.Release();
    m_itemTargets.clear();
    if (m_manager)
    {
        m_manager->RemoveUIObj(this);
        m_manager = nullptr;
    }
}

void CParisMarketWindow::BindModel(Rml::DataModelConstructor& c, Model& model)
{
    auto row = c.RegisterStruct<Row>();
    row.RegisterMember("seller", &Row::seller);
    row.RegisterMember("name", &Row::name);
    row.RegisterMember("level", &Row::level);
    row.RegisterMember("price", &Row::price);
    row.RegisterMember("currency", &Row::currency);
    row.RegisterMember("currency_icon", &Row::currencyIcon);
    row.RegisterMember("index", &Row::index);
    row.RegisterMember("luck", &Row::luck);
    row.RegisterMember("skill", &Row::skill);
    row.RegisterMember("excellent", &Row::excellent);
    row.RegisterMember("ancient", &Row::ancient);
    row.RegisterMember("sockets", &Row::sockets);
    row.RegisterMember("harmony", &Row::harmony);
    c.RegisterArray<std::vector<Row>>();
    auto detail = c.RegisterStruct<Detail>();
    detail.RegisterMember("label", &Detail::label);
    detail.RegisterMember("color", &Detail::color);
    detail.RegisterMember("background", &Detail::background);
    detail.RegisterMember("highlight", &Detail::highlight);
    c.RegisterArray<std::vector<Detail>>();
    auto quality = c.RegisterStruct<QualityControl>();
    quality.RegisterMember("bit", &QualityControl::bit);
    quality.RegisterMember("label", &QualityControl::label);
    quality.RegisterMember("dot_class", &QualityControl::dotClass);
    quality.RegisterMember("picked", &QualityControl::picked);
    quality.RegisterMember("available", &QualityControl::available);
    c.RegisterArray<std::vector<QualityControl>>();
    auto icon = c.RegisterStruct<IconControl>();
    icon.RegisterMember("value", &IconControl::value);
    icon.RegisterMember("classes", &IconControl::classes);
    icon.RegisterMember("name", &IconControl::name);
    icon.RegisterMember("caption", &IconControl::caption);
    icon.RegisterMember("picked", &IconControl::picked);
    c.RegisterArray<std::vector<IconControl>>();
    if (model.categories.empty())
        for (std::size_t index = 0; index < std::size(CategoryOrder); ++index)
            model.categories.push_back({CategoryOrder[index], "market-icon-art market-category-" + std::to_string(index),
                CategoryName(CategoryOrder[index]), CategoryName(CategoryOrder[index], true)});
    if (model.classes.empty())
        for (std::size_t index = 0; index < std::size(ClassNames); ++index)
            model.classes.push_back({static_cast<int>(index), "market-icon-art market-class-" + std::to_string(index),
                ClassFilterLabel(static_cast<int>(index)), ClassCaptions[index]});
    auto option = c.RegisterStruct<SelectOption>();
    option.RegisterMember("value", &SelectOption::value);
    option.RegisterMember("name", &SelectOption::name);
    option.RegisterMember("color", &SelectOption::color);
    c.RegisterArray<std::vector<SelectOption>>();
    auto seller = c.RegisterStruct<SellerRow>();
    seller.RegisterMember("index", &SellerRow::index);
    seller.RegisterMember("name", &SellerRow::name);
    seller.RegisterMember("class_name", &SellerRow::characterClass);
    seller.RegisterMember("portrait", &SellerRow::portrait);
    c.RegisterArray<std::vector<SellerRow>>();
    auto currency = c.RegisterStruct<WalletRow>();
    currency.RegisterMember("currency", &WalletRow::currency);
    currency.RegisterMember("balance", &WalletRow::balance);
    currency.RegisterMember("icon", &WalletRow::icon);
    c.RegisterArray<std::vector<WalletRow>>();
    for (const auto& [key, label] : MarketLabels)
        c.BindFunc(key, [label](Rml::Variant& value) { value = Localized(label); });
    for (const auto& [key, label] : SharedLabels)
        c.BindFunc(key, [label](Rml::Variant& value) { value = StringUtils::WideToNarrow(*label); });
    c.BindFunc("mkt_item_count", [&model](Rml::Variant& value)
    {
        value = StringUtils::WideToNarrow(Text::CountCaption(model.offerCount, false).c_str());
    });
    c.BindFunc("mkt_seller_count", [&model](Rml::Variant& value)
    {
        value = StringUtils::WideToNarrow(Text::CountCaption(model.offerCount, true).c_str());
    });
    c.Bind("status", &model.status);
    c.Bind("query", &model.query);
    c.Bind("currency", &model.currency);
    c.Bind("sort", &model.sort);
    c.Bind("level", &model.level);
    c.Bind("minimum_excellent", &model.minimumExcellent);
    c.Bind("qualities", &model.qualities);
    c.Bind("categories", &model.categories);
    c.Bind("classes", &model.classes);
    c.Bind("rarity", &model.rarity);
    c.Bind("rarity_options", &model.rarityOptions);
    c.Bind("rarity_available", &model.rarityAvailable);
    c.Bind("level_limit", &model.levelLimit);
    c.Bind("excellent_limit", &model.excellentLimit);
    c.Bind("advanced", &model.advanced);
    c.Bind("reference_art", &model.referenceArt);
    c.Bind("filters_active", &model.filtersActive);
    c.Bind("category_label", &model.categoryLabel);
    c.Bind("currency_label", &model.currencyLabel);
    c.Bind("extra_filters", &model.extraFilters);
    c.Bind("selected_name", &model.selectedName);
    c.Bind("selected_seller", &model.selectedSeller);
    c.Bind("selected_price", &model.selectedPrice);
    c.Bind("selected_balance", &model.selectedBalance);
    c.Bind("selected_currency_icon", &model.selectedCurrencyIcon);
    c.Bind("paris_coins", &model.parisCoins);
    c.Bind("zen", &model.zen);
    c.Bind("jewels", &model.jewels);
    c.Bind("wallet_available", &model.walletAvailable);
    c.Bind("sellers_available", &model.sellersAvailable);
    c.Bind("seller_view", &model.sellerView);
    c.Bind("seller_items", &model.sellerItems);
    c.Bind("seller_name", &model.sellerName);
    c.Bind("sellers", &model.sellers);
    c.Bind("confirming", &model.confirming);
    c.Bind("buying", &model.buying);
    c.Bind("details", &model.details);
    c.Bind("listings", &model.listings);
    c.Bind("empty", &model.empty);
    c.BindFunc("search_pending", [](Rml::Variant& value) { value = Market::IsSearchPending(); });
    c.BindFunc("search_failed", [](Rml::Variant& value) { value = Market::HasSearchFailed(); });
    c.BindFunc("primary_filter", [&model](Rml::Variant& value)
    {
        const auto firstClass = std::find_if(model.classes.begin(), model.classes.end(),
            [](const IconControl& family) { return family.picked; });
        if (firstClass != model.classes.end())
        {
            value = firstClass->name;
            return;
        }
        const auto firstQuality = std::find_if(model.qualities.begin(), model.qualities.end(),
            [](const QualityControl& quality) { return quality.picked; });
        value = firstQuality == model.qualities.end() ? Rml::String{} : firstQuality->label;
    });
    c.Bind("offer_count", &model.offerCount);
    c.Bind("page", &model.page);
    c.Bind("page_count", &model.pageCount);
    c.Bind("previous", &model.previous);
    c.Bind("next", &model.next);
    BindActions(c);
}

void CParisMarketWindow::BindActions(Rml::DataModelConstructor& c)
{
    BindFilterActions(c);
    c.BindEventCallback("paris_market_prev",
        [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList&)
        {
            const auto& data = Network::Paris::Market::Data;
            if (data.page > 0)
                RequestPage(data.page - 1);
        });
    c.BindEventCallback("paris_market_next",
        [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList&)
        {
            const auto& data = Network::Paris::Market::Data;
            const int size = data.view == Market::SearchView::Sellers ? Market::SellerPageSize : PageSize;
            const int pageCount = std::max(1, (data.total + size - 1) / size);
            if (data.page + 1 < pageCount)
                RequestPage(data.page + 1);
        });
    c.BindEventCallback("paris_market_open_purchase",
        [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList& args)
        { if (!args.empty()) StartPurchase(args[0].Get<int>(-1)); });
    c.BindEventCallback("paris_market_explore",
        [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList&) { SwitchView(Market::SearchView::Listings); });
    c.BindEventCallback("paris_market_sellers",
        [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList&) { SwitchView(Market::SearchView::Sellers); });
    c.BindEventCallback("paris_market_open_seller",
        [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList& args)
        { if (!args.empty()) OpenSeller(args[0].Get<int>(-1)); });
    c.BindEventCallback("paris_market_confirm_purchase",
        [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList&) { ConfirmPurchase(); });
    c.BindEventCallback("paris_market_cancel_purchase",
        [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList&) { CancelPurchase(); });
    c.BindEventCallback("paris_market_publish",
        [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList&)
        {
            CloseWindow();
            if (g_pNewUISystem) g_pNewUISystem->Show(INTERFACE_MYSHOP_INVENTORY);
        });
    c.BindEventCallback("paris_market_close",
        [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList&) { CloseWindow(); });
}

void CParisMarketWindow::BindFilterActions(Rml::DataModelConstructor& c)
{
    c.BindEventCallback("paris_market_rarity_options",
        [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList&) { SyncRarityOptions(); });
    c.BindEventCallback("paris_market_filter",
        [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList&) { m_filtersDirty = true; });
    c.BindEventCallback("paris_market_refresh",
        [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList&) { RequestRefresh(); });
    c.BindEventCallback("paris_market_submit_key",
        [this](Rml::DataModelHandle, Rml::Event& event, const Rml::VariantList&)
        {
            if (event.GetParameter<int>("key_identifier", 0) != Rml::Input::KI_RETURN) return;
            event.StopPropagation();
            RequestRefresh();
        });
    c.BindEventCallback("paris_market_category",
        [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList& args)
        {
            const int category = args.empty() ? AnyFilter : args[0].Get<int>(AnyFilter);
            if (category < 0 || (category > 15 && category != AnyFilter)) return;
            auto& model = m_RmlView.GetModel();
            if (model.multiFilter && category != AnyFilter)
                model.categoryMask ^= 1 << category;
            else
                model.category = model.category == category ? AnyFilter : category;
            m_filtersDirty = true;
        });
    c.BindEventCallback("paris_market_quality",
        [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList& args)
        {
            auto& model = m_RmlView.GetModel();
            if (!model.advanced || args.empty()) return;
            const int bit = args[0].Get<int>(0);
            if (bit <= 0 || bit > 32 || !std::has_single_bit(static_cast<unsigned>(bit))
                || (Market::Data.filterLimits.qualities & bit) == 0) return;
            model.qualityBits ^= bit;
            m_filtersDirty = true;
        });
    c.BindEventCallback("paris_market_remove_primary_filter",
        [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList&)
        {
            auto& model = m_RmlView.GetModel();
            if (model.multiFilter && model.classMask)
                model.classMask &= model.classMask - 1;
            else if (!model.multiFilter && model.classFamily != AnyFilter)
                model.classFamily = AnyFilter;
            else if (model.qualityBits)
                model.qualityBits &= model.qualityBits - 1;
            else
                return;
            m_filtersDirty = true;
        });
    c.BindEventCallback("paris_market_class",
        [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList& args)
        {
            auto& model = m_RmlView.GetModel();
            const int family = args.empty() ? AnyFilter : args[0].Get<int>(AnyFilter);
            if (!model.advanced || family < 0 || family > 6) return;
            if (model.multiFilter)
                model.classMask ^= 1 << family;
            else
                model.classFamily = model.classFamily == family ? AnyFilter : family;
            m_filtersDirty = true;
        });
    c.BindEventCallback("paris_market_clear",
        [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList& args)
        {
            auto& model = m_RmlView.GetModel();
            const int scope = args.empty() ? 0 : args[0].Get<int>(0);
            if (scope == 0 || scope == 1)
            {
                model.category = AnyFilter;
                model.categoryMask = 0;
            }
            if (scope == 0 || scope == 2) model.currency = AnyFilter;
            if (scope == 0 || scope == 3) model.query.clear();
            if (scope == 0 || scope == 4 || scope == 5)
            {
                const bool keepClassMask = scope == 5 && model.multiFilter && model.classMask;
                const bool keepSingleClass = scope == 5 && !model.multiFilter && model.classFamily != AnyFilter;
                const bool keepQuality = scope == 5 && !keepClassMask && !keepSingleClass && model.qualityBits;
                model.sort = model.advanced ? 2 : 0;
                model.level = AnyFilter;
                if (!keepSingleClass) model.classFamily = AnyFilter;
                model.classMask = keepClassMask ? 1 << std::countr_zero(static_cast<unsigned>(model.classMask)) : 0;
                model.rarity = AnyFilter;
                model.minimumExcellent = 0;
                model.qualityBits = keepQuality ? 1 << std::countr_zero(static_cast<unsigned>(model.qualityBits)) : 0;
            }
            for (const char* field : {"query", "currency", "sort", "level", "minimum_excellent", "rarity"})
                m_RmlView.MarkDirty(field);
            m_filtersDirty = true;
        });
}

void CParisMarketWindow::RefreshFilterLabels()
{
    auto& model = m_RmlView.GetModel();
    const int activeCategories = std::popcount(static_cast<unsigned>(model.categoryMask));
    model.categoryLabel = activeCategories > 1 ? std::to_string(activeCategories) + " " + Localized(Label::TypeCount)
        : CategoryName(activeCategories == 1 ? std::countr_zero(static_cast<unsigned>(model.categoryMask)) : model.category);
    model.currencyLabel = model.currency == AnyFilter ? "" : CurrencyName(static_cast<std::uint8_t>(model.currency));
    for (auto& category : model.categories)
        category.picked = model.multiFilter ? (model.categoryMask & (1 << category.value)) != 0 : model.category == category.value;
    for (auto& family : model.classes)
        family.picked = model.multiFilter ? (model.classMask & (1 << family.value)) != 0 : model.classFamily == family.value;
    for (auto& quality : model.qualities)
    {
        quality.available = model.advanced && (Market::Data.filterLimits.qualities & quality.bit) != 0;
        quality.picked = quality.available && (model.qualityBits & quality.bit) != 0;
    }
    model.extraFilters = std::popcount(static_cast<unsigned>(model.qualityBits))
        + (model.level != AnyFilter) + (model.classFamily != AnyFilter) + (model.rarity != AnyFilter)
        + std::popcount(static_cast<unsigned>(model.classMask))
        + (model.minimumExcellent > 0) + (model.sort != (model.advanced ? 2 : 0));
    model.filtersActive = !model.categoryLabel.empty() || model.currency != AnyFilter || !model.query.empty() || model.extraFilters != 0;
    for (const char* field : {"category_label", "currency_label", "primary_filter", "extra_filters", "filters_active",
        "qualities", "categories", "classes"})
        m_RmlView.MarkDirty(field);
}

void CParisMarketWindow::SyncFilterCapabilities()
{
    auto& model = m_RmlView.GetModel();
    const auto& data = Market::Data;
    const bool available = Market::SupportsAdvancedSearch();
    if (model.advanced != available) model.sort = available ? 2 : 0;
    model.advanced = available;
    model.multiFilter = data.multiFilter;
    model.rarityAvailable = data.rarityFilter && data.filterLimits.rarities != 0;
    model.sellersAvailable = data.sellerSearch;
    model.walletAvailable = data.walletSupported;
    model.levelLimit = data.filterLimits.level;
    model.excellentLimit = data.filterLimits.excellent;
    model.minimumExcellent = std::min(model.minimumExcellent, model.excellentLimit);
    if (model.level != AnyFilter && model.level > model.levelLimit) model.level = AnyFilter;
    model.qualityBits &= data.filterLimits.qualities;
    if (model.rarity < 0 || model.rarity >= 4 || !model.rarityAvailable
        || (data.filterLimits.rarities & (1 << model.rarity)) == 0) model.rarity = AnyFilter;
    if (data.multiFilter)
    {
        if (model.category != AnyFilter) model.categoryMask = 1 << model.category;
        if (model.classFamily != AnyFilter) model.classMask = 1 << model.classFamily;
        model.category = model.classFamily = AnyFilter;
    }
    else
    {
        if (model.categoryMask) model.category = std::countr_zero(static_cast<unsigned>(model.categoryMask));
        if (model.classMask) model.classFamily = std::countr_zero(static_cast<unsigned>(model.classMask));
        model.categoryMask = model.classMask = 0;
    }
    if (!available)
    {
        model.level = AnyFilter;
        model.classFamily = AnyFilter;
        model.qualityBits = model.minimumExcellent = 0;
    }
    SyncRarityOptions();
    for (const char* field : {"advanced", "sort", "level", "minimum_excellent", "rarity",
        "rarity_available", "level_limit", "excellent_limit", "sellers_available", "wallet_available"})
        m_RmlView.MarkDirty(field);
    RefreshFilterLabels();
}

void CParisMarketWindow::SyncRarityOptions()
{
    namespace Rarity = GameLogic::Items::Rarity;
    constexpr std::array<std::array<int, 3>, 4> defaultColors{{
        {204, 204, 204}, {130, 170, 255}, {255, 133, 133}, {231, 185, 75}
    }};
    constexpr std::array<int, 3> readableCream{233, 222, 203};
    const int language = Text::LegacyLocaleIndex();
    const auto& tiers = Rarity::Current().Tiers;
    std::vector<SelectOption> choices;
    choices.reserve(tiers.size());
    for (int grade = 0; grade < static_cast<int>(tiers.size()); ++grade)
    {
        if (!(Market::Data.filterLimits.rarities & (1u << grade))) continue;
        const auto& tier = tiers[grade];
        const auto& name = Rarity::Localized(tier.Name, tier.NameTranslations, language);
        const auto* displayName = Text::RarityName(grade, name);
        const auto& configured = tier.Name.empty() ? defaultColors[grade] : tier.Color;
        const auto& rgb = *std::max_element(configured.begin(), configured.end()) < 72 ? readableCream : configured;
        choices.push_back({grade, StringUtils::WideToNarrow(displayName),
            UI::RmlBridge::RgbaToCss(RGBA(rgb[0], rgb[1], rgb[2], 255))});
    }
    auto& current = m_RmlView.GetModel().rarityOptions;
    if (current == choices) return;
    current = std::move(choices);
    m_RmlView.MarkDirty("rarity_options");
}

void CParisMarketWindow::Show(bool show)
{
    if (show) CloseOtherParisWindows(this);
    CObject::Show(show);
    if (!m_RmlView.Document())
        return;
    if (show)
        m_RmlView.Document()->Show(Rml::ModalFlag::Modal, Rml::FocusFlag::Document);
    else
    {
        CancelPurchase();
        m_RmlView.Document()->Hide();
        if (m_tooltipShown) UI::Tooltip::HideLegacyTextList();
        m_tooltipShown = false;
        for (auto& target : m_itemTargets) target->Disable();
    }
}

void CParisMarketWindow::OpenWindow()
{
    if (!m_RmlView.IsBuilt() && !m_RmlView.Ensure())
        return;
    const Rml::String locale = Text::Locales[Text::LocaleIndex()].data();
    if (auto* document = m_RmlView.Document())
    {
        if (document->HasAttribute("lang") && document->GetAttribute<Rml::String>("lang", {}) != locale)
        {
            // Dropdown controls keep copies of their option labels until the document is rebuilt.
            m_RmlView.Reload();
            document = m_RmlView.Document();
            if (!document)
                return;
        }
        document->SetAttribute("lang", locale);
    }
    if (m_itemTargets.empty())
        for (std::size_t index = 0; index <= PageSize; ++index)
            m_itemTargets.push_back(std::make_unique<UI::Items::ItemCameraTarget>(
                [this, index](const Rml::Vector2f& offset, const Rml::Vector2f& size) { DrawItem(index, offset, size); }));
    m_rowsDirty = true;
    m_searchView = Market::SearchView::Listings;
    m_selectedSeller.clear();
    m_purchaseStatus.clear();
    auto& model = m_RmlView.GetModel();
    for (const auto& [key, unused] : MarketLabels)
        m_RmlView.MarkDirty(key);
    for (const auto& [key, unused] : SharedLabels)
        m_RmlView.MarkDirty(key);
    for (auto& category : model.categories)
    {
        category.name = CategoryName(category.value);
        category.caption = CategoryName(category.value, true);
    }
    for (auto& family : model.classes)
        family.name = ClassFilterLabel(family.value);
    model.qualities[0].label = StringUtils::WideToNarrow(I18N::Game::Excellent);
    model.qualities[1].label = Localized(Label::Ancient);
    model.qualities[2].label = Localized(Label::Luck);
    model.qualities[3].label = Localized(Label::Skill);
    model.qualities[4].label = Localized(Label::Sockets);
    model.qualities[5].label = StringUtils::WideToNarrow(I18N::Game::Harmony);
    model.jewels.clear();
    SyncRarityOptions();
    RefreshFilterLabels();
    m_RmlView.MarkDirty("primary_filter");
    model.buying = Market::IsBuyPending();
    m_RmlView.MarkDirty("buying");
    std::error_code artError;
#ifdef _WIN32
    model.referenceArt = std::filesystem::is_regular_file(ReferenceArtPath, artError);
#else
    model.referenceArt = std::filesystem::is_regular_file(MuResolvePath(ReferenceArtPath), artError);
#endif
    m_RmlView.MarkDirty("reference_art");
    Show(true);
    m_layoutRatio = 0.f;
    UpdateLayout();
    Network::Paris::ItemRarity::Refresh();
    Market::RequestCapability();
    if (SocketClient && SocketClient->IsConnected() && SocketClient->ToGameServer())
        SocketClient->ToGameServer()->SendCashShopPointInfoRequest();
}

void CParisMarketWindow::CloseWindow()
{
    Show(false);
}

bool CParisMarketWindow::UpdateMouseEvent()
{
    return !IsVisible();
}

bool CParisMarketWindow::UpdateKeyEvent()
{
    if (IsVisible() && IsPress(VK_ESCAPE))
    {
        if (m_RmlView.GetModel().confirming)
            CancelPurchase();
        else
            CloseWindow();
        return false;
    }
    return !IsVisible();
}

bool CParisMarketWindow::Update()
{
    return true;
}

bool CParisMarketWindow::Render()
{
    if (!IsVisible()) return true;
    UpdateLayout();
    auto& model = m_RmlView.GetModel();
    if (model.buying && !Market::IsBuyPending())
    {
        model.buying = false;
        m_purchaseStatus = Market::Data.status;
        m_RmlView.MarkDirty("buying");
    }
    if (m_filtersDirty)
    {
        m_filtersDirty = false;
        RequestRefresh();
    }
    else
        Market::IsSearchPending();
    SyncModel();
    UpdateWallet();
    UpdateTooltip();
    UpdateItemTargets();
    return true;
}

void CParisMarketWindow::UpdateLayout()
{
    auto* document = m_RmlView.Document();
    auto* panel = document ? document->GetElementById("panel") : nullptr;
    const auto* context = document ? document->GetContext() : nullptr;
    if (!panel || !context) return;
    const auto dimensions = context->GetDimensions();
    const auto ratio = context->GetDensityIndependentPixelRatio();
    if (dimensions.x <= 0 || dimensions.y <= 0 || ratio <= 0.f
        || (m_layoutDimensions == dimensions && m_layoutRatio == ratio)) return;
    constexpr float WidthDp = 611.f, HeightDp = 422.f, MaximumScale = 1.6f;
    constexpr float Coverage = .96f, ContentHeightRatio = 440.f / 480.f;
    const float availableHeight = dimensions.y * ContentHeightRatio;
    const float scale = std::min({MaximumScale, Coverage * dimensions.x / WidthDp, Coverage * availableHeight / HeightDp});
    panel->SetProperty("top", std::to_string((availableHeight - HeightDp * scale) * .5f) + "px");
    panel->SetProperty("transform", "translateX(-50%) scale(" + std::to_string(scale / ratio) + ")");
    m_layoutDimensions = dimensions;
    m_layoutRatio = ratio;
}

void CParisMarketWindow::UpdateItemTargets()
{
    auto* document = m_RmlView.Document();
    if (!document) return;
    static thread_local Rml::ElementList icons;
    icons.clear();
    document->QuerySelectorAll(icons, ".market-row");
    std::erase_if(icons, [](auto* element) { return !element->IsVisible(); });
    for (std::size_t index = 0; index < m_itemTargets.size(); ++index)
    {
        const bool preview = index == PageSize;
        auto* image = preview ? document->GetElementById("market-preview-item") : index < icons.size() ? icons[index]->QuerySelector(".market-item-icon") : nullptr;
        const int row = preview ? m_RmlView.GetModel().selected : static_cast<int>(index);
        m_itemTargets[index]->Sync(image, row >= 0 && row < static_cast<int>(m_previews.size()) && m_previews[row].type >= 0);
    }
}

void CParisMarketWindow::ClearTooltipItems()
{
    if (m_tooltipShown) UI::Tooltip::HideLegacyTextList();
    m_tooltipShown = false;
    if (g_pNewItemMng)
        for (auto* item : m_tooltipItems) if (item) g_pNewItemMng->DeleteItem(item);
    m_tooltipItems.clear();
}

void CParisMarketWindow::UpdateTooltip()
{
    auto* document = m_RmlView.Document();
    int index = -1;
    if (document)
    {
        static thread_local Rml::ElementList rows;
        rows.clear();
        document->QuerySelectorAll(rows, ".market-row");
        if (!m_RmlView.GetModel().confirming)
            for (auto* row : rows)
                if (UI::RmlBridge::IsPointerOver(row)) index = row->GetAttribute<int>("data-index", -1);
        if (UI::RmlBridge::IsPointerWithin(document->GetElementById("market-preview-item")))
            index = m_RmlView.GetModel().selected;
    }
    if (index >= 0 && index < static_cast<int>(m_tooltipItems.size()) && m_tooltipItems[index])
    {
        RenderItemInfoAtPx(g_fWindowMouseX, g_fWindowMouseY, m_tooltipItems[index], false);
        m_tooltipShown = true;
    }
    else if (m_tooltipShown)
    {
        UI::Tooltip::HideLegacyTextList();
        m_tooltipShown = false;
    }
}

void CParisMarketWindow::DrawItem(std::size_t index, const Rml::Vector2f& offset, const Rml::Vector2f& size)
{
    const int row = index == PageSize ? m_RmlView.GetModel().selected : static_cast<int>(index);
    if (row < 0 || row >= static_cast<int>(m_previews.size())) return;
    const auto& item = m_previews[row];
    const Render::Items::Preview::ScopedFit fit(offset.x, offset.y, size.x, size.y);
    if (item.type >= 0) RenderItem3D(offset.x, offset.y, size.x, size.y, item.type, item.level, item.excellent, item.ancient, false);
}

void CParisMarketWindow::SyncModel()
{
    if (!m_RmlView.Document())
        return;
    const auto& data = Network::Paris::Market::Data;
    auto& model = m_RmlView.GetModel();
    const auto& statusText = m_purchaseStatus.empty() ? data.status : m_purchaseStatus;
    const Rml::String status = statusText.empty() ? Localized(Label::MarketIdle) : StringUtils::WideToNarrow(statusText.c_str());
    if (model.status != status)
    {
        model.status = status;
        m_RmlView.MarkDirty("status");
        m_RmlView.MarkDirty("search_pending");
        m_RmlView.MarkDirty("search_failed");
    }
    if (!m_rowsDirty) return;
    m_rowsDirty = false;
    UpdateCatalog();
}

void CParisMarketWindow::UpdateCatalog()
{
    const auto& data = Network::Paris::Market::Data;
    auto& model = m_RmlView.GetModel();
    CancelPurchase();
    std::vector<Row> rows;
    m_previews.clear();
    ClearTooltipItems();
    const bool current = data.view == m_searchView;
    const int count = current ? static_cast<int>(data.listings.size()) : 0;
    rows.reserve(count);
    for (int i = 0; i < count; ++i)
    {
        const auto& listing = data.listings[i];
        const std::wstring seller = listing.seller.empty() ? Text::Get(Label::Seller) : listing.seller;
        ItemPreview preview;
        Rml::String name = StringUtils::WideToNarrow(I18N::Game::Item);
        if (!listing.itemData.empty())
        {
            const auto item = ParseItemData(listing.itemData);
            const int type = item.Group * MAX_ITEM_INDEX + item.Number;
            if (type >= 0 && type < MAX_ITEM)
            {
                preview = {type, item.Level, item.ExcellentFlags, item.AncientDiscriminator};
                name = StringUtils::WideToNarrow(ItemAttribute[type].Name);
            }
        }
        m_previews.push_back(preview);
        m_tooltipItems.push_back(g_pNewItemMng && !listing.itemData.empty() ? g_pNewItemMng->CreateItem(listing.itemData) : nullptr);
        const auto* item = m_tooltipItems.back();
        // Wing options and Fenrir variants share the excellent bits on the wire.
        const bool excellent = item && item->ExcellentFlags != 0 && !GameLogic::Items::IsWingItem(item)
            && item->Type != ITEM_HORN_OF_FENRIR;
        rows.push_back({StringUtils::WideToNarrow(seller.c_str()), name,
            preview.level > 0 ? "+" + std::to_string(preview.level) : "",
            FormatAmount(listing.amount), CurrencyName(listing.currency), CurrencyIcon(listing.currency), i,
            item && item->HasLuck, item && item->HasSkill, excellent, preview.ancient != 0,
            item && item->SocketCount > 0, item && item->Jewel_Of_Harmony_Option != 0});
    }
    if (model.listings != rows)
    {
        model.listings = std::move(rows);
        m_RmlView.MarkDirty("listings");
    }
    UpdateSellers();
    model.offerCount = current ? data.total : 0;
    m_RmlView.MarkDirty("offer_count");
    m_RmlView.MarkDirty("mkt_item_count");
    m_RmlView.MarkDirty("mkt_seller_count");
    const bool empty = model.sellerView ? model.sellers.empty() : model.listings.empty();
    if (model.empty != empty)
    {
        model.empty = empty;
        m_RmlView.MarkDirty("empty");
    }
    const int pageSize = model.sellerView ? Market::SellerPageSize : PageSize;
    const int pageCount = std::max(1, (model.offerCount + pageSize - 1) / pageSize);
    const int page = current ? static_cast<int>(data.page) + 1 : 1;
    if (model.page != page)
    {
        model.page = page;
        m_RmlView.MarkDirty("page");
    }
    if (model.pageCount != pageCount)
    {
        model.pageCount = pageCount;
        m_RmlView.MarkDirty("page_count");
    }
    model.previous = page > 1;
    model.next = page < pageCount;
    m_RmlView.MarkDirty("previous");
    m_RmlView.MarkDirty("next");
}

void CParisMarketWindow::UpdateSellers()
{
    const auto& data = Market::Data;
    auto& model = m_RmlView.GetModel();
    model.sellerView = m_searchView == Market::SearchView::Sellers;
    model.sellerItems = m_searchView == Market::SearchView::SellerItems;
    model.sellerName = StringUtils::WideToNarrow(m_selectedSeller.c_str());
    model.sellers.clear();
    if (model.sellerView && data.view == m_searchView)
    {
        for (int index = 0; index < static_cast<int>(data.sellers.size()); ++index)
        {
            const auto& seller = data.sellers[index];
            const auto type = SellerCharacterClass(seller.characterClass);
            const bool known = type != CLASS_UNDEFINED;
            const auto family = known ? static_cast<std::size_t>(gCharacterManager.GetBaseClass(type)) : std::size(ClassNames);
            model.sellers.push_back({index, StringUtils::WideToNarrow(seller.name.c_str()),
                known ? StringUtils::WideToNarrow(gCharacterManager.GetCharacterClassText(type)) : "",
                "image(market-seller-" + std::to_string(std::min(family, std::size(ClassNames))) + " contain)"});
        }
    }
    for (const char* field : {"seller_view", "seller_items", "seller_name", "sellers"}) m_RmlView.MarkDirty(field);
}

void CParisMarketWindow::SwitchView(Market::SearchView view)
{
    if (m_filtersDirty || Market::IsSearchPending() || m_searchView == view
        || (view != Market::SearchView::Listings && !Market::Data.sellerSearch)) return;
    const bool returning = m_searchView == Market::SearchView::SellerItems && view == Market::SearchView::Sellers;
    if (returning)
    {
        m_RmlView.GetModel().query = m_sellerQuery;
        m_RmlView.MarkDirty("query");
    }
    m_searchView = view;
    if (view != Market::SearchView::SellerItems) m_selectedSeller.clear();
    CancelPurchase();
    m_purchaseStatus.clear();
    m_rowsDirty = true;
    RefreshFilterLabels();
    RequestPage(returning ? m_sellerPage : 0);
}

void CParisMarketWindow::OpenSeller(int index)
{
    const auto& data = Market::Data;
    if (m_rowsDirty || m_filtersDirty || Market::IsSearchPending() || Market::HasSearchFailed()
        || m_searchView != Market::SearchView::Sellers || data.view != m_searchView
        || index < 0 || index >= static_cast<int>(data.sellers.size())) return;
    auto& query = m_RmlView.GetModel().query;
    m_selectedSeller = data.sellers[index].name;
    m_sellerQuery = query;
    m_sellerPage = data.page;
    query.clear();
    m_RmlView.MarkDirty("query");
    SwitchView(Market::SearchView::SellerItems);
}

void CParisMarketWindow::RequestRefresh()
{
    m_purchaseStatus.clear();
    RefreshFilterLabels();
    if (Market::IsSearchPending())
    {
        m_filtersDirty = true;
        return;
    }
    if (Network::Paris::Market::Data.supported)
        RequestPage(0);
    else
        Network::Paris::Market::RequestCapability();
}

void CParisMarketWindow::RequestPage(int page)
{
    auto& model = m_RmlView.GetModel();
    if (page < 0 || page > 65535 || Market::IsSearchPending()) return;
    if (model.advanced && model.currency == AnyFilter && model.sort != 2)
    {
        model.sort = 2;
        m_RmlView.MarkDirty("sort");
    }
    const auto level = static_cast<std::uint8_t>(model.level);
    const Market::SearchFilters filters{
        static_cast<std::uint8_t>(model.qualityBits), level, Market::AnyLevel,
        static_cast<std::uint8_t>(model.minimumExcellent), static_cast<std::uint8_t>(model.classFamily),
        static_cast<std::uint8_t>(model.classMask), static_cast<std::uint16_t>(model.categoryMask),
        static_cast<std::uint8_t>(model.rarity)};
    if (!Market::RequestSellerSearch(m_searchView, m_selectedSeller, static_cast<std::uint16_t>(page),
        static_cast<std::uint8_t>(model.category), static_cast<std::uint8_t>(model.currency),
        StringUtils::NarrowToWide(model.query), static_cast<std::uint8_t>(model.sort), filters))
        Market::Data.status = Text::Get(Label::SearchSendFailed);
    m_RmlView.MarkDirty("search_pending");
    m_RmlView.MarkDirty("search_failed");
}

void CParisMarketWindow::StartPurchase(int index)
{
    auto& model = m_RmlView.GetModel();
    const auto& listings = Network::Paris::Market::Data.listings;
    if (model.buying || model.confirming || m_rowsDirty || m_filtersDirty || Market::IsSearchPending()
        || Market::HasSearchFailed() || Market::Data.view != m_searchView
        || m_searchView == Market::SearchView::Sellers || index < 0
        || index >= static_cast<int>(listings.size()) || index >= static_cast<int>(model.listings.size()))
        return;
    const auto& listing = listings[static_cast<std::size_t>(index)];
    if (listing.amount <= 0) return;
    const auto& row = model.listings[index];
    m_pendingListing = listing;
    model.selected = index;
    model.selectedName = row.level.empty() ? row.name : row.name + " " + row.level;
    model.selectedSeller = row.seller;
    model.selectedPrice = row.price + " " + row.currency;
    model.selectedCurrencyIcon = row.currencyIcon;
    model.confirming = true;
    CollectItemDetails(index < static_cast<int>(m_tooltipItems.size()) ? m_tooltipItems[index] : nullptr);
    if (auto* document = m_RmlView.Document())
        if (auto* options = document->QuerySelector(".market-options"))
            options->SetScrollTop(0);
    UpdateWallet();
    for (const char* field : {"confirming", "selected_name", "selected_seller", "selected_price", "selected_currency_icon", "details"})
        m_RmlView.MarkDirty(field);
}

void CParisMarketWindow::CancelPurchase()
{
    m_pendingListing.reset();
    auto& model = m_RmlView.GetModel();
    model.selected = -1;
    if (!model.confirming) return;
    model.confirming = false;
    m_RmlView.MarkDirty("confirming");
}

void CParisMarketWindow::ConfirmPurchase()
{
    auto& model = m_RmlView.GetModel();
    if (!m_pendingListing || model.buying || m_rowsDirty) return;
    const auto listing = std::move(*m_pendingListing);
    CancelPurchase();
    m_purchaseStatus.clear();
    model.buying = Network::Paris::Market::RequestBuy(listing);
    if (!model.buying) Market::Data.status = Text::Get(Label::BuySendFailed);
    m_RmlView.MarkDirty("buying");
}

void CParisMarketWindow::UpdateWallet()
{
    auto& model = m_RmlView.GetModel();
    auto balances = Market::Data.wallet;
    if (CharacterMachine) balances[0] = CharacterMachine->Gold;
    if (!balances[1] && g_InGameShopSystem)
    {
        const double coins = g_InGameShopSystem->GetCashCreditCard();
        if (coins >= 0. && coins < static_cast<double>((std::numeric_limits<std::int64_t>::max)()))
            balances[1] = static_cast<std::int64_t>(coins);
    }
    if (balances != m_lastWallet || model.parisCoins.empty() || model.zen.empty()
        || (model.walletAvailable && model.jewels.empty()))
    {
        const auto format = [](const std::optional<std::int64_t>& amount)
        {
            return amount ? FormatAmount(*amount) : Rml::String("—");
        };
        model.zen = format(balances[0]);
        model.parisCoins = format(balances[1]);
        model.jewels.clear();
        if (model.walletAvailable)
            for (std::size_t index = 2; index < Market::WalletCurrencies.size(); ++index)
            {
                const auto currency = Market::WalletCurrencies[index];
                model.jewels.push_back({CurrencyName(currency, true), format(balances[index]), CurrencyIcon(currency)});
            }
        m_lastWallet = balances;
        for (const char* field : {"zen", "paris_coins", "jewels"}) m_RmlView.MarkDirty(field);
    }
    if (!m_pendingListing) return;
    const auto currency = m_pendingListing->currency;
    const auto match = std::find(Market::WalletCurrencies.begin(), Market::WalletCurrencies.end(), currency);
    const auto amount = match == Market::WalletCurrencies.end() ? std::nullopt : balances[match - Market::WalletCurrencies.begin()];
    if (m_lastPurchaseCurrency == currency && m_lastPurchaseBalance == amount && !model.selectedBalance.empty()) return;
    m_lastPurchaseCurrency = currency;
    m_lastPurchaseBalance = amount;
    model.selectedBalance = amount ? FormatAmount(*amount) + " " + CurrencyName(currency)
        : Localized(currency >= 2 ? Label::JewelBalanceUnknown : Label::BalanceUnknown);
    m_RmlView.MarkDirty("selected_balance");
}

void CParisMarketWindow::CollectItemDetails(const tagITEM* item)
{
    using UI::RmlBridge::Tooltip::Line;
    using UI::RmlBridge::Tooltip::LineColor;
    auto& details = m_RmlView.GetModel().details;
    details.clear();
    if (!item) return;

    auto lines = UI::Tooltip::CollectMarketItemText(*item);
    while (!lines.empty() && lines.back().kind != Line::Kind::Text) lines.pop_back();
    details.reserve(lines.size());
    for (auto& line : lines)
    {
        if (line.kind != Line::Kind::Text)
        {
            if (!details.empty()) details.emplace_back();
            continue;
        }

        const char* color = "#ffffff";
        const char* background = "";
        switch (line.color)
        {
        case LineColor::White: break;
        case LineColor::Blue: color = "#80b3ff"; break;
        case LineColor::Gray: color = "#666666"; break;
        case LineColor::Red: color = "#ff331a"; break;
        case LineColor::Yellow: color = "#ffcc1a"; break;
        case LineColor::Green: color = "#1aff80"; break;
        case LineColor::Purple: color = "#ff1aff"; break;
        case LineColor::RedPurple: color = "#cc80cc"; break;
        case LineColor::Violet: color = "#b366ff"; break;
        case LineColor::Orange: color = "#e66b0a"; break;
        case LineColor::DarkRedHighlight: background = "#a00000"; break;
        case LineColor::DarkBlueHighlight: background = "#0000a0"; break;
        case LineColor::DarkYellowHighlight: background = "#a06600"; break;
        case LineColor::GreenBlueHighlight: color = "#00ff00"; background = "#3c3cc8"; break;
        }
        details.push_back({std::move(line.text),
            line.customColor.empty() ? color : std::move(line.customColor),
            line.customBackground.empty() ? background : std::move(line.customBackground),
            line.bold});
    }
}

bool CParisMarketWindow::ReceivePacket(const std::uint8_t* packet, int size)
{
    if (!Market::Receive(packet, size)) return false;
    const auto subcode = packet[packet[0] == 0xC2 || packet[0] == 0xC4 ? 4 : 3];
    switch (subcode)
    {
    case 0xE2:
        SyncFilterCapabilities();
        m_rowsDirty = true;
        m_filtersDirty = Market::Data.supported && IsVisible();
        if (m_filtersDirty) Market::RequestWallet();
        break;
    case 0xE5:
    case 0xED:
    case 0xEF:
        m_rowsDirty = true;
        break;
    case 0xE7:
        m_purchaseStatus = Market::Data.status;
        m_RmlView.GetModel().buying = false;
        m_RmlView.MarkDirty("buying");
        Market::RequestWallet();
        if (IsVisible()) RequestPage(Market::Data.page);
        break;
    default:
        break;
    }
    return true;
}
} // namespace mu::ui::window
