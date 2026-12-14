#pragma once

#include <array>
#include <string_view>
#include "I18N/All.h"

namespace UI::Theme::ParisMuHelperText
{
    enum class Label
    {
        AutoPickup,
        NormalItems,
        SetItems,
        PlayerDrops,
        OtherItems,
        Common,
        Rare,
        Epic,
        Legendary,
        RepairGear,
        Restock,
        EquipWings,
        EquipPet,
        TownOnDeath,
        TownWhenFull,
        ReturnGate,
        Minimize,
        Notifications,
        SaveOnExit,
        Radius,
        MapDelay,
        SkillPause,
        Pickup,
        PickupFilters,
        Rarity,
        PickupOptions,
        Assistant,
        Safety,
        Routine,
        Other,
        Defense,
        RavenMode,
        Ancient,
        Condition,
        Nearby,
        Selected,
        ExtraItems,
        Save,
        Reset,
        Configure,
        Options,
        Unavailable,
        Quota,
        UsedTime,
        InitialFee,
        HourlyFee,
        Unlimited,
        Free,
        Off,
        Unset,
        BasicAttack,
        Combat,
        HuntAndPickup,
        HuntRadius,
        OfflineHint,
        StartOnlineFirst,
        OfflineActivate,
        Tiles,
        ReturnToSpot,
        StayNearby,
        AllowedJewels,
        Equipment,
        ItemList,
        Allowed,
        Buffs,
        Potions,
        OfflineMembershipDisabled,
        OfflineQuotaExhausted,
    };

