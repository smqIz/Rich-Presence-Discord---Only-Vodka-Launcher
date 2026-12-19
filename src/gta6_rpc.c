/*
 * gta6_rpc.dll : mod VODKA, Discord Rich Presence "Grand Theft Auto VI"
 *
 * Dossier "mods" a cote de vodka.exe : gta6_rpc.dll + gta6_rpc.ini
 * Tout se regle dans gta6_rpc.ini (Application ID, textes, images, zones,
 * raccourcis clavier). Le fichier est relu automatiquement.
 *
 * Zone affichee :
 *   1) automatique si position.json donne des coordonnees dans une zone [zones]
 *   2) sinon la zone choisie au clavier (Alt+1 .. Alt+6 par defaut)
 *   3) sinon default_zone
 */
#include <windows.h>
#include <ctype.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define MAX_ZONES 32
#define MAX_HOT 32
#define RETRY_MS 5000
#define MIN_GAP_MS 4000
#define PIN "\xF0\x9F\x93\x8D" /* emoji repere */

typedef struct { char name[64]; double x, y, r; } Zone;
typedef struct { char label[64]; int vk; int reset; } Hot;

typedef struct {
    char cid[64];
    char details[256], state[256];
    char large_image[64], large_text[256];
    char small_image[64], small_text[256];
    char posfile[MAX_PATH];
    char defzone[64];
    int interval;
    Zone zones[MAX_ZONES];
    int nzones;
    Hot hot[MAX_HOT];
    int nhot;
    int mod_alt, mod_ctrl, mod_shift, need_focus;
    int learn;
    double maxdist;
} Cfg;

static HMODULE g_mod;
static char g_ini[MAX_PATH];
static char g_log[MAX_PATH];
static char g_zones[MAX_PATH]; /* points appris : gta6_zones.txt */
static char g_dir[MAX_PATH];   /* dossier du DLL, avec "\" final */

#define MAX_ANCHORS 32768
typedef struct { char name[64]; double x, y; } Anchor;
static Anchor g_anch[MAX_ANCHORS];
static int g_nanch;

static void logf_(const char *fmt, ...) {
    if (!g_log[0]) return;
    FILE *f = fopen(g_log, "a");
    if (!f) return;
    time_t t = time(NULL);
    struct tm *tm = localtime(&t);
    char ts[32] = "";
    if (tm) strftime(ts, sizeof ts, "%H:%M:%S", tm);
    fprintf(f, "[%s] ", ts);
    va_list ap;
    va_start(ap, fmt);
    vfprintf(f, fmt, ap);
    va_end(ap);
    fputc('\n', f);
    fclose(f);
}

/* ---------------------------------------------------------- utilitaires */

static void trim(char *s) {
    size_t n = strlen(s);
    while (n && (s[n - 1] == '\r' || s[n - 1] == '\n' || s[n - 1] == ' ' || s[n - 1] == '\t')) s[--n] = 0;
    size_t lead = strspn(s, " \t");
    if (lead) memmove(s, s + lead, strlen(s + lead) + 1);
}

static void copy_str(char *dst, size_t cap, const char *src) {
    size_t n = strlen(src);
    if (n >= cap) n = cap - 1;
    memcpy(dst, src, n);
    dst[n] = 0;
}

static int init_ini_path(void) {
    DWORD n = GetModuleFileNameA(g_mod, g_ini, MAX_PATH);
    if (n == 0 || n >= MAX_PATH) return 0;
    char *slash = strrchr(g_ini, '\\');
    if (!slash || (size_t)(slash + 1 - g_ini) + 16 >= MAX_PATH) return 0;
    strcpy(slash + 1, "gta6_rpc.ini");
    size_t dl = (size_t)(slash + 1 - g_ini);
    memcpy(g_dir, g_ini, dl);
    g_dir[dl] = 0;
    strcpy(g_log, g_dir);
    strcat(g_log, "gta6_rpc.log");
    strcpy(g_zones, g_dir);
    strcat(g_zones, "gta6_zones.txt");
    return 1;
}

static const char *DEFAULT_ZONES[] = {"Vice City", "Leonida Keys", "Port Gellhorn", "Ambrosia", "Grassrivers", "Mount Kalaga"};

