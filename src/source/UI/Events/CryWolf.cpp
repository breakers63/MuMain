
#include "stdafx.h"
#include "UI/RmlBridge/RmlNativeTextSize.h"
#include "UI/Events/CryWolf.h"
#include "UI/Events/EventPreview.h"
#include "UI/Core/WindowSystem.h"
#include "UI/Dialogs/CommonMessageBox.h"
#include "UI/Dialogs/CustomMessageBox.h"
#include "UI/Dialogs/GenericConfirmDialog.h"
#include "UI/Dialogs/ConfirmRequest.h"
#include "Character/CharacterManager.h"
#include "Audio/DSPlaySound.h"
#include "Guild/GuildTypes.h"
#include "Engine/Object/ZzzInterface.h"
#include "Engine/Object/ZzzInventory.h"
#include "I18N/All.h"

#include "Core/Utilities/StringUtils.h"
#include "Render/RmlUi/RmlUiRuntime.h"
#include "Render/Text/CUIRenderTextSDLTtf.h"
#include "UI/RmlBridge/RmlDigitCells.h"
#include "UI/RmlBridge/RmlSyncField.h"
#include "UI/RmlBridge/RmlDocumentVisibility.h"
#include "UI/RmlBridge/RmlTheme.h"
#include "UI/Scaling/UITransform.h"
#include "World/GameMaps/GMCrywolf1st.h"

#include <RmlUi/Core/ElementDocument.h>
#include <RmlUi/Core/StringUtilities.h>

#include <algorithm>
#include <string>

extern bool	View_Bal;
extern char	Suc_Or_Fail;
extern char	View_Suc_Or_Fail;
extern float Deco_Insert;
extern char Message_Box;
extern wchar_t   Box_String[2][200];
extern int  Dark_elf_Num;
extern int Button_Down;
extern int BackUp_Key;
extern int Val_Hp;
extern int m_iHour, m_iMinute;
extern DWORD m_dwSyncTime;
extern int Delay;
extern int Add_Num;
extern bool Dark_Elf_Check;
extern int iNextNotice;

extern BYTE Rank;
extern int Exp;
extern BYTE Ranking[5];
extern CLASS_TYPE HeroClass[5];
extern int HeroScore[5];
extern wchar_t HeroName[5][MAX_USERNAME_SIZE + 1];

extern int BackUpMin;
extern bool TimeStart;
extern int Delay_Add_inter;
extern bool View_End_Result;
extern int nPastTick;
extern int BackUpTick;

extern BYTE m_OccupationState;
extern BYTE m_CrywolfState;
extern int m_StatueHP;

using namespace SEASON3B;
using namespace mu::ui::window;

mu::ui::window::CCryWolf::CCryWolf()
{
    m_pNewUIMng = NULL;

    m_iHour = 0;
    m_iMinute = 0;
    m_iSecond = 0;
    m_dwSyncTime = 0;
    m_icntTime = 0;
    m_bTimeStart = false;
}

mu::ui::window::CCryWolf::~CCryWolf()
{
    Release();
}

bool mu::ui::window::CCryWolf::Create(CManager* pNewUIMng)
{
    if (NULL == pNewUIMng)
        return false;

    m_pNewUIMng = pNewUIMng;
    m_pNewUIMng->AddUIObj(mu::ui::window::INTERFACE_CRYWOLF, this);

    BuildRmlUi();
    return true;
}

void mu::ui::window::CCryWolf::ClosingProcess()
{
    SocketClient->ToGameServer()->SendCloseNpcRequest();
}

float mu::ui::window::CCryWolf::GetLayerDepth()
{
    return 10.0f;
}

void mu::ui::window::CCryWolf::OpenningProcess()
{
    m_iHour = 0;
    m_iMinute = 0;
    m_iSecond = 0;
    m_dwSyncTime = 0;
    m_icntTime = 0;
    m_bTimeStart = false;
}

void mu::ui::window::CCryWolf::Release()
{
    m_RmlView.Release();

    if (m_pNewUIMng)
    {
        m_pNewUIMng->RemoveUIObj(this);
        m_pNewUIMng = NULL;
    }
}

bool mu::ui::window::CCryWolf::UpdateMouseEvent()
{
    return true;
}
bool mu::ui::window::CCryWolf::UpdateKeyEvent()
{
    if (m_ContractVisible && IsPress(VK_ESCAPE)) { m_ContractVisible = false; return false; }
    if (m_ContractVisible && IsPress(VK_RETURN)) { AcceptContract(); return false; }
    if (m_ParisResultsVisible && IsPress(VK_ESCAPE))
    {
        m_ParisResultsVisible = false;
        return false;
    }
    return true;
}

bool mu::ui::window::CCryWolf::Render()
{
    // Nothing native left: the result, the battle HUD and the notice are RmlUi (SyncView()).
    // Kept because CObject requires the override.
    return true;
}

bool mu::ui::window::CCryWolf::Update()
{
    SyncView();
    return true;
}

