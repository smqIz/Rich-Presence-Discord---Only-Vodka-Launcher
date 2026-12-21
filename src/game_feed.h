/* Read an optional, externally supplied UTF-8 game status document. */
#include <wctype.h>
typedef enum { FEED_MISSING, FEED_STALE, FEED_INVALID, FEED_READY } FeedHealth;
typedef struct {
    FeedHealth health;
    int mission_active, special_active;
    int positioned, has_z;
    double x, y, z;
    ULONGLONG updated;
    wchar_t source[MAX_PATH];
    wchar_t activity[100], character[100], vehicle[100], vehicle_model[100], mission[100], clock[100], wanted[100], weather[100], session[100], menu_page[100], language[32];
    wchar_t special_activity[32];
    wchar_t cash[24], bank[24], bag[24], progress[24], speed[24], weather_type[32];
    wchar_t region[100], city[100], district[100], street[100], venue[100], interior[100], state[100];
} GameFeed;
static wchar_t discovered_feed_path[MAX_PATH];

static const wchar_t *json_space(const wchar_t *p) {
    while (*p && iswspace(*p)) ++p;
    return p;
}
static int json_hex(wchar_t c) {
    if (c >= L'0' && c <= L'9') return c - L'0';
    if (c >= L'a' && c <= L'f') return c - L'a' + 10;
    if (c >= L'A' && c <= L'F') return c - L'A' + 10;
    return -1;
}
static const wchar_t *json_string_value(const wchar_t *p, wchar_t *out, size_t cap) {
    size_t n = 0;
    if (*p++ != L'"') return NULL;
    while (*p && *p != L'"') {
        wchar_t c = *p++;
        if (c == L'\\') {
            c = *p++;
            if (!c) return NULL;
            if (c == L'u') {
                unsigned value = 0;
                for (int i = 0; i < 4; ++i) {
                    int h = json_hex(*p++);
                    if (h < 0) return NULL;
                    value = value * 16 + (unsigned)h;
                }
                c = (wchar_t)value;
            } else if (c == L'n' || c == L'r' || c == L't') c = L' ';
            else if (c != L'"' && c != L'\\' && c != L'/') return NULL;
        }
        if (out && n + 1 < cap) out[n++] = c;
    }
    if (*p != L'"') return NULL;
    if (out && cap) out[n] = 0;
    return p + 1;
}
static const wchar_t *json_skip(const wchar_t *p, int depth) {
    if (depth > 16) return NULL;
    p = json_space(p);
    if (*p == L'"') return json_string_value(p, NULL, 0);
    if (*p == L'{' || *p == L'[') {
        wchar_t end = *p++ == L'{' ? L'}' : L']';
        p = json_space(p);
        while (*p && *p != end) {
            if (end == L'}') {
                p = json_string_value(p, NULL, 0);
                if (!p || *(p = json_space(p)) != L':') return NULL;
                ++p;
            }
            p = json_skip(p, depth + 1);
            if (!p) return NULL;
            p = json_space(p);
            if (*p == L',') p = json_space(p + 1);
            else if (*p != end) return NULL;
        }
        return *p == end ? p + 1 : NULL;
    }
    const wchar_t *start = p;
    while (*p && !iswspace(*p) && *p != L',' && *p != L'}' && *p != L']') ++p;
    return p == start ? NULL : p;
}
static const wchar_t *json_member(const wchar_t *p, const wchar_t *key) {
    p = json_space(p);
    if (*p++ != L'{') return NULL;
    p = json_space(p);
    while (*p && *p != L'}') {
        wchar_t name[100];
        p = json_string_value(p, name, 100);
        if (!p || *(p = json_space(p)) != L':') return NULL;
        p = json_space(p + 1);
        if (!wcscmp(name, key)) return p;
        p = json_skip(p, 0);
        if (!p) return NULL;
        p = json_space(p);
        if (*p == L',') p = json_space(p + 1);
        else if (*p != L'}') return NULL;
    }
    return NULL;
}
static void json_scalar(const wchar_t *root, const wchar_t *key, wchar_t *out, size_t cap) {
    out[0] = 0;
    const wchar_t *p = json_member(root, key);
    if (!p) return;
    if (*p == L'"') { json_string_value(p, out, cap); return; }
    if (*p == L'{' || *p == L'[' || *p == L'n') return;
    size_t n = 0;
    while (*p && !iswspace(*p) && *p != L',' && *p != L'}' && *p != L']' && n + 1 < cap)
        out[n++] = *p++;
    out[n] = 0;
}
static void json_named(const wchar_t *root, const wchar_t *key, wchar_t *out, size_t cap) {
    const wchar_t *value = json_member(root, key);
    if (value && *value == L'{') {
        const wchar_t *labels[] = {L"name", L"label", L"title", L"model", L"level", L"mode", L"type", L"value"};
        out[0] = 0;
        for (size_t i = 0; i < sizeof labels / sizeof labels[0] && !out[0]; ++i)
            json_scalar(value, labels[i], out, cap);
    } else json_scalar(root, key, out, cap);
}
static void json_clock(const wchar_t *root, const wchar_t *key, wchar_t *out, size_t cap) {
    json_named(root, key, out, cap);
    const wchar_t *value = json_member(root, key);
    if (!value || *value != L'{' || out[0]) return;
    wchar_t hours[12], minutes[12];
    json_scalar(value, L"hour", hours, 12); json_scalar(value, L"minute", minutes, 12);
    if (!hours[0] || !minutes[0]) return;
    wchar_t *he = NULL, *me = NULL;
    long h = wcstol(hours, &he, 10), m = wcstol(minutes, &me, 10);
    if (he == hours || *he || me == minutes || *me || h < 0 || h > 23 || m < 0 || m > 59) return;
    swprintf_s(out, cap, L"%02ld:%02ld", h, m);
}
static FeedHealth feed_file_health(const wchar_t *path) {
    WIN32_FILE_ATTRIBUTE_DATA a; FILETIME t; ULARGE_INTEGER now, modified;
    if (!path || !path[0] || !GetFileAttributesExW(path, GetFileExInfoStandard, &a)) return FEED_MISSING;
    if ((a.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) || a.nFileSizeHigh || !a.nFileSizeLow || a.nFileSizeLow > 65536) return FEED_INVALID;
    GetSystemTimeAsFileTime(&t);
    now.LowPart = t.dwLowDateTime; now.HighPart = t.dwHighDateTime;
    modified.LowPart = a.ftLastWriteTime.dwLowDateTime; modified.HighPart = a.ftLastWriteTime.dwHighDateTime;
    if (now.QuadPart < modified.QuadPart) return FEED_INVALID;
    /* A stopped game feed must not leave the previous activity visible for minutes. */
    return now.QuadPart - modified.QuadPart <= 50000000ULL ? FEED_READY : FEED_STALE;
}
static int fresh_feed(const wchar_t *path) { return feed_file_health(path) == FEED_READY; }
static int select_feed(const wchar_t *candidate, wchar_t *path, FeedHealth *health) {
    FeedHealth h = feed_file_health(candidate);
    if (h == FEED_READY) { wcscpy_s(path, MAX_PATH, candidate); return 1; }
    if (h == FEED_INVALID || (h == FEED_STALE && *health == FEED_MISSING)) *health = h;
    return 0;
}
static void load_game_feed(GameFeed *feed) {
    /* The UI and presence engine share this thread. Reuse a parsed feed while
       the selected file is unchanged; freshness is still checked below. */
    static GameFeed cached;
    static DWORD cached_size;
    wchar_t path[MAX_PATH], xs[64], ys[64], zs[64];
    memset(feed, 0, sizeof *feed);
    wchar_t candidate[MAX_PATH] = L"";
    DWORD n = GetEnvironmentVariableW(L"GTA6_POSITION_FILE", candidate, MAX_PATH);
    int found = n && n < MAX_PATH && select_feed(candidate, path, &feed->health);
    if (!found && discovered_feed_path[0]) found = select_feed(discovered_feed_path, path, &feed->health);
    if (!found && config[0]) {
        wcscpy_s(candidate, MAX_PATH, config);
        wchar_t *slash = wcsrchr(candidate, L'\\');
        if (slash && (size_t)(slash - candidate) + 22 < MAX_PATH) {
            wcscpy_s(slash + 1, MAX_PATH - (slash + 1 - candidate), L"position.json");
            found = select_feed(candidate, path, &feed->health);
            if (!found) {
                wcscpy_s(slash + 1, MAX_PATH - (slash + 1 - candidate), L"mods\\position.json");
                found = select_feed(candidate, path, &feed->health);
            }
        }
    }
    if (!found) return;
    feed->health = FEED_INVALID;
    WIN32_FILE_ATTRIBUTE_DATA attributes;
    if (!GetFileAttributesExW(path, GetFileExInfoStandard, &attributes)) return;
    ULARGE_INTEGER stamp;
    stamp.LowPart = attributes.ftLastWriteTime.dwLowDateTime;
    stamp.HighPart = attributes.ftLastWriteTime.dwHighDateTime;
    if (cached.health == FEED_READY && !attributes.nFileSizeHigh &&
        cached_size == attributes.nFileSizeLow && cached.updated == stamp.QuadPart &&
        !_wcsicmp(cached.source, path)) {
        *feed = cached;
        return;
    }
    if (attributes.nFileSizeHigh || !attributes.nFileSizeLow || attributes.nFileSizeLow > 65536) return;
    FILE *f = NULL;
    if (_wfopen_s(&f, path, L"rb") || !f) return;
    feed->updated = stamp.QuadPart;
    wcscpy_s(feed->source, MAX_PATH, path);
    size_t capacity = attributes.nFileSizeLow + 1;
    char *bytes = (char *)malloc(capacity);
    wchar_t *wide = (wchar_t *)malloc(capacity * sizeof(wchar_t));
    if (!bytes || !wide) { free(bytes); free(wide); fclose(f); return; }
    size_t size = fread(bytes, 1, capacity, f);
    int bad = ferror(f) || size != attributes.nFileSizeLow || memchr(bytes, 0, size) != NULL;
    fclose(f);
    if (bad) { free(bytes); free(wide); return; }
    int offset = size >= 3 && (unsigned char)bytes[0] == 0xef &&
        (unsigned char)bytes[1] == 0xbb && (unsigned char)bytes[2] == 0xbf ? 3 : 0;
    int length = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, bytes + offset,
                                     (int)size - offset, wide, (int)capacity);
    free(bytes);
    if (!length) { free(wide); return; }
    wide[length] = 0;
    const wchar_t *end = json_skip(wide, 0);
    if (*json_space(wide) != L'{' || !end || *json_space(end)) { free(wide); return; }
    feed->health = FEED_READY;
    const wchar_t *position = json_member(wide, L"position");
    if (!position || *position != L'{') position = wide;
    json_scalar(position, L"x", xs, 64); json_scalar(position, L"y", ys, 64);
    feed->positioned = parse_coordinate(xs, &feed->x) && parse_coordinate(ys, &feed->y);
    json_scalar(position, L"z", zs, 64);
    feed->has_z = feed->positioned && parse_coordinate(zs, &feed->z);
    json_scalar(wide, L"language", feed->language, 32);
    json_named(wide, L"activity", feed->activity, 100);
    const wchar_t *activity = json_member(wide, L"activity");
    if (activity && *activity == L'{') {
        if (!feed->activity[0]) json_named(activity, L"mode", feed->activity, 100);
        json_named(activity, L"character", feed->character, 100);
        json_named(activity, L"vehicle", feed->vehicle, 100);
        const wchar_t *model = json_member(activity, L"vehicle_model");
        if (model && *model == L'"') json_string_value(model, feed->vehicle_model, 100);
        json_named(activity, L"mission", feed->mission, 100);
        wchar_t flag[12];
        json_scalar(activity, L"mission_active", flag, 12);
        feed->mission_active = !wcscmp(flag, L"true") || !wcscmp(flag, L"1");
        /* An identifier alone is not evidence that a gameplay activity is active. */
        const wchar_t *active = json_member(activity, L"activity_active");
        if (active && !wcsncmp(active, L"true", 4) && json_skip(active, 0) == active + 4) {
            json_scalar(activity, L"activity_id", feed->special_activity, 32);
            feed->special_active = feed->special_activity[0] != 0;
        }
        json_clock(activity, L"clock", feed->clock, 100);
        json_named(activity, L"wanted", feed->wanted, 100);
        json_named(activity, L"weather", feed->weather, 100);
        json_scalar(activity, L"weather_type", feed->weather_type, 32);
        json_scalar(activity, L"cash", feed->cash, 24);
        json_scalar(activity, L"bank", feed->bank, 24);
        json_scalar(activity, L"bag", feed->bag, 24);
        json_scalar(activity, L"progress", feed->progress, 24);
        json_scalar(activity, L"speed_kmh", feed->speed, 24);
        json_named(activity, L"session", feed->session, 100);
        json_named(activity, L"menu_page", feed->menu_page, 100);
    }
    if (!feed->activity[0]) json_scalar(wide, L"mode", feed->activity, 100);
    if (!feed->character[0]) json_named(wide, L"character", feed->character, 100);
    if (!feed->vehicle[0]) json_named(wide, L"vehicle", feed->vehicle, 100);
    if (!feed->vehicle_model[0]) {
        const wchar_t *model = json_member(wide, L"vehicle_model");
        if (model && *model == L'"') json_string_value(model, feed->vehicle_model, 100);
    }
    if (!feed->mission[0]) json_named(wide, L"mission", feed->mission, 100);
    if (!feed->clock[0]) json_clock(wide, L"clock", feed->clock, 100);
    if (!feed->clock[0]) json_clock(wide, L"time", feed->clock, 100);
    if (!feed->wanted[0]) json_named(wide, L"wanted", feed->wanted, 100);
    if (!feed->weather[0]) json_named(wide, L"weather", feed->weather, 100);
    if (!feed->session[0]) json_named(wide, L"session", feed->session, 100);
    if (!feed->menu_page[0]) json_named(wide, L"menu_page", feed->menu_page, 100);
    const wchar_t *menu = json_member(wide, L"menu");
    if (!feed->menu_page[0] && menu && *menu == L'{') json_named(menu, L"page", feed->menu_page, 100);
    if (!feed->menu_page[0] && menu && *menu == L'"') json_scalar(wide, L"menu", feed->menu_page, 100);
    const wchar_t *location = json_member(wide, L"location");
    if (!location || *location != L'{') location = wide;
    json_scalar(location, L"region", feed->region, 100);
    json_scalar(location, L"state", feed->state, 100);
    json_scalar(location, L"city", feed->city, 100);
    json_scalar(location, L"district", feed->district, 100);
    json_scalar(location, L"street", feed->street, 100);
    json_scalar(location, L"venue", feed->venue, 100);
    json_scalar(location, L"interior", feed->interior, 100);
    free(wide);
    if (!attributes.nFileSizeHigh) {
        cached = *feed;
        cached_size = attributes.nFileSizeLow;
    }
}

