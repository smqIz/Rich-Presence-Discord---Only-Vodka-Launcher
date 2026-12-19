#pragma once
// Read-only mission metadata for the documented 1.0.2.1 image.
// Research and title table: VISE (MIT), via VI-Presence. See docs/VISE-LICENSE.txt.
#include "mission_titles.h"
#include "mission_story_ids.h"
#include <cstdint>

namespace mission_reader {
template<class T> static bool read(uintptr_t address, T &value) {
    SIZE_T bytes = 0;
    return address && ReadProcessMemory(GetCurrentProcess(), (const void*)address,
        &value, sizeof(value), &bytes) && bytes == sizeof(value);
}
static bool read_bytes(uintptr_t address, void *out, SIZE_T size) {
    SIZE_T bytes = 0;
    return address && ReadProcessMemory(GetCurrentProcess(), (const void*)address,
        out, size, &bytes) && bytes == size;
}
static constexpr DWORD image_size = 184995840, timestamp = 0x6AF783D4;
static bool matches_image(uintptr_t base) {
    IMAGE_DOS_HEADER dos = {}; IMAGE_NT_HEADERS64 nt = {};
    return read(base, dos) && dos.e_magic == IMAGE_DOS_SIGNATURE &&
        dos.e_lfanew > 0 && dos.e_lfanew <= 0x800 &&
        read(base + dos.e_lfanew, nt) && nt.Signature == IMAGE_NT_SIGNATURE &&
        nt.FileHeader.TimeDateStamp == timestamp &&
        nt.OptionalHeader.Magic == IMAGE_NT_OPTIONAL_HDR64_MAGIC &&
        nt.OptionalHeader.SizeOfImage == image_size;
}
static uintptr_t find_image() {
    MEMORY_BASIC_INFORMATION region = {};
    uintptr_t cursor = 0;
    while (VirtualQuery((void*)cursor, &region, sizeof(region)) == sizeof(region)) {
        uintptr_t start = (uintptr_t)region.BaseAddress;
        if (region.State == MEM_COMMIT && !(region.Protect & (PAGE_GUARD | PAGE_NOACCESS)) &&
            region.AllocationBase == region.BaseAddress && region.RegionSize >= 0x1000 &&
            matches_image(start)) return start;
        uintptr_t next = start + region.RegionSize;
        if (next <= cursor) break;
        cursor = next;
    }
    return 0;
}
static uintptr_t resolve_flag(uintptr_t base) {
    unsigned char code[15] = {};
    uintptr_t setter = base + 0x03E95DE0;
    if (!read_bytes(setter, code, sizeof(code)) ||
        code[0] != 0x38 || code[1] != 0x0D || code[6] != 0x74 ||
        code[7] != 0x06 || code[8] != 0x88 || code[9] != 0x0D || code[14] != 0xC3) return 0;
    int32_t first = 0, second = 0;
    memcpy(&first, code + 2, 4); memcpy(&second, code + 10, 4);
    uintptr_t a = setter + 6 + first, b = setter + 14 + second;
    return a == b && a >= base && a < base + image_size ? a : 0;
}
// Samples at most once per second. Known running scripts can confirm a mission
// when the global flag is not set. Unknown scripts are never named.
static const char *current(bool &active) {
    static uintptr_t base = 0, flag = 0;
    static ULONGLONG next_search = 0, last_sample = 0;
    static const char *title = nullptr;
    static bool was_active = false;
    static DWORD pending_hash = 0;
    ULONGLONG now = GetTickCount64();
    if (last_sample && now - last_sample < 1000) { active = was_active; return title; }
    last_sample = now; title = nullptr; was_active = false; active = false;
    if (base && !matches_image(base)) { base = 0; flag = 0; }
    if (!base && now >= next_search) {
        base = find_image(); next_search = now + 30000;
        if (base) flag = resolve_flag(base);
    }
    unsigned char running = 0;
    const bool flag_active = flag && read(flag, running) && running == 1;
    active = was_active = flag_active;
    uintptr_t threads = 0; unsigned short count = 0;
    if (!read(base + 0x09DF7858, threads) || !threads ||
        !read(base + 0x09DF7860, count) || count > 2048) {
        pending_hash = 0; return nullptr;
    }
    static DWORD hashes[sizeof(MissionTitles) / sizeof(MissionTitles[0])] = {};
    static bool initialized = false;
    if (!initialized) {
        for (size_t j = 0; j < sizeof(hashes)/sizeof(hashes[0]); ++j)
            hashes[j] = model_hash(MissionTitles[j][0]);
        initialized = true;
    }
    DWORD candidate = 0;
    const char *candidate_title = nullptr, *script_title = nullptr, *story_title = nullptr;
    int story_priority = -1;
    for (unsigned short i = 0; i < count; ++i) {
        uintptr_t thread = 0; DWORD hash = 0, id = 0; unsigned char state = 0;
        if (!read(threads + sizeof(uintptr_t) * i, thread) || !thread ||
            !read(thread + 0x2B8, hash) || !read(thread + 0x344, state) ||
            !read(thread + 0x348, id) || !id || state >= 4) continue;
        // The third program GUID word carries the story identifier. The
        // script hash itself may belong to a shared story runner.
        if (flag_active && state == 2) {
            DWORD story_id = 0;
            if (read(thread + 0x420, story_id) && story_id) {
                for (const auto &entry : StoryMissionIds) {
                    if (entry.hash == story_id && entry.priority > story_priority) {
                        story_title = entry.title; story_priority = entry.priority;
                    }
                }
            }
        }
        for (size_t j = 0; j < sizeof(hashes)/sizeof(hashes[0]); ++j)
            if (hash == hashes[j]) {
                if (flag_active) { if (!script_title) script_title = MissionTitles[j][1]; break; }
                // Require two consecutive samples of an actively running script.
                if (state == 2 && !candidate) { candidate = hash; candidate_title = MissionTitles[j][1]; }
                break;
            }
    }
    if (flag_active) { pending_hash = 0; title = story_title ? story_title : script_title; return title; }
    if (!flag_active && candidate && candidate == pending_hash) {
        active = was_active = true; title = candidate_title;
    }
    pending_hash = flag_active ? 0 : candidate;
    return title;
}
}

