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
    KillTimer(engine, 1);
    tick();
    return 1;
}
void bridge_tick(void) { if (engine) tick(); }
void bridge_preview(void) {
    if (!engine) return;
    preview_until = GetTickCount64() + 60000; sent = 0; tick();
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
void bridge_snapshot(wchar_t *id, wchar_t *message, wchar_t *details, wchar_t *state) {
    if (!engine) { id[0] = message[0] = details[0] = state[0] = 0; return; }
    GetWindowTextW(id_box, id, 64);
    GetWindowTextW(status, message, 256);
    if (last_details[0]) {
        wcscpy_s(details, 256, last_details); wcscpy_s(state, 256, last_state);
    } else {
        wchar_t place[128]; GetWindowTextW(location_box, place, 128);
        compose_display(place, details, 256, state, 256);
    }
}
const wchar_t *bridge_feed_status(void) {
    GameFeed feed;
    load_game_feed(&feed);
    if (!feed.positioned) return L"Source de position indisponible.";
    if (!nearest_landmark(feed.x, feed.y, 60)) return L"Position reçue · aucun lieu proche répertorié.";
    return L"Position reçue · lieu proche identifié.";
}
void bridge_visuals(wchar_t *character, wchar_t *vehicle, wchar_t *wanted,
                    wchar_t *mission, wchar_t *activity, wchar_t *location) {
    GameFeed feed; load_game_feed(&feed);
    const wchar_t *keys[] = {L"character", L"vehicle", L"wanted", L"mission", L"mode"};
    const wchar_t *values[] = {feed.character, feed.vehicle, feed.wanted, feed.mission, feed.activity};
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
            append_part(location, 256, L"Près de", L" ");
            append_part(location, 256, nearby->name, L" ");
            append_part(location, 256, nearby->area, L" · ");
        } else {
            nearby = nearest_landmark(feed.x, feed.y, 500);
            if (nearby) {
                append_part(location, 256, L"Secteur de", L" ");
                append_part(location, 256, nearby->area, L" ");
            }
        }
    }
}
void bridge_shutdown(void) {
    if (engine) { DestroyWindow(engine); engine = NULL; }
}
