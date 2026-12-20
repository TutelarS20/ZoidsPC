/* Paint pack/palette manager and non-Vulkan CPU fallback.
   Derived packs are never game-data writes. */
#include "config_file.h"
#include "paint.h"
#ifdef __ANDROID__
#include <unistd.h>
#endif
#include "paint_internal.h"
#include "lens.h"
#include "port.h"
_Static_assert(sizeof(PortPaintParams) == 240, "PortPaintParams std140 size");
#include <SDL3/SDL.h>
#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned generation;
static int initialized;
static uint64_t hashes[26];
static unsigned nhashes;
static uint8_t *composed;
static float colors[8][3];
static SDL_SpinLock request_lock;
static char requested_spec[2048];
static int requested, requested_logo;
static int gpu_paint, instance = -1;
static float damage_wear;
static struct {
    char model[32];
    uint64_t hashes[26];
    unsigned count;
    char letter[26];
    float preset[26][8][3];
    unsigned char has_preset[26];
    unsigned char has_visor_mask;
    unsigned palette_count;
    char palette_names[26][32];
    uint8_t *palette_layers[2];
    uint8_t *layer[PAINT_LAYERS];
} packs[PAINT_MAX_PACKS];
static unsigned npacks;
static struct { uint64_t hash; char model[8]; char letter; } pindex[4096];
static unsigned npindex;
static int pindex_built;
static struct { PortPaintParams params; int pack; } slots[17];
static int slots_ready;

/* Owner-scoped paint rules, keyed by the zoid archive/model (e.g. b02), not by
   the mission's Zoid[] slot. Rule edits are queued from any thread and applied
   on the render thread at the frame boundary (port_paint_update). */
#define PAINT_MAX_RULE_REQUESTS 128
typedef struct {
    int op;
    int owner;
    char model[32];
    char spec[512];
} PaintRuleRequest;
PaintRule rules[PAINT_MAX_RULES];
PaintRule env_rules[PAINT_MAX_RULES];
static PaintRule preview, remotes[4];

static PaintRule *effective_rule(int owner, const char *model)
{
    if (owner == PAINT_OWNER_REMOTE + 4) return preview.used && !strcmp(preview.info.model,model) ? &preview : NULL;
    if (owner >= PAINT_OWNER_REMOTE && owner < PAINT_OWNER_REMOTE + 4) {
        PaintRule *r = &remotes[owner - PAINT_OWNER_REMOTE];
        return r->used && !strcmp(r->info.model, model) ? r : NULL;
    }
    PaintRule *r = rule_find(env_rules, owner, model);
    return r ? r : rule_find(rules, owner, model);
}

const PortPaintParams *paint_personal_params(const char *model, int owner)
{
    if (!gpu_paint || !model) return NULL;
    port_paint_generation();
    char key[32];
    copy_model_name(key, sizeof key, model);
    PaintRule *r = effective_rule(owner, key);
    return r && r->pack >= 0 ? &r->params : NULL;
}
static int preview_scope;
enum { RULE_SET, RULE_CLEAR, RULE_CLEAR_ALL, RULE_SET_SAVE, RULE_SAVE, RULE_LOAD };
static PaintRuleRequest rule_requests[PAINT_MAX_RULE_REQUESTS];
static unsigned nrule_requests;
SDL_SpinLock rule_lock;
static int rules_env_done;
int rules_file_done, rules_file_writable;
char *rules_document;
static char instance_model[32];
static int instance_owner = -1;
static int trace_identities;
static struct { char model[32]; int owner; } traced[16];

static int pack_meta(int p, const char *dir);
static int pack_load(const char *model);
static void index_build(void);
static int parse_spec(const char *spec, int logo, PortPaintParams *u, int *pack_out, unsigned *gear);
static void rules_env_load(void);

/* Verified lens UV islands per model, in texels of the 512x512 reference
   atlas. Only add a model after its lens geometry has been checked: a wrong
   rectangle would tint/glow ordinary armor. Layout per entry:
   {y_min, y_max, t_min, t_max}, {x_min at t_min, x_min at t_max,
   x_max at t_min, x_max at t_max}. */
typedef struct {
    const char *model;
    float uv[2][4];
} PaintVisorUV;
static const PaintVisorUV visor_uv_table[] = {
    {"b02", {{90.51f, 107.97f, 90.76f, 107.72f},
             {344.06f, 349.69f, 375.30f, 375.08f}}},
};
static const PaintVisorUV *visor_lens(const char *model)
{
    if (!model || !*model) return NULL;
    for (unsigned i = 0; i < sizeof visor_uv_table / sizeof visor_uv_table[0]; ++i)
        if (!strcmp(model, visor_uv_table[i].model)) return &visor_uv_table[i];
    return NULL;
}

static int pack_supports_visor(int pack)
{
    if (pack < 0 || (unsigned)pack >= npacks) return 0;
    return packs[pack].has_visor_mask || visor_lens(packs[pack].model) != NULL ||
           port_lens_get(packs[pack].model, NULL);
}

static int pack_apply_visor(int pack, PortPaintParams *u)
{
    memset(u->visor_uv, 0, sizeof u->visor_uv);
    u->visor_mask_valid = 0.f;
    if (pack < 0 || (unsigned)pack >= npacks) return 0;
    if (packs[pack].has_visor_mask) {
        u->visor_mask_valid = 1.f;
        return 1;
    }
    /* masks.ini / ZOIDS_PAINT_LENS wins over the built-in verified table. */
    if (port_lens_get(packs[pack].model, u->visor_uv)) {
        port_log("paint: lens override %s applied\n", packs[pack].model);
        return 1;
    }
    const PaintVisorUV *lens = visor_lens(packs[pack].model);
    if (lens) {
        memcpy(u->visor_uv, lens->uv, sizeof u->visor_uv);
        return 1;
    }
    return 0;
}

void copy_model_name(char *dst, size_t cap, const char *src)
{
    size_t n = 0;
    if (!cap) return;
    if (src)
        for (; src[n] && n + 1 < cap; n++) {
            unsigned char c = (unsigned char)src[n];
            if (!isalnum(c)) break; /* same character set load_paint accepts */
            dst[n] = (char)tolower(c);
        }
    dst[n] = 0;
}

void port_paint_remote(const char *model, const PaintStyle *style)
{
    if (!model) memset(remotes, 0, sizeof remotes);
    else port_paint_seat(0, model, style);
}

void port_paint_seat(unsigned seat, const char *model, const PaintStyle *style)
{
    if (seat >= 4) return;
    PaintRule *remote = &remotes[seat];
    memset(remote, 0, sizeof *remote);
    if (!gpu_paint || !model || !style || !style->enabled || !paint_style_valid(style)) return;
    copy_model_name(remote->info.model, sizeof remote->info.model, model);
    if (!remote->info.model[0]) return;
    unsigned before = npacks;
    remote->pack = pack_load(remote->info.model);
    if (remote->pack < 0) return;
    generation += npacks != before;
    paint_decode_style(style, &remote->params);
    // Resolve the catalog locally. Never index beyond a missing or shorter pack.
    if (style->palette && style->palette <= packs[remote->pack].palette_count) {
        remote->params.palette_row = (style->palette - 1) * 9;
        remote->params.palette_mode = style->mode;
        remote->params.visor[3] = 0;
    }
    unsigned overrides = 0;
    for (unsigned i = 0; i < 30; ++i) {
        if (!(style->mounted[i / 8] & (1u << (i % 8)))) continue;
        const unsigned char *rgb = style->rgb[i];
        remote->gear[i] = 0x1000000u | ((unsigned)rgb[0] << 16) | ((unsigned)rgb[1] << 8) | rgb[2];
        ++overrides;
    }
    if (remote->params.visor[3] > 0 && !pack_apply_visor(remote->pack, &remote->params))
        remote->params.visor[3] = 0;
    remote->used = 1;
    port_log("paint: remote model=%s pack=%d seat=%u palette=%u mode=%d mounts=%u crc=%08x\n",
             remote->info.model, remote->pack, seat, style->palette,
             (int)remote->params.palette_mode, overrides, SDL_crc32(0, style, sizeof *style));
}

static void slots_init(void)
{
    if (slots_ready) return;
    for (int i = 0; i < 17; i++) slots[i].pack = i == 16 ? -1 : -2;
    slots_ready = 1;
}

