
#include "stdafx.h"
#include "Network/Paris/PartyFinderProtocol.h"
#include "GameLogic/Social/PartyFollow.h"
#include "GameLogic/Social/PartyManager.h"
#include "Guild/GuildTypes.h"
#include "Character/CharacterManager.h"
#include "Engine/Object/ZzzInventory.h"
#include "I18N/All.h"

#include "UI/Party/PartyInfoWindow.h"
#include "UI/Core/WindowSystem.h"
#include "UI/Core/WindowGeometry.h"
#include "UI/HUD/ResourceGauge.h"
#include "UI/Scaling/UITransform.h"
#include "UI/RmlBridge/RmlPointer.h"
#include "UI/RmlBridge/RmlWindowClose.h"
#include "UI/RmlBridge/RmlNativeTextSize.h"
#include "UI/RmlBridge/RmlTheme.h"
#include "Render/RmlUi/RmlUiRuntime.h"
#include "Core/Utilities/StringUtils.h"
#include "GameLogic/Events/CSChaosCastle.h"
#include "Audio/DSPlaySound.h"
#include "GameLogic/Events/w_CursedTemple.h"
#include "World/MapInfra/MapManager.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <limits>
#include <RmlUi/Core/Context.h>
#include <RmlUi/Core/DataModelHandle.h>
#include <RmlUi/Core/ElementDocument.h>
#include <RmlUi/Core/Event.h>

using namespace SEASON3B;
using namespace mu::ui::window;

extern MARK_t GuildMark[MAX_MARKS];

namespace
{
constexpr unsigned long FinderActionInterval = 1100;
constexpr unsigned long FinderPollInterval = 1000, MemberPaintInterval = 100;
constexpr unsigned long AccessTimeout = 8000;
constexpr int MaximumPartySize = 5;
constexpr int VitalSteps = 10;
constexpr std::uint64_t SimilarResetDifference = 2;
constexpr float MarketWidth = 611.f, MarketHeight = 422.f;
constexpr float MarketCoverage = .96f, MaximumMarketScale = 1.6f, HeightAboveHud = 440.f / 480.f;
constexpr int MercadoOpen = 1, MercadoPrivate = 2, FinderJoin = 3, FinderPrevious = 7, FinderNext = 8;

const char* Label(const char* english, const char* spanish, const char* portuguese)
{
    const auto* locale = I18N::GetCurrentLocale();
    if (!locale) return english;
    const std::string_view language(locale);
    if (language == "es") return spanish;
    if (language == "pt") return portuguese;
    return english;
}

std::string SearchKey(std::string_view value)
{
    std::string result(value);
    std::transform(result.begin(), result.end(), result.begin(),
        [](unsigned char character) { return static_cast<char>(std::tolower(character)); });
    return result;
}

Rml::String PartyListingCount(int count)
{
    const auto* caption = count == 1
        ? Label("public party", "party pública", "grupo público")
        : Label("public parties", "parties públicas", "grupos públicos");
    return std::to_string(count) + " " + caption;
}

struct PartyClass
{
    int mask;
    const char* name;
    const char* portrait;
};
constexpr std::array PartyClasses{
    PartyClass{1, "SM", "party-portrait-0"}, PartyClass{2, "BK", "party-portrait-1"},
    PartyClass{4, "ELF", "party-portrait-2"}, PartyClass{8, "MG", "party-portrait-3"},
    PartyClass{16, "DL", "party-portrait-4"}, PartyClass{32, "SUM", "party-portrait-5"},
    PartyClass{64, "RF", "party-portrait-6"},
};

bool CanFollowMember(int index)
{
    return Hero && index >= 0 && index < PartyNumber && Party[index].Name[0]
        && wcscmp(Party[index].Name, Hero->ID) != 0 && Network::Paris::PartyFinder::Data.followEnabled;
}

bool CanPublishPrivateParty()
{
    namespace Finder = Network::Paris::PartyFinder;
    return Hero && PartyNumber > 0 && Finder::Received && !Finder::Data.isPublic
        && wcscmp(Party[0].Name, Hero->ID) == 0;
}

Rml::String MemberCount(int count)
{
    return std::to_string(count) + "/" + std::to_string(MaximumPartySize);
}

Rml::String PercentageText(float percent)
{
    return std::to_string(static_cast<int>(std::lround(percent))) + "%";
}

Rml::String ClassArt(int classMask)
{
    for (const auto& partyClass : PartyClasses)
        if (partyClass.mask == classMask) return Rml::String("image(") + partyClass.portrait + ")";
    return "none";
}

float Percent(int value, int maximum)
{
    return maximum > 0 ? std::clamp(100.f * value / maximum, 0.f, 100.f) : 0.f;
}

Rml::String ResetRange(std::uint64_t minimum, std::uint64_t maximum)
{
    return std::to_string(minimum) + "–" + std::to_string(maximum) + " RR";
}

bool SameAdmissionRules(const Network::Paris::PartyFinder::Rules& a, const Network::Paris::PartyFinder::Rules& b)
{
    using Network::Paris::PartyFinder::AllClassesMask;
    const auto effectiveMask = [](int mask) { return mask == AllClassesMask ? 0 : mask; };
    return a.requiresPin == b.requiresPin && a.guildOnly == b.guildOnly && a.similarResets == b.similarResets
        && effectiveMask(a.classMask) == effectiveMask(b.classMask);
}

bool HasPartyGuild()
{
    return Hero && Hero->GuildStatus != G_NONE && Hero->GuildMarkIndex >= 0 && Hero->GuildMarkIndex < MAX_MARKS;
}

Rml::String AccessLabel(const Network::Paris::PartyFinder::Rules& rules, bool detailed = false)
{
    Rml::String result;
    const auto append = [&result](std::string_view label)
    {
        if (!result.empty()) result += " · ";
        result += label;
    };
    if (rules.requiresPin) append(Label("PIN", "PIN", "PIN"));
    if (rules.guildOnly) append(Label("Guild", "Gremio", "Guilda"));
    if (rules.classMask && rules.classMask != Network::Paris::PartyFinder::AllClassesMask)
    {
        Rml::String classes;
        for (const auto& option : PartyClasses)
        {
            if (!(rules.classMask & option.mask)) continue;
            if (!classes.empty()) classes += ", ";
            classes += option.name;
        }
        append(detailed ? std::string_view{classes} : Label("Class", "Clase", "Classe"));
    }
    if (rules.similarResets) append(detailed ? ResetRange(rules.minimumResets, rules.maximumResets) : "RR");
    if (result.empty()) append(Label("Public", "Pública", "Pública"));
    return result;
}

Rml::String StatusLabel(int status)
{
    const wchar_t* text[] = {L"", I18N::Game::PartyFinderUnavailable, I18N::Game::PartyFinderDenied,
        I18N::Game::PartyFinderFull, I18N::Game::PartyFinderMissing, I18N::Game::PartyFinderRestricted, I18N::Game::PartyFinderBlocked};
    if (status == 7) return Label("Incorrect party PIN.", "PIN de party incorrecto.", "PIN do grupo incorreto.");
    if (status == 8) return Label("You do not meet this party's rules.", "No cumples las reglas de esta party.", "Você não atende às regras deste grupo.");
    if (status == 9) return Label("Join a guild first.", "Únete a un gremio primero.", "Entre em uma guilda primeiro.");
    return StringUtils::WideToNarrow(text[std::clamp(status, 0, 6)]);
}

int SettingsOperation(int action)
{
    switch (action)
    {
    case 9: return 7;
    case 11: return 8;
    case 12: return 9;
    case 13: return 10;
    case 14: return 11;
    default: return action >= 16 ? action - 4 : action;
    }
}

bool IsLegacyAction(int action)
{
    return (action >= 0 && action <= 5) || action == 9 || (action >= 11 && action <= 14) || (action >= 16 && action <= 19);
}
}

CPartyInfoWindow::CPartyInfoWindow()
{
    m_pNewUIMng = NULL;
    m_bParty = false;
    m_iSelectedCharID = -1;
}

