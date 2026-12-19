/* Read an optional, externally supplied UTF-8 game status document. */
#include <wctype.h>
typedef struct {
    int positioned;
    double x, y;
    ULONGLONG updated;
    wchar_t source[MAX_PATH];
    wchar_t activity[100], character[100], vehicle[100], mission[100], clock[100], wanted[100], weather[100], session[100], menu_page[100];
    wchar_t region[100], city[100], district[100], street[100], venue[100], interior[100];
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
        json_scalar(value, L"name", out, cap);
        if (!out[0]) json_scalar(value, L"label", out, cap);
    } else json_scalar(root, key, out, cap);
}
static int fresh_feed(const wchar_t *path) {
    WIN32_FILE_ATTRIBUTE_DATA a; FILETIME t; ULARGE_INTEGER now, modified;
    if (!GetFileAttributesExW(path, GetFileExInfoStandard, &a) || a.nFileSizeHigh || a.nFileSizeLow > 65536) return 0;
    GetSystemTimeAsFileTime(&t);
    now.LowPart = t.dwLowDateTime; now.HighPart = t.dwHighDateTime;
    modified.LowPart = a.ftLastWriteTime.dwLowDateTime; modified.HighPart = a.ftLastWriteTime.dwHighDateTime;
    return now.QuadPart >= modified.QuadPart && now.QuadPart - modified.QuadPart <= 1200000000ULL;
}
static void load_game_feed(GameFeed *feed) {
    wchar_t path[MAX_PATH], xs[64], ys[64];
    memset(feed, 0, sizeof *feed);
    DWORD n = GetEnvironmentVariableW(L"GTA6_POSITION_FILE", path, MAX_PATH);
    if (!n || n >= MAX_PATH || !fresh_feed(path)) {
        if (discovered_feed_path[0] && fresh_feed(discovered_feed_path)) {
            wcscpy_s(path, MAX_PATH, discovered_feed_path);
        } else {
        wcscpy_s(path, MAX_PATH, config);
        wchar_t *slash = wcsrchr(path, L'\\');
        if (!slash) return;
        wcscpy_s(slash + 1, MAX_PATH - (slash + 1 - path), L"position.json");
        if (!fresh_feed(path)) {
            wcscpy_s(slash + 1, MAX_PATH - (slash + 1 - path), L"mods\\position.json");
            if (!fresh_feed(path)) return;
        }
        }
    }
    FILE *f = NULL;
    if (_wfopen_s(&f, path, L"rb") || !f) return;
    WIN32_FILE_ATTRIBUTE_DATA attributes;
    if (GetFileAttributesExW(path, GetFileExInfoStandard, &attributes)) {
        ULARGE_INTEGER stamp;
        stamp.LowPart = attributes.ftLastWriteTime.dwLowDateTime;
        stamp.HighPart = attributes.ftLastWriteTime.dwHighDateTime;
        feed->updated = stamp.QuadPart;
        wcscpy_s(feed->source, MAX_PATH, path);
    }
    char *bytes = (char *)malloc(65537);
    wchar_t *wide = (wchar_t *)malloc(65538 * sizeof(wchar_t));
    if (!bytes || !wide) { free(bytes); free(wide); fclose(f); return; }
    size_t size = fread(bytes, 1, 65536, f); fclose(f);
    int offset = size >= 3 && (unsigned char)bytes[0] == 0xef &&
        (unsigned char)bytes[1] == 0xbb && (unsigned char)bytes[2] == 0xbf ? 3 : 0;
    int length = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, bytes + offset,
                                     (int)size - offset, wide, 65537);
    free(bytes);
    if (!length) { free(wide); return; }
    wide[length] = 0;
    if (!json_skip(wide, 0)) { free(wide); return; }
    const wchar_t *position = json_member(wide, L"position");
    if (!position || *position != L'{') position = wide;
    json_scalar(position, L"x", xs, 64); json_scalar(position, L"y", ys, 64);
    feed->positioned = parse_coordinate(xs, &feed->x) && parse_coordinate(ys, &feed->y);
    json_named(wide, L"activity", feed->activity, 100);
    const wchar_t *activity = json_member(wide, L"activity");
    if (activity && *activity == L'{') {
        if (!feed->activity[0]) json_named(activity, L"mode", feed->activity, 100);
        json_named(activity, L"character", feed->character, 100);
        json_named(activity, L"vehicle", feed->vehicle, 100);
        json_named(activity, L"mission", feed->mission, 100);
        json_named(activity, L"clock", feed->clock, 100);
        json_named(activity, L"wanted", feed->wanted, 100);
        json_named(activity, L"weather", feed->weather, 100);
        json_named(activity, L"session", feed->session, 100);
        json_named(activity, L"menu_page", feed->menu_page, 100);
    }
    if (!feed->activity[0]) json_scalar(wide, L"mode", feed->activity, 100);
    if (!feed->character[0]) json_named(wide, L"character", feed->character, 100);
    if (!feed->vehicle[0]) json_named(wide, L"vehicle", feed->vehicle, 100);
    if (!feed->mission[0]) json_named(wide, L"mission", feed->mission, 100);
    if (!feed->clock[0]) json_named(wide, L"clock", feed->clock, 100);
    if (!feed->clock[0]) json_scalar(wide, L"time", feed->clock, 100);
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
    json_scalar(location, L"city", feed->city, 100);
    json_scalar(location, L"district", feed->district, 100);
    json_scalar(location, L"street", feed->street, 100);
    json_scalar(location, L"venue", feed->venue, 100);
    json_scalar(location, L"interior", feed->interior, 100);
    free(wide);
}
