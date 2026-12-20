#include "config_file.h"
#include "localization.h"
#include <SDL3/SDL.h>
#include <string.h>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

enum { AUTO, EN, JA, ES, LANGUAGES };
static const char *const codes[] = {"auto", "en", "ja", "es"};
static const char *const names[] = {"AUTO", "English", "日本語", "Español"};
static SDL_AtomicInt selection, japanese_disc;

// Catalogs are immutable after startup. Render snapshots can retain their strings.
typedef struct {
    const char *key, *value;
} Entry;
typedef struct {
    char *file;
    Entry entries[5376];
    int count;
} Catalog;
static Catalog catalogs[LANGUAGES], campaigns[LANGUAGES], vs3_english;

static int SDLCALL by_key(const void *a, const void *b) {
    return strcmp(((const Entry *)a)->key, ((const Entry *)b)->key);
}

static void load_catalog(Catalog *c, const char *folder, int i, int optional) {
    if (c->file)
        return;
    char path[2048];
    SDL_snprintf(path, sizeof path, "%s%s/%s.ini", port_resource_base(), folder, codes[i]);
    c->file = SDL_LoadFile(path, NULL);
    if (!c->file) {
        if (!optional)
            SDL_Log("Missing UI catalog %s", path);
        return;
    }
    char *line = c->file;
    if (!SDL_strncmp(line, "\xef\xbb\xbf", 3))
        line += 3;
    while (line && *line) {
        char *next = strchr(line, '\n');
        if (next)
            *next++ = 0;
        line[strcspn(line, "\r")] = 0;
        char *equal = strchr(line, '=');
        if (*line != '#' && equal && equal != line && equal[1]) {
            if (c->count == SDL_arraysize(c->entries)) {
                SDL_Log("UI catalog too large: %s", path);
                break;
            }
            *equal++ = 0;
            { // Both UI and campaign catalogs use escaped line breaks.
                char *dst = equal;
                for (const char *src = equal; *src; ++src) {
                    if (*src == '\\' && src[1] == 'n') {
                        *dst++ = '\n';
                        ++src;
                    } else
                        *dst++ = *src;
                }
                *dst = 0;
            }
            c->entries[c->count++] = (Entry){line, equal};
        }
        line = next;
    }
    SDL_qsort(c->entries, c->count, sizeof(Entry), by_key);
}

void port_locale_init_ui(void) {
    for (int i = EN; i < LANGUAGES; ++i)
        load_catalog(&catalogs[i], "ui/i18n", i, 0);
}

void port_locale_init(void) {
    port_locale_init_ui();
    load_catalog(&vs3_english, "ui/i18n/vs3", EN, 1);
    for (int i = EN; i < LANGUAGES; ++i)
        load_catalog(&campaigns[i], "translations", i, 1);
}

int port_locale_count(void) { return LANGUAGES; }
const char *port_locale_code_at(int i) { return codes[i >= 0 && i < LANGUAGES ? i : AUTO]; }
const char *port_locale_name_at(int i) { return names[i >= 0 && i < LANGUAGES ? i : AUTO]; }

void port_locale_set(const char *code) {
    for (int i = 0; i < LANGUAGES; ++i)
        if (!SDL_strcasecmp(code, codes[i])) {
            SDL_SetAtomicInt(&selection, i);
            return;
        }
}

const char *port_locale_code(void) { return codes[SDL_GetAtomicInt(&selection)]; }
const char *port_locale_name(void) { return names[SDL_GetAtomicInt(&selection)]; }
int port_locale_step(int dir) {
    if (!dir)
        return 0;
    int i = SDL_GetAtomicInt(&selection);
    SDL_SetAtomicInt(&selection, (i + (dir > 0 ? 1 : LANGUAGES - 1)) % LANGUAGES);
    return 1;
}

static int language(void) {
    int lang = SDL_GetAtomicInt(&selection);
    if (lang != AUTO) return lang;
    return SDL_GetAtomicInt(&japanese_disc) && !vs3_english.count ? JA : EN;
}

static const char *find_entry(const Catalog *c, const char *key) {
    const Entry search = {key, NULL};
    const Entry *e = SDL_bsearch(&search, c->entries, c->count, sizeof(Entry), by_key);
    return e ? e->value : NULL;
}

// Keep custom translations first. A Latin disc already supplies its own
// script. Some patched discs still need individual Japanese names and bios.
static const char *disc_english(const char *key) {
    if (language() == JA || !SDL_GetAtomicInt(&japanese_disc))
        return NULL;
    return find_entry(&vs3_english, key);
}

const char *port_translation(const char *key) {
    const char *value = find_entry(&campaigns[language()], key);
    return value ? value : disc_english(key);
}

const char *port_detail_translation(int kind, int id) {
    if (language() == JA) return NULL;
    char key[48];
    SDL_snprintf(key, sizeof key, "vs3.detail.%s.%d",
                 kind == 6 ? "pilot" : kind <= 2 ? "zoid" : "part", id);
    const char *value = find_entry(&campaigns[language()], key);
    return value ? value : find_entry(&vs3_english, key);
}