static void write_defaults(void) {
    if (GetFileAttributesA(g_ini) != INVALID_FILE_ATTRIBUTES) return;
    const char *f = g_ini;
    WritePrivateProfileStringA("discord", "client_id", "", f);
    WritePrivateProfileStringA("presence", "details", "{pin} {location}", f);
    WritePrivateProfileStringA("presence", "state", "En jeu - Playing via VODKA", f);
    WritePrivateProfileStringA("presence", "large_image", "gta6", f);
    WritePrivateProfileStringA("presence", "large_text", "Grand Theft Auto VI - {zone}", f);
    WritePrivateProfileStringA("presence", "small_image", "vodka", f);
    WritePrivateProfileStringA("presence", "small_text", "VODKA", f);
    WritePrivateProfileStringA("presence", "update_seconds", "15", f);
    WritePrivateProfileStringA("position", "file", "", f);
    WritePrivateProfileStringA("position", "default_zone", "Leonida", f);
    WritePrivateProfileStringA("position", "learn", "1", f);
    WritePrivateProfileStringA("position", "max_distance", "0", f);
    WritePrivateProfileStringA("hotkeys", "modifier", "ALT", f);
    WritePrivateProfileStringA("hotkeys", "require_game_focus", "1", f);
    for (int i = 0; i < 6; i++) {
        char key[2] = {(char)('1' + i), 0};
        WritePrivateProfileStringA("hotkeys", DEFAULT_ZONES[i], key, f);
    }
    WritePrivateProfileStringA("hotkeys", "reset", "0", f);
}

static int parse_vk(const char *s0) {
    char s[32];
    copy_str(s, sizeof s, s0);
    trim(s);
    for (char *p = s; *p; p++) *p = (char)toupper((unsigned char)*p);
    if (strlen(s) == 1) {
        if (s[0] >= '0' && s[0] <= '9') return s[0];
        if (s[0] >= 'A' && s[0] <= 'Z') return s[0];
    }
    int n = 0;
    if (s[0] == 'F' && sscanf(s + 1, "%d", &n) == 1 && n >= 1 && n <= 12) return VK_F1 + n - 1;
    if (strncmp(s, "NUMPAD", 6) == 0 && s[6] >= '0' && s[6] <= '9' && !s[7]) return VK_NUMPAD0 + (s[6] - '0');
    return 0;
}

static void add_hot(Cfg *c, const char *label, int vk, int reset) {
    if (c->nhot >= MAX_HOT) return;
    Hot *h = &c->hot[c->nhot++];
    copy_str(h->label, sizeof h->label, label);
    h->vk = vk;
    h->reset = reset;
}

static void load_hotkeys(Cfg *c) {
    const char *f = g_ini;
    char mod[64];
    GetPrivateProfileStringA("hotkeys", "modifier", "ALT", mod, sizeof mod, f);
    for (char *p = mod; *p; p++) *p = (char)toupper((unsigned char)*p);
    c->mod_alt = strstr(mod, "ALT") != NULL;
    c->mod_ctrl = strstr(mod, "CTRL") != NULL;
    c->mod_shift = strstr(mod, "SHIFT") != NULL;
    c->need_focus = (int)GetPrivateProfileIntA("hotkeys", "require_game_focus", 1, f);

    char sec[4096];
    GetPrivateProfileSectionA("hotkeys", sec, sizeof sec, f);
    char *p = sec;
    while (*p) {
        size_t len = strlen(p);
        char *eq = strchr(p, '=');
        if (eq) {
            *eq = 0;
            char key[64], val[64];
            copy_str(key, sizeof key, p);
            copy_str(val, sizeof val, eq + 1);
            trim(key);
            trim(val);
            if (_stricmp(key, "modifier") != 0 && _stricmp(key, "require_game_focus") != 0) {
                int vk = parse_vk(val);
                if (vk) {
                    if (_stricmp(key, "reset") == 0) add_hot(c, "", vk, 1);
                    else add_hot(c, key, vk, 0);
                }
            }
        }
        p += len + 1;
    }
    if (c->nhot == 0) { /* section absente : raccourcis par defaut Alt+1..6, Alt+0 = reset */
        for (int i = 0; i < 6; i++) add_hot(c, DEFAULT_ZONES[i], '1' + i, 0);
        add_hot(c, "", '0', 1);
    }
}

/* Optional per-zone display settings. Missing keys retain the general value.
 * An explicitly empty value disables the corresponding field.
 */