CPartyInfoWindow::~CPartyInfoWindow()
{
    Release();
}

bool CPartyInfoWindow::Create(CManager* pNewUIMng)
{
    if (NULL == pNewUIMng)
        return false;

    m_pNewUIMng = pNewUIMng;
    m_pNewUIMng->AddUIObj(mu::ui::window::INTERFACE_PARTY, this);

    LoadImages();

    if (RmlUiRuntime::Instance().IsCreated())
    {
        BuildRmlUi();
    }

    Show(false);

    return true;
}

void CPartyInfoWindow::BindRmlModel(Rml::DataModelConstructor& c, PartyInfoRmlModel& model)
{
    c.Bind("text_px", &model.textPx);

    c.Bind("has_party", &model.hasParty);
    c.Bind("window_title", &model.windowTitle);
    c.Bind("exit_tooltip", &model.exitTooltip);

    c.RegisterArray<std::vector<Rml::String>>();
    auto member = c.RegisterStruct<PartyMemberRow>();
    member.RegisterMember("name", &PartyMemberRow::name);
    member.RegisterMember("map_text", &PartyMemberRow::mapText);
    member.RegisterMember("coord_text", &PartyMemberRow::coordText);
    member.RegisterMember("hp_text", &PartyMemberRow::hpText);
    member.RegisterMember("hp_percent", &PartyMemberRow::hpPercent);
    member.RegisterMember("hp_percent_text", &PartyMemberRow::hpPercentText);
    member.RegisterMember("sd_text", &PartyMemberRow::sdText);
    member.RegisterMember("sd_percent", &PartyMemberRow::sdPercent);
    member.RegisterMember("sd_percent_text", &PartyMemberRow::sdPercentText);
    member.RegisterMember("icon", &PartyMemberRow::icon);
    member.RegisterMember("self", &PartyMemberRow::self);
    member.RegisterMember("level_text", &PartyMemberRow::levelText);
    member.RegisterMember("buffs", &PartyMemberRow::buffs);
    member.RegisterMember("is_leader", &PartyMemberRow::isLeader);
    member.RegisterMember("show_kick", &PartyMemberRow::showKick);
    member.RegisterMember("can_transfer", &PartyMemberRow::canTransfer);
    member.RegisterMember("can_follow", &PartyMemberRow::canFollow);
    member.RegisterMember("following", &PartyMemberRow::following);
    member.RegisterMember("index", &PartyMemberRow::index);
    c.RegisterArray<std::vector<PartyMemberRow>>();
    c.Bind("members", &model.members);

    UI::RmlBridge::BindWindowClose(c, mu::ui::window::INTERFACE_PARTY);
    c.BindEventCallback("party_kick_member",
        [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList& arguments)
        {
            if (arguments.size() == 1)
                RmlClickKickMember(arguments[0].Get<int>(-1));
        });

    auto finder = c.RegisterStruct<FinderRow>();
    finder.RegisterMember("id", &FinderRow::id);
    finder.RegisterMember("leader", &FinderRow::leader);
    finder.RegisterMember("map", &FinderRow::map);
    finder.RegisterMember("slots", &FinderRow::slots);
    finder.RegisterMember("unavailable", &FinderRow::unavailable);
    finder.RegisterMember("access", &FinderRow::access);
    finder.RegisterMember("coord", &FinderRow::coord);
    finder.RegisterMember("icons", &FinderRow::icons);
    c.RegisterArray<std::vector<FinderRow>>();
    c.Bind("finder_parties", &model.finderParties);
    c.Bind("is_leader", &model.isLeader);
    c.Bind("is_public", &model.isPublic);
    c.Bind("auto_accept_party", &model.autoAcceptParty);
    c.Bind("public_option_label", &model.publicOptionLabel);
    c.Bind("follow_option_label", &model.followOptionLabel);
    c.Bind("auto_option_label", &model.autoOptionLabel);
    model.publicOptionLabel = StringUtils::WideToNarrow(I18N::Game::PartyFinderMakePublic);
    model.followOptionLabel = StringUtils::WideToNarrow(I18N::Game::PartyFinderAllowFollow);
    model.autoOptionLabel = StringUtils::WideToNarrow(I18N::Game::PartyFinderAutoAcceptEnable);
    c.Bind("show_buffs", &model.showBuffs);
    c.Bind("block_summon", &model.blockSummon);
    c.Bind("show_buffs_label", &model.showBuffsLabel);
    c.Bind("block_summon_label", &model.blockSummonLabel);
    c.Bind("active_tab", &model.activeTab);
    c.Bind("is_follow_enabled", &model.isFollowEnabled);
    c.Bind("members_tab", &model.membersTab);
    c.Bind("search_tab", &model.searchTab);
    c.Bind("settings_tab", &model.settingsTab);
    c.Bind("leader_only", &model.leaderOnly);
    c.Bind("join_blocked", &model.joinBlocked);
    c.Bind("pass_leader", &model.passLeader);
    c.Bind("no_party", &model.noParty);

    c.Bind("finder_empty", &model.finderEmpty);
    c.Bind("finder_intro", &model.finderIntro);
    c.Bind("finder_help", &model.finderHelp);
    c.Bind("finder_title", &model.finderTitle);
    c.Bind("random_label", &model.randomLabel);
    c.Bind("public_list_label", &model.publicListLabel);
    c.Bind("join_label", &model.joinLabel);
    c.Bind("refresh_label", &model.refreshLabel);
    c.Bind("publish_label", &model.publishLabel);
    c.Bind("travel_label", &model.travelLabel);
    c.Bind("status", &model.status);
    c.Bind("empty_label", &model.emptyLabel);
    c.Bind("page_label", &model.pageLabel);
    model.membersTab = StringUtils::WideToNarrow(I18N::Game::PartyFinderMembersTab);
    model.searchTab = StringUtils::WideToNarrow(I18N::Game::PartyFinderSearchTab);
    model.settingsTab = StringUtils::WideToNarrow(I18N::Game::PartyFinderSettingsTab);
    model.leaderOnly = StringUtils::WideToNarrow(I18N::Game::PartyFinderLeaderOnly);
    model.joinBlocked = StringUtils::WideToNarrow(I18N::Game::PartyFinderJoinBlocked);
    model.passLeader = StringUtils::WideToNarrow(I18N::Game::PartyFinderPassLeader);
    model.noParty = StringUtils::WideToNarrow(I18N::Game::PartyFinderNoParty);
    model.finderIntro = StringUtils::WideToNarrow(I18N::Game::PartyFinderIntro);
    model.finderHelp = StringUtils::WideToNarrow(I18N::Game::PartyFinderListHelp);
    model.finderTitle = StringUtils::WideToNarrow(I18N::Game::PartyFinderTitle);
    model.randomLabel = StringUtils::WideToNarrow(I18N::Game::PartyFinderRandom);
    model.publicListLabel = PartyListingCount(model.listingCount);
    model.joinLabel = StringUtils::WideToNarrow(I18N::Game::PartyFinderJoin);
    model.refreshLabel = StringUtils::WideToNarrow(I18N::Game::PartyFinderRefresh);
    model.publishLabel = StringUtils::WideToNarrow(I18N::Game::PartyFinderPublish);
    model.travelLabel = StringUtils::WideToNarrow(I18N::Game::PartyFinderTravel);
    model.emptyLabel = StringUtils::WideToNarrow(I18N::Game::PartyFinderEmpty);
    BindMarketModel(c, model);
    c.BindEventCallback("finder_action", [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList& args)
    {
        if (args.empty()) return;
        const auto action = args[0].Get<int>(-1);
        if (action == FinderJoin && args.size() == 2)
        {
            JoinParty(args[1].Get<Rml::String>());
            return;
        }
        m_PendingAction = action;
        m_PendingIdentity.clear();
    });
    c.BindEventCallback("party_tab", [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList& args)
    {
        if (args.size() != 1) return;
        m_PartyTab = std::clamp(args[0].Get<int>(0), 0, 2);
        if (m_PartyTab == 2) LoadSettingsDraft();
    });
    c.BindEventCallback("party_leader", [this](Rml::DataModelHandle, Rml::Event& event, const Rml::VariantList& args)
    {
        event.StopPropagation();
        const int index = args.size() == 1 ? args[0].Get<int>(-1) : -1;
        if (!Hero || PartyNumber < 2 || wcscmp(Party[0].Name, Hero->ID) || index <= 0 || index >= PartyNumber) return;
        m_PendingAction = 9;
        m_PendingIdentity = StringUtils::WideToNarrow(Party[index].Name);
    });
    model.windowTitle = Label("Party Finder", "Buscador de Party", "Buscador de Party");
    model.exitTooltip = StringUtils::WideToNarrow(I18N::Game::ClosePartyWindowP);


}

