/* Standalone Windows Discord presence. No game code is loaded. */
#define UNICODE
#define _UNICODE
#include <windows.h>
#include <tlhelp32.h>

#include <stdio.h>
#include <wchar.h>
#include <wctype.h>
#include <string.h>
#include <time.h>
#include <stdlib.h>

static HWND app, id_box, title_box, location_box, status;
static wchar_t config[MAX_PATH];
static wchar_t selected_language[32] = L"auto";
static const wchar_t *language_source = L"windows";
static wchar_t data_file[MAX_PATH];
static HANDLE pipe = INVALID_HANDLE_VALUE;
static int discord_error;
static int optional_assets_rejected;
static ULONGLONG started, sent;
static ULONGLONG discord_retry_at;
static unsigned discord_failures, discord_rate_failures;
/* Keep capacity for gameplay transitions instead of spending the available
   Discord presence updates on clock changes and unchanged cards. */
static ULONGLONG activity_attempts[5];
static unsigned next_activity_attempt;
static wchar_t connected_id[64];
static wchar_t last_details[256], last_state[256], last_clock[100];
static wchar_t last_core_details[256], last_core_state[256];
static wchar_t last_optional_data[160];
static int language_dirty;
static wchar_t last_character[100];
static wchar_t last_menu[100];
static unsigned long last_flags;
static int game_found;
static DWORD game_pid;
static wchar_t presence_location[256];
static wchar_t last_location[256];
#include "map_lookup.h"
#include "game_feed.h"
#include "app_defaults.h"
#include "presence_preferences.h"
#include "translations.h"
#include "special_activities.h"
#include "extended_vehicle_types.h"
#include "menu_titles.h"
static void consider_runner_feeds(const wchar_t *image_path);

static int valid_id(const wchar_t *s) {
    size_t n = wcslen(s);
    if (n < 5 || n > 20) return 0;
    for (; *s; ++s) if (*s < L'0' || *s > L'9') return 0;
    return 1;
}

static int contains_title(const wchar_t *s, const wchar_t *part) {
    size_t n = wcslen(part);
    if (!n) return 0;
    for (; wcslen(s) >= n; ++s)
        if (CompareStringOrdinal(s, (int)n, part, (int)n, TRUE) == CSTR_EQUAL) return 1;
    return 0;
}

static int named_runner(const wchar_t *name, const wchar_t *prefix);
static int game_process_name(const wchar_t *name) {
    return !_wcsicmp(name, L"gta6.exe") || !_wcsicmp(name, L"gtavi.exe") ||
           !_wcsicmp(name, L"gta vi.exe") || !_wcsicmp(name, L"gta 6.exe") ||
           named_runner(name, L"game_scarlett_master") ||
           named_runner(name, L"gta6_") || named_runner(name, L"gtavi_");
}
static int launcher_process_name(const wchar_t *name) {
    return contains_title(name, L"launcher") || contains_title(name, L"larp") ||
           contains_title(name, L"darner") || contains_title(name, L"victory") ||
           contains_title(name, L"gimzzy") || contains_title(name, L"oceandrive") ||
           contains_title(name, L"vodka") || contains_title(name, L"nerr") ||
           contains_title(name, L"shadder") || contains_title(name, L"bandaid") ||
           contains_title(name, L"minixs") || contains_title(name, L"foxhound") ||
           contains_title(name, L"tequila") || contains_title(name, L"kestrel") ||
           contains_title(name, L"linkoarts") || contains_title(name, L"sixmoon") ||
           contains_title(name, L"revive") || contains_title(name, L"ravana") ||
           contains_title(name, L"vesper") || contains_title(name, L"jaxe") || contains_title(name, L"americas") ||
           contains_title(name, L"tequesta") || contains_title(name, L"port-gellhorn") || contains_title(name, L"portgellhorn") ||
           contains_title(name, L"sixth-star") || contains_title(name, L"sixthstar") || contains_title(name, L"minivi") ||
           contains_title(name, L"vividia") || contains_title(name, L"victibard");
}
typedef struct { DWORD pid; int found; } GameWindowCheck;
/* Some launchers render the game in their own process and append performance
   counters to the window title. A launcher window alone is not gameplay. */
static int performance_game_title(const wchar_t *title) {
    return contains_title(title, L"fps") &&
           (contains_title(title, L"ms/frame") || contains_title(title, L"draws/frame"));
}
static BOOL CALLBACK check_game_window(HWND window, LPARAM data) {
    GameWindowCheck *check = (GameWindowCheck *)data;
    DWORD pid = 0;
    GetWindowThreadProcessId(window, &pid);
    if (pid != check->pid) return TRUE;
    wchar_t title[128] = L"", cls[128] = L"";
    GetWindowTextW(window, title, 128); GetClassNameW(window, cls, 128);
    if (!_wcsicmp(cls, L"sgaWindowClass") || !_wcsicmp(title, L"Grand Theft Auto VI") ||
        !_wcsicmp(title, L"Grand Theft Auto 6") || !_wcsicmp(title, L"GTA VI") ||
        !_wcsicmp(title, L"GTA 6") || performance_game_title(title)) {
        check->found = 1; return FALSE;
    }
    return TRUE;
}
static int game_window_owned_by(DWORD pid) {
    GameWindowCheck check = {pid, 0};
    EnumWindows(check_game_window, (LPARAM)&check);
    return check.found;
}
static int game_exit_detected(int previous, int current) { return previous && !current; }
static int named_runner(const wchar_t *name, const wchar_t *prefix) {
    size_t n = wcslen(name), p = wcslen(prefix);
    return n >= p + 4 && !_wcsnicmp(name, prefix, p) &&
           !_wcsicmp(name + n - 4, L".exe") && !contains_title(name, L"launcher");
}
/* Product metadata allows renamed builds to be recognized without a launcher list. */
static int game_product(const wchar_t *path) {
    DWORD unused = 0, size = GetFileVersionInfoSizeW(path, &unused);
    if (!size || size > 1024 * 1024) return 0;
    void *data = HeapAlloc(GetProcessHeap(), 0, size);
    if (!data) return 0;
    int found = 0;
    if (GetFileVersionInfoW(path, 0, size, data)) {
        struct Translation { WORD language, codepage; } *translations = NULL;
        UINT length = 0;
        if (VerQueryValueW(data, L"\\VarFileInfo\\Translation", (void **)&translations, &length)) {
            for (UINT i=0; i<length/sizeof(*translations) && !found; ++i) {
                wchar_t key[80]; wchar_t *product = NULL; UINT count = 0;
                swprintf_s(key, 80, L"\\StringFileInfo\\%04x%04x\\ProductName", translations[i].language, translations[i].codepage);
                if (VerQueryValueW(data, key, (void **)&product, &count) && product)
                    found = !_wcsicmp(product, L"Grand Theft Auto VI") ||
                            !_wcsicmp(product, L"Grand Theft Auto 6") ||
                            !_wcsicmp(product, L"GTA VI") || !_wcsicmp(product, L"GTA 6");
            }
        }
    }
    HeapFree(GetProcessHeap(), 0, data);
    return found;
}
static int detect_product(DWORD pid, const wchar_t *name) {
    static struct { DWORD pid; wchar_t name[MAX_PATH], path[MAX_PATH]; int result; } cache[1024];
    unsigned slot = (pid >> 2) % 1024;
    if (cache[slot].pid == pid && !_wcsicmp(cache[slot].name, name)) {
        if (cache[slot].result && game_window_owned_by(pid)) {
            consider_runner_feeds(cache[slot].path); return 1;
        }
        return 0;
    }
    HANDLE process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (!process) return 0;
    wchar_t path[MAX_PATH]; DWORD size = MAX_PATH;
    int result = QueryFullProcessImageNameW(process, 0, path, &size) && game_product(path);
    if (result && game_window_owned_by(pid)) consider_runner_feeds(path);
    CloseHandle(process);
    cache[slot].pid = pid; cache[slot].result = result;
    wcsncpy_s(cache[slot].name, MAX_PATH, name, _TRUNCATE);
    if (result) wcsncpy_s(cache[slot].path, MAX_PATH, path, _TRUNCATE);
    return result && game_window_owned_by(pid);
}
/* Prefer a fresh, detailed feed over a coordinates-only file. */
static int feed_priority;
static void consider_runner_feeds(const wchar_t *image_path) {
    static const wchar_t *names[] = {
        L"mods\\discord_presence.json", L"mods\\presence.json",
        L"mods\\scripts\\discord-presence-data\\presence.json", L"mods\\position.json"
    };
    wchar_t candidate[MAX_PATH];
    const wchar_t *slash = wcsrchr(image_path, L'\\');
    if (!slash) return;
    size_t prefix = (size_t)(slash + 1 - image_path);
    for (size_t i = 0; i < sizeof names / sizeof names[0]; ++i) {
        if (prefix + wcslen(names[i]) >= MAX_PATH) continue;
        wmemcpy(candidate, image_path, prefix);
        wcscpy_s(candidate + prefix, MAX_PATH - prefix, names[i]);
        int priority = fresh_feed(candidate) ? (i == 3 ? 2 : 3) :
                       (GetFileAttributesW(candidate) != INVALID_FILE_ATTRIBUTES ? 1 : 0);
        if (priority > feed_priority) {
            feed_priority = priority;
            wcscpy_s(discovered_feed_path, MAX_PATH, candidate);
        }
    }
}
static void consider_installed_feed(void) {
    wchar_t record[MAX_PATH], mods[MAX_PATH], candidate[MAX_PATH];
    DWORD n = GetEnvironmentVariableW(L"LOCALAPPDATA", record, MAX_PATH);
    if (!n || n >= MAX_PATH || wcslen(record) + 38 >= MAX_PATH) return;
    wcscat_s(record, MAX_PATH, L"\\DiscordPresence\\module-install.txt");
    FILE *f = NULL; char line[1024] = {};
    if (_wfopen_s(&f, record, L"rb") || !f) return;
    ULONGLONG newest = 0;
    /* Records are pairs of UTF-8 path and digest. Older installs have one pair. */
    while (fgets(line, sizeof line, f)) {
        line[strcspn(line, "\r\n")] = 0;
        if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, line, -1, mods, MAX_PATH) &&
            wcslen(mods) + 24 < MAX_PATH) {
            wcscpy_s(candidate, MAX_PATH, mods);
            wcscat_s(candidate, MAX_PATH, L"\\discord_presence.json");
            WIN32_FILE_ATTRIBUTE_DATA attributes;
            if (fresh_feed(candidate) && GetFileAttributesExW(candidate, GetFileExInfoStandard, &attributes)) {
                ULARGE_INTEGER stamp;
                stamp.LowPart = attributes.ftLastWriteTime.dwLowDateTime;
                stamp.HighPart = attributes.ftLastWriteTime.dwHighDateTime;
                if (stamp.QuadPart > newest) {
                    newest = stamp.QuadPart;
                    wcscpy_s(discovered_feed_path, MAX_PATH, candidate);
                    feed_priority = 4;
                }
            }
        }
        if (!fgets(line, sizeof line, f)) break; /* skip the digest */
    }
    fclose(f);
}
/* Launcher selections are discovery hints, separate from ownership records.
   An existing module may be preserved by setup and still provide live data. */
