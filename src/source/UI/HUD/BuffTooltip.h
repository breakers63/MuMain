#pragma once

#include <string>

namespace UI::RmlBridge
{
class ElementTooltip;
}

namespace UI::BuffTooltip
{
std::string IconDecorator(int effectId);
void ShowForEffect(int effectId, RmlBridge::ElementTooltip& tooltip, float anchorAt);
bool ShowForSkill(int skillType, RmlBridge::ElementTooltip& tooltip);
}