void mu::ui::window::CCryWolf::BindRmlModel(Rml::DataModelConstructor& c, CryWolfRmlModel& model)
{
    c.Bind("minimized", &model.minimized);
    c.Bind("contract_visible", &model.contractVisible);
    c.Bind("contract_confirmation", &model.contractConfirmation);
    c.BindEventCallback("crywolf_toggle", [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList&) { m_Minimized = !m_Minimized; });
    c.BindEventCallback("crywolf_confirm", [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList&) { AcceptContract(); });
    c.BindEventCallback("crywolf_cancel", [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList&) { m_ContractVisible = false; });
    auto altar = c.RegisterStruct<ParisCrywolfAltar>();
    altar.RegisterMember("number", &ParisCrywolfAltar::number);
    altar.RegisterMember("contracted", &ParisCrywolfAltar::contracted);
    altar.RegisterMember("available", &ParisCrywolfAltar::available);
    c.RegisterArray<std::vector<ParisCrywolfAltar>>();
    auto hero = c.RegisterStruct<ParisCrywolfHero>();
    hero.RegisterMember("name", &ParisCrywolfHero::name);
    hero.RegisterMember("score", &ParisCrywolfHero::score);
    c.RegisterArray<std::vector<ParisCrywolfHero>>();
    c.Bind("result_visible", &model.resultVisible);
    c.Bind("hud_visible", &model.hudVisible);
    c.Bind("victory", &model.victory);
    c.Bind("timer_urgent", &model.timerUrgent);
    c.Bind("shield_percent", &model.shieldPercent);
    c.Bind("clock_text", &model.clockText);
    c.Bind("shield_text", &model.shieldText);
    c.Bind("balgass_health", &model.balgassHealth);
    c.Bind("dark_elf_text", &model.darkElfText);
    c.Bind("grade_text", &model.gradeText);
    c.Bind("experience_text", &model.experienceText);
    c.Bind("altar_states", &model.altarStates);
    c.Bind("heroes", &model.heroes);
    c.BindEventCallback("crywolf_close_result", [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList&)
                        { m_ParisResultsVisible = false; });
}

bool mu::ui::window::CCryWolf::BlocksSidebar() const
{
    return IsVisible() && M34CryWolf1st::IsCyrWolf1st()
        && (m_ParisResultsVisible || m_ContractVisible || (!m_Minimized && M34CryWolf1st::Get_State_Only_Elf()));
}

void mu::ui::window::CCryWolf::ShowContractPrompt(bool confirmation)
{
    if (!M34CryWolf1st::IsCyrWolf1st() || !M34CryWolf1st::Get_State_Only_Elf()) return;
    m_ContractVisible = true;
    m_ContractConfirmation = confirmation;
    m_ParisResultsVisible = false;
    if (confirmation && TargetNpc >= 0 && TargetNpc < MAX_CHARACTERS_CLIENT) BackUp_Key = CharactersClient[TargetNpc].Key;
    g_pNewUISystem->Show(INTERFACE_CRYWOLF);
}

void mu::ui::window::CCryWolf::AcceptContract()
{
    if (!m_ContractConfirmation || !M34CryWolf1st::Get_State_Only_Elf()) { m_ContractVisible = false; return; }
    if (Hero->Helper.Type == MODEL_HORN_OF_UNIRIA || Hero->Helper.Type == MODEL_HORN_OF_DINORANT || Hero->Helper.Type == MODEL_HORN_OF_FENRIR)
    {
        UI::Dialogs::ConfirmRequest prompt;
        prompt.lines.push_back({I18N::Game::ContractCanTBeMadeWhenYouAreOnAMount, false});
        UI::Dialogs::ShowConfirm(std::move(prompt));
        m_ContractVisible = false;
        return;
    }
    SocketClient->ToGameServer()->SendCrywolfContractRequest(BackUp_Key);
    m_ContractVisible = false;
}

void mu::ui::window::CCryWolf::BuildRmlUi()
{
    m_RmlView.Ensure();
}

void mu::ui::window::CCryWolf::SyncResult(CryWolfRmlModel& updated)
{
    if (Suc_Or_Fail >= 0)
    {
        m_ParisResultsVisible = true;
        m_ContractVisible = false;
        Suc_Or_Fail = -1;
    }
    updated.resultVisible = m_ParisResultsVisible;
    if (!updated.resultVisible) return;
    updated.victory = View_Suc_Or_Fail == 1;
    updated.gradeText = Rank < 5 ? Rml::String(1, "DCBAS"[Rank]) : "-";
    updated.experienceText = std::to_string(std::max(Exp, 0));
    for (int i = 0; i < 5; ++i)
    {
        if (HeroScore[i] < 0) continue;
        updated.heroes.push_back({StringUtils::WideToNarrow(HeroName[i]), std::to_string(HeroScore[i])});
    }
}