static void consider_selected_feeds(void) {
    if (feed_priority >= 4) return;
    wchar_t base[MAX_PATH], path[MAX_PATH], mods[MAX_PATH], candidate[MAX_PATH];
    DWORD n = GetEnvironmentVariableW(L"LOCALAPPDATA", base, MAX_PATH);
    if (!n || n >= MAX_PATH || wcslen(base) + 48 >= MAX_PATH) return;
    const wchar_t *names[] = {L"selected-launcher.txt", L"custom-locations.txt", L"feed-sources.txt"};
    ULONGLONG newest = 0;
    for (size_t i = 0; i < sizeof names / sizeof names[0]; ++i) {
        swprintf_s(path, MAX_PATH, L"%ls\\DiscordPresence\\%ls", base, names[i]);
        FILE *f = NULL; char line[1024];
        if (_wfopen_s(&f, path, L"rb") || !f) continue;
        while (fgets(line, sizeof line, f)) {
            line[strcspn(line, "\r\n")] = 0;
            if (!MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, line, -1, mods, MAX_PATH) ||
                !mods[0] || wcslen(mods) + 24 >= MAX_PATH) continue;
            swprintf_s(candidate, MAX_PATH, L"%ls\\discord_presence.json", mods);
            WIN32_FILE_ATTRIBUTE_DATA a;
            if (!fresh_feed(candidate) || !GetFileAttributesExW(candidate, GetFileExInfoStandard, &a)) continue;
            ULARGE_INTEGER stamp; stamp.LowPart = a.ftLastWriteTime.dwLowDateTime;
            stamp.HighPart = a.ftLastWriteTime.dwHighDateTime;
            if (stamp.QuadPart > newest) {
                newest = stamp.QuadPart; wcscpy_s(discovered_feed_path, MAX_PATH, candidate); feed_priority = 4;
            }
        }
        fclose(f);
    }
}
static int game_executable_running(void) {
    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snapshot == INVALID_HANDLE_VALUE) return 0;
    PROCESSENTRY32W entry = {0};
    entry.dwSize = sizeof entry;
    int found = 0;
    DWORD foreground_pid = 0, detected_pid = 0;
    GetWindowThreadProcessId(GetForegroundWindow(), &foreground_pid);
    discovered_feed_path[0] = 0;
    feed_priority = 0;
    consider_installed_feed();
    consider_selected_feeds();
    if (Process32FirstW(snapshot, &entry)) do {
        const wchar_t *name = entry.szExeFile;
        int active = game_process_name(name);
        if (!active && launcher_process_name(name))
            active = game_window_owned_by(entry.th32ProcessID);
        if (!active && !launcher_process_name(name))
            active = detect_product(entry.th32ProcessID, name);
        if (active) {
            found = 1;
            if (!detected_pid || entry.th32ProcessID == foreground_pid ||
                (detected_pid != foreground_pid && entry.th32ProcessID == game_pid))
                detected_pid = entry.th32ProcessID;
            HANDLE process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, entry.th32ProcessID);
            if (process) {
                wchar_t path[MAX_PATH]; DWORD size = MAX_PATH;
                if (QueryFullProcessImageNameW(process, 0, path, &size)) {
                    consider_runner_feeds(path);
                }
                CloseHandle(process);
            }
        }
    } while (Process32NextW(snapshot, &entry));
    CloseHandle(snapshot);
    game_pid = detected_pid;
    return found;
}
/* Process enumeration is expensive. Refresh it once per second while allowing
   the game feed and Discord state to be processed more frequently. */
static int game_running_cached(void) {
    static ULONGLONG checked;
    static int found;
    ULONGLONG now = GetTickCount64();
    if (!checked || now - checked >= 1000) {
        found = game_executable_running();
        checked = now ? now : 1;
    }
    return found;
}

static int pipe_io(void *buffer, DWORD size, DWORD *done, int writing) {
    OVERLAPPED operation = {0};
    operation.hEvent = CreateEventW(NULL, TRUE, FALSE, NULL);
    if (!operation.hEvent) return 0;
    BOOL ok = writing ? WriteFile(pipe, buffer, size, done, &operation) :
                        ReadFile(pipe, buffer, size, done, &operation);
    if (!ok && GetLastError() == ERROR_IO_PENDING) {
        if (WaitForSingleObject(operation.hEvent, 2000) == WAIT_OBJECT_0)
            ok = GetOverlappedResult(pipe, &operation, done, FALSE);
        else {
            CancelIoEx(pipe, &operation);
            GetOverlappedResult(pipe, &operation, done, TRUE);
            ok = FALSE;
        }
    }
    CloseHandle(operation.hEvent);
    return ok;
}
static int write_all(const void *p, DWORD size) {
    const BYTE *b = (const BYTE *)p;
    while (size) {
        DWORD n = 0;
        if (!pipe_io((void *)b, size, &n, 1) || !n) return 0;
        b += n; size -= n;
    }
    return 1;
}
static int read_all(void *p, DWORD size) {
    BYTE *b = (BYTE *)p;
    while (size) {
        DWORD n = 0;
        if (!pipe_io(b, size, &n, 0) || !n) return 0;
        b += n; size -= n;
    }
    return 1;
}
static int rpc_string_field(const char *json, const char *key, char *out, size_t cap) {
    char quoted[64];
    if (!cap || snprintf(quoted, sizeof quoted, "\"%s\"", key) < 0) return 0;
    const char *p = strstr(json, quoted);
    if (!p) return 0;
    p += strlen(quoted);
    while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') ++p;
    if (*p++ != ':') return 0;
    while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') ++p;
    if (*p++ != '"') return 0;
    size_t n = 0;
    while (*p && *p != '"' && *p != '\\' && n + 1 < cap) out[n++] = *p++;
    if (*p != '"') return 0;
    out[n] = 0;
    return 1;
}
static int frame(DWORD op, const char *json, char *reply, DWORD capacity) {
    DWORD header[2] = {op, (DWORD)strlen(json)};
    char expected[64] = {}, received[64] = {};
    int match_nonce = op == 1 && rpc_string_field(json, "nonce", expected, sizeof expected);
    if (!write_all(header, 8) || !write_all(json, header[1])) return 0;
    /* Discord may send dispatches or pings before the command response. */
    for (int attempt = 0; attempt < 16; ++attempt) {
        if (!read_all(header, 8) || header[1] >= capacity) return 0;
        if (!read_all(reply, header[1])) return 0;
        reply[header[1]] = 0;
        if (header[0] == 3) {
            DWORD pong[2] = {4, header[1]};
            if (!write_all(pong, 8) || !write_all(reply, header[1])) return 0;
            continue;
        }
        if (header[0] != 1) return 0;
        if (!match_nonce || (rpc_string_field(reply, "nonce", received, sizeof received) &&
                             !strcmp(expected, received))) return 1;
    }
    return 0;
}
static int rpc_rate_limited(const char *reply) {
    if (!reply || !*reply) return 0;
    for (const char *p = reply; *p; ++p) {
        if (!_strnicmp(p, "rate limit", 10) || !_strnicmp(p, "rate-limit", 10)) return 1;
    }
    const char *code = strstr(reply, "\"code\"");
    if (!code) return 0;
    code += 6;
    while (*code == ' ' || *code == '\t') ++code;
    if (*code++ != ':') return 0;
    while (*code == ' ' || *code == '\t') ++code;
    return !strncmp(code, "429", 3);
}
static ULONGLONG rpc_retry_delay(const char *reply, unsigned failures) {
    const char *value = reply ? strstr(reply, "\"retry_after\"") : NULL;
    if (value) {
        value += strlen("\"retry_after\"");
        while (*value == ' ' || *value == '\t') ++value;
        if (*value++ == ':') {
            while (*value == ' ' || *value == '\t') ++value;
            double seconds = strtod(value, NULL);
            if (seconds > 0.0 && seconds <= 60.0) return (ULONGLONG)(seconds * 1000.0) + 250;
        }
    }
    if (!failures) failures = 1;
    if (failures > 4) failures = 4;
    return 2000ULL << (failures - 1);
}

static void disconnect(void) {
    if (pipe != INVALID_HANDLE_VALUE) CloseHandle(pipe);
    pipe = INVALID_HANDLE_VALUE; connected_id[0] = 0; sent = 0;
    last_details[0] = 0; last_state[0] = 0; last_clock[0] = 0;
    last_core_details[0] = last_core_state[0] = 0;
    last_optional_data[0] = 0;
    last_menu[0] = 0;
    last_location[0] = 0;
}
/* Coalesce updates as in the early releases. Always send the latest card. */
static int presence_due(ULONGLONG now, ULONGLONG last, int changed) {
    return !last || (now >= last && (now - last >= 60000 || (changed && now - last >= 2000)));
}
static int presence_update_due(ULONGLONG now, ULONGLONG last, int changed,
                               int priority_changed, int language_changed) {
    if (priority_changed && now >= last && now - last >= 500) return 1;
    return presence_due(now, last, changed || priority_changed || language_changed);
}
static int activity_budget_available(ULONGLONG now, int priority) {
    unsigned recent = 0;
    for (unsigned i = 0; i < 5; ++i)
        if (activity_attempts[i] && now >= activity_attempts[i] &&
            now - activity_attempts[i] < 20000)
            ++recent;
    return recent < (priority ? 5u : 2u);
}
static void record_activity_attempt(ULONGLONG now) {
    activity_attempts[next_activity_attempt] = now ? now : 1;
    next_activity_attempt = (next_activity_attempt + 1) % 5;
}
static int connect_discord(const wchar_t *id) {
    wchar_t name[80];
    char json[128], reply[8192];
    for (int i = 0; i < 10; ++i) {
        swprintf_s(name, 80, L"\\\\?\\pipe\\discord-ipc-%d", i);
        pipe = CreateFileW(name, GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING, FILE_FLAG_OVERLAPPED, NULL);
        if (pipe != INVALID_HANDLE_VALUE) break;
    }
    if (pipe == INVALID_HANDLE_VALUE) { discord_error = 1; return 0; }
    char id8[64];
    WideCharToMultiByte(CP_UTF8, 0, id, -1, id8, sizeof id8, NULL, NULL);
    snprintf(json, sizeof json, "{\"v\":1,\"client_id\":\"%s\"}", id8);
    if (!frame(0, json, reply, sizeof reply)) {
        discord_error = 2; disconnect(); return 0;
    }
    if (!strstr(reply, "\"READY\"")) {
        discord_error = 3;
        disconnect(); return 0;
    }
    discord_error = 0;
    optional_assets_rejected = 0;
    wcscpy_s(connected_id, 64, id);
    return 1;
}

