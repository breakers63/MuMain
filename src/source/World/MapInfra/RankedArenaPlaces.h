#pragma once

#include <string_view>

namespace World::RankedArenaPlaces
{
    enum class Room { Unnamed, Lorencia, Tarkan, Atlans, Devias };
    enum class Area { Arena, Lobby };

    constexpr Room RoomAt(int x, int y)
    {
        // Inclusive playable bounds, matching the four client World76 scenes.
        struct Bounds { int left, top, right, bottom; Room room; };
        constexpr Bounds scenes[] {
            {84, 59, 114, 84, Room::Lorencia},
            {85, 108, 114, 133, Room::Tarkan},
            {137, 59, 167, 84, Room::Atlans},
            {137, 108, 167, 133, Room::Devias},
        };
        for (const auto& scene : scenes)
            if (x >= scene.left && x <= scene.right && y >= scene.top && y <= scene.bottom)
                return scene.room;
        return Room::Unnamed;
    }

    constexpr const wchar_t* Title(Area area, std::string_view locale)
    {
        struct Labels { std::string_view locale; const wchar_t* arena; const wchar_t* lobby; };
        constexpr Labels titles[] {
            {"es", L"Arena clasificatoria", L"Sala de espera de Duelista"},
            {"de", L"Ranglisten-Arena", L"Duelista-Warteraum"},
            {"id", L"Arena Peringkat", L"Ruang Tunggu Duelista"},
            {"ja", L"ランクアリーナ", L"Duelista 待機室"},
            {"pl", L"Arena rankingowa", L"Poczekalnia Duelista"},
            {"pt", L"Arena classificatória", L"Sala de espera de Duelista"},
            {"ru", L"Рейтинговая арена", L"Зал ожидания Duelista"},
            {"tl", L"Ranked Arena", L"Hintayan ng Duelista"},
            {"uk", L"Рейтингова арена", L"Зала очікування Duelista"},
            {"zh-TW", L"排名競技場", L"Duelista 等候室"},
        };
        for (const auto& entry : titles)
            if (entry.locale == locale)
                return area == Area::Lobby ? entry.lobby : entry.arena;
        return area == Area::Lobby ? L"Duelista Waiting Room" : L"Ranked Arena";
    }
}