PaintRule *rule_find(PaintRule *table, int owner, const char *model)
{
    if (owner < 0 || !model || !*model) return NULL;
    for (unsigned i = 0; i < PAINT_MAX_RULES; i++)
        if (table[i].used && table[i].info.owner == owner && !strcmp(table[i].info.model, model))
            return &table[i];
    return NULL;
}

void port_paint_set_gpu(int enabled)
{
    gpu_paint = enabled;
    const char *trace = getenv("ZOIDS_PAINT_TRACE");
    trace_identities = enabled && trace && !strcmp(trace, "1");
}
int port_paint_gpu(void) { return gpu_paint; }
void port_paint_set_instance_ex(int id, const char *model, int owner, float hp_ratio)
{
    instance = id >= 0 && id < 16 ? id : -1;
    instance_owner = instance >= 0 ? owner : -1;
    copy_model_name(instance_model, sizeof instance_model, instance >= 0 ? model : NULL);
    damage_wear = fminf(1, fmaxf(0, 1-hp_ratio));
    if (trace_identities && instance >= 0 && instance_model[0] &&
        (traced[instance].owner != owner || strcmp(traced[instance].model, instance_model))) {
        traced[instance].owner = owner;
        strcpy(traced[instance].model, instance_model);
        port_log("paint: identity slot=%d owner=%d model=%s\n", instance, owner, instance_model);
    }
}
void port_paint_set_instance(int id, float hp_ratio)
{
    port_paint_set_instance_ex(id, NULL, -1, hp_ratio);
}
/* Mounted meshes have their own UVs. Reuse the enclosing preview or
   portrait identity. In battle the equipment pass follows the body pass. */
static int equipment_scope, equipment_instance, equipment_mount;
void port_paint_equipment_begin(int slot, const char *model, int owner, int mount)
{
    equipment_scope = 1;
    equipment_mount = mount;
    equipment_instance = instance < 0 && !preview_scope && slot >= 0 && slot < 16;
    if (equipment_instance) port_paint_set_instance_ex(slot, model, owner, 1.f);
}

void port_paint_equipment_end(void)
{
    if (equipment_instance) port_paint_clear_instance();
    equipment_instance = equipment_scope = 0;
}

void port_paint_clear_instance(void)
{
    instance = -1;
    instance_owner = -1;
    instance_model[0] = 0;
    damage_wear = 0;
}
static void paint_snapshot_raw(PortPaintParams *params, int *pack)
{
    port_paint_generation();
    if (preview_scope && preview.used) {
        *params = preview.params;
        *pack = preview.pack;
        return;
    }
    slots_init();
    int s = instance < 0 ? 16 : instance;
    /* An explicit debug slot override (pN=, including off) wins over rules. */
    if (instance >= 0 && slots[s].pack != -2) {
        /* fall through to the per-slot/global table below */
    } else if (instance >= 0 && instance_model[0]) {
        PaintRule *r = effective_rule(instance_owner, instance_model);
        if (r) {
            *params = r->params;
            params->control[0] = fminf(1, params->control[0] + damage_wear);
            *pack = r->pack;
            return;
        }
    }
    if (slots[s].pack == -2) s = 16; /* unset inherits; explicit off does not */
    *params = slots[s].params;
    params->control[0] = fminf(1, params->control[0] + damage_wear);
    *pack = slots[s].pack;
}

/* The mask tuner edits lens overrides while the workshop preview is running;
   re-read them here so the change reaches the uniform without a reparse. */
void port_paint_snapshot(PortPaintParams *params, int *pack)
{
    paint_snapshot_raw(params, pack);
    if (equipment_scope) {
        if (*pack >= 0 && (unsigned)equipment_mount < 30) {
            const PaintRule *r = preview_scope ? &preview : effective_rule(instance_owner, instance_model);
            unsigned color = r ? r->gear[equipment_mount] : 0;
            if (color)
                for (int c = 0; c < 3; ++c) {
                    params->color[0][c] = ((color >> (16 - c*8)) & 255) / 255.f;
                    params->color[1][c] = params->color[0][c] * .65f;
                }
        }
        *pack = *pack >= 0 ? PAINT_PACK_EQUIPMENT : -1;
        return;
    }
    // Older saves can contain a manual tint in addition to a V8 palette.
    if (params->palette_mode > 0.f) params->visor[3] = 0.f;
    if (params->visor[3] <= 0.f || params->visor_mask_valid > .5f) return;
    if (*pack < 0 || (unsigned)*pack >= npacks) return;
    float uv[2][4];
    if (port_lens_get(packs[*pack].model, uv)) memcpy(params->visor_uv, uv, sizeof uv);
}

int port_paint_apply_auto_visor(int pack, PortPaintParams *params)
{
    if (params->visor[3] != 0.f || !pack_apply_visor(pack, params))
        return 0;
    params->visor[3] = 2.f;
    return 1;
}

int port_paint_match(const void *cmpr, unsigned fmt, unsigned w, unsigned h, int *variant)
{
    if (variant) *variant = -1;
    static int log_on = -1;
    if (log_on < 0) log_on = getenv("ZOIDS_PAINT_LOG") && !strcmp(getenv("ZOIDS_PAINT_LOG"), "1");
    if (log_on) port_log("paint-log: match fmt=%u %ux%u gpu=%d\n", fmt, w, h, gpu_paint);
    if (!gpu_paint || !cmpr || fmt != 14 || w != h || (w != 512 && w != 128)) return -1;
    uint64_t hash = UINT64_C(14695981039346656037);
    for (unsigned i = 0; i < w*h/2; i++)
        hash = (hash ^ ((const uint8_t *)cmpr)[i]) * UINT64_C(1099511628211);
    for (unsigned p = 0; p < npacks; p++)
        for (unsigned i = 0; i < packs[p].count; i++)
            if (packs[p].hashes[i] == hash) {
                if (variant) *variant = (int)i;
                if (log_on) port_log("paint-log: hit hash=%016llx pack=%s variant=%d\n",
                                     (unsigned long long)hash, packs[p].model, (int)i);
                return (int)p;
            }
    if (!pindex_built) index_build();
    for (unsigned n = 0; n < npindex; n++)
        if (pindex[n].hash == hash) {
            int p = pack_load(pindex[n].model);
            if (p >= 0)
                for (unsigned i = 0; i < packs[p].count; i++)
                    if (packs[p].hashes[i] == hash) {
                        if (variant) *variant = (int)i;
                        if (log_on) port_log("paint-log: hit hash=%016llx pack=%s variant=%d\n",
                                             (unsigned long long)hash, packs[p].model, (int)i);
                        return p;
                    }
        }
    if (log_on) port_log("paint-log: miss hash=%016llx\n", (unsigned long long)hash);
    return -1;
}

int port_paint_variant_colors(int pack, int variant, float out[8][3])
{
    if (pack < 0 || (unsigned)pack >= npacks || variant < 0 ||
        (unsigned)variant >= packs[pack].count || !packs[pack].has_preset[variant])
        return 0;
    memcpy(out, packs[pack].preset[variant], sizeof packs[pack].preset[variant]);
    return 1;
}
const uint8_t *port_paint_layer(int pack, int layer)
{
    return pack >= 0 && (unsigned)pack < npacks && layer >= 0 && layer < PAINT_LAYERS ?
        packs[pack].layer[layer] : NULL;
}

const uint8_t *port_paint_palette_layer(int pack, int layer)
{
    return pack >= 0 && (unsigned)pack < npacks && (unsigned)layer < 2 ?
        packs[pack].palette_layers[layer] : NULL;
}

static int select_palette(int pack, int index, int mode, PortPaintParams *params, int reset)
{
    if ((unsigned)pack >= npacks || (unsigned)index >= packs[pack].palette_count ||
        mode < 1 || mode > 3) return 0;
    params->palette_row = (float)(index * 9);
    params->palette_mode = (float)mode;
    if (reset) {
        for (int ch = 0; ch < 8; ++ch) {
            const uint8_t *mid = packs[pack].palette_layers[1] + ((index*9+ch)*512+128)*4;
            for (int c = 0; c < 3; ++c) params->color[ch][c] = mid[c]/255.f;
        }
    }
    return 1;
}