void mu::ui::window::CCryWolf::SyncHud(CryWolfRmlModel& updated)
{
    if (!M34CryWolf1st::Get_State_Only_Elf()) return;
    updated.hudVisible = true;
    for (int i = 0; i < 5; ++i)
    {
        updated.altarStates.push_back({std::to_string(i + 1), ((m_AltarState[i] & 0xf0) >> 4) == CRYWOLF_ALTAR_STATE_CONTRACTED,
                                      (m_AltarState[i] & 0x0f) != 0});
    }
    updated.shieldPercent = static_cast<float>(std::clamp(m_StatueHP, 0, 100));
    updated.shieldText = std::to_string(static_cast<int>(updated.shieldPercent)) + "%";
    updated.balgassHealth = View_Bal ? std::to_string(std::clamp(Val_Hp, 0, 100)) + "%" : "Esperando";
    wchar_t text[80]; mu_swprintf(text, I18N::Game::DarkElfD12, std::max(Dark_elf_Num, 0));
    updated.darkElfText = StringUtils::WideToNarrow(text);
    updated.timerUrgent = View_Bal;
    if (m_bTimeStart && m_CrywolfState == CRYWOLF_STATE_START)
    {
        const DWORD now = GetTickCount();
        m_iSecond = std::max(0, m_iSecond - static_cast<int>(now - m_dwSyncTime));
        m_dwSyncTime = now;
    }
    updated.clockText = Rml::CreateString("%02d:%02d", m_bTimeStart ? std::max(m_iMinute, 0) : 0,
                                          m_bTimeStart ? std::max(m_iSecond, 0) / 1000 : 0);

}

void mu::ui::window::CCryWolf::SyncView()
{
    BuildRmlUi();
    if (!m_RmlView.Document()) return;
    CryWolfRmlModel updated;
    const bool onMap = IsVisible() && (M34CryWolf1st::IsCyrWolf1st() ||
                                       UI::EventPreview::IsShowing(UI::EventPreview::Event::CryWolf) ||
                                       UI::EventPreview::IsShowing(UI::EventPreview::Event::CryWolfResult));
    if (onMap)
    {
        SyncResult(updated);
        SyncHud(updated);
    }
    else { m_ParisResultsVisible = false; m_ContractVisible = false; m_Minimized = false; }
    updated.minimized = m_Minimized;
    updated.contractVisible = onMap && m_ContractVisible;
    updated.contractConfirmation = m_ContractConfirmation;
    UI::RmlBridge::SyncDocumentVisibilityInFront(m_RmlView.Document(), updated.resultVisible || updated.hudVisible || updated.contractVisible);
    CryWolfRmlModel& model = m_RmlView.GetModel();
    SyncFieldFrom(m_RmlView.Binder(), &CryWolfRmlModel::minimized, "minimized", updated);
    SyncFieldFrom(m_RmlView.Binder(), &CryWolfRmlModel::contractVisible, "contract_visible", updated);
    SyncFieldFrom(m_RmlView.Binder(), &CryWolfRmlModel::contractConfirmation, "contract_confirmation", updated);
    SyncFieldFrom(m_RmlView.Binder(), &CryWolfRmlModel::resultVisible, "result_visible", updated);
    SyncFieldFrom(m_RmlView.Binder(), &CryWolfRmlModel::hudVisible, "hud_visible", updated);
    SyncFieldFrom(m_RmlView.Binder(), &CryWolfRmlModel::victory, "victory", updated);
    SyncFieldFrom(m_RmlView.Binder(), &CryWolfRmlModel::timerUrgent, "timer_urgent", updated);
    SyncFieldFrom(m_RmlView.Binder(), &CryWolfRmlModel::shieldPercent, "shield_percent", updated);
    SyncFieldFrom(m_RmlView.Binder(), &CryWolfRmlModel::clockText, "clock_text", updated);
    SyncFieldFrom(m_RmlView.Binder(), &CryWolfRmlModel::shieldText, "shield_text", updated);
    SyncFieldFrom(m_RmlView.Binder(), &CryWolfRmlModel::balgassHealth, "balgass_health", updated);
    SyncFieldFrom(m_RmlView.Binder(), &CryWolfRmlModel::darkElfText, "dark_elf_text", updated);
    SyncFieldFrom(m_RmlView.Binder(), &CryWolfRmlModel::gradeText, "grade_text", updated);
    SyncFieldFrom(m_RmlView.Binder(), &CryWolfRmlModel::experienceText, "experience_text", updated);
    if (model.altarStates != updated.altarStates)
    {
        model.altarStates = std::move(updated.altarStates);
        m_RmlView.Binder().MarkDirty("altar_states");
    }
    if (model.heroes != updated.heroes)
    {
        model.heroes = std::move(updated.heroes);
        m_RmlView.Binder().MarkDirty("heroes");
    }

}


void mu::ui::window::CCryWolf::SetTime(int iHour, int iMinute)
{
    m_iHour = iHour;
    if (m_iMinute != iMinute)
    {
        m_iSecond = 60000;
        m_icntTime = 1;
        m_bTimeStart = true;
    }
    else if (m_icntTime == 1)
    {
        m_iSecond = 40000;
        m_icntTime++;
    }
    else if (m_icntTime == 2)
    {
        m_iSecond = 20000;
        m_icntTime = 0;
    }
    m_iMinute = iMinute;
}

void mu::ui::window::CCryWolf::InitTime()
{
    m_dwSyncTime = GetTickCount();
}

