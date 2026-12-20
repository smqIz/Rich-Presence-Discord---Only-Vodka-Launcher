#pragma once
#include <windows.h>
#include <winhttp.h>
#pragma comment(lib, "winhttp.lib")

// Watch the public release feed. The feed is only a change signal.
// The existing updater verifies the release through GitHub before offering it.
static constexpr UINT release_changed_message = WM_APP + 4;
static HANDLE release_stop_event = NULL, release_thread = NULL;
static bool release_feed_hash(DWORD &hash) {
    HINTERNET session = WinHttpOpen(L"DiscordPresence-ReleaseWatch",
        WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (!session) return false;
    WinHttpSetTimeouts(session, 3000, 3000, 3000, 3000);
    HINTERNET connection = WinHttpConnect(session, L"github.com", INTERNET_DEFAULT_HTTPS_PORT, 0);
    HINTERNET request = connection ? WinHttpOpenRequest(connection, L"GET",
        L"/smqIz/Rich-Presence-Discord---Only-Vodka-Launcher/releases.atom",
        NULL, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE) : NULL;
    bool ok = request && WinHttpSendRequest(request, WINHTTP_NO_ADDITIONAL_HEADERS, 0,
        WINHTTP_NO_REQUEST_DATA, 0, 0, 0) && WinHttpReceiveResponse(request, NULL);
    DWORD status = 0, size = sizeof status;
    if (ok) ok = WinHttpQueryHeaders(request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
        WINHTTP_HEADER_NAME_BY_INDEX, &status, &size, WINHTTP_NO_HEADER_INDEX) && status == 200;
    DWORD value = 2166136261u, total = 0;
    if (ok) {
        char buffer[4096]; DWORD got = 0;
        for (;;) {
            if (!WinHttpReadData(request, buffer, sizeof buffer, &got)) { ok = false; break; }
            if (!got) break;
            total += got;
            if (total > 1024 * 1024) { ok = false; break; }
            for (DWORD i = 0; i < got; ++i) value = (value ^ (unsigned char)buffer[i]) * 16777619u;
        }
    }
    if (request) WinHttpCloseHandle(request);
    if (connection) WinHttpCloseHandle(connection);
    WinHttpCloseHandle(session);
    if (!ok || !total) return false;
    hash = value;
    return true;
}
static DWORD WINAPI release_watch_loop(LPVOID window) {
    DWORD previous = 0; bool initialized = false;
    while (WaitForSingleObject(release_stop_event, 0) == WAIT_TIMEOUT) {
        DWORD current;
        if (release_feed_hash(current)) {
            if (initialized && current != previous)
                PostMessageW((HWND)window, release_changed_message, 0, 0);
            previous = current; initialized = true;
        }
        if (WaitForSingleObject(release_stop_event, 20000) != WAIT_TIMEOUT) break;
    }
    return 0;
}
static void start_release_watch(HWND window) {
    release_stop_event = CreateEventW(NULL, TRUE, FALSE, NULL);
    if (!release_stop_event) return;
    release_thread = CreateThread(NULL, 0, release_watch_loop, window, 0, NULL);
    if (!release_thread) { CloseHandle(release_stop_event); release_stop_event = NULL; }
}
static void stop_release_watch() {
    if (!release_thread) return;
    SetEvent(release_stop_event);
    // Do not block the UI while a network request is timing out.
    if (WaitForSingleObject(release_thread, 1000) == WAIT_OBJECT_0) {
        CloseHandle(release_thread); CloseHandle(release_stop_event);
        release_thread = NULL; release_stop_event = NULL;
    }
}