int port_paint_preview_palettes(char names[26][32], int *selected, int *mode)
{
    int p = preview.pack;
    if (!preview.used || (unsigned)p >= npacks) return 0;
    *selected = preview.params.palette_mode ? (int)preview.params.palette_row / 9 : -1;
    *mode = (int)preview.params.palette_mode;
    memcpy(names, packs[p].palette_names, sizeof packs[p].palette_names);
    return (int)packs[p].palette_count;
}

int port_paint_preview_palette(int index, int mode, float rgb[8][3])
{
    if (!preview.used) return 0;
    if (index < 0) {
        if (!preview.params.palette_mode) return 0;
        index = (int)preview.params.palette_row / 9;
        if (!select_palette(preview.pack,index,mode,&preview.params,0)) return 0;
    } else if (!select_palette(preview.pack,index,mode,&preview.params,1)) return 0;
    for (int i=0; i<8; ++i) memcpy(rgb[i],preview.params.color[i],sizeof rgb[i]);
    return 1;
}

int port_paint_request(const char *spec, int logo)
{
    if (spec && strlen(spec) >= sizeof requested_spec)
        return 0;
    SDL_LockSpinlock(&request_lock);
    snprintf(requested_spec, sizeof requested_spec, "%s", spec ? spec : "");
    requested_logo = logo != 0;
    requested = 1;
    SDL_UnlockSpinlock(&request_lock);
    return 1;
}

static int rule_enqueue(int op, int owner, const char *model, const char *spec)
{
    char m[32];
    if (!model) return 0;
    copy_model_name(m, sizeof m, model);
    if (!m[0] || strlen(m) != strlen(model)) return 0;
    if (spec && (strlen(spec) >= sizeof rule_requests[0].spec || strpbrk(spec, "\r\n"))) return 0;
    SDL_LockSpinlock(&rule_lock);
    if (nrule_requests == PAINT_MAX_RULE_REQUESTS) {
        SDL_UnlockSpinlock(&rule_lock);
        port_log("paint: rule request queue full; '%s' dropped\n", m);
        return 0;
    }
    PaintRuleRequest *r = &rule_requests[nrule_requests++];
    r->op = op;
    r->owner = owner;
    strcpy(r->model, m);
    snprintf(r->spec, sizeof r->spec, "%s", spec ? spec : "");
    SDL_UnlockSpinlock(&rule_lock);
    return 1;
}

int port_paint_rule_set(int owner, const char *model, const char *spec)
{
    if (owner < 0 || owner > 2 || !spec) return 0;
    return rule_enqueue(RULE_SET, owner, model, spec);
}

int port_paint_rule_clear(int owner, const char *model)
{
    if (owner < 0 || owner > 2) return 0;
    return rule_enqueue(RULE_CLEAR, owner, model, NULL);
}

void port_paint_rule_clear_all(void)
{
    rule_enqueue(RULE_CLEAR_ALL, 0, "all", NULL);
}

int port_paint_rule_set_persist(int owner, const char *model, const char *spec)
{
    return owner >= 0 && owner <= 2 && spec && rule_enqueue(RULE_SET_SAVE, owner, model, spec);
}

int port_paint_save(void) { return rule_enqueue(RULE_SAVE, 0, "all", NULL); }
int port_paint_load(void) { return rule_enqueue(RULE_LOAD, 0, "all", NULL); }

int rule_apply_set(PaintRule *table, int owner, const char *model,
                          const char *spec, const char *resolved)
{
    char combined[640];
    PortPaintParams u;
    unsigned gear[30] = {0};
    int pack;
    if (owner < 0 || (owner > 2 && (owner < PAINT_OWNER_COPY || owner >= PAINT_OWNER_COPY + PAINT_MAX_COPIES)) ||
        !model || !*model || !spec) return 0;
    memset(&u, 0, sizeof u);
    if (!*resolved || !strcmp(resolved, "off")) {
        pack = -1;
    } else if (!strcmp(resolved, "auto")) {
        pack = PAINT_PACK_AUTO;
    } else {
        unsigned old_generation = generation, old_packs = npacks;
        if (strlen(model) + 1 + strlen(resolved) >= sizeof combined) return 0;
        snprintf(combined, sizeof combined, "%s:%s", model, resolved);
        int ok = parse_spec(combined, 1, &u, &pack, gear);
        generation = old_generation + (npacks != old_packs);
        if (!ok) {
            port_log("paint: rule rejected owner=%d %s:%s\n", owner, model, spec);
            return 0;
        }
    }
    SDL_LockSpinlock(&rule_lock);
    PaintRule *r = rule_find(table, owner, model);
    if (!r)
        for (unsigned i = 0; i < PAINT_MAX_RULES; i++)
            if (!table[i].used) { r = &table[i]; break; }
    if (!r) {
        SDL_UnlockSpinlock(&rule_lock);
        port_log("paint: rule table full; owner=%d model=%s dropped\n", owner, model);
        return 0;
    }
    r->used = 1;
    r->info.owner = owner;
    snprintf(r->info.model, sizeof r->info.model, "%s", model);
    snprintf(r->info.spec, sizeof r->info.spec, "%s", *spec ? spec : "off");
    r->params = u;
    memcpy(r->gear, gear, sizeof gear);
    r->pack = pack;
    SDL_UnlockSpinlock(&rule_lock);
    port_log("paint: rule owner=%d model=%s spec=%s pack=%d\n",
             owner, model, spec, pack);
    return 1;
}

static void rule_apply_clear(int owner, const char *model)
{
    SDL_LockSpinlock(&rule_lock);
    PaintRule *r = rule_find(rules, owner, model);
    if (r) {
        r->used = 0;
    }
    SDL_UnlockSpinlock(&rule_lock);
}

static unsigned rules_list(unsigned index, PortPaintRuleInfo *info)
{
    unsigned count = 0;
    SDL_LockSpinlock(&rule_lock);
    for (int source = 0; source < 2; ++source) {
        const PaintRule *table = source ? env_rules : rules;
        for (unsigned i = 0; i < PAINT_MAX_RULES; ++i) {
            const PortPaintRuleInfo *rule = &table[i].info;
            if (!table[i].used || (!source && rule_find(env_rules, rule->owner, rule->model)))
                continue;
            if (count++ == index && info) *info = *rule;
        }
    }
    SDL_UnlockSpinlock(&rule_lock);
    return count;
}

unsigned port_paint_rules_count(void) { return rules_list(0, NULL); }
int port_paint_rules_get(unsigned index, PortPaintRuleInfo *info)
{
    return info && index < rules_list(index, info);
}


int port_paint_preview_select(const char *model, int variant, const char *preset, float rgb[8][3])
{
    return port_paint_preview_owned(model, variant, preset, rgb, 0);
}

int port_paint_preview_owned(const char *model, int variant, const char *preset, float rgb[8][3], int owner)
{
    memset(&preview, 0, sizeof preview);
    port_paint_generation();
    char m[32];
    copy_model_name(m, sizeof m, model);
    if (!m[0]) return 0;
    if (!preset) {
        PaintRule *rule = effective_rule(owner, m);
        if (rule && rule->pack >= 0) preview = *rule;
        if (!preview.used && !owner) {
            slots_init();
            if (slots[16].pack >= 0 && (unsigned)slots[16].pack < npacks &&
                !strcmp(packs[slots[16].pack].model, m)) {
                preview.used = 1;
                preview.pack = slots[16].pack;
                preview.params = slots[16].params;
                strcpy(preview.info.model, m);
            }
        }
    }
    if (!preview.used) {
        char combined[640];
        const unsigned before = generation, count = npacks;
        int ok = 0;
        if (preset) {
            PaintLine p = {0};
            for (const char *line = rules_document; line && *line; ) {
                line = paint_line(line, &p);
                if (p.section == FILE_PRESETS && p.key && !strcmp(p.key, preset)) {
                    int n = snprintf(combined, sizeof combined, "%s:%s", m, p.value);
                    ok = n > 0 && (size_t)n < sizeof combined &&
                         parse_spec(combined, 1, &preview.params, &preview.pack, preview.gear);
                }
            }
        } else {
            int pack = pack_load(m);
            if (pack >= 0 && packs[pack].count) {
                char letter = variant >= 0 && variant < 26 ? (char)('A' + variant) : 0;
                int found = 0;
                for (unsigned i = 0; i < packs[pack].count; ++i)
                    found |= packs[pack].letter[i] == letter;
                snprintf(combined, sizeof combined, "%s:%c", m, found ? letter : packs[pack].letter[0]);
                ok = parse_spec(combined, 1, &preview.params, &preview.pack, preview.gear);
            }
        }
        generation = before + (npacks != count);
        if (!ok || preview.pack < 0) return 0;
        preview.used = 1;
        strcpy(preview.info.model, m);
    }
    preview.info.owner = owner;
    for (int i = 0; i < 8; ++i)
        memcpy(rgb[i], preview.params.color[i], sizeof rgb[i]);
    return 1;
}

