#pragma once

#include <cstdint>

namespace UI::Character::RankedArenaNameplate
{
std::uint8_t Observe(const wchar_t* name);
float ExtraWidth(int lineHeight, std::uint8_t rank);
void Queue(int nameEnd, int top, int lineHeight, std::uint8_t rank);
void BeginFrame();
void Flush();
}
