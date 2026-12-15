/* Data mods: discover at startup and reload on battle start or Mods-tab changes.
 * Resolve against the selected game's catalog once ready, then submit only the
 * winning loadout and stat fields at each battle setup. */
#include <errno.h>
#include <limits.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <SDL3/SDL.h>

#include "../config_file.h"
#include "../port.h"
#include "../port_game.h"
#include "mod_api.h"
#include "mod_loader.h"

#define MOD_MAX_ERRORS 32
#define MOD_ERROR_LEN 192

typedef struct LoadoutField {
    struct LoadoutField *next;
    char *zoid, *value;
    int field;
} LoadoutField;

typedef struct StatField {
    struct StatField *next;
    char *zoid;
    int field;
    int value;
} StatField;

typedef struct Mod {
    char *folder, *name, *version, *game, *author, *tex_rel, *tex_dir, *script_path, *error;
    int order, bad_order, oom;
    int enabled, valid, compatible;
    LoadoutField *first, *last;
    StatField *stat_first, *stat_last;
} Mod;

typedef struct Override {
    const Mod *owner;
    int value;
} Override;

typedef struct StatSpec {
    const char *key;
    int field;
    int min_val;
    int max_val;
} StatSpec;

static const StatSpec stat_specs[PORT_GAME_STAT_COUNT] = {
    {"health",       PORT_GAME_STAT_HEALTH,       1, 99999},
    {"energy",       PORT_GAME_STAT_ENERGY,       0, 30000},
    {"armor",        PORT_GAME_STAT_ARMOR,        1,  9999},
    {"speed",        PORT_GAME_STAT_SPEED,        1,  2000},
    {"turn",         PORT_GAME_STAT_TURN,         1,   360},
    {"radar_range",  PORT_GAME_STAT_RADAR_RANGE,  0, 20000},
    {"search_range", PORT_GAME_STAT_SEARCH_RANGE, 0, 20000},
};

static SDL_Mutex *g_mod_lock;
static SDL_AtomicInt g_allow_saves;
static SDL_AtomicInt g_tex_generation;
static Uint64 g_tex_sig;

static char g_mods_dir[PORT_CONFIG_PATH_SIZE];
static char g_ini_path[PORT_CONFIG_PATH_SIZE];
static int g_mods_dir_explicit;
static int g_initialized;

static Mod *mods;
static size_t mod_count;
static Override loadouts[PORT_DBG_CATALOG_MAX_ZOIDS][PORT_GAME_LOADOUT_COLOR + 1];
static Override stats[PORT_DBG_CATALOG_MAX_ZOIDS][PORT_GAME_STAT_COUNT];
static int resolved, has_loadouts, has_stats;

static char g_errors[MOD_MAX_ERRORS][MOD_ERROR_LEN];
static int g_error_count;

static SDL_Mutex *mod_mutex(void)
{
    SDL_Mutex *m = (SDL_Mutex *)SDL_GetAtomicPointer((void **)&g_mod_lock);
    if (m)
        return m;
    m = SDL_CreateMutex();
    if (!m)
        return NULL;
    if (!SDL_CompareAndSwapAtomicPointer((void **)&g_mod_lock, NULL, m)) {
        SDL_DestroyMutex(m);
        m = (SDL_Mutex *)SDL_GetAtomicPointer((void **)&g_mod_lock);
    }
    return m;
}

static int eq(const char *a, const char *b) { return a && b && !SDL_strcasecmp(a, b); }

static int parse_int(const char *s, int *out)
{
    char *end;
    errno = 0;
    long n = strtol(s, &end, 10);
    if (end == s || *end || errno == ERANGE || n < INT_MIN || n > INT_MAX)
        return 0;
    *out = (int)n;
    return 1;
}

static const char *field_name(int field)
{
    static const char *const names[] = {
        "slot0", "slot1", "slot2", "slot3", "slot4", "slot5", "slot6", "slot7", "color"
    };
    return names[field];
}

static const char *stat_name(int field)
{
    return (field >= 0 && field < PORT_GAME_STAT_COUNT) ? stat_specs[field].key : "?";
}

