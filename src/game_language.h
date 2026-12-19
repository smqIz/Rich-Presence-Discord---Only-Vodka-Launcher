#pragma once
/* GTA language IDs follow the documented GTA localization order. Unknown IDs
   are deliberately omitted so the desktop can use its Windows fallback. */
static const char *game_language_code(int id) {
    static const char *codes[] = {
        "en", "fr", "de", "it", "es", "pt", "pl", "ru", "ko",
        "zh-TW", "ja", "es-MX", "zh-CN"
    };
    return id >= 0 && id < (int)(sizeof codes / sizeof codes[0]) ? codes[id] : 0;
}