static int json_text(const wchar_t *input, char *out, int cap) {
    char utf8[1024];
    if (!WideCharToMultiByte(CP_UTF8, 0, input, -1, utf8, sizeof utf8, NULL, NULL)) return 0;
    int n = 0;
    for (const unsigned char *p = (const unsigned char *)utf8; *p; ++p) {
        if (*p < 32) continue;
        if (*p == '"' || *p == '\\') {
            if (n + 2 >= cap) return 0;
            out[n++] = '\\'; out[n++] = (char)*p;
        } else {
            if (n + 1 >= cap) return 0;
            out[n++] = (char)*p;
        }
    }
    out[n] = 0; return 1;
}
static void field(const wchar_t *section, const wchar_t *key, wchar_t *out, DWORD cap) {
    GetPrivateProfileStringW(section, key, L"", out, cap, data_file);
}
static void append_part(wchar_t *out, size_t cap, const wchar_t *part, const wchar_t *separator) {
    if (!part[0]) return;
    if (!out[0]) { wcsncpy_s(out, cap, part, _TRUNCATE); return; }
    if (wcslen(out) + wcslen(separator) + wcslen(part) >= cap) return;
    wcscat_s(out, cap, separator);
    wcscat_s(out, cap, part);
}
static int generic_vehicle_name(const wchar_t *name) {
    return !_wcsicmp(name, L"vehicle") || !_wcsicmp(name, L"vehicule") ||
           !_wcsicmp(name, L"véhicule") || !_wcsicmp(name, L"unknown") ||
           !_wcsicmp(name, L"vehicle unknown");
}
static const wchar_t *vehicle_type_label(const wchar_t *value) {
    for (size_t i = 0; i < sizeof extended_vehicle_types / sizeof extended_vehicle_types[0]; ++i) {
        if (!_wcsicmp(value, extended_vehicle_types[i].mode)) {
            static wchar_t label[100];
            int lang = language_index >= 0 && language_index < 25 ? language_index : 1;
            swprintf_s(label, 100, L"%ls %ls", extended_vehicle_types[i].icon, extended_vehicle_types[i].labels[lang]);
            return label;
        }
    }
    struct VehicleTypeLabel { const wchar_t *mode, *alias, *fr, *en, *translated; };
    static const struct VehicleTypeLabel types[] = {
        {L"driving", L"car", L"🚗 En voiture", L"🚗 In a car", L"🚗 Conduite"},
        {L"motorcycle", L"bike", L"🏍️ À moto", L"🏍️ On a motorcycle", L"🏍️ Moto"},
        {L"bicycle", L"cycling", L"🚲 À vélo", L"🚲 On a bicycle", L"Balade à deux roues"},
        {L"quad", L"", L"🚗 En quad", L"🚗 On a quad", L"🚗 Quad"},
        {L"helicopter", L"", L"🚁 En hélicoptère", L"🚁 In a helicopter", L"🚁 Vol en hélicoptère"},
        {L"plane", L"flying", L"✈️ En avion", L"✈️ In a plane", L"✈️ Vol"},
        {L"boat", L"sailing", L"🚤 En bateau", L"🚤 On a boat", L"🚤 Navigation"},
        {L"canoe", L"", L"🛶 En canoë", L"🛶 In a canoe", L"🛶 Canoë"},
        {L"blimp", L"", L"🎈 En dirigeable", L"🎈 In a blimp", L"🎈 Vol en dirigeable"},
        {L"vehicle", L"", L"🚘 En véhicule", L"🚘 In a vehicle", L"À bord d’un véhicule"}
    };
    if (!_wcsicmp(value, L"train")) {
        static const wchar_t *labels[25] = {L"En train",L"On a train",L"Im Zug",L"En tren",L"In treno",L"De trem",L"Pociągiem",L"В поезде",L"У потязі",L"電車で移動",L"기차로 이동",L"乘火车",L"乘火車",L"Trende",L"In de trein",L"I tåg",L"I tog",L"Junassa",L"Ve vlaku",L"Vonaton",L"Cu trenul",L"Đi tàu",L"في القطار",L"ट्रेन में",L"En tren"};
        static wchar_t train_label[100];
        swprintf_s(train_label, 100, L"🚆 %ls", labels[language_index >= 0 && language_index < 25 ? language_index : 1]);
        return train_label;
    }
    if (!value[0]) return NULL;
    for (size_t i = 0; i < sizeof types / sizeof types[0]; ++i) {
        if (!_wcsicmp(value, types[i].mode) || (types[i].alias[0] && !_wcsicmp(value, types[i].alias))) {
            if (language_index == 0) return types[i].fr;
            if (language_index == 1) return types[i].en;
            if (!_wcsicmp(types[i].mode, L"bicycle") || !_wcsicmp(types[i].mode, L"vehicle")) {
                static wchar_t label[100];
                const wchar_t *icon = !_wcsicmp(types[i].mode, L"bicycle") ? L"🚲" : L"🚘";
                swprintf_s(label, 100, L"%ls %ls", icon, translate(types[i].translated));
                return label;
            }
            return translate(types[i].translated);
        }
    }
    return NULL;
}
static int is_foot_activity(const wchar_t *value) {
    return !_wcsicmp(value, L"foot") || !_wcsicmp(value, L"on_foot") ||
        !_wcsicmp(value, L"walking") || !_wcsicmp(value, L"free_roam") ||
        !_wcsicmp(value, L"Exploring on foot") || !_wcsicmp(value, L"Exploration à pied") ||
        !_wcsicmp(value, L"À pied") || !_wcsicmp(value, L"On foot");
}
static int is_swimming_activity(const wchar_t *value) { return !_wcsicmp(value, L"swimming") || !_wcsicmp(value, L"underwater"); }
static const wchar_t *activity_label(const wchar_t *value) {
    const wchar_t *type = vehicle_type_label(value);
    if (type) return type;
    if (!_wcsicmp(value, L"menu") || !_wcsicmp(value, L"main_menu")) return translate(L"Dans le menu principal");
    if (!_wcsicmp(value, L"loading")) return translate(L"Chargement");
    if (is_foot_activity(value)) return translate(L"🚶 Exploration à pied");
    if (is_swimming_activity(value)) {
        static wchar_t swimming[100];
        swprintf_s(swimming, 100, L"🏊 %ls", translate(L"Natation"));
        return swimming;
    }
    if (!_wcsicmp(value, L"parachuting")) return translate(L"Parachutisme");
    if (!_wcsicmp(value, L"passenger")) return translate(L"Passager");
    if (!_wcsicmp(value, L"cutscene")) return translate(L"Cinématique");
    if (!_wcsicmp(value, L"paused") || !_wcsicmp(value, L"pause")) return translate(L"En pause");
    if (!_wcsicmp(value, L"shopping")) return translate(L"En boutique");
    if (!_wcsicmp(value, L"mission") || !_wcsicmp(value, L"on_mission")) return translate(L"En mission");
    if (!_wcsicmp(value, L"car_driving")) return translate(L"🚗 Conduite");
    if (!_wcsicmp(value, L"aircraft")) return translate(L"✈️ Vol");
    if (!_wcsicmp(value, L"watercraft")) return translate(L"🚤 Navigation");
    if (!_wcsicmp(value, L"walking")) return translate(L"🚶 Exploration à pied");
    if (!_wcsicmp(value, L"interior")) return L"";
    return value;
}
static const wchar_t *short_foot_label(void) {
    static const wchar_t *labels[25] = {L"À pied",L"On foot",L"Zu Fuß",L"A pie",L"A piedi",L"A pé",L"Pieszo",L"Пешком",L"Пішки",L"徒歩",L"도보",L"步行",L"步行",L"Yaya",L"Te voet",L"Till fots",L"Til fods",L"Jalan",L"Pěšky",L"Gyalog",L"Pe jos",L"Đi bộ",L"سيرًا على الأقدام",L"पैदल",L"A pie"};
    static wchar_t result[100];
    swprintf_s(result, 100, L"🚶 %ls", labels[language_index >= 0 && language_index < 25 ? language_index : 1]);
    return result;
}
static const wchar_t *preferred_activity_label(const wchar_t *mode) {
    const wchar_t *vehicle = vehicle_type_label(mode);
    if (vehicle) return (prefs.flags & PREF_VEHICLE) ? vehicle : L"";
    if (is_foot_activity(mode)) return (prefs.flags & PREF_FOOT) ? short_foot_label() : L"";
    if (is_swimming_activity(mode)) return (prefs.flags & PREF_SWIMMING) ? activity_label(mode) : L"";
    return (prefs.flags & PREF_ACTIVITY) ? activity_label(mode) : L"";
}
static const wchar_t *localized_short_label(const wchar_t *const labels[25]) {
    return labels[language_index >= 0 && language_index < 25 ? language_index : 1];
}
static const wchar_t *car_short_label(void) {
    static const wchar_t *labels[25] = {L"En voiture",L"In car",L"Im Auto",L"En coche",L"In auto",L"De carro",L"Samochodem",L"В машине",L"У машині",L"車で移動",L"자동차로 이동",L"开车",L"開車",L"Arabada",L"In de auto",L"I bil",L"I bil",L"Autolla",L"Autóval",L"Cu mașina",L"Đi ô tô",L"بالسيارة",L"गाड़ी में",L"En auto"};
    static wchar_t result[100];
    swprintf_s(result, 100, L"🚗 %s", localized_short_label(labels));
    return result;
}
static const wchar_t *vehicle_short_label(void) {
    static const wchar_t *labels[25] = {L"En véhicule",L"In vehicle",L"Im Fahrzeug",L"En vehículo",L"Su un veicolo",L"Em veículo",L"W pojeździe",L"В транспорте",L"У транспорті",L"乗り物で移動",L"차량으로 이동",L"乘车",L"乘車",L"Araçta",L"In voertuig",L"I fordon",L"I køretøj",L"Ajoneuvossa",L"Ve vozidle",L"Járműben",L"În vehicul",L"Trong xe",L"في مركبة",L"वाहन में",L"En vehículo"};
    static wchar_t result[100];
    swprintf_s(result, 100, L"🚘 %ls", localized_short_label(labels));
    return result;
}
/* Keep long names readable across Discord's two text lines. Discord may
   still shorten them on narrow clients. */
