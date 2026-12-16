/* Data mods: discover at startup and reload on battle start or Mods-tab changes.
 * Resolve against the selected game's catalog once ready, then submit only the
 * winning loadout and stat fields at each battle setup. */
#include <stddef.h>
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
#include "mod_requirements.h"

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

typedef struct {
    char name[64];
    unsigned char path[32], depth, replace, target[32], target_depth, object;
} Attachment;

typedef struct Mod {
    char *folder, *name, *version, *game, *author, *tex_rel, *tex_dir, *script_path, *error;
    int order, bad_order, oom;
    int min_engine, dependency_count, ready;
    struct { char name[64]; int version; } dependencies[16];
    int enabled, valid, compatible;
    PortVsVariant variant;
    int has_variant, bad_variant, part_count, bad_parts;
    Attachment parts[32];
    int salvo_part, salvo_count;
    int has_pitch;
    float pitch[9];
    char pods[2][64];
    char vulcan_pod[2][64];
    float sockets[2][8][3];
    unsigned socket_mask;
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

/* Keys are plain file stems. Values are the ordered child indices from the
   live root, also embedded in ZVM1 to detect mismatched export generations. */
static int add_attachment(Mod *m, const char *key, const char *value)
{
    if (m->part_count >= 32 || !*key || strlen(key) >= sizeof m->parts[0].name) return 0;
    for (const char *c = key; *c; ++c)
        if (!SDL_isalnum((unsigned char)*c) && *c != '_' && *c != '-') return 0;
    for (int i = 0; i < m->part_count; ++i)
        if (eq(m->parts[i].name, key)) return 0;
    Attachment *p = &m->parts[m->part_count++];
    SDL_strlcpy(p->name, key, sizeof p->name);
    if (!SDL_strncasecmp(value, "replace:", 8)) {
        value += 8;
        p->replace = 1;
        if (strchr(value, '@')) {
            if (!SDL_strncmp(value, "root@", 5)) value += 4;
            else for (;;) {
                if (!SDL_isdigit(*value) || p->target_depth == 32) return 0;
                char *end;
                unsigned long index = strtoul(value, &end, 10);
                if (index > 255) return 0;
                p->target[p->target_depth++] = (unsigned char)index;
                if (*end == '@') { value = end; break; }
                if (*end != '/') return 0;
                value = end+1;
            }
            char *end;
            if (!SDL_isdigit(value[1])) return 0;
            unsigned long index = strtoul(value+1, &end, 10);
            if (index > 255 || *end != ':') return 0;
            p->replace = 2;
            p->object = (unsigned char)index;
            value = end+1;
        }
    }
    if (eq(value, "root")) return 1;
    for (;;) {
        if (!SDL_isdigit(*value) || p->depth == sizeof p->path) return 0;
        char *end;
        unsigned long index = strtoul(value, &end, 10);
        if (index > 255) return 0;
        p->path[p->depth++] = (unsigned char)index;
        if (!*end) return 1;
        if (*end != '/') return 0;
        value = end + 1;
    }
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
        } else if (eq(key, "min_engine")) {
            mod->min_engine = mod_version_number(value);
        } else if (eq(key, "load_order")) {
            mod->bad_order = !parse_int(value, &mod->order);
        }
    } else if (eq(section, "vulcan")) {
        if (eq(key, "pod1") || eq(key, "pod2")) {
            if (!*value || SDL_strlcpy(mod->vulcan_pod[key[3]-'1'], value, 64) >= 64)
                mod->bad_parts = 1;
        } else {
            int side, index;
            char tail;
            if (sscanf(key, "socket%d_%d%c", &side, &index, &tail) != 2 ||
                side < 1 || side > 2 || index < 1 || index > 8) {
                mod->bad_parts = 1;
                return;
            }
            float *p = mod->sockets[side-1][index-1];
            if (sscanf(value, "%f %f %f %c", p, p+1, p+2, &tail) != 3)
                mod->bad_parts = 1;
            for (int k = 0; k < 3; ++k)
                if (!(p[k] >= -1000 && p[k] <= 1000)) mod->bad_parts = 1;
            mod->socket_mask |= 1u << ((side-1)*8 + index-1);
        }
    } else if (eq(section, "salvo")) {
        if (eq(key, "part")) {
            if (!parse_int(value, &mod->salvo_part) || mod->salvo_part <= 0 || mod->salvo_part >= 450)
                mod->bad_parts = 1;
        } else if (eq(key, "per_pod")) {
            if (!parse_int(value, &mod->salvo_count) || mod->salvo_count < 1 || mod->salvo_count > 8)
                mod->bad_parts = 1;
        } else if (eq(key, "pitch")) {
            float *v = mod->pitch;
            char tail;
            if (sscanf(value, "%f %f %f %f %f %f %f %f %f %c", v, v+1, v+2, v+3, v+4,
                       v+5, v+6, v+7, v+8, &tail) != 9) mod->bad_parts = 1;
            for (int i = 0; i < 9; ++i)
                if (!(v[i] >= -1000 && v[i] <= 1000)) mod->bad_parts = 1;
            if (v[6] <= 0 || v[7] <= 0 || SDL_fabsf(v[8]) > 3.142f) mod->bad_parts = 1;
            mod->has_pitch = 1;
        } else if (eq(key, "pod1") || eq(key, "pod2")) {
            if (!*value || SDL_strlcpy(mod->pods[key[3]-'1'], value, 64) >= 64) mod->bad_parts = 1;
        } else mod->bad_parts = 1;
    } else if (eq(section, "dependencies")) {
        int n = mod->dependency_count;
        int version = mod_version_number(value);
        if (n >= 16 || !mod_dependency_name(key) || version < 0) {
            mod->min_engine = -1;
        } else {
            SDL_strlcpy(mod->dependencies[n].name, key, 64);
            mod->dependencies[n].version = version;
            ++mod->dependency_count;
        }
    } else if (eq(section, "attachments")) {
        if (!add_attachment(mod, key, value)) mod->bad_parts = 1;
    } else if (eq(section, "variant")) {
        PortVsVariant *v = &mod->variant;
        mod->has_variant = 1;
        int number;
        if (eq(key, "name")) {
            if (!*value || SDL_strlcpy(v->name, value, sizeof v->name) >= sizeof v->name)
                mod->bad_variant = 1;
        } else if (eq(key, "id") && eq(value, "auto")) v->id = 0;
        else if (!parse_int(value, &number)) {
            mod->bad_variant = 1;
        } else if (eq(key, "id")) v->id = number;
        else if (eq(key, "based_on")) v->base = number;
        else if (eq(key, "health") && number > 0 && number <= 32767) v->health = number;
        else if (eq(key, "armor") && number > 0 && number <= 9999) v->armor = number;
        else if (eq(key, "speed") && number > 0 && number <= 2000) v->speed = number;
        else if (eq(key, "turn") && number > 0 && number <= 360) v->turn = number;
        else if (eq(key, "radar_range") && number > 0 && number <= 20000) v->radar_range = number;
        else if (eq(key, "search_range") && number > 0 && number <= 20000) v->search_range = number;
        else if (eq(key, "part_health") && number > 0 && number <= 32767) v->part_health = number;
        else if (eq(key, "option_energy_permille") && number > 0 && number <= 4000) v->option_energy_permille = number;
        else if (eq(key, "default_color") && number >= 0 && number < 26) v->default_color = number;
        else if (eq(key, "option_start_percent") && number > 0 && number <= 100) v->option_start_percent = number;
        else mod->bad_variant = 1;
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

    Mod mod = {.folder = SDL_strdup(folder), .variant.base = -1};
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
        } else if (mod.min_engine < 0 || mod.min_engine > mod_version_number(PORT_MOD_ENGINE)) {
            record_error(&mod, "%s: invalid requirements or newer mod engine required (installed " PORT_MOD_ENGINE ")", folder);
            mod.valid = 0;
        } else if ((mod.socket_mask || mod.vulcan_pod[0][0] || mod.vulcan_pod[1][0]) &&
                   (mod.socket_mask != 65535 || !mod.has_variant || !mod.vulcan_pod[0][0] ||
                    !mod.vulcan_pod[1][0] || eq(mod.vulcan_pod[0], mod.vulcan_pod[1]))) {
            record_error(&mod, "%s: expected two [vulcan] pods with eight sockets each", folder);
        } else if (mod.bad_parts || (mod.part_count && !mod.has_variant)) {
            record_error(&mod, "%s: invalid [attachments] or missing [variant]", folder);
            mod.valid = 0;
        } else if (mod.has_variant && (mod.bad_variant || !eq(mod.game, "vs3") ||
                   !mod.variant.name[0] || mod.variant.base < 0 || mod.variant.base >= 160 ||
                   !mod_id_valid(mod.variant.id))) {
            record_error(&mod, "%s: invalid [variant] (vs3, id auto or free catalog row, based_on 0..159, name up to 30 bytes, check optional stat ranges)", folder);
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
    /* Resolve leaves first. A cycle never becomes ready. Preserve load order for overrides. */
    int changed;
    do {
        changed = 0;
        for (size_t i = 0; i < mod_count; ++i) {
            Mod *m = &mods[i];
            if (m->ready || !m->enabled || !m->valid || !m->compatible) continue;
            int d = 0;
            for (; d < m->dependency_count; ++d) {
                size_t j = 0;
                while (j < mod_count && !eq(mods[j].folder, m->dependencies[d].name)) ++j;
                if (j == mod_count || !mods[j].ready ||
                    mod_version_number(mods[j].version) < m->dependencies[d].version) break;
            }
            if (d == m->dependency_count) m->ready = changed = 1;
        }
    } while (changed);
    has_loadouts = has_stats = 0;
    for (size_t i = 0; i < mod_count; ++i) {
        Mod *m = &mods[i];
        if (m->enabled && m->valid && m->compatible && !m->ready) {
            record_error(m, "%s: missing, disabled, outdated or cyclic dependency", m->folder);
            m->valid = 0;
        }
        if (m->ready) {
            has_loadouts |= m->first != NULL;
            has_stats |= m->stat_first != NULL;
        }
    }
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

#include "variant_mesh.h"

#include "port_host.h"

static VsTexture textures[PORT_VS_VARIANT_MAX][VS_MATERIAL_MAX + 26];
static unsigned texture_pixels[PORT_VS_VARIANT_MAX];

/* PNG rows are top-down. GX RGBA8 stores each 4x4 tile in two 32-byte
   planes (AR and GB). Keep this data live across per-frame binding resets. */
static int load_texture(int slot, const Mod *m, unsigned id)
{
    VsTexture *tex = &textures[slot][id-1];
    if (tex->tiles) return 1;
    char *path = NULL;
    if (SDL_asprintf(&path, "%s/%s/textures/base_%02u.png", g_mods_dir, m->folder, id) < 0) return 0;
    SDL_IOStream *file = SDL_IOFromFile(path, "rb");
    SDL_free(path);
    if (!file) return 0;
    Uint8 header[24];
    Uint32 w = 0, h = 0;
    if (SDL_ReadIO(file, header, sizeof header) == sizeof header &&
        !memcmp(header, "\x89PNG\r\n\x1a\n\0\0\0\rIHDR", 16)) {
        memcpy(&w, header+16, 4);
        memcpy(&h, header+20, 4);
        w = SDL_Swap32BE(w);
        h = SDL_Swap32BE(h);
    }
    if (!w || !h || w > 2048 || h > 2048 || texture_pixels[slot]+w*h > 16777216 ||
        SDL_SeekIO(file, 0, SDL_IO_SEEK_SET) != 0) {
        SDL_CloseIO(file);
        return 0;
    }
    SDL_Surface *src = SDL_LoadPNG_IO(file, true);
    if (!src) return 0;
    SDL_Surface *rgba = src->w == (int)w && src->h == (int)h ?
                        SDL_ConvertSurface(src, SDL_PIXELFORMAT_RGBA32) : NULL;
    SDL_DestroySurface(src);
    if (!rgba) return 0;
    unsigned stride = (w+3)/4;
    Uint8 *tiles = SDL_calloc(stride*((h+3)/4), 64);
    if (tiles) {
        for (unsigned y = 0; y < h; ++y) {
            const Uint8 *p = (const Uint8 *)rgba->pixels + y*rgba->pitch;
            for (unsigned x = 0; x < w; ++x, p += 4) {
                Uint8 *t = tiles + (y/4*stride+x/4)*64 + ((y%4)*4+x%4)*2;
                t[0] = 255; t[1] = p[0]; t[32] = p[1]; t[33] = p[2];
            }
        }
        tex->tiles = tiles;
        tex->width = w;
        tex->height = h;
        texture_pixels[slot] += w*h;
        port_log("mods: variant %d texture %u (%ux%u)\n", m->variant.id, id, w, h);
    }
    SDL_DestroySurface(rgba);
    return tiles != NULL;
}

/* ZVM2 image IDs 129..154 select A..Z on the installed base model.
   Resolve through the catalog, never through a path supplied by a mod. */
static VsTexture *load_base_atlas(int slot, const Mod *m, unsigned id)
{
    unsigned letter = id - 129;
    VsTexture *tex = &textures[slot][VS_MATERIAL_MAX + letter];
    if (tex->tiles) return tex;
    PortDbgCatalog *cat = SDL_malloc(sizeof *cat);
    if (!cat) return NULL;
    int base = m->variant.base;
    char path[96] = {0};
    if (port_game_catalog_read(cat) && base >= 0 && base < cat->zoid_count && cat->zoids[base].valid)
        SDL_snprintf(path, sizeof path, "zoid/all_tex/%s_%c.tpl", cat->zoids[base].model, 'A'+letter);
    SDL_free(cat);
    if (!*path) return NULL;
    int entry = port_dvd_entry(path);
    Uint8 hdr[32];
    const unsigned size = 512*512/2;
    if (entry < 0 || port_dvd_read(entry, hdr, 0, sizeof hdr) != sizeof hdr ||
        memcmp(hdr, "\x00\x20\xaf\x30\0\0\0\1\0\0\0\x0c\0\0\0\x14", 16) ||
        memcmp(hdr+20, "\x02\0\x02\0\0\0\0\x0e\0\0\0\x40", 12) ||
        port_dvd_entry_size(entry) < 64+size || texture_pixels[slot]+512*512 > 16777216)
        return NULL;
    Uint8 *tiles = SDL_malloc(size);
    if (!tiles || port_dvd_read(entry, tiles, 64, size) != size) {
        SDL_free(tiles);
        return NULL;
    }
    tex->tiles = tiles;
    tex->width = tex->height = 512;
    tex->cmpr = 1;
    texture_pixels[slot] += 512*512;
    port_log("mods: variant %d using installed atlas %s\n", m->variant.id, path);
    return tex;
}

static int read_materials(SDL_IOStream *file, int slot, const Mod *m, VsMesh *mesh)
{
    const size_t bytes = mesh->count * sizeof mesh->uv[0];
    if (SDL_ReadIO(file, mesh->uv, bytes) != bytes || !SDL_ReadU32LE(file, &mesh->groups) ||
        !mesh->groups || mesh->groups > VS_MATERIAL_MAX) return 0;
    for (unsigned i = 0; i < mesh->count; ++i)
        for (int k = 0; k < 2; ++k)
            if (!(SDL_fabsf(mesh->uv[i][k]) <= 65536.f)) return 0;
    unsigned begin = 0;
    for (unsigned i = 0; i < mesh->groups; ++i) {
        VsMaterial *mat = &mesh->materials[i];
        Uint8 params[6];
        if (!SDL_ReadU32LE(file, &mat->end) || mat->end <= begin ||
            mat->end > mesh->count || mat->end % 3 ||
            SDL_ReadIO(file, params, sizeof params) != sizeof params ||
            (params[5] > VS_MATERIAL_MAX && (params[5] < 129 || params[5] > 154))) return 0;
        memcpy(mat->rgb, params, 3);
        mat->metallic = params[3];
        mat->roughness = params[4];
        if (params[5] >= 129) {
            mat->texture = load_base_atlas(slot, m, params[5]);
            if (!mat->texture) return 0;
        } else if (params[5]) {
            if (!load_texture(slot, m, params[5])) {
                port_log("mods: %s missing or invalid textures/base_%02u.png\n", m->folder, params[5]);
                return 0;
            }
            mat->texture = &textures[slot][params[5]-1];
        }
        begin = mat->end;
    }
    return begin == mesh->count;
}

static VsMesh *meshes[PORT_VS_VARIANT_MAX];

const VsMesh *port_mod_mesh_slot(int index)
{
    return index >= 0 && index < PORT_VS_VARIANT_MAX ? meshes[index] : NULL;
}

extern const void *port_vs_picture_tiles;
extern void port_gx_flush(void);
static unsigned char *pictures[PORT_VS_VARIANT_MAX];
static bool picture_attempted[PORT_VS_VARIANT_MAX];

static Uint64 hash_visual(Uint64 hash, const void *data, size_t n)
{
    const Uint8 *bytes = data;
    for (size_t i = 0; i < n; ++i) hash = (hash ^ bytes[i]) * 1099511628211ULL;
    return hash;
}

unsigned long long port_vs_appearance(int id)
{
    Uint64 h = 0x87e312531b8420a1ULL;
    for (const VsMesh *m = port_vs_mesh(id); m; m = m->next) {
        h = hash_visual(h, m, offsetof(VsMesh, xyz));
        h = hash_visual(h, m->xyz, m->count * sizeof m->xyz[0]);
        h = hash_visual(h, m->uv, m->count * sizeof m->uv[0]);
        h = hash_visual(h, &m->replace, sizeof m->replace);
        h = hash_visual(h, m->target, m->target_depth);
        h = hash_visual(h, &m->object, 1);
        for (unsigned i = 0; i < m->groups; ++i) {
            const VsMaterial *mat = &m->materials[i];
            h = hash_visual(h, mat, offsetof(VsMaterial, texture));
            const VsTexture *t = mat->texture;
            if (t) {
                h = hash_visual(h, t, offsetof(VsTexture, tiles));
                h = hash_visual(h, t->tiles, t->cmpr ? t->width*t->height/2 :
                                ((t->width+3)/4)*((t->height+3)/4)*64);
            }
        }
    }
    return h;
}

void port_vs_picture(int id)
{
    if (port_vs_picture_tiles) {
        port_gx_flush();
        port_vs_picture_tiles = NULL;
    }
    if (id < 0 || !port_vs_mesh(id)) return;
    int slot = 0;
    while (slot < PORT_VS_VARIANT_MAX && port_vs_variant_id(slot) != id) ++slot;
    if (slot == PORT_VS_VARIANT_MAX) return;
    if (!picture_attempted[slot]) {
        picture_attempted[slot] = true;
        char path[1200];
        SDL_snprintf(path, sizeof path, "%sportraits/%016llx.png", port_config_base_dir(), port_vs_appearance(id));
        SDL_Surface *src = SDL_LoadPNG(path);
        if (!src) {
            port_log("mods: using base portrait for %d, cannot read %s\n", id, path);
            return;
        }
        SDL_Surface *rgba = SDL_CreateSurface(512, 512, SDL_PIXELFORMAT_RGBA32);
        SDL_SetSurfaceBlendMode(src, SDL_BLENDMODE_NONE);
        bool ok = rgba && SDL_BlitSurfaceScaled(src, NULL, rgba, NULL, SDL_SCALEMODE_LINEAR);
        SDL_DestroySurface(src);
        Uint8 *tiles = ok ? SDL_malloc(512*512*4) : NULL;
        if (tiles) {
            for (int y = 0; y < 512; ++y) for (int x = 0; x < 512; ++x) {
                const Uint8 *p = (Uint8 *)rgba->pixels + y*rgba->pitch + x*4;
                Uint8 *t = tiles + (y/4*128+x/4)*64 + (y%4*4+x%4)*2;
                t[0] = p[3]; t[1] = p[0]; t[32] = p[1]; t[33] = p[2];
            }
            pictures[slot] = tiles;
            port_log("mods: ENTRY portrait %d %s\n", id, path);
        }
        SDL_DestroySurface(rgba);
    }
    port_gx_flush();
    port_vs_picture_tiles = pictures[slot];
}

static void clear_meshes(int slot)
{
    picture_attempted[slot] = false;
    if (pictures[slot]) {
        port_gfx_textures_invalidate();
        SDL_free(pictures[slot]);
        pictures[slot] = NULL;
    }
    if (texture_pixels[slot]) {
        port_gfx_textures_invalidate();
        for (int i = 0; i < VS_MATERIAL_MAX + 26; i++) SDL_free(textures[slot][i].tiles);
        memset(textures[slot], 0, sizeof textures[slot]);
        texture_pixels[slot] = 0;
    }
    while (meshes[slot]) {
        VsMesh *next = meshes[slot]->next;
        SDL_free(meshes[slot]);
        meshes[slot] = next;
    }
}

void port_mod_clear_vs_meshes(void)
{
    for (int slot = 0; slot < PORT_VS_VARIANT_MAX; ++slot) clear_meshes(slot);
}

/* The scene owns these independently of the mod list, which reloads at battle start. */
static void load_mesh(int slot, const Mod *m, const Attachment *part)
{
    const char *name = part ? part->name : "parts";
    char *path = NULL;
    if (SDL_asprintf(&path, "%s/%s/models/%s.zmesh", g_mods_dir, m->folder, name) < 0) return;
    SDL_IOStream *file = SDL_IOFromFile(path, "rb");
    SDL_free(path);
    if (!file) {
        if (part) port_log("mods: %s missing mesh %s\n", m->folder, name);
        return;
    }
    VsMesh *mesh = SDL_calloc(1, sizeof *mesh);
    const size_t header = offsetof(VsMesh, xyz);
    bool valid = mesh && SDL_ReadIO(file, mesh, header) == header &&
        (mesh->magic == 0x314d565a || mesh->magic == 0x324d565a) && mesh->base == (unsigned)m->variant.base &&
        mesh->depth <= sizeof mesh->path && mesh->count && mesh->count <= VS_MESH_MAX &&
        mesh->count % 3 == 0;
    if (valid && part)
        valid = mesh->depth == part->depth && !memcmp(mesh->path, part->path, part->depth);
    if (valid) {
        const size_t bytes = mesh->count * sizeof mesh->xyz[0];
        valid = SDL_ReadIO(file, mesh->xyz, bytes) == bytes;
        if (valid && mesh->magic == 0x324d565a)
            valid = read_materials(file, slot, m, mesh);
        else if (valid) {
            mesh->groups = 1;
            mesh->materials[0] = (VsMaterial){mesh->count, {175, 181, 189}, 0, 150, NULL};
        }
        valid = valid && SDL_TellIO(file) == SDL_GetIOSize(file);
        for (unsigned i = 0; valid && i < mesh->count; i++)
            for (int k = 0; k < 3; k++)
                if (!(SDL_fabsf(mesh->xyz[i][k]) <= 1000.f)) valid = false;
    }
    SDL_CloseIO(file);
    if (!valid) {
        SDL_free(mesh);
        port_log("mods: %s rejected mesh or joint mismatch %s\n", m->folder, name);
        return;
    }
    if (part && m->salvo_count && m->salvo_part && m->pods[0][0] &&
        (eq(name, m->pods[0]) || eq(name, m->pods[1]))) {
        mesh->salvo_part = m->salvo_part;
        mesh->salvo_count = m->salvo_count;
        if (m->has_pitch && m->salvo_count == 4 && !m->pods[1][0]) {
            mesh->has_pitch = 1;
            memcpy(mesh->pitch, m->pitch, sizeof mesh->pitch);
        }
    }
    if (part) {
        for (int side = 0; side < 2; ++side)
            if (!mesh->salvo_part && m->socket_mask && eq(name, m->vulcan_pod[side])) {
                mesh->vulcan_pod = side+1;
                memcpy(mesh->sockets, m->sockets[side], sizeof mesh->sockets);
            }
        mesh->replace = part->replace;
        mesh->target_depth = part->target_depth;
        memcpy(mesh->target, part->target, part->target_depth);
        mesh->object = part->object;
    }
    mesh->next = meshes[slot];
    meshes[slot] = mesh;
    port_log("mods: variant %d loaded %u triangles from %s/%s\n", m->variant.id,
             mesh->count / 3, m->folder, name);
}

/* Snapshot at VS entry. A reload during battle must not change either player's Zoid. */
int port_mod_vs_variants(PortVsVariant *out)
{
    SDL_Mutex *lock = mod_mutex();
    if (!lock || !PORT_IS_VS3) return 0;
    SDL_LockMutex(lock);
    int count = 0;
    for (size_t i = 0; i < mod_count; ++i) {
        const Mod *m = &mods[i];
        if (!m->enabled || !m->valid || !m->compatible || !m->has_variant) continue;
        int j = 0;
        while (j < count && (!m->variant.id || out[j].id != m->variant.id)) ++j;
        if (j < count)
            port_log("mods: VS variant ID %d overridden by %s\n", m->variant.id, m->folder);
        else if (count == PORT_VS_VARIANT_MAX) {
            port_log("mods: no VS slot for %s\n", m->folder);
            continue;
        }
        else ++count;
        out[j] = m->variant;
        Uint64 key = 14695981039346656037ULL;
        for (const unsigned char *p = (const unsigned char *)m->folder; *p; ++p)
            key = (key ^ SDL_tolower(*p)) * 1099511628211ULL;
        out[j].folder_key = key;
        clear_meshes(j);
        if (!m->part_count) load_mesh(j, m, NULL);
        for (int k = 0; k < m->part_count; ++k) load_mesh(j, m, &m->parts[k]);
        if (m->salvo_part || m->salvo_count || m->pods[0][0] || m->pods[1][0]) {
            int pods = 0;
            for (VsMesh *p = meshes[j]; p; p = p->next) pods += p->salvo_part != 0;
            if (pods != 1 + !!m->pods[1][0]) {
                for (VsMesh *p = meshes[j]; p; p = p->next) p->salvo_part = 0;
                port_log("mods: %s incomplete [salvo], disabled\n", m->folder);
            }
        }
    }
    SDL_UnlockMutex(lock);
    return count;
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
