#pragma once

#include "UI/Dialogs/GenericConfirmDialog.h"
#include "I18N/All.h"

inline void ShowParisShopNotice(const std::wstring& title, const std::wstring& message)
{
    mu::ui::window::GenericDialogConfig config;
    config.title = title;
    config.lines = {{message, false}};
    config.primaryLabel = I18N::Game::OK;
    config.shopNotice = true;
    mu::ui::window::g_pGenericConfirmDialog->Show(std::move(config));
}