void CPartyInfoWindow::BuildRmlUi()
{
    m_RmlView.Ensure();
}

void CPartyInfoWindow::Release()
{
    UnloadImages();

    m_RmlView.Release();

    if (m_pNewUIMng)
    {
        m_pNewUIMng->RemoveUIObj(this);
        m_pNewUIMng = NULL;
    }
}

void CPartyInfoWindow::OpenningProcess()
{
    m_PartyTab = PartyNumber > 0 ? 0 : 1;
    m_FinderPage = 0;
    CloseCreateDialog();
    LoadSettingsDraft();
    SocketClient->ToGameServer()->SendPartyListRequest();
    m_LastFinderPoll = timeGetTime();
    Network::Paris::PartyFinder::Request(0);
}

void CPartyInfoWindow::ClosingProcess()
{
    CloseCreateDialog();
    m_PendingAction = -1;
    m_PendingFollow = -1;
}

void CPartyInfoWindow::RmlClickKickMember(int index)
{
    if (!Hero || index < 0 || index >= PartyNumber
        || (wcscmp(Party[0].Name, Hero->ID) && wcscmp(Party[index].Name, Hero->ID))) return;

    LeaveParty(index);
}

bool CPartyInfoWindow::UpdateMouseEvent()
{
    return !IsVisible();
}

bool CPartyInfoWindow::UpdateKeyEvent()
{
    if (g_pNewUISystem->IsVisible(mu::ui::window::INTERFACE_PARTY) == true)
    {
        if (mu::ui::window::IsPress(VK_ESCAPE) == true)
        {
            const auto& model = m_RmlView.GetModel();
            if (model.creating || model.editingRules || model.joiningPin)
                CloseCreateDialog();
            else
                g_pNewUISystem->Hide(mu::ui::window::INTERFACE_PARTY);
            PlayBuffer(SOUND_CLICK01);

            return false;
        }
    }

    return true;
}

bool CPartyInfoWindow::Update()
{
    UpdateLayout();
    ProcessFinderAction();
    SetParty(PartyNumber > 0);
    SyncRmlModel();
    FocusPendingPin();
    return true;
}

bool CPartyInfoWindow::Render()
{
    // RmlUi's #panel owns all chrome/text/button rendering now; nothing left to draw natively.
    return true;
}

bool CPartyInfoWindow::LeaveParty(const int iIndex)
{
    if (!gMapManager.IsCursedTemple())
    {
        PlayBuffer(SOUND_CLICK01);
        SocketClient->ToGameServer()->SendPartyPlayerKickRequest(Party[iIndex].Number);
    }

    SetParty(false);

    return true;
}

void CPartyInfoWindow::Show(bool bShow)
{
    BuildRmlUi();
    mu::ui::window::CObject::Show(bShow);
    if (bShow)
    {
        UpdateLayout();
        SyncRmlModel();
    }
    if (m_RmlView.Document())
    {
        if (bShow) m_RmlView.Document()->Show(Rml::ModalFlag::Modal, Rml::FocusFlag::Document);
        else m_RmlView.Document()->Hide();
    }
}

void CPartyInfoWindow::SetParty(bool bParty)
{
    m_bParty = bParty;
}

float CPartyInfoWindow::GetLayerDepth()
{
    return 62.4f;
}

void CPartyInfoWindow::SyncRmlModel()
{
    if (!m_RmlView.Document())
        return;

    if (!IsVisible()) return;
    SyncFinderModel();
    auto& model = m_RmlView.GetModel();

    UI::RmlBridge::SyncNativeTextSize(m_RmlView.Binder());

    if (model.hasParty != m_bParty)
    {
        model.hasParty = m_bParty;
        m_RmlView.MarkDirty("has_party");
    }

    if (!m_bParty || !Hero)
    {
        m_LastMemberPaint = 0;
        if (!model.members.empty())
        {
            model.members.clear();
            for (const char* key : {"members", "party_free_slots", "party_free_label"})
                m_RmlView.MarkDirty(key);
        }
        return;
    }

    if (m_PartyTab != 0) return;
    const auto now = timeGetTime();
    if (m_LastMemberPaint && now - m_LastMemberPaint < MemberPaintInterval) return;
    m_LastMemberPaint = now;
    std::vector<PartyMemberRow> members;
    const int count = std::clamp(PartyNumber, 0, MaximumPartySize);
    members.reserve(count);
    for (int i = 0; i < count; ++i)
        members.push_back(BuildMemberRow(i, model.isLeader));

    model.members = std::move(members);
    for (const char* key : {"members", "party_free_slots", "party_free_label"})
        m_RmlView.MarkDirty(key);
}

CPartyInfoWindow::PartyMemberRow CPartyInfoWindow::BuildMemberRow(int index, bool isLeader) const
{
    auto& member = Party[index];
    PartyMemberRow row;
    row.index = index;
    row.name = StringUtils::WideToNarrow(member.Name);
    row.self = wcscmp(member.Name, Hero->ID) == 0;
    row.mapText = StringUtils::WideToNarrow(gMapManager.GetMapName(row.self ? gMapManager.WorldActive : member.Map));
    row.isLeader = index == 0;
    row.canTransfer = index > 0 && isLeader;
    row.showKick = isLeader || row.self;
    row.canFollow = CanFollowMember(index);
    row.following = row.canFollow && GameLogic::Social::PartyFollow::IsFollowing(member.Name);

    row.coordText = std::to_string(row.self ? Hero->PositionX : member.x) + ", "
        + std::to_string(row.self ? Hero->PositionY : member.y);
    row.hpPercent = member.maxHP > 0 ? Percent(member.currHP, member.maxHP) : Percent(member.stepHP, VitalSteps);
    if (member.maxHP > 0)
        row.hpText = std::to_string(member.currHP) + " / " + std::to_string(member.maxHP);
    bool shieldKnown = false;
    row.sdText = "—";
    row.icon = "none";
    const auto* status = Network::Paris::PartyFinder::FindMember(row.name);
    if (status)
    {
        if (status->maximumHealth > 0)
        {
            row.hpPercent = Percent(status->health, status->maximumHealth);
            row.hpText = std::to_string(status->health) + " / " + std::to_string(status->maximumHealth);
        }
        if (status->maximumShield > 0)
        {
            row.sdPercent = Percent(status->shield, status->maximumShield);
            row.sdText = std::to_string(status->shield) + " / " + std::to_string(status->maximumShield);
            shieldKnown = true;
        }
        row.icon = ClassArt(status->classMask);
        if (status->level > 0)
            row.levelText = std::string(Label("Level ", "Nivel ", "Nível ")) + std::to_string(status->level)
                + " · " + std::to_string(status->resets) + " RR";
        if (Network::Paris::PartyFinder::Data.showBuffs)
            for (int id : status->buffs)
                row.buffs.push_back("image(atlas" + std::to_string(id < 81 ? 1 : 2) + "-" + std::to_string(id < 81 ? id - 1 : id - 81) + ")");
    }

    const auto* character = row.self ? Hero : g_pPartyManager->GetPartyMemberChar(&member);
    if (character && character->Object.Kind == KIND_PLAYER)
    {
        if (row.icon == "none")
        {
            const auto baseClass = gCharacterManager.GetBaseClass(character->Class);
            if (baseClass >= CLASS_WIZARD && baseClass <= CLASS_RAGEFIGHTER)
                row.icon = ClassArt(1 << baseClass);
        }
        if (!row.self && !shieldKnown && character->Object.Live && character->Object.Visible
            && character->Object.Alpha > 0.f && character->Dead == 0
            && character->ShieldStatus >= 0.f && character->ShieldStatus <= 1.f)
        {
            row.sdPercent = character->ShieldStatus * 100.f;
            shieldKnown = true;
        }
    }
    if (row.self && CharacterAttribute)
    {
        using UI::HUD::MakeResourceGauge;
        const auto health = MakeResourceGauge(CharacterAttribute->Life, CharacterAttribute->LifeMax);
        const DWORD maximumShield = CharacterAttribute->ShieldMax > 0 ? CharacterAttribute->ShieldMax
            : (gCharacterManager.IsMasterLevel(Hero->Class) ? Master_Level_Data.wMaxShield : 0);
        const auto shield = MakeResourceGauge(CharacterAttribute->Shield, maximumShield);
        if (health.maximum > 0)
        {
            row.hpPercent = health.fraction * 100.f;
            row.hpText = std::to_string(health.current) + " / " + std::to_string(health.maximum);
        }
        if (shield.maximum > 0)
        {
            row.sdPercent = shield.fraction * 100.f;
            row.sdText = std::to_string(shield.current) + " / " + std::to_string(shield.maximum);
            shieldKnown = true;
        }
        if (row.levelText.empty())
            row.levelText = std::string(Label("Level ", "Nivel ", "Nível ")) + std::to_string(CharacterAttribute->Level);
    }

    row.hpPercentText = PercentageText(row.hpPercent);
    row.sdPercentText = shieldKnown ? PercentageText(row.sdPercent) : "—";
    if (row.hpText.empty()) row.hpText = row.hpPercentText;
    if (shieldKnown && row.sdText == "—") row.sdText = row.sdPercentText;
    return row;
}

