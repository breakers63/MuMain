#pragma once

#include "I18N/All.h"

#include <array>
#include <string>
#include <string_view>

namespace Data::Translation::ParisMarket
{
enum class Label
{
    MarketTitle,
    Explore,
    MyListings,
    Sellers,
    Sell,
    ListItem,
    Balance,
    SearchName,
    ItemName,
    Category,
    Currency,
    Text,
    RemoveFilter,
    More,
    Clear,
    ClearFilters,
    NoFilters,
    Any,
    OrMore,
    ExcellentOptions,
    Rarity,
    AllRarities,
    Sort,
    LowestPrice,
    HighestPrice,
    Newest,
    Searching,
    EmptyListings,
    EmptySellers,
    FiltersUnavailable,
    BuyItem,
    SellItem,
    PurchaseDetails,
    Seller,
    Price,
    ItemOptions,
    NoOptions,
    Ancient,
    Luck,
    Skill,
    Sockets,
    Common,
    Rare,
    Epic,
    Legendary,
    Swords,
    Axes,
    Maces,
    Spears,
    Bows,
    Staves,
    Shields,
    Helms,
    Armor,
    Pants,
    Gloves,
    Boots,
    Wings,
    Accessories,
    Jewels,
    Scrolls,
    Bless,
    Soul,
    Life,
    Creation,
    Chaos,
    TypeCount,
    BalanceUnknown,
    JewelBalanceUnknown,
    InvalidPrice,
    MarketIdle,
    SearchSellers,
    SearchListings,
    NoConnection,
    Connecting,
    SearchTimeout,
    BuySent,
    BuyTimeout,
    SavingPrice,
    MarketAvailable,
    MarketUnavailable,
    NoListings,
    ListingsUpdated,
    NoSellers,
    SellersUpdated,
    BuyRejected,
    MissingCurrency,
    InsufficientBalance,
    PriceSaved,
    PriceRejected,
    SearchRejected,
    BuyRequestRejected,
    PriceRequestRejected,
    SearchSendFailed,
    BuySendFailed,
    SpecialOptions,
    Tier,
    Requires,
    Count
};

inline constexpr std::array<std::string_view, 11> Locales{
    "en", "es", "pt", "de", "id", "ja", "pl", "ru", "tl", "uk", "zh-TW"
};

using Translations = std::array<const wchar_t*, Locales.size()>;
inline constexpr std::array<Translations, static_cast<std::size_t>(Label::Count)> Text{{
    {L"Marketplace", L"Mercado", L"Mercado", L"Marktplatz", L"Pasar", L"マーケット", L"Rynek", L"Рынок", L"Pamilihan", L"Ринок", L"交易市場"}, // MarketTitle
    {L"Browse", L"Explorar", L"Explorar", L"Stöbern", L"Jelajahi", L"閲覧", L"Przeglądaj", L"Обзор", L"Tingnan", L"Огляд", L"瀏覽"}, // Explore
    {L"My listings", L"Mis publicaciones", L"Meus anúncios", L"Meine Angebote", L"Daftar saya", L"自分の出品", L"Moje oferty", L"Мои объявления", L"Mga alok ko", L"Мої оголошення", L"我的刊登"}, // MyListings
    {L"Sellers", L"Vendedores", L"Vendedores", L"Verkäufer", L"Penjual", L"出品者", L"Sprzedawcy", L"Продавцы", L"Mga nagbebenta", L"Продавці", L"賣家"}, // Sellers
    {L"Sell", L"Vender", L"Vender", L"Verkaufen", L"Jual", L"売却", L"Sprzedaj", L"Продать", L"Magbenta", L"Продати", L"出售"}, // Sell
    {L"List item", L"Publicar artículo", L"Anunciar item", L"Item anbieten", L"Jual item", L"出品する", L"Wystaw przedmiot", L"Выставить предмет", L"Ilista ang item", L"Виставити предмет", L"刊登物品"}, // ListItem
    {L"Your balance", L"Tu saldo", L"Seu saldo", L"Dein Guthaben", L"Saldo Anda", L"所持残高", L"Twoje saldo", L"Ваш баланс", L"Balanse mo", L"Ваш баланс", L"你的餘額"}, // Balance
    {L"Search by name", L"Buscar por nombre", L"Buscar por nome", L"Nach Namen suchen", L"Cari berdasarkan nama", L"名前で検索", L"Szukaj według nazwy", L"Поиск по имени", L"Hanapin ayon sa pangalan", L"Пошук за назвою", L"依名稱搜尋"}, // SearchName
    {L"Item name", L"Nombre del artículo", L"Nome do item", L"Itemname", L"Nama item", L"アイテム名", L"Nazwa przedmiotu", L"Название предмета", L"Pangalan ng item", L"Назва предмета", L"物品名稱"}, // ItemName
    {L"Type", L"Tipo", L"Tipo", L"Typ", L"Jenis", L"種別", L"Typ", L"Тип", L"Uri", L"Тип", L"類型"}, // Category
    {L"Currency", L"Moneda", L"Moeda", L"Währung", L"Mata uang", L"通貨", L"Waluta", L"Валюта", L"Salapi", L"Валюта", L"貨幣"}, // Currency
    {L"Text", L"Texto", L"Texto", L"Text", L"Teks", L"テキスト", L"Tekst", L"Текст", L"Teksto", L"Текст", L"文字"}, // Text
    {L"Remove filter", L"Quitar filtro", L"Remover filtro", L"Filter entfernen", L"Hapus filter", L"絞り込みを解除", L"Usuń filtr", L"Убрать фильтр", L"Alisin ang filter", L"Прибрати фільтр", L"移除篩選"}, // RemoveFilter
    {L"more", L"más", L"mais", L"mehr", L"lagi", L"件追加", L"więcej", L"ещё", L"pa", L"ще", L"更多"}, // More
    {L"Clear", L"Limpiar", L"Limpar", L"Löschen", L"Hapus", L"解除", L"Wyczyść", L"Сброс", L"I-clear", L"Скинути", L"清除"}, // Clear
    {L"Clear filters", L"Limpiar filtros", L"Limpar filtros", L"Filter zurücksetzen", L"Hapus filter", L"条件をリセット", L"Wyczyść filtry", L"Сбросить фильтры", L"I-clear ang mga filter", L"Скинути фільтри", L"清除所有篩選"}, // ClearFilters
    {L"No active filters", L"Sin filtros activos", L"Nenhum filtro ativo", L"Keine aktiven Filter", L"Tidak ada filter aktif", L"絞り込みなし", L"Brak aktywnych filtrów", L"Нет активных фильтров", L"Walang aktibong filter", L"Немає активних фільтрів", L"未套用篩選"}, // NoFilters
    {L"Any", L"Cualquiera", L"Qualquer", L"Beliebig", L"Semua", L"指定なし", L"Dowolny", L"Любой", L"Anuman", L"Будь-який", L"不限"}, // Any
    {L"or more", L"o más", L"ou mais", L"oder mehr", L"atau lebih", L"以上", L"lub więcej", L"или выше", L"o higit pa", L"або вище", L"以上"}, // OrMore
    {L"Exc. opts.", L"Opc. exc.", L"Opç. exc.", L"Exz.-Opt.", L"Opsi eks.", L"優秀OP", L"Opcje exc.", L"Отл. св-ва", L"Exc. ops.", L"Відм. опції", L"卓越選項"}, // ExcellentOptions
    {L"Rarity", L"Rareza", L"Raridade", L"Seltenheit", L"Kelangkaan", L"レア度", L"Rzadkość", L"Редкость", L"Pambihira", L"Рідкість", L"稀有度"}, // Rarity
    {L"All rarities", L"Todas las rarezas", L"Todas as raridades", L"Alle Seltenheiten", L"Semua kelangkaan", L"すべてのレア度", L"Wszystkie rzadkości", L"Любая редкость", L"Lahat ng antas", L"Усі рівні рідкості", L"所有稀有度"}, // AllRarities
    {L"Sort", L"Orden", L"Ordem", L"Sortierung", L"Urutan", L"並び順", L"Sortuj", L"Порядок", L"Ayos", L"Порядок", L"排序"}, // Sort
    {L"Lowest price", L"Menor precio", L"Menor preço", L"Niedrigster Preis", L"Harga terendah", L"価格が安い順", L"Najniższa cena", L"Дешевле", L"Pinakamura", L"Дешевші", L"價格低至高"}, // LowestPrice
    {L"Highest price", L"Mayor precio", L"Maior preço", L"Höchster Preis", L"Harga tertinggi", L"価格が高い順", L"Najwyższa cena", L"Дороже", L"Pinakamahal", L"Дорожчі", L"價格高至低"}, // HighestPrice
    {L"Newest", L"Más nuevo", L"Mais recente", L"Neueste", L"Terbaru", L"新着順", L"Najnowsze", L"Новые", L"Pinakabago", L"Нові", L"最新"}, // Newest
    {L"Searching…", L"Buscando…", L"Buscando…", L"Suche läuft…", L"Mencari…", L"検索中…", L"Wyszukiwanie…", L"Поиск…", L"Naghahanap…", L"Пошук…", L"搜尋中…"}, // Searching
    {L"No listings match these filters.", L"Ninguna publicación coincide con estos filtros.", L"Nenhum anúncio corresponde a estes filtros.", L"Keine Angebote entsprechen diesen Filtern.", L"Tidak ada daftar yang cocok dengan filter ini.", L"条件に一致する出品はありません。", L"Żadne oferty nie pasują do tych filtrów.", L"Нет объявлений с такими параметрами.", L"Walang alok na tumutugma sa mga filter na ito.", L"Немає оголошень за цими фільтрами.", L"沒有符合篩選條件的刊登。"}, // EmptyListings
    {L"No sellers match these filters.", L"Ningún vendedor coincide con estos filtros.", L"Nenhum vendedor corresponde a estes filtros.", L"Keine Verkäufer entsprechen diesen Filtern.", L"Tidak ada penjual yang cocok dengan filter ini.", L"条件に一致する出品者はいません。", L"Żaden sprzedawca nie pasuje do tych filtrów.", L"Нет продавцов с такими параметрами.", L"Walang nagbebentang tumutugma sa mga filter na ito.", L"Немає продавців за цими фільтрами.", L"沒有符合篩選條件的賣家。"}, // EmptySellers
    {L"Advanced filters are unavailable on this server.", L"Los filtros avanzados no están disponibles en este servidor.", L"Os filtros avançados não estão disponíveis neste servidor.", L"Erweiterte Filter sind auf diesem Server nicht verfügbar.", L"Filter lanjutan tidak tersedia di server ini.", L"このサーバーでは詳細な絞り込みは利用できません。", L"Zaawansowane filtry są niedostępne na tym serwerze.", L"На этом сервере недоступны расширенные фильтры.", L"Hindi magagamit ang mga advanced na filter sa server na ito.", L"На цьому сервері недоступні розширені фільтри.", L"此伺服器不支援進階篩選。"}, // FiltersUnavailable
    {L"Buy item", L"Comprar artículo", L"Comprar item", L"Item kaufen", L"Beli item", L"アイテムを購入", L"Kup przedmiot", L"Купить предмет", L"Bumili ng item", L"Купити предмет", L"購買物品"}, // BuyItem
    {L"Sell item", L"Vender artículo", L"Vender item", L"Item verkaufen", L"Jual item", L"アイテムを売却", L"Sprzedaj przedmiot", L"Продать предмет", L"Magbenta ng item", L"Продати предмет", L"出售物品"}, // SellItem
    {L"Purchase details", L"Detalles de compra", L"Detalhes da compra", L"Kaufdetails", L"Rincian pembelian", L"購入の詳細", L"Szczegóły zakupu", L"Детали покупки", L"Detalye ng pagbili", L"Деталі покупки", L"購買明細"}, // PurchaseDetails
    {L"Seller", L"Vendedor", L"Vendedor", L"Verkäufer", L"Penjual", L"出品者", L"Sprzedawca", L"Продавец", L"Nagbebenta", L"Продавець", L"賣家"}, // Seller
    {L"Price", L"Precio", L"Preço", L"Preis", L"Harga", L"価格", L"Cena", L"Цена", L"Presyo", L"Ціна", L"價格"}, // Price
    {L"Item options", L"Opciones del artículo", L"Opções do item", L"Itemoptionen", L"Opsi item", L"アイテムオプション", L"Opcje przedmiotu", L"Свойства предмета", L"Mga opsyon ng item", L"Властивості предмета", L"物品選項"}, // ItemOptions
    {L"No additional options", L"Sin opciones adicionales", L"Sem opções adicionais", L"Keine Zusatzoptionen", L"Tidak ada opsi tambahan", L"追加オプションなし", L"Brak dodatkowych opcji", L"Нет дополнительных свойств", L"Walang dagdag na opsyon", L"Немає додаткових властивостей", L"無額外選項"}, // NoOptions
    {L"Ancient", L"Ancestral", L"Ancestral", L"Antik", L"Kuno", L"古代", L"Starożytny", L"Древний", L"Sinauna", L"Стародавній", L"遠古"}, // Ancient
    {L"Luck", L"Suerte", L"Sorte", L"Glück", L"Keberuntungan", L"幸運", L"Szczęście", L"Удача", L"Suwerte", L"Удача", L"幸運"}, // Luck
    {L"Skill", L"Habilidad", L"Habilidade", L"Fertigkeit", L"Keahlian", L"スキル", L"Umiejętność", L"Навык", L"Kasanayan", L"Навичка", L"技能"}, // Skill
    {L"Sockets", L"Engarces", L"Encaixes", L"Sockel", L"Soket", L"ソケット", L"Gniazda", L"Гнёзда", L"Mga socket", L"Гнізда", L"鑲孔"}, // Sockets
    {L"Common", L"Común", L"Comum", L"Gewöhnlich", L"Umum", L"一般", L"Zwykły", L"Обычный", L"Karaniwan", L"Звичайний", L"普通"}, // Common
    {L"Rare", L"Raro", L"Raro", L"Selten", L"Langka", L"レア", L"Rzadki", L"Редкий", L"Bihira", L"Рідкісний", L"稀有"}, // Rare
    {L"Epic", L"Épico", L"Épico", L"Episch", L"Epik", L"エピック", L"Epicki", L"Эпический", L"Epiko", L"Епічний", L"史詩"}, // Epic
    {L"Legendary", L"Legendario", L"Lendário", L"Legendär", L"Legendaris", L"伝説", L"Legendarny", L"Легендарный", L"Maalamat", L"Легендарний", L"傳說"}, // Legendary
    {L"Swords", L"Espadas", L"Espadas", L"Schwerter", L"Pedang", L"剣", L"Miecze", L"Мечи", L"Mga espada", L"Мечі", L"劍"}, // Swords
    {L"Axes", L"Hachas", L"Machados", L"Äxte", L"Kapak", L"斧", L"Topory", L"Топоры", L"Mga palakol", L"Сокири", L"斧"}, // Axes
    {L"Maces", L"Mazas", L"Maças", L"Streitkolben", L"Gada", L"メイス", L"Buławy", L"Булавы", L"Mga pamalo", L"Булави", L"錘"}, // Maces
    {L"Spears", L"Lanzas", L"Lanças", L"Speere", L"Tombak", L"槍", L"Włócznie", L"Копья", L"Mga sibat", L"Списи", L"長矛"}, // Spears
    {L"Bows", L"Arcos", L"Arcos", L"Bögen", L"Busur", L"弓", L"Łuki", L"Луки", L"Mga busog", L"Луки", L"弓"}, // Bows
    {L"Staves", L"Bastones", L"Cajados", L"Stäbe", L"Tongkat", L"杖", L"Kostury", L"Посохи", L"Mga baston", L"Посохи", L"法杖"}, // Staves
    {L"Shields", L"Escudos", L"Escudos", L"Schilde", L"Perisai", L"盾", L"Tarcze", L"Щиты", L"Mga kalasag", L"Щити", L"盾牌"}, // Shields
    {L"Helms", L"Cascos", L"Elmos", L"Helme", L"Helm", L"兜", L"Hełmy", L"Шлемы", L"Mga helmet", L"Шоломи", L"頭盔"}, // Helms
    {L"Armor", L"Armaduras", L"Armaduras", L"Rüstungen", L"Zirah", L"鎧", L"Zbroje", L"Доспехи", L"Mga baluti", L"Обладунки", L"盔甲"}, // Armor
    {L"Pants", L"Pantalones", L"Calças", L"Hosen", L"Celana", L"ズボン", L"Spodnie", L"Штаны", L"Mga pantalon", L"Штани", L"護腿"}, // Pants
    {L"Gloves", L"Guantes", L"Luvas", L"Handschuhe", L"Sarung tangan", L"手袋", L"Rękawice", L"Перчатки", L"Mga guwantes", L"Рукавички", L"手套"}, // Gloves
    {L"Boots", L"Botas", L"Botas", L"Stiefel", L"Sepatu bot", L"ブーツ", L"Buty", L"Сапоги", L"Mga bota", L"Чоботи", L"靴子"}, // Boots
    {L"Wings", L"Alas", L"Asas", L"Flügel", L"Sayap", L"翼", L"Skrzydła", L"Крылья", L"Mga pakpak", L"Крила", L"翅膀"}, // Wings
    {L"Accessories", L"Accesorios", L"Acessórios", L"Zubehör", L"Aksesori", L"アクセサリー", L"Akcesoria", L"Аксессуары", L"Mga aksesorya", L"Аксесуари", L"配飾"}, // Accessories
    {L"Jewels", L"Joyas", L"Joias", L"Juwelen", L"Permata", L"宝石", L"Klejnoty", L"Камни", L"Mga hiyas", L"Коштовності", L"寶石"}, // Jewels
    {L"Scrolls", L"Pergaminos", L"Pergaminhos", L"Schriftrollen", L"Gulungan", L"巻物", L"Zwoje", L"Свитки", L"Mga balumbon", L"Сувої", L"卷軸"}, // Scrolls
    {L"Bless", L"Bendición", L"Bênção", L"Segen", L"Berkah", L"祝福", L"Błogosławieństwo", L"Благословение", L"Pagpapala", L"Благословення", L"祝福"}, // Bless
    {L"Soul", L"Alma", L"Alma", L"Seele", L"Jiwa", L"霊魂", L"Dusza", L"Душа", L"Kaluluwa", L"Душа", L"靈魂"}, // Soul
    {L"Life", L"Vida", L"Vida", L"Leben", L"Kehidupan", L"生命", L"Życie", L"Жизнь", L"Buhay", L"Життя", L"生命"}, // Life
    {L"Creation", L"Creación", L"Criação", L"Schöpfung", L"Penciptaan", L"創造", L"Stworzenie", L"Созидание", L"Paglikha", L"Творення", L"創造"}, // Creation
    {L"Chaos", L"Caos", L"Caos", L"Chaos", L"Kekacauan", L"混沌", L"Chaos", L"Хаос", L"Kaguluhan", L"Хаос", L"混沌"}, // Chaos
    {L"types", L"tipos", L"tipos", L"Typen", L"jenis", L"種類", L"typów", L"типов", L"uri", L"типів", L"種類"}, // TypeCount
    {L"Balance not loaded", L"Saldo sin consultar", L"Saldo não consultado", L"Guthaben unbekannt", L"Saldo belum dimuat", L"残高を未取得", L"Saldo niepobrane", L"Баланс не загружен", L"Hindi pa nakuha ang balanse", L"Баланс не завантажено", L"尚未取得餘額"}, // BalanceUnknown
    {L"Jewel Bank balance not loaded", L"Saldo de Jewel Bank sin consultar", L"Saldo do Jewel Bank não consultado", L"Jewel-Bank-Guthaben unbekannt", L"Saldo Jewel Bank belum dimuat", L"宝石銀行の残高を未取得", L"Saldo banku klejnotów niepobrane", L"Баланс банка камней не загружен", L"Hindi pa nakuha ang balanse sa Jewel Bank", L"Баланс банку коштовностей не завантажено", L"尚未取得寶石銀行餘額"}, // JewelBalanceUnknown
    {L"Enter a valid amount in one currency.", L"Indica una cantidad válida en una sola moneda.", L"Informe um valor válido em uma única moeda.", L"Gib einen gültigen Betrag in einer Währung ein.", L"Masukkan jumlah yang valid dalam satu mata uang.", L"いずれか一つの通貨で有効な金額を入力してください。", L"Wprowadź poprawną kwotę w jednej walucie.", L"Укажите верную сумму в одной валюте.", L"Maglagay ng wastong halaga sa iisang salapi.", L"Вкажіть дійсну суму в одній валюті.", L"請輸入單一貨幣的有效金額。"}, // InvalidPrice
    {L"Marketplace not loaded", L"Mercado sin consultar", L"Mercado não consultado", L"Marktplatz nicht geladen", L"Pasar belum dimuat", L"マーケット未読込", L"Rynek niezaładowany", L"Рынок не загружен", L"Hindi pa nabubuksan ang pamilihan", L"Ринок не завантажено", L"尚未讀取交易市場"}, // MarketIdle
    {L"Searching for sellers…", L"Buscando vendedores…", L"Buscando vendedores…", L"Verkäufer werden gesucht…", L"Mencari penjual…", L"出品者を検索中…", L"Wyszukiwanie sprzedawców…", L"Поиск продавцов…", L"Naghahanap ng mga nagbebenta…", L"Пошук продавців…", L"正在搜尋賣家…"}, // SearchSellers
    {L"Searching for listings…", L"Buscando publicaciones…", L"Buscando anúncios…", L"Angebote werden gesucht…", L"Mencari daftar item…", L"出品を検索中…", L"Wyszukiwanie ofert…", L"Поиск объявлений…", L"Naghahanap ng mga alok…", L"Пошук оголошень…", L"正在搜尋刊登…"}, // SearchListings
    {L"Not connected to the server", L"Sin conexión con el servidor", L"Sem conexão com o servidor", L"Keine Serververbindung", L"Tidak terhubung ke server", L"サーバーに接続されていません", L"Brak połączenia z serwerem", L"Нет соединения с сервером", L"Walang koneksyon sa server", L"Немає з’єднання із сервером", L"未連線至伺服器"}, // NoConnection
    {L"Connecting to Marketplace…", L"Conectando con el mercado…", L"Conectando ao mercado…", L"Verbindung zum Marktplatz…", L"Menyambung ke pasar…", L"マーケットに接続中…", L"Łączenie z rynkiem…", L"Подключение к рынку…", L"Kumokonekta sa pamilihan…", L"Підключення до ринку…", L"正在連接交易市場…"}, // Connecting
    {L"The search timed out", L"No se recibió respuesta de la búsqueda", L"A busca não recebeu resposta", L"Zeitüberschreitung bei der Suche", L"Waktu pencarian habis", L"検索がタイムアウトしました", L"Przekroczono czas wyszukiwania", L"Время ожидания поиска истекло", L"Nag-timeout ang paghahanap", L"Час очікування пошуку вичерпано", L"搜尋逾時"}, // SearchTimeout
    {L"Purchase sent. Awaiting server confirmation", L"Compra enviada. Esperando confirmación del servidor", L"Compra enviada. Aguardando confirmação do servidor", L"Kauf gesendet. Serverbestätigung ausstehend", L"Pembelian dikirim. Menunggu konfirmasi server", L"購入を送信しました。サーバーの確認を待っています", L"Zakup wysłany. Oczekiwanie na potwierdzenie serwera", L"Покупка отправлена. Ожидается подтверждение сервера", L"Naipadala ang pagbili. Hinihintay ang kumpirmasyon ng server", L"Покупку надіслано. Очікується підтвердження сервера", L"已送出購買，正在等待伺服器確認"}, // BuySent
    {L"Purchase confirmation did not arrive", L"No se recibió confirmación de compra", L"A confirmação da compra não chegou", L"Keine Kaufbestätigung erhalten", L"Konfirmasi pembelian belum diterima", L"購入確認を受信できませんでした", L"Brak potwierdzenia zakupu", L"Подтверждение покупки не получено", L"Walang natanggap na kumpirmasyon ng pagbili", L"Підтвердження покупки не отримано", L"未收到購買確認"}, // BuyTimeout
    {L"Saving price and currency…", L"Guardando precio y moneda…", L"Salvando preço e moeda…", L"Preis und Währung werden gespeichert…", L"Menyimpan harga dan mata uang…", L"価格と通貨を保存中…", L"Zapisywanie ceny i waluty…", L"Сохранение цены и валюты…", L"Sine-save ang presyo at salapi…", L"Збереження ціни й валюти…", L"正在儲存價格及貨幣…"}, // SavingPrice
    {L"Marketplace available", L"Mercado disponible", L"Mercado disponível", L"Marktplatz verfügbar", L"Pasar tersedia", L"マーケットを利用できます", L"Rynek dostępny", L"Рынок доступен", L"Magagamit ang pamilihan", L"Ринок доступний", L"交易市場可用"}, // MarketAvailable
    {L"Marketplace is disabled on this server", L"El servidor no habilitó el mercado", L"O mercado está desativado neste servidor", L"Der Marktplatz ist auf diesem Server deaktiviert", L"Pasar dinonaktifkan di server ini", L"このサーバーではマーケットが無効です", L"Rynek jest wyłączony na tym serwerze", L"На этом сервере рынок отключён", L"Naka-disable ang pamilihan sa server na ito", L"На цьому сервері ринок вимкнено", L"此伺服器未啟用交易市場"}, // MarketUnavailable
    {L"No listings", L"No hay publicaciones", L"Nenhum anúncio", L"Keine Angebote", L"Tidak ada daftar item", L"出品なし", L"Brak ofert", L"Нет объявлений", L"Walang mga alok", L"Немає оголошень", L"沒有刊登"}, // NoListings
    {L"Listings updated", L"Publicaciones actualizadas", L"Anúncios atualizados", L"Angebote aktualisiert", L"Daftar item diperbarui", L"出品を更新しました", L"Oferty zaktualizowane", L"Объявления обновлены", L"Na-update ang mga alok", L"Оголошення оновлено", L"已更新刊登"}, // ListingsUpdated
    {L"No sellers found", L"No hay vendedores para esta búsqueda", L"Nenhum vendedor encontrado", L"Keine Verkäufer gefunden", L"Tidak ada penjual ditemukan", L"出品者が見つかりませんでした", L"Nie znaleziono sprzedawców", L"Продавцы не найдены", L"Walang nahanap na nagbebenta", L"Продавців не знайдено", L"找不到賣家"}, // NoSellers
    {L"Sellers updated", L"Vendedores actualizados", L"Vendedores atualizados", L"Verkäufer aktualisiert", L"Penjual diperbarui", L"出品者を更新しました", L"Sprzedawcy zaktualizowani", L"Продавцы обновлены", L"Na-update ang mga nagbebenta", L"Продавців оновлено", L"已更新賣家"}, // SellersUpdated
    {L"Purchase rejected or the listing changed", L"Compra rechazada o publicación actualizada", L"Compra rejeitada ou anúncio alterado", L"Kauf abgelehnt oder Angebot geändert", L"Pembelian ditolak atau daftar berubah", L"購入が拒否されたか、出品内容が変更されました", L"Zakup odrzucony lub oferta uległa zmianie", L"Покупка отклонена или объявление изменилось", L"Tinanggihan ang pagbili o nagbago ang alok", L"Покупку відхилено або оголошення змінено", L"購買遭拒或刊登已變更"}, // BuyRejected
    {L"Missing:", L"Te faltan", L"Faltam", L"Es fehlen", L"Kekurangan:", L"不足額:", L"Brakuje", L"Не хватает", L"Kulang ng", L"Бракує", L"尚欠"}, // MissingCurrency
    {L"Insufficient balance for this purchase", L"Saldo insuficiente para completar la compra", L"Saldo insuficiente para esta compra", L"Guthaben reicht für den Kauf nicht aus", L"Saldo tidak cukup untuk pembelian ini", L"購入に必要な残高が不足しています", L"Za mało środków na ten zakup", L"Недостаточно средств для покупки", L"Kulang ang balanse para sa pagbiling ito", L"Недостатньо коштів для покупки", L"餘額不足，無法購買"}, // InsufficientBalance
    {L"Price and currency saved", L"Precio y moneda guardados", L"Preço e moeda salvos", L"Preis und Währung gespeichert", L"Harga dan mata uang tersimpan", L"価格と通貨を保存しました", L"Zapisano cenę i walutę", L"Цена и валюта сохранены", L"Na-save ang presyo at salapi", L"Ціну й валюту збережено", L"已儲存價格及貨幣"}, // PriceSaved
    {L"The server rejected the price", L"El servidor rechazó el precio", L"O servidor rejeitou o preço", L"Der Server hat den Preis abgelehnt", L"Server menolak harga", L"サーバーが価格を拒否しました", L"Serwer odrzucił cenę", L"Сервер отклонил цену", L"Tinanggihan ng server ang presyo", L"Сервер відхилив ціну", L"伺服器拒絕此價格"}, // PriceRejected
    {L"The server rejected the search", L"El servidor rechazó la búsqueda", L"O servidor rejeitou a busca", L"Der Server hat die Suche abgelehnt", L"Server menolak pencarian", L"サーバーが検索を拒否しました", L"Serwer odrzucił wyszukiwanie", L"Сервер отклонил поиск", L"Tinanggihan ng server ang paghahanap", L"Сервер відхилив пошук", L"伺服器拒絕搜尋請求"}, // SearchRejected
    {L"The server rejected the purchase request", L"El servidor rechazó la solicitud de compra", L"O servidor rejeitou o pedido de compra", L"Der Server hat die Kaufanfrage abgelehnt", L"Server menolak permintaan pembelian", L"サーバーが購入リクエストを拒否しました", L"Serwer odrzucił żądanie zakupu", L"Сервер отклонил запрос на покупку", L"Tinanggihan ng server ang kahilingan sa pagbili", L"Сервер відхилив запит на покупку", L"伺服器拒絕購買請求"}, // BuyRequestRejected
    {L"The server rejected the price request", L"El servidor rechazó la solicitud de precio", L"O servidor rejeitou a solicitação de preço", L"Der Server hat die Preisanfrage abgelehnt", L"Server menolak permintaan harga", L"サーバーが価格リクエストを拒否しました", L"Serwer odrzucił żądanie zmiany ceny", L"Сервер отклонил запрос цены", L"Tinanggihan ng server ang kahilingan sa presyo", L"Сервер відхилив запит ціни", L"伺服器拒絕價格請求"}, // PriceRequestRejected
    {L"Could not send the search", L"No se pudo enviar la búsqueda", L"Não foi possível enviar a busca", L"Die Suche konnte nicht gesendet werden", L"Pencarian tidak dapat dikirim", L"検索を送信できませんでした", L"Nie udało się wysłać wyszukiwania", L"Не удалось отправить поиск", L"Hindi naipadala ang paghahanap", L"Не вдалося надіслати пошук", L"無法送出搜尋"}, // SearchSendFailed
    {L"Could not send the purchase", L"No se pudo enviar la compra", L"Não foi possível enviar a compra", L"Der Kauf konnte nicht gesendet werden", L"Pembelian tidak dapat dikirim", L"購入を送信できませんでした", L"Nie udało się wysłać zakupu", L"Не удалось отправить запрос на покупку", L"Hindi naipadala ang pagbili", L"Не вдалося надіслати покупку", L"無法送出購買"}, // BuySendFailed
    {L"SPECIAL OPTIONS", L"OPCIONES ESPECIALES", L"OPÇÕES ESPECIAIS", L"SPEZIALOPTIONEN", L"OPSI KHUSUS", L"特殊オプション", L"OPCJE SPECJALNE", L"ОСОБЫЕ СВОЙСТВА", L"MGA ESPESYAL NA OPSYON", L"ОСОБЛИВІ ВЛАСТИВОСТІ", L"特殊選項"}, // SpecialOptions
    {L"Tier", L"Rango", L"Grau", L"Rang", L"Tingkat", L"段階", L"Ranga", L"Ранг", L"Antas", L"Ранг", L"階級"}, // Tier
    {L"requires", L"requiere", L"requer", L"erfordert", L"memerlukan", L"必要条件", L"wymaga", L"требует", L"kailangan", L"потребує", L"需求"}, // Requires
}};

inline std::size_t LocaleIndex()
{
    const char* code = I18N::GetCurrentLocale();
    if (code)
        for (std::size_t i = 0; i < Locales.size(); ++i)
            if (Locales[i] == code)
                return i;
    return 0;
}

inline const wchar_t* Get(Label label)
{
    return Text[static_cast<std::size_t>(label)][LocaleIndex()];
}

inline int LegacyLocaleIndex()
{
    const auto locale = Locales[LocaleIndex()];
    return locale == "es" ? 2 : locale == "pt" ? 1 : 0;
}

inline const wchar_t* RarityName(std::size_t grade, const std::wstring& configured)
{
    constexpr Label labels[]{Label::Common, Label::Rare, Label::Epic, Label::Legendary};
    constexpr std::wstring_view standardNames[][3]{
        {L"COMMON", L"COMÚN", L"COMUM"},
        {L"RARE", L"RARO", L"RARO"},
        {L"EPIC", L"ÉPICO", L"ÉPICO"},
        {L"LEGENDARY", L"LEGENDARIO", L"LENDÁRIO"},
    };
    if (grade >= std::size(labels))
        return configured.c_str();
    if (configured.empty())
        return Get(labels[grade]);
    for (const auto name : standardNames[grade])
        if (configured == name)
            return Get(labels[grade]);
    return configured.c_str();
}

inline const wchar_t* CurrencyName(int currency, bool compact = false)
{
    switch (currency)
    {
    case 0: return I18N::Game::Zen;
    case 1: return L"Paris Coins";
    case 2: return compact ? Get(Label::Bless) : I18N::Game::JewelOfBless;
    case 3: return compact ? Get(Label::Soul) : I18N::Game::JewelOfSoul;
    case 4: return compact ? Get(Label::Life) : I18N::Game::JewelOfLife;
    case 5: return compact ? Get(Label::Creation) : I18N::Game::JewelOfCreation;
    case 9: return compact ? Get(Label::Chaos) : I18N::Game::JewelOfChaos;
    default: return Get(Label::Currency);
    }
}

inline std::wstring CountCaption(int count, bool sellers)
{
    struct CountForms { const wchar_t* one; const wchar_t* few; const wchar_t* other; };
    constexpr std::array<CountForms, Locales.size()> items{{
        {L" item", L" items", L" items"}, {L" artículo", L" artículos", L" artículos"},
        {L" item", L" itens", L" itens"}, {L" Artikel", L" Artikel", L" Artikel"},
        {L" item", L" item", L" item"}, {L"件のアイテム", L"件のアイテム", L"件のアイテム"},
        {L" przedmiot", L" przedmioty", L" przedmiotów"}, {L" предмет", L" предмета", L" предметов"},
        {L" item", L" na item", L" na item"}, {L" предмет", L" предмети", L" предметів"},
        {L" 件物品", L" 件物品", L" 件物品"},
    }};
    constexpr std::array<CountForms, Locales.size()> vendors{{
        {L" seller", L" sellers", L" sellers"}, {L" vendedor", L" vendedores", L" vendedores"},
        {L" vendedor", L" vendedores", L" vendedores"}, {L" Verkäufer", L" Verkäufer", L" Verkäufer"},
        {L" penjual", L" penjual", L" penjual"}, {L"人の出品者", L"人の出品者", L"人の出品者"},
        {L" sprzedawca", L" sprzedawcy", L" sprzedawców"}, {L" продавец", L" продавца", L" продавцов"},
        {L" nagbebenta", L" na nagbebenta", L" na nagbebenta"}, {L" продавець", L" продавці", L" продавців"},
        {L" 位賣家", L" 位賣家", L" 位賣家"},
    }};
    const auto index = LocaleIndex();
    const auto& locale = Locales[index];
    const auto& forms = (sellers ? vendors : items)[index];
    const bool easternSlavic = locale == "ru" || locale == "uk";
    const int tens = count % 100;
    const int last = count % 10;
    if (count == 1 || (easternSlavic && last == 1 && tens != 11))
        return forms.one;
    if ((easternSlavic || locale == "pl") && last >= 2 && last <= 4 && (tens < 12 || tens > 14))
        return forms.few;
    return forms.other;
}
} // namespace Data::Translation::ParisMarket