static void record_error(Mod *mod, const char *fmt, ...)
{
    char buf[MOD_ERROR_LEN];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    port_log("mods: %s\n", buf);
    if (g_error_count < MOD_MAX_ERRORS) {
        SDL_strlcpy(g_errors[g_error_count], buf, sizeof g_errors[0]);
        g_error_count++;
    }
    if (mod && !mod->error)
        mod->error = SDL_strdup(buf);
}

static void free_mod(Mod *mod)
{
    for (LoadoutField *field = mod->first; field;) {
        LoadoutField *next = field->next;
        SDL_free(field->zoid);
        SDL_free(field->value);
        SDL_free(field);
        field = next;
    }
    for (StatField *sf = mod->stat_first; sf;) {
        StatField *next = sf->next;
        SDL_free(sf->zoid);
        SDL_free(sf);
        sf = next;
    }
    SDL_free(mod->folder);
    SDL_free(mod->name);
    SDL_free(mod->version);
    SDL_free(mod->game);
    SDL_free(mod->author);
    SDL_free(mod->tex_rel);
    SDL_free(mod->tex_dir);
    SDL_free(mod->script_path);
    SDL_free(mod->error);
}

static void clear_mods_locked(void)
{
    for (size_t i = 0; i < mod_count; ++i)
        free_mod(&mods[i]);
    SDL_free(mods);
    mods = NULL;
    mod_count = 0;
    memset(loadouts, 0, sizeof loadouts);
    memset(stats, 0, sizeof stats);
    resolved = 0;
    has_loadouts = 0;
    has_stats = 0;
    g_error_count = 0;
}

typedef struct ModToggle {
    const char *folder;
    int enabled;
} ModToggle;

static void read_toggle(const char *key, const char *value, void *user)
{
    ModToggle *toggle = user;
    if (!eq(key, toggle->folder))
        return;
    if (eq(value, "0") || eq(value, "false") || eq(value, "off"))
        toggle->enabled = 0;
    else if (eq(value, "1") || eq(value, "true") || eq(value, "on"))
        toggle->enabled = 1;
    else
        record_error(NULL, "invalid [mods] toggle %s = '%s' (use 0 or 1)", key, value);
}

static void read_allow_saves(const char *key, const char *value, void *user)
{
    int *allow = user;
    if (!eq(key, "allow_saves"))
        return;
    if (eq(value, "0") || eq(value, "false") || eq(value, "off"))
        *allow = 0;
    else if (eq(value, "1") || eq(value, "true") || eq(value, "on"))
        *allow = 1;
    else
        record_error(NULL, "invalid [mods] allow_saves = '%s' (use 0 or 1)", value);
}

static int valid_rel_subdir(const char *rel)
{
    if (!rel || !*rel || port_config_is_absolute(rel))
        return 0;
    const char *p = rel;
    while (*p) {
        while (*p == '/' || *p == '\\')
            ++p;
        if (!*p)
            break;
        const char *seg = p;
        while (*p && *p != '/' && *p != '\\')
            ++p;
        size_t len = (size_t)(p - seg);
        if (len == 2 && seg[0] == '.' && seg[1] == '.')
            return 0;
    }
    return 1;
}