void CPartyInfoWindow::LoadImages()
{
    LoadBitmap(L"Interface\\newui_msgbox_back.jpg", IMAGE_PARTY_BASE_WINDOW_BACK, GL_LINEAR);
    LoadBitmap(L"Interface\\newui_item_back01.tga", IMAGE_PARTY_BASE_WINDOW_TOP, GL_LINEAR);
    LoadBitmap(L"Interface\\newui_item_back02-L.tga", IMAGE_PARTY_BASE_WINDOW_LEFT, GL_LINEAR);
    LoadBitmap(L"Interface\\newui_item_back02-R.tga", IMAGE_PARTY_BASE_WINDOW_RIGHT, GL_LINEAR);
    LoadBitmap(L"Interface\\newui_item_back03.tga", IMAGE_PARTY_BASE_WINDOW_BOTTOM, GL_LINEAR);
    LoadBitmap(L"Interface\\newui_exit_00.tga", IMAGE_PARTY_BASE_WINDOW_BTN_EXIT, GL_LINEAR);		// Exit Button

    LoadBitmap(L"Interface\\newui_item_table01(L).tga", IMAGE_PARTY_TABLE_TOP_LEFT);
    LoadBitmap(L"Interface\\newui_item_table01(R).tga", IMAGE_PARTY_TABLE_TOP_RIGHT);
    LoadBitmap(L"Interface\\newui_item_table02(L).tga", IMAGE_PARTY_TABLE_BOTTOM_LEFT);
    LoadBitmap(L"Interface\\newui_item_table02(R).tga", IMAGE_PARTY_TABLE_BOTTOM_RIGHT);
    LoadBitmap(L"Interface\\newui_item_table03(Up).tga", IMAGE_PARTY_TABLE_TOP_PIXEL);
    LoadBitmap(L"Interface\\newui_item_table03(Dw).tga", IMAGE_PARTY_TABLE_BOTTOM_PIXEL);
    LoadBitmap(L"Interface\\newui_item_table03(L).tga", IMAGE_PARTY_TABLE_LEFT_PIXEL);
    LoadBitmap(L"Interface\\newui_item_table03(R).tga", IMAGE_PARTY_TABLE_RIGHT_PIXEL);

    LoadBitmap(L"Interface\\newui_party_lifebar01.jpg", IMAGE_PARTY_HPBAR_BACK, GL_LINEAR);
    LoadBitmap(L"Interface\\newui_party_lifebar02.jpg", IMAGE_PARTY_HPBAR, GL_LINEAR);
    LoadBitmap(L"Interface\\newui_party_flag.tga", IMAGE_PARTY_FLAG, GL_LINEAR);
    LoadBitmap(L"Interface\\newui_party_x.tga", IMAGE_PARTY_EXIT, GL_LINEAR);
}

void CPartyInfoWindow::UnloadImages()
{
    DeleteBitmap(IMAGE_PARTY_BASE_WINDOW_BACK);
    DeleteBitmap(IMAGE_PARTY_BASE_WINDOW_TOP);
    DeleteBitmap(IMAGE_PARTY_BASE_WINDOW_LEFT);
    DeleteBitmap(IMAGE_PARTY_BASE_WINDOW_RIGHT);
    DeleteBitmap(IMAGE_PARTY_BASE_WINDOW_BOTTOM);
    DeleteBitmap(IMAGE_PARTY_BASE_WINDOW_BTN_EXIT);

    DeleteBitmap(IMAGE_PARTY_TABLE_RIGHT_PIXEL);
    DeleteBitmap(IMAGE_PARTY_TABLE_LEFT_PIXEL);
    DeleteBitmap(IMAGE_PARTY_TABLE_BOTTOM_PIXEL);
    DeleteBitmap(IMAGE_PARTY_TABLE_TOP_PIXEL);
    DeleteBitmap(IMAGE_PARTY_TABLE_BOTTOM_RIGHT);
    DeleteBitmap(IMAGE_PARTY_TABLE_BOTTOM_LEFT);
    DeleteBitmap(IMAGE_PARTY_TABLE_TOP_RIGHT);
    DeleteBitmap(IMAGE_PARTY_TABLE_TOP_LEFT);

    DeleteBitmap(IMAGE_PARTY_HPBAR_BACK);
    DeleteBitmap(IMAGE_PARTY_HPBAR);
    DeleteBitmap(IMAGE_PARTY_FLAG);
    DeleteBitmap(IMAGE_PARTY_EXIT);
}

