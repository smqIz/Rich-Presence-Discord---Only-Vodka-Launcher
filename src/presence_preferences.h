/* Optional Discord card preferences. Defaults keep the automatic display. */
enum {
    PREF_DISTRICT = 1, PREF_ACTIVITY = 2, PREF_CHARACTER = 4, PREF_STARS = 8,
    PREF_VEHICLE = 16, PREF_MISSION = 32, PREF_TIME = 64, PREF_WEATHER = 128,
    PREF_SESSION = 256, PREF_IMAGE = 512, PREF_TIMER = 1024, PREF_BUTTON = 2048,
    PREF_MONEY = 4096, PREF_PROGRESS = 8192, PREF_SPEED = 16384,
    PREF_CITY = 32768, PREF_CHARACTER_NAME = 65536, PREF_VEHICLE_MODEL = 131072, PREF_PLACE = 262144, PREF_FOOT = 524288, PREF_SWIMMING = 1048576,
    PREF_LOCATION = PREF_DISTRICT | PREF_CITY,
    PREF_ALL = 4095 | PREF_CITY | PREF_FOOT | PREF_SWIMMING,
    PREF_SUPPORTED = PREF_ALL | PREF_MONEY | PREF_PROGRESS | PREF_SPEED | PREF_CHARACTER_NAME | PREF_VEHICLE_MODEL | PREF_PLACE
};
typedef struct {
    unsigned flags;
    int compact;
    wchar_t prefix[49];
    wchar_t line2[121], line3[121];
} PresencePreferences;
static PresencePreferences prefs = {PREF_ALL, 0, L"", L"", L""};
static wchar_t preferences_file[MAX_PATH];
static void reset_preferences(void) {
    prefs.flags = PREF_ALL; prefs.compact = 0; prefs.prefix[0] = prefs.line2[0] = prefs.line3[0] = 0;
}
static void clean_text(const wchar_t *input, wchar_t *out, size_t limit) {
    size_t n = 0;
    for (; *input && n < limit; ++input) {
        if (*input >= 0xd800 && *input <= 0xdbff) {
            if (n + 2 <= limit && input[1] >= 0xdc00 && input[1] <= 0xdfff) {
                out[n++] = *input; out[n++] = *++input;
            }
        } else if (*input >= 32 && *input != 127 && !(*input >= 0xdc00 && *input <= 0xdfff)) out[n++] = *input;
    }
    while (n && out[n - 1] == L' ') --n;
    out[n] = 0;
}
static int valid_preference_flags(unsigned long flags) { return (flags & ~((unsigned long)PREF_SUPPORTED)) == 0; }
static int set_preferences(unsigned flags, int compact, const wchar_t *prefix) {
    prefs.flags = flags & PREF_SUPPORTED; prefs.compact = compact != 0;
    clean_text(prefix, prefs.prefix, 48);
    return 1;
}
static void set_templates(const wchar_t *line2, const wchar_t *line3) {
    clean_text(line2, prefs.line2, 120); clean_text(line3, prefs.line3, 120);
}
static int save_preferences(const wchar_t *path) {
    wchar_t flags[16], compact[4];
    swprintf_s(flags, 16, L"%u", prefs.flags); swprintf_s(compact, 4, L"%d", prefs.compact);
    return WritePrivateProfileStringW(L"presence", L"flags", flags, path) &&
        WritePrivateProfileStringW(L"presence", L"compact", compact, path) &&
        WritePrivateProfileStringW(L"presence", L"prefix", prefs.prefix, path) &&
        WritePrivateProfileStringW(L"presence", L"line2", prefs.line2, path) &&
        WritePrivateProfileStringW(L"presence", L"line3", prefs.line3, path) &&
        WritePrivateProfileStringW(L"presence", L"schema", L"4", path);
}
static void load_preferences(const wchar_t *path) {
    reset_preferences();
    wchar_t prefix[49];
    unsigned flags = GetPrivateProfileIntW(L"presence", L"flags", PREF_ALL, path);
    const unsigned schema = GetPrivateProfileIntW(L"presence", L"schema", 0, path);
    if (schema < 2 && (flags & PREF_DISTRICT)) flags |= PREF_CITY;
    if (schema < 3 && (flags & PREF_ACTIVITY)) flags |= PREF_FOOT;
    if (schema < 4 && (flags & PREF_ACTIVITY)) flags |= PREF_SWIMMING;
    int compact = GetPrivateProfileIntW(L"presence", L"compact", 0, path);
    GetPrivateProfileStringW(L"presence", L"prefix", L"", prefix, 49, path);
    set_preferences(flags, compact, prefix);
    wchar_t line2[121], line3[121];
    GetPrivateProfileStringW(L"presence", L"line2", L"", line2, 121, path);
    GetPrivateProfileStringW(L"presence", L"line3", L"", line3, 121, path);
    if (schema < 2 && (flags & PREF_CHARACTER) && (wcsstr(line2, L"{character}") || wcsstr(line3, L"{character}")))
        prefs.flags |= PREF_CHARACTER_NAME;
    set_templates(line2, line3);
}
static void initialize_preferences(void) {
    wchar_t folder[MAX_PATH];
    DWORD n = GetEnvironmentVariableW(L"LOCALAPPDATA", folder, MAX_PATH);
    if (!n || n >= MAX_PATH || n + 38 >= MAX_PATH) return;
    wcscat_s(folder, MAX_PATH, L"\\DiscordPresence");
    if (!CreateDirectoryW(folder, NULL) && GetLastError() != ERROR_ALREADY_EXISTS) return;
    swprintf_s(preferences_file, MAX_PATH, L"%ls\\preferences.ini", folder);
    load_preferences(preferences_file);
}
static int persist_preferences(void) {
    if (!preferences_file[0]) return 0;
    HANDLE f = CreateFileW(preferences_file, GENERIC_WRITE, FILE_SHARE_READ, NULL, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, NULL);
    if (f != INVALID_HANDLE_VALUE) {
        const unsigned short bom = 0xfeff; DWORD written;
        WriteFile(f, &bom, sizeof bom, &written, NULL); CloseHandle(f);
    }
    return save_preferences(preferences_file);
}