static void read_mod_key(const char *section, const char *key, const char *value, void *user)
{
    Mod *mod = user;
    if (eq(section, "mod")) {
        char **dest = eq(key, "name") ? &mod->name :
                      eq(key, "version") ? &mod->version :
                      eq(key, "game") ? &mod->game :
                      eq(key, "author") ? &mod->author : NULL;
        if (dest) {
            SDL_free(*dest);
            *dest = SDL_strdup(value);
            if (!*dest)
                mod->oom = 1;
        } else if (eq(key, "load_order")) {
            mod->bad_order = !parse_int(value, &mod->order);
        }
    } else if (!SDL_strncasecmp(section, "loadout.", 8)) {
        int index = 0;
        while (index <= PORT_GAME_LOADOUT_COLOR && !eq(key, field_name(index)))
            ++index;
        if (index > PORT_GAME_LOADOUT_COLOR) {
            record_error(mod, "%s [%s]: rejected key '%s' (use slot0..7 or color)",
                         mod->folder, section, key);
            return;
        }
        LoadoutField *field = SDL_calloc(1, sizeof *field);
        if (!field) {
            mod->oom = 1;
            return;
        }
        field->zoid = SDL_strdup(section + 8);
        field->value = SDL_strdup(value);
        field->field = index;
        if (!field->zoid || !field->value)
            mod->oom = 1;
        if (mod->last)
            mod->last->next = field;
        else
            mod->first = field;
        mod->last = field;
    } else if (!SDL_strncasecmp(section, "zoid.", 5)) {
        const StatSpec *spec = NULL;
        for (int i = 0; i < PORT_GAME_STAT_COUNT; ++i) {
            if (eq(key, stat_specs[i].key)) {
                spec = &stat_specs[i];
                break;
            }
        }
        if (!spec) {
            record_error(mod, "%s [%s]: rejected stat '%s' (use health, energy, armor, speed, turn, radar_range, search_range)",
                         mod->folder, section, key);
            return;
        }
        int val = 0;
        if (!parse_int(value, &val) || val < spec->min_val || val > spec->max_val) {
            record_error(mod, "%s [%s]: rejected %s = '%s' (expected %d..%d)",
                         mod->folder, section, key, value, spec->min_val, spec->max_val);
            return;
        }
        StatField *sf = SDL_calloc(1, sizeof *sf);
        if (!sf) {
            mod->oom = 1;
            return;
        }
        sf->zoid = SDL_strdup(section + 5);
        sf->field = spec->field;
        sf->value = val;
        if (!sf->zoid)
            mod->oom = 1;
        if (mod->stat_last)
            mod->stat_last->next = sf;
        else
            mod->stat_first = sf;
        mod->stat_last = sf;
    } else if (eq(section, "replace")) {
        if (!eq(key, "textures")) {
            record_error(mod, "%s [replace]: rejected key '%s' (use textures)", mod->folder, key);
            return;
        }
        if (!valid_rel_subdir(value)) {
            record_error(mod, "%s [replace]: rejected textures = '%s' (must be a folder inside the mod)",
                         mod->folder, value);
            return;
        }
        SDL_free(mod->tex_rel);
        mod->tex_rel = SDL_strdup(value);
        if (!mod->tex_rel)
            mod->oom = 1;
    }
}