void CPartyInfoWindow::BindMarketModel(Rml::DataModelConstructor& c, PartyInfoRmlModel& model)
{
    const struct { const char* key; const char* en; const char* es; const char* pt; } labels[] = {
        {"party_members_title", "My party", "Mi party", "Meu grupo"},
        {"party_settings_title", "Party settings", "Ajustes de party", "Configurações do grupo"},
        {"party_follow_leader", "Follow leader", "Seguir líder", "Seguir líder"},
        {"party_follow_companion", "Follow companion", "Seguir compañero", "Seguir companheiro"},
        {"party_stop_follow", "Stop following", "Dejar de seguir", "Parar de seguir"},
        {"party_person", "Character", "Personaje", "Personagem"},
        {"party_location", "Location", "Ubicación", "Localização"},
        {"party_vitals", "Life and SD", "Vida y SD", "Vida e SD"},
        {"party_life", "Life", "Vida", "Vida"},
        {"party_access", "Access", "Acceso", "Acesso"},
        {"party_lead", "Leader", "Líder", "Líder"},
        {"party_self", "You", "Tú", "Você"},
        {"party_remove", "Remove", "Expulsar", "Expulsar"},
        {"party_leave", "Leave party", "Salir de la party", "Sair do grupo"},
        {"party_query_hint", "Search leader or map", "Buscar por líder o mapa", "Buscar líder ou mapa"},
        {"party_maps", "Accessible maps", "Mapas accesibles", "Mapas acessíveis"},
        {"party_hide_pin", "Hide PIN parties", "Ocultar con PIN", "Ocultar com PIN"},
        {"party_group_settings", "Group settings", "Ajustes del grupo", "Configurações do grupo"},
        {"party_personal_settings", "Personal preferences", "Preferencias personales", "Preferências pessoais"},
        {"party_follow_setting", "Allow following the leader", "Permitir que sigan al líder", "Permitir seguir o líder"},
        {"party_accept_setting", "Automatically accept direct requests", "Autoaceptar solicitudes directas", "Aceitar pedidos diretos automaticamente"},
        {"party_public_setting", "Public visibility", "Visibilidad pública", "Visibilidade pública"},
        {"party_save", "Save", "Guardar", "Salvar"},
        {"party_create", "Create party", "Crear party", "Criar grupo"},
        {"party_publish", "Publish party", "Publicar party", "Publicar grupo"},
        {"party_view_members", "View my party", "Ver mi party", "Ver meu grupo"},
        {"party_create_intro", "Your party will appear in the finder.", "Tu party aparecerá en el buscador.", "Seu grupo aparecerá no buscador."},
        {"party_create_access", "Who can join", "Quién puede unirse", "Quem pode entrar"},
        {"party_pin", "Require PIN", "Pedir PIN", "Exigir PIN"},
        {"party_pin_label", "Party PIN", "PIN de la party", "PIN do grupo"},
        {"party_show_pin", "Show PIN", "Mostrar PIN", "Mostrar PIN"},
        {"party_hide_pin_text", "Hide PIN", "Ocultar PIN", "Ocultar PIN"},
        {"party_guild", "Only my guild", "Solo mi gremio", "Só minha guilda"},
        {"party_classes", "Allowed classes", "Clases permitidas", "Classes permitidas"},
        {"party_all_classes_label", "All", "Todas", "Todas"},
        {"party_similar", "Similar resets (±2 RR)", "Resets similares (±2 RR)", "Resets semelhantes (±2 RR)"},
        {"party_edit_access", "Entry rules", "Reglas de ingreso", "Regras de entrada"},
        {"party_rules_public_only", "Publish your party to set entry rules.", "Publica la party para configurar el ingreso.",
            "Publique o grupo para configurar a entrada."},
        {"party_keep_pin_hint", "Blank keeps the PIN", "Vacío conserva el PIN", "Vazio mantém o PIN"},
        {"party_preview", "Listing preview", "Anuncio en el buscador", "Prévia do anúncio"},
        {"party_join_pin", "Join with PIN", "Unirme con PIN", "Entrar com PIN"},
        {"party_rules_unavailable", "This server supports public parties without extra rules.",
            "Este servidor admite parties públicas sin reglas adicionales.", "Este servidor permite grupos públicos sem regras adicionais."},
        {"party_cancel", "Cancel", "Cancelar", "Cancelar"},
        {"party_public", "Public", "Pública", "Pública"},
        {"party_private", "Private", "Privada", "Privada"},
        {"party_server", "Server", "Servidor", "Servidor"},
        {"party_same_server", "Current", "Actual", "Atual"},
    };
    for (const auto& label : labels)
        c.BindFunc(label.key, [label](Rml::Variant& value) { value = Rml::String(Label(label.en, label.es, label.pt)); });

    auto partyClass = c.RegisterStruct<ClassOption>();
    partyClass.RegisterMember("mask", &ClassOption::mask);
    partyClass.RegisterMember("name", &ClassOption::name);
    partyClass.RegisterMember("icon", &ClassOption::icon);
    partyClass.RegisterMember("portrait", &ClassOption::portrait);
    partyClass.RegisterMember("selected", &ClassOption::selected);
    partyClass.RegisterMember("allowed", &ClassOption::allowed);
    c.RegisterArray<std::vector<ClassOption>>();
    if (model.classes.empty())
        for (const auto& option : PartyClasses)
        {
            const auto portrait = ClassArt(option.mask);
            model.classes.push_back({option.mask, option.name, portrait, portrait, false, true});
        }

    c.Bind("party_classes_list", &model.classes);
    c.Bind("party_member_count", &model.memberCount);
    c.BindFunc("party_creation_count", [](Rml::Variant& value) { value = MemberCount(1); });
    c.BindFunc("party_can_publish", [](Rml::Variant& value) { value = CanPublishPrivateParty(); });
    c.BindFunc("party_free_slots", [&model](Rml::Variant& value)
    {
        value = std::max(0, MaximumPartySize - static_cast<int>(model.members.size()));
    });
    c.BindFunc("party_free_label", [&model](Rml::Variant& value)
    {
        const int slots = std::max(0, MaximumPartySize - static_cast<int>(model.members.size()));
        if (slots == 0)
        {
            value = Rml::String(Label("Party full", "Grupo completo", "Grupo completo"));
            return;
        }
        value = std::to_string(slots) + " " + (slots == 1
            ? Label("open slot", "cupo libre", "vaga livre")
            : Label("open slots", "cupos libres", "vagas livres"));
    });
    c.Bind("party_following", &model.following);
    c.Bind("party_query", &model.query);
    c.Bind("party_hide_pin_value", &model.hidePin);
    c.Bind("party_accessible_value", &model.accessible);
    c.Bind("party_map_access_available", &model.mapAccessAvailable);
    c.Bind("party_rules_available", &model.rulesAvailable);
    c.Bind("party_previous", &model.previous);
    c.Bind("party_next", &model.next);
    c.Bind("party_creating", &model.creating);
    c.Bind("party_editing_rules", &model.editingRules);
    c.Bind("party_can_edit_rules", &model.canEditRules);
    c.Bind("party_has_guild", &model.hasGuild);
    c.Bind("party_guild_name", &model.guildName);
    c.Bind("party_reset_range", &model.resetRange);
    c.Bind("party_published_access", &model.publishedAccess);
    c.BindFunc("party_keep_pin", [this, &model](Rml::Variant& value)
    {
        value = model.keepingPin && (model.editingRules
            || SameAdmissionRules(DraftRules(), Network::Paris::PartyFinder::Data.ownRules));
    });
    c.Bind("party_joining_pin", &model.joiningPin);
    c.Bind("party_pin_required", &model.pinRequired);
    c.Bind("party_guild_only", &model.guildOnly);
    c.Bind("party_all_classes", &model.allClasses);
    c.Bind("party_similar_resets", &model.similarResets);
    c.Bind("party_pin_input", &model.pin);
    c.Bind("party_pin_visible", &model.pinVisible);
    c.Bind("party_modal_error", &model.error);
    c.Bind("party_access_preview", &model.accessPreview);
    c.Bind("party_zone_preview", &model.zonePreview);
    c.Bind("party_pending_leader", &model.pendingLeader);
    c.Bind("party_draft_public", &model.draftPublic);
    c.Bind("party_draft_follow", &model.draftFollow);
    c.Bind("party_draft_auto", &model.draftAuto);
    c.Bind("party_draft_buffs", &model.draftBuffs);
    c.Bind("party_draft_block", &model.draftBlock);

    c.BindEventCallback("party_follow_action", [this](Rml::DataModelHandle, Rml::Event& event, const Rml::VariantList&)
    {
        event.StopPropagation();
        if (CanFollowMember(0)) m_PendingFollow = 0;
    });
    c.BindEventCallback("party_follow_member", [this](Rml::DataModelHandle, Rml::Event& event, const Rml::VariantList& args)
    {
        event.StopPropagation();
        const int index = args.size() == 1 ? args[0].Get<int>(-1) : -1;
        if (CanFollowMember(index)) m_PendingFollow = index;
    });
    c.BindEventCallback("party_query_update", [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList&)
    { m_FinderPage = 0; });
    c.BindEventCallback("party_filter", [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList& args)
    {
        if (args.size() != 1) return;
        auto& model = m_RmlView.GetModel();
        if (args[0].Get<int>() == 0) model.accessible = !model.accessible;
        else model.hidePin = !model.hidePin;
        m_FinderPage = 0;
    });
    c.BindEventCallback("party_new", [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList&)
    { OpenAccessEditor(false); });
    c.BindEventCallback("party_edit_rules", [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList&)
    { OpenAccessEditor(true); });
    c.BindEventCallback("party_access_rule", [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList& args)
    { if (args.size() == 1) ToggleAccessRule(args[0].Get<int>(-1)); });
    c.BindEventCallback("party_toggle_class", [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList& args)
    { if (args.size() == 1) ToggleAllowedClass(args[0].Get<int>(-1)); });
    c.BindEventCallback("party_cancel_access", [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList&)
    { CloseCreateDialog(); });
    c.BindEventCallback("party_submit_access", [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList&)
    { SubmitAccessDialog(); });
    c.BindEventCallback("party_toggle_pin_visibility", [this](Rml::DataModelHandle, Rml::Event& event, const Rml::VariantList&)
    {
        event.StopPropagation();
        TogglePinVisibility();
    });
    c.BindEventCallback("party_draft", [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList& args)
    {
        if (args.size() != 1 || m_SettingsRequest || !m_SettingsQueue.empty()) return;
        auto& model = m_RmlView.GetModel();
        const int field = args[0].Get<int>(-1);
        if (field < 0 || field > 4 || (field <= 2 && !model.isLeader)) return;
        bool* choices[] = {&model.draftPublic, &model.draftFollow, &model.draftAuto, &model.draftBuffs, &model.draftBlock};
        *choices[field] = !*choices[field];
        m_SettingsDirty = true;
    });
    c.BindEventCallback("party_save_settings", [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList&)
    { SaveSettings(); });
}

