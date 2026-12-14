#pragma once

#include "I18N/All.h"

#include <SDL3/SDL_stdinc.h>

#include <array>
#include <cstdint>
#include <fstream>
#include <string>
#include <string_view>
#include <utility>

namespace UI::ParisBuffText
{
    enum class Label
    {
        Time, Remaining, Ends, Permanent, Active, MasterExperience, Drop, Enhanced, Mastery,
        Days, Hours, Minutes, Seconds, Proficiency,
    };

    using Translation = std::array<const wchar_t*, 11>;

    // Locale order matches the language selector shared by the Helper.
    inline constexpr std::array<std::string_view, 11> Locales{
        "en", "de", "es", "id", "ja", "pl", "pt", "ru", "tl", "uk", "zh-TW",
    };

    inline constexpr Translation Headings[]{
        {L"Time", L"Zeit", L"Tiempo", L"Waktu",
            L"\u6642\u9593", L"Czas", L"Tempo", L"\u0412\u0440\u0435\u043c\u044f",
            L"Oras", L"\u0427\u0430\u0441", L"\u6642\u9593"},
        {L"Remaining", L"Verbleibend", L"Tiempo restante", L"Tersisa",
            L"\u6b8b\u308a\u6642\u9593", L"Pozosta\u0142o", L"Restante", L"\u041e\u0441\u0442\u0430\u043b\u043e\u0441\u044c",
            L"Natitirang oras", L"\u0417\u0430\u043b\u0438\u0448\u0438\u043b\u043e\u0441\u044c", L"\u5269\u9918\u6642\u9593"},
        {L"Ends at", L"Endet um", L"Finaliza a las", L"Berakhir pukul",
            L"\u7d42\u4e86\u6642\u523b", L"Koniec o", L"Termina \u00e0s", L"\u0414\u043e",
            L"Matatapos sa", L"\u0414\u043e", L"\u7d50\u675f\u6642\u9593"},
        {L"Permanent", L"Dauerhaft", L"Permanente", L"Permanen",
            L"\u6c38\u7d9a", L"Sta\u0142y", L"Permanente", L"\u041f\u043e\u0441\u0442\u043e\u044f\u043d\u043d\u044b\u0439",
            L"Permanente", L"\u041f\u043e\u0441\u0442\u0456\u0439\u043d\u0438\u0439", L"\u6c38\u4e45"},
        {L"Active effect", L"Aktiver Effekt", L"Efecto activo", L"Efek aktif",
            L"\u6709\u52b9\u306a\u52b9\u679c", L"Aktywny efekt", L"Efeito ativo", L"\u0410\u043a\u0442\u0438\u0432\u043d\u044b\u0439 \u044d\u0444\u0444\u0435\u043a\u0442",
            L"Aktibong epekto", L"\u0410\u043a\u0442\u0438\u0432\u043d\u0438\u0439 \u0435\u0444\u0435\u043a\u0442", L"\u751f\u6548\u6548\u679c"},
        {L"Master EXP", L"Meister-EP", L"EXP maestro", L"EXP Master",
            L"\u30de\u30b9\u30bf\u30fc\u7d4c\u9a13\u5024", L"PD mistrza", L"EXP mestre", L"\u041c\u0430\u0441\u0442\u0435\u0440-\u043e\u043f\u044b\u0442",
            L"Master EXP", L"\u0414\u043e\u0441\u0432\u0456\u0434 \u043c\u0430\u0439\u0441\u0442\u0440\u0430", L"\u5927\u5e2b\u7d93\u9a57"},
        {L"Item drop", L"Gegenstandsbeute", L"Botin", L"Drop item",
            L"\u30a2\u30a4\u30c6\u30e0\u30c9\u30ed\u30c3\u30d7", L"\u0141up", L"Drop de itens", L"\u0414\u043e\u0431\u044b\u0447\u0430",
            L"Nahuhulog na item", L"\u0417\u0434\u043e\u0431\u0438\u0447", L"\u7269\u54c1\u6389\u843d"},
        {L"Enhanced", L"Verst\u00e4rkt", L"Mejorado", L"Diperkuat",
            L"\u5f37\u5316", L"Wzmocniono", L"Aprimorado", L"\u0423\u0441\u0438\u043b\u0435\u043d\u043e",
            L"Pinalakas", L"\u041f\u043e\u0441\u0438\u043b\u0435\u043d\u043e", L"\u5f37\u5316"},
        {L"Mastery", L"Meisterschaft", L"Maestria", L"Penguasaan",
            L"\u30de\u30b9\u30bf\u30fc", L"Mistrzostwo", L"Maestria", L"\u041c\u0430\u0441\u0442\u0435\u0440\u0441\u0442\u0432\u043e",
            L"Dalubhasa", L"\u041c\u0430\u0439\u0441\u0442\u0435\u0440\u043d\u0456\u0441\u0442\u044c", L"\u7cbe\u901a"},
        {L"d", L"T", L"d", L"hri", L"\u65e5", L"d", L"d", L"\u0434", L"a", L"\u0434", L"\u5929"},
        {L"h", L"Std", L"h", L"jam", L"\u6642\u9593", L"godz", L"h", L"\u0447", L"o", L"\u0433\u043e\u0434", L"\u5c0f\u6642"},
        {L"min", L"Min", L"min", L"mnt", L"\u5206", L"min", L"min", L"\u043c\u0438\u043d", L"min", L"\u0445\u0432", L"\u5206"},
        {L"s", L"Sek", L"s", L"dtk", L"\u79d2", L"s", L"s", L"\u0441", L"s", L"\u0441", L"\u79d2"},
        {L"Proficiency", L"\u00dcbung", L"Pericia", L"Kemahiran", L"\u719f\u7df4", L"Bieg\u0142o\u015b\u0107",
            L"Profici\u00eancia", L"\u0412\u043b\u0430\u0434\u0435\u043d\u0438\u0435", L"Kasanayan", L"\u0412\u043f\u0440\u0430\u0432\u043d\u0456\u0441\u0442\u044c", L"\u719f\u7df4"},
    };

    static_assert(sizeof(Headings) / sizeof(Headings[0]) == static_cast<std::size_t>(Label::Proficiency) + 1);

    struct EffectTranslation
    {
        int id;
        Translation labels;
    };

