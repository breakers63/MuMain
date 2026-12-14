#include "stdafx.h"
#include "UI/MuHelper/MuHelperConfigWindow.h"

#include "Character/CharacterManager.h"
#include "Core/Utilities/StringUtils.h"
#include "I18N/All.h"
#include "MUHelper/MuHelper.h"
#include "MUHelper/ParisMuHelperOptions.h"
#include "MUHelper/ParisMuHelperPermissions.h"
#include "Render/RmlUi/RmlUiRuntime.h"
#include "UI/Core/WindowGeometry.h"
#include "UI/Core/WindowManager.h"
#include "UI/Core/WindowSystem.h"
#include "UI/MuHelper/MuHelperDetailWindow.h"
#include "UI/MuHelper/MuHelperSkillPicker.h"
#include "UI/MuHelper/OffHelperPreview.h"
#include "UI/MuHelper/ParisMuHelperText.h"
#include "UI/RmlBridge/RmlSyncField.h"
#include "UI/RmlBridge/RmlDocumentVisibility.h"
#include "UI/RmlBridge/RmlNumericInputFilter.h"
#include "UI/RmlBridge/RmlPointer.h"
#include "UI/RmlBridge/RmlWindowClose.h"
#include "UI/RmlBridge/RmlNativeTextSize.h"
#include "UI/RmlBridge/RmlTheme.h"

#include <RmlUi/Core/Context.h>
#include <RmlUi/Core/Element.h>
#include <RmlUi/Core/ElementDocument.h>
#include <RmlUi/Core/Event.h>

#include <algorithm>
#include <cstdlib>
#include <string>
#include <type_traits>

using namespace mu::ui::window;
using namespace MUHelper;

namespace
{
    constexpr int MaxHuntingRange = 6;
    constexpr int MaxObtainingRange = 8;
    using ExtraItemSlots = decltype(PRECEIVE_MUHELPER_DATA::ExtraItems);
    constexpr std::size_t MaxExtraItems = std::extent_v<ExtraItemSlots>;
    constexpr std::size_t MaxExtraItemBytes = std::extent_v<ExtraItemSlots, 1> - 1;

    constexpr const char* NumberFieldIds[] = { "distance_time", "skill2_delay", "skill3_delay",
        "paris_movement_radius", "paris_map_delay", "paris_skill_pause" };
    namespace Text = UI::Theme::ParisMuHelperText;
    using Text::Label;
    using ParisPermissions::Feature;
    using ParisOptions::Behavior;
    using ParisOptions::Pickup;

    constexpr std::pair<const char*, Label> HeadingLabels[] = {
        {"pickup_heading", Label::Pickup},
        {"rarity_heading", Label::Rarity},
        {"pickup_options_heading", Label::PickupOptions},
        {"assistant_heading", Label::Assistant},
        {"assistant_repair_label", Label::RepairGear},
        {"safety_heading", Label::Safety},
        {"routine_heading", Label::Routine},
        {"other_heading", Label::Other},
        {"defense_heading", Label::Defense},
    };

    enum class Group { Pickup, Rarity, Behavior };
    struct OptionBinding
    {
        Label label;
        Feature permission;
        Group group;
        unsigned bit;
    };
    constexpr OptionBinding Loot(Label label, Feature feature, Pickup pickup)
    {
        return {label, feature, Group::Pickup, static_cast<unsigned>(pickup)};
    }
    constexpr OptionBinding Routine(Label label, Feature feature, Behavior flag)
    {
        return {label, feature, Group::Behavior, static_cast<unsigned>(flag)};
    }
    constexpr OptionBinding Bindings[] = {
        Loot(Label::AutoPickup, Feature::AutoPickup, Pickup::Enabled),
        Loot(Label::NormalItems, Feature::PickupSelected, Pickup::Normal),
        Loot(Label::PlayerDrops, Feature::PickupPlayerDrops, Pickup::Player),
        Loot(Label::SetItems, Feature::PickupSet, Pickup::Set),
        Loot(Label::OtherItems, Feature::PickupSelected, Pickup::Other),
        {Label::Common, Feature::PickupCommonRarity, Group::Rarity, 1},
        {Label::Rare, Feature::PickupRareRarity, Group::Rarity, 2},
        {Label::Epic, Feature::PickupEpicRarity, Group::Rarity, 4},
        {Label::Legendary, Feature::PickupLegendaryRarity, Group::Rarity, 8},
        Routine(Label::Restock, Feature::Resupply, Behavior::Resupply),
        Routine(Label::EquipWings, Feature::EquipWings, Behavior::EquipWings),
        Routine(Label::EquipPet, Feature::EquipPet, Behavior::EquipPet),
        Routine(Label::TownOnDeath, Feature::TownOnDeath, Behavior::TownOnDeath),
        Routine(Label::TownWhenFull, Feature::TownWhenFull, Behavior::TownWhenFull),
        Routine(Label::ReturnGate, Feature::ReturnGate, Behavior::ReturnGate),
        Routine(Label::Minimize, Feature::MinimizeOnStart, Behavior::MinimizeOnStart),
        Routine(Label::Notifications, Feature::Notifications, Behavior::Notifications),
        Routine(Label::SaveOnExit, Feature::SaveOnExit, Behavior::SaveOnExit),
    };

    bool Allowed(Feature feature)
    {
        const auto& policy = ParisPermissions::Current();
        return policy.Online.Allows(feature) || policy.Offline.Allows(feature);
    }

    int ParseNumberField(const Rml::String& text)
    {
        const std::wstring digits = StringUtils::NarrowToWide(UI::RmlBridge::KeepDigitsOnly(text));
        return UI::MuHelper::ParseIntInput(digits.c_str());
    }

    const char* StepRoutineField(MuHelperConfigRmlModel& model, const Rml::String& field, int direction)
    {
        constexpr struct RoutineField
        {
            const char* name;
            Rml::String MuHelperConfigRmlModel::*value;
            Feature permission;
            int step;
            int maximum;
        } fields[] = {
            {"paris_movement_radius", &MuHelperConfigRmlModel::movementRadius, Feature::MovementRadius, 1, ParisOptions::MaxMovementRadius},
            {"paris_map_delay", &MuHelperConfigRmlModel::mapDelay, Feature::MapDelay, 1, ParisOptions::MaxMapDelaySeconds},
            {"paris_skill_pause", &MuHelperConfigRmlModel::skillPause, Feature::SkillPause, 100, ParisOptions::MaxSkillPauseMs},
        };
        if (direction != -1 && direction != 1)
            return nullptr;
        for (const auto& option : fields)
        {
            if (field != option.name || !Allowed(option.permission))
                continue;
            auto& value = model.*option.value;
            const int current = std::min(ParseNumberField(value), option.maximum);
            value = std::to_string(std::clamp(current + direction * option.step, 0, option.maximum));
            return option.name;
        }
        return nullptr;
    }

