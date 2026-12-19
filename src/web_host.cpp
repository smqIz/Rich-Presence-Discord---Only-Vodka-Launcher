#define UNICODE
#define _UNICODE
#include <windows.h>
#include <wrl.h>
#include <WebView2.h>
#include <string>
#include <wchar.h>
#include <cstdlib>
#include <shlobj.h>
#include <shellapi.h>
#include <vector>

using Microsoft::WRL::Callback;
using Microsoft::WRL::ComPtr;
extern "C" {
int bridge_initialize(void);
int bridge_self_test(void);
void bridge_tick(void);
int bridge_save(const wchar_t *);
int bridge_check_discord(void);
const wchar_t *bridge_language(void);
const wchar_t *bridge_effective_language(void);
const wchar_t *bridge_language_source(void);
int bridge_set_language(const wchar_t *);
void bridge_snapshot(wchar_t *, wchar_t *, wchar_t *, wchar_t *);
void bridge_visuals(wchar_t *, wchar_t *, wchar_t *, wchar_t *, wchar_t *, wchar_t *);
void bridge_coordinates(wchar_t *);
void bridge_preferences(unsigned *, int *, wchar_t *, wchar_t *, wchar_t *);
int bridge_update_preferences(unsigned, int, const wchar_t *, const wchar_t *, const wchar_t *);
const wchar_t *bridge_feed_status(void);
void bridge_extras(wchar_t *, wchar_t *, wchar_t *, wchar_t *);
void bridge_shutdown(void);
}
static HWND host;

static ComPtr<ICoreWebView2Controller> controller;
static ComPtr<ICoreWebView2> web;

static void run_updater(bool interactive) {
    wchar_t base[MAX_PATH] = {}, dir[MAX_PATH] = {}, path[MAX_PATH] = {};
    if (FAILED(SHGetFolderPathW(NULL, CSIDL_LOCAL_APPDATA, NULL, SHGFP_TYPE_CURRENT, base))) return;
    if (swprintf_s(dir, L"%s\\DiscordPresenceWeb", base) < 0) return;
    CreateDirectoryW(dir, NULL);
    if (swprintf_s(path, L"%s\\PresenceUpdater-2.3.6.exe", dir) < 0) return;
    HRSRC res = FindResourceW(NULL, MAKEINTRESOURCEW(105), RT_RCDATA);
    if (!res) return;
    const void *data = LockResource(LoadResource(NULL, res));
    DWORD size = SizeofResource(NULL, res);
    if (!data || !size) return;
    bool same = false;
    HANDLE f = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE, NULL, OPEN_EXISTING, 0, NULL);
    if (f != INVALID_HANDLE_VALUE) {
        if (GetFileSize(f, NULL) == size) {
            std::vector<unsigned char> bytes(size); DWORD got = 0;
            same = ReadFile(f, bytes.data(), size, &got, NULL) && got == size && !memcmp(bytes.data(), data, size);
        }
        CloseHandle(f);
    }
    if (!same) {
        f = CreateFileW(path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL);
        if (f == INVALID_HANDLE_VALUE) return;
        DWORD written = 0; BOOL ok = WriteFile(f, data, size, &written, NULL);
        CloseHandle(f); if (!ok || written != size) return;
    }
    ShellExecuteW(host, L"open", path, interactive ? L"--install" : L"--probe", NULL, SW_SHOWNORMAL);
}
static std::wstring update_status() {
    wchar_t base[MAX_PATH] = {}, path[MAX_PATH] = {};
    if (FAILED(SHGetFolderPathW(NULL, CSIDL_LOCAL_APPDATA, NULL, SHGFP_TYPE_CURRENT, base))) return L"";
    swprintf_s(path, L"%s\\DiscordPresence\\update-status.txt", base);
    HANDLE f = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0, NULL);
    if (f == INVALID_HANDLE_VALUE) return L"";
    char buf[128] = {}; DWORD got = 0; ReadFile(f, buf, sizeof(buf)-1, &got, NULL); CloseHandle(f);
    wchar_t out[128] = {}; MultiByteToWideChar(CP_UTF8, 0, buf, -1, out, 128); return out;
}