    // IDs are the Season Six effect numbers carried by the game server, not skill IDs.
    inline constexpr EffectTranslation Effects[]{
        {1, {L"Greater Damage", L"Erh\u00f6hter Schaden", L"Aumentar dano", L"Peningkatan damage",
            L"\u653b\u6483\u529b\u5f37\u5316", L"Zwi\u0119kszone obra\u017cenia", L"Aumentar dano", L"\u0423\u0441\u0438\u043b\u0435\u043d\u0438\u0435 \u0443\u0440\u043e\u043d\u0430",
            L"Dagdag pinsala", L"\u041f\u043e\u0441\u0438\u043b\u0435\u043d\u043d\u044f \u0448\u043a\u043e\u0434\u0438", L"\u63d0\u5347\u50b7\u5bb3"}},
        {2, {L"Greater Defense", L"Erh\u00f6hte Verteidigung", L"Aumentar defensa", L"Peningkatan pertahanan",
            L"\u9632\u5fa1\u529b\u5f37\u5316", L"Zwi\u0119kszona obrona", L"Aumentar defesa", L"\u0423\u0441\u0438\u043b\u0435\u043d\u0438\u0435 \u0437\u0430\u0449\u0438\u0442\u044b",
            L"Dagdag depensa", L"\u041f\u043e\u0441\u0438\u043b\u0435\u043d\u043d\u044f \u0437\u0430\u0445\u0438\u0441\u0442\u0443", L"\u63d0\u5347\u9632\u79a6"}},
        {3, {L"Elf Soldier Buff", L"Segen der Elfensoldatin", L"Buff de Soldado Elfa", L"Berkah prajurit elf",
            L"\u30a8\u30eb\u30d5\u5175\u306e\u795d\u798f", L"B\u0142ogos\u0142awie\u0144stwo elfiej stra\u017cniczki", L"B\u00f4nus da Soldada Elfa", L"\u0411\u043b\u0430\u0433\u043e\u0441\u043b\u043e\u0432\u0435\u043d\u0438\u0435 \u044d\u043b\u044c\u0444\u0438\u0439\u043a\u0438",
            L"Basbas ng sundalong duwende", L"\u0411\u043b\u0430\u0433\u043e\u0441\u043b\u043e\u0432\u0435\u043d\u043d\u044f \u0435\u043b\u044c\u0444\u0456\u0439\u043a\u0438", L"\u7cbe\u9748\u58eb\u5175\u795d\u798f"}},
        {4, {L"Soul Barrier", L"Seelenbarriere", L"Barrera de alma", L"Penghalang jiwa",
            L"\u30bd\u30a6\u30eb\u30d0\u30ea\u30a2", L"Bariera duszy", L"Barreira de alma", L"\u0411\u0430\u0440\u044c\u0435\u0440 \u0434\u0443\u0448\u0438",
            L"Harang ng kaluluwa", L"\u0411\u0430\u0440'\u0454\u0440 \u0434\u0443\u0448\u0456", L"\u9748\u9b42\u5c4f\u969c"}},
        {5, {L"Increase Critical Damage", L"Kritischer Schaden", L"Aumentar dano critico", L"Peningkatan damage kritis",
            L"\u30af\u30ea\u30c6\u30a3\u30ab\u30eb\u30c0\u30e1\u30fc\u30b8\u5f37\u5316", L"Wzrost obra\u017ce\u0144 krytycznych", L"Aumentar dano cr\u00edtico", L"\u0423\u0441\u0438\u043b\u0435\u043d\u0438\u0435 \u043a\u0440\u0438\u0442\u0438\u0447\u0435\u0441\u043a\u043e\u0433\u043e \u0443\u0440\u043e\u043d\u0430",
            L"Dagdag kritikal na pinsala", L"\u041f\u043e\u0441\u0438\u043b\u0435\u043d\u043d\u044f \u043a\u0440\u0438\u0442\u0438\u0447\u043d\u043e\u0457 \u0448\u043a\u043e\u0434\u0438", L"\u63d0\u5347\u81f4\u547d\u50b7\u5bb3"}},
        {6, {L"Infinity Arrow", L"Unendlicher Pfeil", L"Flecha infinita", L"Panah tanpa batas",
            L"\u7121\u9650\u306e\u77e2", L"Niesko\u0144czona strza\u0142a", L"Flecha infinita", L"\u0411\u0435\u0441\u043a\u043e\u043d\u0435\u0447\u043d\u0430\u044f \u0441\u0442\u0440\u0435\u043b\u0430",
            L"Walang hanggang palaso", L"\u041d\u0435\u0441\u043a\u0456\u043d\u0447\u0435\u043d\u043d\u0430 \u0441\u0442\u0440\u0456\u043b\u0430", L"\u7121\u9650\u7bad\u77e2"}},
        {7, {L"AG Recovery", L"AG-Regeneration", L"Recuperacion de AG", L"Pemulihan AG",
            L"AG\u56de\u5fa9", L"Regeneracja AG", L"Recupera\u00e7\u00e3o de AG", L"\u0412\u043e\u0441\u0441\u0442\u0430\u043d\u043e\u0432\u043b\u0435\u043d\u0438\u0435 AG",
            L"Pagbawi ng AG", L"\u0412\u0456\u0434\u043d\u043e\u0432\u043b\u0435\u043d\u043d\u044f AG", L"AG \u6062\u5fa9"}},
        {8, {L"Swell Life", L"Leben st\u00e4rken", L"Aumentar Vida", L"Peningkatan HP",
            L"\u751f\u547d\u529b\u5f37\u5316", L"Zwi\u0119kszenie \u017cycia", L"Expandir vida", L"\u0423\u0432\u0435\u043b\u0438\u0447\u0435\u043d\u0438\u0435 \u0437\u0434\u043e\u0440\u043e\u0432\u044c\u044f",
            L"Dagdag buhay", L"\u0417\u0431\u0456\u043b\u044c\u0448\u0435\u043d\u043d\u044f \u0437\u0434\u043e\u0440\u043e\u0432'\u044f", L"\u63d0\u5347\u751f\u547d"}},
        {9, {L"Mana Increase", L"Mana erh\u00f6hen", L"Aumentar mana", L"Peningkatan mana",
            L"\u30de\u30ca\u5f37\u5316", L"Zwi\u0119kszenie many", L"Aumentar mana", L"\u0423\u0432\u0435\u043b\u0438\u0447\u0435\u043d\u0438\u0435 \u043c\u0430\u043d\u044b",
            L"Dagdag mana", L"\u0417\u0431\u0456\u043b\u044c\u0448\u0435\u043d\u043d\u044f \u043c\u0430\u043d\u0438", L"\u63d0\u5347\u9b54\u529b"}},
        {10, {L"Potion of Bless", L"Segenstrank", L"Pocion Bless", L"Ramuan Bless",
            L"\u795d\u798f\u306e\u30dd\u30fc\u30b7\u30e7\u30f3", L"Eliksir Bless", L"Po\u00e7\u00e3o Bless", L"\u0417\u0435\u043b\u044c\u0435 Bless",
            L"Gayumang Bless", L"\u0417\u0456\u043b\u043b\u044f Bless", L"\u795d\u798f\u85e5\u6c34"}},
        {11, {L"Potion of Soul", L"Seelentrank", L"Pocion Soul", L"Ramuan Soul",
            L"\u970a\u9b42\u306e\u30dd\u30fc\u30b7\u30e7\u30f3", L"Eliksir Soul", L"Po\u00e7\u00e3o Soul", L"\u0417\u0435\u043b\u044c\u0435 Soul",
            L"Gayumang Soul", L"\u0417\u0456\u043b\u043b\u044f Soul", L"\u9748\u9b42\u85e5\u6c34"}},
        {12, {L"Dispel Magic", L"Magie bannen", L"Disipar magia", L"Menangkal sihir",
            L"\u9b54\u6cd5\u89e3\u9664", L"Rozproszenie magii", L"Dissipar magia", L"\u0420\u0430\u0441\u0441\u0435\u0438\u0432\u0430\u043d\u0438\u0435 \u043c\u0430\u0433\u0438\u0438",
            L"Pag-alis ng mahika", L"\u0420\u043e\u0437\u0441\u0456\u044e\u0432\u0430\u043d\u043d\u044f \u043c\u0430\u0433\u0456\u0457", L"\u89e3\u9664\u9b54\u6cd5"}},
        {18, {L"Cloaking", L"Tarnung", L"Invisibilidad", L"Penyamaran",
            L"\u900f\u660e\u5316", L"Niewidzialno\u015b\u0107", L"Invisibilidade", L"\u041d\u0435\u0432\u0438\u0434\u0438\u043c\u043e\u0441\u0442\u044c",
            L"Pagiging di nakikita", L"\u041d\u0435\u0432\u0438\u0434\u0438\u043c\u0456\u0441\u0442\u044c", L"\u96b1\u8eab"}},
        {29, {L"Seal of Ascension", L"Siegel des Aufstiegs", L"Sello de ascenso", L"Segel kenaikan",
            L"\u4e0a\u6607\u306e\u5370\u7ae0", L"Piecz\u0119\u0107 awansu", L"Selo de ascens\u00e3o", L"\u041f\u0435\u0447\u0430\u0442\u044c \u0432\u043e\u0441\u0445\u043e\u0436\u0434\u0435\u043d\u0438\u044f",
            L"Tatak ng pag-angat", L"\u041f\u0435\u0447\u0430\u0442\u043a\u0430 \u043f\u0456\u0434\u043d\u0435\u0441\u0435\u043d\u043d\u044f", L"\u4e0a\u5347\u5370\u7ae0"}},
        {30, {L"Seal of Wealth", L"Siegel des Reichtums", L"Sello de riqueza", L"Segel kekayaan",
            L"\u5bcc\u306e\u5370\u7ae0", L"Piecz\u0119\u0107 bogactwa", L"Selo de riqueza", L"\u041f\u0435\u0447\u0430\u0442\u044c \u0431\u043e\u0433\u0430\u0442\u0441\u0442\u0432\u0430",
            L"Tatak ng yaman", L"\u041f\u0435\u0447\u0430\u0442\u043a\u0430 \u0431\u0430\u0433\u0430\u0442\u0441\u0442\u0432\u0430", L"\u8ca1\u5bcc\u5370\u7ae0"}},
        {31, {L"Seal of Sustenance", L"Siegel der Ausdauer", L"Sello de sustento", L"Segel ketahanan",
            L"\u7dad\u6301\u306e\u5370\u7ae0", L"Piecz\u0119\u0107 wytrwa\u0142o\u015bci", L"Selo de sustento", L"\u041f\u0435\u0447\u0430\u0442\u044c \u0441\u0442\u043e\u0439\u043a\u043e\u0441\u0442\u0438",
            L"Tatak ng tibay", L"\u041f\u0435\u0447\u0430\u0442\u043a\u0430 \u0432\u0438\u0442\u0440\u0438\u0432\u0430\u043b\u043e\u0441\u0442\u0456", L"\u7dad\u6301\u5370\u7ae0"}},
        {44, {L"Scroll of Quickness", L"Schriftrolle der Schnelligkeit", L"Pergamino de rapidez", L"Gulir kecepatan",
            L"\u4fca\u654f\u306e\u5dfb\u7269", L"Zw\u00f3j szybko\u015bci", L"Pergaminho de velocidade", L"\u0421\u0432\u0438\u0442\u043e\u043a \u0441\u043a\u043e\u0440\u043e\u0441\u0442\u0438",
            L"Balumbon ng bilis", L"\u0421\u0443\u0432\u0456\u0439 \u0448\u0432\u0438\u0434\u043a\u043e\u0441\u0442\u0456", L"\u901f\u5ea6\u5377\u8ef8"}},
        {45, {L"Scroll of Defense", L"Schriftrolle der Verteidigung", L"Pergamino de defensa", L"Gulir pertahanan",
            L"\u9632\u5fa1\u306e\u5dfb\u7269", L"Zw\u00f3j obrony", L"Pergaminho de defesa", L"\u0421\u0432\u0438\u0442\u043e\u043a \u0437\u0430\u0449\u0438\u0442\u044b",
            L"Balumbon ng depensa", L"\u0421\u0443\u0432\u0456\u0439 \u0437\u0430\u0445\u0438\u0441\u0442\u0443", L"\u9632\u79a6\u5377\u8ef8"}},
        {46, {L"Scroll of Wrath", L"Schriftrolle des Zorns", L"Pergamino de ira", L"Gulir amarah",
            L"\u61a4\u6012\u306e\u5dfb\u7269", L"Zw\u00f3j gniewu", L"Pergaminho de ira", L"\u0421\u0432\u0438\u0442\u043e\u043a \u0433\u043d\u0435\u0432\u0430",
            L"Balumbon ng poot", L"\u0421\u0443\u0432\u0456\u0439 \u0433\u043d\u0456\u0432\u0443", L"\u61a4\u6012\u5377\u8ef8"}},
        {47, {L"Scroll of Wizardry", L"Schriftrolle der Magie", L"Pergamino de hechiceria", L"Gulir sihir",
            L"\u9b54\u529b\u306e\u5dfb\u7269", L"Zw\u00f3j magii", L"Pergaminho de magia", L"\u0421\u0432\u0438\u0442\u043e\u043a \u043c\u0430\u0433\u0438\u0438",
            L"Balumbon ng mahika", L"\u0421\u0443\u0432\u0456\u0439 \u043c\u0430\u0433\u0456\u0457", L"\u9b54\u529b\u5377\u8ef8"}},
        {48, {L"Scroll of Health", L"Schriftrolle des Lebens", L"Pergamino de vida", L"Gulir kehidupan",
            L"\u751f\u547d\u306e\u5dfb\u7269", L"Zw\u00f3j \u017cycia", L"Pergaminho de vida", L"\u0421\u0432\u0438\u0442\u043e\u043a \u0437\u0434\u043e\u0440\u043e\u0432\u044c\u044f",
            L"Balumbon ng buhay", L"\u0421\u0443\u0432\u0456\u0439 \u0437\u0434\u043e\u0440\u043e\u0432'\u044f", L"\u751f\u547d\u5377\u8ef8"}},
        {49, {L"Scroll of Mana", L"Schriftrolle des Manas", L"Pergamino de mana", L"Gulir mana",
            L"\u30de\u30ca\u306e\u5dfb\u7269", L"Zw\u00f3j many", L"Pergaminho de mana", L"\u0421\u0432\u0438\u0442\u043e\u043a \u043c\u0430\u043d\u044b",
            L"Balumbon ng mana", L"\u0421\u0443\u0432\u0456\u0439 \u043c\u0430\u043d\u0438", L"\u9b54\u529b\u6062\u5fa9\u5377\u8ef8"}},
        {55, {L"Poison", L"Vergiftung", L"Veneno", L"Racun",
            L"\u6bd2", L"Zatrucie", L"Veneno", L"\u041e\u0442\u0440\u0430\u0432\u043b\u0435\u043d\u0438\u0435",
            L"Lason", L"\u041e\u0442\u0440\u0443\u0454\u043d\u043d\u044f", L"\u4e2d\u6bd2"}},
        {56, {L"Chill", L"K\u00e4lte", L"Frio", L"Dingin",
            L"\u51b7\u6c17", L"Wych\u0142odzenie", L"Frio", L"\u041e\u0445\u043b\u0430\u0436\u0434\u0435\u043d\u0438\u0435",
            L"Lamig", L"\u041e\u0445\u043e\u043b\u043e\u0434\u0436\u0435\u043d\u043d\u044f", L"\u5bd2\u51b7"}},
        {57, {L"Freeze", L"Einfrieren", L"Congelacion", L"Beku",
            L"\u51cd\u7d50", L"Zamro\u017cenie", L"Congelamento", L"\u0417\u0430\u043c\u043e\u0440\u043e\u0437\u043a\u0430",
            L"Pagyeyelo", L"\u0417\u0430\u043c\u043e\u0440\u043e\u0436\u0435\u043d\u043d\u044f", L"\u51b0\u51cd"}},
        {58, {L"Defense Reduction", L"Geschw\u00e4chte Verteidigung", L"Reduccion de defensa", L"Pengurangan pertahanan",
            L"\u9632\u5fa1\u529b\u4f4e\u4e0b", L"Os\u0142abienie obrony", L"Redu\u00e7\u00e3o de defesa", L"\u0421\u043d\u0438\u0436\u0435\u043d\u0438\u0435 \u0437\u0430\u0449\u0438\u0442\u044b",
            L"Bawas depensa", L"\u0417\u043d\u0438\u0436\u0435\u043d\u043d\u044f \u0437\u0430\u0445\u0438\u0441\u0442\u0443", L"\u964d\u4f4e\u9632\u79a6"}},
        {61, {L"Stun", L"Bet\u00e4ubung", L"Aturdimiento", L"Pingsan",
            L"\u6c17\u7d76", L"Og\u0142uszenie", L"Atordoamento", L"\u041e\u0433\u043b\u0443\u0448\u0435\u043d\u0438\u0435",
            L"Pagkahilo", L"\u041e\u0433\u043b\u0443\u0448\u0435\u043d\u043d\u044f", L"\u6688\u7729"}},
        {71, {L"Damage Reflection", L"Schadensreflexion", L"Reflejo de dano", L"Pantulan damage",
            L"\u30c0\u30e1\u30fc\u30b8\u53cd\u5c04", L"Odbicie obra\u017ce\u0144", L"Reflex\u00e3o de dano", L"\u041e\u0442\u0440\u0430\u0436\u0435\u043d\u0438\u0435 \u0443\u0440\u043e\u043d\u0430",
            L"Balik pinsala", L"\u0412\u0456\u0434\u0431\u0438\u0442\u0442\u044f \u0448\u043a\u043e\u0434\u0438", L"\u53cd\u5c04\u50b7\u5bb3"}},
        {72, {L"Sleep", L"Schlaf", L"Sueno", L"Tidur",
            L"\u7761\u7720", L"U\u015bpienie", L"Sono", L"\u0421\u043e\u043d",
            L"Tulog", L"\u0421\u043e\u043d", L"\u7761\u7720"}},
        {73, {L"Blind", L"Blindheit", L"Ceguera", L"Buta",
            L"\u6697\u95c7", L"O\u015blepienie", L"Cegueira", L"\u041e\u0441\u043b\u0435\u043f\u043b\u0435\u043d\u0438\u0435",
            L"Pagkabulag", L"\u041e\u0441\u043b\u0456\u043f\u043b\u0435\u043d\u043d\u044f", L"\u5931\u660e"}},
        {74, {L"Requiem", L"Requiem", L"Requiem", L"Requiem",
            L"\u30ec\u30af\u30a4\u30a8\u30e0", L"Requiem", L"R\u00e9quiem", L"\u0420\u0435\u043a\u0432\u0438\u0435\u043c",
            L"Requiem", L"\u0420\u0435\u043a\u0432\u0456\u0454\u043c", L"\u5b89\u9b42\u66f2"}},
        {75, {L"Explosion", L"Explosion", L"Explosion", L"Ledakan",
            L"\u7206\u767a", L"Wybuch", L"Explos\u00e3o", L"\u0412\u0437\u0440\u044b\u0432",
            L"Pagsabog", L"\u0412\u0438\u0431\u0443\u0445", L"\u7206\u70b8"}},
        {76, {L"Weakness", L"Schw\u00e4che", L"Debilidad", L"Kelemahan",
            L"\u8870\u5f31", L"Os\u0142abienie", L"Fraqueza", L"\u0421\u043b\u0430\u0431\u043e\u0441\u0442\u044c",
            L"Panghihina", L"\u0421\u043b\u0430\u0431\u043a\u0456\u0441\u0442\u044c", L"\u865b\u5f31"}},
        {77, {L"Innovation", L"Innovation", L"Innovacion", L"Inovasi",
            L"\u30a4\u30ce\u30d9\u30fc\u30b7\u30e7\u30f3", L"Innowacja", L"Inova\u00e7\u00e3o", L"\u0418\u043d\u043d\u043e\u0432\u0430\u0446\u0438\u044f",
            L"Inobasyon", L"\u0406\u043d\u043d\u043e\u0432\u0430\u0446\u0456\u044f", L"\u9769\u65b0"}},
        {81, {L"Berserker", L"Berserker", L"Berserker", L"Berserker",
            L"\u30d0\u30fc\u30b5\u30fc\u30ab\u30fc", L"Berserker", L"Berserker", L"\u0411\u0435\u0440\u0441\u0435\u0440\u043a",
            L"Berserker", L"\u0411\u0435\u0440\u0441\u0435\u0440\u043a", L"\u72c2\u6230\u58eb"}},
        {82, {L"Expansion of Wizardry", L"Magieverst\u00e4rkung", L"Expansion de hechiceria", L"Peningkatan sihir",
            L"\u9b54\u529b\u62e1\u5f35", L"Wzmocnienie magii", L"Expans\u00e3o de magia", L"\u0423\u0441\u0438\u043b\u0435\u043d\u0438\u0435 \u043c\u0430\u0433\u0438\u0438",
            L"Paglakas ng mahika", L"\u041f\u043e\u0441\u0438\u043b\u0435\u043d\u043d\u044f \u043c\u0430\u0433\u0456\u0457", L"\u9b54\u529b\u64f4\u5c55"}},
        {87, {L"HP Recovery Seal", L"Lebensregenerationssiegel", L"Sello de regeneracion de vida", L"Segel pemulihan HP",
            L"HP\u56de\u5fa9\u306e\u5370\u7ae0", L"Piecz\u0119\u0107 regeneracji HP", L"Selo de recupera\u00e7\u00e3o de HP", L"\u041f\u0435\u0447\u0430\u0442\u044c \u0432\u043e\u0441\u0441\u0442\u0430\u043d\u043e\u0432\u043b\u0435\u043d\u0438\u044f HP",
            L"Tatak ng pagbawi ng HP", L"\u041f\u0435\u0447\u0430\u0442\u043a\u0430 \u0432\u0456\u0434\u043d\u043e\u0432\u043b\u0435\u043d\u043d\u044f HP", L"HP \u6062\u5fa9\u5370\u7ae0"}},
        {88, {L"MP Recovery Seal", L"Manaregenerationssiegel", L"Sello de regeneracion de mana", L"Segel pemulihan MP",
            L"MP\u56de\u5fa9\u306e\u5370\u7ae0", L"Piecz\u0119\u0107 regeneracji MP", L"Selo de recupera\u00e7\u00e3o de MP", L"\u041f\u0435\u0447\u0430\u0442\u044c \u0432\u043e\u0441\u0441\u0442\u0430\u043d\u043e\u0432\u043b\u0435\u043d\u0438\u044f MP",
            L"Tatak ng pagbawi ng MP", L"\u041f\u0435\u0447\u0430\u0442\u043a\u0430 \u0432\u0456\u0434\u043d\u043e\u0432\u043b\u0435\u043d\u043d\u044f MP", L"MP \u6062\u5fa9\u5370\u7ae0"}},
        {112, {L"Party EXP Bonus", L"Gruppen-EP-Bonus", L"Bonificacion de EXP en party", L"Bonus EXP party",
            L"\u30d1\u30fc\u30c6\u30a3\u30fc\u7d4c\u9a13\u5024\u30dc\u30fc\u30ca\u30b9", L"Premia PD dru\u017cyny", L"B\u00f4nus de EXP em grupo", L"\u0411\u043e\u043d\u0443\u0441 \u043e\u043f\u044b\u0442\u0430 \u0433\u0440\u0443\u043f\u043f\u044b",
            L"Dagdag EXP ng grupo", L"\u0411\u043e\u043d\u0443\u0441 \u0434\u043e\u0441\u0432\u0456\u0434\u0443 \u0433\u0440\u0443\u043f\u0438", L"\u968a\u4f0d\u7d93\u9a57\u52a0\u6210"}},
        {121, {L"Scroll of Healing", L"Schriftrolle der Heilung", L"Pergamino de curacion", L"Gulir penyembuhan",
            L"\u6cbb\u7652\u306e\u5dfb\u7269", L"Zw\u00f3j leczenia", L"Pergaminho de cura", L"\u0421\u0432\u0438\u0442\u043e\u043a \u0438\u0441\u0446\u0435\u043b\u0435\u043d\u0438\u044f",
            L"Balumbon ng paggaling", L"\u0421\u0443\u0432\u0456\u0439 \u0437\u0446\u0456\u043b\u0435\u043d\u043d\u044f", L"\u6cbb\u7652\u5377\u8ef8"}},
        {129, {L"Ignore Defense", L"Verteidigung ignorieren", L"Ignorar defensa", L"Abaikan pertahanan",
            L"\u9632\u5fa1\u7121\u8996", L"Ignorowanie obrony", L"Ignorar defesa", L"\u0418\u0433\u043d\u043e\u0440\u0438\u0440\u043e\u0432\u0430\u043d\u0438\u0435 \u0437\u0430\u0449\u0438\u0442\u044b",
            L"Balewalain ang depensa", L"\u0406\u0433\u043d\u043e\u0440\u0443\u0432\u0430\u043d\u043d\u044f \u0437\u0430\u0445\u0438\u0441\u0442\u0443", L"\u7121\u8996\u9632\u79a6"}},
        {130, {L"Fitness", L"Lebenskraft", L"Vitalidad", L"Vitalitas",
            L"\u4f53\u529b\u5f37\u5316", L"Witalno\u015b\u0107", L"Vitalidade", L"\u0416\u0438\u0432\u0443\u0447\u0435\u0441\u0442\u044c",
            L"Lakas ng katawan", L"\u0416\u0438\u0432\u0443\u0447\u0456\u0441\u0442\u044c", L"\u5f37\u5316\u9ad4\u529b"}},
        {131, {L"Greater Defense Success Rate", L"Erh\u00f6hte Ausweichrate", L"Aumentar tasa de defensa", L"Peningkatan peluang bertahan",
            L"\u9632\u5fa1\u6210\u529f\u7387\u5f37\u5316", L"Wzrost skuteczno\u015bci obrony", L"Aumentar taxa de defesa", L"\u041f\u043e\u0432\u044b\u0448\u0435\u043d\u0438\u0435 \u0448\u0430\u043d\u0441\u0430 \u0437\u0430\u0449\u0438\u0442\u044b",
            L"Dagdag tsansa ng depensa", L"\u041f\u0456\u0434\u0432\u0438\u0449\u0435\u043d\u043d\u044f \u0448\u0430\u043d\u0441\u0443 \u0437\u0430\u0445\u0438\u0441\u0442\u0443", L"\u63d0\u5347\u9632\u79a6\u6210\u529f\u7387"}},
        {132, {L"Decrease Block", L"Blockchance senken", L"Reducir bloqueo", L"Kurangi peluang blok",
            L"\u30d6\u30ed\u30c3\u30af\u7387\u4f4e\u4e0b", L"Obni\u017cenie szansy bloku", L"Reduzir bloqueio", L"\u0421\u043d\u0438\u0436\u0435\u043d\u0438\u0435 \u0448\u0430\u043d\u0441\u0430 \u0431\u043b\u043e\u043a\u0430",
            L"Bawas tsansa ng pagharang", L"\u0417\u043d\u0438\u0436\u0435\u043d\u043d\u044f \u0448\u0430\u043d\u0441\u0443 \u0431\u043b\u043e\u043a\u0443", L"\u964d\u4f4e\u683c\u64cb\u7387"}},
        {134, {L"Iron Defense", L"Eisenverteidigung", L"Defensa de hierro", L"Pertahanan besi",
            L"\u9244\u58c1\u9632\u5fa1", L"\u017belazna obrona", L"Defesa de ferro", L"\u0416\u0435\u043b\u0435\u0437\u043d\u0430\u044f \u0437\u0430\u0449\u0438\u0442\u0430",
            L"Bakal na depensa", L"\u0417\u0430\u043b\u0456\u0437\u043d\u0438\u0439 \u0437\u0430\u0445\u0438\u0441\u0442", L"\u92fc\u9435\u9632\u79a6"}},
        {142, {L"Bless", L"Segen", L"Bendicion", L"Berkah",
            L"\u795d\u798f", L"B\u0142ogos\u0142awie\u0144stwo", L"B\u00ean\u00e7\u00e3o", L"\u0411\u043b\u0430\u0433\u043e\u0441\u043b\u043e\u0432\u0435\u043d\u0438\u0435",
            L"Basbas", L"\u0411\u043b\u0430\u0433\u043e\u0441\u043b\u043e\u0432\u0435\u043d\u043d\u044f", L"\u795d\u798f"}},
        {159, {L"Poison Arrow", L"Giftpfeil", L"Flecha venenosa", L"Panah beracun",
            L"\u6bd2\u77e2", L"Zatruta strza\u0142a", L"Flecha venenosa", L"\u042f\u0434\u043e\u0432\u0438\u0442\u0430\u044f \u0441\u0442\u0440\u0435\u043b\u0430",
            L"Lasong palaso", L"\u041e\u0442\u0440\u0443\u0454\u043d\u0430 \u0441\u0442\u0440\u0456\u043b\u0430", L"\u6bd2\u7bad"}},
        {166, {L"Blood Howling", L"Blutheulen", L"Aullido de sangre", L"Lolongan darah",
            L"\u30d6\u30e9\u30c3\u30c9\u30cf\u30a6\u30ea\u30f3\u30b0", L"Krwawy skowyt", L"Uivo de sangue", L"\u041a\u0440\u043e\u0432\u0430\u0432\u044b\u0439 \u0432\u043e\u0439",
            L"Alulong ng dugo", L"\u041a\u0440\u0438\u0432\u0430\u0432\u0438\u0439 \u0432\u0438\u0439", L"\u8840\u4e4b\u568e\u53eb"}},
        {200, {L"Shield Skill", L"Schildfertigkeit", L"Habilidad de escudo", L"Skill perisai",
            L"\u76fe\u306e\u30b9\u30ad\u30eb", L"Umiej\u0119tno\u015b\u0107 tarczy", L"Habilidade de escudo", L"\u041d\u0430\u0432\u044b\u043a \u0449\u0438\u0442\u0430",
            L"Kasanayan sa kalasag", L"\u041d\u0430\u0432\u0438\u0447\u043a\u0430 \u0449\u0438\u0442\u0430", L"\u76fe\u724c\u6280\u80fd"}},
        {201, {L"Ale", L"Bier", L"Cerveza", L"Bir",
            L"\u30d3\u30fc\u30eb", L"Piwo", L"Cerveja", L"\u041f\u0438\u0432\u043e",
            L"Serbesa", L"\u041f\u0438\u0432\u043e", L"\u5564\u9152"}},
        {14, {L"Castle Siege Defense", L"Burgbelagerung: Verteidigung", L"Defensa del asedio", L"Pertahanan pengepungan",
            L"\u57ce\u653b\u6226\u306e\u9632\u5fa1", L"Obrona obl\u0119\u017cenia zamku", L"Defesa do cerco", L"\u0417\u0430\u0449\u0438\u0442\u0430 \u043e\u0441\u0430\u0434\u044b \u0437\u0430\u043c\u043a\u0430",
            L"Depensa sa pagkubkob", L"\u0417\u0430\u0445\u0438\u0441\u0442 \u043e\u0431\u043b\u043e\u0433\u0438 \u0437\u0430\u043c\u043a\u0443", L"\u653b\u57ce\u6230\u9632\u79a6"}},
        {15, {L"Castle Siege Attack I", L"Burgbelagerung: Angriff I", L"Ataque del asedio I", L"Serangan pengepungan I",
            L"\u57ce\u653b\u6226\u306e\u653b\u6483 I", L"Atak obl\u0119\u017cenia zamku I", L"Ataque do cerco I", L"\u0410\u0442\u0430\u043a\u0430 \u043e\u0441\u0430\u0434\u044b \u0437\u0430\u043c\u043a\u0430 I",
            L"Atake sa pagkubkob I", L"\u0410\u0442\u0430\u043a\u0430 \u043e\u0431\u043b\u043e\u0433\u0438 \u0437\u0430\u043c\u043a\u0443 I", L"\u653b\u57ce\u6230\u653b\u64ca I"}},
        {16, {L"Castle Siege Attack II", L"Burgbelagerung: Angriff II", L"Ataque del asedio II", L"Serangan pengepungan II",
            L"\u57ce\u653b\u6226\u306e\u653b\u6483 II", L"Atak obl\u0119\u017cenia zamku II", L"Ataque do cerco II", L"\u0410\u0442\u0430\u043a\u0430 \u043e\u0441\u0430\u0434\u044b \u0437\u0430\u043c\u043a\u0430 II",
            L"Atake sa pagkubkob II", L"\u0410\u0442\u0430\u043a\u0430 \u043e\u0431\u043b\u043e\u0433\u0438 \u0437\u0430\u043c\u043a\u0443 II", L"\u653b\u57ce\u6230\u653b\u64ca II"}},
        {17, {L"Castle Siege Attack III", L"Burgbelagerung: Angriff III", L"Ataque del asedio III", L"Serangan pengepungan III",
            L"\u57ce\u653b\u6226\u306e\u653b\u6483 III", L"Atak obl\u0119\u017cenia zamku III", L"Ataque do cerco III", L"\u0410\u0442\u0430\u043a\u0430 \u043e\u0441\u0430\u0434\u044b \u0437\u0430\u043c\u043a\u0430 III",
            L"Atake sa pagkubkob III", L"\u0410\u0442\u0430\u043a\u0430 \u043e\u0431\u043b\u043e\u0433\u0438 \u0437\u0430\u043c\u043a\u0443 III", L"\u653b\u57ce\u6230\u653b\u64ca III"}},
        {35, {L"Jack O'Lantern's Blessing", L"Segen des K\u00fcrbisgeists", L"Bendicion de la calabaza", L"Berkah labu Halloween",
            L"\u30ab\u30dc\u30c1\u30e3\u306e\u795d\u798f", L"B\u0142ogos\u0142awie\u0144stwo dyni", L"B\u00ean\u00e7\u00e3o da ab\u00f3bora", L"\u0411\u043b\u0430\u0433\u043e\u0441\u043b\u043e\u0432\u0435\u043d\u0438\u0435 \u0442\u044b\u043a\u0432\u044b",
            L"Basbas ng kalabasa", L"\u0411\u043b\u0430\u0433\u043e\u0441\u043b\u043e\u0432\u0435\u043d\u043d\u044f \u0433\u0430\u0440\u0431\u0443\u0437\u0430", L"\u5357\u74dc\u71c8\u7684\u795d\u798f"}},
        {36, {L"Jack O'Lantern's Wrath", L"Zorn des K\u00fcrbisgeists", L"Ira de la calabaza", L"Amarah labu Halloween",
            L"\u30ab\u30dc\u30c1\u30e3\u306e\u6012\u308a", L"Gniew dyni", L"Ira da ab\u00f3bora", L"\u0413\u043d\u0435\u0432 \u0442\u044b\u043a\u0432\u044b",
            L"Poot ng kalabasa", L"\u0413\u043d\u0456\u0432 \u0433\u0430\u0440\u0431\u0443\u0437\u0430", L"\u5357\u74dc\u71c8\u7684\u61a4\u6012"}},
        {37, {L"Jack O'Lantern's Cry", L"Schrei des K\u00fcrbisgeists", L"Grito de la calabaza", L"Jeritan labu Halloween",
            L"\u30ab\u30dc\u30c1\u30e3\u306e\u53eb\u3073", L"Krzyk dyni", L"Grito da ab\u00f3bora", L"\u041a\u0440\u0438\u043a \u0442\u044b\u043a\u0432\u044b",
            L"Sigaw ng kalabasa", L"\u041a\u0440\u0438\u043a \u0433\u0430\u0440\u0431\u0443\u0437\u0430", L"\u5357\u74dc\u71c8\u7684\u5436\u558a"}},
        {38, {L"Jack O'Lantern's Food", L"Speise des K\u00fcrbisgeists", L"Comida de la calabaza", L"Makanan labu Halloween",
            L"\u30ab\u30dc\u30c1\u30e3\u6599\u7406", L"Potrawa z dyni", L"Comida da ab\u00f3bora", L"\u0411\u043b\u044e\u0434\u043e \u0438\u0437 \u0442\u044b\u043a\u0432\u044b",
            L"Pagkain ng kalabasa", L"\u0421\u0442\u0440\u0430\u0432\u0430 \u0437 \u0433\u0430\u0440\u0431\u0443\u0437\u0430", L"\u5357\u74dc\u71c8\u7684\u98df\u7269"}},
        {39, {L"Jack O'Lantern's Drink", L"Trank des K\u00fcrbisgeists", L"Bebida de la calabaza", L"Minuman labu Halloween",
            L"\u30ab\u30dc\u30c1\u30e3\u306e\u98f2\u307f\u7269", L"Nap\u00f3j z dyni", L"Bebida da ab\u00f3bora", L"\u041d\u0430\u043f\u0438\u0442\u043e\u043a \u0438\u0437 \u0442\u044b\u043a\u0432\u044b",
            L"Inumin ng kalabasa", L"\u041d\u0430\u043f\u0456\u0439 \u0437 \u0433\u0430\u0440\u0431\u0443\u0437\u0430", L"\u5357\u74dc\u71c8\u7684\u98f2\u6599"}},
        {78, {L"Cherry Blossom Liquor", L"Kirschbl\u00fctenlik\u00f6r", L"Licor de flor de cerezo", L"Minuman bunga sakura",
            L"\u685c\u9152", L"Likier z kwiat\u00f3w wi\u015bni", L"Licor de flor de cerejeira", L"\u041b\u0438\u043a\u0451\u0440 \u0438\u0437 \u0446\u0432\u0435\u0442\u043e\u0432 \u0441\u0430\u043a\u0443\u0440\u044b",
            L"Alak na bulaklak ng seresa", L"\u041b\u0456\u043a\u0435\u0440 \u0456\u0437 \u043a\u0432\u0456\u0442\u0456\u0432 \u0441\u0430\u043a\u0443\u0440\u0438", L"\u6afb\u82b1\u9152"}},
        {79, {L"Cherry Blossom Rice Cake", L"Kirschbl\u00fcten-Reiskuchen", L"Pastel de arroz de cerezo", L"Kue beras bunga sakura",
            L"\u685c\u9905", L"Ciastko ry\u017cowe z kwiatem wi\u015bni", L"Bolo de arroz de cerejeira", L"\u0420\u0438\u0441\u043e\u0432\u044b\u0439 \u043f\u0438\u0440\u043e\u0436\u043e\u043a \u0441 \u0441\u0430\u043a\u0443\u0440\u043e\u0439",
            L"Kakaning may bulaklak ng seresa", L"\u0420\u0438\u0441\u043e\u0432\u0438\u0439 \u043f\u0438\u0440\u0456\u0436\u043e\u043a \u0456\u0437 \u0441\u0430\u043a\u0443\u0440\u043e\u044e", L"\u6afb\u82b1\u7c73\u7cd5"}},
        {80, {L"Cherry Blossom Petal", L"Kirschbl\u00fctenblatt", L"Petalo de flor de cerezo", L"Kelopak bunga sakura",
            L"\u685c\u306e\u82b1\u3073\u3089", L"P\u0142atek kwiatu wi\u015bni", L"P\u00e9tala de flor de cerejeira", L"\u041b\u0435\u043f\u0435\u0441\u0442\u043e\u043a \u0441\u0430\u043a\u0443\u0440\u044b",
            L"Talulot ng seresa", L"\u041f\u0435\u043b\u044e\u0441\u0442\u043a\u0430 \u0441\u0430\u043a\u0443\u0440\u0438", L"\u6afb\u82b1\u82b1\u74e3"}},
        {86, {L"Blow of Destruction", L"Schlag der Zerst\u00f6rung", L"Golpe de destruccion", L"Pukulan penghancur",
            L"\u7834\u58ca\u306e\u4e00\u6483", L"Cios zniszczenia", L"Golpe da destrui\u00e7\u00e3o", L"\u0423\u0434\u0430\u0440 \u0440\u0430\u0437\u0440\u0443\u0448\u0435\u043d\u0438\u044f",
            L"Mapanirang hampas", L"\u0423\u0434\u0430\u0440 \u0440\u0443\u0439\u043d\u0443\u0432\u0430\u043d\u043d\u044f", L"\u6bc0\u6ec5\u6253\u64ca"}},
        {210, {L"Illusion Temple: Protection", L"Illusionstempel: Schutz", L"Templo de Ilusion: Proteccion", L"Kuil Ilusi: Perlindungan",
            L"\u5e7b\u5f71\u5bfa\u9662\u306e\u5b88\u8b77", L"\u015awi\u0105tynia Iluzji: Ochrona", L"Templo da Ilus\u00e3o: Prote\u00e7\u00e3o", L"\u0425\u0440\u0430\u043c \u0438\u043b\u043b\u044e\u0437\u0438\u0439: \u0417\u0430\u0449\u0438\u0442\u0430",
            L"Templo ng Ilusyon: Proteksyon", L"\u0425\u0440\u0430\u043c \u0456\u043b\u044e\u0437\u0456\u0439: \u0417\u0430\u0445\u0438\u0441\u0442", L"\u5e7b\u5f71\u5bfa\u9662\uff1a\u5b88\u8b77"}},
        {211, {L"Illusion Temple: Restraint", L"Illusionstempel: Fessel", L"Templo de Ilusion: Restriccion", L"Kuil Ilusi: Pengekangan",
            L"\u5e7b\u5f71\u5bfa\u9662\u306e\u62d8\u675f", L"\u015awi\u0105tynia Iluzji: Unieruchomienie", L"Templo da Ilus\u00e3o: Restri\u00e7\u00e3o", L"\u0425\u0440\u0430\u043c \u0438\u043b\u043b\u044e\u0437\u0438\u0439: \u0421\u043a\u043e\u0432\u044b\u0432\u0430\u043d\u0438\u0435",
            L"Templo ng Ilusyon: Paggapos", L"\u0425\u0440\u0430\u043c \u0456\u043b\u044e\u0437\u0456\u0439: \u0421\u043a\u043e\u0432\u0443\u0432\u0430\u043d\u043d\u044f", L"\u5e7b\u5f71\u5bfa\u9662\uff1a\u675f\u7e1b"}},
    };