static void display_override(const char *section, const char *key,
                             char *value, size_t capacity) {
    char buffer[256];
    GetPrivateProfileStringA(section, key, value, buffer, sizeof buffer, g_ini);
    copy_str(value, capacity, buffer);
}

typedef struct {
    char region[64], city[64], district[64], street[64], venue[64], interior[64];
} DisplayLocation;
static DisplayLocation display_location;

static void load_display_overrides(Cfg *c, const char *zone) {
    char section[96];
    snprintf(section, sizeof section, "presence.%s", zone);
    display_override(section, "details", c->details, sizeof c->details);
    display_override(section, "state", c->state, sizeof c->state);
    display_override(section, "large_image", c->large_image, sizeof c->large_image);
    display_override(section, "large_text", c->large_text, sizeof c->large_text);
    display_override(section, "small_image", c->small_image, sizeof c->small_image);
    display_override(section, "small_text", c->small_text, sizeof c->small_text);
    snprintf(section, sizeof section, "location.%s", zone);
    memset(&display_location, 0, sizeof display_location);
    GetPrivateProfileStringA(section, "region", "", display_location.region, sizeof display_location.region, g_ini);
    GetPrivateProfileStringA(section, "city", "", display_location.city, sizeof display_location.city, g_ini);
    GetPrivateProfileStringA(section, "district", "", display_location.district, sizeof display_location.district, g_ini);
    GetPrivateProfileStringA(section, "street", "", display_location.street, sizeof display_location.street, g_ini);
    GetPrivateProfileStringA(section, "venue", "", display_location.venue, sizeof display_location.venue, g_ini);
    GetPrivateProfileStringA(section, "interior", "", display_location.interior, sizeof display_location.interior, g_ini);
}

static void load_cfg(Cfg *c) {
    memset(c, 0, sizeof *c);
    const char *f = g_ini;
    GetPrivateProfileStringA("discord", "client_id", "", c->cid, sizeof c->cid, f);
    GetPrivateProfileStringA("presence", "details", PIN " {location}", c->details, sizeof c->details, f);
    GetPrivateProfileStringA("presence", "state", "En jeu - Playing via VODKA", c->state, sizeof c->state, f);
    GetPrivateProfileStringA("presence", "large_image", "gta6", c->large_image, sizeof c->large_image, f);
    GetPrivateProfileStringA("presence", "large_text", "Grand Theft Auto VI - {zone}", c->large_text, sizeof c->large_text, f);
    GetPrivateProfileStringA("presence", "small_image", "vodka", c->small_image, sizeof c->small_image, f);
    GetPrivateProfileStringA("presence", "small_text", "VODKA", c->small_text, sizeof c->small_text, f);
    c->interval = (int)GetPrivateProfileIntA("presence", "update_seconds", 15, f);
    if (c->interval < 15) c->interval = 15; /* limite de debit Discord */
    GetPrivateProfileStringA("position", "file", "", c->posfile, sizeof c->posfile, f);
    GetPrivateProfileStringA("position", "default_zone", "Leonida", c->defzone, sizeof c->defzone, f);
    trim(c->cid);
    trim(c->posfile);

    c->learn = (int)GetPrivateProfileIntA("position", "learn", 1, f);
    {
        char md[32];
        GetPrivateProfileStringA("position", "max_distance", "0", md, sizeof md, f);
        c->maxdist = atof(md);
    }
    if (!c->posfile[0]) {
        const char *env = getenv("GTA6_POSITION_FILE");
        if (env && *env) copy_str(c->posfile, MAX_PATH, env);
        else snprintf(c->posfile, MAX_PATH, "%sposition.json", g_dir);
    }

    char sec[4096];
    GetPrivateProfileSectionA("zones", sec, sizeof sec, f);
    char *p = sec;
    while (*p && c->nzones < MAX_ZONES) {
        size_t len = strlen(p);
        char *eq = strchr(p, '=');
        if (eq) {
            *eq = 0;
            double x, y, r;
            if (sscanf(eq + 1, "%lf , %lf , %lf", &x, &y, &r) == 3) {
                Zone *z = &c->zones[c->nzones++];
                copy_str(z->name, sizeof z->name, p);
                z->x = x; z->y = y; z->r = r;
            }
        }
        p += len + 1;
    }
    load_hotkeys(c);
}

static int valid_client_id(const char *s) {
    if (!*s) return 0;
    for (; *s; s++) if (*s < '0' || *s > '9') return 0;
    return 1;
}

