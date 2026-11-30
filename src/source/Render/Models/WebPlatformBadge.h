#pragma once
#include <initializer_list>

namespace ParisPlatform::WebMark
{
// At nameplate size, one equator and two meridians remain distinct.
constexpr int Side = 11;
constexpr const char* Rows[Side] = {
    "00001110000",
    "00112121100",
    "01212221210",
    "01212221210",
    "12212221221",
    "11111111111",
    "12212221221",
    "01212221210",
    "01212221210",
    "00112121100",
    "00001110000",
};

template<class DrawRectangle, class SetColor>
void Draw(float x, float y, float size, float horizontalScale, DrawRectangle rectangle, SetColor color)
{
    const float cell = size / Side;
    for (char ink : {'2', '1'}) {
        if (ink == '2') color(7.f / 255.f, 81.f / 255.f, 152.f / 255.f);
        else color(97.f / 255.f, 199.f / 255.f, 1.f);
        for (int row = 0; row < Side; ++row) {
            int column = 0;
            while (column < Side) {
                if (Rows[row][column] != ink) { ++column; continue; }
                const int start = column;
                while (column < Side && Rows[row][column] == ink) ++column;
                rectangle(x + start * cell * horizontalScale, y + row * cell,
                          (column - start) * cell * horizontalScale, cell);
            }
        }
    }
}
}