    bool SaveOnClose()
    {
        return Allowed(Feature::SaveOnExit)
            && ParisOptions::Read(UI::MuHelper::StagedConfig()).Has(Behavior::SaveOnExit);
    }

    void SetDefaultEventItems(ConfigData& config)
    {
        config.aExtraItems = {L"Blood Bone", L"Devil's Eye", L"Devil's Key", L"Scroll of Arch",
            L"Old Scroll", L"Illusion Sorce", L"Suspicious Scr", L"Gaion's Order", L"Symbol of Kund"};
    }

    // The extra-item list's own reference rect (mu_helper_config.rcss). The wheel is only claimed
    // over it, as native's list did -- elsewhere over the panel it still reaches the camera.

    Rml::String Narrow(const wchar_t* text) { return StringUtils::WideToNarrow(text); }

    int BaseClass()
    {
        return Hero ? gCharacterManager.GetBaseClass(Hero->Class) : -1;
    }

    void SetConditionMode(uint32_t& bits, bool timer, bool enable)
    {
        // Timer and condition exclude each other; either click clears the other first, as native.
        bits &= timer ? ~static_cast<uint32_t>(ON_CONDITION) : ~static_cast<uint32_t>(ON_TIMER);
        const uint32_t flag = timer ? static_cast<uint32_t>(ON_TIMER) : static_cast<uint32_t>(ON_CONDITION);
        bits = enable ? (bits | flag) : (bits & ~flag);
    }
}

CMuHelperConfigWindow::CMuHelperConfigWindow()
{
    m_aiSelectedSkills.fill(-1);
}

CMuHelperConfigWindow::~CMuHelperConfigWindow()
{
    Release();
}

bool CMuHelperConfigWindow::Create(CManager* pNewUIMng)
{
    if (pNewUIMng == nullptr)
        return false;

    m_pNewUIMng = pNewUIMng;
    m_pNewUIMng->AddUIObj(INTERFACE_MUHELPER, this);

    BuildRmlUi();
    I18N::RegisterLocaleObserver(&CMuHelperConfigWindow::OnLocaleChanged, this);

    const ConfigData& config = UI::MuHelper::StagedConfig();
    MuHelperConfigRmlModel& model = m_RmlView.GetModel();
    model.distanceTime = std::to_string(config.iMaxSecondsAway);
    model.skill2Delay = std::to_string(config.aiSkillInterval[1]);
    model.skill3Delay = std::to_string(config.aiSkillInterval[2]);

    Show(false);

    return true;
}

void CMuHelperConfigWindow::Release()
{
    I18N::UnregisterLocaleObserver(&CMuHelperConfigWindow::OnLocaleChanged, this);
    m_RmlView.Release();

    if (m_pNewUIMng)
    {
        m_pNewUIMng->RemoveUIObj(this);
        m_pNewUIMng = nullptr;
    }
}

void CMuHelperConfigWindow::Show(bool bShow)
{
    if (!bShow)
    {
        // A focused field in a hidden document would keep every window's key handling suspended
        // (RmlUiRuntime::IsTextInputActive()), so release it on every way out.
        BlurFocusedField();
        if (IsVisible() && SaveOnClose()) SaveConfig();
        UI::MuHelper::ResetOffHelperPreview();
        m_BuffTooltip.Hide();

        if (g_pMuHelperDetail)
            g_pMuHelperDetail->Show(false);
        if (g_pMuHelperSkillPicker)
            g_pMuHelperSkillPicker->Show(false);
    }

    CObject::Show(bShow);
}

void CMuHelperConfigWindow::BlurFocusedField()
{
    if (!m_RmlView.Document() || !RmlUiRuntime::Instance().IsCreated())
        return;

    Rml::Element* focused = RmlUiRuntime::Instance().GetContext()->GetFocusElement();
    if (focused != nullptr && focused->GetOwnerDocument() == m_RmlView.Document())
        focused->Blur();
}

bool CMuHelperConfigWindow::UpdateMouseEvent()
{
    Rml::ElementDocument* document = m_RmlView.Document();
    if (!UI::RmlBridge::IsPointerOver(document))
        return true;

    // Scrolling the settings pane or the extra-item list must leave the camera alone.
    if (UI::RmlBridge::IsPointerOver(document->GetElementById("mhc_body"))
        || (m_iCurrentOpenTab == 1 && UI::RmlBridge::IsPointerOver(document->GetElementById("extra_list"))))
        MouseWheel = 0;

    return false;
}

bool CMuHelperConfigWindow::UpdateKeyEvent()
{
    if (IsVisible() && IsPress(VK_ESCAPE))
    {
        g_pNewUISystem->Hide(INTERFACE_MUHELPER);
        g_pNewUISystem->Hide(INTERFACE_MUHELPER_SKILL_LIST);
        return false;
    }
    return true;
}

bool CMuHelperConfigWindow::Update()
{
    SyncRmlModel();
    return true;
}

bool CMuHelperConfigWindow::Render()
{
    // Nothing native left. Kept because CObject requires the override.
    return true;
}

float CMuHelperConfigWindow::GetLayerDepth()
{
    return 3.4f;
}

float CMuHelperConfigWindow::GetKeyEventOrder()
{
    return 3.4f;
}

void CMuHelperConfigWindow::SelectTab(int tab)
{
    if (tab < 0 || tab > 2 || tab == m_iCurrentOpenTab)
        return;

    // A field on the tab being left would stay focused while hidden.
    BlurFocusedField();
    m_iCurrentOpenTab = tab;
    SyncParisOptions(UI::MuHelper::StagedConfig());
}

void CMuHelperConfigWindow::ToggleParisOption(int id)
{
    if (id < 0 || id >= static_cast<int>(std::size(Bindings))) return;
    const auto& binding = Bindings[id];
    if (!Allowed(binding.permission)) return;
    auto& config = UI::MuHelper::StagedConfig();
    auto options = ParisOptions::Read(config);
    switch (binding.group)
    {
    case Group::Pickup: options.Pickups ^= binding.bit; break;
    case Group::Rarity: options.Rarities ^= binding.bit; break;
    case Group::Behavior: options.Behaviors ^= binding.bit; break;
    }
    ParisOptions::Write(config, options);
}

