#include "presence_desktop.c"
#include <assert.h>
int main(void) {
    select_language(L"en"); assert(!wcscmp(translate(L"Incarne"), L"Playing as"));
    select_language(L"ja"); assert(!wcscmp(translate(L"Chargement"), L"読み込み中"));
    select_language(L"zh-TW"); assert(!wcscmp(translate(L"Chargement"), L"載入中"));
    select_language(L"fr");
    double v;
    assert(parse_coordinate(L"-1032", &v) && v == -1032);
    assert(!parse_coordinate(L"nan", &v) && !parse_coordinate(L"12bad", &v));
    for (size_t i = 0; i < sizeof landmarks / sizeof landmarks[0]; ++i) {
        const Landmark *p = nearest_landmark(landmarks[i].x, landmarks[i].y, 1);
        assert(p && p->x == landmarks[i].x && p->y == landmarks[i].y);
    }
    for (size_t i = 0; i < sizeof extra_landmarks / sizeof extra_landmarks[0]; ++i) {
        if (i) assert(extra_landmarks[i - 1].x <= extra_landmarks[i].x);
        const Landmark *p = nearest_landmark(extra_landmarks[i].x, extra_landmarks[i].y, 1);
        assert(p && p->x == extra_landmarks[i].x && p->y == extra_landmarks[i].y);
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
    assert(!_wfopen_s(&f, path, L"wb") && f);
    const char *structured = "{\"activity\":{\"mode\":\"boat\",\"character\":{\"name\":\"Lucia\"},"
        "\"vehicle\":{\"model\":\"Dinghy\"},\"mission\":{\"title\":\"Harbor Run\"},"
        "\"clock\":{\"hour\":19,\"minute\":5},\"wanted\":{\"level\":4}}}";
    fwrite(structured, 1, strlen(structured), f); fclose(f);
    load_game_feed(&feed);
    assert(!wcscmp(feed.character, L"Lucia") && !wcscmp(feed.vehicle, L"Dinghy"));
    assert(!wcscmp(feed.mission, L"Harbor Run") && !wcscmp(feed.clock, L"19:05"));
    assert(!wcscmp(feed.wanted, L"4"));
    compose_display(L"", details, 256, state, 256);
    assert(wcsstr(details, L"Harbor Run") && wcsstr(state, L"Lucia") && wcsstr(state, L"★★★★"));
    assert(wcsstr(state, L"19:05") && wcsstr(state, L"Dinghy"));
    set_preferences(PREF_CHARACTER | PREF_STARS, 1, L"Test");
    set_templates(L"{character} · {stars}", L"{vehicle}");
    compose_display(L"Leonida", details, 256, state, 256);
    assert(wcsstr(details, L"Test") && wcsstr(details, L"Lucia") && wcsstr(details, L"★★★★"));
    assert(!wcsstr(details, L"Dinghy") && !wcsstr(state, L"Dinghy"));
    wchar_t preference_path[MAX_PATH];
    assert(GetFullPathNameW(L"presence-test-preferences.ini", MAX_PATH, preference_path, NULL));
    HANDLE pf = CreateFileW(preference_path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    assert(pf != INVALID_HANDLE_VALUE);
    const unsigned short bom = 0xfeff; DWORD written;
    assert(WriteFile(pf, &bom, sizeof bom, &written, NULL)); CloseHandle(pf);
    assert(save_preferences(preference_path)); reset_preferences(); load_preferences(preference_path);
    assert(prefs.flags == (PREF_CHARACTER | PREF_STARS) && prefs.compact && !wcscmp(prefs.prefix, L"Test"));
    assert(!wcscmp(prefs.line2, L"{character} · {stars}"));
    DeleteFileW(preference_path); reset_preferences();
    assert(!_wfopen_s(&f, path, L"wb") && f);
    const char *position = "{\"position\":{\"x\":12000.24,\"y\":12000.5,\"z\":42.76}}";
    fwrite(position, 1, strlen(position), f); fclose(f);
    load_game_feed(&feed);
    assert(feed.positioned && feed.has_z && feed.z == 42.76);
    wchar_t coordinates[100]; display_coordinates(&feed, coordinates, 100);
    assert(wcsstr(coordinates, L"X 12000.2") && wcsstr(coordinates, L"Z 42.8"));
    compose_display(L"Leonida", details, 256, state, 256);
    assert(wcsstr(details, L"X 12000.2") && wcsstr(details, L"Z 42.8"));
    assert(!_wfopen_s(&f, path, L"wb") && f);
    const char *flat = "{\"x\":2,\"y\":3,\"z\":\"invalid\"}";
    fwrite(flat, 1, strlen(flat), f); fclose(f);
    load_game_feed(&feed);
    assert(feed.positioned && !feed.has_z);
    display_coordinates(&feed, coordinates, 100);
    assert(!wcsstr(coordinates, L"Z"));
    assert(feed.health == FEED_READY);
    assert(!_wfopen_s(&f, path, L"wb") && f);
    const char *invalid = "{\"x\":1,\"y\":2} trailing";
    fwrite(invalid, 1, strlen(invalid), f); fclose(f);
    load_game_feed(&feed);
    assert(feed.health == FEED_INVALID && !feed.positioned);
    HANDLE file = CreateFileW(path, FILE_WRITE_ATTRIBUTES, FILE_SHARE_READ | FILE_SHARE_WRITE,
                              NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    assert(file != INVALID_HANDLE_VALUE);
    FILETIME now_time, old_time; ULARGE_INTEGER stamp;
    GetSystemTimeAsFileTime(&now_time);
    stamp.LowPart = now_time.dwLowDateTime; stamp.HighPart = now_time.dwHighDateTime;
    stamp.QuadPart -= 1800000000ULL;
    old_time.dwLowDateTime = stamp.LowPart; old_time.dwHighDateTime = stamp.HighPart;
    assert(SetFileTime(file, NULL, NULL, &old_time)); CloseHandle(file);
    load_game_feed(&feed);
    assert(feed.health == FEED_STALE && !feed.positioned);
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
