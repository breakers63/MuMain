
#include "stdafx.h"
#include "Network/Paris/PartyFinderProtocol.h"
#include "GameLogic/Social/PartyFollow.h"
#include "I18N/All.h"
#include "UI/Chat/Chat.h"

#include "UI/Party/PartyListWindow.h"
#include "UI/Core/WindowSystem.h"
#include "UI/Dialogs/ParisWindowGroup.h"

#include "Engine/Object/ZzzInventory.h"
#include "Character/CharacterManager.h"
#include "GameLogic/Skills/SkillManager.h"
#include "Engine/Object/ZzzInterface.h"
#include "Camera/CameraProjection.h"

#include "Core/Utilities/StringUtils.h"
#include "Render/RmlUi/RmlUiRuntime.h"
#include "UI/HUD/ResourceGauge.h"
#include "UI/Party/PartyListLayout.h"
#include "UI/RmlBridge/RmlDocumentVisibility.h"
#include "UI/RmlBridge/RmlPointer.h"
#include "UI/RmlBridge/RmlNativeTextSize.h"
#include "UI/RmlBridge/RmlTheme.h"
#include "Render/Text/CUIRenderText.h"

#include <RmlUi/Core/ElementDocument.h>
#include <RmlUi/Core/Event.h>

using namespace SEASON3B;
using namespace mu::ui::window;

namespace
{
bool PartyRosterOpen()
{
    return g_pNewUISystem && g_pNewUISystem->IsVisible(INTERFACE_PARTY);
}
}

CPartyListWindow::CPartyListWindow()
{
    m_pNewUIMng = NULL;
    m_bActive = false;
    m_iVal = UI::Party::List::CardSpacing;
    m_iSelectedCharacter = -1;

    for (int i = 0; i < MAX_PARTYS; i++)
    {
        m_iPartyListBGColor[i] = PARTY_LIST_BGCOLOR_DEFAULT;
        m_bPartyMemberoutofSight[i] = false;
    }
}

CPartyListWindow::~CPartyListWindow()
{
    Release();
}

bool CPartyListWindow::Create(CManager* pNewUIMng)
{
    if (NULL == pNewUIMng)
        return false;

    m_pNewUIMng = pNewUIMng;
    m_pNewUIMng->AddUIObj(mu::ui::window::INTERFACE_PARTY_INFO_WINDOW, this);

    BuildRmlUi();

    Show(true);

    return true;
}

void CPartyListWindow::Release()
{

    if (m_pNewUIMng)
    {
        m_pNewUIMng->RemoveUIObj(this);
        m_pNewUIMng = NULL;
    }

    m_RmlView.Release();
}

int CPartyListWindow::GetSelectedCharacter()
{
    if (m_iSelectedCharacter < 0 || m_iSelectedCharacter >= PartyNumber)
        return -1;

    return Party[m_iSelectedCharacter].index;
}

void CPartyListWindow::SetListBGColor()
{
    for (int i = 0; i < PartyNumber; i++)
    {
        m_iPartyListBGColor[i] = PARTY_LIST_BGCOLOR_DEFAULT;

        if (Party[i].index == -1)
        {
            m_iPartyListBGColor[i] = PARTY_LIST_BGCOLOR_RED;
        }

        if (Party[i].index > -1)
        {
            m_iPartyListBGColor[i] = PARTY_LIST_BGCOLOR_GREEN;
        }
    }
}

bool CPartyListWindow::BtnProcess()
{
    m_iSelectedCharacter = -1;

    for (int i = 0; i < PartyNumber; i++)
    {
        // The card under the pointer, from the document's hover (party_hover).
        if (i == m_HoveredCard)
        {
            const int characterIndex = Party[i].index;
            if (characterIndex < 0 || characterIndex >= MAX_CHARACTERS_CLIENT)
                continue;
            m_iSelectedCharacter = i;

            if (SelectedCharacter == -1) {
                CHARACTER* c = &CharactersClient[characterIndex];
                if (c != Hero) {
                    UI::Chat::CreateChat(c->ID, L"", c);
                }
            }

            if (SelectCharacterInPartyList(&Party[i]))
            {
                return true;
            }
        }
    }

    return false;
}

