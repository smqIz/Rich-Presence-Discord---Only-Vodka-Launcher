#pragma once

/* A confirmed gameplay activity is distinct from the movement mode. The game
   provider must supply an exact supported identifier and a true active flag. */
static const wchar_t *special_activity_ids[] = {
    L"workout", L"car_race", L"drone_race", L"fishing", L"golf",
    L"billiards", L"shooting_range", L"basketball", L"combat"
};
static const wchar_t *special_activity_icons[] = {
    L"🏋️", L"🏎️", L"🚁", L"🎣", L"⛳", L"🎱", L"🔫", L"🏀", L"🥊"
};
static const wchar_t *special_activity_names[25][9] = {
    {L"Fait de la musculation",L"Course automobile",L"Course de drones",L"Pêche",L"Golf",L"Billard",L"Stand de tir",L"Basket-ball",L"Combat"},
    {L"Weight training",L"Car race",L"Drone race",L"Fishing",L"Golf",L"Billiards",L"Shooting range",L"Basketball",L"Combat"},
    {L"Krafttraining",L"Autorennen",L"Drohnenrennen",L"Angeln",L"Golf",L"Billard",L"Schießstand",L"Basketball",L"Kampf"},
    {L"Entrenamiento de fuerza",L"Carrera de coches",L"Carrera de drones",L"Pesca",L"Golf",L"Billar",L"Campo de tiro",L"Baloncesto",L"Combate"},
    {L"Allenamento di forza",L"Gara automobilistica",L"Gara di droni",L"Pesca",L"Golf",L"Biliardo",L"Poligono di tiro",L"Pallacanestro",L"Combattimento"},
    {L"Musculação",L"Corrida de carros",L"Corrida de drones",L"Pesca",L"Golfe",L"Bilhar",L"Campo de tiro",L"Basquete",L"Combate"},
    {L"Trening siłowy",L"Wyścig samochodowy",L"Wyścig dronów",L"Wędkarstwo",L"Golf",L"Bilard",L"Strzelnica",L"Koszykówka",L"Walka"},
    {L"Силовая тренировка",L"Автогонки",L"Гонки дронов",L"Рыбалка",L"Гольф",L"Бильярд",L"Тир",L"Баскетбол",L"Бой"},
    {L"Силове тренування",L"Автоперегони",L"Перегони дронів",L"Риболовля",L"Гольф",L"Більярд",L"Тир",L"Баскетбол",L"Бій"},
    {L"筋力トレーニング",L"カーレース",L"ドローンレース",L"釣り",L"ゴルフ",L"ビリヤード",L"射撃場",L"バスケットボール",L"格闘"},
    {L"근력 운동",L"자동차 경주",L"드론 경주",L"낚시",L"골프",L"당구",L"사격장",L"농구",L"전투"},
    {L"力量训练",L"汽车竞赛",L"无人机竞赛",L"钓鱼",L"高尔夫",L"台球",L"射击场",L"篮球",L"战斗"},
    {L"重量訓練",L"汽車競賽",L"無人機競賽",L"釣魚",L"高爾夫",L"撞球",L"射擊場",L"籃球",L"戰鬥"},
    {L"Kuvvet antrenmanı",L"Araba yarışı",L"Drone yarışı",L"Balık tutma",L"Golf",L"Bilardo",L"Atış poligonu",L"Basketbol",L"Dövüş"},
    {L"Krachttraining",L"Autorace",L"Dronerace",L"Vissen",L"Golf",L"Biljart",L"Schietbaan",L"Basketbal",L"Gevecht"},
    {L"Styrketräning",L"Biltävling",L"Drönartävling",L"Fiske",L"Golf",L"Biljard",L"Skjutbana",L"Basket",L"Kamp"},
    {L"Styrketræning",L"Bilræs",L"Droneræs",L"Fiskeri",L"Golf",L"Billard",L"Skydebane",L"Basketball",L"Kamp"},
    {L"Voimaharjoittelu",L"Autokilpailu",L"Dronikilpailu",L"Kalastus",L"Golf",L"Biljardi",L"Ampumarata",L"Koripallo",L"Taistelu"},
    {L"Silový trénink",L"Automobilový závod",L"Závod dronů",L"Rybaření",L"Golf",L"Kulečník",L"Střelnice",L"Basketbal",L"Boj"},
    {L"Erőnléti edzés",L"Autóverseny",L"Drónverseny",L"Horgászat",L"Golf",L"Biliárd",L"Lőtér",L"Kosárlabda",L"Harc"},
    {L"Antrenament de forță",L"Cursă auto",L"Cursă de drone",L"Pescuit",L"Golf",L"Biliard",L"Poligon de tragere",L"Baschet",L"Luptă"},
    {L"Tập sức mạnh",L"Đua xe",L"Đua drone",L"Câu cá",L"Golf",L"Bi-a",L"Trường bắn",L"Bóng rổ",L"Chiến đấu"},
    {L"تمارين القوة",L"سباق سيارات",L"سباق طائرات مسيرة",L"صيد السمك",L"غولف",L"بلياردو",L"ميدان الرماية",L"كرة السلة",L"قتال"},
    {L"शक्ति प्रशिक्षण",L"कार रेस",L"ड्रोन रेस",L"मछली पकड़ना",L"गोल्फ",L"बिलियर्ड्स",L"निशानेबाजी रेंज",L"बास्केटबॉल",L"मुकाबला"},
    {L"Entrenamiento de fuerza",L"Carrera de autos",L"Carrera de drones",L"Pesca",L"Golf",L"Billar",L"Campo de tiro",L"Básquetbol",L"Combate"}
};

static int special_activity_index(const wchar_t *id) {
    for (size_t i = 0; i < sizeof special_activity_ids / sizeof special_activity_ids[0]; ++i)
        if (!wcscmp(id, special_activity_ids[i])) return (int)i;
    return -1;
}
static const wchar_t *special_activity_label(int index, int language) {
    if (index < 0 || index >= (int)(sizeof special_activity_ids / sizeof special_activity_ids[0])) return L"";
    if (language < 0 || language >= 25) language = 1;
    static wchar_t label[100];
    swprintf_s(label, 100, L"%ls %ls", special_activity_icons[index], special_activity_names[language][index]);
    return label;
}
