/* Locally downloaded reference names. Never perform network I/O in a tick. */
static int valid_interior_hash(const wchar_t *hash) {
    if (wcslen(hash) != 10 || _wcsnicmp(hash, L"0x", 2)) return 0;
    for (int i = 2; i < 10; ++i)
        if (!iswxdigit(hash[i])) return 0;
    return 1;
}
static void interior_name_from_file(const wchar_t *path, const wchar_t *hash,
                                    wchar_t *name, size_t capacity) {
    name[0] = 0;
    if (!valid_interior_hash(hash)) return;
    FILE *file = NULL;
    if (_wfopen_s(&file, path, L"rt, ccs=UNICODE") || !file) return;
    wchar_t line[256];
    for (unsigned i = 0; i < 4096 && fgetws(line, 256, file); ++i) {
        if (_wcsnicmp(line, hash, 10) || line[10] != L'\t') continue;
        wchar_t *value = line + 11;
        value[wcscspn(value, L"\r\n\t")] = 0;
        if (*value && wcslen(value) < capacity)
            wcscpy_s(name, capacity, value);
        break;
    }
    fclose(file);
}
static void lookup_interior_name(const wchar_t *hash, wchar_t *name, size_t capacity) {
    static ULONGLONG retry_at;
    static wchar_t previous_hash[11], previous_name[100], previous_path[MAX_PATH];
    if (!valid_interior_hash(hash) || !config[0]) return;
    wchar_t path[MAX_PATH];
    wcscpy_s(path, MAX_PATH, config);
    wchar_t *slash = wcsrchr(path, L'\\');
    if (!slash || wcscpy_s(slash + 1, MAX_PATH - (slash + 1 - path),
                           L"interior-names-v1.tsv")) return;
    ULONGLONG now = GetTickCount64();
    if (_wcsicmp(previous_hash, hash) || _wcsicmp(previous_path, path) ||
        (!previous_name[0] && now >= retry_at)) {
        wcscpy_s(previous_hash, 11, hash);
        wcscpy_s(previous_path, MAX_PATH, path);
        interior_name_from_file(path, hash, previous_name, 100);
        retry_at = now + 30000;
    }
    if (previous_name[0]) wcscpy_s(name, capacity, previous_name);
}