bool CPartyListWindow::UpdateMouseEvent()
{
    if (!m_bActive || PartyRosterOpen())
        return true;

    if (true == BtnProcess())
        return false;

    return !(PartyNumber > 0 && UI::RmlBridge::IsPointerOver(m_RmlView.Document()));
}

bool CPartyListWindow::UpdateKeyEvent()
{
    return true;
}

bool CPartyListWindow::Update()
{
    if (PartyRosterOpen())
    {
        m_PendingFollow = m_PendingLeave = -1;
        m_HoveredCard = m_iSelectedCharacter = -1;
    }
    if (m_PendingFollow >= 0)
    {
        GameLogic::Social::PartyFollow::Toggle(m_PendingFollow);
        m_PendingFollow = -1;
    }
    GameLogic::Social::PartyFollow::Poll();
    if (m_PendingLeave >= 0)
    {
        const int member = m_PendingLeave;
        m_PendingLeave = -1;
        if (member < PartyNumber && CanLeave(member))
            g_pPartyInfoWindow->LeaveParty(member);
    }

    // Before the reset below: Party[].index still holds what last frame's character pass found,
    // which is what the original's Render() read.
    SyncRmlModel();

    if (PartyNumber <= 0)
    {
        m_bActive = false;
        return true;
    }

    m_bActive = true;

    for (int i = 0; i < PartyNumber; i++)
    {
        Party[i].index = -2;
    }

    return true;
}

bool CPartyListWindow::Render()
{
    // Nothing native left: the cards are RmlUi. Kept because CObject requires the override.
    return true;
}

bool CPartyListWindow::CanLeave(int member) const
{
    // The leader may remove anyone; everyone else only themselves.
    return !wcscmp(Party[0].Name, Hero->ID) || !wcscmp(Party[member].Name, Hero->ID);
}

void CPartyListWindow::BindRmlModel(Rml::DataModelConstructor& c, PartyListRmlModel& model)
{
    c.RegisterArray<std::vector<Rml::String>>();
    auto card = c.RegisterStruct<PartyListCardEntry>();
    card.RegisterMember("buffs", &PartyListCardEntry::buffs);
    card.RegisterMember("name", &PartyListCardEntry::name);
    card.RegisterMember("name_text_px", &PartyListCardEntry::nameTextPx);
    card.RegisterMember("leader", &PartyListCardEntry::leader);
    card.RegisterMember("absent", &PartyListCardEntry::absent);
    card.RegisterMember("defense_buff", &PartyListCardEntry::defenseBuff);
    card.RegisterMember("selected", &PartyListCardEntry::selected);
    card.RegisterMember("show_leave", &PartyListCardEntry::showLeave);
    card.RegisterMember("health_length", &PartyListCardEntry::healthLength);
    card.RegisterMember("health_percent", &PartyListCardEntry::healthPercent);
    card.RegisterMember("shield_percent", &PartyListCardEntry::shieldPercent);
    card.RegisterMember("shield_available", &PartyListCardEntry::shieldAvailable);
    card.RegisterMember("can_follow", &PartyListCardEntry::canFollow);
    card.RegisterMember("following", &PartyListCardEntry::following);
    card.RegisterMember("follow_hint", &PartyListCardEntry::followHint);
    card.RegisterMember("index", &PartyListCardEntry::index);
    c.RegisterArray<std::vector<PartyListCardEntry>>();
    c.Bind("cards", &model.cards);
    c.Bind("party_title", &model.title);
    c.Bind("collapsed", &model.collapsed);

    c.BindEventCallback("party_toggle", [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList&)
    {
        if (PartyRosterOpen() || HasOpenParisWindow()) return;
        m_UserCollapsed = !m_UserCollapsed;
        m_RmlView.GetModel().collapsed = m_UserCollapsed;
        m_HoveredCard = m_iSelectedCharacter = -1;
        m_RmlView.MarkDirty("collapsed");
    });

    c.BindEventCallback("party_follow", [this](Rml::DataModelHandle, Rml::Event& event, const Rml::VariantList& args)
    {
        event.StopPropagation();
        if (args.size() == 1) m_PendingFollow = args[0].Get<int>(-1);
    });
    c.BindEventCallback("party_follow_hover", [this](Rml::DataModelHandle, Rml::Event& event, const Rml::VariantList&)
    { m_HoveredCard = -1; event.StopPropagation(); });
    c.BindEventCallback("party_leave",
                        [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList& arguments)
                        {
                            if (arguments.size() == 1)
                                m_PendingLeave = arguments[0].Get<int>(-1);
                        });
    c.BindEventCallback("party_hover",
                        [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList& arguments)
                        { m_HoveredCard = arguments.size() == 1 ? arguments[0].Get<int>(-1) : -1; });
    // Only the card's own mouseout: one bubbling up from a part of it leaves the card hovered.
    c.BindEventCallback("party_unhover",
                        [this](Rml::DataModelHandle, Rml::Event& event, const Rml::VariantList&)
                        {
                            if (event.GetTargetElement() == event.GetCurrentElement())
                                m_HoveredCard = -1;
                        });
}