void port_paint_base(const char *model, int variant, PaintStyle *style)
{
    PaintRule saved = preview;
    float colors[8][3];
    int ok = port_paint_preview_select(model, variant, NULL, colors);
    paint_encode_style(ok ? &preview.params : NULL, style);
    preview = saved;
}

void port_paint_preview_colors(const float rgb[8][3])
{
    for (int i = 0; i < 8; ++i)
        for (int c = 0; c < 3; ++c)
            preview.params.color[i][c] = SDL_clamp(rgb[i][c], 0.f, 1.f);
}

int port_paint_preview_get_visor(float rgba[4])
{
    if (!preview.used || !pack_supports_visor(preview.pack)) return 0;
    if (preview.params.visor[3] > 0.f) {
        memcpy(rgba, preview.params.visor, sizeof preview.params.visor);
    } else {
        rgba[0] = 1.f;
        rgba[1] = .45f;
        rgba[2] = .08f;
        rgba[3] = 0.f;
    }
    return 1;
}

void port_paint_preview_set_visor(const float rgba[4])
{
    if (!preview.used || !pack_supports_visor(preview.pack)) return;
    for (int c = 0; c < 3; ++c)
        preview.params.visor[c] = SDL_clamp(rgba[c], 0.f, 1.f);
    preview.params.visor[3] = rgba[3] > .5f;
    if (preview.params.visor[3] > 0.f) {
        pack_apply_visor(preview.pack, &preview.params);
    } else {
        memset(preview.params.visor_uv, 0, sizeof preview.params.visor_uv);
        preview.params.visor_mask_valid = 0.f;
    }
}

void port_paint_preview_scope(int enabled) { preview_scope = enabled; }

/* Mask tuner: enable/disable the lens on the workshop preview and edit its
   test colour. Lens UVs come from the override tables (see lens.c). */
int port_paint_preview_set_lens(int enabled, const float rgb[3])
{
    if (!preview.used) return 0;
    if (!enabled) {
        memset(preview.params.visor, 0, sizeof preview.params.visor);
        memset(preview.params.visor_uv, 0, sizeof preview.params.visor_uv);
        preview.params.visor_mask_valid = 0.f;
        return 1;
    }
    for (int c = 0; c < 3; ++c)
        preview.params.visor[c] = rgb ? SDL_clamp(rgb[c], 0.f, 1.f) : 1.f;
    preview.params.visor[3] = 1.f;
    if (!pack_apply_visor(preview.pack, &preview.params)) {
        preview.params.visor[3] = 0.f;
        return 0;
    }
    return 1;
}

int port_paint_preview_model(char *out, size_t cap)
{
    if (!preview.used) {
        if (out && cap) out[0] = 0;
        return 0;
    }
    if (out && cap) snprintf(out, cap, "%s", preview.info.model);
    return 1;
}

int port_paint_preview_pack(void) { return preview.used ? preview.pack : -1; }

int port_paint_loaded_pack(const char *model)
{
    char m[32];
    copy_model_name(m, sizeof m, model);
    if (!m[0]) return -1;
    for (unsigned p = 0; p < npacks; ++p)
        if (!strcmp(packs[p].model, m)) return (int)p;
    return -1;
}

int port_paint_pack_visor_mask(int pack)
{
    return pack >= 0 && (unsigned)pack < npacks ? packs[pack].has_visor_mask : 0;
}

int port_paint_lens_builtin(const char *model, float uv[2][4])
{
    char m[32];
    copy_model_name(m, sizeof m, model);
    const PaintVisorUV *lens = visor_lens(m);
    if (!lens) return 0;
    if (uv) memcpy(uv, lens->uv, sizeof lens->uv);
    return 1;
}

void port_paint_preview_gear(unsigned colors[30], int write)
{
    if (write) memcpy(preview.gear, colors, sizeof preview.gear);
    else memcpy(colors, preview.gear, sizeof preview.gear);
}

unsigned long long port_paint_gear_hash(unsigned long long hash, const char *model, int owner)
{
    char key[32];
    copy_model_name(key, sizeof key, model);
    const PaintRule *r = effective_rule(owner, key);
    if (r) for (int i = 0; i < 30; ++i)
        if (r->gear[i]) hash = (hash ^ ((unsigned)i << 25) ^ r->gear[i]) * 1099511628211ULL;
    return hash;
}

int port_paint_preview_save(const char *name)
{
    if (!preview.used || !name || strlen(name) >= 32 ||
        name[strspn(name, "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-")])
        return 0;
    char spec[512];
    size_t len = 0;
    for (int i = 0; i < 8; ++i) {
        const float *rgb = preview.params.color[i];
        len += snprintf(spec + len, sizeof spec - len, "%s#%02x%02x%02x", i ? "," : "",
            (unsigned)(rgb[0] * 255 + .5f), (unsigned)(rgb[1] * 255 + .5f),
            (unsigned)(rgb[2] * 255 + .5f));
    }
    for (int group = 0; group < 2; ++group)
        for (int i = 0; i < 8; ++i)
            len += snprintf(spec + len, sizeof spec - len, "%s%.4g",
                i ? "," : group ? ";rough=" : ";metal=",
                group ? preview.params.rough[i / 4][i % 4] : preview.params.color[i][3]);
    len += snprintf(spec + len, sizeof spec - len, ";wear=%.4g;logo=%.4g",
                    preview.params.control[0], preview.params.control[1]);
    if (preview.params.palette_mode > 0)
        len += snprintf(spec + len, sizeof spec - len, ";uv8=%s,%d,%d", preview.info.model,
            (int)preview.params.palette_row/9+1, (int)preview.params.palette_mode);
    if (preview.params.palette_mode == 0.f && preview.params.visor[3] > 0.f) {
        const float *rgb = preview.params.visor;
        snprintf(spec + len, sizeof spec - len, ";visor=#%02x%02x%02x",
                 (unsigned)(rgb[0] * 255 + .5f), (unsigned)(rgb[1] * 255 + .5f),
                 (unsigned)(rgb[2] * 255 + .5f));
    } else if (preview.params.palette_mode == 0.f && preview.params.visor[3] < 0.f) {
        snprintf(spec + len, sizeof spec - len, ";visor=off");
    }
    len = strlen(spec);
    int first = 1;
    for (unsigned i = 0; i < 30; ++i) {
        if (!preview.gear[i]) continue;
        int n = snprintf(spec + len, sizeof spec - len, "%s%02x%06x",
                         first ? ";gear=" : "", i, preview.gear[i] & 0xffffff);
        if (n < 0 || (size_t)n >= sizeof spec - len) return 0;
        first = 0;
        len += n;
    }
    /* Applied colours belong to this model. The named preset is a reusable copy. */
    PaintRule *rule = rule_find(rules, preview.info.owner, preview.info.model);
    PaintRule previous = rule ? *rule : (PaintRule){0};
    if (!rule_apply_set(rules, preview.info.owner, preview.info.model, spec, spec)) return 0;
    if (rules_file_save(*name ? name : NULL, spec)) {
        // An inline palette is already applied above. Only a named preset
        // can change other rules or the preset list.
        if (*name) rules_file_load();
        return 1;
    }
    SDL_LockSpinlock(&rule_lock);
    rule = rule_find(rules, preview.info.owner, preview.info.model);
    if (rule) *rule = previous;
    SDL_UnlockSpinlock(&rule_lock);
    return 0;
}

void port_paint_cycle_label(const char *model, int owner, char label[48], unsigned char rgb[8][3])
{
    if (!gpu_paint || !model) return;
    char key[32];
    copy_model_name(key, sizeof key, model);
    const PaintRule *r = effective_rule(owner, key);
    if (!r || (unsigned)r->pack >= npacks || !r->params.palette_mode) return;
    unsigned row = (unsigned)r->params.palette_row / 9;
    unsigned count = packs[r->pack].palette_count;
    if (row >= count) return;
    snprintf(label, 48, "%02u/%02u   %s", row + 1, count, packs[r->pack].palette_names[row]);
    for (int i = 0; i < 8; ++i)
        for (int c = 0; c < 3; ++c)
            rgb[i][c] = (unsigned char)(SDL_clamp(r->params.color[i][c], 0.f, 1.f) * 255.f + .5f);
}