    struct StatTranslation
    {
        std::wstring_view designation;
        Translation labels;
    };

    // Server keys are AttributeDefinition.Designation. Only the label is translated.
    inline constexpr StatTranslation Stats[]{
        {L"Swell Life Health Increase", {L"HP bonus", L"Lebensbonus", L"Aumento de vida", L"Bonus HP",
            L"HP\u5897\u52a0", L"Premia do HP", L"B\u00f4nus de vida", L"\u041f\u0440\u0438\u0431\u0430\u0432\u043a\u0430 \u0437\u0434\u043e\u0440\u043e\u0432\u044c\u044f",
            L"Dagdag HP", L"\u041f\u0440\u0438\u0440\u0456\u0441\u0442 \u0437\u0434\u043e\u0440\u043e\u0432'\u044f", L"\u751f\u547d\u52a0\u6210"}},
        {L"Swell Life Mana Increase", {L"Mana bonus", L"Manabonus", L"Aumento de mana", L"Bonus mana",
            L"\u30de\u30ca\u5897\u52a0", L"Premia do many", L"B\u00f4nus de mana", L"\u041f\u0440\u0438\u0431\u0430\u0432\u043a\u0430 \u043c\u0430\u043d\u044b",
            L"Dagdag mana", L"\u041f\u0440\u0438\u0440\u0456\u0441\u0442 \u043c\u0430\u043d\u0438", L"\u9b54\u529b\u52a0\u6210"}},
        {L"Maximum Health", {L"Maximum health", L"Maximale Lebenspunkte", L"Vida maxima", L"HP maksimum",
            L"\u6700\u5927HP", L"Maksymalne HP", L"Vida m\u00e1xima", L"\u041c\u0430\u043a\u0441\u0438\u043c\u0443\u043c \u0437\u0434\u043e\u0440\u043e\u0432\u044c\u044f",
            L"Pinakamataas na HP", L"\u041c\u0430\u043a\u0441\u0438\u043c\u0443\u043c \u0437\u0434\u043e\u0440\u043e\u0432'\u044f", L"\u6700\u5927\u751f\u547d"}},
        {L"Maximum Mana", {L"Maximum mana", L"Maximales Mana", L"Mana maximo", L"Mana maksimum",
            L"\u6700\u5927\u30de\u30ca", L"Maksymalna mana", L"Mana m\u00e1xima", L"\u041c\u0430\u043a\u0441\u0438\u043c\u0443\u043c \u043c\u0430\u043d\u044b",
            L"Pinakamataas na mana", L"\u041c\u0430\u043a\u0441\u0438\u043c\u0443\u043c \u043c\u0430\u043d\u0438", L"\u6700\u5927\u9b54\u529b"}},
        {L"Maximum Shield", {L"Maximum shield", L"Maximaler Schild", L"Escudo maximo", L"Perisai maksimum",
            L"\u6700\u5927SD", L"Maksymalna tarcza", L"Escudo m\u00e1ximo", L"\u041c\u0430\u043a\u0441\u0438\u043c\u0443\u043c \u0449\u0438\u0442\u0430",
            L"Pinakamataas na kalasag", L"\u041c\u0430\u043a\u0441\u0438\u043c\u0443\u043c \u0449\u0438\u0442\u0430", L"\u6700\u5927\u8b77\u76fe"}},
        {L"Maximum Ability", {L"Maximum AG", L"Maximale AG", L"AG maximo", L"AG maksimum",
            L"\u6700\u5927AG", L"Maksymalne AG", L"AG m\u00e1ximo", L"\u041c\u0430\u043a\u0441\u0438\u043c\u0443\u043c AG",
            L"Pinakamataas na AG", L"\u041c\u0430\u043a\u0441\u0438\u043c\u0443\u043c AG", L"\u6700\u5927 AG"}},
        {L"Greater Defense Bonus", {L"Defense bonus", L"Verteidigungsbonus", L"Bonificacion de defensa", L"Bonus pertahanan",
            L"\u9632\u5fa1\u529b\u30dc\u30fc\u30ca\u30b9", L"Premia do obrony", L"B\u00f4nus de defesa", L"\u0411\u043e\u043d\u0443\u0441 \u0437\u0430\u0449\u0438\u0442\u044b",
            L"Dagdag depensa", L"\u0411\u043e\u043d\u0443\u0441 \u0437\u0430\u0445\u0438\u0441\u0442\u0443", L"\u9632\u79a6\u52a0\u6210"}},
        {L"Greater Damage Bonus", {L"Damage bonus", L"Schadensbonus", L"Bonificacion de dano", L"Bonus damage",
            L"\u30c0\u30e1\u30fc\u30b8\u30dc\u30fc\u30ca\u30b9", L"Premia do obra\u017ce\u0144", L"B\u00f4nus de dano", L"\u0411\u043e\u043d\u0443\u0441 \u0443\u0440\u043e\u043d\u0430",
            L"Dagdag pinsala", L"\u0411\u043e\u043d\u0443\u0441 \u0448\u043a\u043e\u0434\u0438", L"\u50b7\u5bb3\u52a0\u6210"}},
        {L"Damage Receive Multiplier", {L"Damage taken multiplier", L"Multiplikator f\u00fcr erlittenen Schaden", L"Multiplicador de dano recibido", L"Pengali damage diterima",
            L"\u88ab\u30c0\u30e1\u30fc\u30b8\u500d\u7387", L"Mno\u017cnik otrzymanych obra\u017ce\u0144", L"Multiplicador de dano recebido", L"\u041c\u043d\u043e\u0436\u0438\u0442\u0435\u043b\u044c \u043f\u043e\u043b\u0443\u0447\u0430\u0435\u043c\u043e\u0433\u043e \u0443\u0440\u043e\u043d\u0430",
            L"Multiplier ng pinsalang natatanggap", L"\u041c\u043d\u043e\u0436\u043d\u0438\u043a \u043e\u0442\u0440\u0438\u043c\u0430\u043d\u043e\u0457 \u0448\u043a\u043e\u0434\u0438", L"\u627f\u53d7\u50b7\u5bb3\u500d\u7387"}},
        {L"Attack Damage Increase Multiplier", {L"Attack damage multiplier", L"Angriffsschadensmultiplikator", L"Multiplicador de dano de ataque", L"Pengali damage serangan",
            L"\u653b\u6483\u30c0\u30e1\u30fc\u30b8\u500d\u7387", L"Mno\u017cnik obra\u017ce\u0144 ataku", L"Multiplicador de dano de ataque", L"\u041c\u043d\u043e\u0436\u0438\u0442\u0435\u043b\u044c \u0443\u0440\u043e\u043d\u0430 \u0430\u0442\u0430\u043a\u0438",
            L"Multiplier ng pinsala ng atake", L"\u041c\u043d\u043e\u0436\u043d\u0438\u043a \u0448\u043a\u043e\u0434\u0438 \u0430\u0442\u0430\u043a\u0438", L"\u653b\u64ca\u50b7\u5bb3\u500d\u7387"}},
        {L"Critical Damage Bonus", {L"Critical damage bonus", L"Bonus auf kritischen Schaden", L"Bonificacion de dano critico", L"Bonus damage kritis",
            L"\u30af\u30ea\u30c6\u30a3\u30ab\u30eb\u30c0\u30e1\u30fc\u30b8\u5897\u52a0", L"Premia do obra\u017ce\u0144 krytycznych", L"B\u00f4nus de dano cr\u00edtico", L"\u0411\u043e\u043d\u0443\u0441 \u043a\u0440\u0438\u0442\u0438\u0447\u0435\u0441\u043a\u043e\u0433\u043e \u0443\u0440\u043e\u043d\u0430",
            L"Dagdag kritikal na pinsala", L"\u0411\u043e\u043d\u0443\u0441 \u043a\u0440\u0438\u0442\u0438\u0447\u043d\u043e\u0457 \u0448\u043a\u043e\u0434\u0438", L"\u81f4\u547d\u50b7\u5bb3\u52a0\u6210"}},
        {L"Critical Damage Chance", {L"Critical chance", L"Chance auf kritischen Treffer", L"Probabilidad de critico", L"Peluang kritis",
            L"\u30af\u30ea\u30c6\u30a3\u30ab\u30eb\u7387", L"Szansa na trafienie krytyczne", L"Chance de cr\u00edtico", L"\u0428\u0430\u043d\u0441 \u043a\u0440\u0438\u0442\u0438\u0447\u0435\u0441\u043a\u043e\u0433\u043e \u0443\u0434\u0430\u0440\u0430",
            L"Tsansa ng kritikal", L"\u0428\u0430\u043d\u0441 \u043a\u0440\u0438\u0442\u0438\u0447\u043d\u043e\u0433\u043e \u0443\u0434\u0430\u0440\u0443", L"\u81f4\u547d\u4e00\u64ca\u6a5f\u7387"}},
        {L"Damage Reflection", {L"Damage reflection", L"Schadensreflexion", L"Reflejo de dano", L"Pantulan damage",
            L"\u30c0\u30e1\u30fc\u30b8\u53cd\u5c04", L"Odbicie obra\u017ce\u0144", L"Reflex\u00e3o de dano", L"\u041e\u0442\u0440\u0430\u0436\u0435\u043d\u0438\u0435 \u0443\u0440\u043e\u043d\u0430",
            L"Balik pinsala", L"\u0412\u0456\u0434\u0431\u0438\u0442\u0442\u044f \u0448\u043a\u043e\u0434\u0438", L"\u53cd\u5c04\u50b7\u5bb3"}},
        {L"Final Defense", {L"Final defense", L"Endg\u00fcltige Verteidigung", L"Defensa final", L"Pertahanan akhir",
            L"\u6700\u7d42\u9632\u5fa1\u529b", L"Ko\u0144cowa obrona", L"Defesa final", L"\u0418\u0442\u043e\u0433\u043e\u0432\u0430\u044f \u0437\u0430\u0449\u0438\u0442\u0430",
            L"Huling depensa", L"\u041f\u0456\u0434\u0441\u0443\u043c\u043a\u043e\u0432\u0438\u0439 \u0437\u0430\u0445\u0438\u0441\u0442", L"\u6700\u7d42\u9632\u79a6"}},
        {L"Defense Decrement", {L"Defense reduction", L"Verteidigungsminderung", L"Reduccion de defensa", L"Pengurangan pertahanan",
            L"\u9632\u5fa1\u529b\u4f4e\u4e0b", L"Obni\u017cenie obrony", L"Redu\u00e7\u00e3o de defesa", L"\u0421\u043d\u0438\u0436\u0435\u043d\u0438\u0435 \u0437\u0430\u0449\u0438\u0442\u044b",
            L"Bawas depensa", L"\u0417\u043d\u0438\u0436\u0435\u043d\u043d\u044f \u0437\u0430\u0445\u0438\u0441\u0442\u0443", L"\u9632\u79a6\u964d\u4f4e"}},
        {L"Defense Rate (PvM)", {L"Defense rate (PvM)", L"Verteidigungsrate (PvM)", L"Tasa de defensa (PvM)", L"Tingkat pertahanan (PvM)",
            L"\u9632\u5fa1\u6210\u529f\u7387 (PvM)", L"Skuteczno\u015b\u0107 obrony (PvM)", L"Taxa de defesa (PvM)", L"\u0428\u0430\u043d\u0441 \u0437\u0430\u0449\u0438\u0442\u044b (PvM)",
            L"Tsansa ng depensa (PvM)", L"\u0428\u0430\u043d\u0441 \u0437\u0430\u0445\u0438\u0441\u0442\u0443 (PvM)", L"\u9632\u79a6\u6210\u529f\u7387 (PvM)"}},
        {L"Increase Block Bonus", {L"Block bonus", L"Blockbonus", L"Bonificacion de bloqueo", L"Bonus blok",
            L"\u30d6\u30ed\u30c3\u30af\u30dc\u30fc\u30ca\u30b9", L"Premia do bloku", L"B\u00f4nus de bloqueio", L"\u0411\u043e\u043d\u0443\u0441 \u0431\u043b\u043e\u043a\u0430",
            L"Dagdag pagharang", L"\u0411\u043e\u043d\u0443\u0441 \u0431\u043b\u043e\u043a\u0443", L"\u683c\u64cb\u52a0\u6210"}},
        {L"Defense Ignore Chance", {L"Ignore defense chance", L"Chance auf Verteidigungsignorierung", L"Probabilidad de ignorar defensa", L"Peluang abaikan pertahanan",
            L"\u9632\u5fa1\u7121\u8996\u7387", L"Szansa na zignorowanie obrony", L"Chance de ignorar defesa", L"\u0428\u0430\u043d\u0441 \u0438\u0433\u043d\u043e\u0440\u0438\u0440\u043e\u0432\u0430\u0442\u044c \u0437\u0430\u0449\u0438\u0442\u0443",
            L"Tsansang balewalain ang depensa", L"\u0428\u0430\u043d\u0441 \u0456\u0433\u043d\u043e\u0440\u0443\u0432\u0430\u043d\u043d\u044f \u0437\u0430\u0445\u0438\u0441\u0442\u0443", L"\u7121\u8996\u9632\u79a6\u6a5f\u7387"}},
        {L"Berserker Health Decrement", {L"Health reduction", L"Lebensminderung", L"Reduccion de vida", L"Pengurangan HP",
            L"HP\u6e1b\u5c11", L"Obni\u017cenie HP", L"Redu\u00e7\u00e3o de vida", L"\u0421\u043d\u0438\u0436\u0435\u043d\u0438\u0435 \u0437\u0434\u043e\u0440\u043e\u0432\u044c\u044f",
            L"Bawas HP", L"\u0417\u043d\u0438\u0436\u0435\u043d\u043d\u044f \u0437\u0434\u043e\u0440\u043e\u0432'\u044f", L"\u751f\u547d\u964d\u4f4e"}},
        {L"Berserker Mana Multiplier", {L"Mana multiplier", L"Manamultiplikator", L"Multiplicador de mana", L"Pengali mana",
            L"\u30de\u30ca\u500d\u7387", L"Mno\u017cnik many", L"Multiplicador de mana", L"\u041c\u043d\u043e\u0436\u0438\u0442\u0435\u043b\u044c \u043c\u0430\u043d\u044b",
            L"Multiplier ng mana", L"\u041c\u043d\u043e\u0436\u043d\u0438\u043a \u043c\u0430\u043d\u0438", L"\u9b54\u529b\u500d\u7387"}},
        {L"Minimum Wizardry Base Damage", {L"Minimum magic damage", L"Minimaler Magieschaden", L"Dano magico minimo", L"Damage sihir minimum",
            L"\u6700\u5c0f\u9b54\u6cd5\u30c0\u30e1\u30fc\u30b8", L"Minimalne obra\u017cenia magiczne", L"Dano m\u00e1gico m\u00ednimo", L"\u041c\u0438\u043d\u0438\u043c\u0430\u043b\u044c\u043d\u044b\u0439 \u043c\u0430\u0433\u0438\u0447\u0435\u0441\u043a\u0438\u0439 \u0443\u0440\u043e\u043d",
            L"Pinakamababang pinsalang mahika", L"\u041c\u0456\u043d\u0456\u043c\u0430\u043b\u044c\u043d\u0430 \u043c\u0430\u0433\u0456\u0447\u043d\u0430 \u0448\u043a\u043e\u0434\u0430", L"\u6700\u5c0f\u9b54\u6cd5\u50b7\u5bb3"}},
        {L"Maximum Wizardry Base Damage", {L"Maximum magic damage", L"Maximaler Magieschaden", L"Dano magico maximo", L"Damage sihir maksimum",
            L"\u6700\u5927\u9b54\u6cd5\u30c0\u30e1\u30fc\u30b8", L"Maksymalne obra\u017cenia magiczne", L"Dano m\u00e1gico m\u00e1ximo", L"\u041c\u0430\u043a\u0441\u0438\u043c\u0430\u043b\u044c\u043d\u044b\u0439 \u043c\u0430\u0433\u0438\u0447\u0435\u0441\u043a\u0438\u0439 \u0443\u0440\u043e\u043d",
            L"Pinakamataas na pinsalang mahika", L"\u041c\u0430\u043a\u0441\u0438\u043c\u0430\u043b\u044c\u043d\u0430 \u043c\u0430\u0433\u0456\u0447\u043d\u0430 \u0448\u043a\u043e\u0434\u0430", L"\u6700\u5927\u9b54\u6cd5\u50b7\u5bb3"}},
        {L"Soul Barrier Damage Receive Decrement", {L"Damage reduction", L"Schadensminderung", L"Reduccion de dano", L"Pengurangan damage",
            L"\u30c0\u30e1\u30fc\u30b8\u8efd\u6e1b", L"Redukcja obra\u017ce\u0144", L"Redu\u00e7\u00e3o de dano", L"\u0421\u043d\u0438\u0436\u0435\u043d\u0438\u0435 \u0443\u0440\u043e\u043d\u0430",
            L"Bawas pinsala", L"\u0417\u043d\u0438\u0436\u0435\u043d\u043d\u044f \u0448\u043a\u043e\u0434\u0438", L"\u50b7\u5bb3\u6e1b\u514d"}},
        {L"Soul Barrier Mana Toll Per Received Hit", {L"Mana per received hit", L"Mana pro erlittenem Treffer", L"Mana por golpe recibido", L"Mana per pukulan diterima",
            L"\u88ab\u5f3e\u6642\u306e\u30de\u30ca\u6d88\u8cbb", L"Mana za otrzymany cios", L"Mana por golpe recebido", L"\u041c\u0430\u043d\u0430 \u0437\u0430 \u043f\u043e\u043b\u0443\u0447\u0435\u043d\u043d\u044b\u0439 \u0443\u0434\u0430\u0440",
            L"Mana bawat natanggap na atake", L"\u041c\u0430\u043d\u0430 \u0437\u0430 \u043e\u0442\u0440\u0438\u043c\u0430\u043d\u0438\u0439 \u0443\u0434\u0430\u0440", L"\u6bcf\u6b21\u53d7\u64ca\u8017\u9b54"}},
        {L"Attack Speed Any", {L"Attack speed", L"Angriffstempo", L"Velocidad de ataque", L"Kecepatan serangan",
            L"\u653b\u6483\u901f\u5ea6", L"Szybko\u015b\u0107 ataku", L"Velocidade de ataque", L"\u0421\u043a\u043e\u0440\u043e\u0441\u0442\u044c \u0430\u0442\u0430\u043a\u0438",
            L"Bilis ng atake", L"\u0428\u0432\u0438\u0434\u043a\u0456\u0441\u0442\u044c \u0430\u0442\u0430\u043a\u0438", L"\u653b\u64ca\u901f\u5ea6"}},
        {L"Ability Recovery Absolute Increase", {L"AG recovery bonus", L"AG-Regenerationsbonus", L"Bonificacion de recuperacion de AG", L"Bonus pemulihan AG",
            L"AG\u56de\u5fa9\u30dc\u30fc\u30ca\u30b9", L"Premia do regeneracji AG", L"B\u00f4nus de recupera\u00e7\u00e3o de AG", L"\u0411\u043e\u043d\u0443\u0441 \u0432\u043e\u0441\u0441\u0442\u0430\u043d\u043e\u0432\u043b\u0435\u043d\u0438\u044f AG",
            L"Dagdag pagbawi ng AG", L"\u0411\u043e\u043d\u0443\u0441 \u0432\u0456\u0434\u043d\u043e\u0432\u043b\u0435\u043d\u043d\u044f AG", L"AG \u6062\u5fa9\u52a0\u6210"}},
        {L"Ice Resistance", {L"Ice resistance", L"Eisresistenz", L"Resistencia al hielo", L"Ketahanan es",
            L"\u6c37\u8010\u6027", L"Odporno\u015b\u0107 na l\u00f3d", L"Resist\u00eancia a gelo", L"\u0421\u043e\u043f\u0440\u043e\u0442\u0438\u0432\u043b\u0435\u043d\u0438\u0435 \u043b\u044c\u0434\u0443",
            L"Resistensya sa yelo", L"\u041e\u043f\u0456\u0440 \u043a\u0440\u0438\u0436\u0430\u043d\u0456\u0439 \u043c\u0430\u0433\u0456\u0457", L"\u51b0\u6297\u6027"}},
        {L"Lightning Resistance", {L"Lightning resistance", L"Blitzresistenz", L"Resistencia al rayo", L"Ketahanan petir",
            L"\u96f7\u8010\u6027", L"Odporno\u015b\u0107 na b\u0142yskawice", L"Resist\u00eancia a raio", L"\u0421\u043e\u043f\u0440\u043e\u0442\u0438\u0432\u043b\u0435\u043d\u0438\u0435 \u043c\u043e\u043b\u043d\u0438\u0438",
            L"Resistensya sa kidlat", L"\u041e\u043f\u0456\u0440 \u0431\u043b\u0438\u0441\u043a\u0430\u0432\u0446\u0456", L"\u96f7\u6297\u6027"}},
        {L"Total Vitality", {L"Vitality", L"Vitalit\u00e4t", L"Vitalidad", L"Vitalitas",
            L"\u4f53\u529b", L"Witalno\u015b\u0107", L"Vitalidade", L"\u0416\u0438\u0432\u0443\u0447\u0435\u0441\u0442\u044c",
            L"Lakas ng katawan", L"\u0416\u0438\u0432\u0443\u0447\u0456\u0441\u0442\u044c", L"\u9ad4\u529b"}},
        {L"Total Strength", {L"Strength", L"St\u00e4rke", L"Fuerza", L"Kekuatan",
            L"\u529b", L"Si\u0142a", L"For\u00e7a", L"\u0421\u0438\u043b\u0430",
            L"Lakas", L"\u0421\u0438\u043b\u0430", L"\u529b\u91cf"}},
        {L"Total Agility", {L"Agility", L"Geschicklichkeit", L"Agilidad", L"Kelincahan",
            L"\u654f\u6377", L"Zr\u0119czno\u015b\u0107", L"Agilidade", L"\u041b\u043e\u0432\u043a\u043e\u0441\u0442\u044c",
            L"Liksi", L"\u0421\u043f\u0440\u0438\u0442\u043d\u0456\u0441\u0442\u044c", L"\u654f\u6377"}},
        {L"Total Energy", {L"Energy", L"Energie", L"Energia", L"Energi",
            L"\u30a8\u30cd\u30eb\u30ae\u30fc", L"Energia", L"Energia", L"\u042d\u043d\u0435\u0440\u0433\u0438\u044f",
            L"Enerhiya", L"\u0415\u043d\u0435\u0440\u0433\u0456\u044f", L"\u80fd\u91cf"}},
        {L"Total Leadership", {L"Command", L"F\u00fchrung", L"Comando", L"Komando",
            L"\u7d71\u7387", L"Charyzma", L"Comando", L"\u041a\u043e\u043c\u0430\u043d\u0434\u043e\u0432\u0430\u043d\u0438\u0435",
            L"Pamumuno", L"\u041a\u043e\u043c\u0430\u043d\u0434\u0443\u0432\u0430\u043d\u043d\u044f", L"\u7d71\u7387"}},
        {L"Experience Rate", {L"Experience rate", L"Erfahrungsrate", L"Tasa de experiencia", L"Tingkat pengalaman",
            L"\u7d4c\u9a13\u5024\u500d\u7387", L"Przyrost do\u015bwiadczenia", L"Taxa de experi\u00eancia", L"\u041c\u043d\u043e\u0436\u0438\u0442\u0435\u043b\u044c \u043e\u043f\u044b\u0442\u0430",
            L"Bilis ng EXP", L"\u041c\u043d\u043e\u0436\u043d\u0438\u043a \u0434\u043e\u0441\u0432\u0456\u0434\u0443", L"\u7d93\u9a57\u500d\u7387"}},
        {L"Master Experience Rate", {L"Master experience rate", L"Meister-Erfahrungsrate", L"Tasa de EXP maestro", L"Tingkat EXP Master",
            L"\u30de\u30b9\u30bf\u30fc\u7d4c\u9a13\u5024\u500d\u7387", L"Przyrost PD mistrza", L"Taxa de EXP mestre", L"\u041c\u043d\u043e\u0436\u0438\u0442\u0435\u043b\u044c \u043c\u0430\u0441\u0442\u0435\u0440-\u043e\u043f\u044b\u0442\u0430",
            L"Bilis ng Master EXP", L"\u041c\u043d\u043e\u0436\u043d\u0438\u043a \u0434\u043e\u0441\u0432\u0456\u0434\u0443 \u043c\u0430\u0439\u0441\u0442\u0440\u0430", L"\u5927\u5e2b\u7d93\u9a57\u500d\u7387"}},
        {L"The amount of ammo which is required to perform certain skills.", {L"Ammo consumption", L"Munitionsverbrauch", L"Consumo de municion", L"Konsumsi amunisi",
            L"\u5f3e\u85ac\u6d88\u8cbb", L"Zu\u017cycie amunicji", L"Consumo de muni\u00e7\u00e3o", L"\u0420\u0430\u0441\u0445\u043e\u0434 \u0431\u043e\u0435\u043f\u0440\u0438\u043f\u0430\u0441\u043e\u0432",
            L"Konsumo ng bala", L"\u0412\u0438\u0442\u0440\u0430\u0442\u0430 \u0431\u043e\u0454\u043f\u0440\u0438\u043f\u0430\u0441\u0456\u0432", L"\u5f48\u85e5\u6d88\u8017"}},
        {L"Current Health", {L"Health", L"Leben", L"Vida", L"HP",
            L"HP", L"\u017bycie", L"Vida", L"\u0417\u0434\u043e\u0440\u043e\u0432\u044c\u0435",
            L"Buhay", L"\u0417\u0434\u043e\u0440\u043e\u0432'\u044f", L"\u751f\u547d"}},
        {L"Current Shield", {L"Shield", L"Schild", L"Escudo", L"Perisai",
            L"SD", L"Tarcza", L"Escudo", L"\u0429\u0438\u0442",
            L"Kalasag", L"\u0429\u0438\u0442", L"\u8b77\u76fe"}},
        {L"Is bleeding", {L"Bleeding", L"Blutung", L"Sangrado", L"Pendarahan",
            L"\u51fa\u8840", L"Krwawienie", L"Sangramento", L"\u041a\u0440\u043e\u0432\u043e\u0442\u0435\u0447\u0435\u043d\u0438\u0435",
            L"Pagdurugo", L"\u041a\u0440\u043e\u0432\u043e\u0442\u0435\u0447\u0430", L"\u6d41\u8840"}},
        {L"Is asleep", {L"Sleep", L"Schlaf", L"Sueno", L"Tidur",
            L"\u7761\u7720", L"U\u015bpienie", L"Sono", L"\u0421\u043e\u043d",
            L"Tulog", L"\u0421\u043e\u043d", L"\u7761\u7720"}},
        {L"Is stunned", {L"Stun", L"Bet\u00e4ubung", L"Aturdimiento", L"Pingsan",
            L"\u6c17\u7d76", L"Og\u0142uszenie", L"Atordoamento", L"\u041e\u0433\u043b\u0443\u0448\u0435\u043d\u0438\u0435",
            L"Pagkahilo", L"\u041e\u0433\u043b\u0443\u0448\u0435\u043d\u043d\u044f", L"\u6688\u7729"}},
        {L"Is invisible", {L"Invisibility", L"Unsichtbarkeit", L"Invisibilidad", L"Tak terlihat",
            L"\u900f\u660e\u5316", L"Niewidzialno\u015b\u0107", L"Invisibilidade", L"\u041d\u0435\u0432\u0438\u0434\u0438\u043c\u043e\u0441\u0442\u044c",
            L"Di nakikita", L"\u041d\u0435\u0432\u0438\u0434\u0438\u043c\u0456\u0441\u0442\u044c", L"\u96b1\u8eab"}},
        {L"Weakness Physical Damage Decrement", {L"Physical damage reduction", L"Minderung des physischen Schadens", L"Reduccion de dano fisico", L"Pengurangan damage fisik",
            L"\u7269\u7406\u30c0\u30e1\u30fc\u30b8\u4f4e\u4e0b", L"Obni\u017cenie obra\u017ce\u0144 fizycznych", L"Redu\u00e7\u00e3o de dano f\u00edsico", L"\u0421\u043d\u0438\u0436\u0435\u043d\u0438\u0435 \u0444\u0438\u0437\u0438\u0447\u0435\u0441\u043a\u043e\u0433\u043e \u0443\u0440\u043e\u043d\u0430",
            L"Bawas pisikal na pinsala", L"\u0417\u043d\u0438\u0436\u0435\u043d\u043d\u044f \u0444\u0456\u0437\u0438\u0447\u043d\u043e\u0457 \u0448\u043a\u043e\u0434\u0438", L"\u964d\u4f4e\u7269\u7406\u50b7\u5bb3"}},
        {L"Innovation Defense Decrement", {L"Defense reduction", L"Verteidigungsminderung", L"Reduccion de defensa", L"Pengurangan pertahanan",
            L"\u9632\u5fa1\u529b\u4f4e\u4e0b", L"Obni\u017cenie obrony", L"Redu\u00e7\u00e3o de defesa", L"\u0421\u043d\u0438\u0436\u0435\u043d\u0438\u0435 \u0437\u0430\u0449\u0438\u0442\u044b",
            L"Bawas depensa", L"\u0417\u043d\u0438\u0436\u0435\u043d\u043d\u044f \u0437\u0430\u0445\u0438\u0441\u0442\u0443", L"\u9632\u79a6\u964d\u4f4e"}},
        {L"Berserker Minimum Physical Damage Bonus", {L"Minimum physical damage", L"Minimaler physischer Schaden", L"Dano fisico minimo", L"Damage fisik minimum",
            L"\u6700\u5c0f\u7269\u7406\u30c0\u30e1\u30fc\u30b8", L"Minimalne obra\u017cenia fizyczne", L"Dano f\u00edsico m\u00ednimo", L"\u041c\u0438\u043d\u0438\u043c\u0430\u043b\u044c\u043d\u044b\u0439 \u0444\u0438\u0437\u0438\u0447\u0435\u0441\u043a\u0438\u0439 \u0443\u0440\u043e\u043d",
            L"Pinakamababang pisikal na pinsala", L"\u041c\u0456\u043d\u0456\u043c\u0430\u043b\u044c\u043d\u0430 \u0444\u0456\u0437\u0438\u0447\u043d\u0430 \u0448\u043a\u043e\u0434\u0430", L"\u6700\u5c0f\u7269\u7406\u50b7\u5bb3"}},
        {L"Berserker Maximum Physical Damage Bonus", {L"Maximum physical damage", L"Maximaler physischer Schaden", L"Dano fisico maximo", L"Damage fisik maksimum",
            L"\u6700\u5927\u7269\u7406\u30c0\u30e1\u30fc\u30b8", L"Maksymalne obra\u017cenia fizyczne", L"Dano f\u00edsico m\u00e1ximo", L"\u041c\u0430\u043a\u0441\u0438\u043c\u0430\u043b\u044c\u043d\u044b\u0439 \u0444\u0438\u0437\u0438\u0447\u0435\u0441\u043a\u0438\u0439 \u0443\u0440\u043e\u043d",
            L"Pinakamataas na pisikal na pinsala", L"\u041c\u0430\u043a\u0441\u0438\u043c\u0430\u043b\u044c\u043d\u0430 \u0444\u0456\u0437\u0438\u0447\u043d\u0430 \u0448\u043a\u043e\u0434\u0430", L"\u6700\u5927\u7269\u7406\u50b7\u5bb3"}},
        {L"Berserker Curse Multiplier (MST)", {L"Curse damage multiplier", L"Fluchschadensmultiplikator", L"Multiplicador de dano de maldicion", L"Pengali damage kutukan",
            L"\u546a\u3044\u30c0\u30e1\u30fc\u30b8\u500d\u7387", L"Mno\u017cnik obra\u017ce\u0144 kl\u0105twy", L"Multiplicador de dano de maldi\u00e7\u00e3o", L"\u041c\u043d\u043e\u0436\u0438\u0442\u0435\u043b\u044c \u0443\u0440\u043e\u043d\u0430 \u043f\u0440\u043e\u043a\u043b\u044f\u0442\u0438\u044f",
            L"Multiplier ng pinsala ng sumpa", L"\u041c\u043d\u043e\u0436\u043d\u0438\u043a \u0448\u043a\u043e\u0434\u0438 \u043f\u0440\u043e\u043a\u043b\u044f\u0442\u0442\u044f", L"\u8a5b\u5492\u50b7\u5bb3\u500d\u7387"}},
        {L"Berserker Proficiency Multiplier (MST)", {L"Berserker mastery multiplier", L"Multiplikator der Berserker-Meisterschaft", L"Multiplicador de maestria Berserker", L"Pengali penguasaan Berserker",
            L"\u30d0\u30fc\u30b5\u30fc\u30ab\u30fc\u719f\u7df4\u500d\u7387", L"Mno\u017cnik mistrzostwa Berserkera", L"Multiplicador de maestria Berserker", L"\u041c\u043d\u043e\u0436\u0438\u0442\u0435\u043b\u044c \u043c\u0430\u0441\u0442\u0435\u0440\u0441\u0442\u0432\u0430 \u0431\u0435\u0440\u0441\u0435\u0440\u043a\u0430",
            L"Multiplier ng kasanayang Berserker", L"\u041c\u043d\u043e\u0436\u043d\u0438\u043a \u043c\u0430\u0439\u0441\u0442\u0435\u0440\u043d\u043e\u0441\u0442\u0456 \u0431\u0435\u0440\u0441\u0435\u0440\u043a\u0430", L"\u72c2\u6230\u58eb\u7cbe\u901a\u500d\u7387"}},
        {L"Mastery Stun Chance (MST)", {L"Stun chance", L"Bet\u00e4ubungschance", L"Probabilidad de aturdir", L"Peluang membuat pingsan",
            L"\u6c17\u7d76\u7387", L"Szansa na og\u0142uszenie", L"Chance de atordoar", L"\u0428\u0430\u043d\u0441 \u043e\u0433\u043b\u0443\u0448\u0435\u043d\u0438\u044f",
            L"Tsansa ng pagkahilo", L"\u0428\u0430\u043d\u0441 \u043e\u0433\u043b\u0443\u0448\u0435\u043d\u043d\u044f", L"\u6688\u7729\u6a5f\u7387"}},
        {L"Base Damage Bonus (physical and wizardry, min and max)", {L"Physical and magic damage bonus", L"Bonus auf physischen und magischen Schaden", L"Bonificacion de dano fisico y magico", L"Bonus damage fisik dan sihir",
            L"\u7269\u7406\u30fb\u9b54\u6cd5\u30c0\u30e1\u30fc\u30b8\u5897\u52a0", L"Premia do obra\u017ce\u0144 fizycznych i magicznych", L"B\u00f4nus de dano f\u00edsico e m\u00e1gico", L"\u0411\u043e\u043d\u0443\u0441 \u0444\u0438\u0437\u0438\u0447\u0435\u0441\u043a\u043e\u0433\u043e \u0438 \u043c\u0430\u0433\u0438\u0447\u0435\u0441\u043a\u043e\u0433\u043e \u0443\u0440\u043e\u043d\u0430",
            L"Dagdag pisikal at mahikang pinsala", L"\u0411\u043e\u043d\u0443\u0441 \u0444\u0456\u0437\u0438\u0447\u043d\u043e\u0457 \u0442\u0430 \u043c\u0430\u0433\u0456\u0447\u043d\u043e\u0457 \u0448\u043a\u043e\u0434\u0438", L"\u7269\u7406\u8207\u9b54\u6cd5\u50b7\u5bb3\u52a0\u6210"}},
        {L"Is frozen", {L"Freeze", L"Einfrieren", L"Congelacion", L"Beku",
            L"\u51cd\u7d50", L"Zamro\u017cenie", L"Congelamento", L"\u0417\u0430\u043c\u043e\u0440\u043e\u0437\u043a\u0430",
            L"Pagyeyelo", L"\u0417\u0430\u043c\u043e\u0440\u043e\u0436\u0435\u043d\u043d\u044f", L"\u51b0\u51cd"}},
        {L"Is iced", {L"Chill", L"K\u00e4lte", L"Frio", L"Dingin",
            L"\u51b7\u6c17", L"Wych\u0142odzenie", L"Frio", L"\u041e\u0445\u043b\u0430\u0436\u0434\u0435\u043d\u0438\u0435",
            L"Lamig", L"\u041e\u0445\u043e\u043b\u043e\u0434\u0436\u0435\u043d\u043d\u044f", L"\u5bd2\u51b7"}},
        {L"Is poisoned", {L"Poison", L"Vergiftung", L"Veneno", L"Racun",
            L"\u6bd2", L"Zatrucie", L"Veneno", L"\u041e\u0442\u0440\u0430\u0432\u043b\u0435\u043d\u0438\u0435",
            L"Lason", L"\u041e\u0442\u0440\u0443\u0454\u043d\u043d\u044f", L"\u4e2d\u6bd2"}},
        {L"Movement Speed Factor", {L"Movement speed multiplier", L"Bewegungstempomultiplikator", L"Multiplicador de velocidad de movimiento", L"Pengali kecepatan gerak",
            L"\u79fb\u52d5\u901f\u5ea6\u500d\u7387", L"Mno\u017cnik szybko\u015bci ruchu", L"Multiplicador de velocidade de movimento", L"\u041c\u043d\u043e\u0436\u0438\u0442\u0435\u043b\u044c \u0441\u043a\u043e\u0440\u043e\u0441\u0442\u0438 \u0434\u0432\u0438\u0436\u0435\u043d\u0438\u044f",
            L"Multiplier ng bilis ng kilos", L"\u041c\u043d\u043e\u0436\u043d\u0438\u043a \u0448\u0432\u0438\u0434\u043a\u043e\u0441\u0442\u0456 \u0440\u0443\u0445\u0443", L"\u79fb\u52d5\u901f\u5ea6\u500d\u7387"}},
    };

