#pragma once

#include <array>
#include <cstdint>
#include <string_view>

namespace UI::Character::RankedArenaEmblem
{
    constexpr std::array<std::string_view, 10> Labels{ "F", "E", "D", "C", "B", "A", "S", "S+", "SSS", "*" };
    constexpr std::array<std::uint32_t, 10> Highlights{
        0xD0BDA0, 0xC8D0CF, 0x96BA99, 0x91BFDB, 0xC0A8E7,
        0xF2AC82, 0xF2CB77, 0xF9D988, 0xFFEAB1, 0xFFF3CB,
    };

    constexpr bool IsKnown(std::uint8_t rank) { return rank < Labels.size(); }

    inline float Width(float height, float aspect, std::uint8_t rank)
    {
        if (!IsKnown(rank)) return 0.f;
        const auto label = Labels[rank];
        const std::size_t columns = label == "*" ? 12 : label.size() * 4 + 6;
        return height * aspect * static_cast<float>(columns) / 9.f;
    }

    constexpr std::array<std::uint8_t, 5> Glyph(char symbol)
    {
        switch (symbol)
        {
        case 'F': return { 7, 4, 6, 4, 4 };
        case 'E': return { 7, 4, 6, 4, 7 };
        case 'D': return { 6, 5, 5, 5, 6 };
        case 'C': return { 3, 4, 4, 4, 3 };
        case 'B': return { 6, 5, 6, 5, 6 };
        case 'A': return { 2, 5, 7, 5, 5 };
        case 'S': return { 3, 4, 2, 1, 6 };
        case '+': return { 0, 2, 7, 2, 0 };
        case '*': return { 4, 4, 31, 14, 17 };
        default: return {};
        }
    }

    template<class Rectangle>
    void Draw(float x, float y, float height, float aspect, std::uint8_t rank, Rectangle&& rectangle)
    {
        if (!IsKnown(rank)) return;

        const float pixelY = height / 9.f;
        const float pixelX = pixelY * aspect;
        const float width = Width(height, aspect, rank);
        const auto tile = [&](float left, float top, float w, float h, std::uint32_t color)
        {
            rectangle(x + left, y + top, w, h, color);
        };

        // A two-step edge keeps the plaque readable at nameplate size.
        tile(pixelX, 0.f, width - 2.f * pixelX, height, 0xC19B53);
        tile(0.f, pixelY, width, height - 2.f * pixelY, 0x7E5B30);
        tile(pixelX, pixelY, width - 2.f * pixelX, height - 2.f * pixelY, 0x1C1510);
        tile(2.f * pixelX, pixelY, width - 4.f * pixelX, pixelY, 0x43301B);

        const auto label = Labels[rank];
        for (std::size_t letter = 0; letter < label.size(); ++letter)
        {
            const auto mask = Glyph(label[letter]);
            const int columns = label[letter] == '*' ? 5 : 3;
            for (std::size_t row = 0; row < mask.size(); ++row)
            {
                for (int col = 0; col < columns; ++col)
                {
                    if (mask[row] & (1 << (columns - col - 1)))
                    {
                        tile((3.f + 4.f * static_cast<float>(letter) + col) * pixelX,
                            (2.f + static_cast<float>(row)) * pixelY, pixelX, pixelY, Highlights[rank]);
                    }
                }
            }
        }
    }
}
