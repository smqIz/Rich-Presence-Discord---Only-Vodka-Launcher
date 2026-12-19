/* Menu headings in the same order as language_codes. */
static const wchar_t *menu_title(int map) {
  static const wchar_t *titles[][2] = {
    {L"Menu",L"Menu carte"},
    {L"Menu",L"Map menu"},
    {L"Menü",L"Kartenmenü"},
    {L"Menú",L"Menú del mapa"},
    {L"Menu",L"Menu mappa"},
    {L"Menu",L"Menu do mapa"},
    {L"Menu",L"Menu mapy"},
    {L"Меню",L"Меню карты"},
    {L"Меню",L"Меню карти"},
    {L"メニュー",L"マップメニュー"},
    {L"메뉴",L"지도 메뉴"},
    {L"菜单",L"地图菜单"},
    {L"選單",L"地圖選單"},
    {L"Menü",L"Harita menüsü"},
    {L"Menu",L"Kaartmenu"},
    {L"Meny",L"Kartmeny"},
    {L"Menu",L"Kortmenu"},
    {L"Valikko",L"Karttavalikko"},
    {L"Menu",L"Nabídka mapy"},
    {L"Menü",L"Térképmenü"},
    {L"Meniu",L"Meniul hărții"},
    {L"Menu",L"Menu bản đồ"},
    {L"القائمة",L"قائمة الخريطة"},
    {L"मेनू",L"नक्शा मेनू"},
    {L"Menú",L"Menú del mapa"}
  };
  return titles[language_index][map ? 1 : 0];
}