static SDL_EnumerationResult scan_folder(void *user, const char *dir, const char *folder)
{
    const char *ini_path = user;
    char *path = NULL, *manifest = NULL;
    if (SDL_asprintf(&path, "%s%s", dir, folder) < 0)
        goto oom;
    if (!port_config_is_dir(path))
        goto done;
    if (SDL_asprintf(&manifest, "%s/mod.ini", path) < 0)
        goto oom;
    SDL_PathInfo info;
    if (!SDL_GetPathInfo(manifest, &info) || info.type != SDL_PATHTYPE_FILE) {
        port_log("mods: skipped %s (no mod.ini)\n", folder);
        goto done;
    }

    Mod mod = {.folder = SDL_strdup(folder)};
    if (!mod.folder)
        goto oom;

    if (eq(folder, "allow_saves")) {
        record_error(&mod, "rejected %s (reserved key name in [mods])", folder);
        mod.valid = 0;
        mod.enabled = 0;
    } else {
        ModToggle toggle = {folder, 1};
        port_ini_load_section(ini_path, "[mods]", read_toggle, &toggle);
        mod.enabled = toggle.enabled;

        if (!port_ini_visit(manifest, read_mod_key, &mod) || mod.oom) {
            record_error(&mod, "rejected %s (cannot read manifest)", folder);
            mod.valid = 0;
        } else if (!mod.name || !*mod.name || !mod.version || !*mod.version || !mod.game ||
                   !(eq(mod.game, "bl") || eq(mod.game, "vs3") || eq(mod.game, "both")) || mod.bad_order) {
            record_error(&mod, "rejected %s (require [mod] name, version, game = bl|vs3|both, optional integer load_order)",
                         folder);
            mod.valid = 0;
        } else {
            mod.valid = 1;
            mod.compatible = eq(mod.game, "both") || eq(mod.game, PORT_IS_VS3 ? "vs3" : "bl");
            char *script = NULL;
            SDL_PathInfo script_info;
            if (SDL_asprintf(&script, "%s/main.lua", path) < 0) {
                mod.oom = 1;
            } else if (SDL_GetPathInfo(script, &script_info) && script_info.type == SDL_PATHTYPE_FILE) {
                mod.script_path = script;
                script = NULL;
            }
            SDL_free(script);
            if (mod.tex_rel) {
                char *tdir = NULL;
                if (SDL_asprintf(&tdir, "%s/%s", path, mod.tex_rel) < 0) {
                    mod.oom = 1;
                } else if (!port_config_is_dir(tdir)) {
                    record_error(&mod, "%s [replace]: textures folder '%s' not found", folder, mod.tex_rel);
                    SDL_free(tdir);
                } else {
                    mod.tex_dir = tdir;
                }
            }
            if (!mod.enabled)
                port_log("mods: disabled %s in [mods]\n", folder);
            else if (!mod.compatible)
                port_log("mods: skipped %s (game = %s)\n", folder, mod.game);
        }
    }

    Mod *next = SDL_realloc(mods, (mod_count + 1) * sizeof *mods);
    if (!next) {
        free_mod(&mod);
        goto oom;
    }
    mods = next;
    mods[mod_count++] = mod;
    if (mod.enabled && mod.valid && mod.compatible) {
        has_loadouts |= mod.first != NULL;
        has_stats |= mod.stat_first != NULL;
    }
    goto done;
oom:
    port_log("mods: skipped %s (out of memory)\n", folder);
done:
    SDL_free(manifest);
    SDL_free(path);
    return SDL_ENUM_CONTINUE;
}

static int compare_mods(const void *a, const void *b)
{
    const Mod *l = a, *r = b;
    if (l->order != r->order)
        return l->order < r->order ? -1 : 1;
    int cmp = SDL_strcasecmp(l->folder, r->folder);
    return cmp ? cmp : strcmp(l->folder, r->folder);
}

/* Allow catalog names with spaces written as section slugs (LIGER ZERO -> liger_zero). */
static int zoid_name_eq(const char *a, const char *b)
{
    for (; *a && *b; ++a, ++b) {
        int ca = *a == '_' ? ' ' : SDL_tolower((unsigned char)*a);
        int cb = *b == '_' ? ' ' : SDL_tolower((unsigned char)*b);
        if (ca != cb)
            return 0;
    }
    return !*a && !*b;
}

/* -1 = nonexistent, -2 = ambiguous (use a numeric ID). */
static int find_zoid(const PortDbgCatalog *cat, const char *name)
{
    int id, found = -1;
    if (parse_int(name, &id))
        return id >= 0 && id < cat->zoid_count && cat->zoids[id].valid ? id : -1;
    if (!*name)
        return -1;
    for (int i = 0; i < cat->zoid_count; ++i) {
        const PortDbgCatalogZoid *z = &cat->zoids[i];
        if (z->valid && (zoid_name_eq(name, z->name) || eq(name, z->model))) {
            if (found >= 0)
                return -2;
            found = z->id;
        }
    }
    return found;
}

static int find_part(const PortDbgCatalog *cat, const char *name)
{
    int id, found = -1;
    /* sWeaponSetU only mounts IDs 1..449, even though the table has 451 entries. */
    if (parse_int(name, &id))
        return id > 0 && id < 450 && id < cat->part_count && cat->parts[id].valid ? id : -1;
    if (!*name)
        return -1;
    for (int i = 1; i < cat->part_count && i < 450; ++i) {
        if (cat->parts[i].valid && eq(name, cat->parts[i].name)) {
            if (found >= 0)
                return -2;
            found = cat->parts[i].id;
        }
    }
    return found;
}

