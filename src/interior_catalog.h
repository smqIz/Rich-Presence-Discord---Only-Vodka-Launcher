/* Locally downloaded reference names. Never perform network I/O in a tick. */
static int valid_interior_hash(const wchar_t *hash) {
    size_t length = wcslen(hash);
    if ((length != 10 && length != 18) || _wcsnicmp(hash, L"0x", 2)) return 0;
    for (size_t i = 2; i < length; ++i)
        if (!iswxdigit(hash[i])) return 0;
    return 1;
}
static void interior_name_from_file(const wchar_t *path, const wchar_t *hash,
                                    int has_origin, double x, double y, double z,
                                    wchar_t *name, size_t capacity) {
    name[0] = 0;
    if (!valid_interior_hash(hash)) return;
    FILE *file = NULL;
    if (_wfopen_s(&file, path, L"rt, ccs=UNICODE") || !file) return;
    wchar_t line[256], origin_name[100] = L"", legacy_name[100] = L"";
    int ambiguous = 0, legacy_ambiguous = 0;
    for (unsigned i = 0; i < 4096 && fgetws(line, 256, file); ++i) {
        wchar_t *value = wcschr(line, L'\t');
        if (!value) continue;
        *value++ = 0;
        if (!valid_interior_hash(line)) continue;
        wchar_t *coordinates = wcschr(value, L'\t');
        if (coordinates) *coordinates++ = 0;
        value[wcscspn(value, L"\r\n")] = 0;
        if (!*value || wcslen(value) >= capacity || wcslen(value) >= 100) continue;
        if (!_wcsicmp(line, hash)) {
            wcscpy_s(name, capacity, value);
            break;
        }
        wchar_t *legacy = coordinates ? wcsrchr(coordinates, L'\t') : NULL;
        if (legacy) {
            ++legacy;
            legacy[wcscspn(legacy, L"\r\n")] = 0;
        }
        if (wcslen(hash) == 10 &&
            ((wcslen(line) == 18 && !_wcsicmp(line + 10, hash + 2)) ||
             (legacy && !_wcsicmp(legacy, hash)))) {
            if (legacy_name[0] && _wcsicmp(legacy_name, value)) legacy_ambiguous = 1;
            else wcscpy_s(legacy_name, 100, value);
        }
        if (!has_origin || !coordinates) continue;
        double a, b, c;
        if (swscanf_s(coordinates, L"%lf\t%lf\t%lf", &a, &b, &c) != 3) continue;
        double dx = x - a, dy = y - b, dz = z - c;
        /* Compare the game's confirmed interior origin, never the player
           position. Overlapping catalogue names remain unresolved. */
        if (!(dx * dx + dy * dy + dz * dz <= 4.0)) continue;
        if (origin_name[0] && _wcsicmp(origin_name, value)) ambiguous = 1;
        else wcscpy_s(origin_name, 100, value);
    }
    fclose(file);
    if (!name[0] && !legacy_ambiguous && legacy_name[0]) wcscpy_s(name, capacity, legacy_name);
    if (!name[0] && !ambiguous && origin_name[0]) wcscpy_s(name, capacity, origin_name);
}
static void lookup_interior_name(const wchar_t *hash, int has_origin, double x, double y, double z,
                                 wchar_t *name, size_t capacity) {
    static ULONGLONG retry_at;
    static wchar_t previous_hash[19], previous_name[100], previous_path[MAX_PATH];
    static int previous_has_origin;
    static double previous_x, previous_y, previous_z;
    if (!valid_interior_hash(hash) || !config[0]) return;
    /* Confirmed in-game on build 1.0.2.1: interior proxy hash for Y Hotel. */
    if (!_wcsicmp(hash, L"0x57E10E2F") || !_wcsicmp(hash, L"0xC5BDD78557E10E2F")) {
        wcscpy_s(name, capacity, L"Y Hotel");
        return;
    }
    wchar_t path[MAX_PATH];
    wcscpy_s(path, MAX_PATH, config);
    wchar_t *slash = wcsrchr(path, L'\\');
    if (!slash || wcscpy_s(slash + 1, MAX_PATH - (slash + 1 - path),
                           L"interior-names-v3.tsv")) return;
    ULONGLONG now = GetTickCount64();
    if (_wcsicmp(previous_hash, hash) || _wcsicmp(previous_path, path) ||
        previous_has_origin != has_origin || previous_x != x || previous_y != y || previous_z != z ||
        (!previous_name[0] && now >= retry_at)) {
        wcscpy_s(previous_hash, 19, hash);
        wcscpy_s(previous_path, MAX_PATH, path);
        previous_has_origin = has_origin;
        previous_x = x; previous_y = y; previous_z = z;
        interior_name_from_file(path, hash, has_origin, x, y, z, previous_name, 100);
        retry_at = now + 30000;
    }
    if (previous_name[0]) wcscpy_s(name, capacity, previous_name);
}
