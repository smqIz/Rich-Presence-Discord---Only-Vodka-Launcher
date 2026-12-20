// Game scripting module for the ViceHook SDK. No zone calibration or hotkeys.
#include "natives.h"
#include <cmath>
#include <cstdio>
#include <cstring>
#include <cwchar>
#include <cstdarg>
#include "../src/game_language.h"
#include "../src/vehicle_classes.h"

static wchar_t destination[MAX_PATH];
static const char *current_language = nullptr;
static bool append_json(char *buffer, size_t capacity, const char *format, ...) {
    size_t used = strlen(buffer);
    if (used >= capacity) return false;
    va_list args;
    va_start(args, format);
    int n = vsnprintf(buffer + used, capacity - used, format, args);
    va_end(args);
    return n >= 0 && (size_t)n < capacity - used;
}
// Keep the feed fresh without rewriting unchanged state on every sample.
static void write_status(const char *json) {
    static char previous[1024] = {};
    static ULONGLONG last_write = 0;
    ULONGLONG now = GetTickCount64();
    if (now >= last_write) {
        ULONGLONG elapsed = now - last_write;
        /* Keep the feed fresh within its five-second expiry. */
        if (!strcmp(previous, json) && elapsed < 3000) return;
        /* Coalesce movement samples, while menu transitions remain immediate. */
        const char *old_activity = strstr(previous, "\"activity\"");
        const char *new_activity = strstr(json, "\"activity\"");
        if (old_activity && new_activity && !strcmp(old_activity, new_activity) && elapsed < 500) return;
    }
    wchar_t tmp[MAX_PATH + 8];
    if (swprintf_s(tmp, L"%ls.tmp", destination) < 0) return;
    FILE *f = nullptr;
    if (_wfopen_s(&f, tmp, L"wb") || !f) return;
    bool written = fputs(json, f) >= 0 && fputc('\n', f) != EOF;
    if (fclose(f) == 0 && written && MoveFileExW(tmp, destination, MOVEFILE_REPLACE_EXISTING)) {
        strcpy_s(previous, json);
        last_write = now;
    }
}

