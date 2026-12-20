/* Per-model lens UV overrides (mask tuner).
   masks.ini lives next to paint.ini and never touches game data or saves.
   The file is optional: a missing or corrupt file leaves the built-in table
   in charge, and unknown lines are preserved when the file is rewritten. */
#include "lens.h"
#include "port.h"
#include <SDL3/SDL.h>
#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <process.h>
#define paint_pid _getpid
#else
#include <unistd.h>
#define paint_pid getpid
#endif

#define LENS_MAX 64
#define LENS_MODEL 32

typedef struct {
    char model[LENS_MODEL];
    float uv[2][4];
} LensEntry;

static LensEntry file_table[LENS_MAX], env_table[LENS_MAX];
static unsigned nfile, nenv;
static SDL_SpinLock lens_lock;
static int lens_loaded;
static char *lens_document; /* last masks.ini text, for preserving unknown lines */

static const char *const lens_keys[8] = {
    "y_min", "y_max", "t_min", "t_max",
    "x_min_tmin", "x_min_tmax", "x_max_tmin", "x_max_tmax"
};

static int model_norm(const char *src, char out[LENS_MODEL])
{
    size_t n = 0;
    out[0] = 0;
    if (!src) return 0;
    while (src[n] && n + 1 < LENS_MODEL) {
        unsigned char c = (unsigned char)src[n];
        if (!isalnum(c)) break;
        out[n] = (char)tolower(c);
        ++n;
    }
    out[n] = 0;
    return n != 0 && src[n] == 0;
}

static LensEntry *table_find(LensEntry *table, unsigned count, const char *model)
{
    for (unsigned i = 0; i < count; ++i)
        if (!strcmp(table[i].model, model)) return &table[i];
    return NULL;
}

static void table_set(LensEntry *table, unsigned *count, const char *model,
                      const float uv[2][4])
{
    LensEntry *e = table_find(table, *count, model);
    if (!e) {
        if (*count >= LENS_MAX) return;
        e = &table[(*count)++];
        memset(e, 0, sizeof *e);
        snprintf(e->model, sizeof e->model, "%s", model);
    }
    memcpy(e->uv, uv, sizeof e->uv);
}

static void table_clear(LensEntry *table, unsigned *count, const char *model)
{
    for (unsigned i = 0; i < *count; ++i)
        if (!strcmp(table[i].model, model)) {
            memmove(&table[i], &table[i + 1], (*count - i - 1) * sizeof table[0]);
            --*count;
            return;
        }
}

static void lens_path(char *out, size_t size)
{
    const char *override = getenv("ZOIDS_PAINT_SAVE_DIR");
    if (override && *override) {
        snprintf(out, size, "%s/masks.ini", override);
        return;
    }
    char *pref = SDL_GetPrefPath("ZoidsPC", "Port");
    snprintf(out, size, "%smasks.ini", pref ? pref : "");
    SDL_free(pref);
}

void port_lens_path(char *out, size_t size)
{
    if (out && size) lens_path(out, size);
}

/* One raw line, newline included, so verbatim sections can be copied. */
typedef struct { const char *start; size_t len; } DocLine;

static DocLine doc_line(const char *p)
{
    const char *end = strchr(p, '\n');
    DocLine l = {p, end ? (size_t)(end - p + 1) : strlen(p)};
    return l;
}

static void line_text(DocLine l, char *out, size_t cap)
{
    size_t n = l.len;
    while (n && (l.start[n - 1] == '\n' || l.start[n - 1] == '\r')) --n;
    if (n >= cap) n = cap - 1;
    memcpy(out, l.start, n);
    out[n] = 0;
    char *s = out;
    while (isspace((unsigned char)*s)) ++s;
    if (s != out) memmove(out, s, strlen(s) + 1);
    n = strlen(out);
    while (n && isspace((unsigned char)out[n - 1])) out[--n] = 0;
}

/* 1 = key/value (filled), 0 = section header (name filled), -1 = other. */
static int line_kv(DocLine l, char *key, size_t kcap, char *value, size_t vcap,
                   int *is_header)
{
    char text[1024];
    line_text(l, text, sizeof text);
    *is_header = 0;
    if (!text[0] || text[0] == ';' || text[0] == '#') return -1;
    if (text[0] == '[') {
        char *close = strchr(text, ']');
        if (!close) return -1;
        *close = 0;
        snprintf(key, kcap, "%s", text + 1);
        *is_header = 1;
        return 0;
    }
    char *equals = strchr(text, '=');
    if (!equals) return -1;
    *equals = 0;
    char *k = text, *v = equals + 1;
    while (isspace((unsigned char)*k)) ++k;
    char *ke = k + strlen(k);
    while (ke > k && isspace((unsigned char)ke[-1])) *--ke = 0;
    while (isspace((unsigned char)*v)) ++v;
    char *ve = v + strlen(v);
    while (ve > v && isspace((unsigned char)ve[-1])) *--ve = 0;
    snprintf(key, kcap, "%s", k);
    snprintf(value, vcap, "%s", v);
    return 1;
}