static void split_long_title(wchar_t *details, size_t dc, wchar_t *state, size_t sc) {
    const size_t preferred = 34;
    if (wcslen(details) <= preferred) return;
    size_t cut = preferred;
    while (cut > 12 && !iswspace(details[cut])) --cut;
    if (cut <= 12) return;
    wchar_t tail[256], previous[256];
    wcsncpy_s(tail, 256, details + cut + 1, _TRUNCATE);
    wcsncpy_s(previous, 256, state, _TRUNCATE);
    details[cut] = 0;
    state[0] = 0;
    append_part(state, sc, tail, L" · ");
    append_part(state, sc, previous, L" · ");
}
static const wchar_t *menu_label(const wchar_t *page) {
    if (!_wcsicmp(page, L"map") || !_wcsicmp(page, L"world_map") || !_wcsicmp(page, L"map_menu")) return language_index == 0 ? L"Navigue sur la carte" : translate(L"Navigation sur la carte");
    if (!_wcsicmp(page, L"settings") || !_wcsicmp(page, L"options")) return translate(L"Dans les paramètres");
    if (!_wcsicmp(page, L"missions")) return translate(L"Consulte les missions");
    if (!_wcsicmp(page, L"inventory")) return translate(L"Consulte l’inventaire");
    if (!_wcsicmp(page, L"statistics") || !_wcsicmp(page, L"stats")) return translate(L"Consulte les statistiques");
    if (!_wcsicmp(page, L"main_menu")) return translate(L"Menu principal");
    return language_index == 0 ? L"Dans le menu" : translate(L"Dans les menus");
}
static int is_map_page(const wchar_t *page) {
    return !_wcsicmp(page, L"map") || !_wcsicmp(page, L"world_map") || !_wcsicmp(page, L"map_menu");
}
static const wchar_t *active_menu_page(const GameFeed *feed) {
    if (feed->health != FEED_READY) return NULL;
    if (feed->menu_page[0] && _wcsicmp(feed->menu_page, L"none") &&
        _wcsicmp(feed->menu_page, L"closed") && _wcsicmp(feed->menu_page, L"off") &&
        _wcsicmp(feed->menu_page, L"gameplay") && wcscmp(feed->menu_page, L"0"))
        return feed->menu_page;
    const wchar_t *mode = feed->activity;
    if (!_wcsicmp(mode, L"loading") || !_wcsicmp(mode, L"paused") || !_wcsicmp(mode, L"pause")) return L"pause_menu";
    if (!_wcsicmp(mode, L"menu") || !_wcsicmp(mode, L"main_menu") ||
        !_wcsicmp(mode, L"pause_menu") || is_map_page(mode)) return mode;
    return NULL;
}
typedef struct {
    wchar_t source[MAX_PATH];
    ULONGLONG updated;
    double x, y;
    int motion;
} MotionTracker;
static MotionTracker motion_tracker;
static int update_motion(MotionTracker *tracker, const GameFeed *feed, ULONGLONG now) {
    const ULONGLONG second = 10000000ULL;
    if (!feed->positioned || !feed->updated || !feed->source[0] ||
        now < feed->updated || now - feed->updated > 15 * second) {
        memset(tracker, 0, sizeof *tracker); return 0;
    }
    if (wcscmp(tracker->source, feed->source) || !tracker->updated ||
        feed->updated < tracker->updated || feed->updated - tracker->updated > 20 * second) {
        memset(tracker, 0, sizeof *tracker);
        wcscpy_s(tracker->source, MAX_PATH, feed->source);
        tracker->updated = feed->updated; tracker->x = feed->x; tracker->y = feed->y;
        return 0;
    }
    if (feed->updated != tracker->updated) {
        double dx = feed->x - tracker->x, dy = feed->y - tracker->y;
        double distance2 = dx * dx + dy * dy;
        tracker->motion = distance2 >= 4 ? 1 : distance2 < 0.25 ? -1 : 0;
        tracker->updated = feed->updated; tracker->x = feed->x; tracker->y = feed->y;
    }
    return tracker->motion;
}
static void display_clock(const wchar_t *clock, wchar_t *out, size_t cap) {
    int hour = -1, minute = -1;
    out[0] = 0;
    if (!clock[0]) return;
    if (swscanf_s(clock, L"%d:%d", &hour, &minute) == 2 &&
        hour >= 0 && hour <= 23 && minute >= 0 && minute <= 59 &&
        !wcsstr(clock, L"AM") && !wcsstr(clock, L"PM") &&
        !wcsstr(clock, L"am") && !wcsstr(clock, L"pm")) {
        const wchar_t *icon = hour >= 6 && hour < 8 ? L"🌅" :
            hour >= 8 && hour < 18 ? L"☀️" : hour >= 18 && hour < 21 ? L"🌇" : L"🌙";
        swprintf_s(out, cap, L"%ls %ls", icon, clock);
    } else wcsncpy_s(out, cap, clock, _TRUNCATE);
}
static void display_weather_clock_flags(const GameFeed *feed, const wchar_t *clock, wchar_t *out, size_t cap, unsigned flags) {
    out[0] = 0;
    int show_time = (flags & PREF_TIME) && clock[0];
    if (show_time) wcsncpy_s(out, cap, clock, _TRUNCATE);
    if (!(flags & PREF_WEATHER)) return;
    if (show_time) display_clock(clock, out, cap);
    if (feed->health != FEED_READY) return;
    const wchar_t *type = feed->weather_type;
    const wchar_t *icon = NULL;
    if (!_wcsicmp(type, L"Hurricane") || !_wcsicmp(type, L"Tropical storm")) icon = L"🌀";
    else if (!_wcsicmp(type, L"Thunder") || !_wcsicmp(type, L"Thunderstorm") || !_wcsicmp(type, L"Lightning")) icon = L"⛈️";
    else if (!_wcsicmp(type, L"Rainy") || !_wcsicmp(type, L"Heavy rain") || !_wcsicmp(type, L"Showers") || !_wcsicmp(type, L"Drizzle")) icon = L"🌧️";
    else if (!_wcsicmp(type, L"Foggy") || !_wcsicmp(type, L"Misty") || !_wcsicmp(type, L"Sandstorm")) icon = L"🌫️";
    else if (!_wcsicmp(type, L"Overcast") || !_wcsicmp(type, L"Cloudy") || !_wcsicmp(type, L"Hazy")) icon = L"🌥️";
    else if (!_wcsicmp(type, L"Partly cloudy")) icon = L"⛅";
    else if (!_wcsicmp(type, L"Hail")) icon = L"🌨️";
    if (!icon && (!_wcsicmp(type, L"Sunny") || !_wcsicmp(type, L"Clear skies"))) {
        if (show_time) return;
        wchar_t clock_label[120]; display_clock(clock, clock_label, 120);
        wchar_t *space = wcschr(clock_label, L' ');
        if (space) { *space = 0; wcsncpy_s(out, cap, clock_label, _TRUNCATE); }
        else wcsncpy_s(out, cap, L"☀️", _TRUNCATE);
        return;
    }
    if (icon) {
        if (show_time) swprintf_s(out, cap, L"%ls %ls", icon, clock);
        else wcsncpy_s(out, cap, icon, _TRUNCATE);
    }
}
static void display_weather_clock(const GameFeed *feed, const wchar_t *clock, wchar_t *out, size_t cap) {
    display_weather_clock_flags(feed, clock, out, cap, prefs.flags);
}
static int telemetry_number(const wchar_t *value, double max, double *out) {
    if (!value[0] || (value[0] < L'0' || value[0] > L'9')) return 0;
    wchar_t *end = NULL;
    double n = wcstod(value, &end);
    if (*end || !(n >= 0 && n <= max)) return 0;
    *out = n;
    return 1;
}
static void telemetry_labels(const GameFeed *feed, wchar_t *money, wchar_t *progress, wchar_t *speed) {
    money[0] = progress[0] = speed[0] = 0;
    if (feed->health != FEED_READY) return;
    double n;
    if (prefs.flags & PREF_MONEY) {
        const wchar_t *values[] = {feed->cash, feed->bank, feed->bag};
        const wchar_t *icons[] = {L"💵", L"🏦", L"💼"};
        for (int i = 0; i < 3; ++i) if (telemetry_number(values[i], 2147483647.0, &n) && n == (unsigned long)n) {
            wchar_t part[32]; swprintf_s(part, 32, L"%ls$%lu", icons[i], (unsigned long)n);
            append_part(money, 100, part, L" ");
        }
    }
    if ((prefs.flags & PREF_PROGRESS) && telemetry_number(feed->progress, 100.0, &n))
        swprintf_s(progress, 32, L"📊%.2f%%", n);
    if ((prefs.flags & PREF_SPEED) && vehicle_type_label(feed->activity) && telemetry_number(feed->speed, 1080.0, &n))
        swprintf_s(speed, 32, L"%.0f km/h", n);
}
static void identity_labels(const GameFeed *feed, const wchar_t *mode, wchar_t *character, wchar_t *model) {
    character[0] = model[0] = 0;
    if (feed->health != FEED_READY) return;
    const wchar_t *name = feed->character;
    if ((prefs.flags & PREF_CHARACTER_NAME) && (!_wcsicmp(name,L"Jason") || !_wcsicmp(name,L"Lucia") || !_wcsicmp(name,L"Lucía")))
        swprintf_s(character, 120, L"%ls %ls", language_index == 0 ? L"Joue avec" : translate(L"Incarne"), name);
    if ((prefs.flags & PREF_VEHICLE_MODEL) && vehicle_type_label(mode) && feed->vehicle_model[0] &&
        !generic_vehicle_name(feed->vehicle_model) && !vehicle_type_label(feed->vehicle_model))
        wcsncpy_s(model, 100, feed->vehicle_model, _TRUNCATE);
}
static void display_coordinates(const GameFeed *feed, wchar_t *out, size_t cap) {
    out[0] = 0;
    if (!feed->positioned) return;
    if (feed->has_z)
        swprintf_s(out, cap, L"X %.1f · Y %.1f · Z %.1f", feed->x, feed->y, feed->z);
    else swprintf_s(out, cap, L"X %.1f · Y %.1f", feed->x, feed->y);
}
static void limit_discord_line(wchar_t *text) {
    if (wcslen(text) <= 120) return;
    size_t end = 120;
    if (text[end - 1] >= 0xd800 && text[end - 1] <= 0xdbff) --end;
    text[end] = 0;
}
static void trim_area_name(wchar_t *name) {
    wchar_t *first = name;
    while (*first && iswspace(*first)) ++first;
    if (first != name) memmove(name, first, (wcslen(first) + 1) * sizeof(wchar_t));
    size_t n = wcslen(name);
    while (n && iswspace(name[n - 1])) name[--n] = 0;
}
static void first_area_part(wchar_t *name) {
    wchar_t *comma = wcschr(name, L',');
    if (comma) *comma = 0;
    trim_area_name(name);
}
static int area_is_street(const wchar_t *name) {
    static const wchar_t *suffixes[] = {L" St", L" Rd", L" Dr", L" Ave", L" Blvd", L" Ln", L" Way", L" Hwy", L" Ct"};
    size_t length = wcslen(name);
    for (size_t i = 0; i < sizeof suffixes / sizeof suffixes[0]; ++i) {
        size_t suffix = wcslen(suffixes[i]);
        if (length > suffix && !_wcsicmp(name + length - suffix, suffixes[i])) return 1;
    }
    return 0;
}
static void district_from_area(const wchar_t *area, const wchar_t *last_comma, wchar_t *district) {
    wchar_t city[100];
    wcsncpy_s(city, 100, last_comma + 1, _TRUNCATE);
    trim_area_name(city);
    const wchar_t *end = last_comma;
    do {
        const wchar_t *start = end;
        while (start > area && start[-1] != L',') --start;
        size_t count = (size_t)(end - start);
        if (count < 100) {
            wcsncpy_s(district, 100, start, count);
            trim_area_name(district);
            if (district[0] && _wcsicmp(district, city) && _wcsicmp(district, L"Leonida") && !area_is_street(district)) return;
        }
        if (start == area) break;
        end = start - 1;
    } while (end > area);
    district[0] = 0;
}
static const wchar_t *confirmed_special_label(const GameFeed *feed) {
    if (feed->health != FEED_READY || !feed->special_active || !(prefs.flags & PREF_ACTIVITY)) return L"";
    return special_activity_label(special_activity_index(feed->special_activity), language_index);
}
static void compose_automatic(const GameFeed *snapshot, const wchar_t *manual, wchar_t *details, size_t dc,
                            wchar_t *state, size_t sc, wchar_t *place_out) {
    presence_location[0] = 0;
    const GameFeed feed = *snapshot;
    if (game_found && started && feed.health != FEED_READY &&
        (feed.health == FEED_STALE || feed.health == FEED_MISSING ||
         (ULONGLONG)time(NULL) - started < 90)) {
        wcscpy_s(details, dc, translate(L"Chargement ou menu principal"));
        wcscpy_s(state, sc, translate(L"En attente du jeu"));
        place_out[0] = 0;
        return;
    }
    const wchar_t *open_page = active_menu_page(&feed);
    if (open_page) {
        place_out[0] = 0;
        if (!(prefs.flags & PREF_ACTIVITY)) {
            details[0] = 0; wcscpy_s(state, sc, translate(L"En jeu")); return;
        }
        /* A generic pause/menu signal does not identify a specific page.
           Keep the original combined loading/main-menu wording. */
        if (!_wcsicmp(open_page, L"main_menu") || !_wcsicmp(open_page, L"loading") || !_wcsicmp(open_page, L"menu") || !_wcsicmp(open_page, L"pause_menu")) {
            wcscpy_s(details, dc, translate(L"Chargement ou menu principal"));
            wcscpy_s(state, sc, translate(L"En attente du jeu"));
        } else {
            wcscpy_s(details, dc, menu_title(is_map_page(open_page)));
            wcscpy_s(state, sc, menu_label(open_page));
        }
        return;
    }
    FILETIME current_time; ULARGE_INTEGER current;
    GetSystemTimeAsFileTime(&current_time);
    current.LowPart = current_time.dwLowDateTime; current.HighPart = current_time.dwHighDateTime;
    int motion = update_motion(&motion_tracker, &feed, current.QuadPart);
    wchar_t region[100], city[100], district[100], street[100];
    wchar_t activity[100], character[100], vehicle[100], mission[100], clock[100], wanted[100];
    field(L"location", L"region", region, 100); field(L"location", L"city", city, 100);
    field(L"location", L"district", district, 100); field(L"location", L"street", street, 100);
    field(L"activity", L"mode", activity, 100); field(L"activity", L"character", character, 100);
    field(L"activity", L"vehicle", vehicle, 100); field(L"activity", L"mission", mission, 100);
    field(L"activity", L"clock", clock, 100); field(L"activity", L"wanted", wanted, 100);
    wchar_t *places[] = {region, city, district, street};
    const wchar_t *received[] = {feed.region, feed.city, feed.district, feed.street};
    for (int i = 0; i < 4; ++i)
        if (received[i][0]) wcsncpy_s(places[i], 100, received[i], _TRUNCATE);
    /* Providers may include a localized proximity prefix in a place name. */
    for (int i = 0; i < 4; ++i) {
        for (int lang = 0; lang < 25; ++lang) {
            const wchar_t *prefix = activity_translations[lang][28];
            size_t n = wcslen(prefix);
            if (n && !_wcsnicmp(places[i], prefix, n) && places[i][n] == L' ') {
                size_t skip = n + 1;
                while (places[i][skip] == L' ') ++skip;
                memmove(places[i], places[i] + skip, (wcslen(places[i] + skip) + 1) * sizeof(wchar_t));
                break;
            }
        }
    }
    details[0] = 0; state[0] = 0;
    place_out[0] = 0;
    /* Cache spatial lookups while the player remains at the same position. */
    static double last_x, last_y;
    static int have_position;
    static const Landmark *last_landmark, *last_area_landmark;
    static const wchar_t *last_area;
    if (feed.positioned && (!have_position || feed.x != last_x || feed.y != last_y)) {
        last_x = feed.x; last_y = feed.y; have_position = 1;
        last_landmark = nearest_landmark(feed.x, feed.y, 60);
        last_area = district_at(feed.x, feed.y);
        last_area_landmark = nearest_area_landmark(feed.x, feed.y, 100);
    }
    const Landmark *landmark = feed.positioned ? last_landmark : position_landmark();
    const wchar_t *broad_area = feed.positioned ? last_area : NULL;
    /* Public location uses broad areas only. A map point is not evidence
       that the player entered a building. */
    /* The bundled game module supplies coordinates, not city names.
       Polygon names are broad estimated areas, never street addresses. */
    if (!city[0] && !region[0] && broad_area) {
        if (!_wcsicmp(broad_area, L"Vice City") || !_wcsicmp(broad_area, L"Port Gellhorn"))
            wcsncpy_s(city, 100, broad_area, _TRUNCATE);
        else
            wcsncpy_s(region, 100, broad_area, _TRUNCATE);
    }
    /* Area metadata may repeat the city in several comma-separated parts. */
    const Landmark *area_landmark = feed.positioned ? last_area_landmark : landmark;
    if (area_landmark && area_landmark->area[0]) {
        const wchar_t *last_comma = wcsrchr(area_landmark->area, L',');
        if (last_comma) {
            if (!district[0]) district_from_area(area_landmark->area, last_comma, district);
            if (!city[0]) {
                ++last_comma; while (*last_comma == L' ') ++last_comma;
                wcsncpy_s(city, 100, last_comma, _TRUNCATE);
            }
        } else if (!city[0] && !region[0]) {
            wcsncpy_s(city, 100, area_landmark->area, _TRUNCATE);
        }
    }
    wchar_t *city_tail = wcsrchr(city, L',');
    if (city_tail) {
        if (!district[0]) district_from_area(city, city_tail, district);
        ++city_tail; while (*city_tail == L' ') ++city_tail;
        memmove(city, city_tail, (wcslen(city_tail) + 1) * sizeof(wchar_t));
    }
    trim_area_name(city);
    first_area_part(district);
    first_area_part(region);
    const wchar_t *state_name = feed.state[0] ? feed.state :
        (feed.positioned || city[0] || region[0] ? L"Leonida" : L"");
    const wchar_t *raw_activity = feed.activity[0] ? feed.activity : activity;
    int in_mission = feed.mission_active || feed.mission[0] || mission[0] ||
        !_wcsicmp(raw_activity, L"mission") || !_wcsicmp(raw_activity, L"on_mission");
    const wchar_t *m = (prefs.flags & PREF_MISSION) ? (feed.mission[0] ? feed.mission : mission) : L"";
    const wchar_t *special = m[0] ? L"" : confirmed_special_label(&feed);
    const int show_district = (prefs.flags & PREF_DISTRICT) != 0;
    const int show_city = (prefs.flags & PREF_CITY) != 0;
    const wchar_t *local_area = (in_mission || special[0]) && show_city && city[0] ? L"" : (district[0] ? district : region);
    const wchar_t *exact_place = L"";
    if (prefs.flags & PREF_PLACE) {
        if (feed.interior[0]) exact_place = feed.interior;
        else if (feed.venue[0]) exact_place = feed.venue;
        else if (feed.street[0]) exact_place = feed.street;
        else if (landmark && landmark->name[0]) exact_place = landmark->name;
        else if (feed.positioned) { const wchar_t *road = street_near(feed.x, feed.y, 15); if (road) exact_place = road; }
    }
    wchar_t areas[256] = L"";
    if (show_district && local_area[0] && _wcsicmp(local_area, city) && _wcsicmp(local_area, state_name) &&
        _wcsicmp(local_area, L"Leonida")) append_part(details, dc, local_area, L", ");
    if (show_city && city[0] && _wcsicmp(city, L"Leonida")) append_part(details, dc, city, L", ");
    if (!details[0] && show_city && show_district && !in_mission && manual[0] && _wcsicmp(manual, L"Leonida"))
        append_part(details, dc, manual, L", ");
    if (exact_place[0] && _wcsicmp(exact_place, details) && _wcsicmp(exact_place, city) && _wcsicmp(exact_place, district)) {
        wcscpy_s(areas, 256, details); details[0] = 0;
        append_part(details, dc, exact_place, L" · "); append_part(details, dc, areas, L" · ");
    }
    if (prefs.flags & (PREF_LOCATION | PREF_PLACE)) wcsncpy_s(place_out, 256, details, _TRUNCATE);
    const wchar_t *a = preferred_activity_label(raw_activity);
    /* Do not replace an unresolved mission title with a generic activity label. */
    if (!m[0] && (!_wcsicmp(raw_activity, L"mission") || !_wcsicmp(raw_activity, L"on_mission"))) a = L"";
    if (!_wcsicmp(a, translate(L"🚶 Exploration à pied"))) a = short_foot_label();
    else if (!_wcsicmp(a, translate(L"🚗 Conduite"))) a = car_short_label();
    else if (!_wcsicmp(a, translate(L"À bord d’un véhicule"))) a = vehicle_short_label();
    const wchar_t *cl = feed.clock[0] ? feed.clock : clock;
    const wchar_t *w = (prefs.flags & PREF_STARS) ? (feed.wanted[0] ? feed.wanted : wanted) : L"";
    wchar_t stars[7] = L"";
    if (w[0] >= L'1' && w[0] <= L'6' && !w[1]) {
        int count = w[0] - L'0';
        if (count >= 5) swprintf_s(stars, 7, L"%d★", count);
        else for (int i = 0; i < count; ++i) stars[i] = L'★';
        w = stars;
    } else w = L"";
    if (!_wcsicmp(a, translate(L"Chargement"))) {
        wcscpy_s(details, dc, a); wcscpy_s(state, sc, translate(L"Chargement du jeu")); return;
    }
    wchar_t location[256];
    wcscpy_s(location, 256, details);
    if (!(prefs.flags & (PREF_LOCATION | PREF_PLACE))) location[0] = 0;
    wcscpy_s(presence_location, 256, location);
    details[0] = 0;
    state[0] = 0;
    int location_activity = 0;
    if (m[0]) {
        wchar_t mission_label[160];
        swprintf_s(mission_label, 160, L"🎯 %ls", m);
        append_part(details, dc, mission_label, L" · ");
    } else if (special[0]) {
        append_part(details, dc, special, L" · ");
    } else if (location[0]) {
        /* Keep the city and state together on the first line. */
        append_part(details, dc, location, L" · ");
        location_activity = 1;
    } else {
        append_part(details, dc, a, L" · ");
    }
    if (location_activity) append_part(state, sc, a, L" · ");
    append_part(state, sc, w, L" · ");
    if (m[0] || special[0]) append_part(state, sc, location, L" · ");
    wchar_t time_label[120];
    display_weather_clock(&feed, cl, time_label, 120);
    append_part(state, sc, time_label, L" · ");
    if (prefs.flags & PREF_WEATHER) append_part(state, sc, feed.weather, L" · ");
    if (prefs.flags & PREF_SESSION) append_part(state, sc, feed.session, L" · ");
    wchar_t money[100], progress[32], speed[32];
    telemetry_labels(&feed, money, progress, speed);
    wchar_t character_label[120], model[100];
    identity_labels(&feed, raw_activity, character_label, model);
    /* Whole fields only: avoid cutting a displayed dollar amount or speed. The
       image tooltip carries the full set when the card's two lines are crowded. */
    const wchar_t *optional[] = {character_label, model, speed, progress, money};
    for (size_t i = 0; i < sizeof optional / sizeof optional[0]; ++i) if (optional[i][0]) {
        if (wcslen(state) + 3 + wcslen(optional[i]) <= 55) append_part(state, sc, optional[i], L" · ");
        else if (wcslen(details) + 3 + wcslen(optional[i]) <= 55 && !m[0] && !special[0]) append_part(details, dc, optional[i], L" · ");
        else if (!(prefs.flags & PREF_IMAGE) && wcslen(state) + 3 + wcslen(optional[i]) <= 120) append_part(state, sc, optional[i], L" · ");
    }
    if ((prefs.flags & PREF_ACTIVITY) && !state[0] && !a[0] && motion && !is_foot_activity(raw_activity) && !is_swimming_activity(raw_activity)) {
        wcscpy_s(state, sc, motion > 0 ? translate(L"En déplacement") : translate(L"Position stable"));
    }
    if (!state[0]) wcscpy_s(state, sc, translate(L"En jeu"));
    if (m[0] || special[0]) split_long_title(details, dc, state, sc);
    /* Use narrow spaces around separators in the automatic card. */
    wchar_t *lines[] = {details, state};
    for (int i = 0; i < 2; ++i) {
        wchar_t *p = lines[i];
        while ((p = wcsstr(p, L" · ")) != NULL) {
            p[0] = L'\u2009'; p[2] = L'\u2009'; p += 3;
        }
    }
    /* Discord limits each text field to 128 characters. */
    limit_discord_line(details); limit_discord_line(state);
}
typedef struct { const wchar_t *key, *value; } TemplatePart;
static void render_template(const wchar_t *pattern, const TemplatePart *parts, size_t count,
                            wchar_t *out, size_t cap) {
    wchar_t result[4096] = L""; size_t used = 0;
    for (const wchar_t *p = pattern; *p && used + 1 < 4096;) {
        const wchar_t *value = NULL; size_t skip = 0;
        if (*p == L'{') for (size_t i = 0; i < count; ++i) {
            size_t n = wcslen(parts[i].key);
            if (!wcsncmp(p + 1, parts[i].key, n) && p[n + 1] == L'}') {
                value = parts[i].value; skip = n + 2; break;
            }
        }
        if (value) {
            for (; *value && used + 1 < 4096; ++value) result[used++] = *value;
            p += skip;
        } else result[used++] = *p++;
    }
    result[used] = 0;
    wchar_t cleaned[121]; clean_text(result, cleaned, 120);
    wcsncpy_s(out, cap, cleaned, _TRUNCATE);
}
static void compose_snapshot(const GameFeed *snapshot, const wchar_t *manual, wchar_t *details, size_t dc,
                            wchar_t *state, size_t sc) {
    wchar_t location[256] = L"";
    compose_automatic(snapshot, manual, details, dc, state, sc, location);
    if (active_menu_page(snapshot) || (game_found && started && snapshot->health != FEED_READY)) return;
    if (prefs.line2[0] || prefs.line3[0]) {
        const GameFeed feed = *snapshot;
        wchar_t activity[100], character[100], vehicle[100], mission[100], clock[100], stars[7] = L"", time_text[120], coordinates[100];
        field(L"activity", L"mode", activity, 100); field(L"activity", L"character", character, 100);
        field(L"activity", L"vehicle", vehicle, 100); field(L"activity", L"mission", mission, 100);
        field(L"activity", L"clock", clock, 100);
        const wchar_t *wanted = feed.wanted;
        wchar_t wanted_config[100]; field(L"activity", L"wanted", wanted_config, 100);
        if (!wanted[0]) wanted = wanted_config;
        if (wanted[0] >= L'1' && wanted[0] <= L'6' && !wanted[1]) {
            for (int i = 0; i < wanted[0] - L'0'; ++i) stars[i] = L'★';
        } else if (wcscmp(wanted, L"0")) wcsncpy_s(stars, 7, wanted, _TRUNCATE);
        const wchar_t *raw_clock = feed.clock[0] ? feed.clock : clock;
        wchar_t weather_text[120];
        display_weather_clock_flags(&feed, raw_clock, weather_text, 120, prefs.flags & ~PREF_TIME);
        if (!weather_text[0] && (prefs.flags & PREF_WEATHER)) wcsncpy_s(weather_text, 120, feed.weather, _TRUNCATE);
        if (wcsstr(prefs.line2, L"{weather}") || wcsstr(prefs.line3, L"{weather}"))
            wcsncpy_s(time_text, 120, raw_clock, _TRUNCATE);
        else display_weather_clock(&feed, raw_clock, time_text, 120);
        wchar_t money[100], progress[32], speed[32];
        telemetry_labels(&feed, money, progress, speed);
        display_coordinates(&feed, coordinates, 100);
        wchar_t original_details[256], original_state[256];
        wcscpy_s(original_details, 256, details); wcscpy_s(original_state, 256, state);
        const wchar_t *vehicle_type = vehicle_type_label(feed.activity[0] ? feed.activity : activity);
        const wchar_t *special = (prefs.flags & PREF_MISSION) && (feed.mission[0] || mission[0]) ? L"" : confirmed_special_label(&feed);
        TemplatePart parts[] = {
            {L"details", original_details}, {L"state", original_state},
            {L"location", location}, {L"coordinates", prefs.flags & PREF_LOCATION ? coordinates : L""},
            {L"activity", special[0] ? special : preferred_activity_label(feed.activity[0] ? feed.activity : activity)},
            {L"character", prefs.flags & PREF_CHARACTER_NAME ? (feed.character[0] ? feed.character : character) : L""},
            {L"vehicle", (prefs.flags & PREF_VEHICLE) && vehicle_type ? vehicle_type : L""},
            {L"model", (prefs.flags & PREF_VEHICLE_MODEL) && vehicle_type && feed.vehicle_model[0] && !generic_vehicle_name(feed.vehicle_model) && !vehicle_type_label(feed.vehicle_model) ? feed.vehicle_model : L""},
            {L"mission", prefs.flags & PREF_MISSION ? (feed.mission[0] ? feed.mission : mission) : L""},
            {L"stars", prefs.flags & PREF_STARS ? stars : L""}, {L"time", prefs.flags & PREF_TIME ? time_text : L""},
            {L"weather", weather_text},
            {L"session", prefs.flags & PREF_SESSION ? feed.session : L""},
            {L"money", money}, {L"progress", progress}, {L"speed", speed}
        };
        if (prefs.line2[0]) render_template(prefs.line2, parts, sizeof parts / sizeof parts[0], details, dc);
        if (prefs.line3[0]) render_template(prefs.line3, parts, sizeof parts / sizeof parts[0], state, sc);
        if (!state[0]) wcscpy_s(state, sc, translate(L"En jeu"));
    }
    if (prefs.prefix[0]) {
        wchar_t original[256];
        wcsncpy_s(original, 256, details, _TRUNCATE); details[0] = 0;
        append_part(details, dc, prefs.prefix, L" · ");
        append_part(details, dc, original, L" · ");
        limit_discord_line(details);
    }
    if (!details[0]) wcscpy_s(details, dc, L"Grand Theft Auto VI");
}
static void compose_display(const wchar_t *manual, wchar_t *details, size_t dc, wchar_t *state, size_t sc) {
    GameFeed snapshot;
    load_game_feed(&snapshot);
    compose_snapshot(&snapshot, manual, details, dc, state, sc);
}
static void clear_presence(void) {
    char reply[8192], json[180];
    if (pipe != INVALID_HANDLE_VALUE) {
        snprintf(json, sizeof json, "{\"cmd\":\"SET_ACTIVITY\",\"args\":{\"pid\":%lu,\"activity\":null},\"nonce\":\"clear\"}", GetCurrentProcessId());
        frame(1, json, reply, sizeof reply);
    }
    disconnect(); started = 0; discord_retry_at = 0; discord_failures = discord_rate_failures = 0;
}
static void update_presence_language(const GameFeed *feed, int game_active) {
    if (_wcsicmp(selected_language, L"auto")) { language_source = L"manual"; return; }
    const wchar_t *code = L"auto";
    language_source = L"windows";
    if (game_active && feed->health == FEED_READY && feed->language[0]) {
        for (size_t i=0; i<sizeof language_codes / sizeof language_codes[0]; ++i)
            if (!_wcsicmp(feed->language, language_codes[i])) { code = language_codes[i]; language_source = L"game"; break; }
    }
    int previous_language = language_index;
    select_language(code);
    if (previous_language != language_index) language_dirty = 1;
}
/* Only timing and counters, opt-in for one diagnostic session. */
static void timing_event(const char *event, ULONGLONG start) {
    static int enabled = -1;
    static unsigned records;
    if (enabled < 0) enabled = GetEnvironmentVariableW(L"PRESENCE_TIMING", NULL, 0) > 0;
    if (!enabled || records >= 500) return;
    wchar_t path[MAX_PATH];
    DWORD n = GetTempPathW(MAX_PATH, path);
    if (!n || n >= MAX_PATH - 40) return;
    wcscat_s(path, MAX_PATH, L"DiscordPresence-timing.log");
    FILE *f = NULL;
    if (!_wfopen_s(&f, path, records ? L"ab" : L"wb") && f) {
        SYSTEMTIME t; GetLocalTime(&t);
        fprintf(f, "%02u:%02u:%02u.%03u %s %llu ms\n", t.wHour, t.wMinute, t.wSecond, t.wMilliseconds, event, GetTickCount64() - start);
        fclose(f); ++records;
    }
}
static int same_except_clock(const wchar_t *a, const wchar_t *b, const wchar_t *old_time, const wchar_t *new_time) {
    if (!old_time[0] || !new_time[0] || !wcscmp(old_time, new_time)) return 0;
    const wchar_t *x = wcsstr(a, old_time), *y = wcsstr(b, new_time);
    return x && y && x-a == y-b && !wcsncmp(a,b,x-a) && !wcscmp(x+wcslen(old_time),y+wcslen(new_time));
}
/* Some loaders suspend script ticks when another window hides the game. Keep
   the last observed activity for that process until it resumes reporting. */