// Match only explicitly recognized model names. Unknown models stay unnamed.
static uint32_t model_hash(const char *s) {
    uint32_t h = 0;
    while (*s) {
        unsigned char c = (unsigned char)*s++;
        if (c >= 'A' && c <= 'Z') c += 'a' - 'A';
        h += c; h += h << 10; h ^= h >> 6;
    }
    h += h << 3; h ^= h >> 11; h += h << 15;
    return h;
}
#include "mission_reader.h"
// Character identifiers documented by VI-Presence and VISE for build 1.0.2.1.
static const char *character_name() {
    uint32_t character = (uint32_t)PLAYER::VI_GET_PLAYER_CHARACTER_HASH(PLAYER::GET_PLAYER_INDEX());
    if (character == 0x072B3FF4u) return "Jason";
    if (character == 0xD058819Fu) return "Lucia";
    return nullptr;
}
static const char *vehicle_mode(Hash model) {
    if (VEHICLE::IS_THIS_MODEL_A_BOAT(model)) return "boat";
    if (model == model_hash("maverick") || model == model_hash("buzzard")) return "helicopter";
    if (model == model_hash("bati")) return "motorcycle";
    if (model == model_hash("sultan") || model == model_hash("adder") ||
        model == model_hash("banshee") || model == model_hash("comet")) return "driving";
    return "vehicle";
}
static const char *classify_vehicle(Vehicle vehicle, Hash model) {
    constexpr uint64_t class_native = 0x29439776AAA00A62ull;
    static const bool class_available = nativeExists(class_native);
    if (class_available) {
        const char *mode = presence_vehicle_class_mode(vh::invoke<int>(class_native, vehicle));
        if (mode) return mode;
    }
    return vehicle_mode(model);
}
static const char *vehicle_name(Hash model) {
    struct Name { const char *model; const char *label; };
    static const Name known[] = {{"sultan", "Sultan"}, {"adder", "Adder"},
        {"banshee", "Banshee"}, {"comet", "Comet"}, {"bati", "Bati"},
        {"buzzard", "Buzzard"}, {"dinghy", "Dinghy"}, {"maverick", "Maverick"}};
    for (const Name &n : known) if (model == model_hash(n.model)) return n.label;
    return nullptr;
}
// Some builds do not expose the GTA V pause native. In that case track
// the game's pause key and controller Start through ViceHook's input API.
using PauseKeyHandler = void (*)(DWORD, WORD, BYTE, BOOL, BOOL, BOOL, BOOL);
using RegisterPauseKey = void (*)(PauseKeyHandler);
struct PausePadState { WORD buttons; BYTE leftTrigger, rightTrigger; SHORT lx, ly, rx, ry; };
using ReadPausePad = BOOL (*)(PausePadState *);
static RegisterPauseKey unregister_pause_key = nullptr;
static ReadPausePad read_pause_pad = nullptr;
static volatile LONG pause_presses = 0;
static bool inferred_pause = false;
static bool native_pause_available = false;
static bool pause_input_registered = false;
static bool start_was_down = false;
static void pause_key_event(DWORD key, WORD, BYTE, BOOL, BOOL, BOOL was_down, BOOL is_up) {
    // ViceHook delivers VK_GAMEPAD_MENU (0xCF) even for presses shorter than a poll.
    if ((key == VK_ESCAPE || key == 0xCF) && !was_down && !is_up) InterlockedIncrement(&pause_presses);
}
static void setup_pause_tracking() {
    constexpr uint64_t id = 0xB0034A223497FFCBull;
    native_pause_available = nativeExists(id) != FALSE;
    if (native_pause_available) return;
    HMODULE hook = GetModuleHandleW(L"ViceHook.dll");
    if (!hook) return;
    auto reg = (RegisterPauseKey)GetProcAddress(hook, "keyboardHandlerRegister");
    unregister_pause_key = (RegisterPauseKey)GetProcAddress(hook, "keyboardHandlerUnregister");
    read_pause_pad = (ReadPausePad)GetProcAddress(hook, "getPadState");
    if (reg && unregister_pause_key) {
        reg(pause_key_event);
        pause_input_registered = true;
    }
    logLine("DiscordPresenceData: pause native unavailable; using pause input tracking when supported");
}
static void update_pause_tracking() {
    if (native_pause_available) return;
    LONG presses = InterlockedExchange(&pause_presses, 0);
    PausePadState pad = {};
    bool start_down = !pause_input_registered && read_pause_pad && read_pause_pad(&pad) && (pad.buttons & 0x0010);
    if (!pause_input_registered && start_down && !start_was_down) ++presses;
    start_was_down = start_down;
    if (presses & 1) inferred_pause = !inferred_pause;
}
static bool pause_open() {
    return native_pause_available ? vh::invoke<BOOL>(0xB0034A223497FFCBull) != FALSE : inferred_pause;
}
static void stop_pause_tracking() {
    if (pause_input_registered && unregister_pause_key) unregister_pause_key(pause_key_event);
    pause_input_registered = false;
}
static void publish_menu(const char *mode) {
    char json[256] = {};
    if (!append_json(json, sizeof json, "{\"activity\":{\"mode\":\"%s\"}", mode)) return;
    if (current_language && !append_json(json, sizeof json, ",\"language\":\"%s\"", current_language)) return;
    if (append_json(json, sizeof json, "}")) write_status(json);
}
static void publish_pause() { publish_menu("pause_menu"); }
static void publish_loading() { publish_menu("loading"); }
static int read_wanted_level(Ped player) { 
    return PLAYER::GET_PLAYER_WANTED_LEVEL(player);
}
static int player_interior(Ped player) {
    constexpr uint64_t from_entity = 0xA89B909E4BE89767ull;
    constexpr uint64_t valid_interior = 0xA6086093FE83E4CEull;
    static const bool available = nativeExists(from_entity) && nativeExists(valid_interior);
    if (!available) return 0;
    int interior = INTERIOR::GET_INTERIOR_FROM_ENTITY(player);
    return interior != 0 && INTERIOR::IS_VALID_INTERIOR(interior) ? interior : 0;
}
static Hash interior_name_hash(int interior, Vector3 &origin) {
    static int previous = 0;
    static Hash hash = 0;
    static Vector3 cached_origin = {};
    constexpr uint64_t native = 0xC3D4FD797BAE1782ull;
    static const bool available = nativeExists(native);
    if (interior != previous) {
        previous = interior;
        hash = 0;
        cached_origin = {};
        if (interior && available) {
            alignas(16) Vector3 position = {};
            Any returned_hash = 0;
            INTERIOR::GET_INTERIOR_LOCATION_AND_NAMEHASH(
                interior, reinterpret_cast<Any>(&position), reinterpret_cast<Any>(&returned_hash));
            hash = static_cast<Hash>(returned_hash);
            cached_origin = position;
        }
    }
    origin = cached_origin;
    return hash;
}
// A controller Back press, a submenu or a missed key-up can desynchronize
// the input fallback. Only override inferred pause after sustained motion.
static bool still_paused(bool paused) {
    static bool anchored = false;
    static float x, y;
    static unsigned moving = 0;
    if (!paused || native_pause_available || CAM::IS_SCREEN_FADED_OUT()) {
        anchored = false;
        moving = 0;
        return paused;
    }
    Ped player = PLAYER::PLAYER_PED_ID();
    if (!player.valid()) { anchored = false; moving = 0; return true; }
    Vector3 pos = ENTITY::GET_ENTITY_COORDS(player, FALSE);
    if (!std::isfinite(pos.x) || !std::isfinite(pos.y) || (pos.x == 0 && pos.y == 0)) {
        anchored = false;
        moving = 0;
        return true;
    }
    float dx = pos.x - x, dy = pos.y - y;
    moving = anchored && dx * dx + dy * dy > 0.01f ? moving + 1 : 0;
    x = pos.x;
    y = pos.y;
    anchored = true;
    if (moving < 3) return true;
    anchored = false;
    moving = 0;
    inferred_pause = false;
    return false;
}
static void publish(bool paused) {
    constexpr uint64_t language_native = 0x397CA033246E825Aull;
    static const bool language_available = nativeExists(language_native);
    current_language = language_available ?
        game_language_code(LOCALIZATION::GET_CURRENT_LANGUAGE()) : nullptr;
    if (CAM::IS_SCREEN_FADED_OUT()) { publish_loading(); return; }
    if (paused) { publish_pause(); return; }
    Ped player = PLAYER::PLAYER_PED_ID();
    if (!player.valid()) {
        publish_menu("main_menu");
        return;
    }
    Vector3 pos = ENTITY::GET_ENTITY_COORDS(player, FALSE);
    if (!std::isfinite(pos.x) || !std::isfinite(pos.y) || !std::isfinite(pos.z) ||
        (pos.x == 0 && pos.y == 0 && pos.z == 0)) return;
    const char *character = character_name();
    bool on_mission = false;
    const char *mission = mission_reader::current(on_mission);
    const char *mode = nullptr;
    const char *vehicle = nullptr;
    Vehicle car = PED::GET_VEHICLE_PED_IS_USING(player, FALSE);
    if (car.valid()) {
        Hash model = ENTITY::GET_ENTITY_MODEL(car);
        vehicle = vehicle_name(model);
        // Prefer the vehicle class, then the bike native and model fallback.
        constexpr uint64_t bike_native = 0x94C74948338D2A83ull;
        static const bool bike_available = nativeExists(bike_native);
        mode = classify_vehicle(car, model);
        if (!strcmp(mode, "vehicle") && bike_available && PED::IS_PED_ON_ANY_BIKE(player))
            mode = "bike";
    } else if (PED::IS_PED_SWIMMING(player) || PED::IS_PED_SWIMMING_UNDER_WATER(player)) {
        mode = "swimming";
    } else if (PED::IS_PED_ON_FOOT(player)) { mode = "on_foot"; }
    // Keep the actual movement mode when no confirmed title is available.
    int hour = CLOCK::GET_CLOCK_HOURS(), minute = CLOCK::GET_CLOCK_MINUTES();
    int wanted = read_wanted_level(player);
    char json[1024] = {};
    if (!append_json(json, sizeof json, "{\"position\":{\"x\":%.3f,\"y\":%.3f,\"z\":%.3f},\"activity\":{", pos.x, pos.y, pos.z)) return;
    bool comma = false;
    if (mode) { if (!append_json(json, sizeof json, "\"mode\":\"%s\"", mode)) return; comma = true; }
    if (character) { if (!append_json(json, sizeof json, "%s\"character\":\"%s\"", comma ? "," : "", character)) return; comma = true; }
    if (vehicle) { if (!append_json(json, sizeof json, "%s\"vehicle\":\"%s\"", comma ? "," : "", vehicle)) return; comma = true; }
    if (on_mission && !mission) {
        if (!append_json(json, sizeof json, "%s\"mission_active\":true", comma ? "," : "")) return;
        comma = true;
    }
    if (mission) { if (!append_json(json, sizeof json, "%s\"mission\":\"%s\"", comma ? "," : "", mission)) return; comma = true; }
    if (wanted >= 0 && wanted <= 6) { if (!append_json(json, sizeof json, "%s\"wanted\":%d", comma ? "," : "", wanted)) return; comma = true; }
    if (hour >= 0 && hour < 24 && minute >= 0 && minute < 60)
        if (!append_json(json, sizeof json, "%s\"clock\":\"%02d:%02d\"", comma ? "," : "", hour, minute)) return;
    if (!append_json(json, sizeof json, "}")) return;
    /* A valid handle confirms entry. Resolve its stable name hash only on
       transitions and let the desktop process perform the catalogue lookup. */
    int interior = player_interior(player);
    Vector3 origin = {};
    Hash hash = interior_name_hash(interior, origin);
    if (interior) {
        if (!append_json(json, sizeof json, ",\"location\":{\"interior\":\"interior\"")) return;
        if (hash && !append_json(json, sizeof json, ",\"interior_hash\":\"0x%08lX\"", (unsigned long)hash)) return;
        if (hash && std::isfinite(origin.x) && std::isfinite(origin.y) && std::isfinite(origin.z) &&
            (origin.x != 0 || origin.y != 0 || origin.z != 0)) {
            if (!append_json(json, sizeof json, ",\"interior_origin\":{\"x\":%.3f,\"y\":%.3f,\"z\":%.3f}",
                             origin.x, origin.y, origin.z)) return;
        }
        if (!append_json(json, sizeof json, "}")) return;
    }
    if (current_language && !append_json(json, sizeof json, ",\"language\":\"%s\"", current_language)) return;
    if (append_json(json, sizeof json, "}")) write_status(json);
}
static void script_main() {
    bool warned = false;
    const bool supported = getGameVersion() == 1794606036u;
    if (supported) setup_pause_tracking();
    ULONGLONG last_sample = 0;
    bool last_paused = false;
    for (;;) {
        // The native module is validated for this build only. Other builds
        // continue to use the desktop application's general presence.
        if (supported) {
            update_pause_tracking();
            bool paused = pause_open();
            ULONGLONG now = GetTickCount64();
            if (paused != last_paused || now - last_sample >= 250) {
                paused = still_paused(paused);
                publish(paused);
                last_sample = now;
                last_paused = paused;
            }
            WAIT(100);
        }
        else {
            if (!warned) { logLine("DiscordPresenceData: unsupported game build"); warned = true; }
            WAIT(5000);
        }
    }
}
BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        DWORD n = GetModuleFileNameW(module, destination, MAX_PATH);
        if (!n || n >= MAX_PATH) return FALSE;
        wchar_t *slash = wcsrchr(destination, L'\\');
        if (!slash || (size_t)(slash + 1 - destination) + 22 >= MAX_PATH) return FALSE;
        wcscpy_s(slash + 1, MAX_PATH - (slash + 1 - destination), L"discord_presence.json");
        scriptRegister(module, script_main);
    } else if (reason == DLL_PROCESS_DETACH) {
        stop_pause_tracking();
        scriptUnregister(module);
    }
    return TRUE;
}