    inline std::size_t Locale()
    {
        const auto* locale = I18N::GetCurrentLocale();
        for (std::size_t i = 0; locale && i < Locales.size(); ++i)
        {
            if (Locales[i] == locale) return i;
        }
        return 0;
    }

    inline const wchar_t* Get(Label label)
    {
        return Headings[static_cast<std::size_t>(label)][Locale()];
    }

    inline void NormalizeLegacySpanish(wchar_t* text)
    {
        for (auto* read = text; *read; ++read)
        {
            wchar_t character = *read;
            switch (character)
            {
            case L'\u00e1': character = L'a'; break;
            case L'\u00e9': character = L'e'; break;
            case L'\u00ed': character = L'i'; break;
            case L'\u00f3': character = L'o'; break;
            case L'\u00fa':
            case L'\u00fc': character = L'u'; break;
            case L'\u00f1': character = L'n'; break;
            case L'\u00c1': character = L'A'; break;
            case L'\u00c9': character = L'E'; break;
            case L'\u00cd': character = L'I'; break;
            case L'\u00d3': character = L'O'; break;
            case L'\u00da':
            case L'\u00dc': character = L'U'; break;
            case L'\u00d1': character = L'N'; break;
            case L'\u2018':
            case L'\u2019': character = L'\''; break;
            case L'\u201c':
            case L'\u201d': character = L'"'; break;
            case L'\u2013':
            case L'\u2014':
            case L'\u00b7': character = L'-'; break;
            case L'\u00a0': character = L' '; break;
            case L'\u00a1':
            case L'\u00bf':
            case L'\u0301':
            case L'\u0303':
            case L'\u0308':
            case L'\u200b': continue;
            }
            *text++ = character;
        }
        *text = L'\0';
    }

