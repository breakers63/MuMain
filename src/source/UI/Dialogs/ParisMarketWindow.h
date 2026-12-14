#pragma once

#include "Network/Paris/MarketProtocol.h"
#include "UI/Core/WindowObject.h"
#include "UI/RmlBridge/RmlThemedView.h"

#include "UI/Inventory/ItemCameraTarget.h"
#include <memory>
#include <cstdint>
#include <optional>
#include <vector>

struct tagITEM;

namespace mu::ui::window
{
class CManager;

class CParisMarketWindow final : public CObject
{
public:
    ~CParisMarketWindow() override;
    bool Create(CManager* manager);
    void Release();
    void OpenWindow();
    void CloseWindow();
    void Show(bool show) override;
    bool UpdateMouseEvent() override;
    bool UpdateKeyEvent() override;
    bool Update() override;
    bool Render() override;
    float GetLayerDepth() override { return 62.5f; }
    float GetKeyEventOrder() override { return 101.f; }

private:
    struct Row
    {
        Rml::String seller;
        Rml::String name;
        Rml::String level;
        Rml::String price;
        Rml::String currency;
        Rml::String currencyIcon;
        int index = 0;
        bool luck = false;
        bool skill = false;
        bool excellent = false;
        bool ancient = false;
        bool sockets = false;
        bool harmony = false;
        bool operator==(const Row&) const = default;
    };
    struct Detail
    {
        Rml::String label;
        Rml::String color;
        Rml::String background;
        bool highlight = false;
    };
    struct QualityControl
    {
        int bit = 0;
        Rml::String label;
        Rml::String dotClass;
        bool picked = false;
        bool available = true;
    };
    struct IconControl
    {
        int value;
        Rml::String classes, name, caption;
        bool picked = false;
    };
    struct SelectOption
    {
        int value;
        Rml::String name;
        Rml::String color;
        bool operator==(const SelectOption&) const = default;
    };
    struct SellerRow
    {
        int index;
        Rml::String name, characterClass, portrait;
    };
    struct WalletRow
    {
        Rml::String currency, balance, icon;
        bool operator==(const WalletRow&) const = default;
    };
    struct Model
    {
        Rml::String status, query, selectedName, selectedSeller, selectedPrice, selectedBalance, selectedCurrencyIcon;
        Rml::String parisCoins, zen, categoryLabel, currencyLabel;
        Rml::String sellerName;
        int category = 255, currency = 255, sort = 0, selected = -1;
        int level = 255, minimumExcellent = 0, qualityBits = 0, extraFilters = 0, classFamily = 255;
        int categoryMask = 0, classMask = 0, rarity = 255, levelLimit = 15, excellentLimit = 6;
        bool advanced = false;
        bool multiFilter = false, rarityAvailable = false, sellersAvailable = false;
        bool sellerView = false, sellerItems = false, walletAvailable = false;
        bool referenceArt = false;
        bool filtersActive = false;
        bool confirming = false;
        bool buying = false;
        bool previous = false;
        bool next = false;
        std::vector<Row> listings;
        std::vector<Detail> details;
        std::vector<IconControl> categories, classes;
        std::vector<SelectOption> rarityOptions;
        std::vector<SellerRow> sellers;
        std::vector<WalletRow> jewels;
        std::vector<QualityControl> qualities{
            {1, {}, "market-dot market-dot-excellent"},
            {2, {}, "market-dot market-dot-ancient"},
            {4, {}, "market-dot market-dot-luck"},
            {8, {}, "market-dot market-dot-skill"},
            {16, {}, "market-dot market-dot-sockets"},
            {32, {}, "market-dot market-dot-harmony"},
        };
        bool empty = true;
        int offerCount = 0;
        int page = 0;
        int pageCount = 1;
    };

    void BindModel(Rml::DataModelConstructor& constructor, Model& model);
    void SyncModel();
    void BindActions(Rml::DataModelConstructor& constructor);
    void BindFilterActions(Rml::DataModelConstructor& constructor);
    void RefreshFilterLabels();
    void SyncFilterCapabilities();
    void SyncRarityOptions();
    void UpdateLayout();
    void SwitchView(Network::Paris::Market::SearchView view);
    void OpenSeller(int index);
    void UpdateSellers();
    void StartPurchase(int index);
    void CancelPurchase();
    void ConfirmPurchase();
    void UpdateWallet();
    void UpdateItemTargets();
    void UpdateCatalog();
    void CollectItemDetails(const tagITEM* item);
    void RequestPage(int page);
    void DrawItem(std::size_t index, const Rml::Vector2f& offset, const Rml::Vector2f& size);
    void RequestRefresh();
    bool ReceivePacket(const std::uint8_t* packet, int size);

    struct ItemPreview { int type = -1, level = 0, excellent = 0, ancient = 0; };
    std::vector<ItemPreview> m_previews;
    std::vector<std::unique_ptr<UI::Items::ItemCameraTarget>> m_itemTargets;
    std::vector<tagITEM*> m_tooltipItems;
    std::optional<Network::Paris::Market::Listing> m_pendingListing;
    std::wstring m_purchaseStatus;
    std::wstring m_selectedSeller;
    Rml::String m_sellerQuery;
    int m_sellerPage = 0;
    Network::Paris::Market::SearchView m_searchView = Network::Paris::Market::SearchView::Listings;
    Rml::Vector2i m_layoutDimensions{};
    float m_layoutRatio = 0.f;
    void ClearTooltipItems();
    void UpdateTooltip();
    bool m_tooltipShown = false, m_filtersDirty = false;
    bool m_rowsDirty = true;
    std::array<std::optional<std::int64_t>, Network::Paris::Market::WalletCurrencies.size()> m_lastWallet;
    std::optional<std::int64_t> m_lastPurchaseBalance;
    int m_lastPurchaseCurrency = -1;
    CManager* m_manager = nullptr;
    std::uint64_t m_capabilityHandler = 0;
    std::uint64_t m_resultsHandler = 0;
    std::uint64_t m_buyHandler = 0;
    std::uint64_t m_errorHandler = 0, m_priceHandler = 0;
    std::uint64_t m_balanceHandler = 0;
    std::array<std::uint64_t, 3> m_extendedHandlers{};
    UI::RmlBridge::ThemedView<Model> m_RmlView{"paris_market",
        [this](Rml::DataModelConstructor& c, Model& model) { BindModel(c, model); },
        {{"Data/Interface/RmlUi/paris_market.rml"}},
        {.modal = Rml::ModalFlag::Modal, .focus = Rml::FocusFlag::Document,
         .afterBuild = [this] { m_layoutRatio = 0.f; }}};
};

extern CParisMarketWindow* g_pParisMarketWindow;
} // namespace mu::ui::window
