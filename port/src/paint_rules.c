/* Owner/model paint rules and paint.ini persistence. */
#include "paint_internal.h"
#include "port.h"
#include <ctype.h>
#include <errno.h>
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

static const char *const owner_names[] = {"player1", "player2", "cpu"};

static char *trim(char *text)
{
    while (isspace((unsigned char)*text)) ++text;
    size_t n = strlen(text);
    while (n && isspace((unsigned char)text[n - 1])) text[--n] = 0;
    return text;
}

const char *paint_line(const char *line, PaintLine *p)
{
    const char *end = strchr(line, '\n');
    size_t len = end ? (size_t)(end - line) : strlen(line);
    p->key = p->value = NULL;
    p->header = 0;
    if (len < sizeof p->text) {
        memcpy(p->text, line, len);
        p->text[len] = 0;
        char *text = trim(p->text);
        if (*text == '[') {
            p->header = 1;
            if (!strcmp(text, "[rule]")) p->section = FILE_RULE;
            else if (!strcmp(text, "[presets]")) p->section = FILE_PRESETS;
            else p->section = FILE_UNKNOWN;
        } else if (*text && *text != ';' && *text != '#') {
            char *equals = strchr(text, '=');
            if (equals) {
                *equals = 0;
                p->key = trim(text);
                p->value = trim(equals + 1);
            }
        }
    }
    return line + len + (end != NULL);
}

static char *paint_file_path(void)
{
    const char *override = getenv("ZOIDS_PAINT_SAVE_DIR");
    char *pref = NULL, *path = NULL;
    if (!override || !*override) {
        pref = SDL_GetPrefPath("ZoidsPC", "Port");
        if (pref) SDL_asprintf(&path, "%spaint.ini", pref);
    } else {
        SDL_asprintf(&path, "%s/paint.ini", override);
    }
    SDL_free(pref);
    return path;
}

/* Preset values use the normal spec grammar. A single @name expands to that
   value, without recursion, and the original spec remains editable in the file. */
static void preset_value(const char *document, const char *name, char value[512])
{
    PaintLine p = {0};
    value[0] = 0;
    for (const char *line = document; line && *line; ) {
        line = paint_line(line, &p);
        if (p.section == FILE_PRESETS && p.key && !strcmp(p.key, name) &&
            p.value[0] && p.value[0] != '@' && strlen(p.value) < 512)
            strcpy(value, p.value);
    }
}

int resolve_rule(PaintRule *table, int owner, const char *model,
                 const char *spec, const char *document)
{
    if (*spec != '@')
        return rule_apply_set(table, owner, model, spec, spec);
    char value[512];
    preset_value(document, spec + 1, value);
    if (value[0]) return rule_apply_set(table, owner, model, spec, value);
    port_log("paint: unknown preset '%s'\n", spec);
    return 0;
}

static int paint_rule_key(const char *key)
{
    if (!key) return 0;
    if (!strcmp(key, "owner")) return 1;
    if (!strcmp(key, "model")) return 2;
    if (!strcmp(key, "spec")) return 3;
    return 0;
}

static unsigned read_rule_field(PaintLine *p, PortPaintRuleInfo *rule)
{
    int key = paint_rule_key(p->key);
    if (!key) return 0;
    if (key != 3) p->value[strcspn(p->value, ";")] = 0;
    char *value = trim(p->value);
    if (key == 1) {
        rule->owner = -1;
        int copy;
        char tail;
        if (sscanf(value, "copy%d%c", &copy, &tail) == 1 && copy >= 2 && copy <= PAINT_MAX_COPIES)
            rule->owner = PAINT_OWNER_COPY + copy - 2;
        for (int i = 0; i < 3; ++i)
            if (!strcmp(value, owner_names[i])) rule->owner = i;
    } else if (key == 2) {
        copy_model_name(rule->model, sizeof rule->model, value);
        if (strlen(rule->model) != strlen(value)) rule->model[0] = 0;
    } else {
        rule->spec[0] = 0;
        if (strlen(value) < sizeof rule->spec) strcpy(rule->spec, value);
    }
    return 1u << (key - 1);
}

