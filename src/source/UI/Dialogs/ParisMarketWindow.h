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
        int index = 0;
        bool luck = false;
        bool skill = false;
        bool excellent = false;
        bool ancient = false;
        bool operator==(const Row&) const = default;
    };
    struct Detail
    {
        Rml::String label;
        Rml::String value;
        bool highlight = false;
    };
    struct QualityControl
    {
        int bit = 0;
        Rml::String label;
        Rml::String dotClass;
        bool picked = false;
    };
    struct Model
    {
        Rml::String status, query, selectedName, selectedSeller, selectedPrice, selectedBalance;
        Rml::String parisCoins, zen, categoryLabel, currencyLabel;
        int category = 255, currency = 255, sort = 0, selected = -1;
        int level = 255, minimumExcellent = 0, qualityBits = 0, extraFilters = 0, classFamily = 255;
        bool advanced = false;
        bool referenceArt = false;
        bool filtersActive = false;
        bool confirming = false;
        bool buying = false;
        bool previous = false;
        bool next = false;
        std::vector<Row> listings;
        std::vector<Detail> details;
        std::vector<QualityControl> qualities{
            {1, "Excelente", "market-dot market-dot-excellent"},
            {2, "Ancient", "market-dot market-dot-ancient"},
            {4, "Luck", "market-dot market-dot-luck"},
            {8, "Skill", "market-dot market-dot-skill"},
            {16, "Sockets", "market-dot market-dot-sockets"},
            {32, "Harmony", "market-dot market-dot-harmony"},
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
    void ClearTooltipItems();
    void UpdateTooltip();
    bool m_tooltipShown = false, m_filtersDirty = false;
    bool m_rowsDirty = true;
    std::int64_t m_lastCoins = -1, m_lastZen = -2, m_lastPurchaseCoins = -1, m_lastPurchaseZen = -2;
    int m_lastPurchaseCurrency = -1;
    CManager* m_manager = nullptr;
    std::uint64_t m_capabilityHandler = 0;
    std::uint64_t m_resultsHandler = 0;
    std::uint64_t m_buyHandler = 0;
    std::uint64_t m_errorHandler = 0, m_priceHandler = 0;
    std::uint64_t m_balanceHandler = 0;
    UI::RmlBridge::ThemedView<Model> m_RmlView{"paris_market",
        [this](Rml::DataModelConstructor& c, Model& model) { BindModel(c, model); },
        {{"Data/Interface/RmlUi/paris_market.rml"}},
        {.modal = Rml::ModalFlag::Modal, .focus = Rml::FocusFlag::Document}};
};

extern CParisMarketWindow* g_pParisMarketWindow;
} // namespace mu::ui::window
