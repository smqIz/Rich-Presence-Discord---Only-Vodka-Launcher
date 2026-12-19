/* Optional location and activity editor for the standalone application. */
static HWND details_window, detail_inputs[12];
static const wchar_t *detail_sections[] = {
    L"location", L"location", L"location", L"location", L"location", L"location",
    L"activity", L"activity", L"activity", L"activity", L"activity", L"activity"
};
static const wchar_t *detail_keys[] = {
    L"region", L"city", L"district", L"street", L"venue", L"interior",
    L"mode", L"character", L"vehicle", L"mission", L"clock", L"wanted"
};
static const wchar_t *detail_labels[] = {
    L"Région", L"Ville", L"Quartier", L"Rue", L"Établissement", L"Intérieur",
    L"Activité", L"Personnage", L"Véhicule", L"Mission", L"Heure", L"Niveau de recherche"
};
static HWND detail_control(HWND parent, const wchar_t *cls, const wchar_t *text,
                           DWORD style, int x, int y, int width, int height, int id) {
    HWND c = CreateWindowExW(0, cls, text, WS_CHILD | WS_VISIBLE | style,
        x, y, width, height, parent, (HMENU)(INT_PTR)id, GetModuleHandleW(NULL), NULL);
    SendMessageW(c, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
    return c;
}
static int save_details(void) {
    HANDLE f = CreateFileW(data_file, GENERIC_WRITE, FILE_SHARE_READ, NULL,
                           CREATE_NEW, FILE_ATTRIBUTE_NORMAL, NULL);
    if (f != INVALID_HANDLE_VALUE) {
        const WORD bom = 0xfeff; DWORD written;
        WriteFile(f, &bom, sizeof bom, &written, NULL);
        CloseHandle(f);
    }
    for (int i = 0; i < 12; ++i) {
        wchar_t value[100];
        GetWindowTextW(detail_inputs[i], value, 100);
        if (!WritePrivateProfileStringW(detail_sections[i], detail_keys[i], value, data_file))
            return 0;
    }
    return 1;
}
static LRESULT CALLBACK details_proc(HWND w, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CREATE:
        details_window = w;
        for (int i = 0; i < 12; ++i) {
            int x = i < 6 ? 20 : 265, y = 16 + (i % 6) * 55;
            wchar_t value[100];
            GetPrivateProfileStringW(detail_sections[i], detail_keys[i], L"", value, 100, data_file);
            detail_control(w, L"STATIC", detail_labels[i], 0, x, y, 225, 20, 0);
            detail_inputs[i] = detail_control(w, L"EDIT", value,
                WS_BORDER | WS_TABSTOP | ES_AUTOHSCROLL, x, y + 20, 225, 25, 100 + i);
            SendMessageW(detail_inputs[i], EM_SETLIMITTEXT, 99, 0);
        }
        detail_control(w, L"BUTTON", L"Enregistrer", WS_TABSTOP | BS_PUSHBUTTON, 20, 355, 115, 30, 200);
        detail_control(w, L"BUTTON", L"Annuler", WS_TABSTOP | BS_PUSHBUTTON, 145, 355, 95, 30, 201);
        detail_control(w, L"BUTTON", L"Effacer les champs", WS_TABSTOP | BS_PUSHBUTTON, 265, 355, 155, 30, 202);
        return 0;
    case WM_COMMAND:
        if (LOWORD(wp) == 200) {
            if (!save_details()) {
                MessageBoxW(w, L"Impossible d’enregistrer les détails.", L"Discord Presence", MB_OK | MB_ICONERROR);
                return 0;
            }
            sent = 0; DestroyWindow(w); tick(); return 0;
        }
        if (LOWORD(wp) == 201) { DestroyWindow(w); return 0; }
        if (LOWORD(wp) == 202) {
            for (int i = 0; i < 12; ++i) SetWindowTextW(detail_inputs[i], L"");
            return 0;
        }
        break;
    case WM_CLOSE: DestroyWindow(w); return 0;
    case WM_DESTROY:
        details_window = NULL;
        EnableWindow(app, TRUE); SetForegroundWindow(app);
        return 0;
    }
    return DefWindowProcW(w, msg, wp, lp);
}
static void edit_details(void) {
    if (details_window) { SetForegroundWindow(details_window); return; }
    WNDCLASSW cls = {0};
    cls.lpfnWndProc = details_proc; cls.hInstance = GetModuleHandleW(NULL);
    cls.lpszClassName = L"DiscordPresenceDetails";
    cls.hCursor = LoadCursorW(NULL, IDC_ARROW);
    cls.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    RegisterClassW(&cls);
    HWND w = CreateWindowExW(WS_EX_DLGMODALFRAME, cls.lpszClassName, L"Modifier les détails",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU, CW_USEDEFAULT, CW_USEDEFAULT,
        530, 435, app, NULL, cls.hInstance, NULL);
    if (!w) { SetWindowTextW(status, L"Impossible d’ouvrir les détails."); return; }
    EnableWindow(app, FALSE); ShowWindow(w, SW_SHOW); SetFocus(detail_inputs[0]);
}