static const char *lookup(const char *key) { return find_entry(&catalogs[language()], key); }

const char *port_tr(const char *key) {
    if (!key || !*key)
        return key;
    const char *value = lookup(key);
    return value ? value : key;
}

// Original and English-patched discs use the same menu IDs. Keep the original
// buffers untouched, including the fixed-width padding used by the game.
static const char *messages[1178];
void port_locale_menu(const unsigned int *offsets, int count, const unsigned char *data, int size) {
    memset(messages, 0, sizeof messages);
    if (size <= 0)
        return;
    for (int i = 0; i < count && i < (int)SDL_arraysize(messages); ++i) {
        unsigned at = offsets[i];
        if (at < (unsigned)size && memchr(data + at, 0, size - at))
            messages[i] = (const char *)data + at;
    }
    SDL_SetAtomicInt(&japanese_disc, data[0] >= 0x80);
}

// Only replace Japanese labels. Keep Latin-script disc patches and custom names.
const char *port_name_translation(const char *kind, int id, const char *source, const char *fallback) {
    if (!source || id < 0 || language() == JA) return NULL;
    for (int i = 0; i < 31 && source[i]; ++i) {
        if ((unsigned char)source[i] < 0x80) continue;
        char key[32];
        SDL_snprintf(key, sizeof key, "vs3.%s.%d", kind, id);
        const char *label = lookup(key);
        if (!label) label = find_entry(&vs3_english, key);
        // The bundled Latin-script Zoid catalog uses the same model names in EN and ES.
        // A patched disc already supplied its own Latin name and bypasses this branch.
        if (!label && language() == EN && !strcmp(kind, "zoid"))
            label = find_entry(&catalogs[ES], key);
        return label ? label : fallback;
    }
    return NULL;
}

void port_disc_name(char *out, int capacity, const char *kind, int id, const char *source, const char *fallback) {
    const char *name = port_name_translation(kind, id, source, fallback);
    if (name)
        SDL_utf8strlcpy(out, name, capacity);
    else
        port_disc_text(out, capacity, source, 31);
}

void port_disc_text(char *out, int capacity, const char *src, int limit) {
    if (capacity < 1)
        return;
    out[0] = 0;
    if (!src)
        return;
    char raw[1024];
    int n = 0, high = 0, start = 0;
    for (int i = 0; i < limit && src[i] && n < (int)sizeof(raw) - 1; ++i) {
        unsigned char c = src[i];
        if (c == 0x81 && i + 1 < limit && src[i + 1] == 0x40) {
            c = ' ';
            ++i;
        }
        if (c == '\r' || c == '\n') {
            if (c == '\r' && i + 1 < limit && src[i + 1] == '\n')
                ++i;
            while (n > start && raw[n - 1] == ' ')
                --n;
            if (n)
                raw[n++] = '\n';
            start = n;
        } else if (c >= 32 && (c != ' ' || n != start)) {
            raw[n++] = (char)c;
            high |= c >= 128;
        }
    }
    while (n && (raw[n - 1] == ' ' || raw[n - 1] == '\n'))
        --n;
    raw[n] = 0;
    if (!high) {
        SDL_strlcpy(out, raw, capacity);
        return;
    }
#ifdef _WIN32
    wchar_t wide[1024];
    char utf8[3072];
    int len = MultiByteToWideChar(932, 0, raw, n, wide, SDL_arraysize(wide));
    int bytes = WideCharToMultiByte(CP_UTF8, 0, wide, len, utf8, sizeof utf8 - 1, NULL, NULL);
    utf8[bytes] = 0;
    SDL_utf8strlcpy(out, utf8, capacity);
#else
    char *utf8 = SDL_iconv_string("UTF-8", "SHIFT-JIS", raw, n + 1);
    if (utf8)
        SDL_utf8strlcpy(out, utf8, capacity);
    SDL_free(utf8);
#endif
}

void port_menu_text(char *out, int capacity, const char *src) {
    if (src && *src && capacity > 0 &&
        (language() == ES || (language() == JA) != SDL_GetAtomicInt(&japanese_disc))) {
        for (int i = 0; i < (int)SDL_arraysize(messages); ++i) {
            if (!messages[i] || strcmp(messages[i], src))
                continue;
            char key[24];
            SDL_snprintf(key, sizeof key, "menu.%d", i);
            const char *translated = lookup(key);
            if (!translated) translated = disc_english(key);
            if (translated) {
                SDL_utf8strlcpy(out, translated, capacity);
                return;
            }
            break;
        }
    }
    const char *custom = port_tr(src);
    if (custom != src && capacity > 0)
        SDL_utf8strlcpy(out, custom, capacity);
    else
        port_disc_text(out, capacity, src, 1023);
}
