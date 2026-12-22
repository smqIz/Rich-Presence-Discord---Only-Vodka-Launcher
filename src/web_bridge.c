/* Native engine bridge for the HTML interface. */
#define wWinMain legacy_wWinMain
#include "presence_desktop.c"

static HWND engine;
int bridge_initialize(void) {
    if (!initialize_paths()) return 0;
    HINSTANCE instance = GetModuleHandleW(NULL);
    WNDCLASSW cls = {0};
    cls.lpfnWndProc = window_proc; cls.hInstance = instance;
    cls.lpszClassName = L"DiscordPresenceEngine";
    if (!RegisterClassW(&cls)) return 0;
    engine = CreateWindowW(cls.lpszClassName, L"Discord Presence Engine", WS_POPUP,
                           0, 0, 0, 0, NULL, NULL, instance, NULL);
    if (!engine) return 0;
    /* The native engine still reads its settings from Win32 controls.
       The web interface has no visible controls, so create hidden ones. */
    id_box = CreateWindowW(L"EDIT", PRESENCE_DEFAULT_ID, WS_CHILD | ES_AUTOHSCROLL,
                           0, 0, 0, 0, engine, NULL, instance, NULL);
    title_box = CreateWindowW(L"EDIT", L"Grand Theft Auto VI", WS_CHILD | ES_AUTOHSCROLL,
                              0, 0, 0, 0, engine, NULL, instance, NULL);
    location_box = CreateWindowW(L"EDIT", L"", WS_CHILD | ES_AUTOHSCROLL,
                                 0, 0, 0, 0, engine, NULL, instance, NULL);
    status = CreateWindowW(L"STATIC", L"Initialisation", WS_CHILD,
                           0, 0, 0, 0, engine, NULL, instance, NULL);
    if (!id_box || !title_box || !location_box || !status) {
        DestroyWindow(engine); engine = NULL; return 0;
    }
    KillTimer(engine, 1);
    return 1;
}
int bridge_self_test(void) {
    wchar_t id[64] = L"";
    if (!bridge_initialize()) return 0;
    GetWindowTextW(id_box, id, 64);
    int ok = valid_id(id) && !wcscmp(id, PRESENCE_DEFAULT_ID) && status != NULL;
    DestroyWindow(engine); engine = NULL;
    return ok;
}
const wchar_t *bridge_startup_text(void) { return translate(L"Chargement"); }
void bridge_preferences(unsigned *flags, int *compact, wchar_t *prefix, wchar_t *line2, wchar_t *line3) {
    *flags = prefs.flags; *compact = prefs.compact; wcscpy_s(prefix, 49, prefs.prefix);
    wcscpy_s(line2, 121, prefs.line2); wcscpy_s(line3, 121, prefs.line3);
}
int bridge_valid_preference_flags(unsigned long flags) { return valid_preference_flags(flags); }
int bridge_update_preferences(unsigned flags, int compact, const wchar_t *prefix, const wchar_t *line2, const wchar_t *line3) {
    if (!bridge_valid_preference_flags(flags)) return 0;
    PresencePreferences previous = prefs;
    set_preferences(flags, compact, prefix);
    set_templates(line2, line3);
    if (!persist_preferences()) { prefs = previous; return 0; }
    sent = 0; if (engine) tick();
    return 1;
}
void bridge_tick(void) { if (engine) tick(); }
int bridge_game_active(void) { return game_found; }
void bridge_refresh(void) {
    if (_wcsicmp(selected_language, L"auto")) select_language(selected_language);
    sent = 0;
    if (engine) tick();
}
const wchar_t *bridge_language(void) { return selected_language; }
const wchar_t *bridge_effective_language(void) { return language_codes[language_index]; }
const wchar_t *bridge_language_source(void) { return language_source; }
int bridge_set_language(const wchar_t *code) {
    int valid = !_wcsicmp(code, L"auto");
    for (size_t i=0; i<sizeof language_codes / sizeof language_codes[0]; ++i)
        if (!_wcsicmp(code, language_codes[i])) valid = 1;
    if (!valid || wcslen(code) >= 32) return 0;
    if (!_wcsicmp(code, selected_language)) return 1;
    wchar_t path[MAX_PATH];
    wcscpy_s(path, MAX_PATH, config);
    wchar_t *slash = wcsrchr(path, 92);
    if (!slash) return 0;
    wcscpy_s(slash+1, MAX_PATH-(slash+1-path), L"language.txt");
    FILE *f = NULL; char utf8[64] = {};
    if (!WideCharToMultiByte(CP_UTF8, 0, code, -1, utf8, sizeof utf8, NULL, NULL)) return 0;
    if (_wfopen_s(&f, path, L"wb") || !f) return 0;
    int ok = fputs(utf8, f) >= 0;
    if (fclose(f)) ok = 0;
    if (!ok) return 0;
    wcscpy_s(selected_language, 32, code);
    select_language(code);
    if (!_wcsicmp(code, L"auto")) {
        GameFeed feed; load_game_feed(&feed);
        update_presence_language(&feed, game_found);
    }
    language_dirty = 1;
    /* The host timer sends the latest selection. Do not block the UI
       message handler on the Discord pipe while the user is switching. */
    return 1;
}
int bridge_save(const wchar_t *id) {
    if (!engine || !valid_id(id)) return 0;
    SetWindowTextW(id_box, id); save_settings(); return 1;
}
int bridge_check_discord(void) {
    if (!valid_id(PRESENCE_DEFAULT_ID)) return 4;
    if (pipe != INVALID_HANDLE_VALUE) return 0;
    int ok = connect_discord(PRESENCE_DEFAULT_ID);
    int result = ok ? 0 : discord_error;
    disconnect();
    return result;
}
/* publish() invokes bridge_snapshot first on the UI thread. */
static GameFeed ui_feed;
void bridge_snapshot(wchar_t *id, wchar_t *message, wchar_t *details, wchar_t *state) {
    if (!engine) { id[0] = message[0] = details[0] = state[0] = 0; return; }
    load_game_feed(&ui_feed);
    GetWindowTextW(id_box, id, 64);
    GetWindowTextW(status, message, 256);
    if (last_details[0] && !language_dirty) {
        wcscpy_s(details, 256, last_details); wcscpy_s(state, 256, last_state);
    } else {
        wchar_t place[128]; GetWindowTextW(location_box, place, 128);
        compose_snapshot(&ui_feed, place, details, 256, state, 256);
    }
}
const wchar_t *bridge_feed_status(void) {
    const GameFeed feed = ui_feed;
    if (feed.health == FEED_STALE) return L"Source de jeu périmée · aucune mise à jour récente.";
    if (feed.health == FEED_INVALID) return L"Source de jeu illisible ou format invalide.";
    if (feed.health == FEED_MISSING) return L"Source de jeu introuvable.";
    if (!feed.positioned && (feed.activity[0] || feed.menu_page[0])) return L"État de jeu reçu · position indisponible.";
    if (!feed.positioned) return L"Source de position indisponible.";
    static double x, y;
    static int known, nearby;
    if (!known || x != feed.x || y != feed.y) {
        x = feed.x; y = feed.y; known = 1;
        nearby = nearest_landmark(x, y, 60) != NULL;
    }
    if (!nearby) return L"Position reçue · aucun lieu proche répertorié.";
    return L"Position reçue · lieu proche identifié.";
}
void bridge_extras(wchar_t *clock, wchar_t *weather, wchar_t *session, wchar_t *menu) {
    const GameFeed feed = ui_feed;
    if (active_menu_page(&feed)) { clock[0] = weather[0] = session[0] = menu[0] = 0; return; }
    wcsncpy_s(clock, 100, feed.clock, _TRUNCATE);
    wcsncpy_s(weather, 100, feed.weather, _TRUNCATE);
    wcsncpy_s(session, 100, feed.session, _TRUNCATE);
    wcsncpy_s(menu, 100, feed.menu_page, _TRUNCATE);
}
void bridge_coordinates(wchar_t *coordinates) {
    const GameFeed feed = ui_feed;
    if (active_menu_page(&feed)) { coordinates[0] = 0; return; }
    display_coordinates(&feed, coordinates, 100);
}
void bridge_visuals(wchar_t *character, wchar_t *vehicle, wchar_t *wanted,
                    wchar_t *mission, wchar_t *activity, wchar_t *location) {
    const GameFeed feed = ui_feed;
    if (active_menu_page(&feed)) {
        character[0] = vehicle[0] = wanted[0] = mission[0] = activity[0] = location[0] = 0;
        return;
    }
    const wchar_t *keys[] = {L"character", L"vehicle", L"wanted", L"mission", L"mode"};
    const wchar_t *values[] = {feed.character, feed.vehicle_model[0] ? feed.vehicle_model : feed.vehicle, feed.wanted, feed.mission, feed.activity};
    wchar_t *outputs[] = {character, vehicle, wanted, mission, activity};
    for (int i = 0; i < 5; ++i) {
        if (values[i][0]) wcsncpy_s(outputs[i], 100, values[i], _TRUNCATE);
        else field(L"activity", keys[i], outputs[i], 100);
    }
    location[0] = 0;
    const wchar_t *places[] = {feed.interior, feed.venue, feed.street, feed.district, feed.city, feed.region};
    for (int i = 0; i < 6; ++i) {
        int duplicate = 0;
        for (int j = 0; j < i; ++j) if (!_wcsicmp(places[i], places[j])) duplicate = 1;
        if (!duplicate) append_part(location, 256, places[i], L" · ");
    }
    if (!location[0] && feed.positioned) {
        const Landmark *nearby = nearest_landmark(feed.x, feed.y, 60);
        if (nearby) {
            append_part(location, 256, nearby->name, L" ");
            const wchar_t *area = nearby->area[0] ? nearby->area : district_at(feed.x, feed.y);
            if (area) append_part(location, 256, area, L" · ");
        } else if (street_near(feed.x, feed.y, 15)) {
            append_part(location, 256, street_near(feed.x, feed.y, 15), L" ");
            const wchar_t *area = district_at(feed.x, feed.y);
            if (area) append_part(location, 256, area, L" · ");
        } else {
            const wchar_t *district = district_at(feed.x, feed.y);
            nearby = nearest_area_landmark(feed.x, feed.y, 500);
            if (district) {
                append_part(location, 256, translate(L"Secteur de"), L" ");
                append_part(location, 256, district, L" ");
            } else if (nearby && nearby->area[0]) {
                append_part(location, 256, translate(L"Secteur de"), L" ");
                append_part(location, 256, nearby->area, L" ");
            }
        }
    }
}
void bridge_shutdown(void) {
    clear_presence();
    if (engine) { DestroyWindow(engine); engine = NULL; }
}