static int json_number(const char *text, const char *key, double *out) {
    char pat[16];
    snprintf(pat, sizeof pat, "\"%s\"", key);
    const char *p = strstr(text, pat);
    if (!p) return 0;
    p = strchr(p + strlen(pat), ':');
    if (!p) return 0;
    *out = atof(p + 1);
    return 1;
}

/* Points appris (gta6_zones.txt) : lignes "Nom=x,y". */
static void load_anchors(void) {
    g_nanch = 0;
    FILE *f = fopen(g_zones, "r");
    if (!f) return;
    char line[256];
    while (g_nanch < MAX_ANCHORS && fgets(line, sizeof line, f)) {
        trim(line);
        char *eq = strrchr(line, '=');
        if (!eq || eq == line) continue;
        *eq = 0;
        double x, y;
        if (sscanf(eq + 1, "%lf , %lf", &x, &y) != 2) continue;
        trim(line);
        if (!line[0]) continue;
        Anchor *a = &g_anch[g_nanch++];
        copy_str(a->name, sizeof a->name, line);
        a->x = x;
        a->y = y;
    }
    fclose(f);
}

/* Position du joueur ecrite par gta6_pos.asi. 0 si absente ou trop ancienne (> 2 min). */
static int read_position(const Cfg *c, double *x, double *y) {
    WIN32_FILE_ATTRIBUTE_DATA fad;
    if (!GetFileAttributesExA(c->posfile, GetFileExInfoStandard, &fad)) return 0;
    FILETIME nowft;
    GetSystemTimeAsFileTime(&nowft);
    ULARGE_INTEGER a, b;
    a.LowPart = nowft.dwLowDateTime;
    a.HighPart = nowft.dwHighDateTime;
    b.LowPart = fad.ftLastWriteTime.dwLowDateTime;
    b.HighPart = fad.ftLastWriteTime.dwHighDateTime;
    if (a.QuadPart > b.QuadPart && (a.QuadPart - b.QuadPart) > 120ULL * 10000000ULL) return 0;
    FILE *f = fopen(c->posfile, "r");
    if (!f) return 0;
    char buf[512];
    size_t n = fread(buf, 1, sizeof buf - 1, f);
    fclose(f);
    buf[n] = 0;
    return json_number(buf, "x", x) && json_number(buf, "y", y);
}

/* Zone d'apres la position : cercles [zones] du .ini, puis point appris le plus proche. */
static int auto_zone(const Cfg *c, char *out, size_t cap) {
    double x, y;
    if (!read_position(c, &x, &y)) return 0;
    double best = 1e300;
    int found = 0;
    for (int i = 0; i < c->nzones; i++) {
        double d = hypot(x - c->zones[i].x, y - c->zones[i].y);
        if (d <= c->zones[i].r && d < best) {
            best = d;
            copy_str(out, cap, c->zones[i].name);
            found = 1;
        }
    }
    if (found) return 1;
    for (int i = 0; i < g_nanch; i++) {
        double d = hypot(x - g_anch[i].x, y - g_anch[i].y);
        if (c->maxdist > 0 && d > c->maxdist) continue;
        if (d < best) {
            best = d;
            copy_str(out, cap, g_anch[i].name);
            found = 1;
        }
    }
    return found;
}

/* Raccourcis clavier : retourne 1 si la zone manuelle a change. */
static int poll_hotkeys(const Cfg *c, char *manual, size_t cap) {
    static unsigned char prev[MAX_HOT];
    static int warned_focus = 0;
    if ((c->mod_alt && !(GetAsyncKeyState(VK_MENU) & 0x8000)) ||
        (c->mod_ctrl && !(GetAsyncKeyState(VK_CONTROL) & 0x8000)) ||
        (c->mod_shift && !(GetAsyncKeyState(VK_SHIFT) & 0x8000))) {
        memset(prev, 0, sizeof prev);
        return 0;
    }
    int changed = 0;
    for (int i = 0; i < c->nhot; i++) {
        int down = (GetAsyncKeyState(c->hot[i].vk) & 0x8000) != 0;
        if (down && !prev[i]) {
            if (c->need_focus) {
                HWND fg = GetForegroundWindow();
                DWORD pid = 0;
                if (fg) GetWindowThreadProcessId(fg, &pid);
                if (pid != GetCurrentProcessId()) {
                    if (!warned_focus) {
                        logf_("raccourci detecte mais la fenetre au premier plan appartient au pid %lu (jeu : %lu). Mets require_game_focus=0 dans [hotkeys] si le jeu est bien devant.", pid, GetCurrentProcessId());
                        warned_focus = 1;
                    }
                    prev[i] = 1;
                    continue;
                }
            }
            if (c->hot[i].reset) {
                manual[0] = 0;
                logf_("zone manuelle reinitialisee");
            } else {
                copy_str(manual, cap, c->hot[i].label);
                logf_("zone choisie au clavier : %s", manual);
            }
            changed = 1;
        }
        prev[i] = (unsigned char)down;
    }
    return changed;
}

