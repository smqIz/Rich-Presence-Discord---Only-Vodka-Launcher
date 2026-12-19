#include "presence_desktop.c"
#include <assert.h>
int main(void) {
    double v;
    assert(parse_coordinate(L"-1032", &v) && v == -1032);
    assert(!parse_coordinate(L"nan", &v) && !parse_coordinate(L"12bad", &v));
    for (size_t i = 0; i < sizeof landmarks / sizeof landmarks[0]; ++i) {
        const Landmark *p = nearest_landmark(landmarks[i].x, landmarks[i].y, 1);
        assert(p && p->x == landmarks[i].x && p->y == landmarks[i].y);
    }
    assert(!nearest_landmark(50000, 50000, 60));
    wchar_t path[MAX_PATH];
    assert(GetFullPathNameW(L"presence-test-feed.json", MAX_PATH, path, NULL));
    FILE *f = NULL;
    assert(!_wfopen_s(&f, path, L"wb") && f);
    const char *json = "{\"position\":{\"x\":-1032,\"y\":1225},"
        "\"location\":{\"venue\":\"Harbor Cafe\",\"city\":\"Vice City\"},"
        "\"activity\":\"Driving\",\"character\":\"Jason\",\"vehicle\":\"Car\",\"wanted\":3}";
    fwrite(json, 1, strlen(json), f); fclose(f);
    SetEnvironmentVariableW(L"GTA6_POSITION_FILE", path);
    GameFeed feed; load_game_feed(&feed);
    assert(feed.positioned && feed.x == -1032 && feed.y == 1225);
    assert(!wcscmp(feed.activity, L"Driving") && !wcscmp(feed.character, L"Jason"));
    assert(!wcscmp(feed.vehicle, L"Car") && !wcscmp(feed.wanted, L"3"));
    assert(!wcscmp(feed.venue, L"Harbor Cafe") && !wcscmp(feed.city, L"Vice City"));
    wchar_t details[256], state[256];
    compose_display(L"", details, 256, state, 256);
    assert(wcsstr(details, L"Harbor Cafe") && wcsstr(state, L"Jason") && wcsstr(state, L"★★★"));
    assert(!_wfopen_s(&f, path, L"wb") && f);
    const char *map = "{\"activity\":{\"mode\":\"pause_menu\",\"menu_page\":\"map\"}}";
    fwrite(map, 1, strlen(map), f); fclose(f);
    compose_display(L"", details, 256, state, 256);
    assert(!wcscmp(details, L"Dans les menus") && !wcscmp(state, L"Navigation sur la carte"));
    assert(!_wfopen_s(&f, path, L"wb") && f);
    const char *menu = "{\"activity\":\"main_menu\"}";
    fwrite(menu, 1, strlen(menu), f); fclose(f);
    compose_display(L"", details, 256, state, 256);
    assert(!wcscmp(details, L"Dans le menu principal"));
    MotionTracker tracker = {0};
    GameFeed sample = {0};
    const ULONGLONG second = 10000000ULL, now = 100 * second;
    sample.positioned = 1; sample.updated = now - 2 * second;
    wcscpy_s(sample.source, MAX_PATH, L"test-position.json");
    assert(!update_motion(&tracker, &sample, now));
    sample.updated += second; sample.x = 5;
    assert(update_motion(&tracker, &sample, now) == 1);
    sample.updated += second;
    assert(update_motion(&tracker, &sample, now) == -1);
    assert(!update_motion(&tracker, &sample, now + 16 * second));
    SetEnvironmentVariableW(L"GTA6_POSITION_FILE", NULL);
    DeleteFileW(path);
    puts("PASS: landmarks, coordinates, game feed");
    return 0;
}
