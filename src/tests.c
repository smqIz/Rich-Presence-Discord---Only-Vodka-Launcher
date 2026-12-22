#include "presence_desktop.c"
#include "game_language.h"
#include "vehicle_classes.h"
#include <assert.h>
#include "rpc_tests.h"
int main(void) {
    {
        wchar_t title[256] = L"Richardson Jewelry and Diamonds Boutique";
        wchar_t extra[256] = L"☀ 10:56";
        split_long_title(title, 256, extra, 256);
        assert(!wcscmp(title, L"Richardson Jewelry and Diamonds"));
        assert(wcsstr(extra, L"Boutique") && wcsstr(extra, L"10:56"));
    }
    assert(!strcmp(presence_vehicle_class_mode(0), "driving"));
    assert(!strcmp(presence_vehicle_class_mode(8), "motorcycle"));
    assert(!strcmp(presence_vehicle_class_mode(13), "bicycle"));
    assert(!strcmp(presence_vehicle_class_mode(14), "boat"));
    assert(!strcmp(presence_vehicle_class_mode(15), "helicopter"));
    assert(!strcmp(presence_vehicle_class_mode(16), "plane"));
    assert(!presence_vehicle_class_mode(-1) && !presence_vehicle_class_mode(99));
    select_language(L"fr");
    assert(!wcscmp(vehicle_type_label(L"driving"), L"🚗 En voiture"));
    assert(!wcscmp(vehicle_type_label(L"motorcycle"), L"🏍️ À moto"));
    assert(!wcscmp(vehicle_type_label(L"bicycle"), L"🚲 À vélo"));
    assert(!wcscmp(vehicle_type_label(L"quad"), L"🚗 En quad"));
    assert(!wcscmp(vehicle_type_label(L"helicopter"), L"🚁 En hélicoptère"));
    assert(!wcscmp(vehicle_type_label(L"plane"), L"✈️ En avion"));
    assert(!wcscmp(vehicle_type_label(L"boat"), L"🚤 En bateau"));
    assert(!wcscmp(vehicle_type_label(L"canoe"), L"🛶 En canoë"));
    assert(!wcscmp(vehicle_type_label(L"train"), L"🚆 En train"));
    assert(!wcscmp(vehicle_type_label(L"vehicle"), L"🚘 En véhicule"));
    assert(!vehicle_type_label(L"on_foot"));
    assert(!wcscmp(short_foot_label(), L"🚶 À pied"));
    for (size_t i = 0; i < sizeof special_activity_ids / sizeof special_activity_ids[0]; ++i) {
        assert(special_activity_index(special_activity_ids[i]) == (int)i);
        for (int lang = 0; lang < 25; ++lang) {
            const wchar_t *label = special_activity_label((int)i, lang);
            assert(!wcsncmp(label, special_activity_icons[i], wcslen(special_activity_icons[i])));
        }
    }
    assert(special_activity_index(L"unknown") == -1);
    {
        const wchar_t *area = L"Y Vice Beach, Washington Beach, Vice Beach";
        wchar_t district[100] = L"";
        district_from_area(area, wcsrchr(area, L','), district);
        assert(!wcscmp(district, L"Washington Beach"));
        area = L"Little Cuba, Vice City";
        district_from_area(area, wcsrchr(area, L','), district);
        assert(!wcscmp(district, L"Little Cuba"));
        area = L"Little Cuba, Vice City, Vice City";
        district_from_area(area, wcsrchr(area, L','), district);
        assert(!wcscmp(district, L"Little Cuba"));
        area = L"Crosstown, Catalan Blvd, Vice City";
        district_from_area(area, wcsrchr(area, L','), district);
        assert(!wcscmp(district, L"Crosstown"));
        area = L"Cicada Ave, Hamlet";
        district_from_area(area, wcsrchr(area, L','), district);
        assert(!district[0]);
    }
    assert(!presence_update_due(1000, 1000, 1, 0, 1));
    assert(presence_update_due(3000, 1000, 0, 0, 1));
    assert(!presence_update_due(1000, 1000, 1, 0, 0));
    assert(generic_vehicle_name(L"Vehicle"));
    assert(generic_vehicle_name(L"véhicule"));
    assert(!generic_vehicle_name(L"Sultan"));
    test_rpc_frames();
    assert(rpc_rate_limited("{\"code\": 429}"));
    assert(rpc_rate_limited("{\"message\": \"Rate limited\"}"));
    assert(!rpc_rate_limited("{\"code\": 4000}"));
    assert(rpc_retry_delay("{\"retry_after\": 4}", 1) == 4250);
    assert(rpc_retry_delay("", 2) == 4000);
    assert(rpc_retry_delay("{\"retry_after\": 0.5}", 1) == 750);
    assert(same_except_clock(L"Walk 10:01", L"Walk 10:02", L"10:01", L"10:02"));
    assert(!same_except_clock(L"Walk 10:01", L"Boat 10:02", L"10:01", L"10:02"));
    assert(!same_except_clock(L"Walk 10:01", L"Walk 10:02 ★", L"10:01", L"10:02"));
    assert(presence_due(1000, 0, 0));
    assert(!presence_due(2999, 1000, 1));
    assert(presence_due(3000, 1000, 1));
    assert(!presence_due(1500, 1000, 0));
    assert(!presence_due(60999, 1000, 0));
    assert(presence_due(61000, 1000, 0));
    assert(activity_budget_available(1000, 0));
    record_activity_attempt(1000);
    record_activity_attempt(6000);
    assert(!activity_budget_available(11000, 0));
    assert(activity_budget_available(11000, 1));
    record_activity_attempt(11000);
    record_activity_attempt(12000);
    record_activity_attempt(13000);
    assert(!activity_budget_available(20999, 1));
    assert(activity_budget_available(21000, 1));
    assert(!activity_budget_available(21000, 0));
    assert(activity_budget_available(33000, 0));
    memset(activity_attempts, 0, sizeof activity_attempts);
    next_activity_attempt = 0;
    {
        GameFeed frame = {0};
        frame.health = FEED_READY;
        wcscpy_s(frame.activity, 100, L"on_foot");
        retain_background_feed(&frame, 123, 1);
        memset(&frame, 0, sizeof frame);
        frame.health = FEED_STALE;
        retain_background_feed(&frame, 123, 0);
        assert(frame.health == FEED_READY && !wcscmp(frame.activity, L"on_foot"));
        frame.health = FEED_STALE;
        retain_background_feed(&frame, 123, 1);
        assert(frame.health == FEED_STALE);
        retain_background_feed(&frame, 124, 0);
        assert(frame.health == FEED_STALE);
        retain_background_feed(&frame, 0, 0);
    }
    wchar_t repeated_area[100] = L"  Vice City, Vice City  ";
    first_area_part(repeated_area);
    assert(!wcscmp(repeated_area, L"Vice City"));
    assert(district_at(-4497, -417) && !wcscmp(district_at(-4497, -417), L"Vice City"));
    assert(district_at(258, 2661) && !wcscmp(district_at(258, 2661), L"Vice Beach"));
    assert(district_at(9, -2085) && !wcscmp(district_at(9, -2085), L"Gloriana Key"));
    assert(district_at(-3681, -2789) && !wcscmp(district_at(-3681, -2789), L"Hamlet"));
    assert(district_at(-7508, 372) && !wcscmp(district_at(-7508, 372), L"Capri"));
    assert(district_at(-3515, -6797) && !wcscmp(district_at(-3515, -6797), L"Key Lento"));
    assert(district_at(-6471, -2519) && !wcscmp(district_at(-6471, -2519), L"Watson Bay"));
    assert(district_at(-8503, 4671) && !wcscmp(district_at(-8503, 4671), L"Port Gellhorn"));
    assert(district_at(-4798, 4037) && !wcscmp(district_at(-4798, 4037), L"Ambrosia"));
    assert(district_at(-1377, 4316) && !wcscmp(district_at(-1377, 4316), L"Waning Sands"));
    assert(!district_at(16000, 16000));
    for (size_t i = 0; i < sizeof district_rings / sizeof district_rings[0]; ++i) {
        const DistrictRing *ring = &district_rings[i];
        assert(ring->offset + ring->count <= sizeof district_points / sizeof district_points[0]);
        const DistrictPoint *p = &district_points[ring->offset];
        assert(district_ring_contains(ring, p->x, p->y));
    }
    assert(game_process_name(L"game_scarlett_master.exe"));
    assert(game_process_name(L"game_scarlett_master_build2.exe"));
    assert(game_process_name(L"gta6_build2.exe"));
    assert(!game_process_name(L"gta6_launcher.exe"));
    assert(game_process_name(L"GTA6.EXE"));
    assert(!game_process_name(L"larp.exe"));
    assert(!game_process_name(L"vodka-launcher.exe"));
    assert(launcher_process_name(L"darner.exe"));
    assert(launcher_process_name(L"gimzzy.exe"));
    assert(!launcher_process_name(L"game_scarlett_master.exe"));
    assert(performance_game_title(L"Americas | VODKA 120 fps 8.3 ms/frame 2 draws/frame"));
    assert(!performance_game_title(L"VODKA"));
    assert(!performance_game_title(L"Launcher settings"));
    char nonce[64];
    assert(rpc_string_field("{ \"nonce\" : \"42\" }", "nonce", nonce, sizeof nonce));
    assert(!strcmp(nonce, "42"));
    assert(!rpc_string_field("{\"nonce\":null}", "nonce", nonce, sizeof nonce));
    assert(game_exit_detected(1, 0));
    assert(!game_exit_detected(1, 1));
    assert(!game_exit_detected(0, 0));
    assert(!game_exit_detected(0, 1));
    assert(!strcmp(game_language_code(0), "en"));
    assert(!strcmp(game_language_code(1), "fr"));
    assert(!strcmp(game_language_code(9), "zh-TW"));
    assert(!strcmp(game_language_code(12), "zh-CN"));
    assert(!game_language_code(-1) && !game_language_code(99));
    for (size_t i=0; i<sizeof language_codes / sizeof language_codes[0]; ++i) {
        select_language(language_codes[i]);
        assert(language_index == (int)i);
        for (size_t j=0; j<sizeof activity_keys / sizeof activity_keys[0]; ++j) {
            const wchar_t *value = translate(activity_keys[j]);
            assert(value && *value && value == activity_translations[i][j]);
        }
        assert(!wcscmp(activity_label(L"on_foot"), translate(L"🚶 Exploration à pied")));
        assert(!wcsncmp(activity_label(L"swimming"), L"🏊 ", wcslen(L"🏊 ")));
        assert(!wcscmp(activity_label(L"swimming") + wcslen(L"🏊 "), translate(L"Natation")));
        assert(!wcsncmp(activity_label(L"underwater"), L"🏊 ", wcslen(L"🏊 ")));
        assert(wcsstr(vehicle_type_label(L"driving"), L"🚗") == vehicle_type_label(L"driving"));
        assert(wcsstr(vehicle_type_label(L"motorcycle"), L"🏍️") == vehicle_type_label(L"motorcycle"));
        assert(wcsstr(vehicle_type_label(L"bicycle"), L"🚲") == vehicle_type_label(L"bicycle"));
        assert(wcsstr(vehicle_type_label(L"helicopter"), L"🚁") == vehicle_type_label(L"helicopter"));
        assert(wcsstr(vehicle_type_label(L"plane"), L"✈️") == vehicle_type_label(L"plane"));
        assert(wcsstr(vehicle_type_label(L"boat"), L"🚤") == vehicle_type_label(L"boat"));
        assert(wcsstr(vehicle_type_label(L"train"), L"🚆") == vehicle_type_label(L"train"));
        assert(wcsstr(vehicle_type_label(L"vehicle"), L"🚘") == vehicle_type_label(L"vehicle"));
        assert(!wcscmp(menu_label(L"map"), i == 0 ? L"Navigue sur la carte" : translate(L"Navigation sur la carte")));
        assert(!wcscmp(menu_label(L"world_map"), menu_label(L"map")));
        assert(menu_label(L"settings") == translate(L"Dans les paramètres"));
    }
    GameFeed language_feed = {0};
    language_feed.health = FEED_READY;
    wcscpy_s(language_feed.language, 32, L"ja");
    wcscpy_s(selected_language, 32, L"auto");
    sent = 123;
    update_presence_language(&language_feed, 1);
    assert(language_index == 9);
    assert(sent == 123 && language_dirty);
    assert(!presence_due(1122, 123, language_dirty));
    assert(presence_due(2123, 123, language_dirty));
    wcscpy_s(selected_language, 32, L"fr"); select_language(L"fr");
    update_presence_language(&language_feed, 1);
    assert(language_index == 0);
    wcscpy_s(selected_language, 32, L"auto");
    language_feed.health = FEED_STALE;
    update_presence_language(&language_feed, 1);
    wchar_t windows_language[LOCALE_NAME_MAX_LENGTH] = {};
    LCIDToLocaleName(MAKELCID(GetUserDefaultUILanguage(), SORT_DEFAULT), windows_language, LOCALE_NAME_MAX_LENGTH, 0);
    int fallback = language_index; select_language(windows_language); assert(language_index == fallback);
    wcscpy_s(selected_language, 32, L"fr");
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
    for (size_t i = 0; i < sizeof community_landmarks / sizeof community_landmarks[0]; ++i) {
        if (i) assert(community_landmarks[i-1].x <= community_landmarks[i].x);
        const Landmark *p = nearest_landmark(community_landmarks[i].x, community_landmarks[i].y, 1);
        assert(p && p->x == community_landmarks[i].x && p->y == community_landmarks[i].y);
    }
    for (size_t i = 0; i < sizeof expanded_landmarks / sizeof expanded_landmarks[0]; ++i) {
        if (i) assert(expanded_landmarks[i-1].x <= expanded_landmarks[i].x);
        const Landmark *p = nearest_landmark(expanded_landmarks[i].x, expanded_landmarks[i].y, 1);
        assert(p && p->x == expanded_landmarks[i].x && p->y == expanded_landmarks[i].y);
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
    assert(!wcsstr(details, L"Harbor Cafe") && !wcsstr(state, L"Jason") && wcsstr(state, L"★★★"));
    assert(wcsstr(state, L"🚗"));
    {
        GameFeed pursuit = feed;
        wcscpy_s(pursuit.activity, 100, L"on_foot");
        wcscpy_s(pursuit.clock, 100, L"10:56");
        wcscpy_s(pursuit.wanted, 100, L"6");
        compose_snapshot(&pursuit, L"", details, 256, state, 256);
        assert(wcsstr(state, L"🚶") && wcsstr(state, L"6★") && wcsstr(state, L"10:56"));
        wcscpy_s(pursuit.wanted, 100, L"5");
        compose_snapshot(&pursuit, L"", details, 256, state, 256);
        assert(wcsstr(state, L"5★") && wcsstr(state, L"10:56"));
        wcscpy_s(pursuit.activity, 100, L"swimming");
        compose_snapshot(&pursuit, L"", details, 256, state, 256);
        assert(wcsstr(details, L"Vice City") && wcsstr(state, L"🏊") && wcsstr(state, L"10:56") && !wcsstr(state, L"🚶"));
        wcscpy_s(pursuit.activity, 100, L"on_foot");
        compose_snapshot(&pursuit, L"", details, 256, state, 256);
        assert(wcsstr(state, L"🚶") && !wcsstr(state, L"🏊"));
    }
    assert(wcsstr(presence_location, L"Vice City"));
    {
        /* Simulate the provider contract, including all nine exact identifiers. */
        const char *ids[] = {"workout", "car_race", "drone_race", "fishing", "golf", "billiards", "shooting_range", "basketball", "combat"};
        for (size_t i = 0; i < sizeof ids / sizeof ids[0]; ++i) {
            char sample[512];
            snprintf(sample, sizeof sample, "{\"location\":{\"district\":\"Little Cuba\",\"city\":\"Vice City\"},\"activity\":{\"mode\":\"on_foot\",\"activity_id\":\"%s\",\"activity_active\":true,\"wanted\":2,\"clock\":\"14:27\"}}", ids[i]);
            assert(!_wfopen_s(&f, path, L"wb") && f);
            fwrite(sample, 1, strlen(sample), f); fclose(f);
            GameFeed activity_feed; load_game_feed(&activity_feed);
            assert(activity_feed.special_active && special_activity_index(activity_feed.special_activity) == (int)i);
            select_language(L"fr");
            compose_snapshot(&activity_feed, L"", details, 256, state, 256);
            assert(!wcsncmp(details, special_activity_icons[i], wcslen(special_activity_icons[i])));
            assert(wcsstr(state, L"Vice City") && wcsstr(state, L"★★") && wcsstr(state, L"14:27") && !wcsstr(state, L"🚶"));
            char wire[2048]; assert(json_text(details, wire, sizeof wire) && wire[0]);
            wcscpy_s(activity_feed.mission, 100, L"Bricked Up");
            compose_snapshot(&activity_feed, L"", details, 256, state, 256);
            assert(wcsstr(details, L"🎯 Bricked Up") && !wcsstr(details, special_activity_icons[i]));
            activity_feed.mission[0] = 0;
            activity_feed.special_active = 0;
            compose_snapshot(&activity_feed, L"", details, 256, state, 256);
            assert(!wcscmp(details, L"Little Cuba, Vice City") && wcsstr(state, L"🚶"));
        }
        const char *unconfirmed[] = {
            "{\"activity\":{\"mode\":\"on_foot\",\"activity_id\":\"workout\"}}",
            "{\"activity\":{\"mode\":\"on_foot\",\"activity_id\":\"workout\",\"activity_active\":false}}",
            "{\"activity\":{\"mode\":\"on_foot\",\"activity_id\":\"workout\",\"activity_active\":\"true\"}}",
            "{\"activity\":{\"mode\":\"on_foot\",\"activity_id\":\"invented\",\"activity_active\":true}}"
        };
        for (size_t i = 0; i < sizeof unconfirmed / sizeof unconfirmed[0]; ++i) {
            assert(!_wfopen_s(&f, path, L"wb") && f);
            fwrite(unconfirmed[i], 1, strlen(unconfirmed[i]), f); fclose(f);
            GameFeed activity_feed; load_game_feed(&activity_feed);
            assert(!confirmed_special_label(&activity_feed)[0]);
        }
    }
    assert(!_wfopen_s(&f, path, L"wb") && f);
    const char *long_place = "{\"location\":{\"venue\":\"Harbor Visitor Center East Wing\",\"city\":\"Vice City\"},"
        "\"activity\":{\"mode\":\"on_foot\",\"character\":\"Jason\"}}";
    fwrite(long_place, 1, strlen(long_place), f); fclose(f);
    compose_display(L"", details, 256, state, 256);
    assert(!wcsstr(details, L"Harbor Visitor Center East Wing"));
    assert(wcsstr(state, L"🚶"));
    assert(wcsstr(presence_location, L"Vice City"));
    assert(!_wfopen_s(&f, path, L"wb") && f);
    const char *layout = "{\"location\":{\"venue\":\"Near Riverbank\",\"city\":\"Little Cuba, Vice City\"},"
        "\"activity\":{\"mode\":\"on_foot\",\"character\":\"Jason\",\"wanted\":3,\"clock\":\"12:12\"}}";
    fwrite(layout, 1, strlen(layout), f); fclose(f);
    select_language(L"en");
    compose_display(L"", details, 256, state, 256);
    assert(!wcsstr(details, L"Riverbank") && wcsstr(presence_location, L"Vice City"));
    const wchar_t *area_text = details;
    const wchar_t *activity_text = wcsstr(state, L"On foot");

    const wchar_t *stars_text = wcsstr(state, L"★★★");
    const wchar_t *clock_text = wcsstr(state, L"12:12");
    assert(area_text && activity_text && stars_text && clock_text);
    assert(!wcsstr(state, L"Playing as"));
    assert(!wcsstr(state, L"Jason"));
    assert(activity_text < stars_text && stars_text < clock_text);
    assert(!_wfopen_s(&f, path, L"wb") && f);
    const char *broad_location = "{\"location\":{\"city\":\"Vice City\",\"region\":\"Coastal Region\","
        "\"state\":\"Leonida\",\"district\":\"Little Cuba\",\"street\":\"Example Street\"},"
        "\"activity\":{\"mode\":\"on_foot\"}}";
    fwrite(broad_location, 1, strlen(broad_location), f); fclose(f);
    compose_display(L"", details, 256, state, 256);
    assert(wcsstr(details, L"Little Cuba, Vice City") && !wcsstr(details, L"Leonida") &&
           !wcsstr(details, L"Example Street"));
    assert(!_wfopen_s(&f, path, L"wb") && f);
    const char *position_only = "{\"position\":{\"x\":-4497,\"y\":-417},\"activity\":{\"mode\":\"on_foot\"}}";
    fwrite(position_only, 1, strlen(position_only), f); fclose(f);
    compose_display(L"", details, 256, state, 256);
    assert(wcsstr(details, L"Vice City") && !wcsstr(details, L"Leonida"));
    assert(!wcsstr(details, L"Little Cuba"));
    assert(!_wfopen_s(&f, path, L"wb") && f);
    const char *unnamed_mission = "{\"activity\":{\"mode\":\"mission\"}}";
    fwrite(unnamed_mission, 1, strlen(unnamed_mission), f); fclose(f);
    compose_display(L"", details, 256, state, 256);
    assert(!wcsstr(details, translate(L"En mission")) && !wcsstr(state, translate(L"En mission")));
    assert(!_wfopen_s(&f, path, L"wb") && f);
    const char *named_mission = "{\"location\":{\"city\":\"Vice City\",\"state\":\"Leonida\"},"
        "\"activity\":{\"mission\":\"South Leonida Real Estate\"}}";
    fwrite(named_mission, 1, strlen(named_mission), f); fclose(f);
    compose_display(L"", details, 256, state, 256);
    assert(wcsstr(details, L"🎯 South Leonida Real Estate") && wcsstr(state, L"Vice City"));
    assert(!wcsstr(state, L"Leonida"));
    for (int level = 0; level <= 6; ++level) {
        assert(!_wfopen_s(&f, path, L"wb") && f);
        char wanted_feed[256];
        int size = snprintf(wanted_feed, sizeof wanted_feed,
            "{\"location\":{\"venue\":\"Near Riverbank\"},"
            "\"activity\":{\"mode\":\"on_foot\",\"character\":\"Jason\",\"wanted\":%d}}%*s",
            level, level, "");
        assert(size > 0 && size < sizeof wanted_feed);
        fwrite(wanted_feed, 1, (size_t)size, f); fclose(f);
        for (size_t lang = 0; lang < sizeof language_codes / sizeof language_codes[0]; ++lang) {
            select_language(language_codes[lang]);
            compose_display(L"", details, 256, state, 256);
            int count = 0;
            for (const wchar_t *p = state; *p; ++p) if (*p == L'★') ++count;
            assert(count == (level >= 5 ? 1 : level));
            if (level >= 5) {
                wchar_t compact_wanted[4];
                swprintf_s(compact_wanted, 4, L"%d★", level);
                assert(wcsstr(state, compact_wanted));
            }
        }
    }
    select_language(L"fr");
    assert(!_wfopen_s(&f, path, L"wb") && f);
    const char *map = "{\"location\":{\"interior\":\"Test interior\"},"
        "\"activity\":{\"mode\":\"pause_menu\",\"menu_page\":\"map\",\"character\":\"Jason\",\"wanted\":3}}";
    fwrite(map, 1, strlen(map), f); fclose(f);
    compose_display(L"", details, 256, state, 256);
    assert(!wcscmp(details, L"Menu carte") && !wcscmp(state, L"Navigue sur la carte"));
    for (size_t i=0; i<sizeof language_codes / sizeof language_codes[0]; ++i) {
        select_language(language_codes[i]);
        compose_display(L"", details, 256, state, 256);
        assert(!wcscmp(details, menu_title(1)));
        assert(!wcscmp(state, i == 0 ? L"Navigue sur la carte" : translate(L"Navigation sur la carte")));
    }
    select_language(L"fr");
    PresencePreferences saved_preferences = prefs;
    set_preferences(PREF_ALL, 0, L"Personal");
    set_templates(L"{location} {character}", L"{stars}");
    compose_display(L"", details, 256, state, 256);
    assert(!wcscmp(details, L"Menu carte") && !wcscmp(state, L"Navigue sur la carte"));
    prefs = saved_preferences;
    assert(!_wfopen_s(&f, path, L"wb") && f);
    const char *resumed = "{\"position\":{\"x\":-1032,\"y\":1225},"
        "\"location\":{\"interior\":\"Test interior\"},"
        "\"activity\":{\"mode\":\"on_foot\",\"character\":\"Jason\",\"wanted\":3}}";
    fwrite(resumed, 1, strlen(resumed), f); fclose(f);
    compose_display(L"", details, 256, state, 256);
    assert(!wcsstr(state, L"Test interior") && !wcsstr(details, L"Test interior") &&
           !wcsstr(state, L"Jason") && wcsstr(state, L"★★★"));
    assert(!_wfopen_s(&f, path, L"wb") && f);
    const char *menu = "{\"activity\":\"main_menu\"}";
    fwrite(menu, 1, strlen(menu), f); fclose(f);
    compose_display(L"", details, 256, state, 256);
    assert(!wcscmp(details, L"Chargement ou menu principal"));
    assert(!presence_update_due(1499, 1000, 1, 1, 0));
    assert(presence_update_due(1500, 1000, 1, 1, 0));
    {
        GameFeed frame = {0};
        frame.health = FEED_READY;
        wcscpy_s(frame.city, 100, L"Vice City");
        wcscpy_s(frame.district, 100, L"Vice City");
        wcscpy_s(frame.character, 100, L"Lucia");
        wcscpy_s(frame.wanted, 100, L"2");
        wcscpy_s(frame.clock, 100, L"14:23");
        const wchar_t *pages[] = {L"loading", L"pause_menu", L"paused", L"menu", L"main_menu"};
        for (int j = 0; j < 5; ++j) {
            wcscpy_s(frame.activity, 100, pages[j]);
            set_templates(L"{character}", L"{stars}");
            compose_snapshot(&frame, L"", details, 256, state, 256);
            assert(!wcscmp(details, L"Chargement ou menu principal"));
            assert(!wcscmp(state, L"En attente du jeu") && !presence_location[0]);
            prefs = saved_preferences;
            wcscpy_s(frame.activity, 100, L"on_foot");
            compose_snapshot(&frame, L"", details, 256, state, 256);
            assert(!wcscmp(details, L"Vice City") && wcsstr(state, L"★★") && wcsstr(state, L"14:23"));
        }
        wcscpy_s(frame.mission, 100, L"Harbor Run");
        wcscpy_s(frame.interior, 100, L"garage");
        wcscpy_s(frame.wanted, 100, L"99");
        compose_snapshot(&frame, L"", details, 256, state, 256);
        assert(wcsstr(details, L"Harbor Run") && wcsstr(state, L"Vice City") && !wcsstr(state, L"99"));
    }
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
    assert(wcsstr(details, L"Harbor Run") && !wcsstr(state, L"Lucia") && wcsstr(state, L"★★★★"));
    assert(wcsstr(state, L"19:05") && !wcsstr(state, L"Dinghy"));
    set_preferences(PREF_CHARACTER | PREF_CHARACTER_NAME | PREF_STARS, 1, L"Test");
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
    assert(prefs.flags == (PREF_CHARACTER | PREF_CHARACTER_NAME | PREF_STARS) && prefs.compact && !wcscmp(prefs.prefix, L"Test"));
    assert(!wcscmp(prefs.line2, L"{character} · {stars}"));
    set_preferences(PREF_CHARACTER | PREF_MONEY | PREF_PROGRESS | PREF_SPEED, 1, L"Test");
    assert(save_preferences(preference_path)); reset_preferences(); load_preferences(preference_path);
    assert(prefs.flags == (PREF_CHARACTER | PREF_MONEY | PREF_PROGRESS | PREF_SPEED));
    assert(prefs.compact && !wcscmp(prefs.prefix, L"Test"));
    assert(!wcscmp(prefs.line2, L"{character} · {stars}"));
    assert(WritePrivateProfileStringW(L"presence", L"schema", NULL, preference_path));
    assert(WritePrivateProfileStringW(L"presence", L"flags", L"4095", preference_path));
    load_preferences(preference_path);
    assert((prefs.flags & PREF_LOCATION) == PREF_LOCATION && (prefs.flags & PREF_CHARACTER_NAME));
    assert(WritePrivateProfileStringW(L"presence", L"flags", L"4094", preference_path));
    load_preferences(preference_path);
    assert(!(prefs.flags & PREF_LOCATION));
    set_preferences(PREF_CITY, 0, L""); set_templates(L"",L"");
    assert(save_preferences(preference_path)); reset_preferences(); load_preferences(preference_path);
    assert(prefs.flags == PREF_CITY);
    assert(WritePrivateProfileStringW(L"presence", L"schema", L"2", preference_path));
    assert(WritePrivateProfileStringW(L"presence", L"flags", L"2", preference_path));
    load_preferences(preference_path);
    assert(prefs.flags == (PREF_ACTIVITY | PREF_FOOT | PREF_SWIMMING));
    assert(WritePrivateProfileStringW(L"presence", L"flags", L"0", preference_path));
    load_preferences(preference_path);
    assert(prefs.flags == 0);
    set_preferences(PREF_ALL & ~PREF_FOOT, 0, L"");
    assert(save_preferences(preference_path)); reset_preferences(); load_preferences(preference_path);
    assert(prefs.flags == (PREF_ALL & ~PREF_FOOT));
    GameFeed place_feed = {0}; place_feed.health = FEED_READY;
    wcscpy_s(place_feed.activity, 100, L"on_foot"); wcscpy_s(place_feed.district, 100, L"Little Cuba");
    wcscpy_s(place_feed.city, 100, L"Vice City"); wcscpy_s(place_feed.venue, 100, L"Y Hotel");
    const unsigned place_flags[] = {PREF_LOCATION, PREF_DISTRICT, PREF_CITY, 0, PREF_PLACE, PREF_LOCATION | PREF_PLACE};
    for (size_t i=0; i<sizeof place_flags/sizeof place_flags[0]; ++i) {
        prefs.flags = PREF_ACTIVITY | place_flags[i];
        compose_snapshot(&place_feed, L"", details, 256, state, 256);
        assert(!!wcsstr(details,L"Little Cuba") == !!(place_flags[i]&PREF_DISTRICT));
        assert(!!wcsstr(details,L"Vice City") == !!(place_flags[i]&PREF_CITY));
        assert(!!wcsstr(details,L"Y Hotel") == !!(place_flags[i]&PREF_PLACE));
    }
    prefs.flags = PREF_LOCATION | PREF_ACTIVITY | PREF_FOOT;
    compose_snapshot(&place_feed,L"",details,256,state,256);
    assert(wcsstr(state,L"À pied"));
    prefs.flags &= ~PREF_FOOT;
    compose_snapshot(&place_feed,L"",details,256,state,256);
    assert(!wcsstr(details,L"À pied") && !wcsstr(state,L"À pied"));
    set_templates(L"{location}",L"{activity}");
    compose_snapshot(&place_feed,L"",details,256,state,256);
    assert(!wcsstr(state,L"À pied"));
    prefs.flags = PREF_LOCATION | PREF_FOOT;
    compose_snapshot(&place_feed,L"",details,256,state,256);
    assert(wcsstr(state,L"À pied"));
    set_templates(L"",L"");
    wcscpy_s(place_feed.activity,100,L"swimming");
    prefs.flags = PREF_LOCATION | PREF_SWIMMING;
    compose_snapshot(&place_feed,L"",details,256,state,256);
    assert(wcsstr(state,L"🏊"));
    const unsigned independent[] = {PREF_ACTIVITY, PREF_FOOT, PREF_SWIMMING};
    for (unsigned combination = 0; combination < 8; ++combination) {
        unsigned flags = PREF_LOCATION;
        for (unsigned bit = 0; bit < 3; ++bit) if (combination & (1u << bit)) flags |= independent[bit];
        assert(valid_preference_flags(flags));
        set_preferences(flags, 0, L"");
        assert(save_preferences(preference_path)); reset_preferences(); load_preferences(preference_path);
        assert(prefs.flags == flags);
        wcscpy_s(place_feed.activity,100,L"on_foot");
        compose_snapshot(&place_feed,L"",details,256,state,256);
        assert(!!wcsstr(state,L"À pied") == !!(flags & PREF_FOOT));
        wcscpy_s(place_feed.activity,100,L"swimming");
        compose_snapshot(&place_feed,L"",details,256,state,256);
        assert(!!wcsstr(state,L"🏊") == !!(flags & PREF_SWIMMING));
        wcscpy_s(place_feed.activity,100,L"pause_menu");
        compose_snapshot(&place_feed,L"",details,256,state,256);
        assert(!!wcsstr(details,L"Chargement ou menu principal") == !!(flags & PREF_ACTIVITY));
    }
    assert(valid_preference_flags(PREF_SUPPORTED));
    assert(!valid_preference_flags(2097152));
    reset_preferences(); assert((prefs.flags & (PREF_FOOT | PREF_SWIMMING)) == (PREF_FOOT | PREF_SWIMMING));
    wcscpy_s(place_feed.activity,100,L"car"); wcscpy_s(place_feed.character,100,L"Jason"); wcscpy_s(place_feed.vehicle_model,100,L"Bravado Bison");
    prefs.flags = PREF_ACTIVITY | PREF_VEHICLE;
    compose_snapshot(&place_feed,L"",details,256,state,256);
    assert(!wcsstr(details,L"Bison") && !wcsstr(state,L"Bison") && !wcsstr(state,L"Jason"));
    prefs.flags = PREF_ACTIVITY | PREF_VEHICLE_MODEL | PREF_CHARACTER_NAME;
    compose_snapshot(&place_feed,L"",details,256,state,256);
    assert((wcsstr(details,L"Bravado Bison")||wcsstr(state,L"Bravado Bison")) && (wcsstr(details,L"Jason")||wcsstr(state,L"Jason")));
    assert(!wcsstr(details,L"🚗") && !wcsstr(state,L"🚗"));
    int saved_lang = language_index;
    for (int lang=0;lang<25;++lang) {
        language_index=lang;
        for (size_t type=0;type<sizeof extended_vehicle_types/sizeof extended_vehicle_types[0];++type) {
            const wchar_t *label=vehicle_type_label(extended_vehicle_types[type].mode);
            assert(label && wcsstr(label,extended_vehicle_types[type].icon) && wcsstr(label,extended_vehicle_types[type].labels[lang]));
        }
    }
    language_index=0;
    assert(!wcscmp(vehicle_type_label(L"kick_scooter"),L"🛴 En trottinette"));
    assert(!wcscmp(vehicle_type_label(L"truck"),L"🚚 En camion"));
    language_index=saved_lang;
    reset_preferences(); assert(prefs.flags == PREF_ALL && !(prefs.flags & (PREF_MONEY | PREF_PROGRESS | PREF_SPEED)));
    GameFeed supplemental = {0}; supplemental.health = FEED_READY;
    wcscpy_s(supplemental.activity, 100, L"car");
    wcscpy_s(supplemental.cash, 24, L"1250"); wcscpy_s(supplemental.bank, 24, L"9500");
    wcscpy_s(supplemental.bag, 24, L"480"); wcscpy_s(supplemental.progress, 24, L"45.5");
    wcscpy_s(supplemental.speed, 24, L"72"); wcscpy_s(supplemental.clock, 100, L"10:56");
    wchar_t money_label[100], progress_label[32], speed_label[32], weather_label[120];
    telemetry_labels(&supplemental, money_label, progress_label, speed_label);
    assert(!money_label[0] && !progress_label[0] && !speed_label[0]);
    prefs.flags = PREF_ALL | PREF_MONEY;
    telemetry_labels(&supplemental, money_label, progress_label, speed_label);
    assert(wcsstr(money_label, L"$1250") && wcsstr(money_label, L"$9500") && wcsstr(money_label, L"$480") && !progress_label[0] && !speed_label[0]);
    prefs.flags = PREF_ALL | PREF_PROGRESS | PREF_SPEED;
    telemetry_labels(&supplemental, money_label, progress_label, speed_label);
    assert(!money_label[0] && wcsstr(progress_label, L"45.50%") && !wcscmp(speed_label, L"72 km/h"));
    compose_snapshot(&supplemental, L"", details, 256, state, 256);
    assert(wcsstr(state, L"72 km/h") && wcsstr(state, L"45.50%"));
    wcscpy_s(supplemental.activity, 100, L"on_foot"); wcscpy_s(supplemental.progress, 24, L"101");
    telemetry_labels(&supplemental, money_label, progress_label, speed_label);
    assert(!progress_label[0] && !speed_label[0]);
    wcscpy_s(supplemental.weather_type, 32, L"Hurricane");
    display_weather_clock(&supplemental, supplemental.clock, weather_label, 120);
    assert(wcsstr(weather_label, L"🌀") && wcsstr(weather_label, L"10:56"));
    wcscpy_s(supplemental.weather_type, 32, L"Hazy");
    display_weather_clock(&supplemental, supplemental.clock, weather_label, 120);
    assert(wcsstr(weather_label, L"🌥️"));
    prefs.flags &= ~PREF_WEATHER;
    display_weather_clock(&supplemental, supplemental.clock, weather_label, 120);
    assert(!wcscmp(weather_label, L"10:56"));
    for (unsigned combination=0; combination<4; ++combination) {
        prefs.flags = PREF_LOCATION | ((combination & 1) ? PREF_TIME : 0) | ((combination & 2) ? PREF_WEATHER : 0);
        display_weather_clock(&supplemental, supplemental.clock, weather_label, 120);
        assert(!!wcsstr(weather_label,L"10:56") == !!(combination & 1));
        assert(!!wcsstr(weather_label,L"🌥️") == !!(combination & 2));
        set_templates(L"{location}",L"{time} {weather}");
        compose_snapshot(&supplemental,L"",details,256,state,256);
        assert(!!wcsstr(state,L"10:56") == !!(combination & 1));
        assert(!!wcsstr(state,L"🌥️") == !!(combination & 2));
        set_templates(L"",L"");
    }
    DeleteFileW(preference_path); reset_preferences();
    assert(!_wfopen_s(&f, path, L"wb") && f);
    const char *position = "{\"position\":{\"x\":12000.24,\"y\":12000.5,\"z\":42.76}}";
    fwrite(position, 1, strlen(position), f); fclose(f);
    load_game_feed(&feed);
    assert(feed.positioned && feed.has_z && feed.z == 42.76);
    wchar_t coordinates[100]; display_coordinates(&feed, coordinates, 100);
    assert(wcsstr(coordinates, L"X 12000.2") && wcsstr(coordinates, L"Z 42.8"));
    compose_display(L"Leonida", details, 256, state, 256);
    assert(!wcsstr(details, L"X 12000.2") && !wcsstr(details, L"Leonida"));
    assert(!_wfopen_s(&f, path, L"wb") && f);
    const char *flat = "{\"x\":2,\"y\":3,\"z\":\"invalid\"}";
    fwrite(flat, 1, strlen(flat), f); fclose(f);
    load_game_feed(&feed);
    assert(feed.positioned && !feed.has_z);
    display_coordinates(&feed, coordinates, 100);
    assert(!wcsstr(coordinates, L"Z"));
    assert(feed.health == FEED_READY);
    {
        assert(!_wfopen_s(&f, path, L"wb") && f);
        const char *inside = "{\"location\":{\"district\":\"Little Cuba\",\"city\":\"Vice City\",\"interior\":\"Test Gym\",\"venue\":\"Test Gym\"},\"activity\":{\"mode\":\"on_foot\",\"clock\":\"14:27\",\"wanted\":2}}";
        fwrite(inside, 1, strlen(inside), f); fclose(f);
        load_game_feed(&feed);
        compose_snapshot(&feed, L"", details, 256, state, 256);
        assert(!wcscmp(details, L"Little Cuba, Vice City") && wcsstr(state, L"14:27") && wcsstr(state, L"★★") && wcsstr(state, L"À pied"));
        assert(!wcsstr(details,L"Test Gym") && !wcsstr(state,L"Test Gym"));
    }
    assert(!_wfopen_s(&f, path, L"wb") && f);
    const char mission_sample[] = "{\"location\":{\"district\":\"Little Cuba\",\"city\":\"Vice City\"},\"activity\":{\"mission_active\":true,\"mode\":\"on_foot\"}}";
    fwrite(mission_sample, 1, strlen(mission_sample), f); fclose(f);
    load_game_feed(&feed);
    assert(feed.mission_active && !feed.mission[0]);
    compose_snapshot(&feed, L"", details, 256, state, 256);
    assert(!wcscmp(details, L"Vice City") && wcsstr(state, short_foot_label()));
    assert(!_wfopen_s(&f, path, L"wb") && f);
    const char embedded[] = "{}\0trailing";
    fwrite(embedded, 1, sizeof embedded - 1, f); fclose(f);
    load_game_feed(&feed);
    assert(feed.health == FEED_INVALID);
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
    const StreetSegment *segment = &street_segments[0];
    assert(street_near((segment->x1 + segment->x2) / 2.0,
                       (segment->y1 + segment->y2) / 2.0, 15));
    assert(!street_near(16384, 16384, 15));
    assert(!street_near(0, 0, -1));
    puts("PASS: landmarks, roads, coordinates, game feed");
    return 0;
}