/* Remplace {zone} dans le modele. */
static void expand(const char *tmpl, const char *zone, char *out, size_t cap) {
    size_t o = 0;
    const char *location = display_location.interior[0] ? display_location.interior :
        display_location.venue[0] ? display_location.venue :
        display_location.street[0] ? display_location.street :
        display_location.district[0] ? display_location.district :
        display_location.city[0] ? display_location.city :
        display_location.region[0] ? display_location.region : zone;
    const char *tokens[] = {"{location}", "{region}", "{city}", "{district}",
                            "{street}", "{venue}", "{interior}"};
    const char *values[] = {location, display_location.region, display_location.city,
        display_location.district, display_location.street, display_location.venue,
        display_location.interior};
    for (const char *p = tmpl; *p && o + 1 < cap;) {
        int matched = 0;
        for (size_t i = 0; i < sizeof tokens / sizeof tokens[0]; i++) {
            size_t n = strlen(tokens[i]);
            if (strncmp(p, tokens[i], n) == 0) {
                for (const char *v = values[i]; *v && o + 1 < cap; v++) out[o++] = *v;
                p += n;
                matched = 1;
                break;
            }
        }
        if (matched) continue;
        if (strncmp(p, "{zone}", 6) == 0) {
            for (const char *z = zone; *z && o + 1 < cap; z++) out[o++] = *z;
            p += 6;
        } else if (strncmp(p, "{pin}", 5) == 0) { /* emoji repere, independant de l'encodage du .ini */
            for (const char *z = PIN; *z && o + 1 < cap; z++) out[o++] = *z;
            p += 5;
        } else {
            out[o++] = *p++;
        }
    }
    out[o] = 0;
}

static void json_escape(const char *src, char *dst, size_t cap) {
    size_t o = 0;
    for (; *src && o + 2 < cap; src++) {
        unsigned char ch = (unsigned char)*src;
        if (ch == '"' || ch == '\\') { dst[o++] = '\\'; dst[o++] = (char)ch; }
        else if (ch >= 0x20) dst[o++] = (char)ch;
    }
    dst[o] = 0;
}

/* Ajoute "key":"valeur" (echappee) a buf, sauf si valeur vide. */
static void add_kv(char *buf, size_t cap, const char *key, const char *tmpl, const char *zone) {
    char val[512], esc[1100];
    expand(tmpl, zone, val, sizeof val);
    if (!val[0]) return;
    json_escape(val, esc, sizeof esc);
    size_t len = strlen(buf);
    snprintf(buf + len, cap - len, "%s\"%s\":\"%s\"", len ? "," : "", key, esc);
}

/* ---------------------------------------------------------- Discord IPC */

static int send_frame(HANDLE h, DWORD op, const char *json) {
    DWORD len = (DWORD)strlen(json), written = 0;
    char *buf = (char *)malloc(8 + len);
    if (!buf) return 0;
    memcpy(buf, &op, 4);
    memcpy(buf + 4, &len, 4);
    memcpy(buf + 8, json, len);
    BOOL ok = WriteFile(h, buf, 8 + len, &written, NULL);
    free(buf);
    return ok && written == 8 + len;
}

static int read_frame(HANDLE h, char *out, size_t cap) {
    DWORD hdr[2], got = 0;
    if (out && cap) out[0] = 0;
    if (!ReadFile(h, hdr, 8, &got, NULL) || got != 8) return 0;
    DWORD left = hdr[1];
    size_t o = 0;
    char tmp[4096];
    while (left > 0) {
        DWORD want = left > sizeof tmp ? (DWORD)sizeof tmp : left;
        if (!ReadFile(h, tmp, want, &got, NULL) || got == 0) return 0;
        if (out && cap && o + 1 < cap) {
            size_t take = got;
            if (take > cap - 1 - o) take = cap - 1 - o;
            memcpy(out + o, tmp, take);
            o += take;
            out[o] = 0;
        }
        left -= got;
    }
    return 1;
}