static int lens_key_index(const char *key)
{
    for (int i = 0; i < 8; ++i)
        if (!strcmp(key, lens_keys[i])) return i;
    return -1;
}

static char *read_document(const char *path)
{
    SDL_IOStream *file = SDL_IOFromFile(path, "rb");
    if (!file) return NULL;
    Sint64 size = SDL_GetIOSize(file);
    char *doc = size >= 0 && size <= 1024 * 1024 ? malloc((size_t)size + 1) : NULL;
    size_t read = doc ? SDL_ReadIO(file, doc, (size_t)size) : 0;
    SDL_CloseIO(file);
    if (!doc || read != (size_t)size || memchr(doc, 0, read)) {
        free(doc);
        return NULL;
    }
    doc[read] = 0;
    return doc;
}

typedef struct {
    char model[LENS_MODEL];
    double value[8];
    unsigned fields;
} PendingLens;

static void pending_finish(PendingLens *p)
{
    if (p->fields != 0xffu || !p->model[0]) return;
    float uv[2][4] = {
        {(float)p->value[0], (float)p->value[1], (float)p->value[2], (float)p->value[3]},
        {(float)p->value[4], (float)p->value[5], (float)p->value[6], (float)p->value[7]}
    };
    table_set(file_table, &nfile, p->model, uv);
    memset(p, 0, sizeof *p);
}

static int parse_document(const char *doc)
{
    int versions = 0, valid = 0;
    char key[256], value[512];
    int header;
    for (const char *p = doc; p && *p; ) {
        DocLine l = doc_line(p);
        p += l.len;
        if (line_kv(l, key, sizeof key, value, sizeof value, &header) != 1) continue;
        if (!strcmp(key, "version")) {
            value[strcspn(value, ";")] = 0;
            ++versions;
            valid = !strcmp(value, "1");
        }
    }
    if (versions != 1 || !valid) return 0;
    int in_lens = 0;
    PendingLens pending = {0};
    for (const char *p = doc; p && *p; ) {
        DocLine l = doc_line(p);
        p += l.len;
        int kv = line_kv(l, key, sizeof key, value, sizeof value, &header);
        if (kv == 0) {
            pending_finish(&pending);
            in_lens = !strcmp(key, "lens");
            continue;
        }
        if (!in_lens || kv != 1) continue;
        if (!strcmp(key, "model")) {
            memset(pending.model, 0, sizeof pending.model);
            model_norm(value, pending.model);
            continue;
        }
        int index = lens_key_index(key);
        if (index < 0) continue;
        char *end;
        double v = strtod(value, &end);
        if (end == value || !isfinite(v)) continue;
        pending.value[index] = v;
        pending.fields |= 1u << index;
    }
    pending_finish(&pending);
    return 1;
}

static void parse_env(const char *text)
{
    nenv = 0;
    if (!text || !*text) return;
    char buffer[4096];
    if (strlen(text) >= sizeof buffer) {
        port_log("lens: ZOIDS_PAINT_LENS too long; ignored\n");
        return;
    }
    strcpy(buffer, text);
    char *entry = buffer;
    while (entry && *entry) {
        char *next = strchr(entry, ';');
        if (next) *next++ = 0;
        char *colon = strchr(entry, ':');
        char model[LENS_MODEL];
        if (!colon) {
            port_log("lens: ZOIDS_PAINT_LENS malformed entry\n");
            entry = next;
            continue;
        }
        *colon = 0;
        if (!model_norm(entry, model)) {
            port_log("lens: ZOIDS_PAINT_LENS malformed entry\n");
            entry = next;
            continue;
        }
        float v[8];
        int n = 0;
        char *q = colon + 1;
        while (n < 8) {
            char *end;
            float f = strtof(q, &end);
            if (end == q || !isfinite(f)) break;
            v[n++] = f;
            q = end;
            if (*q == ',') ++q;
            else break;
        }
        if (n != 8) {
            port_log("lens: ZOIDS_PAINT_LENS needs 8 values for %s\n", model);
            entry = next;
            continue;
        }
        float uv[2][4] = {{v[0], v[1], v[2], v[3]}, {v[4], v[5], v[6], v[7]}};
        table_set(env_table, &nenv, model, uv);
        port_log("lens: env %s = %.4g,%.4g,%.4g,%.4g,%.4g,%.4g,%.4g,%.4g\n", model,
                 v[0], v[1], v[2], v[3], v[4], v[5], v[6], v[7]);
        entry = next;
    }
}

