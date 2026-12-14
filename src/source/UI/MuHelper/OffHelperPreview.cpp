#include "stdafx.h"

#include "UI/MuHelper/OffHelperPreview.h"

#include "Character/CharacterManager.h"
#include "Data/DataHandler/SkillData/SkillDataLoader.h"
#include "MUHelper/MuHelper.h"
#include "MUHelper/ParisMuHelperPermissions.h"
#include "Network/Server/WSclient.h"
#include "UI/Core/WindowSystem.h"
#include "UI/Dialogs/GenericConfirmDialog.h"
#include "UI/MuHelper/MuHelperConfigWindow.h"
#include "UI/MuHelper/ParisMuHelperText.h"
#include "World/MapInfra/MapManager.h"

#include <algorithm>
#include <chrono>
#include <cwctype>
#include <utility>

namespace UI::MuHelper
{
namespace
{
    namespace Text = UI::Theme::ParisMuHelperText;
    using Text::Label;
    using Clock = std::chrono::steady_clock;
    using GameDialog = mu::ui::window::GenericDialogConfig;

    constexpr std::wstring_view TimePrefix = L"Tiempo restante ";
    constexpr std::wstring_view TotalPrefix = L"Cupo total ";
    constexpr std::wstring_view UsedSeparator = L"   Usado ";
    constexpr std::wstring_view UnlimitedQuota = L"Cupo ilimitado";
    constexpr std::wstring_view ExhaustedQuota = L"Cupo agotado. Disponible ";

    constexpr auto PreviewTimeout = std::chrono::seconds(4);
    constexpr std::wstring_view SummaryPrefix = L"@PHOFF1 ";
    constexpr std::wstring_view DetailsPrefix = L"@PHOFF2 ";

    struct PreviewRequest
    {
        unsigned id = 0;
        Clock::time_point deadline{};
        std::vector<std::pair<std::wstring, std::wstring>> details;
    };

    PreviewRequest pending;
    unsigned nextRequest = 0;
    unsigned displayedRequest = 0;

    bool ActiveHelperAvailable()
    {
        return Hero && SocketClient && SocketClient->IsConnected()
            && MUHelper::g_MuHelper.IsActive()
            && MUHelper::ParisPermissions::Current().Offline.Allows(MUHelper::ParisPermissions::Category::Enabled);
    }

    void ConfirmOffline()
    {
        if (ActiveHelperAvailable())
            SocketClient->ToGameServer()->SendPublicChatMessage(MU_C16(Hero->ID), u"/offlevel");
    }

    std::wstring_view RemovePrefix(std::wstring_view value, std::wstring_view prefix)
    {
        return value.starts_with(prefix) ? value.substr(prefix.size()) : value;
    }

    std::wstring_view DetailValue(std::wstring_view value)
    {
        if (const auto separator = value.find(L": "); separator != std::wstring_view::npos)
            value.remove_prefix(separator + 2);
        if (value == L"Off" || value == L"No") return Text::Get(Label::Off);
        if (value == L"None" || value == L"Not configured" || value == L"Sin configurar")
            return Text::Get(Label::Unset);
        if (value == L"Normal attack" || value == L"Ataque normal")
            return Text::Get(Label::BasicAttack);
        return value;
    }

    std::vector<std::wstring> ReadSkillNames(const wchar_t* path)
    {
        std::vector<SKILL_ATTRIBUTE> attributes(MAX_SKILLS);
        if (!SkillDataLoader::LoadAlternate(path, attributes.data())) return {};
        std::vector<std::wstring> names;
        names.reserve(attributes.size());
        for (const auto& skill : attributes)
            names.emplace_back(skill.Name);
        return names;
    }

    const std::vector<std::wstring>* TranslatedSkills(std::string_view locale)
    {
        if (locale == "es")
        {
            static const auto names = ReadSkillNames(L"Data/Local/Spn/skill_spn.bmd");
            return &names;
        }
        if (locale == "pt")
        {
            static const auto names = ReadSkillNames(L"Data/Local/Por/skill_por.bmd");
            return &names;
        }
        return nullptr;
    }