void CMuHelperConfigWindow::OnToggle(const Rml::String& key)
{
    ConfigData& c = UI::MuHelper::StagedConfig();
    auto flip = [](bool& value) { value = !value; };

    if ((key == "repair" && !Allowed(Feature::Repair))
        || (key == "pick_all" && !Allowed(Feature::PickupNearby))
        || (key == "pick_selected" && !Allowed(Feature::PickupSelected))
        || (key == "pick_extra" && !Allowed(Feature::PickupNamed))
        || (key == "auto_friend" && !Allowed(Feature::AutoAcceptFriend))
        || (key == "auto_guild" && !Allowed(Feature::AutoAcceptGuild))
        || (key == "auto_defend" && !Allowed(Feature::SelfDefense))) return;

    if (key == "potion") flip(c.bUseHealPotion);
    else if (key == "long_distance") flip(c.bLongRangeCounterAttack);
    else if (key == "orig_position") flip(c.bReturnToOriginalPosition);
    else if (key == "skill2_delay" || key == "skill3_delay"
             || key == "skill2_condition" || key == "skill3_condition")
    {
        const int index = (key == "skill2_delay" || key == "skill2_condition") ? 1 : 2;
        const bool timer = (key == "skill2_delay" || key == "skill3_delay");
        uint32_t& bits = c.aiSkillCondition[index];
        const bool enable = !(bits & (timer ? ON_TIMER : ON_CONDITION));

        SetConditionMode(bits, timer, enable);

        // Choosing a timer, or dropping the condition, closes the condition's detail page.
        if (timer == enable)
            g_pNewUISystem->Hide(INTERFACE_MUHELPER_EXT);
        // A condition needs both of its groups set or the skill never fires.
        if (!timer && enable)
            UI::MuHelper::EnsureConditionDefaults(bits);
    }
    else if (key == "combo")
    {
        if (!c.bUseCombo && (m_aiSelectedSkills[0] <= 0 || m_aiSelectedSkills[1] <= 0 || m_aiSelectedSkills[2] <= 0))
        {
            g_pSystemLogBox->AddText(I18N::Game::InOrderToUseComboSkill, TYPE_ERROR_MESSAGE);
            return;
        }
        flip(c.bUseCombo);
    }
    else if (key == "fallback") flip(c.bFallbackBasicAttack);
    else if (key == "buff_duration") flip(c.bBuffDuration);
    else if (key == "use_pet") flip(c.bUseDarkRaven);
    else if (key == "party") flip(c.bSupportParty);
    else if (key == "auto_heal") flip(c.bAutoHeal);
    else if (key == "drain_life") flip(c.bUseDrainLife);
    else if (key == "repair") flip(c.bRepairItem);
    // All-items and selected-items exclude each other. Native only unticked the other box on screen
    // and left its setting on, so both could be saved as set; both are cleared here.
    else if (key == "pick_all")
    {
        flip(c.bPickAllItems);
        if (c.bPickAllItems)
            c.bPickSelectItems = false;
    }
    else if (key == "pick_selected")
    {
        flip(c.bPickSelectItems);
        if (c.bPickSelectItems)
            c.bPickAllItems = false;
    }
    else if (key == "pick_jewel") flip(c.bPickJewel);
    else if (key == "pick_ancient") flip(c.bPickAncient);
    else if (key == "pick_zen") flip(c.bPickZen);
    else if (key == "pick_excellent") flip(c.bPickExcellent);
    else if (key == "pick_extra") flip(c.bPickExtraItems);
    else if (key == "auto_friend") flip(c.bAutoAcceptFriend);
    else if (key == "auto_guild") flip(c.bAutoAcceptGuild);
    else if (key == "auto_defend") flip(c.bUseSelfDefense);
}

void CMuHelperConfigWindow::OnButton(const Rml::String& key)
{
    ConfigData& c = UI::MuHelper::StagedConfig();
    const UI::MuHelper::ClassFeatures features = UI::MuHelper::ResolveClassFeatures(BaseClass());

    if (key == "hunt_add") c.iHuntingRange = std::min(c.iHuntingRange + 1, MaxHuntingRange);
    else if (key == "hunt_minus") c.iHuntingRange = std::max(c.iHuntingRange - 1, 0);
    else if (key == "pick_add") c.iObtainingRange = std::min(c.iObtainingRange + 1, MaxObtainingRange);
    else if (key == "pick_minus") c.iObtainingRange = std::max(c.iObtainingRange - 1, 1);
    else if (key == "add_item") AddExtraItem();
    else if (key == "delete_item") RemoveExtraItem();
    else if (key == "pickup_rules")
    {
        auto& model = m_RmlView.GetModel();
        model.showPickupRules = !model.showPickupRules;
        m_RmlView.MarkDirty("show_pickup_rules");
    }
    else if (key == "off_helper") UI::MuHelper::RequestOffHelperPreview();
    else if (key == "skill2_setting" || key == "skill3_setting")
    {
        // Opening a skill's condition page also switches that skill to "on condition".
        const bool second = (key == "skill2_setting");
        SetConditionMode(c.aiSkillCondition[second ? 1 : 2], false, true);
        if (g_pMuHelperDetail)
            g_pMuHelperDetail->Toggle(second ? SUB_PAGE_SKILL2_CONFIG : SUB_PAGE_SKILL3_CONFIG);
    }
    else if (key == "potion_setting")
    {
        if (g_pMuHelperDetail)
            g_pMuHelperDetail->Toggle(features.potionPage);
    }
    else if (key == "party_setting")
    {
        if (g_pMuHelperDetail && features.party)
            g_pMuHelperDetail->Toggle(features.partyPage);
    }
    else if (key == "save")
    {
        if (!SaveOnClose()) SaveConfig();
        g_pNewUISystem->Hide(INTERFACE_MUHELPER);
    }
    else if (key == "init") InitConfig();
    else if (key == "close") g_pNewUISystem->Hide(INTERFACE_MUHELPER);
}

void CMuHelperConfigWindow::OnSlotClick(int slot)
{
    if (slot < 0 || slot >= SkillSlotCount || g_pMuHelperSkillPicker == nullptr)
        return;

    const int prevSlot = m_iSelectedSkillSlot;
    const bool pickerWasOpen = g_pNewUISystem->IsVisible(INTERFACE_MUHELPER_SKILL_LIST);
    m_iSelectedSkillSlot = slot;

    if (slot < 3)
        g_pMuHelperSkillPicker->FilterByAttackSkills();
    else
        g_pMuHelperSkillPicker->FilterByBuffSkills();

    // A second click on the same slot closes the picker.
    if (slot == prevSlot && pickerWasOpen)
        g_pNewUISystem->Hide(INTERFACE_MUHELPER_SKILL_LIST);
    else
        g_pNewUISystem->Show(INTERFACE_MUHELPER_SKILL_LIST);
}

void CMuHelperConfigWindow::OnSlotClear(int slot)
{
    if (slot < 0 || slot >= SkillSlotCount)
        return;

    m_aiSelectedSkills[slot] = -1;
    ClearCombo();
}