static std::wstring quote(const wchar_t *s) {
    std::wstring out = L"\"";
    for (; *s; ++s) {
        if (*s == L'"' || *s == L'\\') { out += L'\\'; out += *s; }
        else if (*s < 32) out += L' ';
        else out += *s;
    }
    return out + L"\"";
}
static void publish(const wchar_t *feedback = L"") {
    if (!web) return;
    wchar_t id[64] = {}, status[256] = {}, details[256] = {}, state[256] = {};
    wchar_t character[100] = {}, vehicle[100] = {}, wanted[100] = {}, mission[100] = {}, activity[100] = {}, location[256] = {}, coordinates[100] = {};
    wchar_t clock[100] = {}, weather[100] = {}, session[100] = {}, menu[100] = {};
    wchar_t prefix[49] = {}, line2[121] = {}, line3[121] = {}; unsigned flags = 0; int compact = 0;
    bridge_preferences(&flags, &compact, prefix, line2, line3);
    bridge_snapshot(id, status, details, state);
    bridge_visuals(character, vehicle, wanted, mission, activity, location);
    bridge_coordinates(coordinates);
    bridge_extras(clock, weather, session, menu);
    std::wstring json = L"{\"id\":" + quote(id) + L",\"status\":" + quote(status) +
        L",\"details\":" + quote(details) + L",\"state\":" + quote(state) +
        L",\"feedback\":" + quote(feedback) + L",\"feed\":" + quote(bridge_feed_status()) +
        L",\"character\":" + quote(character) + L",\"vehicle\":" + quote(vehicle) +
        L",\"wanted\":" + quote(wanted) + L",\"mission\":" + quote(mission) +
        L",\"activity\":" + quote(activity) + L",\"location\":" + quote(location) +
        L",\"clock\":" + quote(clock) + L",\"weather\":" + quote(weather) +
        L",\"session\":" + quote(session) + L",\"menu\":" + quote(menu) +
        L",\"coordinates\":" + quote(coordinates) + L",\"flags\":" + std::to_wstring(flags) +
        L",\"compact\":" + std::to_wstring(compact) + L",\"prefix\":" + quote(prefix) +
        L",\"line2\":" + quote(line2) + L",\"line3\":" + quote(line3) +
        L",\"update\":" + quote(update_status().c_str()) + L",\"language\":" + quote(bridge_language()) +
        L",\"effectiveLanguage\":" + quote(bridge_effective_language()) +
        L",\"languageSource\":" + quote(bridge_language_source()) + L"}";
    web->PostWebMessageAsJson(json.c_str());
}
static bool restart_requested = false;
static void resize_web() {
    if (!controller) return;
    RECT r; GetClientRect(host, &r); controller->put_Bounds(r);
}
static std::wstring resource_html() {
    HRSRC res = FindResourceW(NULL, MAKEINTRESOURCEW(101), RT_RCDATA);
    if (!res) return {};
    HGLOBAL data = LoadResource(NULL, res);
    const char *bytes = (const char *)LockResource(data);
    int size = (int)SizeofResource(NULL, res);
    if (!bytes || !size) return {};
    int length = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, bytes, size, NULL, 0);
    if (!length) return {};
    std::wstring out(length, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, bytes, size, &out[0], length);
    HRSRC locales = FindResourceW(NULL, MAKEINTRESOURCEW(106), RT_RCDATA);
    if (!locales) return {};
    const char *localeBytes = (const char *)LockResource(LoadResource(NULL, locales));
    int localeSize = (int)SizeofResource(NULL, locales);
    int localeLength = localeBytes ? MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, localeBytes, localeSize, NULL, 0) : 0;
    if (!localeLength) return {};
    std::wstring localeJson(localeLength, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, localeBytes, localeSize, &localeJson[0], localeLength);
    size_t localePos = out.find(L"__UI_LOCALES__");
    if (localePos == std::wstring::npos) return {};
    out.replace(localePos, wcslen(L"__UI_LOCALES__"), localeJson);
    const wchar_t *tokens[] = {L"__GTA_VI_ART__", L"__JASON_ART__", L"__LUCIA_ART__"};
    const wchar_t *files[] = {L"gta-vi.png", L"jason.png", L"lucia.png"};
    for (int i = 0; i < 3; ++i) {
        size_t pos = out.find(tokens[i]);
        if (pos == std::wstring::npos) return {};
        out.replace(pos, wcslen(tokens[i]), files[i]);
    }
    return out;
}
static bool write_ui_file(const wchar_t *directory, const wchar_t *name, const void *data, DWORD size) {
    wchar_t path[MAX_PATH], temp[MAX_PATH];
    if (!data || !size || swprintf_s(path, L"%s\\%s", directory, name) < 0 ||
        swprintf_s(temp, L"%s.tmp", path) < 0) return false;
    HANDLE file = CreateFileW(temp, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE) return false;
    DWORD written = 0;
    bool ok = WriteFile(file, data, size, &written, NULL) && written == size;
    CloseHandle(file);
    if (!ok) { DeleteFileW(temp); return false; }
    return MoveFileExW(temp, path, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
}
static bool prepare_ui(wchar_t *directory, size_t capacity) {
    wchar_t base[MAX_PATH], parent[MAX_PATH];
    if (FAILED(SHGetFolderPathW(NULL, CSIDL_LOCAL_APPDATA, NULL, SHGFP_TYPE_CURRENT, base)) ||
        swprintf_s(parent, L"%s\\DiscordPresenceWeb", base) < 0 ||
        swprintf_s(directory, capacity, L"%s\\ui-2.3.6", parent) < 0) return false;
    if (!CreateDirectoryW(parent, NULL) && GetLastError() != ERROR_ALREADY_EXISTS) return false;
    if (!CreateDirectoryW(directory, NULL) && GetLastError() != ERROR_ALREADY_EXISTS) return false;
    std::wstring html = resource_html();
    if (html.empty()) return false;
    int bytes = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, html.c_str(), (int)html.size(), NULL, 0, NULL, NULL);
    if (bytes <= 0) return false;
    std::vector<char> utf8(bytes);
    if (!WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, html.c_str(), (int)html.size(), utf8.data(), bytes, NULL, NULL) ||
        !write_ui_file(directory, L"index.html", utf8.data(), (DWORD)bytes)) return false;
    const wchar_t *names[] = {L"gta-vi.png", L"jason.png", L"lucia.png"};
    for (int i = 0; i < 3; ++i) {
        HRSRC res = FindResourceW(NULL, MAKEINTRESOURCEW(102 + i), RT_RCDATA);
        if (!res || !write_ui_file(directory, names[i], LockResource(LoadResource(NULL, res)), SizeofResource(NULL, res)))
            return false;
    }
    return true;
}
static void ui_error() {
    MessageBoxW(host, L"Impossible de charger l’interface. Vérifiez Microsoft Edge WebView2 Runtime et l’accès au dossier de données de l’application.",
                L"Discord Presence", MB_OK | MB_ICONERROR);
}
static void start_web() {
    wchar_t base[MAX_PATH] = {}, folder[MAX_PATH] = {};
    if (FAILED(SHGetFolderPathW(NULL, CSIDL_LOCAL_APPDATA, NULL, SHGFP_TYPE_CURRENT, base))) {
        MessageBoxW(host, L"Impossible de trouver le dossier de données Windows.", L"Discord Presence", MB_ICONERROR); return;
    }
    swprintf_s(folder, MAX_PATH, L"%s\\DiscordPresenceWeb", base);
    HRESULT hr = CreateCoreWebView2EnvironmentWithOptions(NULL, folder, NULL,
      Callback<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler>(
        [](HRESULT result, ICoreWebView2Environment *env) -> HRESULT {
          if (FAILED(result) || !env) {
              MessageBoxW(host, L"Microsoft Edge WebView2 Runtime est nécessaire.", L"Discord Presence", MB_ICONERROR); return S_OK;
          }
          env->CreateCoreWebView2Controller(host,
            Callback<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler>(
              [](HRESULT result, ICoreWebView2Controller *created) -> HRESULT {
                if (FAILED(result) || !created) { ui_error(); return S_OK; }
                controller = created; controller->get_CoreWebView2(&web); resize_web();
                if (!web) { ui_error(); return S_OK; }
                EventRegistrationToken token;
                web->add_WebMessageReceived(Callback<ICoreWebView2WebMessageReceivedEventHandler>(
                  [](ICoreWebView2 *, ICoreWebView2WebMessageReceivedEventArgs *args) -> HRESULT {
                    LPWSTR raw = NULL;
                    if (FAILED(args->TryGetWebMessageAsString(&raw)) || !raw) return S_OK;
                    std::wstring msg(raw); CoTaskMemFree(raw);
                    if (msg == L"update") { run_updater(true); }
                    else if (msg == L"support") {
                        HINSTANCE result = ShellExecuteW(host, L"open", L"https://ko-fi.com/smqked_", NULL, NULL, SW_SHOWNORMAL);
                        if ((INT_PTR)result <= 32)
                            MessageBoxW(host, L"Impossible d’ouvrir Ko-fi dans le navigateur.", L"Discord Presence", MB_OK | MB_ICONWARNING);
                    }
                    else if (msg.rfind(L"language:", 0) == 0) {
                        int ok = bridge_set_language(msg.c_str()+9);
                        if (ok) { restart_requested = true; PostMessageW(host, WM_CLOSE, 0, 0); }
                        else publish(L"Échec / Could not save language.");
                    }
                    else if (msg == L"refresh") { bridge_tick(); publish(); }
                    else if (msg == L"check") {
                        int result = bridge_check_discord();
                        publish(result == 0 ? L"Connexion Discord vérifiée." :
                                result == 1 ? L"Discord de bureau est introuvable." :
                                result == 2 ? L"Le dialogue avec Discord a échoué." :
                                L"Discord a refusé l’identifiant du projet.");
                    }
                    else if (msg.rfind(L"save:", 0) == 0) {
                        int ok = bridge_save(msg.c_str() + 5);
                        publish(ok ? L"Configuration enregistrée." : L"Identifiant Discord invalide.");
                    }
                    else if (msg.rfind(L"prefs:", 0) == 0) {
                        const wchar_t *p = msg.c_str() + 6; wchar_t *end = nullptr;
                        unsigned long flags = wcstoul(p, &end, 10);
                        if (end != p && *end == L':' && flags <= 4095) {
                            p = end + 1; unsigned long compact = wcstoul(p, &end, 10);
                            if (end != p && *end == L':' && compact <= 1) {
                                std::wstring values = end + 1;
                                size_t a = values.find(L'\x1f'), b = a == std::wstring::npos ? a : values.find(L'\x1f', a + 1);
                                if (a != std::wstring::npos && b != std::wstring::npos) {
                                    std::wstring prefix = values.substr(0, a), l2 = values.substr(a + 1, b - a - 1), l3 = values.substr(b + 1);
                                    if (prefix.size() <= 48 && l2.size() <= 120 && l3.size() <= 120) {
                                        int ok = bridge_update_preferences((unsigned)flags, (int)compact, prefix.c_str(), l2.c_str(), l3.c_str());
                                        publish(ok ? L"Préférences enregistrées." : L"Impossible d’enregistrer les préférences.");
                                        return S_OK;
                                    }
                                }
                            }
                        }
                        publish(L"Préférences invalides.");
                    }
                    return S_OK;
                  }).Get(), &token);
                web->add_NavigationCompleted(Callback<ICoreWebView2NavigationCompletedEventHandler>(
                  [](ICoreWebView2 *, ICoreWebView2NavigationCompletedEventArgs *args) -> HRESULT {
                    BOOL success = FALSE;
                    if (FAILED(args->get_IsSuccess(&success)) || !success) ui_error();
                    else publish();
                    return S_OK;
                  }).Get(), &token);
                wchar_t directory[MAX_PATH] = {};
                ComPtr<ICoreWebView2_3> web3;
                if (!prepare_ui(directory, MAX_PATH) || FAILED(web.As(&web3)) ||
                    FAILED(web3->SetVirtualHostNameToFolderMapping(L"presence.local", directory, COREWEBVIEW2_HOST_RESOURCE_ACCESS_KIND_DENY_CORS)) ||
                    FAILED(web->Navigate(L"https://presence.local/index.html"))) ui_error();
                return S_OK;
              }).Get());
          return S_OK;
        }).Get());
    if (FAILED(hr)) MessageBoxW(host, L"Impossible de démarrer WebView2.", L"Discord Presence", MB_ICONERROR);
}
static LRESULT CALLBACK host_proc(HWND w, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CREATE: host = w; start_web(); run_updater(false); SetTimer(w, 1, 1000, NULL); return 0;
    case WM_SIZE: resize_web(); return 0;
    case WM_TIMER: bridge_tick(); publish(); return 0;
    case WM_DESTROY:
        KillTimer(w, 1); bridge_shutdown(); web.Reset(); controller.Reset();
        PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(w, msg, wp, lp);
}
int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR args, int show) {
    if (wcsstr(args, L"--self-test")) return resource_html().empty() || !FindResourceW(NULL, MAKEINTRESOURCEW(105), RT_RCDATA) || !bridge_self_test() ? 1 : 0;
    if (wcsstr(args, L"--check-discord")) return bridge_check_discord();

    HANDLE instance_lock = CreateMutexW(NULL, FALSE, L"Local\\DiscordPresenceDesktopInstance");
    if (!instance_lock) return 1;
    if (GetLastError() == ERROR_ALREADY_EXISTS) {
        HWND existing = NULL;
        for (int i = 0; i < 20 && !existing; ++i) {
            existing = FindWindowW(L"DiscordPresenceWebHost", NULL);
            if (!existing) Sleep(100);
        }
        if (existing) { ShowWindow(existing, SW_RESTORE); SetForegroundWindow(existing); }
        CloseHandle(instance_lock); return 0;
    }
    if (FAILED(CoInitializeEx(NULL, COINIT_APARTMENTTHREADED))) { CloseHandle(instance_lock); return 1; }
    if (!bridge_initialize()) { MessageBoxW(NULL, L"Impossible de démarrer le moteur de présence.", L"Discord Presence", MB_OK | MB_ICONERROR); CoUninitialize(); CloseHandle(instance_lock); return 1; }
    WNDCLASSW cls = {};
    cls.lpfnWndProc = host_proc; cls.hInstance = instance;
    cls.hIcon = LoadIconW(instance, MAKEINTRESOURCEW(1)); cls.lpszClassName = L"DiscordPresenceWebHost"; cls.hCursor = LoadCursorW(NULL, IDC_ARROW);
    RegisterClassW(&cls);
    host = CreateWindowW(cls.lpszClassName, L"Discord Presence", WS_OVERLAPPEDWINDOW,
                         CW_USEDEFAULT, CW_USEDEFAULT, 880, 750, NULL, NULL, instance, NULL);
    if (!host) { bridge_shutdown(); CoUninitialize(); CloseHandle(instance_lock); return 1; }
    ShowWindow(host, wcsstr(args, L"--background") ? SW_HIDE : show); UpdateWindow(host);
    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0) > 0) { TranslateMessage(&msg); DispatchMessageW(&msg); }
    CoUninitialize(); CloseHandle(instance_lock);
    if (restart_requested) {
        wchar_t executable[MAX_PATH] = {};
        if (GetModuleFileNameW(NULL, executable, MAX_PATH))
            ShellExecuteW(NULL, L"open", executable, NULL, NULL, SW_SHOWNORMAL);
    }
    return (int)msg.wParam;
}