/* SETTING uses the same ordered catalog and owner as the Workshop. Keep
   V8 indices in paint.ini so native save slots always reference a real atlas. */
int port_paint_cycle_owned(const char *model, int variant, int owner)
{
    if (!gpu_paint || !model || !*model || owner < 0) return 0;
    port_paint_generation();
    char key[32];
    copy_model_name(key, sizeof key, model);
    int p = pack_load(key);
    if (p < 0 || !packs[p].palette_count) return 0;
    PaintRule previous = preview;
    float rgb[8][3];
    int ok = port_paint_preview_owned(key, variant, NULL, rgb, owner);
    int current = ok && preview.pack == p && preview.params.palette_mode > 0
        ? (int)preview.params.palette_row / 9 : -1;
    int next = (current + 1) % packs[p].palette_count;
    if (ok && preview.pack == p) {
        ok = port_paint_preview_palette(next, 1, rgb) && port_paint_preview_save("");
    } else ok = 0;
    preview = previous;
    port_log("Workshop cycle %s owner=%d %d/%u %s %s\n", key, owner, next + 1,
             packs[p].palette_count, packs[p].palette_names[next], ok ? "applied" : "failed");
    return ok ? 1 : -1;
}

static void rules_drain(void)
{
    if (!gpu_paint) {
        /* CPU fallback is model-wide; do not let rule specs recompose it. */
        SDL_LockSpinlock(&rule_lock);
        nrule_requests = 0;
        SDL_UnlockSpinlock(&rule_lock);
        return;
    }
    for (;;) {
        PaintRuleRequest req;
        SDL_LockSpinlock(&rule_lock);
        if (!nrule_requests) {
            SDL_UnlockSpinlock(&rule_lock);
            break;
        }
        req = rule_requests[0];
        memmove(rule_requests, rule_requests + 1,
                (nrule_requests - 1) * sizeof rule_requests[0]);
        nrule_requests--;
        SDL_UnlockSpinlock(&rule_lock);
        if (req.op == RULE_SET || req.op == RULE_SET_SAVE) {
            if (resolve_rule(rules, req.owner, req.model, req.spec, rules_document) &&
                req.op == RULE_SET_SAVE)
                rules_file_save(NULL, NULL);
        } else if (req.op == RULE_CLEAR) {
            rule_apply_clear(req.owner, req.model);
        } else if (req.op == RULE_CLEAR_ALL) {
            SDL_LockSpinlock(&rule_lock);
            memset(rules, 0, sizeof rules);
            SDL_UnlockSpinlock(&rule_lock);
        } else if (req.op == RULE_SAVE) {
            rules_file_save(NULL, NULL);
        } else {
            rules_file_load();
        }
    }
}

static void rules_env_load(void)
{
    if (rules_env_done || !gpu_paint) return;
    rules_env_done = 1;
    const char *env = getenv("ZOIDS_PAINT_RULES");
    if (!env || !*env) return;
    char text[4096];
    if (strlen(env) >= sizeof text) {
        port_log("paint: ZOIDS_PAINT_RULES too long; ignored\n");
        return;
    }
    strcpy(text, env);
    char *entry = text;
    while (entry && *entry) {
        char *next = strstr(entry, ";;");
        if (next) { *next = 0; next += 2; } /* skip both ';' of the separator */
        while (*entry == ' ' || *entry == '\t') entry++;
        char *end;
        long owner = strtol(entry, &end, 10);
        if (end != entry && owner >= 0 && owner <= 2) {
            char *p = end;
            while (*p == ' ' || *p == '\t') p++;
            char *token = p;
            while (*p && *p != ' ' && *p != '\t') p++;
            if (*p) *p++ = 0;
            char model[32];
            char *spec = NULL;
            char *colon = strchr(token, ':');
            if (colon) {
                *colon = 0;
                spec = colon + 1;
            }
            copy_model_name(model, sizeof model, token);
            if (!spec) {
                while (*p == ' ' || *p == '\t') p++;
                spec = p;
            }
            size_t len = strlen(spec);
            while (len && (spec[len-1] == '\r' || spec[len-1] == '\n' ||
                           spec[len-1] == ' ' || spec[len-1] == '\t'))
                spec[--len] = 0;
            if (model[0] && spec[0]) {
                if (!resolve_rule(env_rules, (int)owner, model, spec, rules_document))
                    port_log("paint: ZOIDS_PAINT_RULES entry rejected: %d %s %s\n",
                             (int)owner, model, spec);
            } else {
                port_log("paint: ZOIDS_PAINT_RULES malformed entry\n");
            }
        } else {
            port_log("paint: ZOIDS_PAINT_RULES malformed owner\n");
        }
        entry = next;
    }
}

void port_paint_update(void)
{
    char spec[sizeof requested_spec];
    int pending, logo;
    SDL_LockSpinlock(&request_lock);
    pending = requested;
    logo = requested_logo;
    memcpy(spec, requested_spec, sizeof spec);
    requested = 0;
    SDL_UnlockSpinlock(&request_lock);
    if (pending)
        port_paint_set(spec, logo);
    port_paint_generation();
    rules_drain();
}

static uint64_t fingerprint(const uint8_t *p, size_t size)
{
    uint64_t h = UINT64_C(14695981039346656037);
    for (size_t i = 0; i < size; i++)
        h = (h ^ p[i]) * UINT64_C(1099511628211);
    return h;
}

static SDL_Surface *image(const char *dir, const char *name)
{
    char path[2048];
    snprintf(path, sizeof path, "%s/%s.png", dir, name);
#ifdef __ANDROID__
    // Missing optional masks are normal. Avoid the SDL APK asset fallback.
    if (access(path, F_OK)) return NULL;
#endif
    SDL_Surface *s = SDL_LoadPNG(path);
    SDL_Surface *rgba = s ? SDL_ConvertSurface(s, SDL_PIXELFORMAT_RGBA32) : NULL;
    SDL_DestroySurface(s);
    if (rgba && (rgba->w != 512 || rgba->h != 512)) {
        SDL_DestroySurface(rgba);
        rgba = NULL;
    }
    return rgba;
}

static const uint8_t *pixel(SDL_Surface *s, unsigned x, unsigned y)
{
    return (const uint8_t *)s->pixels + y*s->pitch + x*4;
}

/* Only use the V8 tables with their matching unmodified workshop layers.
   Other installations and custom packs retain the original paint path. */
static void load_palettes(unsigned p)
{
    char dir[2048], path[2100], line[96];
    const char *override = getenv("ZOIDS_PAINT_DIR");
    if (override && *override) return;
    snprintf(dir,sizeof dir,"%s_internal/uv_channels/v8/%s",port_resource_base(),packs[p].model);
    snprintf(path,sizeof path,"%s/palettes.txt",dir);
    FILE *f = fopen(path,"rb");
    if (!f) return;
    unsigned check[4], count = 0;
    if (!fgets(line,sizeof line,f) ||
        sscanf(line,"UV8 %x %x %x %x",check,check+1,check+2,check+3)!=4) goto skip;
    for (int i=0;i<4;i++)
        if (SDL_crc32(0,packs[p].layer[i],512*512*4)!=check[i]) goto skip;
    while (fgets(line,sizeof line,f)) {
        line[strcspn(line,"\r\n")] = 0;
        if (!*line || strlen(line)>=32 || count>=26) goto skip;
        strcpy(packs[p].palette_names[count++],line);
    }
    if (!count) goto skip;
    SDL_Surface *s[2] = {image(dir,"map"),image(dir,"table")};
    if (s[0] && s[1]) {
        for (int i=0;i<2;i++) {
            uint8_t *dst = packs[p].palette_layers[i] = malloc(512*512*4);
            if (!dst) port_fatal("paint: palette allocation failed");
            for (int y=0;y<512;y++) memcpy(dst+y*512*4,pixel(s[i],0,y),512*4);
        }
        packs[p].palette_count = count;
        port_log("paint: %s loaded %u palettes\n",packs[p].model,count);
    }
    SDL_DestroySurface(s[0]);
    SDL_DestroySurface(s[1]);
skip:
    fclose(f);
}