    // The order matches the locale codes below. Use live I18N locale selection
    // so a language change is visible the next time the controls render.
    inline constexpr std::array<std::string_view, 11> Locales{
        "en", "de", "es", "id", "ja", "pl", "pt", "ru", "tl", "uk", "zh-TW",
    };
    inline constexpr std::array<const wchar_t*, Locales.size()> Translations[]{
        // AutoPickup
        {L"Auto-pickup", L"Automatisch sammeln", L"Recoger autom\u00e1ticamente", L"Ambil otomatis",
         L"\u81ea\u52d5\u3067\u62fe\u3046", L"Zbieraj automatycznie", L"Coletar automaticamente", L"\u0410\u0432\u0442\u043e\u0441\u0431\u043e\u0440",
         L"Awtomatikong pulutin", L"\u0410\u0432\u0442\u043e\u0437\u0431\u0456\u0440", L"\u81ea\u52d5\u62fe\u53d6"},
        // NormalItems
        {L"Normal items", L"Normale Items", L"\u00cdtems normales", L"Item biasa",
         L"\u901a\u5e38\u30a2\u30a4\u30c6\u30e0", L"Zwyk\u0142e przedmioty", L"Itens comuns", L"\u041e\u0431\u044b\u0447\u043d\u044b\u0435 \u043f\u0440\u0435\u0434\u043c\u0435\u0442\u044b",
         L"Karaniwang item", L"\u0417\u0432\u0438\u0447\u0430\u0439\u043d\u0456 \u043f\u0440\u0435\u0434\u043c\u0435\u0442\u0438", L"\u4e00\u822c\u9053\u5177"},
        // SetItems
        {L"Set items", L"Set-Items", L"\u00cdtems de set", L"Item set",
         L"\u30bb\u30c3\u30c8\u30a2\u30a4\u30c6\u30e0", L"Przedmioty zestawu", L"Itens de conjunto", L"\u041f\u0440\u0435\u0434\u043c\u0435\u0442\u044b \u043d\u0430\u0431\u043e\u0440\u0430",
         L"Mga item ng set", L"\u041f\u0440\u0435\u0434\u043c\u0435\u0442\u0438 \u043a\u043e\u043c\u043f\u043b\u0435\u043a\u0442\u0443", L"\u5957\u88dd\u9053\u5177"},
        // PlayerDrops
        {L"Player drops", L"Spieler-Drops", L"De jugadores", L"Jatuhan pemain",
         L"\u30d7\u30ec\u30a4\u30e4\u30fc\u306e\u30c9\u30ed\u30c3\u30d7", L"Upuszczone przez graczy", L"Soltos por jogadores", L"\u041e\u0442 \u0438\u0433\u0440\u043e\u043a\u043e\u0432",
         L"Hulog ng manlalaro", L"\u0412\u0456\u0434 \u0433\u0440\u0430\u0432\u0446\u0456\u0432", L"\u73a9\u5bb6\u4e1f\u68c4\u7269"},
        // OtherItems
        {L"Other items", L"Andere Items", L"Otros \u00edtems", L"Item lain",
         L"\u305d\u306e\u4ed6\u306e\u30a2\u30a4\u30c6\u30e0", L"Inne przedmioty", L"Outros itens", L"\u0414\u0440\u0443\u0433\u0438\u0435 \u043f\u0440\u0435\u0434\u043c\u0435\u0442\u044b",
         L"Ibang item", L"\u0406\u043d\u0448\u0456 \u043f\u0440\u0435\u0434\u043c\u0435\u0442\u0438", L"\u5176\u4ed6\u9053\u5177"},
        // Common
        {L"Common", L"Gew\u00f6hnlich", L"Com\u00fan", L"Umum",
         L"\u30b3\u30e2\u30f3", L"Pospolity", L"Comum", L"\u041e\u0431\u044b\u0447\u043d\u044b\u0439",
         L"Karaniwan", L"\u0417\u0432\u0438\u0447\u0430\u0439\u043d\u0438\u0439", L"\u666e\u901a"},
        // Rare
        {L"Rare", L"Selten", L"Raro", L"Langka",
         L"\u30ec\u30a2", L"Rzadki", L"Raro", L"\u0420\u0435\u0434\u043a\u0438\u0439",
         L"Bihira", L"\u0420\u0456\u0434\u043a\u0456\u0441\u043d\u0438\u0439", L"\u7a00\u6709"},
        // Epic
        {L"Epic", L"Episch", L"\u00c9pico", L"Epik",
         L"\u30a8\u30d4\u30c3\u30af", L"Epicki", L"\u00c9pico", L"\u042d\u043f\u0438\u0447\u0435\u0441\u043a\u0438\u0439",
         L"Epiko", L"\u0415\u043f\u0456\u0447\u043d\u0438\u0439", L"\u53f2\u8a69"},
        // Legendary
        {L"Legendary", L"Legend\u00e4r", L"Legendario", L"Legendaris",
         L"\u30ec\u30b8\u30a7\u30f3\u30c9", L"Legendarny", L"Lend\u00e1rio", L"\u041b\u0435\u0433\u0435\u043d\u0434\u0430\u0440\u043d\u044b\u0439",
         L"Maalamat", L"\u041b\u0435\u0433\u0435\u043d\u0434\u0430\u0440\u043d\u0438\u0439", L"\u50b3\u5947"},
        // RepairGear
        {L"Auto-repair equipment", L"Ausr\u00fcstung reparieren", L"Reparar equipo autom\u00e1ticamente", L"Perbaiki perlengkapan otomatis",
         L"\u88c5\u5099\u3092\u81ea\u52d5\u4fee\u7406", L"Naprawiaj ekwipunek", L"Reparar equipamentos", L"\u0410\u0432\u0442\u043e\u0440\u0435\u043c\u043e\u043d\u0442 \u0441\u043d\u0430\u0440\u044f\u0436\u0435\u043d\u0438\u044f",
         L"Awtomatikong ayusin ang gamit", L"\u0410\u0432\u0442\u043e\u0440\u0435\u043c\u043e\u043d\u0442 \u0441\u043f\u043e\u0440\u044f\u0434\u0436\u0435\u043d\u043d\u044f", L"\u81ea\u52d5\u4fee\u7406\u88dd\u5099"},
        // Restock
        {L"Restock potions", L"Tr\u00e4nke auff\u00fcllen", L"Reabastecer pociones", L"Isi ulang ramuan",
         L"\u30dd\u30fc\u30b7\u30e7\u30f3\u3092\u88dc\u5145", L"Uzupe\u0142niaj mikstury", L"Repor po\u00e7\u00f5es", L"\u041f\u043e\u043f\u043e\u043b\u043d\u044f\u0442\u044c \u0437\u0435\u043b\u044c\u044f",
         L"Magdagdag ng potion", L"\u041f\u043e\u043f\u043e\u0432\u043d\u044e\u0432\u0430\u0442\u0438 \u0437\u0456\u043b\u043b\u044f", L"\u88dc\u5145\u85e5\u6c34"},
        // EquipWings
        {L"Auto-equip wings", L"Fl\u00fcgel anlegen", L"Usar alas autom\u00e1ticamente", L"Pasang sayap otomatis",
         L"\u7ffc\u3092\u81ea\u52d5\u88c5\u5099", L"Zak\u0142adaj skrzyd\u0142a", L"Equipar asas", L"\u0410\u0432\u0442\u043e\u044d\u043a\u0438\u043f\u0438\u0440\u043e\u0432\u043a\u0430 \u043a\u0440\u044b\u043b\u044c\u0435\u0432",
         L"Awtomatikong isuot ang pakpak", L"\u0410\u0432\u0442\u043e\u0441\u043f\u043e\u0440\u044f\u0434\u0436\u0435\u043d\u043d\u044f \u043a\u0440\u0438\u043b", L"\u81ea\u52d5\u88dd\u5099\u7fc5\u8180"},
        // EquipPet
        {L"Auto-equip pets", L"Begleiter ausr\u00fcsten", L"Usar mascotas autom\u00e1ticamente", L"Pasang pet otomatis",
         L"\u30da\u30c3\u30c8\u3092\u81ea\u52d5\u88c5\u5099", L"Wyposa\u017caj zwierzaki", L"Equipar mascotes", L"\u0410\u0432\u0442\u043e\u044d\u043a\u0438\u043f\u0438\u0440\u043e\u0432\u043a\u0430 \u043f\u0438\u0442\u043e\u043c\u0446\u0435\u0432",
         L"Awtomatikong gamitin ang alaga", L"\u0410\u0432\u0442\u043e\u0441\u043f\u043e\u0440\u044f\u0434\u0436\u0435\u043d\u043d\u044f \u0443\u043b\u044e\u0431\u043b\u0435\u043d\u0446\u0456\u0432", L"\u81ea\u52d5\u88dd\u5099\u5bf5\u7269"},
        // TownOnDeath
        {L"Return to town on death", L"Nach Tod in die Stadt", L"Regresar al pueblo al morir", L"Ke kota saat mati",
         L"\u6b7b\u4ea1\u6642\u306b\u8857\u3078\u623b\u308b", L"Wr\u00f3\u0107 do miasta po \u015bmierci", L"Voltar \u00e0 cidade ao morrer", L"\u0412 \u0433\u043e\u0440\u043e\u0434 \u043f\u043e\u0441\u043b\u0435 \u0441\u043c\u0435\u0440\u0442\u0438",
         L"Bumalik sa bayan kapag namatay", L"\u0414\u043e \u043c\u0456\u0441\u0442\u0430 \u043f\u0456\u0441\u043b\u044f \u0441\u043c\u0435\u0440\u0442\u0456", L"\u6b7b\u4ea1\u6642\u8fd4\u56de\u57ce\u93ae"},
        // TownWhenFull
        {L"Return when inventory is full", L"Zur\u00fcck bei vollem Inventar", L"Regresar si el inventario se llena", L"Kembali saat tas penuh",
         L"\u6240\u6301\u54c1\u304c\u6e80\u676f\u306a\u3089\u8857\u3078\u623b\u308b", L"Wr\u00f3\u0107, gdy ekwipunek jest pe\u0142ny", L"Voltar com invent\u00e1rio cheio", L"\u0412 \u0433\u043e\u0440\u043e\u0434 \u043f\u0440\u0438 \u043f\u043e\u043b\u043d\u043e\u043c \u0438\u043d\u0432\u0435\u043d\u0442\u0430\u0440\u0435",
         L"Bumalik kapag puno ang imbentaryo", L"\u0414\u043e \u043c\u0456\u0441\u0442\u0430 \u043f\u0440\u0438 \u043f\u043e\u0432\u043d\u043e\u043c\u0443 \u0456\u043d\u0432\u0435\u043d\u0442\u0430\u0440\u0456", L"\u80cc\u5305\u6eff\u6642\u8fd4\u56de\u57ce\u93ae"},
        // ReturnGate
        {L"Use portal when done", L"Portal am Ende benutzen", L"Usar portal al terminar la rutina", L"Gunakan portal saat selesai",
         L"\u7d42\u4e86\u6642\u306b\u30dd\u30fc\u30bf\u30eb\u3092\u4f7f\u3046", L"U\u017cyj portalu po zako\u0144czeniu", L"Usar portal ao terminar", L"\u0412 \u043f\u043e\u0440\u0442\u0430\u043b \u043f\u043e \u0437\u0430\u0432\u0435\u0440\u0448\u0435\u043d\u0438\u0438",
         L"Gamitin ang portal pagkatapos", L"\u0423 \u043f\u043e\u0440\u0442\u0430\u043b \u043f\u0456\u0441\u043b\u044f \u0437\u0430\u0432\u0435\u0440\u0448\u0435\u043d\u043d\u044f", L"\u7d50\u675f\u6642\u4f7f\u7528\u50b3\u9001\u9580"},
        // Minimize
        {L"Minimize at start", L"Beim Start minimieren", L"Minimizar ventana al iniciar", L"Minimalkan saat mulai",
         L"\u958b\u59cb\u6642\u306b\u6700\u5c0f\u5316", L"Minimalizuj przy starcie", L"Minimizar ao iniciar", L"\u0421\u0432\u0435\u0440\u043d\u0443\u0442\u044c \u043f\u0440\u0438 \u0437\u0430\u043f\u0443\u0441\u043a\u0435",
         L"I-minimize sa pagsisimula", L"\u0417\u0433\u043e\u0440\u043d\u0443\u0442\u0438 \u043f\u0456\u0434 \u0447\u0430\u0441 \u0437\u0430\u043f\u0443\u0441\u043a\u0443", L"\u555f\u52d5\u6642\u6700\u5c0f\u5316"},
        // Notifications
        {L"Show notifications", L"Benachrichtigungen", L"Mostrar notificaciones", L"Tampilkan notifikasi",
         L"\u901a\u77e5\u3092\u8868\u793a", L"Pokazuj powiadomienia", L"Exibir notifica\u00e7\u00f5es", L"\u041f\u043e\u043a\u0430\u0437\u044b\u0432\u0430\u0442\u044c \u0443\u0432\u0435\u0434\u043e\u043c\u043b\u0435\u043d\u0438\u044f",
         L"Ipakita ang mga abiso", L"\u041f\u043e\u043a\u0430\u0437\u0443\u0432\u0430\u0442\u0438 \u0441\u043f\u043e\u0432\u0456\u0449\u0435\u043d\u043d\u044f", L"\u986f\u793a\u901a\u77e5"},
        // SaveOnExit
        {L"Save settings on exit", L"Beim Schlie\u00dfen speichern", L"Guardar configuraci\u00f3n al salir", L"Simpan pengaturan saat keluar",
         L"\u7d42\u4e86\u6642\u306b\u8a2d\u5b9a\u3092\u4fdd\u5b58", L"Zapisuj przy zamkni\u0119ciu", L"Salvar ao sair", L"\u0421\u043e\u0445\u0440\u0430\u043d\u044f\u0442\u044c \u043d\u0430\u0441\u0442\u0440\u043e\u0439\u043a\u0438 \u043f\u0440\u0438 \u0432\u044b\u0445\u043e\u0434\u0435",
         L"I-save ang setting sa paglabas", L"\u0417\u0431\u0435\u0440\u0456\u0433\u0430\u0442\u0438 \u043d\u0430\u043b\u0430\u0448\u0442\u0443\u0432\u0430\u043d\u043d\u044f \u043f\u0440\u0438 \u0432\u0438\u0445\u043e\u0434\u0456", L"\u96e2\u958b\u6642\u5132\u5b58\u8a2d\u5b9a"},
        // Radius
        {L"Movement radius", L"Bewegungsradius", L"Radio de movimiento", L"Radius gerak",
         L"\u79fb\u52d5\u7bc4\u56f2", L"Zasi\u0119g ruchu", L"Raio de movimento", L"\u0420\u0430\u0434\u0438\u0443\u0441 \u0434\u0432\u0438\u0436\u0435\u043d\u0438\u044f",
         L"Saklaw ng galaw", L"\u0420\u0430\u0434\u0456\u0443\u0441 \u0440\u0443\u0445\u0443", L"\u79fb\u52d5\u7bc4\u570d"},
        // MapDelay
        {L"Map change delay (s)", L"Kartenwechselpause (s)", L"Espera al cambiar mapa (s)", L"Jeda ganti peta (dtk)",
         L"\u30de\u30c3\u30d7\u5207\u66ff\u5f85\u3061 (\u79d2)", L"Czekaj po zmianie mapy (s)", L"Espera ao mudar mapa (s)", L"\u041f\u0430\u0443\u0437\u0430 \u043f\u0440\u0438 \u0441\u043c\u0435\u043d\u0435 \u043a\u0430\u0440\u0442\u044b (\u0441)",
         L"Hintay sa paglipat ng mapa (s)", L"\u041f\u0430\u0443\u0437\u0430 \u043f\u0440\u0438 \u0437\u043c\u0456\u043d\u0456 \u043a\u0430\u0440\u0442\u0438 (\u0441)", L"\u63db\u5730\u5716\u7b49\u5f85\uff08\u79d2\uff09"},
        // SkillPause
        {L"Skill interval (ms)", L"Fertigkeitspause (ms)", L"Pausa de habilidades (ms)", L"Jeda skill (ms)",
         L"\u30b9\u30ad\u30eb\u9593\u9694 (ms)", L"Odst\u0119p atak\u00f3w (ms)", L"Pausa entre habilidades (ms)", L"\u0418\u043d\u0442\u0435\u0440\u0432\u0430\u043b \u043d\u0430\u0432\u044b\u043a\u043e\u0432 (\u043c\u0441)",
         L"Pagitan ng skill (ms)", L"\u0406\u043d\u0442\u0435\u0440\u0432\u0430\u043b \u043d\u0430\u0432\u0438\u0447\u043e\u043a (\u043c\u0441)", L"\u6280\u80fd\u9593\u9694\uff08\u6beb\u79d2\uff09"},
        // Pickup
        {L"Item pickup", L"Items sammeln", L"Recogida de \u00edtems", L"Pengambilan item",
         L"\u30a2\u30a4\u30c6\u30e0\u62fe\u5f97", L"Zbieranie przedmiot\u00f3w", L"Coleta de itens", L"\u0421\u0431\u043e\u0440 \u043f\u0440\u0435\u0434\u043c\u0435\u0442\u043e\u0432",
         L"Pagpulot ng item", L"\u0417\u0431\u0456\u0440 \u043f\u0440\u0435\u0434\u043c\u0435\u0442\u0456\u0432", L"\u9053\u5177\u62fe\u53d6"},
        // PickupFilters
        {L"Pickup filters", L"Sammelfilter", L"Filtros de recogida", L"Filter pengambilan",
         L"\u62fe\u5f97\u30d5\u30a3\u30eb\u30bf\u30fc", L"Filtry zbierania", L"Filtros de coleta", L"\u0424\u0438\u043b\u044c\u0442\u0440\u044b \u0441\u0431\u043e\u0440\u0430",
         L"Mga filter sa pagpulot", L"\u0424\u0456\u043b\u044c\u0442\u0440\u0438 \u0437\u0431\u043e\u0440\u0443", L"\u62fe\u53d6\u7be9\u9078"},
        // Rarity
        {L"Rarity", L"Seltenheit", L"Rareza", L"Kelangkaan",
         L"\u30ec\u30a2\u5ea6", L"Rzadko\u015b\u0107", L"Raridade", L"\u0420\u0435\u0434\u043a\u043e\u0441\u0442\u044c",
         L"Pambihira", L"\u0420\u0456\u0434\u043a\u0456\u0441\u043d\u0456\u0441\u0442\u044c", L"\u7a00\u6709\u5ea6"},
        // PickupOptions
        {L"Pickup options", L"Sammeloptionen", L"Opciones de recogida", L"Opsi pengambilan",
         L"\u62fe\u5f97\u8a2d\u5b9a", L"Opcje zbierania", L"Op\u00e7\u00f5es de coleta", L"\u041d\u0430\u0441\u0442\u0440\u043e\u0439\u043a\u0438 \u0441\u0431\u043e\u0440\u0430",
         L"Opsyon sa pagpulot", L"\u041d\u0430\u043b\u0430\u0448\u0442\u0443\u0432\u0430\u043d\u043d\u044f \u0437\u0431\u043e\u0440\u0443", L"\u62fe\u53d6\u9078\u9805"},
        // Assistant
        {L"General assistant", L"Allgemeine Hilfe", L"Asistente general", L"Asisten umum",
         L"\u57fa\u672c\u30a2\u30b7\u30b9\u30c8", L"Asystent og\u00f3lny", L"Assistente geral", L"\u041e\u0431\u0449\u0438\u0439 \u043f\u043e\u043c\u043e\u0449\u043d\u0438\u043a",
         L"Pangkalahatang katulong", L"\u0417\u0430\u0433\u0430\u043b\u044c\u043d\u0438\u0439 \u043f\u043e\u043c\u0456\u0447\u043d\u0438\u043a", L"\u4e00\u822c\u52a9\u624b"},
        // Safety
        {L"Safety and behavior", L"Sicherheit und Verhalten", L"Seguridad y comportamiento", L"Keamanan dan perilaku",
         L"\u5b89\u5168\u3068\u52d5\u4f5c", L"Bezpiecze\u0144stwo i zachowanie", L"Seguran\u00e7a e comportamento", L"\u0411\u0435\u0437\u043e\u043f\u0430\u0441\u043d\u043e\u0441\u0442\u044c \u0438 \u043f\u043e\u0432\u0435\u0434\u0435\u043d\u0438\u0435",
         L"Kaligtasan at kilos", L"\u0411\u0435\u0437\u043f\u0435\u043a\u0430 \u0439 \u043f\u043e\u0432\u0435\u0434\u0456\u043d\u043a\u0430", L"\u5b89\u5168\u8207\u884c\u70ba"},
        // Routine
        {L"Routine settings", L"Routineneinstellungen", L"Ajustes de rutina", L"Pengaturan rutinitas",
         L"\u52d5\u4f5c\u8a2d\u5b9a", L"Ustawienia dzia\u0142ania", L"Ajustes da rotina", L"\u041d\u0430\u0441\u0442\u0440\u043e\u0439\u043a\u0438 \u0440\u0430\u0431\u043e\u0442\u044b",
         L"Ayos ng gawain", L"\u041d\u0430\u043b\u0430\u0448\u0442\u0443\u0432\u0430\u043d\u043d\u044f \u0440\u043e\u0431\u043e\u0442\u0438", L"\u4f8b\u884c\u8a2d\u5b9a"},
        // Other
        {L"Other", L"Sonstiges", L"Otros", L"Lainnya",
         L"\u305d\u306e\u4ed6", L"Inne", L"Outros", L"\u041f\u0440\u043e\u0447\u0435\u0435",
         L"Iba pa", L"\u0406\u043d\u0448\u0435", L"\u5176\u4ed6"},
        // Defense
        {L"Invitations and defense", L"Einladungen und Abwehr", L"Invitaciones y defensa", L"Undangan dan pertahanan",
         L"\u62db\u5f85\u3068\u9632\u5fa1", L"Zaproszenia i obrona", L"Convites e defesa", L"\u041f\u0440\u0438\u0433\u043b\u0430\u0448\u0435\u043d\u0438\u044f \u0438 \u0437\u0430\u0449\u0438\u0442\u0430",
         L"Imbitasyon at depensa", L"\u0417\u0430\u043f\u0440\u043e\u0448\u0435\u043d\u043d\u044f \u0439 \u0437\u0430\u0445\u0438\u0441\u0442", L"\u9080\u8acb\u8207\u9632\u79a6"},
        // RavenMode
        {L"Dark Raven mode", L"Dark-Raven-Modus", L"Modo de Dark Raven", L"Mode Dark Raven",
         L"\u30c0\u30fc\u30af\u30ec\u30a4\u30f4\u30f3\u306e\u30e2\u30fc\u30c9", L"Tryb Dark Raven", L"Modo do Dark Raven", L"\u0420\u0435\u0436\u0438\u043c Dark Raven",
         L"Mode ng Dark Raven", L"\u0420\u0435\u0436\u0438\u043c Dark Raven", L"\u9ed1\u9df9\u6a21\u5f0f"},
        // Ancient
        {L"Ancient", L"Antik", L"Ancestral", L"Ancient",
         L"\u53e4\u4ee3", L"Staro\u017cytny", L"Ancestral", L"\u0414\u0440\u0435\u0432\u043d\u0438\u0439",
         L"Sinauna", L"\u0421\u0442\u0430\u0440\u043e\u0434\u0430\u0432\u043d\u0456\u0439", L"\u9060\u53e4"},
        // Condition
        {L"Cond.", L"Bed.", L"Condici\u00f3n", L"Syarat",
         L"\u6761\u4ef6", L"War.", L"Cond.", L"\u0423\u0441\u043b.",
         L"Kond.", L"\u0423\u043c.", L"\u689d\u4ef6"},
        // Nearby
        {L"Pick up nearby items", L"Nahe Items sammeln", L"Recoger \u00edtems cercanos", L"Ambil item terdekat",
         L"\u8fd1\u304f\u306e\u30a2\u30a4\u30c6\u30e0\u3092\u62fe\u3046", L"Zbieraj pobliskie przedmioty", L"Coletar itens pr\u00f3ximos", L"\u0421\u043e\u0431\u0438\u0440\u0430\u0442\u044c \u043f\u0440\u0435\u0434\u043c\u0435\u0442\u044b \u0440\u044f\u0434\u043e\u043c",
         L"Pulutin ang kalapit na item", L"\u0417\u0431\u0438\u0440\u0430\u0442\u0438 \u043f\u0440\u0435\u0434\u043c\u0435\u0442\u0438 \u043f\u043e\u0440\u0443\u0447", L"\u62fe\u53d6\u9644\u8fd1\u9053\u5177"},
        // Selected
        {L"Pick up selected items", L"Gew\u00e4hlte Items sammeln", L"Recoger \u00edtems seleccionados", L"Ambil item pilihan",
         L"\u9078\u629e\u3057\u305f\u30a2\u30a4\u30c6\u30e0\u3092\u62fe\u3046", L"Zbieraj wybrane przedmioty", L"Coletar itens selecionados", L"\u0421\u043e\u0431\u0438\u0440\u0430\u0442\u044c \u0432\u044b\u0431\u0440\u0430\u043d\u043d\u044b\u0435 \u043f\u0440\u0435\u0434\u043c\u0435\u0442\u044b",
         L"Pulutin ang napiling item", L"\u0417\u0431\u0438\u0440\u0430\u0442\u0438 \u0432\u0438\u0431\u0440\u0430\u043d\u0456 \u043f\u0440\u0435\u0434\u043c\u0435\u0442\u0438", L"\u62fe\u53d6\u9078\u5b9a\u9053\u5177"},
        // ExtraItems
        {L"Use extra item list", L"Zusatzliste verwenden", L"Usar lista de \u00edtems adicionales", L"Pakai daftar item tambahan",
         L"\u8ffd\u52a0\u30a2\u30a4\u30c6\u30e0\u4e00\u89a7\u3092\u4f7f\u3046", L"U\u017cywaj listy dodatkowej", L"Usar lista de itens extras", L"\u0418\u0441\u043f\u043e\u043b\u044c\u0437\u043e\u0432\u0430\u0442\u044c \u0441\u043f\u0438\u0441\u043e\u043a \u043f\u0440\u0435\u0434\u043c\u0435\u0442\u043e\u0432",
         L"Gamitin ang dagdag na listahan", L"\u0412\u0438\u043a\u043e\u0440\u0438\u0441\u0442\u043e\u0432\u0443\u0432\u0430\u0442\u0438 \u0434\u043e\u0434\u0430\u0442\u043a\u043e\u0432\u0438\u0439 \u0441\u043f\u0438\u0441\u043e\u043a", L"\u4f7f\u7528\u984d\u5916\u9053\u5177\u6e05\u55ae"},
        // Save
        {L"Save", L"Speichern", L"Guardar", L"Simpan",
         L"\u4fdd\u5b58", L"Zapisz", L"Salvar", L"\u0421\u043e\u0445\u0440\u0430\u043d\u0438\u0442\u044c",
         L"I-save", L"\u0417\u0431\u0435\u0440\u0435\u0433\u0442\u0438", L"\u5132\u5b58"},
        // Reset
        {L"Reset", L"Zur\u00fccksetzen", L"Inicializar", L"Atur ulang",
         L"\u521d\u671f\u5316", L"Resetuj", L"Inicializar", L"\u0421\u0431\u0440\u043e\u0441",
         L"I-reset", L"\u0421\u043a\u0438\u043d\u0443\u0442\u0438", L"\u91cd\u8a2d"},
        // Configure
        {L"Settings", L"Einstellen", L"Configurar", L"Atur",
         L"\u8a2d\u5b9a", L"Ustaw", L"Configurar", L"\u041d\u0430\u0441\u0442\u0440\u043e\u0438\u0442\u044c",
         L"I-set up", L"\u041d\u0430\u043b\u0430\u0448\u0442\u0443\u0432\u0430\u0442\u0438", L"\u8a2d\u5b9a"},
        // Options
        {L"Options", L"Optionen", L"Otras opciones", L"Opsi lain",
         L"\u305d\u306e\u4ed6\u306e\u8a2d\u5b9a", L"Opcje", L"Outras op\u00e7\u00f5es", L"\u041d\u0430\u0441\u0442\u0440\u043e\u0439\u043a\u0438",
         L"Mga opsyon", L"\u041d\u0430\u043b\u0430\u0448\u0442\u0443\u0432\u0430\u043d\u043d\u044f", L"\u5176\u4ed6\u9078\u9805"},
        // Unavailable
        {L"Quota and fee unavailable", L"Zeit und Geb\u00fchr nicht verf\u00fcgbar", L"Cupo y precio no disponibles", L"Kuota dan biaya tidak tersedia",
         L"\u5229\u7528\u6642\u9593\u3068\u6599\u91d1\u3092\u53d6\u5f97\u3067\u304d\u307e\u305b\u3093", L"Limit i op\u0142ata niedost\u0119pne", L"Limite e pre\u00e7o indispon\u00edveis", L"\u041b\u0438\u043c\u0438\u0442 \u0438 \u0446\u0435\u043d\u0430 \u043d\u0435\u0434\u043e\u0441\u0442\u0443\u043f\u043d\u044b",
         L"Walang limit at bayad na datos", L"\u041b\u0456\u043c\u0456\u0442 \u0456 \u0446\u0456\u043d\u0430 \u043d\u0435\u0434\u043e\u0441\u0442\u0443\u043f\u043d\u0456", L"\u7121\u6cd5\u53d6\u5f97\u914d\u984d\u53ca\u50f9\u683c"},
        // Quota
        {L"Total quota", L"Gesamtzeit", L"Cupo total", L"Total kuota",
         L"\u5408\u8a08\u6642\u9593", L"\u0141\u0105czny limit", L"Limite total", L"\u041e\u0431\u0449\u0438\u0439 \u043b\u0438\u043c\u0438\u0442",
         L"Kabuuang limit", L"\u0417\u0430\u0433\u0430\u043b\u044c\u043d\u0438\u0439 \u043b\u0456\u043c\u0456\u0442", L"\u7e3d\u914d\u984d"},
        // UsedTime
        {L"Time used", L"Benutzte Zeit", L"Tiempo usado", L"Waktu terpakai",
         L"\u4f7f\u7528\u6e08\u307f\u6642\u9593", L"Czas u\u017cyty", L"Tempo usado", L"\u0418\u0441\u043f\u043e\u043b\u044c\u0437\u043e\u0432\u0430\u043d\u043e",
         L"Nagamit na oras", L"\u0412\u0438\u043a\u043e\u0440\u0438\u0441\u0442\u0430\u043d\u043e", L"\u5df2\u7528\u6642\u9593"},
        // InitialFee
        {L"Initial cost", L"Startkosten", L"Costo inicial", L"Biaya awal",
         L"\u521d\u56de\u6599\u91d1", L"Koszt pocz\u0105tkowy", L"Custo inicial", L"\u041d\u0430\u0447\u0430\u043b\u044c\u043d\u0430\u044f \u043f\u043b\u0430\u0442\u0430",
         L"Paunang bayad", L"\u041f\u043e\u0447\u0430\u0442\u043a\u043e\u0432\u0430 \u043f\u043b\u0430\u0442\u0430", L"\u521d\u59cb\u8cbb\u7528"},
        // HourlyFee
        {L"Hourly fee", L"Pro Stunde", L"Tarifa por hora", L"Tarif per jam",
         L"\u6642\u9593\u6599\u91d1", L"Op\u0142ata za godzin\u0119", L"Taxa por hora", L"\u0426\u0435\u043d\u0430 \u0437\u0430 \u0447\u0430\u0441",
         L"Bayad kada oras", L"\u041f\u043b\u0430\u0442\u0430 \u0437\u0430 \u0433\u043e\u0434\u0438\u043d\u0443", L"\u6bcf\u5c0f\u6642\u8cbb\u7528"},
        // Unlimited
        {L"Unlimited", L"Unbegrenzt", L"Sin l\u00edmite", L"Tanpa batas",
         L"\u7121\u5236\u9650", L"Bez limitu", L"Sem limite", L"\u0411\u0435\u0437 \u043e\u0433\u0440\u0430\u043d\u0438\u0447\u0435\u043d\u0438\u0439",
         L"Walang limit", L"\u0411\u0435\u0437 \u043e\u0431\u043c\u0435\u0436\u0435\u043d\u044c", L"\u7121\u9650\u5236"},
        // Free
        {L"Free", L"Kostenlos", L"Gratis", L"Gratis",
         L"\u7121\u6599", L"Bezp\u0142atnie", L"Gr\u00e1tis", L"\u0411\u0435\u0441\u043f\u043b\u0430\u0442\u043d\u043e",
         L"Libre", L"\u0411\u0435\u0437\u043a\u043e\u0448\u0442\u043e\u0432\u043d\u043e", L"\u514d\u8cbb"},
        // Off
        {L"Off", L"Aus", L"No", L"Nonaktif",
         L"\u7121\u52b9", L"Wy\u0142.", L"N\u00e3o", L"\u0412\u044b\u043a\u043b.",
         L"Naka-off", L"\u0412\u0438\u043c\u043a.", L"\u95dc\u9589"},
        // Unset
        {L"Not configured", L"Nicht eingestellt", L"Sin configurar", L"Belum diatur",
         L"\u672a\u8a2d\u5b9a", L"Nie ustawiono", L"N\u00e3o configurado", L"\u041d\u0435 \u043d\u0430\u0441\u0442\u0440\u043e\u0435\u043d\u043e",
         L"Hindi nakaayos", L"\u041d\u0435 \u043d\u0430\u043b\u0430\u0448\u0442\u043e\u0432\u0430\u043d\u043e", L"\u672a\u8a2d\u5b9a"},
        // BasicAttack
        {L"Normal attack", L"Normaler Angriff", L"Ataque normal", L"Serangan biasa",
         L"\u901a\u5e38\u653b\u6483", L"Atak zwyk\u0142y", L"Ataque normal", L"\u041e\u0431\u044b\u0447\u043d\u0430\u044f \u0430\u0442\u0430\u043a\u0430",
         L"Karaniwang atake", L"\u0417\u0432\u0438\u0447\u0430\u0439\u043d\u0430 \u0430\u0442\u0430\u043a\u0430", L"\u666e\u901a\u653b\u64ca"},
        // Combat
        {L"Combat", L"Kampf", L"Combate", L"Pertempuran",
         L"\u6226\u95d8", L"Walka", L"Combate", L"\u0411\u043e\u0439",
         L"Laban", L"\u0411\u0456\u0439", L"\u6230\u9b25"},
        // HuntAndPickup
        {L"Hunting and pickup", L"Jagd und Sammeln", L"Caza y recogida", L"Berburu dan mengambil",
         L"\u72e9\u308a\u3068\u62fe\u5f97", L"Polowanie i zbieranie", L"Ca\u00e7a e coleta", L"\u041e\u0445\u043e\u0442\u0430 \u0438 \u0441\u0431\u043e\u0440",
         L"Pangangaso at pagpulot", L"\u041f\u043e\u043b\u044e\u0432\u0430\u043d\u043d\u044f \u0442\u0430 \u0437\u0431\u0456\u0440", L"\u72e9\u7375\u8207\u62fe\u53d6"},
        // HuntRadius
        {L"Hunting range", L"Jagdradius", L"Rango de caza", L"Jangkauan berburu",
         L"\u72e9\u308a\u306e\u7bc4\u56f2", L"Zasi\u0119g polowania", L"Alcance de ca\u00e7a", L"\u0420\u0430\u0434\u0438\u0443\u0441 \u043e\u0445\u043e\u0442\u044b",
         L"Saklaw ng pangangaso", L"\u0420\u0430\u0434\u0456\u0443\u0441 \u043f\u043e\u043b\u044e\u0432\u0430\u043d\u043d\u044f", L"\u72e9\u7375\u7bc4\u570d"},
        // OfflineHint
        {L"Your character keeps hunting after you leave. Logging in ends the session.", L"Deine Figur jagt weiter. Erneutes Einloggen beendet die Sitzung.", L"Tu personaje seguir\u00e1 cazando. Volver a entrar termina la sesi\u00f3n.", L"Karakter tetap berburu. Masuk kembali mengakhiri sesi.",
         L"\u9000\u51fa\u5f8c\u3082\u72e9\u308a\u306f\u7d9a\u304d\u307e\u3059\u3002\u518d\u30ed\u30b0\u30a4\u30f3\u3059\u308b\u3068\u7d42\u4e86\u3057\u307e\u3059\u3002", L"Posta\u0107 dalej poluje. Ponowne logowanie ko\u0144czy sesj\u0119.", L"O personagem continua ca\u00e7ando. Entrar novamente encerra a sess\u00e3o.", L"\u041f\u0435\u0440\u0441\u043e\u043d\u0430\u0436 \u043f\u0440\u043e\u0434\u043e\u043b\u0436\u0438\u0442 \u043e\u0445\u043e\u0442\u0443. \u0412\u0445\u043e\u0434 \u0437\u0430\u0432\u0435\u0440\u0448\u0438\u0442 \u0441\u0435\u0430\u043d\u0441.",
         L"Magpapatuloy ang pangangaso. Matatapos ito sa pag-login.", L"\u041f\u0435\u0440\u0441\u043e\u043d\u0430\u0436 \u043f\u043e\u043b\u044e\u0432\u0430\u0442\u0438\u043c\u0435 \u0434\u0430\u043b\u0456. \u0412\u0445\u0456\u0434 \u0437\u0430\u0432\u0435\u0440\u0448\u0438\u0442\u044c \u0441\u0435\u0430\u043d\u0441.", L"\u89d2\u8272\u5c07\u7e7c\u7e8c\u72e9\u7375\u3002\u91cd\u65b0\u767b\u5165\u5373\u7d50\u675f\u3002"},
        // StartOnlineFirst
        {L"Start MU Helper before activating OFF Helper.", L"Starte zuerst den MU Helper.", L"Inicia MU Helper antes de activar OFF Helper.", L"Mulai MU Helper sebelum mengaktifkan OFF Helper.",
         L"\u5148\u306bMU Helper\u3092\u958b\u59cb\u3057\u3066\u304f\u3060\u3055\u3044\u3002", L"Najpierw uruchom MU Helper.", L"Inicie o MU Helper antes do OFF Helper.", L"\u0421\u043d\u0430\u0447\u0430\u043b\u0430 \u0437\u0430\u043f\u0443\u0441\u0442\u0438\u0442\u0435 MU Helper.",
         L"Simulan muna ang MU Helper.", L"\u0421\u043f\u043e\u0447\u0430\u0442\u043a\u0443 \u0437\u0430\u043f\u0443\u0441\u0442\u0456\u0442\u044c MU Helper.", L"\u8acb\u5148\u555f\u52d5 MU Helper\u3002"},
        // OfflineActivate
        {L"Activate OFF Helper", L"OFF Helper starten", L"Activar OFF Helper", L"Aktifkan OFF Helper",
         L"OFF Helper\u3092\u958b\u59cb", L"W\u0142\u0105cz OFF Helper", L"Ativar OFF Helper", L"\u0417\u0430\u043f\u0443\u0441\u0442\u0438\u0442\u044c OFF Helper",
         L"I-activate ang OFF Helper", L"\u0417\u0430\u043f\u0443\u0441\u0442\u0438\u0442\u0438 OFF Helper", L"\u555f\u52d5 OFF Helper"},
        // Tiles
        {L"tiles", L"Felder", L"casillas", L"petak",
         L"\u30de\u30b9", L"pola", L"quadrados", L"\u043a\u043b\u0435\u0442\u043a\u0438",
         L"tile", L"\u043a\u043b\u0456\u0442\u0438\u043d\u043a\u0438", L"\u683c"},
        // ReturnToSpot
        {L"Returns to its spot", L"Kehrt zum Startpunkt zur\u00fcck", L"Vuelve a su posici\u00f3n", L"Kembali ke posisi awal",
         L"\u958b\u59cb\u4f4d\u7f6e\u306b\u623b\u308b", L"Wraca na miejsce", L"Volta ao ponto inicial", L"\u0412\u043e\u0437\u0432\u0440\u0430\u0449\u0430\u0435\u0442\u0441\u044f \u043d\u0430 \u043c\u0435\u0441\u0442\u043e",
         L"Babalik sa puwesto", L"\u041f\u043e\u0432\u0435\u0440\u0442\u0430\u0454\u0442\u044c\u0441\u044f \u043d\u0430 \u043c\u0456\u0441\u0446\u0435", L"\u8fd4\u56de\u539f\u4f4d"},
        // StayNearby
        {L"Stays in the area", L"Bleibt in der N\u00e4he", L"Permanece en la zona", L"Tetap di area",
         L"\u5468\u8fba\u306b\u3068\u3069\u307e\u308b", L"Pozostaje w okolicy", L"Permanece na \u00e1rea", L"\u041e\u0441\u0442\u0430\u0451\u0442\u0441\u044f \u0440\u044f\u0434\u043e\u043c",
         L"Mananatili sa lugar", L"\u0417\u0430\u043b\u0438\u0448\u0430\u0454\u0442\u044c\u0441\u044f \u043f\u043e\u0440\u0443\u0447", L"\u7559\u5728\u5340\u57df\u5167"},
        // AllowedJewels
        {L"Allowed jewels", L"Erlaubte Juwelen", L"Joyas permitidas", L"Permata diizinkan",
         L"\u8a31\u53ef\u3055\u308c\u305f\u5b9d\u77f3", L"Dozwolone klejnoty", L"Joias permitidas", L"\u0420\u0430\u0437\u0440\u0435\u0448\u0451\u043d\u043d\u044b\u0435 \u043a\u0430\u043c\u043d\u0438",
         L"Pinapayagang jewels", L"\u0414\u043e\u0437\u0432\u043e\u043b\u0435\u043d\u0456 \u043a\u043e\u0448\u0442\u043e\u0432\u043d\u043e\u0441\u0442\u0456", L"\u5141\u8a31\u7684\u5bf6\u77f3"},
        // Equipment
        {L"Equipment", L"Ausr\u00fcstung", L"Equipo", L"Perlengkapan",
         L"\u88c5\u5099", L"Ekwipunek", L"Equipamento", L"\u0421\u043d\u0430\u0440\u044f\u0436\u0435\u043d\u0438\u0435",
         L"Kagamitan", L"\u0421\u043f\u043e\u0440\u044f\u0434\u0436\u0435\u043d\u043d\u044f", L"\u88dd\u5099"},
        // ItemList
        {L"Item list", L"Itemliste", L"Lista personal", L"Daftar item",
         L"\u30a2\u30a4\u30c6\u30e0\u4e00\u89a7", L"Lista przedmiot\u00f3w", L"Lista pessoal", L"\u0421\u043f\u0438\u0441\u043e\u043a \u043f\u0440\u0435\u0434\u043c\u0435\u0442\u043e\u0432",
         L"Listahan ng item", L"\u0421\u043f\u0438\u0441\u043e\u043a \u043f\u0440\u0435\u0434\u043c\u0435\u0442\u0456\u0432", L"\u9053\u5177\u6e05\u55ae"},
        // Allowed
        {L"Allowed", L"Erlaubt", L"Permitidos", L"Diizinkan",
         L"\u8a31\u53ef", L"Dozwolone", L"Permitidos", L"\u0420\u0430\u0437\u0440\u0435\u0448\u0435\u043d\u043e",
         L"Pinapayagan", L"\u0414\u043e\u0437\u0432\u043e\u043b\u0435\u043d\u043e", L"\u5141\u8a31"},
        // Buffs
        {L"Buffs", L"Verst\u00e4rkungen", L"Mejoras", L"Buff",
         L"\u5f37\u5316", L"Wzmocnienia", L"Melhorias", L"\u0423\u0441\u0438\u043b\u0435\u043d\u0438\u044f",
         L"Mga buff", L"\u041f\u043e\u0441\u0438\u043b\u0435\u043d\u043d\u044f", L"\u589e\u76ca"},
        // Potions
        {L"Potions", L"Tr\u00e4nke", L"Pociones", L"Ramuan",
         L"\u30dd\u30fc\u30b7\u30e7\u30f3", L"Mikstury", L"Po\u00e7\u00f5es", L"\u0417\u0435\u043b\u044c\u044f",
         L"Mga potion", L"\u0417\u0456\u043b\u043b\u044f", L"\u85e5\u6c34"},
        // OfflineMembershipDisabled
        {L"OFF Helper is disabled for your membership.", L"OFF Helper ist f\u00fcr deine Mitgliedschaft deaktiviert.", L"OFF Helper est\u00e1 desactivado para tu membres\u00eda.", L"OFF Helper dinonaktifkan untuk keanggotaanmu.",
         L"\u73fe\u5728\u306e\u4f1a\u54e1\u533a\u5206\u3067\u306f OFF Helper \u3092\u5229\u7528\u3067\u304d\u307e\u305b\u3093\u3002", L"OFF Helper jest wy\u0142\u0105czony dla twojego cz\u0142onkostwa.", L"O OFF Helper est\u00e1 desativado para sua assinatura.", L"OFF Helper \u043e\u0442\u043a\u043b\u044e\u0447\u0451\u043d \u0434\u043b\u044f \u0432\u0430\u0448\u0435\u0439 \u043f\u043e\u0434\u043f\u0438\u0441\u043a\u0438.",
         L"Hindi kasama ang OFF Helper sa iyong membership.", L"OFF Helper \u0432\u0438\u043c\u043a\u043d\u0435\u043d\u043e \u0434\u043b\u044f \u0432\u0430\u0448\u043e\u0457 \u043f\u0456\u0434\u043f\u0438\u0441\u043a\u0438.", L"\u60a8\u7684\u6703\u54e1\u7b49\u7d1a\u7121\u6cd5\u4f7f\u7528 OFF Helper\u3002"},
        // OfflineQuotaExhausted
        {L"Quota used up. Available at", L"Zeitlimit erreicht. Verf\u00fcgbar ab", L"Cupo agotado. Disponible a partir de", L"Kuota habis. Tersedia pada",
         L"\u5229\u7528\u6642\u9593\u306e\u4e0a\u9650\u306b\u9054\u3057\u307e\u3057\u305f\u3002\u518d\u958b\u65e5\u6642", L"Limit wyczerpany. Dost\u0119pny od", L"Limite esgotado. Dispon\u00edvel em", L"\u041b\u0438\u043c\u0438\u0442 \u0438\u0441\u0447\u0435\u0440\u043f\u0430\u043d. \u0414\u043e\u0441\u0442\u0443\u043f\u043d\u043e \u0441",
         L"Naubos ang oras. Magagamit sa", L"\u041b\u0456\u043c\u0456\u0442 \u0432\u0438\u0447\u0435\u0440\u043f\u0430\u043d\u043e. \u0414\u043e\u0441\u0442\u0443\u043f\u043d\u043e \u0437", L"\u914d\u984d\u5df2\u7528\u76e1\u3002\u6062\u5fa9\u6642\u9593"},
    };

    inline const wchar_t* Get(Label label)
    {
        const auto* locale = I18N::GetCurrentLocale();
        if (locale)
        {
            for (std::size_t i = 0; i < Locales.size(); ++i)
            {
                if (Locales[i] == locale) return Translations[static_cast<std::size_t>(label)][i];
            }
        }
        return Translations[static_cast<std::size_t>(label)][0];
    }
}
