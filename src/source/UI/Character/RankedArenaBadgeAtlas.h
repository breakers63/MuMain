#pragma once

#include <cstddef>

namespace UI::Character::RankedArenaBadgeAtlas
{
inline constexpr int Width = 512;
inline constexpr int Height = 256;
inline constexpr int CellWidth = 96;
inline constexpr int CellHeight = 112;
inline constexpr std::size_t Columns = 5;
inline constexpr float CellAspect = static_cast<float>(CellWidth) / CellHeight;
inline constexpr int CellLeft(std::size_t rank) { return static_cast<int>(rank % Columns) * CellWidth; }
inline constexpr int CellTop(std::size_t rank) { return static_cast<int>(rank / Columns) * CellHeight; }
}