void CMuHelperConfigWindow::ClearCombo()
{
    UI::MuHelper::StagedConfig().bUseCombo = false;
}

void CMuHelperConfigWindow::AssignSkill(int iSkill)
{
    if (m_iSelectedSkillSlot < 0 || m_iSelectedSkillSlot >= SkillSlotCount)
        return;

    ConfigData& c = UI::MuHelper::StagedConfig();

    if (!IsSkillAssigned(iSkill))
    {
        m_aiSelectedSkills[m_iSelectedSkillSlot] = iSkill;
        if (m_iSelectedSkillSlot < 3)
            c.aiSkill[m_iSelectedSkillSlot] = iSkill;
        else
            c.aiBuff[m_iSelectedSkillSlot - 3] = iSkill;
    }
    else
    {
        // Already in another slot: move it here.
        m_aiSelectedSkills[GetSkillIndex(iSkill)] = -1;
        m_aiSelectedSkills[m_iSelectedSkillSlot] = iSkill;
        ClearCombo();
    }
}

bool CMuHelperConfigWindow::IsSkillAssigned(int iSkill) const
{
    return std::find(m_aiSelectedSkills.begin(), m_aiSelectedSkills.end(), iSkill) != m_aiSelectedSkills.end();
}

int CMuHelperConfigWindow::GetSkillIndex(int iSkill) const
{
    const auto it = std::find(m_aiSelectedSkills.begin(), m_aiSelectedSkills.end(), iSkill);
    return it != m_aiSelectedSkills.end() ? static_cast<int>(std::distance(m_aiSelectedSkills.begin(), it)) : -1;
}

void CMuHelperConfigWindow::AddExtraItem()
{
    MuHelperConfigRmlModel& model = m_RmlView.GetModel();
    if (model.itemName.empty())
        return;

    const std::wstring name = StringUtils::NarrowToWide(model.itemName);
    const std::size_t bytes = std::wcstombs(nullptr, name.c_str(), 0);
    if (bytes == 0 || bytes > MaxExtraItemBytes)
        return;

    auto& items = UI::MuHelper::StagedConfig().aExtraItems;
    if (items.size() >= MaxExtraItems && !items.contains(name))
        return;
    items.insert(name);
    m_selectedExtraItem = model.itemName;

    model.itemName.clear();
    m_RmlView.MarkDirty("item_name");
    m_bExtraItemsDirty = true;

    BlurFocusedField();
}

void CMuHelperConfigWindow::RemoveExtraItem()
{
    if (m_selectedExtraItem.empty())
        return;

    ConfigData& c = UI::MuHelper::StagedConfig();
    const std::wstring name = StringUtils::NarrowToWide(m_selectedExtraItem);

    // The entry after it takes the selection, as native's list did.
    auto it = c.aExtraItems.find(name);
    if (it == c.aExtraItems.end())
        return;
    auto next = c.aExtraItems.erase(it);
    m_selectedExtraItem = next != c.aExtraItems.end() ? StringUtils::WideToNarrow(next->c_str()) : Rml::String();

    m_bExtraItemsDirty = true;
}

void CMuHelperConfigWindow::LoadSavedConfig(const ConfigData& config)
{
    auto& staged = UI::MuHelper::StagedConfig();
    staged = config;
    const auto options = ParisOptions::Read(staged);
    if (!options.Present && !staged.bPickExtraItems && staged.aExtraItems.empty())
    {
        SetDefaultEventItems(staged);
        ParisOptions::Write(staged, options);
    }
    ApplyConfig();
}

void CMuHelperConfigWindow::ApplyConfig()
{
    const ConfigData& c = UI::MuHelper::StagedConfig();

    g_MuHelper.Load(c);

    if (g_pMuHelperDetail)
        g_pMuHelperDetail->ApplySavedConfig();

    for (int i = 0; i < 3; ++i)
    {
        m_aiSelectedSkills[i] = c.aiSkill[i] ? c.aiSkill[i] : -1;
        m_aiSelectedSkills[3 + i] = c.aiBuff[i] ? c.aiBuff[i] : -1;
    }

    MuHelperConfigRmlModel& model = m_RmlView.GetModel();
    model.distanceTime = std::to_string(c.iMaxSecondsAway);
    model.skill2Delay = std::to_string(c.aiSkillInterval[1]);
    model.skill3Delay = std::to_string(c.aiSkillInterval[2]);
    m_RmlView.MarkDirty("distance_time");
    m_RmlView.MarkDirty("skill2_delay");
    m_RmlView.MarkDirty("skill3_delay");
    const auto options = ParisOptions::Read(c);
    model.movementRadius = std::to_string(options.MovementRadius);
    model.mapDelay = std::to_string(options.MapDelaySeconds);
    model.skillPause = std::to_string(options.SkillPauseMs);
    m_RmlView.MarkDirty("paris_movement_radius");
    m_RmlView.MarkDirty("paris_map_delay");
    m_RmlView.MarkDirty("paris_skill_pause");

    m_bExtraItemsDirty = true;
}

void CMuHelperConfigWindow::Reset()
{
    ConfigData& c = UI::MuHelper::StagedConfig();

    c.iHuntingRange = 6;

    c.iMaxSecondsAway = 10;
    c.bLongRangeCounterAttack = false;
    c.bReturnToOriginalPosition = false;

    c.aiSkill.fill(0);
    c.bUseCombo = false;
    c.aiSkillInterval.fill(0);
    c.aiSkillCondition.fill(0);
    c.aiBuff.fill(0);

    c.bBuffDuration = true;
    c.bBuffDurationParty = true;
    c.iBuffCastInterval = 0;

    c.bAutoHeal = false;
    c.iHealThreshold = 60;
    c.bUseDrainLife = false;
    c.bUseHealPotion = false;
    c.iPotionThreshold = 40;
    c.bSupportParty = false;
    c.bAutoHealParty = false;
    c.iHealPartyThreshold = 60;

    c.bUseDarkRaven = false;
    c.iDarkRavenMode = PET_ATTACK_CEASE;
    c.bRepairItem = false;

    c.iObtainingRange = 8;
    c.bPickAllItems = false;
    c.bPickSelectItems = false;
    c.bPickZen = false;
    c.bPickJewel = false;
    c.bPickExcellent = false;
    c.bPickAncient = false;
    c.bPickExtraItems = false;
    SetDefaultEventItems(c);
    ParisOptions::Write(c, {});
    m_selectedExtraItem.clear();

    ApplyConfig();
}

// The "Initialization" button.
void CMuHelperConfigWindow::InitConfig()
{
    Reset();

    if (g_pMuHelperDetail)
        g_pMuHelperDetail->InitConfig();
}