void CPartyListWindow::BuildRmlUi()
{
    m_RmlView.Ensure();
}

void CPartyListWindow::SyncRmlModel()
{
    BuildRmlUi();
    if (!m_RmlView.Document())
        return;

    const bool visible = IsVisible() && PartyNumber > 0 && !PartyRosterOpen();
    UI::RmlBridge::SyncDocumentVisibilityInFront(m_RmlView.Document(), visible);
    auto& model = m_RmlView.GetModel();
    if (PartyNumber <= 0) m_UserCollapsed = false;
    const bool collapsed = visible && (m_UserCollapsed || HasOpenParisWindow());
    if (model.collapsed != collapsed)
    {
        model.collapsed = collapsed;
        m_HoveredCard = m_iSelectedCharacter = -1;
        m_RmlView.MarkDirty("collapsed");
    }
    if (!visible)
        return;

    const char* locale = I18N::GetCurrentLocale();
    const auto* label = locale && std::string_view(locale) == "es" ? L"Grupo" : I18N::Game::Party;
    auto title = StringUtils::WideToNarrow(label) + " (" + std::to_string(PartyNumber) + ")";
    if (model.title != title)
    {
        model.title = std::move(title);
        m_RmlView.MarkDirty("party_title");
    }
    if (model.collapsed)
    {
        if (!model.cards.empty())
        {
            model.cards.clear();
            m_RmlView.MarkDirty("cards");
        }
        return;
    }
    SyncCards();
}

static void SyncPartyCardVitals(PartyListCardEntry& card, const PARTY_t& member,
    const Network::Paris::PartyFinder::MemberStatus* status, bool ownCharacter)
{
    using UI::HUD::MakeResourceGauge;
    using namespace UI::Party::List;
    card.healthLength = HealthBarLength(member.stepHP);
    card.healthPercent = card.healthLength / static_cast<float>(HealthBarWidth) * 100.f;

    if (ownCharacter && CharacterAttribute)
    {
        const auto health = MakeResourceGauge(CharacterAttribute->Life, CharacterAttribute->LifeMax);
        const DWORD maximumShield = CharacterAttribute->ShieldMax > 0 ? CharacterAttribute->ShieldMax
            : (gCharacterManager.IsMasterLevel(Hero->Class) ? Master_Level_Data.wMaxShield : 0);
        const auto shield = MakeResourceGauge(CharacterAttribute->Shield, maximumShield);
        if (health.maximum > 0) card.healthPercent = health.fraction * 100.f;
        card.shieldAvailable = shield.maximum > 0;
        card.shieldPercent = shield.fraction * 100.f;
    }
    else if (status && status->maximumShield > 0)
    {
        card.shieldAvailable = true;
        card.shieldPercent = MakeResourceGauge(status->shield, status->maximumShield).fraction * 100.f;
    }
    else if (!ownCharacter && member.index >= 0 && member.index < MAX_CHARACTERS_CLIENT)
    {
        // The roster's map byte can be stale after a warp. The live viewport is current, but
        // its character slot can be reused between the party search and this frame's update.
        const auto& character = CharactersClient[member.index];
        const auto& object = character.Object;
        const float shield = character.ShieldStatus;
        if (object.Live && object.Visible && object.Kind == KIND_PLAYER && object.Alpha > 0.f
            && character.Dead == 0 && member.Name[0] != L'\0' && wcscmp(member.Name, character.ID) == 0
            && shield >= 0.f && shield <= 1.f)
        {
            card.shieldAvailable = true;
            card.shieldPercent = shield * 100.f;
        }
    }
}