/* Pack optional 512x512 8-bit visor.png into paint_base's unused alpha channel (.a). */
static void pack_load_visor_mask(unsigned p, const char *dir)
{
    load_palettes(p);
    packs[p].has_visor_mask = 0;
    if (!packs[p].layer[0]) return;
    SDL_Surface *sv = image(dir, "visor");
    if (!sv) return;
    for (unsigned y = 0; y < 512; y++)
        for (unsigned x = 0; x < 512; x++)
            packs[p].layer[0][(y * 512 + x) * 4 + 3] = pixel(sv, x, y)[0];
    SDL_DestroySurface(sv);
    packs[p].has_visor_mask = 1;
    port_log("paint: visor mask loaded for %s\n", packs[p].model);
}

static void paint_root(char *out, size_t size)
{
    const char *root = getenv("ZOIDS_PAINT_DIR");
    snprintf(out, size, "%s%s", root && *root ? root : port_resource_base(),
             root && *root ? "/" : "paint/");
}

uint8_t *port_paint_variant_decal(int pack, int variant)
{
    if (pack < 0 || (unsigned)pack >= npacks || variant < 0 ||
        (unsigned)variant >= packs[pack].count)
        return NULL;
    const int letter = toupper((unsigned char)packs[pack].letter[variant]);
    if (letter < 'A' || letter > 'Z')
        return NULL;
    char root[2048], dir[2048], name[] = "logo_A";
    paint_root(root, sizeof root);
    snprintf(dir, sizeof dir, "%s%s", root, packs[pack].model);
    name[5] = (char)letter;
    SDL_Surface *decal = image(dir, name);
    if (!decal)
        return NULL;
    uint8_t *rgba = malloc(512 * 512 * 4);
    if (rgba)
        for (unsigned y = 0; y < 512; y++)
            memcpy(rgba + y * 512 * 4, pixel(decal, 0, y), 512 * 4);
    SDL_DestroySurface(decal);
    return rgba;
}

static int pack_meta(int p, const char *dir)
{
    char path[2048], line[4096];
    snprintf(path, sizeof path, "%s/runtime.txt", dir);
    FILE *f = fopen(path, "rb");
    if (!f) return 0;
    if (!fgets(line, sizeof line, f)) { fclose(f); return 0; }
    line[strcspn(line, "\r\n")] = 0;
    if (strcmp(line, "ZOIDS_PAINT_V1 512 512 128")) { fclose(f); return 0; }
    while (fgets(line, sizeof line, f)) {
        unsigned long long hash;
        char letter, name[64];
        if (sscanf(line, "hash %llx %c", &hash, &letter) == 2) {
            unsigned i;
            for (i = 0; i < packs[p].count; i++)
                if (packs[p].hashes[i] == (uint64_t)hash) break;
            if (i == packs[p].count && packs[p].count < 26) {
                packs[p].hashes[i] = (uint64_t)hash;
                packs[p].count++;
            }
            if (i < 26) packs[p].letter[i] = letter;
        } else if (!strncmp(line, "preset ", 7)) {
            int consumed = 0;
            if (sscanf(line + 7, "%63s%n", name, &consumed) != 1 ||
                strlen(name) != 1) continue;
            char *q = line + 7 + consumed, *end;
            float parsed[8][3];
            int valid = 1;
            for (unsigned c = 0; c < 8; c++)
                for (unsigned k = 0; k < 3; k++) {
                    parsed[c][k] = strtof(q, &end);
                    if (end == q || !isfinite(parsed[c][k]) ||
                        parsed[c][k] < 0 || parsed[c][k] > 4096) valid = 0;
                    q = end;
                }
            if (!valid) continue;
            for (unsigned i = 0; i < packs[p].count; i++)
                if (tolower((unsigned char)packs[p].letter[i]) ==
                    tolower((unsigned char)name[0])) {
                    memcpy(packs[p].preset[i], parsed, sizeof parsed);
                    packs[p].has_preset[i] = 1;
                }
        }
    }
    fclose(f);
    return packs[p].count != 0;
}

static int pack_load(const char *model)
{
    for (unsigned p = 0; p < npacks; p++)
        if (!strcmp(packs[p].model, model)) return (int)p;
    if (npacks == PAINT_MAX_PACKS) {
        port_log("paint: pack limit reached, %s stays vanilla\n", model);
        return -1;
    }
    char root[2048], dir[2048];
    paint_root(root, sizeof root);
    snprintf(dir, sizeof dir, "%s%s", root, model);
    unsigned p = npacks;
    memset(&packs[p], 0, sizeof packs[p]);
    strcpy(packs[p].model, model);
    if (!pack_meta((int)p, dir)) return -1;
    const char *names[] = {"base", "mask0", "mask1", "fixed", "logo"};
    for (int l = 0; l < PAINT_LAYERS; l++) {
        SDL_Surface *s = image(dir, names[l]);
        if (!s) {
            for (int j = 0; j < l; j++) free(packs[p].layer[j]), packs[p].layer[j] = NULL;
            memset(&packs[p], 0, sizeof packs[p]);
            return -1;
        }
        packs[p].layer[l] = malloc(512*512*4);
        if (!packs[p].layer[l]) port_fatal("paint: out of memory");
        for (unsigned y = 0; y < 512; y++)
            memcpy(packs[p].layer[l] + y*512*4, pixel(s, 0, y), 512*4);
        SDL_DestroySurface(s);
    }
    pack_load_visor_mask(p, dir);
    npacks++;
    port_log("paint: auto pack %s loaded (%u variants)\n", model, packs[p].count);
    return (int)p;
}

static void index_build(void)
{
    pindex_built = 1;
    char root[2048], dir[2048], path[2048], line[4096];
    paint_root(root, sizeof root);
    int count = 0;
    char **entries = SDL_GlobDirectory(root, "*", 0, &count);
    for (int n = 0; entries && n < count && npindex < 4096; n++) {
        const char *folder = strrchr(entries[n], '/');
        const char *backslash = strrchr(entries[n], '\\');
        if (backslash && (!folder || backslash > folder)) folder = backslash;
        folder = folder ? folder + 1 : entries[n];
        if (strlen(folder) > 7) continue;
        snprintf(dir, sizeof dir, "%s%s", root, folder);
        snprintf(path, sizeof path, "%s/runtime.txt", dir);
        FILE *f = fopen(path, "rb");
        if (!f) continue;
        if (!fgets(line, sizeof line, f)) { fclose(f); continue; }
        line[strcspn(line, "\r\n")] = 0;
        if (strcmp(line, "ZOIDS_PAINT_V1 512 512 128")) { fclose(f); continue; }
        while (fgets(line, sizeof line, f) && npindex < 4096) {
            unsigned long long hash;
            char letter;
            if (sscanf(line, "hash %llx %c", &hash, &letter) == 2) {
                pindex[npindex].hash = (uint64_t)hash;
                strcpy(pindex[npindex].model, folder);
                pindex[npindex++].letter = letter;
            }
        }
        fclose(f);
    }
    SDL_free(entries);
    port_log("paint: index %u atlases\n", npindex);
}

static int parse_hex(const char *s)
{
    unsigned n = 0;
    while (*s && n < 8) {
        if (*s++ != '#')
            return 0;
        if (strlen(s) < 6) return 0;
        unsigned rgb = 0;
        for (int i = 0; i < 6; i++) {
            int c = (unsigned char)*s++;
            if (!isxdigit(c))
                return 0;
            rgb = (rgb << 4) | (unsigned)(isdigit(c) ? c-'0' : tolower(c)-'a'+10);
        }
        colors[n][0] = (float)(rgb >> 16);
        colors[n][1] = (float)((rgb >> 8) & 255);
        colors[n][2] = (float)(rgb & 255);
        n++;
        if (!*s)
            break;
        if (*s++ != ',' || !*s)
            return 0;
    }
    /* Unspecified channels retain the pack's reference palette. */
    return n && !*s;
}