void CMuHelperConfigWindow::SaveConfig()
{
    ConfigData& c = UI::MuHelper::StagedConfig();
    const MuHelperConfigRmlModel& model = m_RmlView.GetModel();

    c.iMaxSecondsAway = ParseNumberField(model.distanceTime);
    c.aiSkillInterval[1] = ParseNumberField(model.skill2Delay);
    c.aiSkillInterval[2] = ParseNumberField(model.skill3Delay);
    auto options = ParisOptions::Read(c);
    if (Allowed(Feature::MovementRadius)) options.MovementRadius = ParseNumberField(model.movementRadius);
    if (Allowed(Feature::MapDelay)) options.MapDelaySeconds = ParseNumberField(model.mapDelay);
    if (Allowed(Feature::SkillPause)) options.SkillPauseMs = ParseNumberField(model.skillPause);
    ParisOptions::Write(c, options);

    for (int i = 0; i < 3; ++i)
    {
        c.aiSkill[i] = m_aiSelectedSkills[i] > 0 ? m_aiSelectedSkills[i] : 0;
        c.aiBuff[i] = m_aiSelectedSkills[3 + i] > 0 ? m_aiSelectedSkills[3 + i] : 0;
    }

    g_MuHelper.Save(c);
}

void CMuHelperConfigWindow::BindRmlModel(Rml::DataModelConstructor& c, MuHelperConfigRmlModel& model)
{
    c.Bind("text_px", &model.textPx);

    c.Bind("active_tab", &model.activeTab);
    c.Bind("hunt_range", &model.huntRange);
    c.Bind("pick_range", &model.pickRange);
    c.Bind("raven_mode", &model.ravenMode);
    c.Bind("show_pickup_rules", &model.showPickupRules);
    c.Bind("paris_movement_radius", &model.movementRadius);
    c.Bind("paris_map_delay", &model.mapDelay);
    c.Bind("paris_skill_pause", &model.skillPause);
    c.Bind("allow_movement_radius", &model.allowRadius);
    c.Bind("allow_map_delay", &model.allowMapDelay);
    c.Bind("allow_skill_pause", &model.allowSkillPause);
    auto optionRow = c.RegisterStruct<MuHelperParisOption>();
    optionRow.RegisterMember("id", &MuHelperParisOption::id);
    optionRow.RegisterMember("label", &MuHelperParisOption::label);
    optionRow.RegisterMember("enabled", &MuHelperParisOption::enabled);
    optionRow.RegisterMember("allowed", &MuHelperParisOption::allowed);
    c.RegisterArray<std::vector<MuHelperParisOption>>();
    c.Bind("paris_pickup_rules", &model.pickupRules);
    c.Bind("paris_behavior_rules", &model.behaviorRules);
    for (const auto& [name, label] : HeadingLabels)
        c.BindFunc(name, [label](Rml::Variant& value) { value = Narrow(Text::Get(label)); });
    c.BindEventCallback("muhelper_paris_option",
        [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList& args)
        {
            if (args.size() == 1) ToggleParisOption(args[0].Get<int>(-1));
        });

    auto features = c.RegisterStruct<MuHelperConfigFeatures>();
    features.RegisterMember("skill3", &MuHelperConfigFeatures::skill3);
    features.RegisterMember("combo", &MuHelperConfigFeatures::combo);
    features.RegisterMember("pet", &MuHelperConfigFeatures::pet);
    features.RegisterMember("party", &MuHelperConfigFeatures::party);
    features.RegisterMember("auto_heal", &MuHelperConfigFeatures::autoHeal);
    features.RegisterMember("drain_life", &MuHelperConfigFeatures::drainLife);
    features.RegisterMember("potion_summoner", &MuHelperConfigFeatures::potionSummoner);
    c.Bind("features", &model.features);

    auto checks = c.RegisterStruct<MuHelperConfigChecks>();
    checks.RegisterMember("potion", &MuHelperConfigChecks::potion);
    checks.RegisterMember("long_distance", &MuHelperConfigChecks::longDistance);
    checks.RegisterMember("orig_position", &MuHelperConfigChecks::origPosition);
    checks.RegisterMember("skill2_delay", &MuHelperConfigChecks::skill2Delay);
    checks.RegisterMember("skill2_condition", &MuHelperConfigChecks::skill2Condition);
    checks.RegisterMember("skill3_delay", &MuHelperConfigChecks::skill3Delay);
    checks.RegisterMember("skill3_condition", &MuHelperConfigChecks::skill3Condition);
    checks.RegisterMember("combo", &MuHelperConfigChecks::combo);
    checks.RegisterMember("fallback", &MuHelperConfigChecks::fallback);
    checks.RegisterMember("buff_duration", &MuHelperConfigChecks::buffDuration);
    checks.RegisterMember("use_pet", &MuHelperConfigChecks::usePet);
    checks.RegisterMember("party", &MuHelperConfigChecks::party);
    checks.RegisterMember("auto_heal", &MuHelperConfigChecks::autoHeal);
    checks.RegisterMember("drain_life", &MuHelperConfigChecks::drainLife);
    checks.RegisterMember("repair", &MuHelperConfigChecks::repair);
    checks.RegisterMember("pick_all", &MuHelperConfigChecks::pickAll);
    checks.RegisterMember("pick_selected", &MuHelperConfigChecks::pickSelected);
    checks.RegisterMember("pick_jewel", &MuHelperConfigChecks::pickJewel);
    checks.RegisterMember("pick_ancient", &MuHelperConfigChecks::pickAncient);
    checks.RegisterMember("pick_zen", &MuHelperConfigChecks::pickZen);
    checks.RegisterMember("pick_excellent", &MuHelperConfigChecks::pickExcellent);
    checks.RegisterMember("pick_extra", &MuHelperConfigChecks::pickExtra);
    checks.RegisterMember("auto_friend", &MuHelperConfigChecks::autoFriend);
    checks.RegisterMember("auto_guild", &MuHelperConfigChecks::autoGuild);
    checks.RegisterMember("auto_defend", &MuHelperConfigChecks::autoDefend);
    c.Bind("checks", &model.checks);

    auto slots = c.RegisterStruct<MuHelperSlotIcons>();
    slots.RegisterMember("s0", &MuHelperSlotIcons::s0);
    slots.RegisterMember("s1", &MuHelperSlotIcons::s1);
    slots.RegisterMember("s2", &MuHelperSlotIcons::s2);
    slots.RegisterMember("s3", &MuHelperSlotIcons::s3);
    slots.RegisterMember("s4", &MuHelperSlotIcons::s4);
    slots.RegisterMember("s5", &MuHelperSlotIcons::s5);
    c.Bind("slots", &model.slots);

    c.Bind("distance_time", &model.distanceTime);
    c.Bind("skill2_delay", &model.skill2Delay);
    c.Bind("skill3_delay", &model.skill3Delay);
    c.Bind("item_name", &model.itemName);

    auto item = c.RegisterStruct<MuHelperExtraItem>();
    item.RegisterMember("name", &MuHelperExtraItem::name);
    item.RegisterMember("selected", &MuHelperExtraItem::selected);
    item.RegisterMember("index", &MuHelperExtraItem::index);
    c.RegisterArray<std::vector<MuHelperExtraItem>>();
    c.Bind("extra_items", &model.extraItems);

    auto labels = c.RegisterStruct<MuHelperConfigLabels>();
    labels.RegisterMember("title", &MuHelperConfigLabels::title);
    labels.RegisterMember("tab_hunting", &MuHelperConfigLabels::tabHunting);
    labels.RegisterMember("tab_obtaining", &MuHelperConfigLabels::tabObtaining);
    labels.RegisterMember("tab_other", &MuHelperConfigLabels::tabOther);
    labels.RegisterMember("range", &MuHelperConfigLabels::range);
    labels.RegisterMember("distance", &MuHelperConfigLabels::distance);
    labels.RegisterMember("basic_skill", &MuHelperConfigLabels::basicSkill);
    labels.RegisterMember("activation_skill1", &MuHelperConfigLabels::activationSkill1);
    labels.RegisterMember("activation_skill2", &MuHelperConfigLabels::activationSkill2);
    labels.RegisterMember("seconds", &MuHelperConfigLabels::seconds);
    labels.RegisterMember("extension_used", &MuHelperConfigLabels::extensionUsed);
    labels.RegisterMember("extension_none", &MuHelperConfigLabels::extensionNone);
    labels.RegisterMember("potion", &MuHelperConfigLabels::potion);
    labels.RegisterMember("long_distance", &MuHelperConfigLabels::longDistance);
    labels.RegisterMember("orig_position", &MuHelperConfigLabels::origPosition);
    labels.RegisterMember("delay", &MuHelperConfigLabels::delay);
    labels.RegisterMember("condition", &MuHelperConfigLabels::condition);
    labels.RegisterMember("combo", &MuHelperConfigLabels::combo);
    labels.RegisterMember("fallback", &MuHelperConfigLabels::fallback);
    labels.RegisterMember("buff_duration", &MuHelperConfigLabels::buffDuration);
    labels.RegisterMember("use_pet", &MuHelperConfigLabels::usePet);
    labels.RegisterMember("party", &MuHelperConfigLabels::party);
    labels.RegisterMember("auto_heal", &MuHelperConfigLabels::autoHeal);
    labels.RegisterMember("drain_life", &MuHelperConfigLabels::drainLife);
    labels.RegisterMember("raven_cease", &MuHelperConfigLabels::ravenCease);
    labels.RegisterMember("raven_auto", &MuHelperConfigLabels::ravenAuto);
    labels.RegisterMember("raven_together", &MuHelperConfigLabels::ravenTogether);
    labels.RegisterMember("repair", &MuHelperConfigLabels::repair);
    labels.RegisterMember("pick_all", &MuHelperConfigLabels::pickAll);
    labels.RegisterMember("pick_selected", &MuHelperConfigLabels::pickSelected);
    labels.RegisterMember("pick_jewel", &MuHelperConfigLabels::pickJewel);
    labels.RegisterMember("pick_ancient", &MuHelperConfigLabels::pickAncient);
    labels.RegisterMember("pick_zen", &MuHelperConfigLabels::pickZen);
    labels.RegisterMember("pick_excellent", &MuHelperConfigLabels::pickExcellent);
    labels.RegisterMember("pick_extra", &MuHelperConfigLabels::pickExtra);
    labels.RegisterMember("auto_friend", &MuHelperConfigLabels::autoFriend);
    labels.RegisterMember("auto_guild", &MuHelperConfigLabels::autoGuild);
    labels.RegisterMember("auto_defend", &MuHelperConfigLabels::autoDefend);
    labels.RegisterMember("setting", &MuHelperConfigLabels::setting);
    labels.RegisterMember("add", &MuHelperConfigLabels::add);
    labels.RegisterMember("remove", &MuHelperConfigLabels::remove);
    labels.RegisterMember("save", &MuHelperConfigLabels::save);
    labels.RegisterMember("init", &MuHelperConfigLabels::init);
    labels.RegisterMember("close_tip", &MuHelperConfigLabels::closeTip);
    labels.RegisterMember("pickup_rules", &MuHelperConfigLabels::pickupRules);
    labels.RegisterMember("movement_radius", &MuHelperConfigLabels::movementRadius);
    labels.RegisterMember("map_delay", &MuHelperConfigLabels::mapDelay);
    labels.RegisterMember("skill_pause", &MuHelperConfigLabels::skillPause);
    c.Bind("labels", &model.labels);

    c.BindEventCallback("muhelper_tab",
        [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList& args)
        {
            if (args.size() == 1)
                SelectTab(args[0].Get<int>(-1));
        });
    c.BindEventCallback("muhelper_toggle",
        [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList& args)
        {
            if (args.size() == 1)
                OnToggle(args[0].Get<Rml::String>());
        });
    c.BindEventCallback("muhelper_raven_mode",
        [](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList& args)
        {
            if (args.size() == 1)
                UI::MuHelper::StagedConfig().iDarkRavenMode = args[0].Get<int>(PET_ATTACK_CEASE);
        });
    c.BindEventCallback("muhelper_button",
        [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList& args)
        {
            if (args.size() == 1)
                OnButton(args[0].Get<Rml::String>());
            else if (args.size() == 2)
            {
                const char* field = StepRoutineField(m_RmlView.GetModel(), args[0].Get<Rml::String>(), args[1].Get<int>());
                if (field) m_RmlView.MarkDirty(field);
            }
        });
    c.BindEventCallback("muhelper_slot",
        [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList& args)
        {
            if (args.size() == 1)
                OnSlotClick(args[0].Get<int>(-1));
        });
    c.BindEventCallback("muhelper_buff_enter",
        [this](Rml::DataModelHandle, Rml::Event& event, const Rml::VariantList& args)
        {
            if (args.size() == 1) m_BuffTooltip.Enter(event, args[0].Get<int>(-1));
        });
    c.BindEventCallback("muhelper_buff_leave",
        [this](Rml::DataModelHandle, Rml::Event& event, const Rml::VariantList&) { m_BuffTooltip.Leave(event); });
    // Mouseup fires for every button; "button" == 1 is the right one, which clears a slot.
    c.BindEventCallback("muhelper_slot_clear",
        [this](Rml::DataModelHandle, Rml::Event& event, const Rml::VariantList& args)
        {
            if (event.GetParameter<int>("button", -1) != 1 || args.size() != 1)
                return;
            OnSlotClear(args[0].Get<int>(-1));
        });
    c.BindEventCallback("muhelper_extra_select",
        [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList& args)
        {
            if (args.size() != 1)
                return;
            const int index = args[0].Get<int>(-1);
            const auto& items = m_RmlView.GetModel().extraItems;
            if (index >= 0 && index < static_cast<int>(items.size()))
            {
                m_selectedExtraItem = items[index].name;
                m_bExtraItemsDirty = true;
            }
        });
}

