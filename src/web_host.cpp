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
#include "release_watch.h"

using Microsoft::WRL::Callback;
using Microsoft::WRL::ComPtr;
extern "C" {
int bridge_initialize(void);
int bridge_self_test(void);
void bridge_tick(void);
int bridge_game_active(void);
void bridge_refresh(void);
int bridge_save(const wchar_t *);
int bridge_check_discord(void);
const wchar_t *bridge_language(void);
const wchar_t *bridge_effective_language(void);
const wchar_t *bridge_startup_text(void);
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
static HWND wine_preview;
static const wchar_t *wine_option_en[] = {L"Location",L"Activity and menus",L"Character",L"Wanted stars",L"Vehicle",L"Mission",L"Game time",L"Weather",L"Session",L"Images",L"Timer",L"Project button",L"Money",L"Story progress",L"Vehicle speed"};
static const wchar_t *wine_option_fr[] = {L"Localisation",L"Activités et menus",L"Personnage",L"Étoiles",L"Véhicule",L"Mission",L"Heure du jeu",L"Météo",L"Session",L"Images",L"Chronomètre",L"Bouton du projet",L"Argent",L"Progression de l’histoire",L"Vitesse du véhicule"};
static HWND wine_controls[15];
static HWND wine_label(HWND w, const wchar_t *type, const wchar_t *label, DWORD style, int x, int y, int width, int height, int id) {
    HWND child = CreateWindowW(type,label,WS_CHILD|WS_VISIBLE|style,x,y,width,height,w,(HMENU)(INT_PTR)id,GetModuleHandleW(NULL),NULL);
    if (child) SendMessageW(child,WM_SETFONT,(WPARAM)GetStockObject(DEFAULT_GUI_FONT),TRUE);
    return child;
}
static LRESULT CALLBACK wine_host_proc(HWND w, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_CREATE) {
        const bool french = !_wcsicmp(bridge_effective_language(), L"fr");
        unsigned flags; int compact; wchar_t prefix[49], line2[121], line3[121];
        bridge_preferences(&flags,&compact,prefix,line2,line3);
        wine_label(w,L"STATIC",french?L"Préférences Discord":L"Discord preferences",0,20,14,400,24,0);
        for (int i=0;i<15;++i) {
            int row=i/2, column=i%2;
            wine_controls[i]=wine_label(w,L"BUTTON",french?wine_option_fr[i]:wine_option_en[i],BS_AUTOCHECKBOX,20+column*230,46+row*27,224,25,100+i);
            SendMessageW(wine_controls[i],BM_SETCHECK,(flags&(1u<<i))?BST_CHECKED:BST_UNCHECKED,0);
        }
        wine_label(w,L"BUTTON",french?L"Paramètres d’origine":L"Restore defaults",BS_PUSHBUTTON,20,270,180,28,150);
        wine_preview=wine_label(w,L"STATIC",L"",0,20,311,462,94,0);
        SetTimer(w,1,250,NULL);
        return 0;
    }
    if (msg == WM_COMMAND) {
        unsigned id=LOWORD(wp);
        if ((id>=100&&id<115)||id==150) {
            unsigned flags=0; int compact; wchar_t prefix[49],line2[121],line3[121];
            bridge_preferences(&flags,&compact,prefix,line2,line3);
            if (id==150) {
                flags=4095; compact=0; prefix[0]=line2[0]=line3[0]=0;
                for(int i=0;i<15;++i)SendMessageW(wine_controls[i],BM_SETCHECK,(flags&(1u<<i))?BST_CHECKED:BST_UNCHECKED,0);
            } else {
                const unsigned bit=1u<<(id-100);
                if(SendMessageW(wine_controls[id-100],BM_GETCHECK,0,0)==BST_CHECKED)flags|=bit;else flags&=~bit;
            }
            if(!bridge_update_preferences(flags,compact,prefix,line2,line3))MessageBeep(MB_ICONWARNING);
            return 0;
        }
    }
    if(msg==WM_TIMER&&wp==1){
        bridge_tick();
        wchar_t id[64],status[256],details[256],state[256],preview[850];
        bridge_snapshot(id,status,details,state);
        swprintf_s(preview,L"%ls\r\n%ls\r\n%ls",status,details,state);
        SetWindowTextW(wine_preview,preview);return 0;
    }
    if(msg==WM_DESTROY){KillTimer(w,1);bridge_shutdown();PostQuitMessage(0);return 0;}
    return DefWindowProcW(w,msg,wp,lp);
}
static bool launch_setup(const wchar_t *arguments, int show) {
    wchar_t base[MAX_PATH] = {}, path[MAX_PATH] = {};
    if (FAILED(SHGetFolderPathW(NULL, CSIDL_LOCAL_APPDATA, NULL, SHGFP_TYPE_CURRENT, base))) return false;
    if (swprintf_s(path, L"%s\\DiscordPresence\\LauncherManager.exe", base) < 0) return false;
    if (GetFileAttributesW(path) == INVALID_FILE_ATTRIBUTES) return false;
    return (INT_PTR)ShellExecuteW(NULL, L"open", path, arguments, NULL, show) > 32;
}
static void sync_launchers() { launch_setup(L"--sync-modules", SW_HIDE); }
static const COLORREF background_color = RGB(22, 24, 39);
static bool web_ready = false, tray_added = false, web_pending = false;
static unsigned web_attempts = 0, timer_ticks = 0;
static UINT taskbar_created = 0;
static const UINT tray_message = WM_APP + 1, quit_message = WM_APP + 2, restart_message = WM_APP + 3;
static const UINT_PTR tray_id = 1;
static NOTIFYICONDATAW tray = {};