    std::wstring SkillNames(std::wstring_view value)
    {
        if (value.empty() || value == Text::Get(Label::Unset) || value == Text::Get(Label::BasicAttack))
            return std::wstring(value);
        const auto* locale = I18N::GetCurrentLocale();
        const auto* translated = TranslatedSkills(locale ? std::string_view(locale) : std::string_view{});
        if (!translated || translated->empty()) return std::wstring(value);
        // PHOFF2 sends neutral skill names. Match them to IDs without changing the active skill table.
        static const auto neutralNames = ReadSkillNames(L"Data/Local/Eng/skill_eng.bmd");
        std::wstring names;
        while (!value.empty())
        {
            const auto end = value.find(L", ");
            const auto name = value.substr(0, end);
            std::wstring_view localized = name;
            for (std::size_t i = 0; i < neutralNames.size(); ++i)
            {
                const auto& candidate = neutralNames[i];
                if ((*translated)[i].empty() || !std::ranges::equal(name, candidate, {},
                    [](wchar_t ch) { return std::towlower(ch); }, [](wchar_t ch) { return std::towlower(ch); }))
                    continue;
                localized = (*translated)[i];
                break;
            }
            if (!names.empty()) names += L", ";
            names += localized;
            if (end == std::wstring_view::npos) break;
            value.remove_prefix(end + 2);
        }
        return names;
    }

    std::wstring HuntingRange(std::wstring_view value)
    {
        const auto unit = value.find_first_not_of(L"0123456789");
        if (unit == 0 || unit == std::wstring_view::npos || value[unit] != L' ')
            return std::wstring(value);
        const bool returns = value.ends_with(L"Returns to its spot") || value.ends_with(L"Vuelve a su posicion");
        if (!returns && !value.ends_with(L"Stays in the area") && !value.ends_with(L"Permanece en la zona"))
            return std::wstring(value);
        return std::wstring(value.substr(0, unit)) + L" " + Text::Get(Label::Tiles)
            + L" \u00b7 " + Text::Get(returns ? Label::ReturnToSpot : Label::StayNearby);
    }

    std::wstring PotionSummary(std::wstring_view value)
    {
        const bool english = value.starts_with(L"HP ");
        if (!english && !value.starts_with(L"vida ")) return std::wstring(value);
        const auto body = value.substr(english ? 3 : 5);
        const std::wstring_view manaMarker = english ? L" MP " : L" mana ";
        const auto split = body.find(manaMarker);
        if (split == std::wstring_view::npos) return std::wstring(value);
        const auto life = body.substr(0, body.find(L' '));
        const auto mana = body.substr(split + manaMarker.size());
        const auto state = [](std::wstring_view field) {
            return field == L"Off" || field == L"No" ? std::wstring_view(Text::Get(Label::Off)) : field;
        };
        return std::wstring(L"HP ") + std::wstring(state(life)) + L" \u00b7 MP " + std::wstring(state(mana));
    }

    std::wstring PickupSummary(std::wstring_view value, std::wstring_view& other)
    {
        if (value.empty() || value == Text::Get(Label::Off))
        {
            other = value;
            return std::wstring(value);
        }
        other = Text::Get(Label::Off);
        std::wstring summary;
        while (!value.empty())
        {
            // The legacy ASCII notice replaces the separator dot with another space.
            const auto split = value.find(L"  ");
            auto category = value.substr(0, split);
            if (category == L"Allowed jewels" || category == L"Joyas permitidas") category = Text::Get(Label::AllowedJewels);
            else if (category == L"Equipment" || category == L"Equipo") category = Text::Get(Label::Equipment);
            else if (category == L"Other items" || category == L"Otros objetos")
            {
                category = Text::Get(Label::OtherItems);
                other = Text::Get(Label::Allowed);
            }
            else if (category == L"Item list" || category == L"Lista personal")
                category = other = Text::Get(Label::ItemList);
            if (!summary.empty()) summary += L" \u00b7 ";
            summary += category;
            if (split == std::wstring_view::npos) break;
            const auto next = value.find_first_not_of(L' ', split);
            if (next == std::wstring_view::npos) break;
            value.remove_prefix(next);
        }
        return summary;
    }

