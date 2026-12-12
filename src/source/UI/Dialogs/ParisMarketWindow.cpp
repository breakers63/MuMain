#include "stdafx.h"
#include "ParisWindowGroup.h"
#include "Render/Items/ItemPreviewFit.h"
#include "UI/Dialogs/ParisMarketWindow.h"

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
#include "UI/RmlBridge/RmlPointer.h"
#include "UI/Tooltip/LegacyTextListTooltip.h"

#include <RmlUi/Core/DataModelHandle.h>
#include <RmlUi/Core/Event.h>
#include <RmlUi/Core/Input.h>

#include <algorithm>
#include <bit>
#include <filesystem>
#include <limits>
#include <string>

namespace mu::ui::window
{
namespace
{
constexpr DWORD InterfaceId = 0x504D4B54u;
constexpr int PageSize = Network::Paris::Market::CatalogPageSize;
constexpr int AnyFilter = 255;
constexpr char ReferenceArtPath[] = "Data/Interface/MarketParis_VulkanAtlas.OZT";

Rml::String CategoryName(int category)
{
    constexpr const char* names[]{"Espadas", "Hachas", "Mazas", "Lanzas", "Arcos", "Bastones", "Escudos", "Cascos",
        "Armaduras", "Pantalones", "Guantes", "Botas", "Alas", "Accesorios", "Joyas", "Pergaminos"};
    return category >= 0 && category < static_cast<int>(std::size(names)) ? names[category] : "";
}

Rml::String FormatAmount(std::int64_t amount)
{
    Rml::String text = std::to_string(amount);
    constexpr int GroupDigits = 3;
    for (int position = static_cast<int>(text.size()) - GroupDigits; position > 0; position -= GroupDigits)
        text.insert(position, ",");
    return text;
}

Rml::String CurrencyName(std::uint8_t currency)
{
    switch (currency)
    {
    case 0: return "Zen";
    case 1: return "Paris Coins";
    case 2: return "Jewel of Bless";
    case 3: return "Jewel of Soul";
    case 4: return "Jewel of Life";
    case 5: return "Jewel of Creation";
    case 9: return "Jewel of Chaos";
    default: return "Moneda";
    }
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
    row.RegisterMember("index", &Row::index);
    row.RegisterMember("luck", &Row::luck);
    row.RegisterMember("skill", &Row::skill);
    row.RegisterMember("excellent", &Row::excellent);
    row.RegisterMember("ancient", &Row::ancient);
    c.RegisterArray<std::vector<Row>>();
    auto detail = c.RegisterStruct<Detail>();
    detail.RegisterMember("label", &Detail::label);
    detail.RegisterMember("value", &Detail::value);
    detail.RegisterMember("highlight", &Detail::highlight);
    c.RegisterArray<std::vector<Detail>>();
    auto quality = c.RegisterStruct<QualityControl>();
    quality.RegisterMember("bit", &QualityControl::bit);
    quality.RegisterMember("label", &QualityControl::label);
    quality.RegisterMember("dot_class", &QualityControl::dotClass);
    quality.RegisterMember("picked", &QualityControl::picked);
    c.RegisterArray<std::vector<QualityControl>>();
    c.Bind("status", &model.status);
    c.Bind("query", &model.query);
    c.Bind("category", &model.category);
    c.Bind("currency", &model.currency);
    c.Bind("sort", &model.sort);
    c.Bind("level", &model.level);
    c.Bind("minimum_excellent", &model.minimumExcellent);
    c.Bind("class_family", &model.classFamily);
    c.Bind("qualities", &model.qualities);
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
    c.Bind("paris_coins", &model.parisCoins);
    c.Bind("zen", &model.zen);
    c.Bind("confirming", &model.confirming);
    c.Bind("buying", &model.buying);
    c.Bind("details", &model.details);
    c.Bind("listings", &model.listings);
    c.Bind("empty", &model.empty);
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
            const int pageCount = std::max(1, (data.total + PageSize - 1) / PageSize);
            if (data.page + 1 < pageCount)
                RequestPage(data.page + 1);
        });
    c.BindEventCallback("paris_market_open_purchase",
        [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList& args)
        { if (!args.empty()) StartPurchase(args[0].Get<int>(-1)); });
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
            auto& chosen = m_RmlView.GetModel().category;
            chosen = chosen == category ? AnyFilter : category;
            m_RmlView.MarkDirty("category");
            m_filtersDirty = true;
        });
    c.BindEventCallback("paris_market_quality",
        [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList& args)
        {
            auto& model = m_RmlView.GetModel();
            if (!model.advanced || args.empty()) return;
            const int bit = args[0].Get<int>(0);
            if (bit == 0 || bit > 32 || bit < 0 || !std::has_single_bit(static_cast<unsigned>(bit))) return;
            model.qualityBits ^= bit;
            m_filtersDirty = true;
        });
    c.BindEventCallback("paris_market_class",
        [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList& args)
        {
            auto& model = m_RmlView.GetModel();
            const int family = args.empty() ? AnyFilter : args[0].Get<int>(AnyFilter);
            if (!model.advanced || family < 0 || family > 6) return;
            model.classFamily = model.classFamily == family ? AnyFilter : family;
            m_RmlView.MarkDirty("class_family");
            m_filtersDirty = true;
        });
    c.BindEventCallback("paris_market_clear",
        [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList& args)
        {
            auto& model = m_RmlView.GetModel();
            const int scope = args.empty() ? 0 : args[0].Get<int>(0);
            if (scope == 0 || scope == 1) model.category = AnyFilter;
            if (scope == 0 || scope == 2) model.currency = AnyFilter;
            if (scope == 0 || scope == 3) model.query.clear();
            if (scope == 0 || scope == 4)
            {
                model.sort = model.advanced ? 2 : 0;
                model.level = AnyFilter;
                model.classFamily = AnyFilter;
                model.minimumExcellent = model.qualityBits = 0;
            }
            for (const char* field : {"query", "category", "currency", "sort", "level", "minimum_excellent", "class_family"})
                m_RmlView.MarkDirty(field);
            m_filtersDirty = true;
        });
}

