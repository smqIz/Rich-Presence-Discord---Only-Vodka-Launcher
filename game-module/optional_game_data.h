#pragma once
// Read-only game data research from IkBrian/VI-Presence (MIT).
// See docs/VI-PRESENCE-LICENSE.txt. Layout is specific to build 1.0.2.1.

namespace optional_game_data {
struct Money { int cash, bank, bag; };

static bool read_money(uintptr_t object, uintptr_t expected_class, Money &money) {
    struct HudTotals { uintptr_t type; int cash, bank; unsigned char reserved[32]; int bag; };
    static_assert(offsetof(HudTotals, bag) == 0x30);
    HudTotals data{};
    unsigned type = 0;
    if (!mission_reader::read(object, data) || data.type != expected_class ||
        !mission_reader::read(data.type + 0x18, type) || type != 0x8DEBFB98u ||
        data.cash < 0 || data.bank < 0 || data.bag < 0) return false;
    money = {data.cash, data.bank, data.bag};
    return true;
}

// Scan only a small portion of the verified heap each tick. No large allocation
// or full-heap search on the game thread. Unknown or ambiguous results stay absent.
static bool money(Money &out, bool enabled) {
    static uintptr_t image = 0, heap = 0, cursor = 0, end = 0, object = 0, cls = 0;
    static ULONGLONG retry = 0;
    static bool ambiguous = false;
    static uintptr_t rejected[4096]{};
    if (!enabled) { heap = cursor = end = object = cls = 0; retry = 0; return false; }
    const ULONGLONG now = GetTickCount64();
    if (image != mission_reader::validated_image) {
        image = mission_reader::validated_image;
        heap = cursor = end = object = cls = 0; retry = 0;
    }
    if (!image) return false;
    uintptr_t current_heap = 0;
    if (!mission_reader::read(image + 0xABCE1E8, current_heap) || !current_heap) return false;
    if (heap != current_heap) { heap = current_heap; cursor = end = object = cls = 0; retry = 0; }
    if (object && !cursor && !ambiguous && read_money(object, cls, out)) return true;
    if (!cursor) {
        if (now < retry) return false;
        MEMORY_BASIC_INFORMATION region{};
        if (!VirtualQuery((void *)heap, &region, sizeof region) || region.State != MEM_COMMIT ||
            region.Protect & (PAGE_NOACCESS | PAGE_GUARD)) return false;
        const uintptr_t region_end = (uintptr_t)region.BaseAddress + region.RegionSize;
        if (region_end <= heap) return false;
        end = heap + (region_end - heap < (64u << 20) ? region_end - heap : (64u << 20));
        cursor = heap; object = cls = 0; ambiguous = false;
        memset(rejected, 0, sizeof rejected);
    }
    static uintptr_t candidates[32768];
    const size_t count = (end - cursor) / sizeof(uintptr_t) < 32768 ? (end - cursor) / sizeof(uintptr_t) : 32768;
    if (!count || !mission_reader::read_bytes(cursor, candidates, count * sizeof(uintptr_t))) {
        cursor = 0; object = 0; retry = now + 30000; return false;
    }
    const ULONGLONG deadline = GetTickCount64() + 2;
    size_t i = 0;
    const size_t scan_count = count > 6 && cursor + count * sizeof(uintptr_t) < end ? count - 6 : count;
    for (; i < scan_count; ++i) {
        if (i && (i & 63) == 0 && GetTickCount64() >= deadline) break;
        uintptr_t v = candidates[i];
        if (v < 0x10000 || v > 0x7FFFFFFFFFFFull || (v & 7) || (v >= heap && v < end) ||
            (v >= image && v < image + mission_reader::image_size)) continue;
        if (i + 6 < count) {
            int cash, bank, bag;
            memcpy(&cash, &candidates[i + 1], 4); memcpy(&bank, (const char *)&candidates[i + 1] + 4, 4);
            memcpy(&bag, &candidates[i + 6], 4);
            if (cash < 0 || bank < 0 || bag < 0) continue;
        }
        if (cls && v != cls) continue;
        const unsigned slot = unsigned((v >> 4) ^ (v >> 16)) & 4095u;
        if (rejected[slot] == v) continue;
        unsigned type = 0;
        if (!mission_reader::read(v + 0x18, type) || type != 0x8DEBFB98u) { rejected[slot] = v; continue; }
        Money sample{};
        if (!read_money(cursor + i * sizeof(uintptr_t), v, sample)) continue;
        if (object && object != cursor + i * sizeof(uintptr_t)) { ambiguous = true; break; }
        object = cursor + i * sizeof(uintptr_t); cls = v;
    }
    cursor += i * sizeof(uintptr_t);
    if (ambiguous || cursor + sizeof(uintptr_t) > end) {
        cursor = 0; retry = now + 30000;
        return object && !ambiguous && read_money(object, cls, out);
    }
    return false;
}

// The save header is the game's persisted completion value. Do not select saves
// from another launcher. Only an explicitly provided current launcher data root
// is searched, and only the known save container format is accepted.
static void newest_save(const std::wstring &dir, const wchar_t *const *pattern, std::wstring &path, FILETIME &newest) {
    WIN32_FIND_DATAW data{};
    HANDLE search = FindFirstFileW((dir + L"\\" + *pattern).c_str(), &data);
    if (search == INVALID_HANDLE_VALUE) return;
    do {
        if (data.cFileName[0] == L'.' || (data.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT)) continue;
        std::wstring candidate = dir + L"\\" + data.cFileName;
        if (pattern[1]) {
            if (data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) newest_save(candidate, pattern + 1, path, newest);
        } else if (!(data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && CompareFileTime(&data.ftLastWriteTime, &newest) > 0) {
            newest = data.ftLastWriteTime; path = candidate;
        }
    } while (FindNextFileW(search, &data));
    FindClose(search);
}
static float read_saved_progress(const wchar_t *module_path) {
    float progress = -1;
    wchar_t root[MAX_PATH]{};
    DWORD len = GetEnvironmentVariableW(L"LARP_DATA_DIR", root, MAX_PATH);
    if (!len || len >= MAX_PATH) len = GetEnvironmentVariableW(L"VODKA_DATA_DIR", root, MAX_PATH);
    if (!len || len >= MAX_PATH) {
        wchar_t process[MAX_PATH] = {};
        GetModuleFileNameW(NULL, process, MAX_PATH);
        std::wstring name = process;
        // Use the known runner only when its path or process identifies it.
        // An unknown runner never receives a percentage from an unrelated save.
        name += L" "; name += module_path;
        for (auto &ch : name) ch = (wchar_t)towlower(ch);
        const wchar_t *environment = nullptr, *suffix = nullptr;
        if (name.find(L"vodka") != std::wstring::npos) { environment = L"APPDATA"; suffix = L"\\app.skuza.vodka\\data"; }
        else if (name.find(L"victory") != std::wstring::npos) { environment = L"LOCALAPPDATA"; suffix = L"\\victory\\data"; }
        if (environment) {
            len = GetEnvironmentVariableW(environment, root, MAX_PATH);
            if (len && len + wcslen(suffix) < MAX_PATH) wcscat_s(root, suffix);
            else len = 0;
        }
    }
    if (!len || len >= MAX_PATH) return progress;
    const wchar_t *const pattern[] = {L"7952987A", L"saves", L"*", L"*", L"SARC*", L"v*", L"0", nullptr};
    std::wstring path; FILETIME newest{};
    newest_save(root, pattern, path, newest);
    if (path.empty()) return progress;
    HANDLE file = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
    if (file == INVALID_HANDLE_VALUE) return progress;
    unsigned char header[0x15c]{}; DWORD size = 0;
    if (ReadFile(file, header, sizeof header, &size, nullptr) && size == sizeof header && !memcmp(header, "ASAV", 4)) {
        float value; memcpy(&value, header + 0x158, sizeof value);
        if (std::isfinite(value) && value >= 0 && value <= 100) progress = value;
    }
    CloseHandle(file);
    return progress;
}
struct ProgressTask { HMODULE module; unsigned generation; wchar_t path[MAX_PATH]; };
static std::atomic<float> cached_progress{-1};
static std::atomic<bool> progress_busy{false};
static std::atomic<unsigned> progress_generation{0};
static DWORD WINAPI progress_worker(void *arg) {
    auto *task = static_cast<ProgressTask *>(arg);
    float value = -1;
    try { value = read_saved_progress(task->path); } catch (...) {}
    if (progress_generation.load() == task->generation) cached_progress.store(value);
    HMODULE module = task->module;
    delete task;
    progress_busy.store(false);
    FreeLibraryAndExitThread(module, 0);
    return 0;
}
static float saved_progress(bool enabled, const wchar_t *module_path) {
    static ULONGLONG next = 0;
    static bool was_enabled = false;
    if (!enabled) {
        if (was_enabled) { ++progress_generation; cached_progress.store(-1); }
        was_enabled = false; next = 0;
        return -1;
    }
    was_enabled = true;
    const ULONGLONG now = GetTickCount64();
    if (now >= next && !progress_busy.exchange(true)) {
        next = now + 30000;
        HMODULE module = nullptr;
        auto *task = new(std::nothrow) ProgressTask{};
        if (task && GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS,
            reinterpret_cast<LPCWSTR>(&progress_worker), &module)) {
            task->module = module; task->generation = progress_generation.load();
            wcscpy_s(task->path, module_path);
            HANDLE thread = CreateThread(nullptr, 0, progress_worker, task, 0, nullptr);
            if (thread) { CloseHandle(thread); return cached_progress.load(); }
            FreeLibrary(module);
        }
        delete task; progress_busy.store(false);
    }
    return cached_progress.load();
}
}