static void finish_file_rule(PaintRule *table, const PortPaintRuleInfo *rule,
                             unsigned fields, const char *document)
{
    if (!fields) return;
    if (fields != 7 || rule->owner < 0 || !rule->model[0] || !rule->spec[0]) {
        port_log("paint: ignoring incomplete or invalid paint.ini rule\n");
        return;
    }
    resolve_rule(table, rule->owner, rule->model, rule->spec, document);
}

void rules_file_load(void)
{
    rules_file_done = 1;
    rules_file_writable = 0;
    char *path = paint_file_path();
    if (!path) return;
#ifdef __ANDROID__
    const int missing = access(path, F_OK) != 0 && errno == ENOENT;
    SDL_IOStream *file = missing ? NULL : SDL_IOFromFile(path, "rb");
#else
    SDL_IOStream *file = SDL_IOFromFile(path, "rb");
#endif
    if (!file) {
        /* A missing file represents an empty table. Existing unreadable files
           are left alone. */
#ifdef __ANDROID__
        if (missing) {
#else
        SDL_PathInfo info;
        if (!SDL_GetPathInfo(path, &info)) {
#endif
            rules_file_writable = 1;
            SDL_LockSpinlock(&rule_lock);
            memset(rules, 0, sizeof rules);
            SDL_UnlockSpinlock(&rule_lock);
            free(rules_document);
            rules_document = NULL;
        }
        goto done;
    }
    Sint64 size = SDL_GetIOSize(file);
    char *doc = size >= 0 && size <= 1024 * 1024 ? malloc((size_t)size + 1) : NULL;
    size_t read = doc ? SDL_ReadIO(file, doc, (size_t)size) : 0;
    SDL_CloseIO(file);
    if (!doc || read != (size_t)size || memchr(doc, 0, read)) {
        free(doc);
        goto done;
    }
    doc[read] = 0;
    PaintLine p = {0};
    int versions = 0, valid = 0;
    const char *start = read >= 3 && !memcmp(doc, "\xef\xbb\xbf", 3) ? doc + 3 : doc;
    for (const char *line = start; *line; ) {
        line = paint_line(line, &p);
        if (p.section != FILE_ROOT || !p.key || strcmp(p.key, "version")) continue;
        ++versions;
        p.value[strcspn(p.value, ";")] = 0;
        valid = !strcmp(trim(p.value), "1");
    }
    PaintRule *table = versions == 1 && valid ? calloc(PAINT_MAX_RULES, sizeof *table) : NULL;
    if (!table) {
        free(doc);
        goto done;
    }
    p.section = FILE_ROOT;
    PortPaintRuleInfo rule = {.owner = -1};
    unsigned fields = 0;
    for (const char *line = start; *line; ) {
        line = paint_line(line, &p);
        if (p.header) {
            finish_file_rule(table, &rule, fields, start);
            rule = (PortPaintRuleInfo){.owner = -1};
            fields = 0;
        }
        if (p.section == FILE_RULE)
            fields |= read_rule_field(&p, &rule);
    }
    finish_file_rule(table, &rule, fields, start);
    SDL_LockSpinlock(&rule_lock);
    memcpy(rules, table, sizeof rules);
    SDL_UnlockSpinlock(&rule_lock);
    free(table);
    free(rules_document);
    if (start != doc) memmove(doc, start, read - 2);
    rules_document = doc;
    rules_file_writable = 1;
    port_log("paint: loaded %s\n", path);
done:
    if (!rules_file_writable)
        port_log("paint: invalid, unreadable or unsupported paint.ini; keeping rules and file: %s\n", path);
    SDL_free(path);
}

static int paint_write(SDL_IOStream *file, const char *data, size_t len)
{
    return SDL_WriteIO(file, data, len) == len;
}

static int write_rule(SDL_IOStream *file, const PortPaintRuleInfo *rule, const char *replacing)
{
    /* Older workshop versions linked models to a preset by name. Preserve
       their previous appearance when another model replaces that preset. */
    char old[512] = {0};
    if (replacing && rule->spec[0] == '@' && !strcmp(rule->spec + 1, replacing))
        preset_value(rules_document, replacing, old);
    char text[640], copy[16];
    if (rule->owner >= PAINT_OWNER_COPY)
        snprintf(copy, sizeof copy, "copy%d", rule->owner - PAINT_OWNER_COPY + 2);
    int len = snprintf(text, sizeof text, "[rule]\nowner = %s\nmodel = %s\nspec = %s\n",
                       rule->owner >= PAINT_OWNER_COPY ? copy : owner_names[rule->owner], rule->model, old[0] ? old : rule->spec);
    return len > 0 && (size_t)len < sizeof text && paint_write(file, text, (size_t)len);
}

static PaintRule *find_file_rule(const char *line)
{
    PaintLine p = {.section = FILE_RULE};
    PortPaintRuleInfo key = {.owner = -1};
    while (*line) {
        line = paint_line(line, &p);
        if (p.header) break;
        read_rule_field(&p, &key);
    }
    return rule_find(rules, key.owner, key.model);
}

int rules_file_save(const char *preset_name, const char *preset_spec)
{
    char *path = paint_file_path(), *temp = NULL;
    if (!path || !rules_file_writable) {
        port_log("paint: paint.ini save unavailable; reload a supported file first\n");
        SDL_free(path);
        return 0;
    }
    SDL_asprintf(&temp, "%s.%d.%llu.tmp", path, paint_pid(),
                 (unsigned long long)SDL_GetPerformanceCounter());
    SDL_IOStream *file = temp ? SDL_IOFromFile(temp, "wb") : NULL;
    int ok = file && paint_write(file, "version = 1\n", sizeof "version = 1\n" - 1);
    unsigned char written[PAINT_MAX_RULES] = {0};
    PaintLine p = {0};
    const char *header = NULL;
    size_t header_len = 0;
    int preset_written = 0;
    /* Preserve unknown lines under their original sections. Rewrite only the
       managed rule keys, leaving extension fields and presets editable. */
    for (const char *line = rules_document; ok && line && *line; ) {
        const char *next = paint_line(line, &p);
        size_t len = (size_t)(next - line);
        if (preset_name && p.section == FILE_PRESETS && p.key && !strcmp(p.key, preset_name)) {
            if (!preset_written) {
                char value[560];
                int n = snprintf(value, sizeof value, "%s = %s\n", preset_name, preset_spec);
                ok = n > 0 && (size_t)n < sizeof value && paint_write(file, value, (size_t)n);
                preset_written = 1;
            }
            line = next;
            continue;
        }
        if (p.header) {
            header = p.section == FILE_RULE ? line : NULL;
            header_len = len;
            PaintRule *rule = header ? find_file_rule(next) : NULL;
            if (rule && !written[rule - rules]) {
                ok = write_rule(file, &rule->info, preset_name);
                written[rule - rules] = 1;
                header = NULL;
            }
        }
        if ((p.header && p.section == FILE_RULE) ||
            (p.section == FILE_RULE && paint_rule_key(p.key)) ||
            (p.section == FILE_ROOT && p.key && !strcmp(p.key, "version"))) {
            line = next;
            continue;
        }
        if (header && len <= strspn(line, " \r\n\t")) {
            line = next;
            continue;
        }
        if (header) {
            ok = paint_write(file, header, header_len);
            header = NULL;
        }
        ok = ok && paint_write(file, line, len);
        if (ok && line[len - 1] != '\n') ok = paint_write(file, "\n", 1);
        line = next;
    }
    for (unsigned i = 0; ok && i < PAINT_MAX_RULES; ++i) {
        if (rules[i].used && !written[i])
            ok = write_rule(file, &rules[i].info, preset_name);
    }
    if (ok && preset_name && !preset_written) {
        char value[560];
        int n = snprintf(value, sizeof value, "\n[presets]\n%s = %s\n", preset_name, preset_spec);
        ok = n > 0 && (size_t)n < sizeof value && paint_write(file, value, (size_t)n);
    }
    if (file) {
        ok = ok && SDL_FlushIO(file);
        if (!SDL_CloseIO(file)) ok = 0;
    }
    if (ok) ok = SDL_RenamePath(temp, path);
    if (!ok && temp) SDL_RemovePath(temp);
    port_log("paint: %s %s\n", ok ? "saved" : "could not save", path);
    SDL_free(temp);
    SDL_free(path);
    return ok;
}

int port_paint_preset_name(unsigned index, char name[32])
{
    PaintLine p = {0};
    for (const char *line = rules_document; line && *line; ) {
        line = paint_line(line, &p);
        if (p.section == FILE_PRESETS && p.key && *p.key && strlen(p.key) < 32 &&
            *p.value && index-- == 0) {
            strcpy(name, p.key);
            return 1;
        }
    }
    return 0;
}