static void resolve_all_locked(const PortDbgCatalog *cat)
{
    memset(loadouts, 0, sizeof loadouts);
    memset(stats, 0, sizeof stats);
    has_loadouts = 0;
    has_stats = 0;
    for (size_t i = 0; i < mod_count; ++i) {
        Mod *mod = &mods[i];
        if (!mod->enabled || !mod->valid || !mod->compatible)
            continue;
        for (const LoadoutField *field = mod->first; field; field = field->next) {
            int zoid = find_zoid(cat, field->zoid);
            if (zoid < 0) {
                record_error(mod, "%s [loadout.%s]: rejected %s Zoid (use a unique catalog name or ID)",
                             mod->folder, field->zoid, zoid == -2 ? "ambiguous" : "unknown");
                continue;
            }
            int value = -1;
            if (field->field == PORT_GAME_LOADOUT_COLOR) {
                if (!parse_int(field->value, &value) || value < 0 || value > 15)
                    value = -1;
            } else {
                value = find_part(cat, field->value);
            }
            const char *key = field_name(field->field);
            if (value < 0) {
                record_error(mod, "%s [loadout.%s]: rejected %s = '%s' (%s)",
                             mod->folder, field->zoid, key, field->value,
                             value == -2 ? "ambiguous part name; use an ID" :
                             field->field == PORT_GAME_LOADOUT_COLOR ? "expected color 0..15" :
                             "unknown or unsupported weapon part");
                continue;
            }
            Override *winner = &loadouts[zoid][field->field];
            if (winner->owner && winner->owner != mod)
                port_log("mods: conflict Zoid %d %s: %s (%d) overridden by %s (%d)\n",
                         zoid, key, winner->owner->folder, winner->value, mod->folder, value);
            *winner = (Override){mod, value};
            has_loadouts = 1;
        }
        for (const StatField *sf = mod->stat_first; sf; sf = sf->next) {
            int zoid = find_zoid(cat, sf->zoid);
            if (zoid < 0) {
                record_error(mod, "%s [zoid.%s]: rejected %s Zoid (use a unique catalog name or ID)",
                             mod->folder, sf->zoid, zoid == -2 ? "ambiguous" : "unknown");
                continue;
            }
            Override *winner = &stats[zoid][sf->field];
            if (winner->owner && winner->owner != mod)
                port_log("mods: conflict Zoid %d %s: %s (%d) overridden by %s (%d)\n",
                         zoid, stat_name(sf->field), winner->owner->folder, winner->value,
                         mod->folder, sf->value);
            *winner = (Override){mod, sf->value};
            has_stats = 1;
        }
    }
    resolved = 1;
}

static void reload_locked(int initial)
{
    clear_mods_locked();

    int allow = 0;
    if (g_ini_path[0])
        port_ini_load_section(g_ini_path, "[mods]", read_allow_saves, &allow);
    SDL_SetAtomicInt(&g_allow_saves, allow);

    if (port_config_is_dir(g_mods_dir)) {
        if (initial)
            port_log("mods: scanning %s\n", g_mods_dir);
        if (!SDL_EnumerateDirectory(g_mods_dir, scan_folder, g_ini_path))
            record_error(NULL, "cannot scan %s: %s", g_mods_dir, SDL_GetError());
    } else if (initial && g_mods_dir_explicit) {
        record_error(NULL, "mods_dir not found: %s", g_mods_dir);
    }

    if (mod_count > 1)
        qsort(mods, mod_count, sizeof *mods, compare_mods);
    for (size_t i = 0; i < mod_count; ++i) {
        const Mod *m = &mods[i];
        if (m->enabled && m->valid && m->compatible) {
            port_log("mods: loaded %s: %s v%s (game = %s, load_order = %d%s)\n",
                     m->folder, m->name, m->version, m->game, m->order,
                     m->tex_dir ? ", textures" : "");
        }
    }

    /* If the catalog is already ready (in-game reload), resolve immediately so UI sees errors. */
    PortDbgCatalog *cat = SDL_malloc(sizeof *cat);
    if (cat) {
        if (port_game_catalog_read(cat))
            resolve_all_locked(cat);
        SDL_free(cat);
    }
    /* Only bump the texture generation when the ordered list of active texture folders changed. */
    Uint64 sig = 14695981039346656037ULL;
    for (size_t i = 0; i < mod_count; ++i) {
        const Mod *m = &mods[i];
        if (m->enabled && m->valid && m->compatible && m->tex_dir) {
            for (const unsigned char *p = (const unsigned char *)m->tex_dir; *p; ++p)
                sig = (sig ^ *p) * 1099511628211ULL;
            sig = (sig ^ 0xFFu) * 1099511628211ULL;
        }
    }
    if (initial || sig != g_tex_sig) {
        g_tex_sig = sig;
        SDL_AddAtomicInt(&g_tex_generation, 1);
    }
}