void CPartyListWindow::SyncCards()
{
    using namespace UI::Party::List;

    g_pRenderText->SetFont(g_hFont);

    std::vector<PartyListCardEntry> cards;
    cards.reserve(static_cast<size_t>(PartyNumber));
    for (int i = 0; i < PartyNumber; ++i)
    {
        const PARTY_t& member = Party[i];
        PartyListCardEntry card;
        card.index = i;
        card.name = StringUtils::WideToNarrow(member.Name);
        card.leader = i == 0;
        card.absent = member.index == -1;
        card.selected = !card.absent && m_iSelectedCharacter == i;
        card.showLeave = CanLeave(i);
        const bool ownCharacter = wcscmp(member.Name, Hero->ID) == 0;
        card.canFollow = Network::Paris::PartyFinder::Data.followEnabled && !ownCharacter;
        card.following = GameLogic::Social::PartyFollow::IsFollowing(member.Name);
        card.followHint = StringUtils::WideToNarrow(card.following ? I18N::Game::PartyFinderStop : I18N::Game::PartyFinderFollow);
        const auto* status = Network::Paris::PartyFinder::FindMember(card.name);
        SyncPartyCardVitals(card, member, status, ownCharacter);
        if (status && Network::Paris::PartyFinder::Data.showBuffs)
            for (int id : status->buffs)
                card.buffs.push_back("image(atlas" + std::to_string(id < 81 ? 1 : 2) + "-" + std::to_string(id < 81 ? id-1 : id-81) + ")");
        if (member.index >= 0 && member.index < MAX_CHARACTERS_CLIENT)
        {
            OBJECT* memberObject = &CharactersClient[member.index].Object;
            card.defenseBuff = Network::Paris::PartyFinder::Data.showBuffs && g_isCharacterBuff(memberObject, eBuff_Defense);
        }

        const float nameBox = static_cast<float>(card.leader ? LeaderNameBoxWidth : MemberNameBoxWidth);
        const float nameWidth = static_cast<float>(g_pRenderText->MeasureText(member.Name, lstrlen(member.Name)).cx);
        card.nameTextPx = UI::RmlBridge::NativeTextPxInBox(UI::Scaling::FontRole::Normal, nameWidth, nameBox);

        cards.push_back(std::move(card));
    }

    PartyListRmlModel& model = m_RmlView.GetModel();
    if (cards == model.cards)
        return;

    model.cards = std::move(cards);
    m_RmlView.MarkDirty("cards");
}

float CPartyListWindow::GetLayerDepth()
{
    return 5.4f;
}

void CPartyListWindow::OpenningProcess()
{
}

void CPartyListWindow::ClosingProcess()
{
}

bool CPartyListWindow::SelectCharacterInPartyList(PARTY_t* pMember)
{
    auto HeroClass = gCharacterManager.GetBaseClass(Hero->Class);

    if (HeroClass == CLASS_ELF
        || HeroClass == CLASS_WIZARD
        || HeroClass == CLASS_SUMMONER
        )
    {
        auto Skill = CharacterAttribute->Skill[Hero->CurrentSkill];

        if (Skill == AT_SKILL_HEALING
            || Skill == AT_SKILL_HEALING_STR
            || Skill == AT_SKILL_DEFENSE
            || Skill == AT_SKILL_DEFENSE_STR
            || Skill == AT_SKILL_DEFENSE_MASTERY
            || Skill == AT_SKILL_ATTACK
            || Skill == AT_SKILL_ATTACK_STR
            || Skill == AT_SKILL_ATTACK_MASTERY
            || Skill == AT_SKILL_TELEPORT_ALLY
            || Skill == AT_SKILL_SOUL_BARRIER
            || Skill == AT_SKILL_SOUL_BARRIER_STR
            || Skill == AT_SKILL_SOUL_BARRIER_PROFICIENCY
            || Skill == AT_SKILL_ALICE_THORNS
            || Skill == AT_SKILL_RECOVER
            )
        {
            SelectedCharacter = pMember->index;
            return true;
        }
    }

    return false;
}