void CPartyInfoWindow::UpdateLayout()
{
    auto* document = m_RmlView.Document();
    auto* panel = document ? document->GetElementById("panel") : nullptr;
    const auto* context = document ? document->GetContext() : nullptr;
    if (!IsVisible() || !panel || !context) return;
    const auto size = context->GetDimensions();
    const auto ratio = context->GetDensityIndependentPixelRatio();
    if (size.x <= 0 || size.y <= 0 || ratio <= 0.f || (m_LayoutDimensions == size && m_LayoutRatio == ratio))
        return;
    const float availableHeight = size.y * HeightAboveHud;
    const float scale = std::min({MaximumMarketScale, MarketCoverage * size.x / MarketWidth, MarketCoverage * availableHeight / MarketHeight});
    panel->SetProperty("top", std::to_string((availableHeight - MarketHeight * scale) * .5f) + "px");
    panel->SetProperty("transform", "translateX(-50%) scale(" + std::to_string(scale / ratio) + ")");
    m_LayoutDimensions = size;
    m_LayoutRatio = ratio;
}

void CPartyInfoWindow::OpenAccessEditor(bool editing)
{
    using namespace Network::Paris::PartyFinder;
    auto& model = m_RmlView.GetModel();
    if ((editing && !model.canEditRules) || (!editing && PartyNumber > 0 && !CanPublishPrivateParty())) return;
    CloseCreateDialog();

    const Rules rules = editing || PartyNumber > 0 ? Network::Paris::PartyFinder::Data.ownRules : Rules{};
    model.creating = !editing;
    model.editingRules = editing;
    model.keepingPin = rules.requiresPin;
    model.pinRequired = rules.requiresPin;
    model.guildOnly = rules.guildOnly;
    model.similarResets = rules.similarResets;
    const int selected = rules.classMask == AllClassesMask ? 0 : rules.classMask;
    for (auto& option : model.classes)
        option.selected = (selected & option.mask) != 0;

    model.hasGuild = HasPartyGuild();
    model.guildName = model.hasGuild ? StringUtils::WideToNarrow(GuildMark[Hero->GuildMarkIndex].GuildName) : "";
    if (model.guildName.empty())
        model.guildName = model.hasGuild ? Label("Current guild", "Gremio actual", "Guilda atual")
            : Label("No guild", "Sin gremio", "Sem guilda");
    model.zonePreview = StringUtils::WideToNarrow(gMapManager.GetMapName(gMapManager.WorldActive));
    for (const char* key : {"party_creating", "party_editing_rules", "party_keep_pin", "party_has_guild", "party_guild_name", "party_zone_preview"})
        m_RmlView.MarkDirty(key);
    SyncCreatePreview();
}

void CPartyInfoWindow::ToggleAccessRule(int rule)
{
    auto& model = m_RmlView.GetModel();
    if ((!model.creating && !model.editingRules) || !model.rulesAvailable || m_AccessRequest) return;
    switch (rule)
    {
    case 0:
        model.pinRequired = !model.pinRequired;
        model.pin.clear();
        model.pinVisible = false;
        m_PinFocusPending = false;
        m_RmlView.MarkDirty("party_pin_visible");
        break;
    case 1:
        if (!model.guildOnly && !HasPartyGuild()) return;
        model.guildOnly = !model.guildOnly;
        break;
    case 3: model.similarResets = !model.similarResets; break;
    default: return;
    }
    SyncCreatePreview();
}

void CPartyInfoWindow::ToggleAllowedClass(int mask)
{
    auto& model = m_RmlView.GetModel();
    if ((!model.creating && !model.editingRules) || !model.rulesAvailable || m_AccessRequest) return;
    for (auto& option : model.classes)
    {
        if (mask == 0) option.selected = false;
        else if (option.mask == mask) option.selected = !option.selected;
    }
    if (std::all_of(model.classes.begin(), model.classes.end(), [](const auto& option) { return option.selected; }))
        for (auto& option : model.classes) option.selected = false;
    SyncCreatePreview();
}

Network::Paris::PartyFinder::Rules CPartyInfoWindow::DraftRules() const
{
    const auto& model = m_RmlView.GetModel();
    Network::Paris::PartyFinder::Rules rules;
    rules.requiresPin = model.pinRequired;
    rules.guildOnly = model.guildOnly;
    rules.similarResets = model.similarResets;
    for (const auto& option : model.classes)
        if (option.selected) rules.classMask |= option.mask;
    if (rules.similarResets && CharacterAttribute)
    {
        const std::uint64_t resets = CharacterAttribute->Resets;
        rules.minimumResets = static_cast<int>(resets > SimilarResetDifference ? resets - SimilarResetDifference : 0);
        rules.maximumResets = static_cast<int>(std::min<std::uint64_t>(resets + SimilarResetDifference, std::numeric_limits<int>::max()));
    }
    return rules;
}

void CPartyInfoWindow::SyncCreatePreview()
{
    auto& model = m_RmlView.GetModel();
    const auto rules = DraftRules();
    model.allClasses = rules.classMask == 0;
    model.resetRange = ResetRange(rules.minimumResets, rules.maximumResets);
    model.accessPreview = AccessLabel(rules, true);
    for (const char* key : {"party_pin_required", "party_keep_pin", "party_guild_only", "party_all_classes", "party_similar_resets",
        "party_classes_list", "party_access_preview", "party_reset_range", "party_pin_input"})
        m_RmlView.MarkDirty(key);
}

void CPartyInfoWindow::SyncRuleAvailability()
{
    const auto& state = Network::Paris::PartyFinder::Data;
    auto& model = m_RmlView.GetModel();
    const bool canEdit = model.isLeader && model.isPublic && state.supportsRuleUpdates;
    if (model.canEditRules != canEdit)
    {
        model.canEditRules = canEdit;
        m_RmlView.MarkDirty("party_can_edit_rules");
    }
    if (state.request != m_LastFinderResponse)
    {
        model.publishedAccess = AccessLabel(state.ownRules, true);
        for (auto& option : model.classes)
            option.allowed = state.ownRules.classMask == 0 || (state.ownRules.classMask & option.mask) != 0;
        m_RmlView.MarkDirty("party_published_access");
        m_RmlView.MarkDirty("party_classes_list");
    }
}