void CParisMarketWindow::RefreshFilterLabels()
{
    auto& model = m_RmlView.GetModel();
    model.categoryLabel = CategoryName(model.category);
    model.currencyLabel = model.currency == AnyFilter ? "" : CurrencyName(static_cast<std::uint8_t>(model.currency));
    for (auto& quality : model.qualities) quality.picked = (model.qualityBits & quality.bit) != 0;
    model.extraFilters = std::popcount(static_cast<unsigned>(model.qualityBits))
        + (model.level != AnyFilter) + (model.classFamily != AnyFilter)
        + (model.minimumExcellent > 0) + (model.sort != (model.advanced ? 2 : 0));
    model.filtersActive = model.category != AnyFilter || model.currency != AnyFilter || !model.query.empty() || model.extraFilters != 0;
    for (const char* field : {"category_label", "currency_label", "extra_filters", "filters_active", "qualities"})
        m_RmlView.MarkDirty(field);
}

void CParisMarketWindow::SyncFilterCapabilities()
{
    auto& model = m_RmlView.GetModel();
    const bool available = Network::Paris::Market::SupportsAdvancedSearch();
    if (model.advanced == available) return;
    model.advanced = available;
    model.sort = available ? 2 : 0;
    if (!available)
    {
        model.level = AnyFilter;
        model.classFamily = AnyFilter;
        model.qualityBits = model.minimumExcellent = 0;
    }
    for (const char* field : {"advanced", "sort", "level", "minimum_excellent", "class_family"})
        m_RmlView.MarkDirty(field);
    RefreshFilterLabels();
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
    if (m_itemTargets.empty())
        for (std::size_t index = 0; index <= PageSize; ++index)
            m_itemTargets.push_back(std::make_unique<UI::Items::ItemCameraTarget>(
                [this, index](const Rml::Vector2f& offset, const Rml::Vector2f& size) { DrawItem(index, offset, size); }));
    m_rowsDirty = true;
    m_purchaseStatus.clear();
    auto& model = m_RmlView.GetModel();
    model.buying = false;
    m_RmlView.MarkDirty("buying");
    std::error_code artError;
#ifdef _WIN32
    model.referenceArt = std::filesystem::is_regular_file(ReferenceArtPath, artError);
#else
    model.referenceArt = std::filesystem::is_regular_file(MuResolvePath(ReferenceArtPath), artError);
#endif
    m_RmlView.MarkDirty("reference_art");
    Show(true);
    Network::Paris::Market::RequestCapability();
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
    SyncFilterCapabilities();
    if (m_filtersDirty)
    {
        m_filtersDirty = false;
        RequestRefresh();
    }
    SyncModel();
    UpdateWallet();
    UpdateTooltip();
    UpdateItemTargets();
    return true;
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
    const Rml::String status = StringUtils::WideToNarrow((m_purchaseStatus.empty() ? data.status : m_purchaseStatus).c_str());
    if (model.status != status)
    {
        model.status = status;
        m_RmlView.MarkDirty("status");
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
    rows.reserve(data.listings.size());
    for (int i = 0; i < static_cast<int>(data.listings.size()); ++i)
    {
        const auto& listing = data.listings[i];
        const std::wstring seller = listing.seller.empty() ? L"Vendedor" : listing.seller;
        ItemPreview preview;
        Rml::String name = "Articulo";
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
        rows.push_back({StringUtils::WideToNarrow(seller.c_str()), name,
            preview.level > 0 ? "+" + std::to_string(preview.level) : "",
            FormatAmount(listing.amount), CurrencyName(listing.currency), i,
            item && item->HasLuck, item && item->HasSkill, preview.excellent != 0, preview.ancient != 0});
    }
    if (model.listings != rows)
    {
        model.listings = std::move(rows);
        m_RmlView.MarkDirty("listings");
    }
    model.offerCount = data.total;
    m_RmlView.MarkDirty("offer_count");
    const bool empty = model.listings.empty();
    if (model.empty != empty)
    {
        model.empty = empty;
        m_RmlView.MarkDirty("empty");
    }
    const int pageCount = std::max(1, (data.total + PageSize - 1) / PageSize);
    const int page = static_cast<int>(data.page) + 1;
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

void CParisMarketWindow::RequestRefresh()
{
    m_purchaseStatus.clear();
    RefreshFilterLabels();
    if (Network::Paris::Market::Data.supported)
        RequestPage(0);
    else
        Network::Paris::Market::RequestCapability();
}

void CParisMarketWindow::RequestPage(int page)
{
    const auto& model = m_RmlView.GetModel();
    if (page < 0 || page > 65535) return;
    const auto level = static_cast<std::uint8_t>(model.level);
    const Network::Paris::Market::SearchFilters filters{
        static_cast<std::uint8_t>(model.qualityBits), level, Network::Paris::Market::AnyLevel,
        static_cast<std::uint8_t>(model.minimumExcellent), static_cast<std::uint8_t>(model.classFamily)};
    Network::Paris::Market::RequestSearch(static_cast<std::uint16_t>(page),
        static_cast<std::uint8_t>(model.category), static_cast<std::uint8_t>(model.currency),
        StringUtils::NarrowToWide(model.query), static_cast<std::uint8_t>(model.sort), filters);
}

void CParisMarketWindow::StartPurchase(int index)
{
    auto& model = m_RmlView.GetModel();
    const auto& listings = Network::Paris::Market::Data.listings;
    if (model.buying || model.confirming || m_rowsDirty || index < 0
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
    model.confirming = true;
    CollectItemDetails(index < static_cast<int>(m_tooltipItems.size()) ? m_tooltipItems[index] : nullptr);
    UpdateWallet();
    for (const char* field : {"confirming", "selected_name", "selected_seller", "selected_price", "details"})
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
    if (!model.buying) Network::Paris::Market::Data.status = L"No se pudo enviar la compra";
    m_RmlView.MarkDirty("buying");
}

void CParisMarketWindow::UpdateWallet()
{
    auto& model = m_RmlView.GetModel();
    const auto coinBalance = static_cast<std::int64_t>(g_InGameShopSystem->GetCashCreditCard());
    const auto zenBalance = CharacterMachine ? static_cast<std::int64_t>(CharacterMachine->Gold) : -1;
    if (m_lastCoins != coinBalance)
    {
        m_lastCoins = coinBalance;
        model.parisCoins = FormatAmount(coinBalance) + " Paris Coins";
        m_RmlView.MarkDirty("paris_coins");
    }
    if (m_lastZen != zenBalance)
    {
        m_lastZen = zenBalance;
        model.zen = zenBalance >= 0 ? FormatAmount(zenBalance) + " Zen" : "Zen no disponible";
        m_RmlView.MarkDirty("zen");
    }
    if (!m_pendingListing) return;
    const auto currency = m_pendingListing->currency;
    if (m_lastPurchaseCurrency == currency && m_lastPurchaseZen == zenBalance && m_lastPurchaseCoins == coinBalance)
        return;
    m_lastPurchaseCurrency = currency;
    m_lastPurchaseZen = zenBalance;
    m_lastPurchaseCoins = coinBalance;
    const Rml::String balance = currency == 1 ? model.parisCoins
        : currency == 0 && zenBalance >= 0 ? FormatAmount(zenBalance) + " Zen" : "Se verifica al confirmar";
    if (balance != model.selectedBalance)
    {
        model.selectedBalance = balance;
        m_RmlView.MarkDirty("selected_balance");
    }
}

void CParisMarketWindow::CollectItemDetails(const tagITEM* item)
{
    auto& details = m_RmlView.GetModel().details;
    details.clear();
    if (!item) return;
    const auto number = [&details](const char* label, unsigned value)
    {
        if (value != 0) details.push_back({label, std::to_string(value)});
    };
    if (item->DamageMax > 0)
        details.push_back({"Dano", std::to_string(item->DamageMin) + " - " + std::to_string(item->DamageMax)});
    number("Defensa", item->Defense);
    number("Velocidad de ataque", item->WeaponSpeed);
    number("Durabilidad", item->Durability);
    number("Nivel requerido", item->RequireLevel);
    number("Fuerza requerida", item->RequireStrength);
    number("Agilidad requerida", item->RequireDexterity);
    number("Energia requerida", item->RequireEnergy);
    number("Vitalidad requerida", item->RequireVitality);
    number("Comando requerido", item->RequireCharisma);
    if (item->HasLuck) details.push_back({"Suerte", "", true});
    if (item->HasSkill) details.push_back({"Habilidad", "", true});
    if (item->ExcellentFlags) details.push_back({"Opciones excelentes", "", true});
    if (item->AncientDiscriminator) details.push_back({"Ancient", "", true});
    if (item->Jewel_Of_Harmony_Option) details.push_back({"Harmony", "", true});
    if (item->SocketCount != 0) number("Sockets", item->SocketCount);
}

bool CParisMarketWindow::ReceivePacket(const std::uint8_t* packet, int size)
{
    const bool received = Network::Paris::Market::Receive(packet, size);
    if (received)
    {
        const auto subcode = packet[packet[0] == 0xC2 || packet[0] == 0xC4 ? 4 : 3];
        if (subcode == 0xE2 || subcode == 0xE5) m_rowsDirty = true;
        if (subcode == 0xE2 && Network::Paris::Market::Data.supported) m_filtersDirty = true;
        if (subcode == 0xE7 || subcode == 0xEB)
        {
            auto& model = m_RmlView.GetModel();
            if (model.buying)
                m_purchaseStatus = Network::Paris::Market::Data.status;
            model.buying = false;
            m_RmlView.MarkDirty("buying");
            if (subcode == 0xE7 && IsVisible())
                RequestPage(Network::Paris::Market::Data.page);
        }
    }
    return received;
}
} // namespace mu::ui::window
