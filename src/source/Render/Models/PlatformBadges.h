#pragma once
#include "WebPlatformBadge.h"
#include "UI/Character/NamePlateLayout.h"
#include "Render/Sprites/GlobalBitmap.h"
#include "Guild/GuildEmblemTexture.h"

#include <array>
#include <map>
#include <string>
#include <algorithm>

// Platform ids are shared with ParisClientPlatformHandlerPlugIn.
namespace ParisPlatform
{
    using Name = std::wstring;
    inline std::map<Name, int, std::less<>> Players;
    inline unsigned Received = 0;
    inline unsigned LastPoll = 0;
    inline bool InWorld = false;
    struct Badge { float X, Y, Size; int Platform; };
    inline std::array<Badge, 256> Frame;
    inline size_t Count = 0;

    inline constexpr unsigned GuildColors[16] = {
        0x000000,0x000000,0x808080,0xFFFFFF,0xFF0000,0xFF8000,0xFFFF00,0x80FF00,
        0x00FF00,0x00FF80,0x00FFFF,0x0080FF,0x0000FF,0x8000FF,0xFF00FF,0xFF0080 };
    struct GuildBadge { float X, Y, Size, HorizontalScale; GLuint Emblem; std::array<unsigned char, 64> Mark; };
    inline std::array<GuildBadge, 256> GuildFrame;
    inline size_t GuildCount = 0;
    inline void QueueGuild(float x, float top, float size, const unsigned char* mark, const wchar_t* guild, float horizontalScale = 1.f)
    {
        if (!mark || GuildCount >= GuildFrame.size()) return;
        auto& badge = GuildFrame[GuildCount++];
        badge.Emblem = Guild::Emblem::Texture(guild);
        badge.X = (std::max)(0.f, x - size * horizontalScale - UI::Character::NamePlateLayout::SideBadgeGap);
        badge.Y = top; badge.Size = size; badge.HorizontalScale = horizontalScale;
        std::copy_n(mark, badge.Mark.size(), badge.Mark.begin());
    }

    inline int Own()
    {
#if defined(__EMSCRIPTEN__) || defined(MU_WEB_BROWSER)
        return 4;
#elif defined(__ANDROID__)
        return 1;
#elif defined(__APPLE__)
        return 2;
#else
        return 3;
#endif
    }

    inline void BeginFrame() { Count = 0; GuildCount = 0; }

    inline int VisiblePlatform(const wchar_t* name, bool own)
    {
        if (own) return Own();
        if (timeGetTime() - Received >= 12000) return 0;
        const auto found = Players.find(name);
        return found != Players.end() && found->second >= 1 && found->second <= 4 ? found->second : 0;
    }

    inline float Queue(int platform, int x, int top, int lineHeight)
    {
        if (platform == 0 || Count >= Frame.size()) return static_cast<float>(x);
        const float size = UI::Character::NamePlateLayout::PlatformSize(lineHeight);
        const float left = x + UI::Character::NamePlateLayout::PlatformGap;
        Frame[Count++] = { left, top + (lineHeight - size) * .5f, size, platform };
        return left + size;
    }