static bool add_tray() {
    tray = {}; tray.cbSize = sizeof tray; tray.hWnd = host; tray.uID = (UINT)tray_id;
    tray.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP;
    tray.uCallbackMessage = tray_message;
    tray.hIcon = LoadIconW(GetModuleHandleW(NULL), MAKEINTRESOURCEW(1));
    wcscpy_s(tray.szTip, L"Discord Presence");
    tray_added = Shell_NotifyIconW(NIM_ADD, &tray) != FALSE;
    return tray_added;
}
static void show_host() {
    ShowWindow(host, SW_RESTORE); SetForegroundWindow(host);
}
static const wchar_t *tray_label(bool quit) {
    const wchar_t *code = bridge_effective_language();
    struct Entry { const wchar_t *code, *open, *quit; };
    static const Entry labels[] = {
        {L"fr",L"Ouvrir",L"Quitter"},{L"en",L"Open",L"Quit"},
        {L"de",L"Öffnen",L"Beenden"},{L"es",L"Abrir",L"Salir"},
        {L"it",L"Apri",L"Esci"},{L"pt",L"Abrir",L"Sair"},
        {L"pl",L"Otwórz",L"Zakończ"},{L"ru",L"Открыть",L"Выход"},
        {L"uk",L"Відкрити",L"Вийти"},{L"ja",L"開く",L"終了"},
        {L"ko",L"열기",L"종료"},{L"zh-CN",L"打开",L"退出"},
        {L"zh-TW",L"開啟",L"結束"},{L"tr",L"Aç",L"Çık"},
        {L"nl",L"Openen",L"Afsluiten"},{L"sv",L"Öppna",L"Avsluta"},
        {L"da",L"Åbn",L"Afslut"},{L"fi",L"Avaa",L"Lopeta"},
        {L"cs",L"Otevřít",L"Ukončit"},{L"hu",L"Megnyitás",L"Kilépés"},
        {L"ro",L"Deschide",L"Închide"},{L"vi",L"Mở",L"Thoát"},
        {L"ar",L"فتح",L"خروج"},{L"hi",L"खोलें",L"बाहर निकलें"},
        {L"es-MX",L"Abrir",L"Salir"}
    };
    for (const auto &item : labels) if (!_wcsicmp(code, item.code)) return quit ? item.quit : item.open;
    return quit ? L"Quit" : L"Open";
}
static void tray_menu() {
    HMENU menu = CreatePopupMenu(); if (!menu) return;
    AppendMenuW(menu, MF_STRING, 1, tray_label(false));
    AppendMenuW(menu, MF_STRING, 2, tray_label(true));
    POINT p; GetCursorPos(&p); SetForegroundWindow(host);
    UINT command = TrackPopupMenu(menu, TPM_RETURNCMD | TPM_NONOTIFY | TPM_RIGHTBUTTON,
                                  p.x, p.y, 0, host, NULL);
    DestroyMenu(menu); PostMessageW(host, WM_NULL, 0, 0);
    if (command == 1) show_host();
    else if (command == 2) PostMessageW(host, quit_message, 0, 0);
}