void CPartyInfoWindow::LoadSettingsDraft()
{
    const auto& state = Network::Paris::PartyFinder::Data;
    auto& model = m_RmlView.GetModel();
    model.draftPublic = state.isPublic;
    model.draftFollow = state.followEnabled;
    model.draftAuto = state.autoAcceptParty;
    model.draftBuffs = state.showBuffs;
    model.draftBlock = state.blockSummon;
    m_SettingsDirty = false;
}

void CPartyInfoWindow::SaveSettings()
{
    if (m_SettingsRequest || !m_SettingsQueue.empty() || !Network::Paris::PartyFinder::Received) return;
    const auto& state = Network::Paris::PartyFinder::Data;
    const auto& model = m_RmlView.GetModel();
    if (model.isLeader)
    {
        if (model.draftPublic != state.isPublic) m_SettingsQueue.push_back(model.draftPublic ? MercadoOpen : MercadoPrivate);
        if (model.draftFollow != state.followEnabled) m_SettingsQueue.push_back(model.draftFollow ? 11 : 12);
        if (model.draftAuto != state.autoAcceptParty) m_SettingsQueue.push_back(model.draftAuto ? 13 : 14);
    }
    if (model.draftBuffs != state.showBuffs) m_SettingsQueue.push_back(model.draftBuffs ? 18 : 19);
    if (model.draftBlock != state.blockSummon) m_SettingsQueue.push_back(model.draftBlock ? 16 : 17);
    m_SettingsDirty = !m_SettingsQueue.empty();
}

bool CPartyInfoWindow::ProcessSettingsQueue(unsigned long now)
{
    using namespace Network::Paris::PartyFinder;
    const bool awaitingAck = m_SettingsRequest != 0;
    if (awaitingAck)
    {
        const auto status = WriteStatus(m_SettingsRequest);
        if (!status && now - m_LastFinderActionSent < AccessTimeout) return true;
        m_SettingsRequest = 0;
        if (!status || *status != 0)
        {
            m_SettingsQueue.clear();
            auto& model = m_RmlView.GetModel();
            model.status = status ? StatusLabel(*status) : Label("The server did not respond.", "El servidor no respondió.", "O servidor não respondeu.");
            m_RmlView.MarkDirty("status");
        }
    }
    if (m_SettingsQueue.empty())
    {
        if (awaitingAck) LoadSettingsDraft();
        return false;
    }
    if (m_LastFinderActionSent && now - m_LastFinderActionSent < FinderActionInterval) return true;
    const int action = m_SettingsQueue.front();
    m_SettingsQueue.pop_front();
    const bool leaderOnly = action == MercadoOpen || action == MercadoPrivate || (action >= 11 && action <= 14);
    if (!leaderOnly || (Hero && PartyNumber > 0 && !wcscmp(Party[0].Name, Hero->ID)))
    {
        m_LastFinderActionSent = m_LastFinderPoll = now;
        m_SettingsRequest = Request(static_cast<std::uint8_t>(SettingsOperation(action)));
    }
    if (!m_SettingsRequest && m_SettingsQueue.empty()) LoadSettingsDraft();
    return true;
}

void CPartyInfoWindow::CloseCreateDialog()
{
    auto& model = m_RmlView.GetModel();
    model.creating = model.editingRules = model.joiningPin = false;
    model.error.clear();
    model.pin.clear();
    model.pinVisible = false;
    m_PinFocusPending = false;
    m_PinIdentity.clear();
    m_AccessRequest = 0;
    m_AccessSubmitPending = false;
    for (const char* key : {"party_creating", "party_editing_rules", "party_joining_pin", "party_pin_input",
        "party_pin_visible", "party_modal_error"})
        m_RmlView.MarkDirty(key);
}

void CPartyInfoWindow::TogglePinVisibility()
{
    auto& model = m_RmlView.GetModel();
    if (!IsVisible() || (!model.joiningPin && (!(model.creating || model.editingRules) || !model.pinRequired)))
        return;

    model.pinVisible = !model.pinVisible;
    m_RmlView.MarkDirty("party_pin_visible");
    m_PinFocusPending = true;
}

void CPartyInfoWindow::FocusPendingPin()
{
    if (!m_PinFocusPending || !IsVisible() || !m_RmlView.Document())
        return;

    const auto& model = m_RmlView.GetModel();
    const char* id = model.joiningPin
        ? (model.pinVisible ? "party-join-pin-visible" : "party-join-pin-masked")
        : (model.pinVisible ? "party-rules-pin-visible" : "party-rules-pin-masked");
    auto* field = m_RmlView.Document()->GetElementById(id);
    if (field && field->IsVisible() && field->Focus())
        m_PinFocusPending = false;
}

void CPartyInfoWindow::JoinParty(const Rml::String& identity)
{
    using namespace Network::Paris::PartyFinder;
    if (PartyNumber > 0) return;
    auto entry = std::find_if(Listings.begin(), Listings.end(), [&identity](const auto& row) { return row.id == identity; });
    if (entry == Listings.end() || entry->members >= entry->capacity) return;
    if (entry->rules.requiresPin && Network::Paris::PartyFinder::Data.supportsRules)
    {
        CloseCreateDialog();
        auto& model = m_RmlView.GetModel();
        m_PinIdentity = identity;
        model.joiningPin = true;
        model.pendingLeader = entry->leader;
        m_RmlView.MarkDirty("party_joining_pin");
        m_RmlView.MarkDirty("party_pending_leader");
        return;
    }
    m_PendingAction = FinderJoin;
    m_PendingIdentity = identity;
}

void CPartyInfoWindow::SubmitAccessDialog()
{
    using namespace Network::Paris::PartyFinder;
    auto& model = m_RmlView.GetModel();
    if (m_AccessRequest) return;
    const bool validCreate = model.creating && (PartyNumber == 0 || CanPublishPrivateParty());
    const bool validEdit = model.editingRules && model.canEditRules;
    const bool validJoin = model.joiningPin && PartyNumber == 0;
    if (!validCreate && !validEdit && !validJoin)
    {
        m_AccessSubmitPending = false;
        CloseCreateDialog();
        return;
    }
    const unsigned long now = timeGetTime();
    if (m_SettingsRequest || !m_SettingsQueue.empty()
        || (m_LastFinderActionSent && now - m_LastFinderActionSent < FinderActionInterval))
    {
        m_AccessSubmitPending = true;
        return;
    }
    m_AccessSubmitPending = false;

    const Rules rules = !model.joiningPin && model.rulesAvailable ? DraftRules() : Rules{};
    const bool preservePublication = model.creating && PartyNumber > 0 && model.pin.empty()
        && SameAdmissionRules(rules, Network::Paris::PartyFinder::Data.ownRules);
    const bool reusePin = model.keepingPin && model.pin.empty() && (model.editingRules || preservePublication);
    if ((rules.requiresPin || model.joiningPin) && !reusePin && !ValidPin(model.pin))
        model.error = Label("Enter a four-digit PIN.", "Escribe un PIN de cuatro dígitos.", "Digite um PIN de quatro números.");
    else if (rules.guildOnly && !HasPartyGuild())
        model.error = StatusLabel(9);
    else
    {
        model.error.clear();
        if (model.joiningPin) m_AccessRequest = JoinWithPin(m_PinIdentity, model.pin);
        else if (!model.rulesAvailable || preservePublication) m_AccessRequest = Request(MercadoOpen);
        else
        {
            const auto pin = rules.requiresPin ? std::string_view(model.pin) : std::string_view{};
            m_AccessRequest = model.editingRules ? UpdateRules(rules, pin) : RequestRules(rules, pin);
        }
        if (!m_AccessRequest)
            model.error = Label("Party Finder is unavailable.", "El Buscador de Party no está disponible.", "O buscador não está disponível.");
        else m_LastFinderActionSent = m_LastFinderPoll = now;
    }
    m_RmlView.MarkDirty("party_modal_error");
}