void CMuHelperConfigWindow::RefreshLabels()
{
    MuHelperConfigLabels& l = m_RmlView.GetModel().labels;
    l.title = Narrow(I18N::Game::OfficialMUHelper);
    l.tabHunting = Narrow(I18N::Game::Hunting);
    l.tabObtaining = Narrow(I18N::Game::Obtaining);
    const bool parisTheme = UI::RmlBridge::GetActiveThemeName() == "paris-gold";
    l.tabOther = Narrow(parisTheme ? Text::Get(Label::Options) : I18N::Game::OtherSettings);
    l.range = Narrow(I18N::Game::Range);
    l.distance = Narrow(I18N::Game::Distance);
    l.basicSkill = Narrow(I18N::Game::BasicSkill);
    l.activationSkill1 = Narrow(I18N::Game::ActivationSkill1);
    l.activationSkill2 = Narrow(I18N::Game::ActivationSkill2);
    l.seconds = "s";
    l.extensionUsed = Narrow(I18N::Game::UsedExtensionFunction);
    l.extensionNone = Narrow(I18N::Game::NoExtensionFunctionBeingUsed);
    l.potion = Narrow(I18N::Game::Potion);
    l.longDistance = Narrow(I18N::Game::LongDistanceCounterAttack);
    l.origPosition = Narrow(I18N::Game::OriginalPosition);
    l.delay = Narrow(I18N::Game::Delay);
    l.condition = Narrow(Text::Get(Label::Condition));
    l.combo = Narrow(I18N::Game::Combo);
    l.fallback = Narrow(I18N::Game::BasicAttackFallback);
    l.buffDuration = Narrow(I18N::Game::BuffDuration);
    l.usePet = Narrow(I18N::Game::UseDarkSpirits);
    l.party = Narrow(I18N::Game::Party);
    l.autoHeal = Narrow(I18N::Game::AutoHeal);
    l.drainLife = Narrow(I18N::Game::DrainLife);
    l.ravenCease = Narrow(I18N::Game::CeaseAttack);
    l.ravenAuto = Narrow(I18N::Game::AutoAttack);
    l.ravenTogether = Narrow(I18N::Game::AttackTogether);
    l.repair = Narrow(I18N::Game::RepairItem);
    l.pickAll = Narrow(parisTheme ? Text::Get(Label::Nearby) : I18N::Game::PickAllNearItems);
    l.pickSelected = Narrow(parisTheme ? Text::Get(Label::Selected) : I18N::Game::PickSelectedItems);
    l.pickJewel = Narrow(I18N::Game::JewelGem);
    l.pickAncient = Narrow(parisTheme ? Text::Get(Label::Ancient) : I18N::Game::SetItem);
    l.pickZen = Narrow(I18N::Game::Zen);
    l.pickExcellent = Narrow(parisTheme ? I18N::Game::Excellent : I18N::Game::ExcellentItem);
    l.pickExtra = Narrow(parisTheme ? Text::Get(Label::ExtraItems) : I18N::Game::AddExtraItem);
    l.autoFriend = Narrow(I18N::Game::AutoAcceptFriend);
    l.autoGuild = Narrow(I18N::Game::AutoAcceptGuildMember);
    l.autoDefend = Narrow(I18N::Game::PVPCounterattack);
    l.setting = Narrow(parisTheme ? Text::Get(Label::Configure) : I18N::Game::Setting);
    l.add = Narrow(I18N::Game::Add);
    l.remove = Narrow(I18N::Game::Delete);
    l.save = Narrow(parisTheme ? Text::Get(Label::Save) : I18N::Game::SaveSetting);
    l.pickupRules = Narrow(Text::Get(Label::PickupFilters));
    l.movementRadius = Narrow(Text::Get(Label::Radius));
    l.mapDelay = Narrow(Text::Get(Label::MapDelay));
    l.skillPause = Narrow(Text::Get(Label::SkillPause));
    l.init = Narrow(parisTheme ? Text::Get(Label::Reset) : I18N::Game::Initialization);
    l.closeTip = Narrow(I18N::Game::Close388);

    m_RmlView.MarkDirty("labels");
    for (const auto& heading : HeadingLabels)
        m_RmlView.MarkDirty(heading.first);
    SyncParisOptions(UI::MuHelper::StagedConfig(), true);
}

