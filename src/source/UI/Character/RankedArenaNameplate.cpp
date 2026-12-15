#include "stdafx.h"

#include "UI/Character/RankedArenaNameplate.h"
#include "UI/Character/RankedArenaBadgeAtlas.h"
#include "UI/Character/RankedArenaEmblem.h"
#include "Network/Paris/RankedArenaBadges.h"
#include "Core/Platform/WinCompat.h"
#include "Render/Sprites/GlobalBitmap.h"
#include "Render/Textures/ZzzOpenglUtil.h"

#include <algorithm>
#include <array>

namespace UI::Character::RankedArenaNameplate
{
namespace
{
namespace Atlas = RankedArenaBadgeAtlas;
namespace Emblem = RankedArenaEmblem;
constexpr wchar_t AtlasPath[] = L"Data\\Interface\\RankedArena\\duelist.tga";
struct Sprite
{
    int left, top, width, height;
};

constexpr Sprite NameplateSprite(std::uint8_t rank)
{
    constexpr Sprite Shield{6, 4, 85, 104};
    constexpr Sprite Star{1, 5, 95, 101};
    const auto crop = Emblem::Labels[rank] == "*" ? Star : Shield;
    return { Atlas::CellLeft(rank) + crop.left, Atlas::CellTop(rank) + crop.top, crop.width, crop.height };
}

struct Badge
{
    float x, y, width, height;
    Sprite sprite;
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

void Queue(float left, float top, float squareSize, std::uint8_t rank)
{
    if (count == badges.size() || !Emblem::IsKnown(rank) || squareSize <= 0.f) return;

    const float x = ConvertPositionX(left);
    const float y = ConvertPositionY(top);
    const float boxWidth = ConvertX(squareSize);
    const float boxHeight = ConvertY(squareSize);
    if (boxWidth <= 0.f || boxHeight <= 0.f || x < 0.f || y < 0.f ||
        x + boxWidth > WindowWidth || y + boxHeight > WindowHeight) return;

    const Sprite sprite = NameplateSprite(rank);
    const float aspect = static_cast<float>(sprite.width) / sprite.height;
    const float height = (std::min)(boxHeight, boxWidth / aspect);
    const float width = height * aspect;
    badges[count++] = {x + (boxWidth - width) * .5f, y + (boxHeight - height) * .5f, width, height, sprite};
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
        RenderBitmap(image, badge.x, badge.y, badge.width, badge.height,
            static_cast<float>(badge.sprite.left) / Atlas::Width,
            static_cast<float>(badge.sprite.top) / Atlas::Height,
            static_cast<float>(badge.sprite.width) / Atlas::Width,
            static_cast<float>(badge.sprite.height) / Atlas::Height, false, false);
    }
}
}