static ComPtr<ICoreWebView2Controller> controller;
static ComPtr<ICoreWebView2> web;

static void run_updater(bool interactive, bool force = false) {
    static ULONGLONG last_probe;
    ULONGLONG now = GetTickCount64();
    if (!interactive && !force && last_probe && now - last_probe < 60000) return;
    if (!interactive) last_probe = now;
    wchar_t base[MAX_PATH] = {}, dir[MAX_PATH] = {}, path[MAX_PATH] = {};
    if (FAILED(SHGetFolderPathW(NULL, CSIDL_LOCAL_APPDATA, NULL, SHGFP_TYPE_CURRENT, base))) return;
    if (swprintf_s(dir, L"%s\\DiscordPresenceWeb", base) < 0) return;
    CreateDirectoryW(dir, NULL);
if (swprintf_s(path, L"%s\\PresenceUpdater-2.4.33.exe", dir) < 0) return;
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
    ShellExecuteW(host, L"open", path, interactive ? L"--install" : force ? L"--probe-now" : L"--probe", NULL, SW_SHOWNORMAL);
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
static void publish(const wchar_t *feedback = L"", bool periodic = false) {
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
    static std::wstring previous;
    if (periodic && json == previous) return;
    if (SUCCEEDED(web->PostWebMessageAsJson(json.c_str()))) previous = json;
}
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
swprintf_s(directory, capacity, L"%s\\ui-2.4.33", parent) < 0) return false;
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
    web_pending = false;
    if (host) InvalidateRect(host, NULL, TRUE);
}
static bool navigate_ui() {
    wchar_t directory[MAX_PATH] = {};
    ComPtr<ICoreWebView2_3> web3;
    return prepare_ui(directory, MAX_PATH) && SUCCEEDED(web.As(&web3)) &&
        SUCCEEDED(web3->SetVirtualHostNameToFolderMapping(L"presence.local", directory, COREWEBVIEW2_HOST_RESOURCE_ACCESS_KIND_DENY_CORS)) &&
        SUCCEEDED(web->Navigate(L"https://presence.local/index.html"));
}
static void start_web() {
    ++web_attempts; web_pending = true;
    wchar_t base[MAX_PATH] = {}, folder[MAX_PATH] = {};
    if (FAILED(SHGetFolderPathW(NULL, CSIDL_LOCAL_APPDATA, NULL, SHGFP_TYPE_CURRENT, base))) {
        ui_error(); return;
    }
    swprintf_s(folder, MAX_PATH, L"%s\\DiscordPresenceWeb", base);
    HRESULT hr = CreateCoreWebView2EnvironmentWithOptions(NULL, folder, NULL,
      Callback<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler>(
        [](HRESULT result, ICoreWebView2Environment *env) -> HRESULT {
          if (FAILED(result) || !env) {
              ui_error(); return S_OK;
          }
          HRESULT create_result = env->CreateCoreWebView2Controller(host,
            Callback<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler>(
              [](HRESULT result, ICoreWebView2Controller *created) -> HRESULT {
                if (FAILED(result) || !created) { ui_error(); return S_OK; }
                controller = created;
                controller->put_IsVisible(FALSE);
                ComPtr<ICoreWebView2Controller2> controller2;
                if (SUCCEEDED(controller.As(&controller2))) {
                    COREWEBVIEW2_COLOR color = {255, 22, 24, 39};
                    controller2->put_DefaultBackgroundColor(color);
                }
                controller->get_CoreWebView2(&web); resize_web();
                if (!web) { ui_error(); return S_OK; }
                EventRegistrationToken token;
                web->add_WebMessageReceived(Callback<ICoreWebView2WebMessageReceivedEventHandler>(
                  [](ICoreWebView2 *, ICoreWebView2WebMessageReceivedEventArgs *args) -> HRESULT {
                    LPWSTR raw = NULL;
                    if (FAILED(args->TryGetWebMessageAsString(&raw)) || !raw) return S_OK;
                    std::wstring msg(raw); CoTaskMemFree(raw);
                    if (msg == L"update") { run_updater(true); }
                    else if (msg == L"configure-launchers") {
                        if (!launch_setup(L"--configure-launchers", SW_SHOWNORMAL))
                            MessageBoxW(host, L"Impossible d’ouvrir la configuration. Réinstallez Discord Presence.",
                                L"Discord Presence", MB_OK | MB_ICONWARNING);
                    }
                    else if (msg == L"mapCredit") {
                        ShellExecuteW(host, L"open", L"https://opengtamap.org/copyright", NULL, NULL, SW_SHOWNORMAL);
                    }
                    else if (msg == L"support") {
                        HINSTANCE result = ShellExecuteW(host, L"open", L"https://ko-fi.com/smqked_", NULL, NULL, SW_SHOWNORMAL);
                        if ((INT_PTR)result <= 32)
                            MessageBoxW(host, L"Impossible d’ouvrir Ko-fi dans le navigateur.", L"Discord Presence", MB_OK | MB_ICONWARNING);
                    }
                    else if (msg.rfind(L"language:", 0) == 0) {
                        bool changed = _wcsicmp(bridge_language(), msg.c_str()+9) != 0;
                        int ok = bridge_set_language(msg.c_str()+9);
                        if (ok && changed) PostMessageW(host, restart_message, 0, 0);
                        else if (ok) publish();
                        else publish(L"Échec / Could not save language.");
                    }
                    else if (msg == L"refresh") { bridge_refresh(); publish(); }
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
                        if (end != p && *end == L':' && flags <= 32767) {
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
                    else {
                        web_pending = false; web_ready = true;
                        if (controller) controller->put_IsVisible(TRUE);
                        KillTimer(host, 2); publish();
                    }
                    return S_OK;
                  }).Get(), &token);
                if (!navigate_ui()) ui_error();
                return S_OK;
              }).Get());
          if (FAILED(create_result)) ui_error();
          return S_OK;
        }).Get());
    if (FAILED(hr)) ui_error();
}
static bool restart_application() {
    wchar_t exe[32768], command[32840];
    DWORD length = GetModuleFileNameW(NULL, exe, ARRAYSIZE(exe));
    if (!length || length >= ARRAYSIZE(exe)) return false;
    if (swprintf_s(command, L"\"%s\" --restart-wait %lu %s", exe, GetCurrentProcessId(),
                   IsWindowVisible(host) ? L"--show" : L"--background") < 0) return false;
    STARTUPINFOW startup = {}; startup.cb = sizeof startup;
    PROCESS_INFORMATION process = {};
    if (!CreateProcessW(exe, command, NULL, NULL, FALSE, 0, NULL, NULL, &startup, &process)) return false;
    CloseHandle(process.hThread); CloseHandle(process.hProcess);
    return true;
}
static LRESULT CALLBACK host_proc(HWND w, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == restart_message) {
        if (restart_application()) DestroyWindow(w);
        else MessageBoxW(w, L"Redémarrage impossible. La langue a été enregistrée.", L"Discord Presence", MB_OK | MB_ICONWARNING);
        return 0;
    }
    if (taskbar_created && msg == taskbar_created) { tray_added = false; add_tray(); return 0; }
    if (msg == tray_message) {
        if (lp == WM_LBUTTONDBLCLK) show_host();
        else if (lp == WM_RBUTTONUP) tray_menu();
        return 0;
    }
    if (msg == quit_message) { DestroyWindow(w); return 0; }
    switch (msg) {
    case WM_CREATE:
        host = w; add_tray(); start_web(); run_updater(false, true); start_release_watch(w);
    SetTimer(w, 1, 250, NULL); SetTimer(w, 2, 10000, NULL); SetTimer(w, 3, 120000, NULL); return 0;
    case release_changed_message:
        run_updater(false, true); return 0;
    case WM_SHOWWINDOW:
        if (wp && host) run_updater(false);
        break;
    case WM_SIZE: resize_web(); return 0;
    case WM_ERASEBKGND: {
        RECT r; GetClientRect(w, &r);
        HBRUSH brush = CreateSolidBrush(background_color);
        FillRect((HDC)wp, &r, brush); DeleteObject(brush); return 1;
    }
    case WM_PAINT: {
        PAINTSTRUCT ps; HDC dc = BeginPaint(w, &ps);
        if (!web_ready) {
            RECT r; GetClientRect(w, &r);
            SetBkMode(dc, TRANSPARENT); SetTextColor(dc, RGB(225, 222, 245));
            const wchar_t *label = web_attempts >= 3 && !web_pending ? L"WebView2" : bridge_startup_text();
            DrawTextW(dc, label, -1, &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        }
        EndPaint(w, &ps); return 0;
    }
    case WM_TIMER:
        if (wp == 1) {
            static ULONGLONG last_ui;
            static bool synced = false, game_was_active = false;
            bridge_tick();
            if (bridge_game_active()) game_was_active = true;
            else if (!synced || game_was_active) {
                sync_launchers(); synced = true; game_was_active = false;
            }
            ULONGLONG now = GetTickCount64();
            if (IsWindowVisible(w)) {
                if (!last_ui || now - last_ui >= 250) { publish(L"", true); last_ui = now; }
            } else last_ui = 0;
            if (!tray_added && ++timer_ticks % 10 == 0) add_tray();
        } else if (wp == 3) { run_updater(false); }
        else if (wp == 2 && !web_ready && !web_pending && web_attempts < 3) {
            if (web) { ++web_attempts; web_pending = true; if (!navigate_ui()) ui_error(); }
            else start_web();
        }
        return 0;
    case WM_CLOSE:
        if (tray_added || add_tray()) { ShowWindow(w, SW_HIDE); return 0; }
        DestroyWindow(w); return 0;
    case WM_ENDSESSION: if (wp) DestroyWindow(w); return 0;
    case WM_DESTROY:
        stop_release_watch();
        KillTimer(w, 1); KillTimer(w, 2); KillTimer(w, 3);
        if (tray_added) { Shell_NotifyIconW(NIM_DELETE, &tray); tray_added = false; }
        bridge_shutdown(); web.Reset(); controller.Reset();
        PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(w, msg, wp, lp);
}
int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR args, int show) {
    if (wcsstr(args, L"--self-test")) return resource_html().empty() || !FindResourceW(NULL, MAKEINTRESOURCEW(105), RT_RCDATA) || !bridge_self_test() ? 1 : 0;
    if (wcsstr(args, L"--check-discord")) return bridge_check_discord();
    const bool wine = GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "wine_get_version") != nullptr;

    // The replacement waits for the old instance to release its resources.
    const wchar_t *restart = wcsstr(args, L"--restart-wait ");
    if (restart) {
        DWORD old_pid = wcstoul(restart + 15, NULL, 10);
        if (!old_pid || old_pid == GetCurrentProcessId()) return 1;
        HANDLE old_process = OpenProcess(SYNCHRONIZE, FALSE, old_pid);
        if (old_process) {
            DWORD result = WaitForSingleObject(old_process, 30000);
            CloseHandle(old_process);
            if (result != WAIT_OBJECT_0) return 1;
        } else if (GetLastError() != ERROR_INVALID_PARAMETER) return 1;
    }
    HANDLE instance_lock = CreateMutexW(NULL, FALSE, L"Local\\DiscordPresenceDesktopInstance");
    if (!instance_lock) return 1;
    if (GetLastError() == ERROR_ALREADY_EXISTS) {
        HWND existing = NULL;
        for (int i = 0; i < 20 && !existing; ++i) {
            existing = FindWindowW(L"DiscordPresenceWebHost", NULL);
            if (!existing) existing = FindWindowW(L"DiscordPresenceWineHost", NULL);
            if (!existing) Sleep(100);
        }
        if (existing) { ShowWindow(existing, SW_RESTORE); SetForegroundWindow(existing); }
        CloseHandle(instance_lock); return 0;
    }
    if (FAILED(CoInitializeEx(NULL, COINIT_APARTMENTTHREADED))) { CloseHandle(instance_lock); return 1; }
    if (!bridge_initialize()) { MessageBoxW(NULL, L"Impossible de démarrer le moteur de présence.", L"Discord Presence", MB_OK | MB_ICONERROR); CoUninitialize(); CloseHandle(instance_lock); return 1; }
    if (wine) {
        WNDCLASSW cls={}; cls.lpfnWndProc=wine_host_proc; cls.hInstance=instance; cls.lpszClassName=L"DiscordPresenceWineHost";
        cls.hCursor=LoadCursorW(NULL,IDC_ARROW);cls.hbrBackground=(HBRUSH)(COLOR_WINDOW+1);
        RegisterClassW(&cls);
        host=CreateWindowW(cls.lpszClassName,L"Discord Presence",WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU,CW_USEDEFAULT,CW_USEDEFAULT,520,465,NULL,NULL,instance,NULL);
        if(!host){bridge_shutdown();CoUninitialize();CloseHandle(instance_lock);return 1;}
        ShowWindow(host,show);MSG message;
        while(GetMessageW(&message,NULL,0,0)>0){TranslateMessage(&message);DispatchMessageW(&message);}
        CoUninitialize();CloseHandle(instance_lock);return (int)message.wParam;
    }
    WNDCLASSW cls = {};
    taskbar_created = RegisterWindowMessageW(L"TaskbarCreated");
    cls.lpfnWndProc = host_proc; cls.hInstance = instance;
    cls.hIcon = LoadIconW(instance, MAKEINTRESOURCEW(1)); cls.lpszClassName = L"DiscordPresenceWebHost"; cls.hCursor = LoadCursorW(NULL, IDC_ARROW);
    cls.hbrBackground = CreateSolidBrush(background_color);
    RegisterClassW(&cls);
    host = CreateWindowW(cls.lpszClassName, L"Discord Presence", WS_OVERLAPPEDWINDOW,
                         CW_USEDEFAULT, CW_USEDEFAULT, 880, 750, NULL, NULL, instance, NULL);
    if (!host) { bridge_shutdown(); CoUninitialize(); CloseHandle(instance_lock); return 1; }
    ShowWindow(host, wcsstr(args, L"--background") && tray_added ? SW_HIDE : (wcsstr(args, L"--show") ? SW_SHOW : show)); UpdateWindow(host);
    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0) > 0) { TranslateMessage(&msg); DispatchMessageW(&msg); }
    CoUninitialize(); CloseHandle(instance_lock);
    return (int)msg.wParam;
}