void port_mod_init(const char *base, const char *configured_dir, const char *ini_path)
{
    SDL_Mutex *m = mod_mutex();
    if (m)
        SDL_LockMutex(m);
    const char *name = (configured_dir && *configured_dir) ? configured_dir : "mods";
    g_mods_dir_explicit = (configured_dir && *configured_dir) ? 1 : 0;
    snprintf(g_mods_dir, sizeof g_mods_dir, "%s%s",
             port_config_is_absolute(name) ? "" : (base ? base : ""), name);
    SDL_strlcpy(g_ini_path, ini_path ? ini_path : "", sizeof g_ini_path);
    g_initialized = 1;
    reload_locked(1);
    if (m)
        SDL_UnlockMutex(m);
}

void port_mod_reload(void)
{
    SDL_Mutex *m = mod_mutex();
    if (m)
        SDL_LockMutex(m);
    if (g_initialized)
        reload_locked(0);
    if (m)
        SDL_UnlockMutex(m);
}

int port_mod_has_loadout_mods(void)
{
    SDL_Mutex *m = mod_mutex();
    if (m)
        SDL_LockMutex(m);
    int v = has_loadouts;
    if (m)
        SDL_UnlockMutex(m);
    return v;
}

int port_mod_has_stat_mods(void)
{
    SDL_Mutex *m = mod_mutex();
    if (m)
        SDL_LockMutex(m);
    int v = has_stats;
    if (m)
        SDL_UnlockMutex(m);
    return v;
}

typedef struct PendingField {
    int zoid;
    int field;
    int value;
    char owner[64];
} PendingField;

void port_mod_apply_loadouts(const PortDbgCatalog *catalog)
{
    PendingField *list = NULL;
    size_t count = 0, cap = 0;

    SDL_Mutex *m = mod_mutex();
    if (m)
        SDL_LockMutex(m);
    if (!resolved)
        resolve_all_locked(catalog);
    for (int zoid = 0; zoid < catalog->zoid_count; ++zoid) {
        for (int field = 0; field <= PORT_GAME_LOADOUT_COLOR; ++field) {
            const Override *winner = &loadouts[zoid][field];
            if (!winner->owner)
                continue;
            if (count == cap) {
                size_t ncap = cap ? cap * 2 : 32;
                PendingField *nlist = SDL_realloc(list, ncap * sizeof *list);
                if (!nlist)
                    break;
                list = nlist;
                cap = ncap;
            }
            list[count].zoid = zoid;
            list[count].field = field;
            list[count].value = winner->value;
            SDL_strlcpy(list[count].owner, winner->owner->folder, sizeof list[count].owner);
            count++;
        }
    }
    if (m)
        SDL_UnlockMutex(m);

    for (size_t i = 0; i < count; ++i) {
        if (!port_mod_queue_loadout(list[i].zoid, list[i].field, list[i].value))
            port_log("mods: %s could not queue Zoid %d %s\n", list[i].owner, list[i].zoid, field_name(list[i].field));
    }
    SDL_free(list);
}

