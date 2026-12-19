#define UNICODE
#define _UNICODE
#include <windows.h>
#include <wrl.h>
#include <WebView2.h>
#include <string>
#include <wchar.h>
#include <shlobj.h>

using Microsoft::WRL::Callback;
using Microsoft::WRL::ComPtr;
extern "C" {
int bridge_initialize(void);
void bridge_tick(void);
void bridge_preview(void);
int bridge_save(const wchar_t *);
int bridge_check_discord(void);
void bridge_snapshot(wchar_t *, wchar_t *, wchar_t *, wchar_t *);
void bridge_visuals(wchar_t *, wchar_t *, wchar_t *, wchar_t *, wchar_t *, wchar_t *);
const wchar_t *bridge_feed_status(void);
void bridge_shutdown(void);
}
static HWND host;
static ComPtr<ICoreWebView2Controller> controller;
static ComPtr<ICoreWebView2> web;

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
    wchar_t character[100] = {}, vehicle[100] = {}, wanted[100] = {}, mission[100] = {}, activity[100] = {}, location[256] = {};
    bridge_snapshot(id, status, details, state);
    bridge_visuals(character, vehicle, wanted, mission, activity, location);
    std::wstring json = L"{\"id\":" + quote(id) + L",\"status\":" + quote(status) +
        L",\"details\":" + quote(details) + L",\"state\":" + quote(state) +
        L",\"feedback\":" + quote(feedback) + L",\"feed\":" + quote(bridge_feed_status()) +
        L",\"character\":" + quote(character) + L",\"vehicle\":" + quote(vehicle) +
        L",\"wanted\":" + quote(wanted) + L",\"mission\":" + quote(mission) +
        L",\"activity\":" + quote(activity) + L",\"location\":" + quote(location) + L"}";
    web->PostWebMessageAsJson(json.c_str());
}
static void resize_web() {
    if (!controller) return;
    RECT r; GetClientRect(host, &r); controller->put_Bounds(r);
}
static std::wstring image_data(int id) {
    HRSRC res = FindResourceW(NULL, MAKEINTRESOURCEW(id), RT_RCDATA);
    if (!res) return {};
    HGLOBAL data = LoadResource(NULL, res);
    const unsigned char *p = (const unsigned char *)LockResource(data);
    DWORD size = SizeofResource(NULL, res);
    if (!p || !size) return {};
    const wchar_t alphabet[] = L"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::wstring out = L"data:image/png;base64,";
    for (DWORD i = 0; i < size; i += 3) {
        unsigned value = (unsigned)p[i] << 16;
        if (i + 1 < size) value |= (unsigned)p[i + 1] << 8;
        if (i + 2 < size) value |= p[i + 2];
        out += alphabet[(value >> 18) & 63]; out += alphabet[(value >> 12) & 63];
        out += i + 1 < size ? alphabet[(value >> 6) & 63] : L'=';
        out += i + 2 < size ? alphabet[value & 63] : L'=';
    }
    return out;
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
    const wchar_t *tokens[] = {L"__GTA_VI_ART__", L"__JASON_ART__", L"__LUCIA_ART__"};
    for (int i = 0; i < 3; ++i) {
        size_t pos = out.find(tokens[i]);
        if (pos != std::wstring::npos) out.replace(pos, wcslen(tokens[i]), image_data(102 + i));
    }
    return out;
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
                if (FAILED(result) || !created) return S_OK;
                controller = created; controller->get_CoreWebView2(&web); resize_web();
                if (!web) return S_OK;
                EventRegistrationToken token;
                web->add_WebMessageReceived(Callback<ICoreWebView2WebMessageReceivedEventHandler>(
                  [](ICoreWebView2 *, ICoreWebView2WebMessageReceivedEventArgs *args) -> HRESULT {
                    LPWSTR raw = NULL;
                    if (FAILED(args->TryGetWebMessageAsString(&raw)) || !raw) return S_OK;
                    std::wstring msg(raw); CoTaskMemFree(raw);
                    if (msg == L"preview") { bridge_preview(); publish(); }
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
                    return S_OK;
                  }).Get(), &token);
                web->add_NavigationCompleted(Callback<ICoreWebView2NavigationCompletedEventHandler>(
                  [](ICoreWebView2 *, ICoreWebView2NavigationCompletedEventArgs *) -> HRESULT {
                    publish(); return S_OK;
                  }).Get(), &token);
                std::wstring html = resource_html();
                if (!html.empty()) web->NavigateToString(html.c_str());
                return S_OK;
              }).Get());
          return S_OK;
        }).Get());
    if (FAILED(hr)) MessageBoxW(host, L"Impossible de démarrer WebView2.", L"Discord Presence", MB_ICONERROR);
}
static LRESULT CALLBACK host_proc(HWND w, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CREATE: host = w; start_web(); SetTimer(w, 1, 5000, NULL); return 0;
    case WM_SIZE: resize_web(); return 0;
    case WM_TIMER: bridge_tick(); publish(); return 0;
    case WM_DESTROY:
        KillTimer(w, 1); bridge_shutdown(); web.Reset(); controller.Reset();
        PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(w, msg, wp, lp);
}
int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR args, int show) {
    if (wcsstr(args, L"--self-test")) return resource_html().empty() ? 1 : 0;
    if (wcsstr(args, L"--check-discord")) return bridge_check_discord();
    if (FAILED(CoInitializeEx(NULL, COINIT_APARTMENTTHREADED))) return 1;
    if (!bridge_initialize()) { CoUninitialize(); return 1; }
    WNDCLASSW cls = {};
    cls.lpfnWndProc = host_proc; cls.hInstance = instance;
    cls.lpszClassName = L"DiscordPresenceWebHost"; cls.hCursor = LoadCursorW(NULL, IDC_ARROW);
    RegisterClassW(&cls);
    host = CreateWindowW(cls.lpszClassName, L"Discord Presence", WS_OVERLAPPEDWINDOW,
                         CW_USEDEFAULT, CW_USEDEFAULT, 880, 750, NULL, NULL, instance, NULL);
    if (!host) { bridge_shutdown(); CoUninitialize(); return 1; }
    ShowWindow(host, show); UpdateWindow(host);
    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0) > 0) { TranslateMessage(&msg); DispatchMessageW(&msg); }
    CoUninitialize(); return (int)msg.wParam;
}
