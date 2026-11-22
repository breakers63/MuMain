#pragma once

#include <cstdint>

namespace UI::CryWolf
{
void ShowContractPrompt(bool confirmation);
void SetCountdown(std::uint8_t hour, std::uint8_t minute);
}