void port_mod_apply_stats(const PortDbgCatalog *catalog)
{
    PendingField *list = NULL;
    size_t count = 0, cap = 0;

    SDL_Mutex *m = mod_mutex();
    if (m)
        SDL_LockMutex(m);
    if (!resolved)
        resolve_all_locked(catalog);
    for (int zoid = 0; zoid < catalog->zoid_count; ++zoid) {
        for (int field = 0; field < PORT_GAME_STAT_COUNT; ++field) {
            const Override *winner = &stats[zoid][field];
            if (!winner->owner)
                continue;
            if (count == cap) {
                size_t ncap = cap ? cap * 2 : 32;
                PendingField *nlist = SDL_realloc(list, ncap * sizeof *list);
                if (!nlist)
                    break;
                list = nlist;
                cap = ncap;
            }
            list[count].zoid = zoid;
            list[count].field = field;
            list[count].value = winner->value;
            SDL_strlcpy(list[count].owner, winner->owner->folder, sizeof list[count].owner);
            count++;
        }
    }
    if (m)
        SDL_UnlockMutex(m);

    for (size_t i = 0; i < count; ++i) {
        if (!port_mod_queue_stat(list[i].zoid, list[i].field, list[i].value))
            port_log("mods: %s could not queue Zoid %d %s\n", list[i].owner, list[i].zoid, stat_name(list[i].field));
    }
    SDL_free(list);
}

void port_mod_visit_texture_dirs(PortModTexDirFn fn, void *user)
{
    if (!fn)
        return;
    SDL_Mutex *m = mod_mutex();
    if (m)
        SDL_LockMutex(m);
    for (size_t i = 0; i < mod_count; ++i) {
        const Mod *mod = &mods[i];
        if (mod->enabled && mod->valid && mod->compatible && mod->tex_dir)
            fn(mod->folder, mod->tex_dir, user);
    }
    if (m)
        SDL_UnlockMutex(m);
}

void port_mod_visit_scripts(PortModScriptFn fn, void *user)
{
    if (!fn)
        return;
    SDL_Mutex *m = mod_mutex();
    if (m)
        SDL_LockMutex(m);
    for (size_t i = 0; i < mod_count; ++i) {
        const Mod *mod = &mods[i];
        if (mod->enabled && mod->valid && mod->compatible && mod->script_path)
            fn(mod->folder, (mod->name && *mod->name) ? mod->name : mod->folder,
               mod->script_path, user);
    }
    if (m)
        SDL_UnlockMutex(m);
}

void port_mod_script_failed(const char *folder, const char *message)
{
    SDL_Mutex *m = mod_mutex();
    if (m)
        SDL_LockMutex(m);
    for (size_t i = 0; folder && i < mod_count; ++i) {
        Mod *mod = &mods[i];
        if (eq(mod->folder, folder)) {
            mod->enabled = 0;
            SDL_AddAtomicInt(&g_tex_generation, 1);
            record_error(mod, "%s script error: %s", folder, message ? message : "");
            break;
        }
    }
    if (m)
        SDL_UnlockMutex(m);
}

unsigned int port_mod_generation(void)
{
    return (unsigned int)SDL_GetAtomicInt(&g_tex_generation);
}

int port_mod_count(void)
{
    SDL_Mutex *m = mod_mutex();
    if (m)
        SDL_LockMutex(m);
    int n = (int)mod_count;
    if (m)
        SDL_UnlockMutex(m);
    return n;
}

int port_mod_get_info(int index, PortModInfo *out)
{
    if (!out || index < 0)
        return 0;
    SDL_Mutex *m = mod_mutex();
    if (m)
        SDL_LockMutex(m);
    int ok = 0;
    if ((size_t)index < mod_count) {
        const Mod *mod = &mods[index];
        memset(out, 0, sizeof *out);
        SDL_strlcpy(out->folder, mod->folder ? mod->folder : "", sizeof out->folder);
        SDL_strlcpy(out->name, (mod->name && *mod->name) ? mod->name : out->folder, sizeof out->name);
        SDL_strlcpy(out->version, mod->version ? mod->version : "?", sizeof out->version);
        SDL_strlcpy(out->game, mod->game ? mod->game : "?", sizeof out->game);
        SDL_strlcpy(out->author, mod->author ? mod->author : "", sizeof out->author);
        SDL_strlcpy(out->error, mod->error ? mod->error : "", sizeof out->error);
        out->enabled = mod->enabled;
        out->valid = mod->valid;
        out->compatible = mod->compatible;
        out->order = mod->order;
        out->has_loadouts = mod->first != NULL;
        out->has_stats = mod->stat_first != NULL;
        out->has_textures = mod->tex_dir != NULL;
        out->has_script = mod->script_path != NULL;
        ok = 1;
    }
    if (m)
        SDL_UnlockMutex(m);
    return ok;
}

