#pragma once

#include <cstdint>

namespace UI::Character::RankedArenaNameplate
{
std::uint8_t Observe(const wchar_t* name);
void Queue(float left, float top, float squareSize, std::uint8_t rank);
void BeginFrame();
void Flush();
}