static HANDLE open_pipe(int *idx, DWORD *err) {
    char path[64];
    *err = 0;
    for (int i = 0; i < 10; i++) {
        snprintf(path, sizeof path, "\\\\?\\pipe\\discord-ipc-%d", i);
        HANDLE h = CreateFileA(path, GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING, 0, NULL);
        if (h != INVALID_HANDLE_VALUE) { *idx = i; return h; }
        *err = GetLastError();
    }
    return INVALID_HANDLE_VALUE;
}

static void drop_pipe(HANDLE *h) {
    if (*h != INVALID_HANDLE_VALUE) CloseHandle(*h);
    *h = INVALID_HANDLE_VALUE;
}

static DWORD WINAPI worker(LPVOID unused) {
    (void)unused;
    if (!init_ini_path()) return 0;
    remove(g_log); /* journal neuf a chaque lancement */

    char exe[MAX_PATH] = "?";
    GetModuleFileNameA(NULL, exe, MAX_PATH);
    logf_("DLL charge dans : %s (pid %lu)", exe, GetCurrentProcessId());
    logf_("ini : %s", g_ini);
    write_defaults();

    long long start = (long long)time(NULL);
    HANDLE pipe = INVALID_HANDLE_VALUE;
    char connected_cid[64] = {0};
    char manual[64] = {0};
    char last_zone[64] = {0};
    unsigned long nonce = 0;
    int warned_id = 0, warned_pipe = 0, ok_logged = 0, cfg_logged = 0, pos_state = -1;
    ULONGLONG last_send = 0;
    char resp[600];

    for (;;) {
        Cfg c;
        load_cfg(&c);
        if (!cfg_logged) {
            logf_("raccourcis : %d (Alt=%d Ctrl=%d Shift=%d, focus requis=%d)", c.nhot, c.mod_alt, c.mod_ctrl, c.mod_shift, c.need_focus);
            cfg_logged = 1;
        }

        if (!valid_client_id(c.cid)) {
            if (!warned_id) {
                logf_("client_id invalide ou vide (lu : '%s'). Il doit etre uniquement des chiffres, sans espaces ni guillemets.", c.cid);
                warned_id = 1;
            }
            drop_pipe(&pipe);
            Sleep(RETRY_MS);
            continue;
        }
        if (warned_id) { logf_("client_id lu : %s", c.cid); warned_id = 0; }

        if (pipe != INVALID_HANDLE_VALUE && strcmp(c.cid, connected_cid) != 0) {
            logf_("client_id modifie, reconnexion");
            drop_pipe(&pipe);
        }

        if (pipe == INVALID_HANDLE_VALUE) {
            int idx = -1;
            DWORD err = 0;
            pipe = open_pipe(&idx, &err);
            if (pipe == INVALID_HANDLE_VALUE) {
                if (!warned_pipe) {
                    logf_("Discord introuvable : aucun pipe discord-ipc-0 a 9 (erreur Windows %lu). Discord de bureau est-il ouvert ? Meme niveau de droits que vodka.exe ?", err);
                    warned_pipe = 1;
                }
                Sleep(RETRY_MS);
                continue;
            }
            warned_pipe = 0;
            logf_("pipe ouvert : discord-ipc-%d", idx);

            char hs[160];
            snprintf(hs, sizeof hs, "{\"v\":1,\"client_id\":\"%s\"}", c.cid);
            if (!send_frame(pipe, 0, hs) || !read_frame(pipe, resp, sizeof resp)) {
                logf_("handshake echoue (erreur Windows %lu)", GetLastError());
                drop_pipe(&pipe);
                Sleep(RETRY_MS);
                continue;
            }
            logf_("handshake reponse : %s", resp);
            if (!strstr(resp, "\"READY\"")) {
                logf_("Discord a refuse la connexion (Application ID invalide ?). Verifie client_id dans le .ini.");
                drop_pipe(&pipe);
                Sleep(RETRY_MS * 3);
                continue;
            }
            copy_str(connected_cid, sizeof connected_cid, c.cid);
            logf_("connecte a Discord");
        }

        /* Zone : automatique (position) > clavier > par defaut */
        load_anchors();
        {
            double px = 0, py = 0;
            int have = read_position(&c, &px, &py);
            if (have != pos_state) {
                pos_state = have;
                if (have) logf_("position recue : (%.1f, %.1f), %d point(s) appris", px, py, g_nanch);
                else logf_("position indisponible (ViceHook + gta6_pos.asi absents ?) : zone choisie au clavier");
            }
        }
        char zone[64];
        if (!auto_zone(&c, zone, sizeof zone)) copy_str(zone, sizeof zone, manual[0] ? manual : c.defzone);
        if (strcmp(zone, last_zone) != 0) {
            logf_("zone affichee : %s", zone);
            copy_str(last_zone, sizeof last_zone, zone);
        }

        load_display_overrides(&c, zone);
        char act[2200] = "", assets[1400] = "";
        add_kv(act, sizeof act, "details", c.details, zone);
        add_kv(act, sizeof act, "state", c.state, zone);
        add_kv(assets, sizeof assets, "large_image", c.large_image, zone);
        add_kv(assets, sizeof assets, "large_text", c.large_text, zone);
        add_kv(assets, sizeof assets, "small_image", c.small_image, zone);
        add_kv(assets, sizeof assets, "small_text", c.small_text, zone);

        size_t len = strlen(act);
        snprintf(act + len, sizeof act - len, "%s\"timestamps\":{\"start\":%lld}", len ? "," : "", start);
        if (assets[0]) {
            len = strlen(act);
            snprintf(act + len, sizeof act - len, ",\"assets\":{%s}", assets);
        }

        static char json[4096];
        snprintf(json, sizeof json,
            "{\"cmd\":\"SET_ACTIVITY\",\"args\":{\"pid\":%lu,\"activity\":{%s}},\"nonce\":\"%lu\"}",
            GetCurrentProcessId(), act, ++nonce);

        /* Discord limite les mises a jour : on espace les envois d'au moins 4 s */
        ULONGLONG now = GetTickCount64();
        if (last_send && now - last_send < MIN_GAP_MS) Sleep((DWORD)(MIN_GAP_MS - (now - last_send)));

        if (!send_frame(pipe, 1, json) || !read_frame(pipe, resp, sizeof resp)) {
            logf_("envoi de la presence echoue (erreur Windows %lu), reconnexion", GetLastError());
            drop_pipe(&pipe);
            Sleep(RETRY_MS);
            continue;
        }
        last_send = GetTickCount64();
        if (strstr(resp, "\"ERROR\"")) {
            logf_("Discord a renvoye une erreur : %s", resp);
        } else if (ok_logged < 3) {
            logf_("presence envoyee (zone : %s) -> %s", zone, resp);
            ok_logged++;
        }

        /* Attente : on surveille les raccourcis toutes les 50 ms */
        ULONGLONG until = GetTickCount64() + (ULONGLONG)c.interval * 1000;
        while (GetTickCount64() < until) {
            Sleep(50);
            if (poll_hotkeys(&c, manual, sizeof manual)) {
                Sleep(1200); /* regroupe les appuis rapides */
                poll_hotkeys(&c, manual, sizeof manual);
                break;
            }
            /* Suivi automatique : si la zone change, on met a jour sans attendre la fin du delai */
            static ULONGLONG next_check = 0;
            ULONGLONG t = GetTickCount64();
            if (t >= next_check) {
                next_check = t + 1000;
                load_anchors();
                char z2[64];
                if (auto_zone(&c, z2, sizeof z2) && strcmp(z2, last_zone) != 0) {
                    Sleep(3000); /* confirme que le joueur ne fait pas que passer la limite */
                    char z3[64];
                    if (auto_zone(&c, z3, sizeof z3) && strcmp(z3, last_zone) != 0) break;
                }
            }
        }
    }
}

BOOL WINAPI DllMain(HINSTANCE inst, DWORD reason, LPVOID reserved) {
    (void)reserved;
    if (reason == DLL_PROCESS_ATTACH) {
        g_mod = (HMODULE)inst;
        DisableThreadLibraryCalls(inst);
        HANDLE t = CreateThread(NULL, 0, worker, NULL, 0, NULL);
        if (t) CloseHandle(t);
    }
    return TRUE;
}