static int load_paint(const char *spec, int logo_on)
{
    initialized = 1;
    generation++;
    free(composed);
    composed = NULL;
    nhashes = 0;
    if (!spec || !*spec)
        return 1;
    char model[32], preset[256], dir[2048], path[2048], line[4096];
    const char *colon = strchr(spec, ':');
    if (!colon || colon == spec || (size_t)(colon-spec) >= sizeof model ||
        strlen(colon+1) >= sizeof preset)
        goto bad;
    memcpy(model, spec, (size_t)(colon-spec));
    model[colon-spec] = 0;
    for (char *p = model; *p; p++) {
        if (!isalnum((unsigned char)*p))
            goto bad;
        *p = (char)tolower((unsigned char)*p);
    }
    strcpy(preset, colon+1);
    const char *root = getenv("ZOIDS_PAINT_DIR");
    snprintf(dir, sizeof dir, "%s%s%s", root && *root ? root : port_resource_base(),
             root && *root ? "/" : "paint/", model);
    snprintf(path, sizeof path, "%s/runtime.txt", dir);
    FILE *f = fopen(path, "rb");
    if (!f)
        goto bad;
    if (!fgets(line, sizeof line, f)) {
        fclose(f);
        goto bad;
    }
    line[strcspn(line, "\r\n")] = 0;
    if (strcmp(line, "ZOIDS_PAINT_V1 512 512 128")) {
        fclose(f);
        goto bad;
    }
    int found = 0, any = 0;
    char reference[64] = "B";
    float fallback[8][3] = {{0}};
    while (fgets(line, sizeof line, f)) {
        unsigned long long hash;
        if (sscanf(line, "reference %63s", reference) == 1) {
            continue;
        } else if (sscanf(line, "hash %llx", &hash) == 1) {
            if (nhashes < 26)
                hashes[nhashes++] = (uint64_t)hash;
        } else if (!strncmp(line, "preset ", 7)) {
            char name[64];
            int consumed = 0;
            if (sscanf(line+7, "%63s%n", name, &consumed) != 1)
                continue;
            char *p = line+7+consumed, *end;
            float parsed[8][3];
            int valid = 1;
            for (unsigned c = 0; c < 8; c++)
                for (unsigned q = 0; q < 3; q++) {
                    parsed[c][q] = strtof(p, &end);
                    if (end == p || !isfinite(parsed[c][q]) || parsed[c][q] < 0 || parsed[c][q] > 4096)
                        valid = 0;
                    p = end;
                }
            if (!valid)
                continue;
            if (!any || !SDL_strcasecmp(name, reference))
                memcpy(fallback, parsed, sizeof fallback);
            any = 1;
            if (!SDL_strcasecmp(name, preset)) {
                memcpy(colors, parsed, sizeof colors);
                found = 1;
            }
        }
    }
    fclose(f);
    if (preset[0] == '#' && any) {
        memcpy(colors, fallback, sizeof colors);
        found = parse_hex(preset);
    }
    if (!found || !nhashes)
        goto bad;
    const char *names[] = {"base", "mask0", "mask1", "fixed", "logo"};
    SDL_Surface *s[PAINT_LAYERS] = {0};
    int ok = 1;
    int cached = 0;
    if (gpu_paint)
        for (unsigned p = 0; p < npacks; p++)
            if (!strcmp(packs[p].model, model)) cached = 1;
    if (!cached) {
        if (gpu_paint && npacks == PAINT_MAX_PACKS) goto bad;
        for (int i = 0; i < PAINT_LAYERS; i++) {
            s[i] = image(dir, names[i]);
            if (!s[i])
                ok = 0;
        }
    }
    const int decal_letter = toupper((unsigned char)preset[0]);
    if (ok && !gpu_paint && logo_on && decal_letter >= 'A' && decal_letter <= 'Z' && !preset[1]) {
        char name[] = "logo_A";
        name[5] = (char)decal_letter;
        SDL_Surface *decal = image(dir, name);
        if (decal) {
            SDL_DestroySurface(s[4]);
            s[4] = decal;
        }
    }
    /* Complete 512 -> 1 mip pyramid, tightly packed RGBA8. */
    if (ok && !gpu_paint)
        composed = malloc((512*512*4*4/3)+16);
    if (!composed && !gpu_paint)
        ok = 0;
    if (ok && !gpu_paint) {
        for (unsigned y = 0; y < 512; y++)
            for (unsigned x = 0; x < 512; x++) {
                const uint8_t *b = pixel(s[0], x, y), *m0 = pixel(s[1], x, y),
                              *m1 = pixel(s[2], x, y), *fixed = pixel(s[3], x, y),
                              *logo = pixel(s[4], x, y);
                uint8_t *dst = composed+(y*512+x)*4;
                for (unsigned q = 0; q < 3; q++) {
                    float value = 0;
                    for (unsigned c = 0; c < 8; c++)
                        value += (c < 4 ? m0[c] : m1[c-4])*colors[c][q]/255.f;
                    value *= b[0]/128.f;
                    value = value*(1-fixed[3]/255.f) + fixed[q]*fixed[3]/255.f;
                    if (logo_on)
                        value = value*(1-logo[3]/255.f) + logo[q]*logo[3]/255.f;
                    dst[q] = (uint8_t)fminf(255, fmaxf(0, floorf(value+.5f)));
                }
                dst[3] = 255; /* Original CMPR alpha is retained at upload. */
            }
        uint8_t *prev = composed, *next = composed+512*512*4;
        for (unsigned w = 256; w; w /= 2) {
            for (unsigned y = 0; y < w; y++)
                for (unsigned x = 0; x < w; x++)
                    for (unsigned q = 0; q < 4; q++)
                        next[(y*w+x)*4+q] = (uint8_t)((prev[((2*y)*(2*w)+2*x)*4+q] +
                            prev[((2*y)*(2*w)+2*x+1)*4+q] +
                            prev[((2*y+1)*(2*w)+2*x)*4+q] +
                            prev[((2*y+1)*(2*w)+2*x+1)*4+q]+2)/4);
            prev = next;
            next += w*w*4;
        }
    }
    if (ok && gpu_paint) {
        unsigned p;
        for (p = 0; p < npacks; p++)
            if (!strcmp(packs[p].model, model)) break;
        if (p == npacks && npacks < PAINT_MAX_PACKS) {
            strcpy(packs[p].model, model);
            memcpy(packs[p].hashes, hashes, sizeof hashes);
            packs[p].count = nhashes;
            for (int l = 0; l < PAINT_LAYERS; l++) {
                packs[p].layer[l] = malloc(512*512*4);
                if (!packs[p].layer[l]) port_fatal("paint: out of memory");
                for (unsigned y = 0; y < 512; y++)
                    memcpy(packs[p].layer[l]+y*512*4, pixel(s[l], 0, y), 512*4);
            }
            pack_meta((int)p, dir);
            pack_load_visor_mask(p, dir);
            npacks++;
        }
    }
    for (int i = 0; i < PAINT_LAYERS; i++)
        SDL_DestroySurface(s[i]);
    if (!ok)
        goto bad;
    port_log("paint: ready %s:%s logo=%d (%u source variants)\n", model, preset, logo_on, nhashes);
    return 1;
bad:
    free(composed);
    composed = NULL;
    nhashes = 0;
    port_log("paint: invalid/missing pack or preset for '%s'; vanilla\n", spec);
    return 0;
}

/* Parse a full "<model>:<preset>[;options]" specification into a standalone
   parameter block. Called only on the render thread (slot edits and rules). */
