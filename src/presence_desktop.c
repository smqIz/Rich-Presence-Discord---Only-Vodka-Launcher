/* Standalone Windows Discord presence. No game code is loaded. */
#define UNICODE
#define _UNICODE
#include <windows.h>
#include <shellapi.h>
#include <stdio.h>
#include <wchar.h>
#include <wctype.h>
#include <string.h>
#include <time.h>

static HWND app, id_box, title_box, location_box, status;
static wchar_t config[MAX_PATH];
static wchar_t data_file[MAX_PATH];
static HANDLE pipe = INVALID_HANDLE_VALUE;
static ULONGLONG started, sent;
static ULONGLONG preview_until;
static wchar_t connected_id[64];
static wchar_t last_details[256], last_state[256];
static int game_found;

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

static BOOL CALLBACK find_window(HWND w, LPARAM arg) {
    wchar_t title[512];
    if (w == app || !IsWindowVisible(w) || !GetWindowTextW(w, title, 512)) return TRUE;
    if (contains_title(title, (const wchar_t *)arg)) { game_found = 1; return FALSE; }
    return TRUE;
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
static int frame(DWORD op, const char *json, char *reply, DWORD capacity) {
    DWORD header[2] = {op, (DWORD)strlen(json)};
    if (!write_all(header, 8) || !write_all(json, header[1]) || !read_all(header, 8)) return 0;
    if (header[0] != 1 || header[1] >= capacity) return 0;
    if (!read_all(reply, header[1])) return 0;
    reply[header[1]] = 0;
    return 1;
}
static void disconnect(void) {
    if (pipe != INVALID_HANDLE_VALUE) CloseHandle(pipe);
    pipe = INVALID_HANDLE_VALUE; connected_id[0] = 0; sent = 0;
    last_details[0] = 0; last_state[0] = 0;
}
static int connect_discord(const wchar_t *id) {
    wchar_t name[80];
    char json[128], reply[8192];
    for (int i = 0; i < 10; ++i) {
        swprintf_s(name, 80, L"\\\\?\\pipe\\discord-ipc-%d", i);
        pipe = CreateFileW(name, GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING, FILE_FLAG_OVERLAPPED, NULL);
        if (pipe != INVALID_HANDLE_VALUE) break;
    }
    if (pipe == INVALID_HANDLE_VALUE) return 0;
    char id8[64];
    WideCharToMultiByte(CP_UTF8, 0, id, -1, id8, sizeof id8, NULL, NULL);
    snprintf(json, sizeof json, "{\"v\":1,\"client_id\":\"%s\"}", id8);
    if (!frame(0, json, reply, sizeof reply) || !strstr(reply, "\"READY\"")) {
        disconnect(); return 0;
    }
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
static void compose_display(const wchar_t *manual, wchar_t *details, size_t dc,
                            wchar_t *state, size_t sc) {
    wchar_t region[100], city[100], district[100], street[100], venue[100], interior[100];
    wchar_t activity[100], character[100], vehicle[100], mission[100], clock[100], wanted[100];
    field(L"location", L"region", region, 100); field(L"location", L"city", city, 100);
    field(L"location", L"district", district, 100); field(L"location", L"street", street, 100);
    field(L"location", L"venue", venue, 100); field(L"location", L"interior", interior, 100);
    field(L"activity", L"mode", activity, 100); field(L"activity", L"character", character, 100);
    field(L"activity", L"vehicle", vehicle, 100); field(L"activity", L"mission", mission, 100);
    field(L"activity", L"clock", clock, 100); field(L"activity", L"wanted", wanted, 100);
    const wchar_t *place = interior[0] ? interior : venue[0] ? venue : street[0] ? street :
        district[0] ? district : city[0] ? city : region[0] ? region : manual;
    details[0] = 0; state[0] = 0;
    append_part(details, dc, place[0] ? place : L"Exploration de Leonida", L" · ");
    if (city[0] && wcscmp(place, city)) append_part(details, dc, city, L" · ");
    else if (district[0] && wcscmp(place, district)) append_part(details, dc, district, L" · ");
    append_part(state, sc, mission[0] ? mission : activity, L" · ");
    append_part(state, sc, character, L" · ");
    append_part(state, sc, vehicle, L" · ");
    append_part(state, sc, clock, L" · ");
    append_part(state, sc, wanted, L" · ");
    if (!state[0]) wcscpy_s(state, sc, L"En jeu");
    /* Discord limits each text field to 128 characters. */
    if (wcslen(details) > 120) details[120] = 0;
    if (wcslen(state) > 120) state[120] = 0;
}
static void clear_presence(void) {
    char reply[8192], json[180];
    if (pipe != INVALID_HANDLE_VALUE) {
        snprintf(json, sizeof json, "{\"cmd\":\"SET_ACTIVITY\",\"args\":{\"pid\":%lu,\"activity\":null},\"nonce\":\"clear\"}", GetCurrentProcessId());
        frame(1, json, reply, sizeof reply);
    }
    disconnect(); started = 0;
}
static void tick(void) {
    wchar_t id[64], title[256], place[128];
    GetWindowTextW(id_box, id, 64); GetWindowTextW(title_box, title, 256);
    GetWindowTextW(location_box, place, 128);
    if (!valid_id(id)) { clear_presence(); SetWindowTextW(status, L"Renseigne un Application ID Discord valide."); return; }
    game_found = 0; EnumWindows(find_window, (LPARAM)title);
    if (!game_found && GetTickCount64() >= preview_until) {
        clear_presence(); SetWindowTextW(status, L"En attente de la fenêtre du jeu."); return;
    }
    if (!started) started = (ULONGLONG)time(NULL);
    if (pipe != INVALID_HANDLE_VALUE && wcscmp(id, connected_id)) clear_presence();
    if (pipe == INVALID_HANDLE_VALUE && !connect_discord(id)) {
        SetWindowTextW(status, L"Discord indisponible ou Application ID refusé."); return;
    }
    ULONGLONG now = GetTickCount64();
    wchar_t details[256], state[256];
    compose_display(place, details, 256, state, 256);
    if (!sent || now - sent >= 15000 ||
        (now - sent >= 5000 && (wcscmp(details, last_details) || wcscmp(state, last_state)))) {
        char location[2048], state8[2048], json[5000], reply[8192];
        if (!json_text(details, location, sizeof location) || !json_text(state, state8, sizeof state8)) return;
        snprintf(json, sizeof json,
            "{\"cmd\":\"SET_ACTIVITY\",\"args\":{\"pid\":%lu,\"activity\":{\"details\":\"%s\",\"state\":\"%s\",\"timestamps\":{\"start\":%llu}}},\"nonce\":\"%llu\"}",
            GetCurrentProcessId(), location, state8, started, now);
        if (!frame(1, json, reply, sizeof reply) || strstr(reply, "\"ERROR\"")) {
            disconnect(); SetWindowTextW(status, L"Erreur Discord. Nouvelle tentative automatique."); return;
        }
        sent = now;
        wcscpy_s(last_details, 256, details); wcscpy_s(last_state, 256, state);
    }
    SetWindowTextW(status, game_found ? L"Présence Discord active." : L"Aperçu Discord actif pendant 60 secondes.");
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
    GetWindowTextW(id_box, id, 64); GetWindowTextW(title_box, title, 256);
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
static void edit_details(void) {
    static const wchar_t initial[] =
        L"[location]\r\nregion=\r\ncity=\r\ndistrict=\r\nstreet=\r\nvenue=\r\ninterior=\r\n"
        L"\r\n[activity]\r\nmode=\r\ncharacter=\r\nvehicle=\r\nmission=\r\nclock=\r\nwanted=\r\n";
    HANDLE f = CreateFileW(data_file, GENERIC_WRITE, FILE_SHARE_READ, NULL, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, NULL);
    if (f != INVALID_HANDLE_VALUE) {
        const WORD bom = 0xfeff; DWORD written;
        WriteFile(f, &bom, sizeof bom, &written, NULL);
        WriteFile(f, initial, (DWORD)(wcslen(initial) * sizeof(wchar_t)), &written, NULL);
        CloseHandle(f);
    }
    wchar_t arguments[MAX_PATH + 4];
    swprintf_s(arguments, MAX_PATH + 4, L"\"%s\"", data_file);
    if ((INT_PTR)ShellExecuteW(app, L"open", L"notepad.exe", arguments, NULL, SW_SHOWNORMAL) <= 32)
        SetWindowTextW(status, L"Impossible d’ouvrir le fichier de détails.");
}
static LRESULT CALLBACK window_proc(HWND w, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CREATE: {
        app = w;
        wchar_t id[64], title[256], place[128];
        GetPrivateProfileStringW(L"app", L"client_id", L"", id, 64, config);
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
        SetTimer(w, 1, 5000, NULL); return 0;
    }
    case WM_COMMAND:
        if (LOWORD(wp) == 4) save_settings();
        if (LOWORD(wp) == 5) DestroyWindow(w);
        if (LOWORD(wp) == 6) { preview_until = GetTickCount64() + 60000; sent = 0; tick(); }
        if (LOWORD(wp) == 7) edit_details();
        return 0;
    case WM_TIMER: tick(); return 0;
    case WM_DESTROY: KillTimer(w, 1); clear_presence(); PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(w, msg, wp, lp);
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
    DWORD n = GetModuleFileNameW(NULL, config, MAX_PATH);
    if (!n || n >= MAX_PATH) return 1;
    wchar_t *slash = wcsrchr(config, L'\\');
    if (!slash || (size_t)(slash - config) + 22 >= MAX_PATH) return 1;
    wcscpy_s(slash + 1, MAX_PATH - (slash + 1 - config), L"presence-desktop.ini");
    wcscpy_s(data_file, MAX_PATH, config);
    wchar_t *data_slash = wcsrchr(data_file, L'\\');
    wcscpy_s(data_slash + 1, MAX_PATH - (data_slash + 1 - data_file), L"presence-data.ini");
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
    while (GetMessageW(&msg, NULL, 0, 0) > 0) { TranslateMessage(&msg); DispatchMessageW(&msg); }
    return (int)msg.wParam;
}