void CMuHelperConfigWindow::OnLocaleChanged(void* context) noexcept
{
    auto& window = *static_cast<CMuHelperConfigWindow*>(context);
    if (window.m_RmlView.Document())
        window.RefreshLabels();
}

void CMuHelperConfigWindow::SyncParisOptions(const ConfigData& config, bool relocalize)
{
    auto& model = m_RmlView.GetModel();
    const auto options = ParisOptions::Read(config);
    const auto fill = [&options, relocalize](auto& list, bool pickup)
    {
        bool changed = false;
        size_t position = 0;
        for (size_t id = 0; id < std::size(Bindings); ++id)
        {
            const auto& binding = Bindings[id];
            if ((binding.group != Group::Behavior) != pickup) continue;
            const unsigned flags = binding.group == Group::Behavior ? options.Behaviors
                : binding.group == Group::Rarity ? options.Rarities : options.Pickups;
            const bool enabled = (flags & binding.bit) != 0;
            const bool allowed = Allowed(binding.permission);
            if (position == list.size())
            {
                list.push_back({static_cast<int>(id), Narrow(Text::Get(binding.label)), enabled, allowed});
                changed = true;
            }
            else if (relocalize || list[position].enabled != enabled || list[position].allowed != allowed)
            {
                if (relocalize)
                    list[position].label = Narrow(Text::Get(binding.label));
                list[position].enabled = enabled;
                list[position].allowed = allowed;
                changed = true;
            }
            ++position;
        }
        return changed;
    };
    if (fill(model.pickupRules, true)) m_RmlView.MarkDirty("paris_pickup_rules");
    if (fill(model.behaviorRules, false)) m_RmlView.MarkDirty("paris_behavior_rules");
    SyncField(m_RmlView.Binder(), &MuHelperConfigRmlModel::allowRadius, "allow_movement_radius", Allowed(Feature::MovementRadius));
    SyncField(m_RmlView.Binder(), &MuHelperConfigRmlModel::allowMapDelay, "allow_map_delay", Allowed(Feature::MapDelay));
    SyncField(m_RmlView.Binder(), &MuHelperConfigRmlModel::allowSkillPause, "allow_skill_pause", Allowed(Feature::SkillPause));
}