static void lens_reload(void)
{
    nfile = nenv = 0;
    free(lens_document);
    lens_document = NULL;
    char path[2048];
    lens_path(path, sizeof path);
    char *doc = read_document(path);
    int ok = 1;
    if (doc) {
        if (!parse_document(doc)) {
            port_log("lens: unsupported or corrupt %s; keeping built-in table\n", path);
            nfile = 0;
            ok = 0;
        }
        if (ok) lens_document = doc;
        else free(doc);
    }
    parse_env(getenv("ZOIDS_PAINT_LENS"));
    lens_loaded = 1;
    if (ok && lens_document)
        port_log("lens: loaded %s (%u models)\n", path, nfile);
}

static void lens_ensure(void)
{
    if (!lens_loaded) lens_reload();
}

int port_lens_get(const char *model, float uv[2][4])
{
    char m[LENS_MODEL];
    if (!model_norm(model, m)) return 0;
    SDL_LockSpinlock(&lens_lock);
    lens_ensure();
    LensEntry *e = table_find(env_table, nenv, m);
    if (!e) e = table_find(file_table, nfile, m);
    if (e && uv) memcpy(uv, e->uv, sizeof e->uv);
    int found = e != NULL;
    SDL_UnlockSpinlock(&lens_lock);
    return found;
}

int port_lens_set(const char *model, const float uv[2][4])
{
    char m[LENS_MODEL];
    if (!model_norm(model, m) || !uv) return 0;
    for (int g = 0; g < 2; ++g)
        for (int i = 0; i < 4; ++i)
            if (!isfinite(uv[g][i])) return 0;
    SDL_LockSpinlock(&lens_lock);
    lens_ensure();
    table_set(file_table, &nfile, m, uv);
    SDL_UnlockSpinlock(&lens_lock);
    return 1;
}

int port_lens_clear(const char *model)
{
    char m[LENS_MODEL];
    if (!model_norm(model, m)) return 0;
    SDL_LockSpinlock(&lens_lock);
    lens_ensure();
    table_clear(file_table, &nfile, m);
    SDL_UnlockSpinlock(&lens_lock);
    return 1;
}

int port_lens_load(void)
{
    SDL_LockSpinlock(&lens_lock);
    lens_reload();
    unsigned count = nfile;
    SDL_UnlockSpinlock(&lens_lock);
    return (int)count;
}

int port_lens_parse_env(const char *text)
{
    SDL_LockSpinlock(&lens_lock);
    lens_ensure();
    parse_env(text);
    unsigned count = nenv;
    SDL_UnlockSpinlock(&lens_lock);
    return (int)count;
}

unsigned port_lens_count(void)
{
    SDL_LockSpinlock(&lens_lock);
    lens_ensure();
    unsigned count = nfile;
    SDL_UnlockSpinlock(&lens_lock);
    return count;
}

int port_lens_entry(unsigned index, char *model, size_t cap, float uv[2][4])
{
    SDL_LockSpinlock(&lens_lock);
    lens_ensure();
    int found = index < nfile;
    if (found) {
        if (model && cap) snprintf(model, cap, "%s", file_table[index].model);
        if (uv) memcpy(uv, file_table[index].uv, sizeof file_table[index].uv);
    }
    SDL_UnlockSpinlock(&lens_lock);
    return found;
}

/* Find the model of a [lens] section body, without adding it to a table. */
static int section_model(const char *begin, const char *end, char out[LENS_MODEL])
{
    out[0] = 0;
    char key[256], value[512];
    int header;
    for (const char *p = begin; p < end; ) {
        DocLine l = doc_line(p);
        p += l.len;
        if (line_kv(l, key, sizeof key, value, sizeof value, &header) == 1 &&
            !strcmp(key, "model"))
            model_norm(value, out);
    }
    return out[0] != 0;
}

static int write_text(SDL_IOStream *file, const char *text, size_t len)
{
    return SDL_WriteIO(file, text, len) == len;
}