static int parse_spec(const char *spec, int logo, PortPaintParams *u, int *pack_out, unsigned *gear)
{
    char text[640];
    if (!spec || strlen(spec) >= sizeof text) return 0;
    strcpy(text, spec);
    char *options = strchr(text, ';');
    if (options) *options++ = 0;
    memset(u, 0, sizeof *u);
    if (!strcmp(text, "off") || !*text) { *pack_out = -1; return 1; }
    if (!strcmp(text, "auto")) { *pack_out = PAINT_PACK_AUTO; return 1; }
    if (!load_paint(text, logo)) { *pack_out = -1; return 0; }
    for (int i = 0; i < 8; i++) {
        for (int q = 0; q < 3; q++) u->color[i][q] = colors[i][q]/255.f;
        u->rough[i/4][i%4] = .75f;
    }
    u->control[1] = logo != 0;
    *pack_out = -1;
    for (unsigned p = 0; p < npacks; p++)
        if (!SDL_strncasecmp(text, packs[p].model, strlen(packs[p].model)) &&
            text[strlen(packs[p].model)] == ':') *pack_out = (int)p;
    const char *preset = strchr(text, ':');
    if (*pack_out >= 0 && preset && preset[1] && !preset[2]) {
        int p = *pack_out;
        for (unsigned i=0;i<packs[p].palette_count;i++) {
            const char *name = packs[p].palette_names[i];
            if (!strncmp(name,"VS III - ",9) &&
                toupper((unsigned char)name[strlen(name)-1]) == toupper((unsigned char)preset[1])) {
                select_palette(p,(int)i,1,u,1);
                break;
            }
        }
    }
    while (options && *options) {
        char *next = strchr(options, ';');
        if (next) *next++ = 0;
        char *value = strchr(options, '=');
        if (!value) return 0;
        *value++ = 0;
        if (!strcmp(options, "gear")) {
            size_t n = strlen(value);
            if (!n || n > 30 * 8 || n % 8 || strspn(value, "0123456789abcdefABCDEF") != n) return 0;
            for (size_t i = 0; i < n; i += 8) {
                unsigned mount, rgb;
                if (sscanf(value + i, "%2x%6x", &mount, &rgb) != 2 || mount >= 30) return 0;
                if (gear) gear[mount] = 0x1000000u | rgb;
            }
            options = next;
            continue;
        }
        if (!strcmp(options, "uv8")) {
            char model[32], extra;
            int row, mode;
            if (*pack_out < 0 || sscanf(value,"%31[a-zA-Z0-9],%d,%d%c",model,&row,&mode,&extra)!=3 ||
                row < 1 || row > 26 || mode < 1 || mode > 3) return 0;
            if (!strcmp(model,packs[*pack_out].model) && packs[*pack_out].palette_count &&
                !select_palette(*pack_out,row-1,mode,u,preset && preset[1]!='#')) return 0;
            options = next;
            continue;
        }
        if (!strcmp(options, "visor")) {
            if (!strcmp(value, "off")) {
                memset(u->visor, 0, sizeof u->visor);
                u->visor[3] = -1.f;
                memset(u->visor_uv, 0, sizeof u->visor_uv);
                u->visor_mask_valid = 0.f;
            } else {
                if (*value != '#' || strlen(value) != 7 ||
                    strspn(value + 1, "0123456789abcdefABCDEF") != 6)
                    return 0;
                if (pack_apply_visor(*pack_out, u)) {
                    unsigned hex = (unsigned)strtoul(value + 1, NULL, 16);
                    u->visor[0] = ((hex >> 16) & 255) / 255.f;
                    u->visor[1] = ((hex >> 8) & 255) / 255.f;
                    u->visor[2] = (hex & 255) / 255.f;
                    u->visor[3] = 1.f;
                }
            }
            options = next;
            continue;
        }
        float v[8]; unsigned n = 0;
        do {
            char *end;
            float f = strtof(value, &end);
            if (end == value || !isfinite(f) || f < 0 || f > 1) return 0;
            v[n++] = f;
            if (!*end) break;
            if (*end != ',' || n == 8) return 0;
            value = end+1;
        } while (1);
        if (!strcmp(options, "wear")) u->control[0] = v[0];
        else if (!strcmp(options, "logo")) u->control[1] = v[0];
        else if (!strcmp(options, "metal") || !strcmp(options, "rough"))
            for (unsigned i = 0; i < 8; i++) {
                float f = v[n == 1 ? 0 : (i < n ? i : n-1)];
                if (*options == 'm') u->color[i][3] = f;
                else u->rough[i/4][i%4] = f;
            }
        else return 0;
        options = next;
    }
    return 1;
}

static int set_slot(int slot, const char *spec, int logo)
{
    char text[640];
    if (strlen(spec) >= sizeof text) return 0;
    strcpy(text, spec);
    char *options = strchr(text, ';');
    if (options) *options++ = 0;
    if (!strcmp(text, "off") || !*text) {
        memset(&slots[slot].params, 0, sizeof slots[slot].params);
        slots[slot].pack = -1;
        return 1;
    }
    if (!strcmp(text, "auto")) {
        memset(&slots[slot].params, 0, sizeof slots[slot].params);
        slots[slot].pack = PAINT_PACK_AUTO;
        return 1;
    }
    int ok = parse_spec(spec, logo, &slots[slot].params, &slots[slot].pack, NULL);
    if (!ok) slots[slot].pack = -1;
    return ok;
}

int port_paint_set(const char *spec, int logo)
{
    if (!gpu_paint) {
        /* CPU fallback retains the original RGB compositor. Material controls
           are GPU-only, but a global spec with controls still selects its paint. */
        char text[512];
        if (spec && strlen(spec) < sizeof text) {
            strcpy(text, spec);
            text[strcspn(text, ";")] = 0;
            return load_paint(text, logo);
        }
        return load_paint(spec, logo);
    }
    initialized = 1;
    slots_init();
    unsigned old_generation = generation, old_packs = npacks;
    int ok = 1;
    if (spec && !strncmp(spec, "p", 1) && isdigit((unsigned char)spec[1])) {
        char text[2048];
        if (strlen(spec) >= sizeof text) return 0;
        strcpy(text, spec);
        char *p = text;
        while (p && *p) {
            char *next = strstr(p, ",p");
            if (next) *next++ = 0;
            int id; int used = 0;
            if (sscanf(p, "p%d=%n", &id, &used) != 1 || !used || id < 1 || id > 16)
                { ok = 0; break; }
            if (!set_slot(id-1, p+used, logo)) { slots[id-1].pack = -1; ok = 0; }
            p = next;
        }
    } else {
        for (int i = 0; i < 17; i++) slots[i].pack = i == 16 ? -1 : -2;
        const char *g = (spec && *spec) ? spec : "auto";
        ok = set_slot(16, g, logo);
        if (!ok) slots[16].pack = -1;
    }
    /* Palettes never invalidate GPU textures. A newly loaded model must rematch
       existing source entries once, without touching already uploaded pack layers. */
    generation = old_generation + (npacks != old_packs);
    return ok;
}

unsigned port_paint_generation(void)
{
    if (!initialized) {
        const char *logo = getenv("ZOIDS_PAINT_LOGO");
        port_paint_set(getenv("ZOIDS_PAINT"), !logo || strcmp(logo, "0"));
    }
    if (gpu_paint && !rules_file_done) rules_file_load();
    rules_env_load();
    return generation;
}

const uint8_t *port_paint_texture(const void *cmpr, unsigned fmt, unsigned w, unsigned h)
{
    port_paint_generation();
    if (!composed || !cmpr || fmt != 14 || w != h || (w != 512 && w != 128))
        return NULL;
    uint64_t hash = fingerprint(cmpr, w*h/2);
    for (unsigned i = 0; i < nhashes; i++)
        if (hashes[i] == hash) {
            port_log("paint: replacing CMPR atlas %016llx\n", (unsigned long long)hash);
            /* Blitz Hornet uses the 128-square level of the composed pyramid. */
            return w == 128 ? composed + (512*512 + 256*256)*4 : composed;
        }
    return NULL;
}

void port_paint_shutdown(void)
{
    SDL_LockSpinlock(&request_lock);
    requested = 0;
    SDL_UnlockSpinlock(&request_lock);
    SDL_LockSpinlock(&rule_lock);
    nrule_requests = 0;
    memset(rules, 0, sizeof rules);
    memset(env_rules, 0, sizeof env_rules);
    SDL_UnlockSpinlock(&rule_lock);
    free(rules_document);
    rules_document = NULL;
    rules_file_done = rules_file_writable = 0;
    memset(remotes, 0, sizeof remotes);
    memset(traced, 0, sizeof traced);
    memset(&preview, 0, sizeof preview);
    preview_scope = 0;
    rules_env_done = 0;
    port_paint_clear_instance();
    free(composed);
    composed = NULL;
    nhashes = 0;
    initialized = 0;
    for (unsigned p = 0; p < npacks; p++)
        for (int l = 0; l < PAINT_LAYERS; l++) free(packs[p].layer[l]);
    for (unsigned p = 0; p < npacks; p++)
        for (int i = 0; i < 2; i++) free(packs[p].palette_layers[i]);
    memset(packs, 0, sizeof packs);
    npacks = 0;
    npindex = 0;
    pindex_built = 0;
    slots_ready = 0;
    generation++;
}