    void AppendField(GameDialog& dialog, std::wstring_view label, std::wstring_view value)
    {
        dialog.lines.push_back({std::wstring(label)});
        dialog.lines.push_back({value.empty() ? L"-" : std::wstring(value)});
    }

    void AppendSummary(GameDialog& dialog, std::wstring_view remaining, std::wstring_view usage, std::wstring_view price)
    {
        const bool unlimited = remaining == UnlimitedQuota;
        const std::wstring_view unlimitedLabel = Text::Get(Label::Unlimited);
        const auto usedAt = usage.find(UsedSeparator);
        std::wstring_view time, total, used;
        if (remaining.starts_with(TimePrefix))
            time = RemovePrefix(remaining, TimePrefix);
        if (unlimited)
            time = total = unlimitedLabel;
        if (usedAt != std::wstring_view::npos)
        {
            total = RemovePrefix(usage.substr(0, usedAt), TotalPrefix);
            used = usage.substr(usedAt + UsedSeparator.size());
        }

        const bool initial = price.starts_with(L"Costo inicial ");
        price = RemovePrefix(RemovePrefix(price, L"Costo inicial "), L"Tarifa ");
        if (price.ends_with(L"/h")) price.remove_suffix(2);
        if (price == L"gratis") price = Text::Get(Label::Free);
        AppendField(dialog, I18N::Game::TimeLeft, time);
        AppendField(dialog, Text::Get(Label::Quota), total);
        AppendField(dialog, Text::Get(Label::UsedTime), used);
        AppendField(dialog, Text::Get(initial ? Label::InitialFee : Label::HourlyFee), price);
    }

    void AppendDetails(GameDialog& dialog, const PreviewRequest& request)
    {
        dialog.lines.push_back({Text::Get(Label::Combat)});
        dialog.lines.push_back({Text::Get(Label::HuntAndPickup)});
        const auto at = [&request](std::size_t index, bool right) -> std::wstring_view {
            if (index >= request.details.size()) return {};
            const auto& row = request.details[index];
            return DetailValue(right ? row.second : row.first);
        };
        AppendField(dialog, I18N::Game::BasicSkill, SkillNames(at(0, false)));
        AppendField(dialog, I18N::Game::ActivationSkill, SkillNames(at(1, false)));
        AppendField(dialog, Text::Get(Label::Buffs), SkillNames(at(2, false)));
        AppendField(dialog, Text::Get(Label::Potions), PotionSummary(at(2, true)));
        AppendField(dialog, Text::Get(Label::HuntRadius), HuntingRange(at(0, true)));
        std::wstring_view other;
        AppendField(dialog, Text::Get(Label::AutoPickup), PickupSummary(at(1, true), other));
        AppendField(dialog, Text::Get(Label::OtherItems), other);
    }

    std::wstring CharacterLocation()
    {
        if (!Hero) return {};
        std::wstring location = gCharacterManager.GetCharacterClassText(Hero->Class);
        location += L"  -  ";
        location += gMapManager.GetMapName(gMapManager.WorldActive);
        return location;
    }