void CMuHelperConfigWindow::OnRmlBuilt()
{
    RefreshLabels();
    UI::RmlBridge::AttachNumericInputFilter(m_RmlView.Document());
    // Set from code so the limits can't drift per theme.
    for (const char* id : NumberFieldIds)
    {
        if (Rml::Element* field = m_RmlView.Document()->GetElementById(id))
            field->SetAttribute("maxlength", std::string_view(id) == "paris_skill_pause" ? 4 : UI::MuHelper::MaxNumberDigits);
    }
    if (Rml::Element* field = m_RmlView.Document()->GetElementById("item_name"))
        field->SetAttribute("maxlength", static_cast<int>(MaxExtraItemBytes));

    m_bExtraItemsDirty = true;
}

void CMuHelperConfigWindow::BuildRmlUi()
{
    m_RmlView.Ensure();
}

void CMuHelperConfigWindow::RebuildExtraItems()
{
    MuHelperConfigRmlModel& model = m_RmlView.GetModel();
    const ConfigData& c = UI::MuHelper::StagedConfig();
    model.extraItems.clear();
    model.extraItems.reserve(c.aExtraItems.size());

    const auto append = [&](const std::wstring& name)
    {
        MuHelperExtraItem item;
        item.name = StringUtils::WideToNarrow(name.c_str());
        item.selected = (item.name == m_selectedExtraItem);
        item.index = static_cast<int>(model.extraItems.size());
        model.extraItems.push_back(std::move(item));
    };
    if (UI::RmlBridge::GetActiveThemeName() == "paris-gold")
        for (const auto& name : c.aExtraItems) append(name);
    else
        for (auto it = c.aExtraItems.rbegin(); it != c.aExtraItems.rend(); ++it) append(*it);
    m_RmlView.MarkDirty("extra_items");
}

void CMuHelperConfigWindow::SyncRmlModel()
{
    BuildRmlUi();
    if (!m_RmlView.Document())
        return;

    UI::RmlBridge::SyncDocumentVisibility(m_RmlView.Document(), IsVisible());
    if (!IsVisible())
        return;

    UI::RmlBridge::SyncNativeTextSize(m_RmlView.Binder());

    MuHelperConfigRmlModel& model = m_RmlView.GetModel();
    const ConfigData& c = UI::MuHelper::StagedConfig();
    UI::MuHelper::SyncOffHelperPreview();
    SyncParisOptions(c);
    const int buffSlot = m_BuffTooltip.Hovered();
    if (buffSlot >= 3 && buffSlot < SkillSlotCount && m_iCurrentOpenTab == 0
        && !g_pNewUISystem->IsVisible(INTERFACE_MUHELPER_SKILL_LIST))
        UI::MuHelper::ShowBuffSkillHint(m_aiSelectedSkills[buffSlot], m_BuffTooltip);
    else
        m_BuffTooltip.Hide();

    SyncField(m_RmlView.Binder(), &MuHelperConfigRmlModel::activeTab, "active_tab", m_iCurrentOpenTab);
    SyncField(m_RmlView.Binder(), &MuHelperConfigRmlModel::huntRange, "hunt_range", c.iHuntingRange);
    SyncField(m_RmlView.Binder(), &MuHelperConfigRmlModel::pickRange, "pick_range", c.iObtainingRange);
    SyncField(m_RmlView.Binder(), &MuHelperConfigRmlModel::ravenMode, "raven_mode", c.iDarkRavenMode);

    const UI::MuHelper::ClassFeatures f = UI::MuHelper::ResolveClassFeatures(BaseClass());
    MuHelperConfigFeatures features;
    features.skill3 = f.skill3;
    features.combo = f.combo;
    features.pet = f.pet;
    features.party = f.party;
    features.autoHeal = f.autoHeal;
    features.drainLife = f.drainLife;
    features.potionSummoner = f.potionSummoner;
    SyncField(m_RmlView.Binder(), &MuHelperConfigRmlModel::features, "features", features);

    MuHelperConfigChecks checks;
    checks.potion = c.bUseHealPotion;
    checks.longDistance = c.bLongRangeCounterAttack;
    checks.origPosition = c.bReturnToOriginalPosition;
    checks.skill2Delay = (c.aiSkillCondition[1] & ON_TIMER) != 0;
    checks.skill2Condition = (c.aiSkillCondition[1] & ON_CONDITION) != 0;
    checks.skill3Delay = (c.aiSkillCondition[2] & ON_TIMER) != 0;
    checks.skill3Condition = (c.aiSkillCondition[2] & ON_CONDITION) != 0;
    checks.combo = c.bUseCombo;
    checks.fallback = c.bFallbackBasicAttack;
    checks.buffDuration = c.bBuffDuration;
    checks.usePet = c.bUseDarkRaven;
    checks.party = c.bSupportParty;
    checks.autoHeal = c.bAutoHeal;
    checks.drainLife = c.bUseDrainLife;
    checks.repair = c.bRepairItem;
    checks.pickAll = c.bPickAllItems;
    checks.pickSelected = c.bPickSelectItems;
    checks.pickJewel = c.bPickJewel;
    checks.pickAncient = c.bPickAncient;
    checks.pickZen = c.bPickZen;
    checks.pickExcellent = c.bPickExcellent;
    checks.pickExtra = c.bPickExtraItems;
    checks.autoFriend = c.bAutoAcceptFriend;
    checks.autoGuild = c.bAutoAcceptGuild;
    checks.autoDefend = c.bUseSelfDefense;
    SyncField(m_RmlView.Binder(), &MuHelperConfigRmlModel::checks, "checks", checks);

    MuHelperSlotIcons slots;
    slots.s0 = UI::MuHelper::SkillIconDecorator(m_aiSelectedSkills[0]);
    slots.s1 = UI::MuHelper::SkillIconDecorator(m_aiSelectedSkills[1]);
    slots.s2 = UI::MuHelper::SkillIconDecorator(m_aiSelectedSkills[2]);
    slots.s3 = UI::MuHelper::SkillIconDecorator(m_aiSelectedSkills[3]);
    slots.s4 = UI::MuHelper::SkillIconDecorator(m_aiSelectedSkills[4]);
    slots.s5 = UI::MuHelper::SkillIconDecorator(m_aiSelectedSkills[5]);
    SyncField(m_RmlView.Binder(), &MuHelperConfigRmlModel::slots, "slots", slots);

    if (m_bExtraItemsDirty)
    {
        m_bExtraItemsDirty = false;
        RebuildExtraItems();
    }
}