    inline void Flush()
    {
        // Draw after all name backgrounds so guild labels cannot cover a badge.
        const bool depth = glIsEnabled(GL_DEPTH_TEST) == GL_TRUE;
        glDisable(GL_DEPTH_TEST);
        EnableAlphaTest();
        static constexpr const char* masks[4][12] = {
            { "001000000100", "000100001000", "000111111000", "001111111100",
              "011011110110", "011011110110", "011111111110", "011111111110",
              "011111111110", "011111111110", "011111111110", "000000000000" },
            { "000000110000", "000001100000", "001110011100", "011111111110",
              "111111111100", "111111111000", "111111111000", "111111111110",
              "011111111110", "011111111100", "001110111000", "000100010000" },
            { "111110111111", "111110111111", "111110111111", "111110111111",
              "111110111111", "000000000000", "111110111111", "111110111111",
              "111110111111", "111110111111", "111110111111", "111110111111" },
            { "000111111000", "001001100100", "010001100010", "100001100001",
              "100001100001", "111111111111", "111111111111", "100001100001",
              "100001100001", "010001100010", "001001100100", "000111111000" }
        };
        static constexpr float colors[4][3] = { {0.64f,0.90f,0.22f}, {0.95f,0.95f,0.95f},
            {0.08f,0.75f,0.94f}, {0.38f,0.78f,1.f} };
        for (size_t i = 0; i < GuildCount; ++i)
        {
            const auto& badge = GuildFrame[i];
            auto rectangle = [&](float x, float y, float w, float h, unsigned rgb) {
                RenderColorQuadARGB(x, y, w, h, 0xff000000u | rgb);
            };
            static GLuint frame = BITMAP_UNKNOWN;
            if (frame == BITMAP_UNKNOWN) frame = Bitmaps.LoadImage(L"Data\\Interface\\ParisTower\\mark-frame.tga", GL_LINEAR, GL_CLAMP_TO_EDGE);
            EnableAlphaTest();
            SetRenderColor(255,255,255,255);
            RenderBitmap(frame, badge.X, badge.Y, badge.Size * badge.HorizontalScale, badge.Size,
                0.f, 0.f, 1.f, 1.f);
            // Keep a continuous square edge when the ornamental texture is minified.
            const float width = badge.Size * badge.HorizontalScale;
            const float strokeX = badge.HorizontalScale;
            rectangle(badge.X, badge.Y, width, 1.f, 0xffcd56);
            rectangle(badge.X, badge.Y + badge.Size - 1.f, width, 1.f, 0xc88b2c);
            rectangle(badge.X, badge.Y, strokeX, badge.Size, 0xf7c353);
            rectangle(badge.X + width - strokeX, badge.Y, strokeX, badge.Size, 0xc88b2c);
            if (badge.Emblem != BITMAP_UNKNOWN)
            {
                EnableAlphaTest();
                SetRenderColor(255,255,255,255);
                RenderBitmap(badge.Emblem, badge.X + 2.f * badge.HorizontalScale, badge.Y + 2.f,
                             (badge.Size - 4.f) * badge.HorizontalScale, badge.Size - 4.f);
                
                continue;
            }
            const float cell = (badge.Size - 4.f) / 8.f;
            for (size_t n = 0; n < badge.Mark.size(); ++n)
            {
                const auto index = badge.Mark[n];
                if (index == 0 || index >= 16) continue;
                rectangle(badge.X + (2.f + (n % 8) * cell) * badge.HorizontalScale,
                    badge.Y + 2.f + (n / 8) * cell, cell * badge.HorizontalScale, cell, GuildColors[index]);
            }
        }
        for (size_t i = 0; i < Count; ++i)
        {
            const auto& badge = Frame[i];
            if (badge.Platform == 4) {
                unsigned ink = 0;
                WebMark::Draw(badge.X, badge.Y, badge.Size, 1.f,
                    [&](float x, float y, float w, float h) { RenderColorQuadARGB(x,y,w,h,ink); },
                    [&](float r, float g, float b) {
                        ink = 0xff000000u | (unsigned(r * 255.f + .5f) << 16) |
                            (unsigned(g * 255.f + .5f) << 8) | unsigned(b * 255.f + .5f);
                    });
                continue;
            }
            const auto* color = colors[badge.Platform - 1];
            SetRenderColor(static_cast<BYTE>(color[0] * 255.f),
                static_cast<BYTE>(color[1] * 255.f), static_cast<BYTE>(color[2] * 255.f), 255);
            const float pixel = badge.Size / 12.f;
            for (int row = 0; row < 12; ++row)
            {
                const char* mask = masks[badge.Platform - 1][row];
                int col = 0;
                while (col < 12)
                {
                    if (mask[col] != '1') { ++col; continue; }
                    const int start = col;
                    while (col < 12 && mask[col] == '1') ++col;
                    RenderColorQuadARGB(badge.X + start * pixel, badge.Y + row * pixel,
                        (col - start) * pixel, pixel, 0xff000000u |
                        (static_cast<unsigned>(color[0] * 255.f) << 16) |
                        (static_cast<unsigned>(color[1] * 255.f) << 8) | static_cast<unsigned>(color[2] * 255.f));
                }
            }
        }
        SetRenderColor(255, 255, 255, 255);
        EndRenderColor();
        EnableAlphaTest();
        if (depth) glEnable(GL_DEPTH_TEST);
    }

    inline void Reset()
    {
        Players.clear();
        Received = LastPoll = 0;
        InWorld = false;
        Count = 0;
    }
}