    void ShowPreview(std::wstring_view remaining, std::wstring_view price, std::wstring_view usage,
        const PreviewRequest& request)
    {
        if (!mu::ui::window::g_pGenericConfirmDialog || !g_pMuHelperConfig || !g_pMuHelperConfig->IsVisible()) return;
        const bool timed = remaining.starts_with(TimePrefix);
        const bool unlimited = remaining == UnlimitedQuota;
        const bool canActivate = !price.empty() && (timed || unlimited) && ActiveHelperAvailable();
        GameDialog dialog;
        dialog.title = L"OFF Helper";
        dialog.tag = "off_helper_preview";
        dialog.showCancel = canActivate;
        dialog.cancelLabel = I18N::Game::Cancel;

        // off_helper_preview.rml reads this snapshot from the generic dialog's existing line model.
        dialog.lines.push_back({Hero ? Hero->ID : L""});
        dialog.lines.push_back({CharacterLocation()});
        AppendSummary(dialog, remaining, usage, price);
        AppendDetails(dialog, request);
        if (canActivate)
            dialog.lines.push_back({Text::Get(Label::OfflineHint)});
        else if (remaining.starts_with(ExhaustedQuota))
        {
            std::wstring notice = Text::Get(Label::OfflineQuotaExhausted);
            notice += L" ";
            notice += remaining.substr(ExhaustedQuota.size());
            dialog.lines.push_back({std::move(notice)});
        }
        else if (remaining == L"Desactivado para tu membresia")
            dialog.lines.push_back({Text::Get(Label::OfflineMembershipDisabled)});
        else
            dialog.lines.push_back({Text::Get(Label::Unavailable)});

        if (canActivate)
        {
            displayedRequest = request.id;
            dialog.primaryLabel = Text::Get(Label::OfflineActivate);
            dialog.onPrimary = ConfirmOffline;
            dialog.isValid = [id = request.id] {
                return displayedRequest == id && ActiveHelperAvailable()
                    && g_pMuHelperConfig && g_pMuHelperConfig->IsVisible();
            };
        }
        mu::ui::window::g_pGenericConfirmDialog->Show(std::move(dialog));
    }
}

void RequestOffHelperPreview()
{
    if (!ActiveHelperAvailable())
    {
        if (auto* window = mu::ui::window::g_pGenericConfirmDialog)
        {
            GameDialog dialog;
            dialog.title = L"OFF Helper";
            const bool active = MUHelper::g_MuHelper.IsActive();
            dialog.lines.push_back({Text::Get(active ? Label::Unavailable : Label::StartOnlineFirst)});
            window->Show(std::move(dialog));
        }
        return;
    }
    const auto now = Clock::now();
    if (pending.id != 0 && now < pending.deadline) return;
    if (++nextRequest == 0) ++nextRequest;
    pending = {nextRequest, now + PreviewTimeout, {}};
    const auto command = L"/offlevel preview " + std::to_wstring(nextRequest);
    SocketClient->ToGameServer()->SendPublicChatMessage(MU_C16(Hero->ID), MU_C16(command.c_str()));
}

void ResetOffHelperPreview()
{
    pending = {};
    displayedRequest = 0;
}

void SyncOffHelperPreview()
{
    if (!pending.id || Clock::now() < pending.deadline) return;
    const auto request = std::exchange(pending, PreviewRequest{});
    ShowPreview(Text::Get(Label::Unavailable), {}, {}, request);
}

bool ReceiveOffHelperPreview(std::wstring_view notice)
{
    const bool summary = notice.starts_with(SummaryPrefix);
    if (!summary && !notice.starts_with(DetailsPrefix)) return false;
    notice.remove_prefix(SummaryPrefix.size());
    const auto separator = notice.find(L' ');
    if (separator == std::wstring_view::npos || !pending.id || Clock::now() >= pending.deadline
        || notice.substr(0, separator) != std::to_wstring(pending.id)) return true;
    const auto fields = notice.substr(separator + 1);
    const auto first = fields.find(L'|');
    if (first == std::wstring_view::npos) return true;
    if (!summary)
    {
        if (pending.details.size() < 3) pending.details.emplace_back(fields.substr(0, first), fields.substr(first + 1));
        return true;
    }
    const auto second = fields.find(L'|', first + 1);
    if (second == std::wstring_view::npos) return true;
    const auto request = std::exchange(pending, PreviewRequest{});
    ShowPreview(fields.substr(0, first), fields.substr(first + 1, second - first - 1), fields.substr(second + 1), request);
    return true;
}
}