    inline std::wstring DisplayText(std::wstring_view value)
    {
        std::wstring text(value);
        if (Locale() == 2)
        {
            NormalizeLegacySpanish(text.data());
            text.resize(std::char_traits<wchar_t>::length(text.c_str()));
        }
        return text;
    }

    namespace Detail
    {
        struct Variant
        {
            int effect;
            int base;
            Label grade;
        };

        inline constexpr Variant Variants[]{
            {101, 29, Label::Mastery}, {102, 30, Label::Mastery}, {119, 30, Label::Enhanced},
            {135, 8, Label::Proficiency}, {136, 8, Label::Mastery},
            {138, 82, Label::Enhanced}, {139, 82, Label::Mastery}, {140, 4, Label::Mastery},
            {143, 6, Label::Enhanced}, {144, 73, Label::Enhanced},
            {148, 5, Label::Mastery}, {149, 5, Label::Enhanced},
            {153, 131, Label::Enhanced}, {154, 131, Label::Mastery}, {155, 130, Label::Enhanced},
            {160, 159, Label::Enhanced}, {161, 142, Label::Enhanced},
            {162, 76, Label::Enhanced}, {163, 77, Label::Enhanced},
            {165, 134, Label::Enhanced}, {167, 166, Label::Enhanced},
            {190, 29, Label::Enhanced}, {191, 29, Label::Enhanced}, {192, 29, Label::Enhanced},
            {193, 29, Label::Enhanced}, {194, 29, Label::Mastery},
        };