static int write_entry(SDL_IOStream *file, const LensEntry *e)
{
    char text[512];
    int n = snprintf(text, sizeof text,
                     "[lens]\nmodel = %s\n%s = %.6g\n%s = %.6g\n%s = %.6g\n%s = %.6g\n"
                     "%s = %.6g\n%s = %.6g\n%s = %.6g\n%s = %.6g\n",
                     e->model,
                     lens_keys[0], e->uv[0][0], lens_keys[1], e->uv[0][1],
                     lens_keys[2], e->uv[0][2], lens_keys[3], e->uv[0][3],
                     lens_keys[4], e->uv[1][0], lens_keys[5], e->uv[1][1],
                     lens_keys[6], e->uv[1][2], lens_keys[7], e->uv[1][3]);
    return n > 0 && (size_t)n < sizeof text && write_text(file, text, (size_t)n);
}

static int managed_key(const char *key)
{
    return !strcmp(key, "model") || lens_key_index(key) >= 0;
}

int port_lens_save(void)
{
    char path[2048], temp[2200];
    lens_path(path, sizeof path);
    SDL_LockSpinlock(&lens_lock);
    lens_ensure();
    char *doc = lens_document ? SDL_strdup(lens_document) : NULL;
    LensEntry snapshot[LENS_MAX];
    unsigned count = nfile;
    memcpy(snapshot, file_table, sizeof snapshot);
    SDL_UnlockSpinlock(&lens_lock);

    snprintf(temp, sizeof temp, "%s.%d.%llu.tmp", path, paint_pid(),
             (unsigned long long)SDL_GetPerformanceCounter());
    SDL_IOStream *file = SDL_IOFromFile(temp, "wb");
    int ok = file != NULL && write_text(file, "version = 1\n", sizeof "version = 1\n" - 1);
    unsigned char written[LENS_MAX] = {0};
    char key[256], value[512];
    int header;
    for (const char *p = doc; ok && p && *p; ) {
        DocLine l = doc_line(p);
        const char *next = p + l.len;
        int kv = line_kv(l, key, sizeof key, value, sizeof value, &header);
        if (kv == 0) {
            const char *end = next;
            while (end && *end) {
                DocLine l2 = doc_line(end);
                char text[1024];
                line_text(l2, text, sizeof text);
                if (text[0] == '[') break;
                end += l2.len;
            }
            if (!strcmp(key, "lens")) {
                char model[LENS_MODEL];
                if (!section_model(next, end, model)) {
                    ok = write_text(file, p, (size_t)(end - p));
                } else {
                    const int keep = table_find(snapshot, count, model) != NULL;
                    LensEntry *e = keep ? table_find(snapshot, count, model) : NULL;
                    if (e) {
                        ok = write_entry(file, e);
                        written[e - snapshot] = 1;
                    }
                    /* Keep comments (and unknown keys of a kept section). */
                    for (const char *q = next; ok && q < end; ) {
                        DocLine l3 = doc_line(q);
                        q += l3.len;
                        char k3[256], v3[512];
                        int h3;
                        int kv3 = line_kv(l3, k3, sizeof k3, v3, sizeof v3, &h3);
                        if (e && kv3 == 1 && managed_key(k3)) continue;
                        char text[1024];
                        line_text(l3, text, sizeof text);
                        if (!text[0] || (!e && text[0] != ';' && text[0] != '#')) continue;
                        ok = write_text(file, l3.start, l3.len) &&
                             (l3.start[l3.len - 1] == '\n' ||
                              write_text(file, "\n", 1));
                    }
                }
            } else {
                ok = write_text(file, p, (size_t)(end - p));
            }
            p = end;
            continue;
        }
        if (kv == 1 && !strcmp(key, "version")) { p = next; continue; }
        ok = ok && write_text(file, l.start, l.len) &&
             (l.start[l.len - 1] == '\n' || write_text(file, "\n", 1));
        p = next;
    }
    for (unsigned i = 0; ok && i < count; ++i)
        if (!written[i]) ok = write_entry(file, &snapshot[i]);
    if (file) {
        ok = ok && SDL_FlushIO(file);
        if (!SDL_CloseIO(file)) ok = 0;
    }
    if (ok) ok = SDL_RenamePath(temp, path);
    if (!ok) SDL_RemovePath(temp);
    port_log("lens: %s %s\n", ok ? "saved" : "could not save", path);
    if (ok) {
        SDL_LockSpinlock(&lens_lock);
        free(lens_document);
        lens_document = read_document(path);
        SDL_UnlockSpinlock(&lens_lock);
    }
    SDL_free(doc);
    return ok;
}
