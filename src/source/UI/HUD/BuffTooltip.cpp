#include "stdafx.h"
#include "UI/HUD/BuffTooltip.h"

#include "Core/Utilities/StringUtils.h"
#include "UI/HUD/ParisBuffText.h"
#include "UI/NPCs/BuffDetails.h"
#include "UI/RmlBridge/RmlElementTooltip.h"

#include <algorithm>
#include <chrono>
#include <ctime>
#include <list>
#include <string_view>
#include <utility>
#include <vector>

namespace UI::BuffTooltip
{
namespace
{
namespace CardText = UI::ParisBuffText;
using CardText::Label;
using Line = RmlBridge::Tooltip::Line;

std::string Utf8(std::wstring_view text)
{
    return StringUtils::WideToNarrow(std::wstring(text).c_str());
}

std::wstring Duration(long long seconds)
{
    using namespace std::chrono;
    auto duration = std::chrono::seconds{seconds};
    std::wstring result;
    const auto append = [&result](long long count, Label unit) {
        if (!result.empty())
            result += L' ';
        result += std::to_wstring(count);
        result += L' ';
        result += CardText::Get(unit);
    };
    const auto wholeDays = duration_cast<days>(duration);
    duration -= wholeDays;
    const auto wholeHours = duration_cast<hours>(duration);
    duration -= wholeHours;
    const auto wholeMinutes = duration_cast<minutes>(duration);
    duration -= wholeMinutes;
    if (wholeDays.count() > 0)
        append(wholeDays.count(), Label::Days);
    if (wholeHours.count() > 0)
        append(wholeHours.count(), Label::Hours);
    if (wholeMinutes.count() > 0)
        append(wholeMinutes.count(), Label::Minutes);
    append(duration.count(), Label::Seconds);
    return result;
}

std::wstring EndTime(long long seconds)
{
    const auto ends = std::chrono::system_clock::now() + std::chrono::seconds{seconds};
    const auto endTime = std::chrono::system_clock::to_time_t(ends);
    std::tm local{};
#ifdef _WIN32
    if (localtime_s(&local, &endTime) != 0)
        return {};
#else
    if (localtime_r(&endTime, &local) == nullptr)
        return {};
#endif
    wchar_t clock[9]{};
    return std::wcsftime(clock, std::size(clock), L"%H:%M:%S", &local) != 0
        ? std::wstring{clock} : std::wstring{};
}

void AddLine(std::vector<Line>& rows, Line::BuffRole role,
    std::wstring_view text, std::wstring_view value = {}, std::string icon = {})
{
    Line row;
    row.buffRole = role;
    row.text = Utf8(text);
    row.buffValue = Utf8(value);
    row.buffIcon = std::move(icon);
    rows.push_back(std::move(row));
}

void AddTiming(std::vector<Line>& rows, bool active, bool hasDetails, long long seconds)
{
    if (!active)
        return;
    if (!hasDetails || seconds < 0)
    {
        const auto state = hasDetails ? Label::Permanent : Label::Active;
        AddLine(rows, Line::BuffRole::Status, CardText::Get(state));
        return;
    }

    AddLine(rows, Line::BuffRole::Time, CardText::Get(Label::Remaining), Duration(seconds));
    if (const auto end = EndTime(seconds); !end.empty())
        AddLine(rows, Line::BuffRole::Status, CardText::Get(Label::Ends), end);
}

void AddEffects(std::vector<Line>& rows, std::wstring_view details)
{
    constexpr std::wstring_view separator = L"; ";
    while (!details.empty())
    {
        const auto end = details.find(separator);
        const auto raw = details.substr(0, end);
        const auto key = raw.substr(0, raw.find(L':'));
        const bool health = key == L"Swell Life Health Increase" || key == L"Maximum Health"
            || key == L"Max Health" || key == L"Health" || key == L"Health Recovery";
        const auto text = CardText::Improvement(raw);
        const auto colon = text.find(L':');
        if (colon != std::wstring::npos)
        {
            std::wstring_view value{text};
            value.remove_prefix(colon + 1);
            while (!value.empty() && value.front() == L' ')
                value.remove_prefix(1);
            AddLine(rows, Line::BuffRole::Effect, std::wstring_view{text}.substr(0, colon), value,
                health ? "image(buff-card-heart)" : "");
        }
        else
        {
            AddLine(rows, Line::BuffRole::Effect, text);
        }
        if (end == std::wstring_view::npos)
            break;
        details.remove_prefix(end + separator.size());
    }
}

void AddNativeDescription(std::vector<Line>& rows, eBuffState effect)
{
    std::list<std::wstring> native;
    g_BuffToolTipString(native, effect);
    // The main card already shows the translated title independently of the legacy table.
    if (!native.empty())
        native.pop_front();
    for (auto& text : native)
    {
        if (text.find_first_not_of(L" \t\r\n") == std::wstring::npos)
            continue;
        for (auto at = text.find(L"%%"); at != std::wstring::npos; at = text.find(L"%%", at + 1))
            text.replace(at, 2, L"%");
        AddLine(rows, Line::BuffRole::Effect, CardText::DisplayText(text));
    }
}

void AddVipEffects(std::vector<Line>& rows, std::wstring_view details)
{
    constexpr std::wstring_view separator = L" | ";
    while (!details.empty())
    {
        const auto end = details.find(separator);
        const auto line = details.substr(0, end);
        const auto bonus = line.find(L" +");
        if (bonus != std::wstring_view::npos)
        {
            const auto label = line.substr(0, bonus);
            AddLine(rows, Line::BuffRole::Effect,
                label == L"Master EXP" ? std::wstring_view{CardText::Get(Label::MasterExperience)} : label,
                line.substr(bonus + 1));
        }
        else
        {
            AddLine(rows, Line::BuffRole::Effect, CardText::DisplayText(line));
        }
        if (end == std::wstring_view::npos)
            break;
        details.remove_prefix(end + separator.size());
    }
}

std::vector<Line> BuildCard(int id, bool active)
{
    const auto& detail = BuffDetails::entries[static_cast<std::size_t>(id)];
    const bool hasDetails = detail.received != std::chrono::steady_clock::time_point{};
    const auto seconds = BuffDetails::Remaining(id);
    std::vector<Line> rows;
    rows.reserve(5);
    std::wstring_view details{detail.text};
    if (id == eBuffNone)
    {
        constexpr std::wstring_view separator = L" | ";
        const auto end = details.find(separator);
        const auto title = CardText::DisplayText(details.substr(0, end));
        AddLine(rows, Line::BuffRole::Title, title.empty() ? L"VIP" : title, {}, IconDecorator(id));
        AddTiming(rows, active, hasDetails, seconds);
        if (end != std::wstring_view::npos)
            AddVipEffects(rows, details.substr(end + separator.size()));
        return rows;
    }

    const auto effect = static_cast<eBuffState>(id);
    AddLine(rows, Line::BuffRole::Title, CardText::Title(id, g_BuffInfo(effect).s_BuffName),
        {}, IconDecorator(id));
    AddTiming(rows, active, hasDetails, seconds);
    if (hasDetails && !details.empty())
        AddEffects(rows, details);
    else
        AddNativeDescription(rows, effect);
    return rows;
}

eBuffState EffectForSkill(int skill)
{
    switch (skill)
    {
    case AT_SKILL_ATTACK:
    case AT_SKILL_ATTACK_STR:
    case AT_SKILL_ATTACK_MASTERY: return eBuff_Attack;
    case AT_SKILL_DEFENSE:
    case AT_SKILL_DEFENSE_STR:
    case AT_SKILL_DEFENSE_MASTERY: return eBuff_Defense;
    case AT_SKILL_SOUL_BARRIER:
    case AT_SKILL_SOUL_BARRIER_STR:
    case AT_SKILL_SOUL_BARRIER_PROFICIENCY: return eBuff_WizDefense;
    case AT_SKILL_SWELL_LIFE:
    case AT_SKILL_SWELL_LIFE_STR: return eBuff_Life;
    case AT_SKILL_SWELL_LIFE_PROFICIENCY: return EFFECT_GREATER_LIFE_ENHANCED;
    case AT_SKILL_ADD_CRITICAL:
    case AT_SKILL_ADD_CRITICAL_STR1:
    case AT_SKILL_ADD_CRITICAL_STR2: return eBuff_AddCriticalDamage;
    case AT_SKILL_ADD_CRITICAL_STR3: return EFFECT_GREATER_CRITICAL_DAMAGE_MASTERED;
    case AT_SKILL_INFINITY_ARROW:
    case AT_SKILL_INFINITY_ARROW_STR: return eBuff_InfinityArrow;
    case AT_SKILL_IMPROVE_AG: return eBuff_AddAG;
    case AT_SKILL_EXPANSION_OF_WIZARDRY: return eBuff_SwellOfMagicPower;
    case AT_SKILL_EXPANSION_OF_WIZARDRY_STR: return EFFECT_MAGIC_CIRCLE_IMPROVED;
    case AT_SKILL_EXPANSION_OF_WIZARDRY_MASTERY: return EFFECT_MAGIC_CIRCLE_ENHANCED;
    case AT_SKILL_ALICE_THORNS: return eBuff_Thorns;
    case AT_SKILL_ALICE_BERSERKER:
    case AT_SKILL_ALICE_BERSERKER_STR: return eBuff_Berserker;
    case AT_SKILL_ALICE_SLEEP:
    case AT_SKILL_ALICE_SLEEP_STR: return eDeBuff_Sleep;
    case AT_SKILL_ALICE_WEAKNESS: return eDeBuff_AttackDown;
    case AT_SKILL_ALICE_ENERVATION: return eDeBuff_DefenseDown;
    default: return eBuffNone;
    }
}

void ShowCard(int id, bool active, RmlBridge::ElementTooltip& tooltip, float anchorAt)
{
    RmlBridge::ElementTooltip::Placement placement;
    placement.anchorAt = anchorAt;
    placement.box = RmlBridge::Tooltip::Config::Box::BuffCard;
    tooltip.Show(BuildCard(id, active), placement);
}
}

std::string IconDecorator(int id)
{
    constexpr int lastTile = 89;
    constexpr int firstBuff = 1;
    constexpr int secondAtlas = eBuff_Berserker;
    constexpr int vipTile = 28;
    if (id == eBuffNone)
        return "image(atlas1-" + std::to_string(vipTile) + ")";
    const bool firstAtlas = id < secondAtlas;
    const auto tile = std::clamp(id - (firstAtlas ? firstBuff : secondAtlas), 0, lastTile);
    return std::string(firstAtlas ? "image(atlas1-" : "image(atlas2-") + std::to_string(tile) + ")";
}

void ShowForEffect(int id, RmlBridge::ElementTooltip& tooltip, float anchorAt)
{
    if (id < 0 || id >= static_cast<int>(BuffDetails::entries.size()))
    {
        tooltip.Hide();
        return;
    }
    ShowCard(id, true, tooltip, anchorAt);
}

bool ShowForSkill(int skillType, RmlBridge::ElementTooltip& tooltip)
{
    const auto id = EffectForSkill(skillType);
    if (id == eBuffNone || tooltip.Hovered() < 0)
        return false;
    const auto& detail = BuffDetails::entries[static_cast<std::size_t>(id)];
    const bool active = detail.received != std::chrono::steady_clock::time_point{} &&
        BuffDetails::Remaining(id) != 0;
    ShowCard(id, active, tooltip, 1.f);
    return true;
}
}