        using LegacyTitles = std::array<std::wstring, 256>;

        inline std::wstring DecodeLegacyTitle(const char* input, std::size_t length, const char* encoding)
        {
            const SDL_iconv_t converter = SDL_iconv_open("WCHAR_T", encoding);
            if (converter == (SDL_iconv_t)-1)
                return {};

            std::array<wchar_t, 51> output{};
            auto* outputBytes = reinterpret_cast<char*>(output.data());
            std::size_t outputSpace = sizeof(output);
            const auto result = SDL_iconv(converter, &input, &length, &outputBytes, &outputSpace);
            SDL_iconv_close(converter);
            if (result == SDL_ICONV_ERROR || result == SDL_ICONV_E2BIG ||
                result == SDL_ICONV_EILSEQ || result == SDL_ICONV_EINVAL || length != 0)
                return {};
            return {output.data(), (sizeof(output) - outputSpace) / sizeof(wchar_t)};
        }

        inline LegacyTitles LoadLegacyTitles(const char* path, bool isLatinCatalog)
        {
            LegacyTitles titles;
            std::ifstream file(path, std::ios::binary);
            if (!file) return titles;

            std::array<unsigned char, 4> header{};
            if (!file.read(reinterpret_cast<char*>(header.data()), header.size())) return titles;
            const auto count = static_cast<unsigned>(header[0]) | static_cast<unsigned>(header[1]) << 8
                | static_cast<unsigned>(header[2]) << 16 | static_cast<unsigned>(header[3]) << 24;
            // The installed tables store encrypted 158-byte records and a four-byte trailer.
            constexpr std::size_t RecordSize = 158;
            if (count > titles.size()) return titles;
            file.seekg(0, std::ios::end);
            if (file.tellg() != static_cast<std::streamoff>(8 + count * RecordSize)) return titles;
            file.seekg(4);

            constexpr std::array<unsigned char, 3> Key{0xfc, 0xcf, 0xab};
            std::array<unsigned char, RecordSize> record{};
            for (unsigned row = 0; row < count; ++row)
            {
                if (!file.read(reinterpret_cast<char*>(record.data()), record.size())) return {};
                for (std::size_t i = 0; i < record.size(); ++i) record[i] ^= Key[i % Key.size()];

                const auto id = static_cast<unsigned>(record[0]) | static_cast<unsigned>(record[1]) << 8;
                if (id == 0 || id >= titles.size()) continue;
                constexpr int NameAt = 5, NameCapacity = 50;
                const auto* source = reinterpret_cast<const char*>(record.data() + NameAt);
                int length = 0;
                while (length < NameCapacity && source[length] != '\0') ++length;
                if (length == 0) continue;

                auto name = DecodeLegacyTitle(source, static_cast<std::size_t>(length), "UTF-8");
                if (name.empty() && isLatinCatalog)
                    name = DecodeLegacyTitle(source, static_cast<std::size_t>(length), "WINDOWS-1252");
                titles[id] = std::move(name);
            }
            return titles;
        }