static void retain_background_feed(GameFeed *feed, DWORD pid, int foreground) {
    static DWORD previous_pid;
    static GameFeed previous;
    if (previous_pid != pid || !pid) {
        memset(&previous, 0, sizeof previous);
        previous_pid = pid;
    }
    if (feed->health == FEED_READY && pid) {
        previous = *feed;
    } else if (pid && !foreground && previous.health == FEED_READY &&
               (feed->health == FEED_STALE || feed->health == FEED_MISSING)) {
        *feed = previous;
    }
}
static void tick(void) {
    wchar_t id[64], place[128];
    int executable_found = game_running_cached();
    GetWindowTextW(id_box, id, 64);
    GetWindowTextW(location_box, place, 128);
    if (!valid_id(id)) { clear_presence(); SetWindowTextW(status, L"Renseigne un Application ID Discord valide."); return; }
    int was_running = game_found;
    game_found = executable_found;
    if (game_exit_detected(was_running, game_found)) {
        clear_presence();
    }
    GameFeed portrait_feed = {0};
    if (game_found) load_game_feed(&portrait_feed);
    DWORD foreground_pid = 0;
    GetWindowThreadProcessId(GetForegroundWindow(), &foreground_pid);
    retain_background_feed(&portrait_feed, game_found ? game_pid : 0,
                           foreground_pid == game_pid);
    /* Explicit choices take priority. Auto follows the game when a fresh
       supported feed supplies a recognized language; otherwise use Windows. */
    if (!_wcsicmp(selected_language, L"auto")) {
        update_presence_language(&portrait_feed, game_found);
    } else language_source = L"manual";
    if (!game_found) {
        clear_presence(); SetWindowTextW(status, L"En attente de la fenêtre du jeu."); return;
    }
    if (pipe != INVALID_HANDLE_VALUE && wcscmp(id, connected_id)) clear_presence();
    if (!started) started = (ULONGLONG)time(NULL);
    if (GetTickCount64() < discord_retry_at) return;
    if (pipe == INVALID_HANDLE_VALUE && !connect_discord(id)) {
        discord_retry_at = GetTickCount64() + 1000;
        SetWindowTextW(status, L"Discord indisponible ou Application ID refusé."); return;
    }
    ULONGLONG now = GetTickCount64();
    wchar_t details[256], state[256];

    /* Restore the startup and menu presentation used before the MSI migration.
       The composer handles missing and stale feeds and clears old locations. */
    compose_snapshot(&portrait_feed, place, details, 256, state, 256);
    wchar_t core_details[256], core_state[256];
    if (prefs.flags & (PREF_MONEY | PREF_PROGRESS | PREF_SPEED)) {
        GameFeed core = portrait_feed;
        core.cash[0] = core.bank[0] = core.bag[0] = core.progress[0] = core.speed[0] = 0;
        compose_snapshot(&core, place, core_details, 256, core_state, 256);
    } else { wcscpy_s(core_details, 256, details); wcscpy_s(core_state, 256, state); }
    wchar_t configured[100] = L"";
    const wchar_t *menu_page = active_menu_page(&portrait_feed);
    if (portrait_feed.health != FEED_READY) menu_page = L"loading";
    /* A paused script may stop refreshing the feed. Its expiry changes the
       internal page but not the card. Compare the rendered text for subpages. */
    const wchar_t *menu_key = menu_page ? L"menu" : L"";
    const wchar_t *character = menu_page ? L"" : portrait_feed.character;
    wchar_t optional_data[160] = L"";
    if (!menu_page) {
        wchar_t money[100], progress[32], speed[32];
        telemetry_labels(&portrait_feed, money, progress, speed);
        wchar_t character_label[120], model[100];
        identity_labels(&portrait_feed, portrait_feed.activity, character_label, model);
        append_part(optional_data, 160, character_label, L" · ");
        append_part(optional_data, 160, model, L" · ");
        append_part(optional_data, 160, money, L" · ");
        append_part(optional_data, 160, progress, L" · ");
        append_part(optional_data, 160, speed, L" · ");
    }
    if (!character[0] && !menu_page) {
        field(L"activity", L"character", configured, 100);
        character = configured;
    }
    int menu_changed = wcscmp(menu_key, last_menu) != 0;
    int changed = wcscmp(details, last_details) || wcscmp(state, last_state) ||
        wcscmp(character, last_character) || wcscmp(presence_location, last_location) ||
        prefs.flags != last_flags || menu_changed || wcscmp(optional_data, last_optional_data);
    int clock_only = changed && !menu_changed && !language_dirty && prefs.flags == last_flags &&
        !wcscmp(character, last_character) && !wcscmp(core_details, last_core_details) &&
        !wcscmp(presence_location, last_location) &&
        (!wcscmp(last_core_state, core_state) || same_except_clock(last_core_state, core_state, last_clock, portrait_feed.clock));
    if (clock_only && sent && now - sent < 5000) return;
    int priority = menu_changed || (changed && !clock_only) || language_dirty || !sent;
    if (presence_update_due(now, sent, changed, priority, language_dirty) &&
        activity_budget_available(now, priority)) {
        timing_event(menu_changed ? "menu-change" : clock_only ? "clock" : changed ? "activity" : "refresh", now);
        char location[2048], state8[2048], json[6000], reply[8192] = {};
        char asset[2200], hover[600];
        wchar_t hover_text[121];
        clean_text(presence_location[0] ? presence_location : L"GTA VI", hover_text, 120);
        if (!menu_page) {
            wchar_t money[100], progress[32], speed[32];
            telemetry_labels(&portrait_feed, money, progress, speed);
            wchar_t character_label[120], model[100];
            identity_labels(&portrait_feed, portrait_feed.activity, character_label, model);
            append_part(hover_text, 121, character_label, L" · ");
            append_part(hover_text, 121, model, L" · ");
            append_part(hover_text, 121, money, L" · ");
            append_part(hover_text, 121, progress, L" · ");
            append_part(hover_text, 121, speed, L" · ");
        }
        if (!json_text(hover_text, hover, sizeof hover)) wcscpy_s(hover_text, 121, L"GTA VI");
        if (!json_text(hover_text, hover, sizeof hover)) strcpy_s(hover, sizeof hover, "GTA VI");
        const char *portrait = "", *portrait_name = "";
        if ((prefs.flags & PREF_CHARACTER) && !_wcsicmp(character, L"Jason")) { portrait = "jason"; portrait_name = "Jason"; }
        else if ((prefs.flags & PREF_CHARACTER) && (!_wcsicmp(character, L"Lucia") || !_wcsicmp(character, L"Lucía"))) {
            portrait = "lucia"; portrait_name = "Lucia";
        }
        const char *art_base = "https://raw.githubusercontent.com/smqIz/Rich-Presence-Discord---Only-Vodka-Launcher/cddc4f40471e82cb54f78aed765728730fd260d1/art/";
        if (*portrait)
            snprintf(asset, sizeof asset, ",\"assets\":{\"large_image\":\"%sgta-vi.png\",\"large_text\":\"%s\",\"small_image\":\"%s%s.png\",\"small_text\":\"%s\"}", art_base, hover, art_base, portrait, portrait_name);
        else
            snprintf(asset, sizeof asset, ",\"assets\":{\"large_image\":\"%sgta-vi.png\",\"large_text\":\"%s\"}", art_base, hover);
        if (!(prefs.flags & PREF_IMAGE)) asset[0] = 0;
        char timer[64] = "", button[256] = "";
        if (prefs.flags & PREF_TIMER) snprintf(timer, sizeof timer, ",\"timestamps\":{\"start\":%llu}", started);
        if (prefs.flags & PREF_BUTTON) snprintf(button, sizeof button,
            ",\"buttons\":[{\"label\":\"GTA VI Discord Presence\",\"url\":\"https://github.com/smqIz/Rich-Presence-Discord---Only-Vodka-Launcher/releases/latest\"}]");
        if (optional_assets_rejected) asset[0] = button[0] = 0;
        if (!json_text(details, location, sizeof location) || !json_text(state, state8, sizeof state8)) return;
        snprintf(json, sizeof json,
            "{\"cmd\":\"SET_ACTIVITY\",\"args\":{\"pid\":%lu,\"activity\":{\"details\":\"%s\",\"state\":\"%s\"%s%s%s}},\"nonce\":\"%llu\"}",
            GetCurrentProcessId(), location, state8, timer, asset, button, now);
        record_activity_attempt(now);
        int accepted = frame(1, json, reply, sizeof reply) && !strstr(reply, "\"ERROR\"");
        int limited = rpc_rate_limited(reply);
        if (!accepted && !limited && pipe != INVALID_HANDLE_VALUE && strstr(reply, "\"ERROR\"") && !optional_assets_rejected &&
            activity_budget_available(GetTickCount64(), 1)) {
            /* Keep the activity usable if Discord rejects optional assets or buttons. */
            optional_assets_rejected = 1;
            snprintf(json, sizeof json,
                "{\"cmd\":\"SET_ACTIVITY\",\"args\":{\"pid\":%lu,\"activity\":{\"details\":\"%s\",\"state\":\"%s\"%s}},\"nonce\":\"%llu\"}",
                GetCurrentProcessId(), location, state8, timer, now);
            record_activity_attempt(GetTickCount64());
            accepted = frame(1, json, reply, sizeof reply) && !strstr(reply, "\"ERROR\"");
            limited = rpc_rate_limited(reply);
        }
        timing_event(accepted ? "ack" : limited ? "limited" : "failed", now);
        if (!accepted && limited) {
            /* Keep the connection and retry the newest card after Discord's limit. */
            if (discord_rate_failures < 4) ++discord_rate_failures;
            discord_retry_at = GetTickCount64() + rpc_retry_delay(reply, discord_rate_failures);
            SetWindowTextW(status, L"Discord limite les mises à jour. Nouvelle tentative automatique.");
            return;
        }
        if (!accepted) {
            if (discord_failures < 4) ++discord_failures;
            discord_retry_at = GetTickCount64() + (1000ULL << (discord_failures - 1));
            disconnect(); SetWindowTextW(status, L"Erreur Discord. Nouvelle tentative automatique."); return;
        }
        discord_failures = 0; discord_rate_failures = 0; discord_retry_at = 0;
        /* Measure the interval from the acknowledgement, even if IPC was slow. */
        sent = GetTickCount64(); language_dirty = 0;
        wcsncpy_s(last_clock, 100, portrait_feed.clock, _TRUNCATE);
        wcscpy_s(last_details, 256, details); wcscpy_s(last_state, 256, state);
        wcscpy_s(last_core_details, 256, core_details); wcscpy_s(last_core_state, 256, core_state);
        wcscpy_s(last_optional_data, 160, optional_data);
        wcscpy_s(last_location, 256, presence_location);
        wcsncpy_s(last_character, 100, character, _TRUNCATE); last_flags = prefs.flags;
        wcsncpy_s(last_menu, 100, menu_key, _TRUNCATE);
    }
    SetWindowTextW(status, L"Présence Discord active.");
}
static HWND control(const wchar_t *cls, const wchar_t *text, DWORD style,
                    int x, int y, int w, int h, int id) {
    HWND c = CreateWindowExW(0, cls, text, WS_CHILD | WS_VISIBLE | style,
        x, y, w, h, app, (HMENU)(INT_PTR)id, GetModuleHandleW(NULL), NULL);
    SendMessageW(c, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
    return c;
}
static void save_settings(void) {
    wchar_t id[64], title[256], place[128];
    GetWindowTextW(id_box, id, 64);
    GetWindowTextW(title_box, title, 256);
    GetWindowTextW(location_box, place, 128);
    if (!valid_id(id) || !title[0]) { SetWindowTextW(status, L"Vérifie l’identifiant et le titre du jeu."); return; }
    /* New INI files use UTF-16 so Windows profile APIs preserve accents. */
    HANDLE file = CreateFileW(config, GENERIC_WRITE, FILE_SHARE_READ, NULL, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, NULL);
    if (file != INVALID_HANDLE_VALUE) {
        const WORD bom = 0xfeff; DWORD written;
        WriteFile(file, &bom, sizeof bom, &written, NULL);
        CloseHandle(file);
    }
    if (!WritePrivateProfileStringW(L"app", L"client_id", id, config) ||
        !WritePrivateProfileStringW(L"app", L"window_title", title, config) ||
        !WritePrivateProfileStringW(L"app", L"location", place, config)) {
        SetWindowTextW(status, L"Impossible d’enregistrer la configuration."); return;
    }
    sent = 0; tick();
}
#include "details_editor.h"
static LRESULT CALLBACK window_proc(HWND w, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CREATE: {
        app = w;
        wchar_t id[64], title[256], place[128];
        wcscpy_s(id, 64, PRESENCE_DEFAULT_ID);
        GetPrivateProfileStringW(L"app", L"window_title", L"Grand Theft Auto VI", title, 256, config);
        GetPrivateProfileStringW(L"app", L"location", L"", place, 128, config);
        control(L"STATIC", L"Application ID Discord", 0, 20, 20, 370, 20, 0);
        id_box = control(L"EDIT", id, WS_BORDER | ES_AUTOHSCROLL, 20, 42, 390, 25, 1);
        control(L"STATIC", L"Titre de la fenêtre du jeu", 0, 20, 80, 370, 20, 0);
        title_box = control(L"EDIT", title, WS_BORDER | ES_AUTOHSCROLL, 20, 102, 390, 25, 2);
        control(L"STATIC", L"Lieu affiché (facultatif, saisie manuelle)", 0, 20, 140, 390, 20, 0);
        location_box = control(L"EDIT", place, WS_BORDER | ES_AUTOHSCROLL, 20, 162, 390, 25, 3);
        control(L"BUTTON", L"Enregistrer", BS_PUSHBUTTON, 20, 201, 110, 30, 4);
        control(L"BUTTON", L"Quitter", BS_PUSHBUTTON, 140, 201, 90, 30, 5);
        control(L"BUTTON", L"Tester Discord", BS_PUSHBUTTON, 240, 201, 130, 30, 6);
        control(L"BUTTON", L"Modifier les détails", BS_PUSHBUTTON, 20, 241, 150, 30, 7);
        status = control(L"STATIC", L"Initialisation…", 0, 20, 282, 400, 40, 0);
        SetTimer(w, 1, 1000, NULL); return 0;
    }
    case WM_COMMAND:
        if (LOWORD(wp) == 4) save_settings();
        if (LOWORD(wp) == 5) DestroyWindow(w);
        if (LOWORD(wp) == 7) edit_details();
        return 0;
    case WM_TIMER: if (wp == 1) tick(); return 0;
    case WM_DESTROY: KillTimer(w, 1); clear_presence(); PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(w, msg, wp, lp);
}
static int initialize_paths(void) {
    DWORD n = GetModuleFileNameW(NULL, config, MAX_PATH);
    if (!n || n >= MAX_PATH) return 0;
    wchar_t *slash = wcsrchr(config, L'\\');
    if (!slash || (size_t)(slash - config) + 22 >= MAX_PATH) return 0;
    wcscpy_s(slash + 1, MAX_PATH - (slash + 1 - config), L"presence-desktop.ini");
    wcscpy_s(data_file, MAX_PATH, config);
    wchar_t *data_slash = wcsrchr(data_file, L'\\');
    wcscpy_s(data_slash + 1, MAX_PATH - (data_slash + 1 - data_file), L"presence-data.ini");
    wcscpy_s(position_file, MAX_PATH, config);
    wchar_t *position_slash = wcsrchr(position_file, L'\\');
    wcscpy_s(position_slash + 1, MAX_PATH - (position_slash + 1 - position_file), L"presence-position.ini");
    initialize_preferences();
    wchar_t langpath[MAX_PATH], lang[32] = L"auto";
    wcscpy_s(langpath, MAX_PATH, config);
    wchar_t *ls = wcsrchr(langpath, 92);
    if (ls) { wcscpy_s(ls+1, MAX_PATH-(ls+1-langpath), L"language.txt"); FILE *lf = NULL; if (!_wfopen_s(&lf, langpath, L"rt") && lf) { char tmp[32]={}; if (fgets(tmp,32,lf)) MultiByteToWideChar(CP_UTF8,0,tmp,-1,lang,32); fclose(lf); } }
    wcscpy_s(selected_language, 32, lang);
    select_language(lang);
    return 1;
}
int WINAPI wWinMain(HINSTANCE instance, HINSTANCE previous, PWSTR args, int show) {
    (void)previous;
    if (wcsstr(args, L"--self-test")) {
        char escaped[64];
        wchar_t joined[32] = L"";
        append_part(joined, 32, L"Driving", L" · ");
        append_part(joined, 32, L"Jason", L" · ");
        return !(valid_id(L"123456789012345678") && !valid_id(L"12x") &&
                 contains_title(L"Grand Theft Auto VI", L"auto vi") &&
                 !contains_title(L"Other game", L"auto vi") &&
                 json_text(L"a\"b", escaped, sizeof escaped) &&
                 strcmp(escaped, "a\\\"b") == 0 &&
                 wcscmp(joined, L"Driving · Jason") == 0);
    }
    if (!initialize_paths()) return 1;
    WNDCLASSW cls = {0};
    cls.lpfnWndProc = window_proc; cls.hInstance = instance;
    cls.lpszClassName = L"DiscordPresenceDesktop"; cls.hCursor = LoadCursorW(NULL, IDC_ARROW);
    cls.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    if (!RegisterClassW(&cls)) return 1;
    app = CreateWindowW(cls.lpszClassName, L"Discord Presence", WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU,
                        CW_USEDEFAULT, CW_USEDEFAULT, 450, 375, NULL, NULL, instance, NULL);
    if (!app) return 1;
    ShowWindow(app, show); UpdateWindow(app);
    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0) > 0) { if (details_window && IsDialogMessageW(details_window, &msg)) continue; TranslateMessage(&msg); DispatchMessageW(&msg); }
    return (int)msg.wParam;
}
