#include "stdafx.h"

#include "UI/Character/RankedArenaNameplate.h"
#include "UI/Character/RankedArenaBadgeAtlas.h"
#include "UI/Character/RankedArenaEmblem.h"
#include "Network/Paris/RankedArenaBadges.h"
#include "Core/Platform/WinCompat.h"
#include "Render/Sprites/GlobalBitmap.h"
#include "Render/Textures/ZzzOpenglUtil.h"

#include <array>

namespace UI::Character::RankedArenaNameplate
{
namespace
{
namespace Atlas = RankedArenaBadgeAtlas;
namespace Emblem = RankedArenaEmblem;
constexpr wchar_t AtlasPath[] = L"Data\\Interface\\RankedArena\\duelist.tga";
constexpr float RankGap = 3.f;
constexpr float BadgeScale = 1.f;

struct Badge
{
    float x, y, height;
    std::uint8_t rank;
};

std::array<Badge, 160> badges;
std::size_t count = 0;
}

std::uint8_t Observe(const wchar_t* name)
{
    if (!name || !name[0]) return RankedArenaBadges::Unknown;
    std::array<char, RankedArenaBadges::NameBytes> utf8{};
    const int bytes = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, name, -1,
        utf8.data(), static_cast<int>(utf8.size()), nullptr, nullptr);
    if (bytes <= 1) return RankedArenaBadges::Unknown;
    return RankedArenaBadges::Observe({utf8.data(), static_cast<std::size_t>(bytes - 1)});
}

float ExtraWidth(int lineHeight, std::uint8_t rank)
{
    if (!Emblem::IsKnown(rank)) return 0.f;
    return RankGap + lineHeight * BadgeScale * Atlas::CellAspect;
}

void Queue(int nameEnd, int top, int lineHeight, std::uint8_t rank)
{
    if (count == badges.size() || !Emblem::IsKnown(rank)) return;
    const float size = lineHeight * BadgeScale;
    badges[count++] = {nameEnd + RankGap, top + (lineHeight - size) * .5f, size, rank};
}

void BeginFrame()
{
    count = 0;
}

void Flush()
{
    if (count == 0) return;
    static const GLuint image = Bitmaps.LoadImage(AtlasPath, GL_LINEAR, GL_CLAMP_TO_EDGE);
    if (image == BITMAP_UNKNOWN) return;

    SetRenderColor(255, 255, 255, 255);
    for (std::size_t i = 0; i < count; ++i)
    {
        const Badge& badge = badges[i];
        RenderBitmap(image, badge.x, badge.y, badge.height * Atlas::CellAspect, badge.height,
            static_cast<float>(Atlas::CellLeft(badge.rank)) / Atlas::Width,
            static_cast<float>(Atlas::CellTop(badge.rank)) / Atlas::Height,
            static_cast<float>(Atlas::CellWidth) / Atlas::Width,
            static_cast<float>(Atlas::CellHeight) / Atlas::Height);
    }
}
}
