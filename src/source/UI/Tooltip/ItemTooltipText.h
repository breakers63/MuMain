#pragma once

#include "UI/RmlBridge/RmlTooltip.h"

struct tagITEM;

namespace UI::Tooltip
{
// Builds the same stats and rarity rows used by the inventory tooltip without opening it.
std::vector<RmlBridge::Tooltip::Line> CollectMarketItemText(const tagITEM& item);
std::vector<RmlBridge::Tooltip::Line> ReadMarketItemText(int lineCount, const tagITEM& item);
}
