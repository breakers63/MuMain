#pragma once
#include <algorithm>

namespace UI::Character::NamePlateLayout
{
inline float PlatformSize(int lineHeight) { return (std::max)(6.f, lineHeight * .8f); }
inline float GuildNominalSize(int lineHeight) { return lineHeight * 1.65f; }
inline constexpr float PlatformGap = 6.f;
inline constexpr float SideBadgeGap = 4.f;
struct Placement { int NameX; float GuildTop, GuildSize; };
inline Placement Arrange(int left, int width, int nameWidth, int nameTop, int lineHeight,
    int blockTop, bool platformVisible, float horizontalScale = 1.f)
{
    const float rowWidth = nameWidth + (platformVisible ? (PlatformGap + PlatformSize(lineHeight)) * horizontalScale : 0.f);
    const int nameX = static_cast<int>(left + (width - rowWidth) * .5f + .5f);
    const float height = nameTop - blockTop + lineHeight;
    const float guildSize = (std::min)(height, GuildNominalSize(lineHeight));
    return {nameX, blockTop + (height - guildSize) * .5f, guildSize};
}
} // namespace UI::Character::NamePlateLayout