        inline std::wstring_view LegacyTitle(int id, std::size_t locale)
        {
            if (id <= 0 || id >= 256) return {};
            if (locale == 2)
            {
                static const auto Spanish = LoadLegacyTitles("Data/Local/Spn/BuffEffect_spn.bmd", true);
                if (!Spanish[id].empty()) return Spanish[id];
            }
            else if (locale == 6)
            {
                static const auto Portuguese = LoadLegacyTitles("Data/Local/Por/BuffEffect_por.bmd", true);
                if (!Portuguese[id].empty()) return Portuguese[id];
            }
            static const auto English = LoadLegacyTitles("Data/Local/Eng/BuffEffect_eng.bmd", false);
            return English[id];
        }
    }

    inline std::wstring Title(int effectId, std::wstring_view nativeFallback)
    {
        const auto locale = Locale();
        int baseId = effectId;
        const wchar_t* grade = nullptr;
        for (const auto& variant : Detail::Variants)
        {
            if (variant.effect != effectId) continue;
            baseId = variant.base;
            grade = Headings[static_cast<std::size_t>(variant.grade)][locale];
            break;
        }
        for (const auto& effect : Effects)
        {
            if (effect.id != baseId) continue;
            std::wstring name = effect.labels[locale];
            if (grade != nullptr)
            {
                name.append(L" (").append(grade).append(L")");
            }
            return name;
        }

        // Older installs provide native names for additional consumables in these three languages.
        // Let unrecognized custom effects keep their own name if the catalog has no such ID.
        if (const auto title = Detail::LegacyTitle(effectId, locale); !title.empty())
            return DisplayText(title);
        return nativeFallback.empty() ? std::wstring(Get(Label::Active)) : DisplayText(nativeFallback);
    }

    inline std::wstring Improvement(std::wstring_view row)
    {
        const auto delimiter = row.find(L':');
        if (delimiter == std::wstring_view::npos) return DisplayText(row);

        const auto locale = Locale();
        auto key = row.substr(0, delimiter);
        if (key == L"Stun Chance") key = L"Mastery Stun Chance (MST)";
        for (const auto& stat : Stats)
        {
            if (stat.designation != key) continue;
            std::wstring display(stat.labels[locale]);
            display.append(row.substr(delimiter));
            return display;
        }

        std::wstring display = DisplayText(key);
        display.append(row.substr(delimiter));
        return display;
    }
}