int port_mod_error_count(void)
{
    SDL_Mutex *m = mod_mutex();
    if (m)
        SDL_LockMutex(m);
    int n = g_error_count;
    if (m)
        SDL_UnlockMutex(m);
    return n;
}

int port_mod_get_error(int index, char *out, int out_size)
{
    if (!out || out_size <= 0 || index < 0)
        return 0;
    SDL_Mutex *m = mod_mutex();
    if (m)
        SDL_LockMutex(m);
    int ok = 0;
    if (index < g_error_count) {
        SDL_strlcpy(out, g_errors[index], (size_t)out_size);
        ok = 1;
    }
    if (m)
        SDL_UnlockMutex(m);
    return ok;
}

int port_mod_toggle(int index)
{
    char folder[128] = "";
    char ini[PORT_CONFIG_PATH_SIZE] = "";
    int next_enabled = 0;

    SDL_Mutex *m = mod_mutex();
    if (m)
        SDL_LockMutex(m);
    int ok = 0;
    if (index >= 0 && (size_t)index < mod_count && mods[index].folder && !eq(mods[index].folder, "allow_saves")) {
        SDL_strlcpy(folder, mods[index].folder, sizeof folder);
        SDL_strlcpy(ini, g_ini_path, sizeof ini);
        next_enabled = mods[index].enabled ? 0 : 1;
        ok = 1;
    }
    if (m)
        SDL_UnlockMutex(m);
    if (!ok || !ini[0])
        return 0;

    PortIniEntry entry = {folder, next_enabled ? "1" : "0"};
    if (!port_ini_save_section(ini, "[mods]", &entry, 1, port_log))
        return 0;
    port_log("mods: toggled %s = %d\n", folder, next_enabled);
    port_mod_reload();
    return 1;
}

int port_mod_allow_saves(void)
{
    return SDL_GetAtomicInt(&g_allow_saves);
}

int port_mod_set_allow_saves(int allow)
{
    char ini[PORT_CONFIG_PATH_SIZE] = "";
    int val = allow ? 1 : 0;

    SDL_Mutex *m = mod_mutex();
    if (m)
        SDL_LockMutex(m);
    SDL_strlcpy(ini, g_ini_path, sizeof ini);
    if (m)
        SDL_UnlockMutex(m);
    if (!ini[0])
        return 0;

    PortIniEntry entry = {"allow_saves", val ? "1" : "0"};
    if (!port_ini_save_section(ini, "[mods]", &entry, 1, port_log))
        return 0;
    SDL_SetAtomicInt(&g_allow_saves, val);
    port_log("mods: allow_saves = %d\n", val);
    return 1;
}

void port_mod_open_folder(void)
{
    char dir[PORT_CONFIG_PATH_SIZE] = "";
    SDL_Mutex *m = mod_mutex();
    if (m)
        SDL_LockMutex(m);
    SDL_strlcpy(dir, g_mods_dir, sizeof dir);
    if (m)
        SDL_UnlockMutex(m);
    if (!dir[0])
        return;

    SDL_CreateDirectory(dir);
    char url[PORT_CONFIG_PATH_SIZE + 16];
    size_t len = SDL_strlcpy(url, "file:///", sizeof url);
    for (const char *p = dir; *p && len + 1 < sizeof url; ++p)
        url[len++] = (*p == '\\') ? '/' : *p;
    url[len] = '\0';
    if (!SDL_OpenURL(url))
        port_log("mods: cannot open folder %s: %s\n", dir, SDL_GetError());
}
