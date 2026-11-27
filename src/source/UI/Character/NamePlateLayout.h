#pragma once
#include <algorithm>

namespace UI::Character::NamePlateLayout
{
inline float PlatformSize(int lineHeight) { return (std::max)(6.f, lineHeight * .8f); }
inline constexpr float PlatformGap = 6.f;
struct Placement { int NameX; float GuildTop, GuildSize; };
inline Placement Arrange(int left, int width, int nameWidth, int nameTop, int lineHeight,
    int blockTop, bool player, float horizontalScale = 1.f)
{
    constexpr float GuildScale = 1.65f;
    const float rowWidth = nameWidth + (player ? (PlatformGap + PlatformSize(lineHeight)) * horizontalScale : 0.f);
    const int nameX = static_cast<int>(left + (width - rowWidth) * .5f + .5f);
    const float height = nameTop - blockTop + lineHeight;
    const float guildSize = (std::min)(height, lineHeight * GuildScale);
    return {nameX, blockTop + (height - guildSize) * .5f, guildSize};
}
} // namespace UI::Character::NamePlateLayout