void CPartyInfoWindow::ProcessFinderAction()
{
    using namespace Network::Paris::PartyFinder;
    if (m_PendingFollow >= 0)
    {
        if (CanFollowMember(m_PendingFollow)) GameLogic::Social::PartyFollow::Toggle(m_PendingFollow);
        m_PendingFollow = -1;
        m_LastMemberPaint = 0;
    }

    const auto now = timeGetTime();
    if (m_AccessRequest)
    {
        if (const auto status = WriteStatus(m_AccessRequest))
        {
            if (*status == 0)
            {
                if (!m_RmlView.GetModel().editingRules) m_PartyTab = 0;
                CloseCreateDialog();
            }
            else
            {
                m_RmlView.GetModel().error = StatusLabel(*status);
                m_RmlView.MarkDirty("party_modal_error");
                m_AccessRequest = 0;
            }
        }
        else if (now - m_LastFinderActionSent >= AccessTimeout)
        {
            m_RmlView.GetModel().error = Label("The server did not respond.", "El servidor no respondió.", "O servidor não respondeu.");
            m_RmlView.MarkDirty("party_modal_error");
            m_AccessRequest = 0;
        }
        return;
    }
    if (m_PendingAction == FinderPrevious || m_PendingAction == FinderNext)
    {
        m_FinderPage = std::max(0, m_FinderPage + (m_PendingAction == FinderPrevious ? -1 : 1));
        m_PendingAction = -1;
    }
    if (ProcessSettingsQueue(now)) return;
    if (m_AccessSubmitPending)
    {
        SubmitAccessDialog();
        return;
    }
    if (IsLegacyAction(m_PendingAction))
    {
        const int action = m_PendingAction;
        const bool leaderOnly = action == MercadoOpen || action == MercadoPrivate || (action >= 11 && action <= 14);
        const bool unavailable = (PartyNumber > 0 && (action == FinderJoin || action == 4))
            || (leaderOnly && PartyNumber > 0 && (!Hero || wcscmp(Party[0].Name, Hero->ID)));
        if (!unavailable && m_LastFinderActionSent && now - m_LastFinderActionSent < FinderActionInterval) return;
        if (!unavailable)
        {
            m_LastFinderActionSent = m_LastFinderPoll = now;
            Request(static_cast<std::uint8_t>(SettingsOperation(action)), m_PendingIdentity);
        }
        m_PendingAction = -1;
        m_PendingIdentity.clear();
    }
    if (IsVisible() && now - m_LastFinderPoll >= FinderPollInterval)
    {
        m_LastFinderPoll = now;
        Request(0);
    }
}

void CPartyInfoWindow::SyncFinderModel()
{
    using namespace Network::Paris::PartyFinder;
    const auto& snapshot = Network::Paris::PartyFinder::Data;
    auto& model = m_RmlView.GetModel();
    model.isLeader = Hero && PartyNumber > 0 && !wcscmp(Party[0].Name, Hero->ID);
    model.isPublic = Received && snapshot.isPublic;
    model.activeTab = m_PartyTab;
    model.isFollowEnabled = snapshot.followEnabled;
    model.following = PartyNumber > 0 && GameLogic::Social::PartyFollow::IsFollowing(Party[0].Name);
    model.autoAcceptParty = snapshot.autoAcceptParty;
    model.showBuffs = snapshot.showBuffs;
    model.blockSummon = snapshot.blockSummon;
    model.rulesAvailable = snapshot.supportsRules;
    SyncRuleAvailability();
    model.memberCount = MemberCount(PartyNumber);
    model.showBuffsLabel = StringUtils::WideToNarrow(I18N::Game::PartyFinderShowBuffs);
    model.blockSummonLabel = StringUtils::WideToNarrow(I18N::Game::PartyFinderBlockSummon);
    if (!m_SettingsDirty && m_SettingsQueue.empty() && !m_SettingsRequest && m_PendingAction < 0) LoadSettingsDraft();

    if (m_PartyTab == 1) RebuildFinderRows();
    if (!Received) model.status = StringUtils::WideToNarrow(I18N::Game::PartyFinderWaiting);
    else if (snapshot.request != m_LastFinderResponse)
    {
        m_LastFinderResponse = snapshot.request;
        model.status = StatusLabel(snapshot.status);
    }
    for (const char* key : {"show_buffs_label", "block_summon_label", "active_tab", "is_leader", "is_public",
        "status", "party_member_count", "party_can_publish", "party_following", "is_follow_enabled", "party_draft_public",
        "party_draft_follow", "party_draft_auto", "party_draft_buffs", "party_draft_block", "party_rules_available"})
        m_RmlView.MarkDirty(key);
}

void CPartyInfoWindow::RebuildFinderRows()
{
    using namespace Network::Paris::PartyFinder;
    auto& model = m_RmlView.GetModel();
    if (m_LastListRevision == ListRevision && m_LastQuery == model.query && m_LastDrawnPage == m_FinderPage
        && m_LastAccessible == model.accessible && m_LastHidePin == model.hidePin) return;
    m_LastListRevision = ListRevision;
    m_LastQuery = model.query;
    m_LastAccessible = model.accessible;
    m_LastHidePin = model.hidePin;
    const std::string query = SearchKey(model.query);
    std::vector<std::pair<const Entry*, Rml::String>> visible;
    visible.reserve(Listings.size());
    model.mapAccessAvailable = false;
    for (const auto& entry : Listings)
    {
        model.mapAccessAvailable |= entry.canEnterMap.has_value();
        if ((model.hidePin && entry.rules.requiresPin) || (model.accessible && !entry.canEnterMap.value_or(true)))
            continue;
        auto map = StringUtils::WideToNarrow(gMapManager.GetMapName(entry.map));
        if (!query.empty() && SearchKey(entry.leader).find(query) == std::string::npos && SearchKey(map).find(query) == std::string::npos)
            continue;
        visible.emplace_back(&entry, std::move(map));
    }
    model.listingCount = static_cast<int>(visible.size());
    model.publicListLabel = PartyListingCount(model.listingCount);
    const int pages = std::max(1, (model.listingCount + PageSize - 1) / PageSize);
    m_FinderPage = std::clamp(m_FinderPage, 0, pages - 1);
    m_LastDrawnPage = m_FinderPage;
    model.previous = m_FinderPage > 0;
    model.next = m_FinderPage + 1 < pages;
    model.pageLabel = std::to_string(m_FinderPage + 1) + " / " + std::to_string(pages);
    model.finderEmpty = visible.empty();
    model.finderParties.clear();
    const int end = std::min(model.listingCount, (m_FinderPage + 1) * PageSize);
    for (int i = m_FinderPage * PageSize; i < end; ++i)
    {
        const auto& [entry, map] = visible[i];
        auto& row = model.finderParties.emplace_back();
        row.id = entry->id;
        row.leader = entry->leader;
        row.map = map;
        row.slots = std::to_string(entry->members) + "/" + std::to_string(entry->capacity);
        row.access = AccessLabel(entry->rules);
        if (entry->leaderX >= 0 && entry->leaderX <= 255 && entry->leaderY >= 0 && entry->leaderY <= 255)
            row.coord = std::to_string(entry->leaderX) + ", " + std::to_string(entry->leaderY);
        row.unavailable = entry->members >= entry->capacity || !entry->canEnterMap.value_or(true);
        for (int slot = 0; slot < MaximumPartySize; ++slot)
        {
            if (slot >= entry->members) row.icons.emplace_back("none");
            else if (slot < static_cast<int>(entry->memberClasses.size()) && entry->memberClasses[slot] != 0)
                row.icons.push_back(ClassArt(entry->memberClasses[slot]));
            else row.icons.emplace_back("image(party-occupied)");
        }
    }
    for (const char* key : {"party_map_access_available", "party_accessible_value", "party_hide_pin_value",
        "public_list_label", "party_previous", "party_next", "page_label", "finder_empty", "finder_parties"})
        m_RmlView.MarkDirty(key);
}
