#include "gfx_motion_internal.h"
#include "gfx_record_internal.h"

#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <float.h>
#include "config_file.h"
#include "vk/vk_fsr.h"

static struct RawKeySlot { unsigned long long key; unsigned xform; } *last_raw_keys;
static unsigned nlast_raw_keys, cap_last_raw_keys;
PortGfxXform *last_raw_xforms;
static unsigned cap_last_raw_xforms;
unsigned nlast_raw_xforms;
/* ---- matching a frame's vertices with the previous frame's ------------------------------- */
typedef struct LastBatch {
    unsigned long long geometry;
    unsigned long long state_sig;
    unsigned long long sig;
    unsigned first, count;
} LastBatch;
float (*prevpos)[4];
static float (*last_pos)[4];
float (*legacypos)[4];
static unsigned cap_legacypos;
static unsigned cap_prevpos, cap_last_pos;
static LastBatch *last_b;
static unsigned cap_last_b, last_nb;
static struct SigSlot {
    unsigned long long sig;
    int cur;
    unsigned previous, current; /* ambiguous instances must not be paired by draw order */
} *sig_table;
static unsigned cap_sig_table;
unsigned long long stat_matched, stat_match_total; /* vertices with a previous position */

static unsigned long long raw_key_hash(unsigned long long source, unsigned occurrence)
{
    unsigned long long h = source ^ ((unsigned long long)occurrence + 0x9e3779b97f4a7c15ull);
    h ^= h >> 30; h *= 0xbf58476d1ce4e5b9ull;
    h ^= h >> 27; h *= 0x94d049bb133111ebull;
    h ^= h >> 31;
    return h ? h : 1;
}

/* ZOIDS_VELOCITY_STATS=1: per-frame count of world batches that write velocity
   (opaque MRT draws), split by kind, and how many of those have no previous
   transform (prev_xform == ~0u, which makes geom_tl.vert report zero motion). */
static void velocity_stats(void)
{
    static int enabled = -1;
    if (enabled < 0) {
        const char *value = SDL_getenv("ZOIDS_VELOCITY_STATS");
        enabled = value && !strcmp(value, "1");
    }
    if (!enabled || frames % 300 != 0)
        return;
    struct KindStats { unsigned batches, verts, unmatched_b, unmatched_v; } k[3] = {{0}};
    unsigned total_b = 0, total_v = 0;
    for (unsigned i = 0; i < nbatches; ++i) {
        const Batch *b = &batches[i];
        unsigned blend = (b->key >> 9) & 3u;
        if (!b->raw || batch_is_capture(b) || b->layer != PORT_GFX_LAYER_WORLD ||
            !b->source || blend == 1u || blend == 3u)
            continue;
        unsigned slot = b->kind == PORT_GFX_KIND_ZOID ? 0 :
                        b->kind == PORT_GFX_KIND_STAGE ? 1 : 2;
        ++k[slot].batches;
        k[slot].verts += b->count;
        ++total_b;
        total_v += b->count;
        if (b->prev_xform == ~0u) {
            ++k[slot].unmatched_b;
            k[slot].unmatched_v += b->count;
        }
    }
    port_log("velocity-stats: frame=%ld world=%u/%u zoid=%u/%u (miss %u/%u) "
             "stage=%u/%u (miss %u/%u) other=%u/%u (miss %u/%u)\n",
             frames, total_b, total_v,
             k[0].batches, k[0].verts, k[0].unmatched_b, k[0].unmatched_v,
             k[1].batches, k[1].verts, k[1].unmatched_b, k[1].unmatched_v,
             k[2].batches, k[2].verts, k[2].unmatched_b, k[2].unmatched_v);
}

static void match_raw_xforms(void)
{
    unsigned size = 1;
    unsigned need = nbatches > nlast_raw_keys ? nbatches : nlast_raw_keys;
    while (size < (need ? need * 2 : 2)) size <<= 1;
    struct RawKeySlot *table = calloc(size, sizeof *table);
    if (!table) port_fatal("gfx: out of memory for raw transform matches");
    for (unsigned i = 0; i < nlast_raw_keys; ++i) {
        unsigned h = (unsigned)last_raw_keys[i].key & (size - 1);
        while (table[h].key) h = (h + 1) & (size - 1);
        table[h] = last_raw_keys[i];
    }
    int cut = 0;
    for (unsigned i = 0; i < nbatches; ++i)
        cut |= !batch_is_capture(&batches[i]) && batches[i].layer == PORT_GFX_LAYER_WORLD && batches[i].interp_cut;
    for (unsigned i = 0; i < nbatches; ++i) {
        Batch *b = &batches[i];
        b->prev_xform = ~0u;
        if (!b->raw || batch_is_capture(b) || !(port_config_interpolate() || port_vk_fsr_active() || port_upscale_temporal(port_config_upscaler())) || !b->source || cut || b->interp_cut)
            continue;
        unsigned long long key = raw_key_hash(b->source, b->occurrence);
        unsigned h = (unsigned)key & (size - 1);
        while (table[h].key && table[h].key != key) h = (h + 1) & (size - 1);
        if (table[h].key && table[h].xform < nlast_raw_xforms)
            b->prev_xform = table[h].xform;
    }
    free(table);
    velocity_stats();
    last_raw_keys = grow(last_raw_keys, &cap_last_raw_keys, nbatches + 1, sizeof *last_raw_keys);
    nlast_raw_keys = 0;
    for (unsigned i = 0; i < nbatches; ++i) {
        Batch *b = &batches[i];
        if (!b->raw || batch_is_capture(b) || !b->source) continue;
        last_raw_keys[nlast_raw_keys++] = (struct RawKeySlot){raw_key_hash(b->source, b->occurrence), b->xform};
    }
}

void save_raw_xforms(void)
{
    PortGfxXform *swap_xforms = last_raw_xforms;
    last_raw_xforms = xforms;
    xforms = swap_xforms;
    unsigned swap_cap = cap_last_raw_xforms;
    cap_last_raw_xforms = cap_xforms;
    cap_xforms = swap_cap;
    nlast_raw_xforms = 0;
    for (unsigned i = 0; i < nlast_raw_keys; ++i)
        nlast_raw_xforms = SDL_max(nlast_raw_xforms, last_raw_keys[i].xform + 1);
}

/* what must be equal for two batches to be the same draw a frame apart */
static unsigned long long batch_state_sig(const Batch *b)
{
    unsigned v[3 + PORT_GFX_TEX_MAPS] = {b->key, (unsigned)b->layer | (unsigned)b->kind << 8 | (unsigned)b->wide << 16,
                                         b->count};
    unsigned long long h = 1469598103934665603ull;
    for (unsigned m = 0; m < PORT_GFX_TEX_MAPS; m++)
        v[3 + m] = b->tex[m];
    for (unsigned i = 0; i < sizeof v / sizeof v[0]; i++)
        h = (h ^ v[i]) * 1099511628211ull;
    return h | 1; /* 0 marks a free table slot */
}

static unsigned long long batch_sig(const Batch *b)
{
    unsigned long long h = (batch_state_sig(b) ^ b->geometry) * 1099511628211ull;
    for (unsigned i = 0; i < 4; i++)
        h = (h ^ b->scissor[i]) * 1099511628211ull;
    return h | 1;
}

/* Only for same-tick before/after captures: reproduce the removed ordinal matcher. */
static void compare_legacy(void)
{
    if (!getenv("ZOIDS_INTERP_COMPARE"))
        return;
    legacypos = grow(legacypos, &cap_legacypos, nverts + 1, sizeof *legacypos);
    unsigned char *used = calloc(last_nb + 1, 1);
    for (unsigned i = 0; i < nverts; i++)
        memcpy(legacypos[i], verts[i].pos, sizeof legacypos[i]);
    for (unsigned i = 0; i < nbatches; i++) {
        const Batch *b = &batches[i];
        if (b->raw || batch_is_capture(b))
            continue;
        for (unsigned j = 0; j < last_nb; j++) {
            const LastBatch *p = &last_b[j];
            if (used[j] || p->state_sig != batch_state_sig(b))
                continue;
            used[j] = 1;
            unsigned samples[3] = {0, b->count / 2, b->count - 1};
            int reject = 0;
            for (unsigned k = 0; k < 3; k++) {
                const float *a = last_pos[p->first + samples[k]];
                const float *c = verts[b->first + samples[k]].pos;
                if (a[3] <= 1e-4f || c[3] <= 1e-4f)
                    reject |= (a[3] > 1e-4f) != (c[3] > 1e-4f);
                else
                    reject |= fabsf(a[0] / a[3] - c[0] / c[3]) > 0.35f ||
                              fabsf(a[1] / a[3] - c[1] / c[3]) > 0.35f;
            }
            if (getenv("ZOIDS_INTERP_TRACE") && frames == atol(getenv("ZOIDS_INTERP_TRACE")))
                port_log("legacy batch %u prev %u verts %u: %s, source %s\n",
                         i, j, b->count, reject ? "current" : "interpolated",
                         b->geometry == p->geometry ? "same" : "DIFFERENT");
            if (!reject)
                memcpy(&legacypos[b->first], &last_pos[p->first], b->count * sizeof *legacypos);
            break;
        }
    }
    free(used);
}

static unsigned sig_slot(unsigned long long s, unsigned size)
{
    unsigned h = (unsigned)(s ^ s >> 29) & (size - 1);
    while (sig_table[h].sig && sig_table[h].sig != s)
        h = (h + 1) & (size - 1);
    return h;
}

/* moved too far on screen to be the same thing in motion (camera cut, a different object) */
static int jumped(const float *a, const float *b, float scale)
{
    /* Dividing by w here made adjacent terrain batches choose different time samples as
       their vertices crossed the eye plane. Homogeneous positions can safely cross it;
       the rasterizer clips the interpolated primitive. Reject nonfinite data and real
       discontinuities, checking EVERY vertex rather than three samples of a merged mesh. */
    for (unsigned k = 0; k < 4; k++)
        if (!isfinite(a[k]) || !isfinite(b[k]) || fabsf(a[k] - b[k]) > 0.35f * scale)
            return 1;
    return 0;
}

/* Batches sharing a vertex must select the same time sample. In particular, culling or a
   changed merge boundary must not leave one side of a terrain edge at alpha=1. */
static unsigned *component, cap_component;
static unsigned char *matched;
static unsigned cap_matched;
static struct WeldSlot {
    unsigned vertex, batch; /* vertex + 1; zero is empty */
} *weld_table;
static unsigned cap_weld_table;
unsigned legacy_bad_edges;

static unsigned component_root(unsigned i)
{
    while (component[i] != i) {
        component[i] = component[component[i]];
        i = component[i];
    }
    return i;
}

static int same_edge_position(const float *a, const float *b)
{
    for (unsigned k = 0; k < 4; k++) {
        float scale = fmaxf(1.0f, fmaxf(fabsf(a[k]), fabsf(b[k])));
        if (!isfinite(a[k]) || !isfinite(b[k]) || fabsf(a[k] - b[k]) > 8 * FLT_EPSILON * scale)
            return 0;
    }
    return 1;
}

static void coherent_edges(void)
{
    legacy_bad_edges = 0;
    int compare = legacypos && getenv("ZOIDS_INTERP_COMPARE");
    int find_bad = compare && getenv("ZOIDS_INTERP_FIND_BAD") && frames >= 6900;
    unsigned size = 64;
    while (size < nverts * 2)
        size *= 2;
    component = grow(component, &cap_component, nbatches + 1, sizeof *component);
    weld_table = grow(weld_table, &cap_weld_table, size, sizeof *weld_table);
    memset(weld_table, 0, size * sizeof *weld_table);
    for (unsigned i = 0; i < nbatches; i++)
        component[i] = i;
    for (unsigned i = 0; i < nbatches; i++) {
        const Batch *b = &batches[i];
        if (b->raw || batch_is_capture(b))
            continue;
        if (b->raw || batch_is_capture(b) || b->layer != PORT_GFX_LAYER_WORLD)
            continue;
        for (unsigned j = b->first; j < b->first + b->count; j++) {
            unsigned bits[4], h = (2166136261u ^ b->kind) * 16777619u;
            memcpy(bits, verts[j].pos, sizeof bits);
            for (unsigned k = 0; k < 4; k++) {
                if ((bits[k] & 0x7fffffffu) == 0)
                    bits[k] = 0; /* +0 and -0 are the same position */
                h = (h ^ bits[k]) * 16777619u;
            }
            h &= size - 1;
            while (weld_table[h].vertex) {
                unsigned v = weld_table[h].vertex - 1;
                const Batch *other_batch = &batches[weld_table[h].batch];
                int equal = b->kind == other_batch->kind && b->wide == other_batch->wide &&
                            !memcmp(b->scissor, other_batch->scissor, sizeof b->scissor);
                for (unsigned k = 0; k < 4; k++)
                    equal &= verts[j].pos[k] == verts[v].pos[k];
                if (equal) {
                    unsigned other = weld_table[h].batch;
                    if (compare &&
                        b->kind == PORT_GFX_KIND_DEFAULT && batches[other].kind == PORT_GFX_KIND_DEFAULT &&
                        !same_edge_position(legacypos[j], legacypos[v])) {
                        if (!legacy_bad_edges && find_bad)
                            port_log("interp: legacy split edge frame %ld batches %u/%u vertices %u/%u\n",
                                     frames, i, other, j - b->first, v - batches[other].first);
                        legacy_bad_edges++;
                    }
                    unsigned a = component_root(i), c = component_root(other);
                    component[a] = c;
                    /* A shared current vertex with two previous positions is not a reliable
                       correspondence (instances, palette changes, or a changed topology). */
                    if (memcmp(prevpos[j], prevpos[v], sizeof prevpos[j])) {
                        if (matched[i] && matched[other] && same_edge_position(prevpos[j], prevpos[v]))
                            /* Different matrix arithmetic can round a common edge a few ULPs
                               apart. Weld reliable history to one exact value, rather than
                               disabling terrain interpolation on every moving frame. */
                            memcpy(prevpos[j], prevpos[v], sizeof prevpos[j]);
                        else
                            matched[i] = matched[other] = 0;
                    }
                    break;
                }
                h = (h + 1) & (size - 1);
            }
            if (!weld_table[h].vertex) {
                weld_table[h].vertex = j + 1;
                weld_table[h].batch = i;
            }
        }
    }
    for (unsigned i = 0; i < nbatches; i++)
        if (!batch_is_capture(&batches[i]) && !matched[i])
            matched[component_root(i)] = 0;
    for (unsigned i = 0; i < nbatches; i++) {
        const Batch *b = &batches[i];
        if (b->raw || batch_is_capture(b))
            continue;
        if (!matched[component_root(i)])
            for (unsigned j = b->first; j < b->first + b->count; j++)
                memcpy(prevpos[j], verts[j].pos, sizeof prevpos[j]);
        else
            stat_matched += b->count;
    }
}

/* prevpos: each vertex's position in the previous frame, or its own when its batch has no
   unique source-geometry match there. Never guess instance identity from submission order. */
void match_previous(void)
{
    legacy_bad_edges = 0;
    compare_legacy();
    matched = grow(matched, &cap_matched, nbatches + 1, sizeof *matched);
    memset(matched, 0, nbatches * sizeof *matched);
    prevpos = grow(prevpos, &cap_prevpos, nverts + 1, sizeof *prevpos);
    for (unsigned i = 0; i < nverts; i++)
        memcpy(prevpos[i], verts[i].pos, sizeof prevpos[i]);
    match_raw_xforms();
    if ((port_config_interpolate() || port_vk_fsr_active() || port_upscale_temporal(port_config_upscaler())) && last_nb) {
        unsigned size = 64;
        while (size < (last_nb + nbatches) * 2)
            size *= 2;
        sig_table = grow(sig_table, &cap_sig_table, size, sizeof *sig_table);
        memset(sig_table, 0, size * sizeof *sig_table);
        for (int j = (int)last_nb - 1; j >= 0; j--) {
            unsigned h = sig_slot(last_b[j].sig, size);
            sig_table[h].sig = last_b[j].sig;
            sig_table[h].cur = j;
            sig_table[h].previous++;
        }
        for (unsigned i = 0; i < nbatches; i++) {
            unsigned long long sig = batch_sig(&batches[i]);
            if (batch_is_capture(&batches[i])) continue;
            unsigned h = sig_slot(sig, size);
            sig_table[h].sig = sig;
            sig_table[h].current++;
        }
        for (unsigned i = 0; i < nbatches; i++) {
            const Batch *b = &batches[i];
            if (b->raw || batch_is_capture(b))
                continue;
            if (b->raw || !b->geometry)
                continue;
            unsigned h = sig_slot(batch_sig(b), size);
            if (sig_table[h].previous != 1 || sig_table[h].current != 1)
                continue;
            const LastBatch *p = &last_b[sig_table[h].cur];
            float scale = 1.0f;
            for (unsigned k = 0; k < b->count; k++) {
                scale = fmaxf(scale, fabsf(last_pos[p->first + k][3]));
                scale = fmaxf(scale, fabsf(verts[b->first + k].pos[3]));
            }
            if (getenv("ZOIDS_INTERP_TRACE") && frames == atol(getenv("ZOIDS_INTERP_TRACE"))) {
                unsigned bad = 0;
                for (unsigned k = 0; k < b->count; k++)
                    bad += jumped(last_pos[p->first + k], verts[b->first + k].pos, scale);
                port_log("interp batch %u prev %d count %u geometry %016llx/%016llx jumps %u\n",
                         i, sig_table[h].cur, b->count, b->geometry, p->geometry, bad);
            }
            unsigned n = b->count;
            float(*a)[4] = &last_pos[p->first], (*c)[4] = &prevpos[b->first];
            unsigned k;
            for (k = 0; k < n; k++)
                if (jumped(a[k], c[k], scale))
                    break;
            if (k != n)
                continue;
            memcpy(c, a, n * sizeof *c);
            matched[i] = 1;
        }
        int cut = 0;
        for (unsigned i = 0; i < nbatches; i++)
            cut |= !batch_is_capture(&batches[i]) &&
                   batches[i].layer == PORT_GFX_LAYER_WORLD && batches[i].interp_cut;
        if (cut)
            for (unsigned i = 0; i < nbatches; i++)
                if (!batch_is_capture(&batches[i]) &&
                    batches[i].layer == PORT_GFX_LAYER_WORLD)
                    matched[i] = 0;
        coherent_edges();
    }
    stat_match_total += nverts;
#ifdef __ANDROID__
    /* Without a temporal consumer, prevpos already has the current
       positions. Invalidate the history instead of copying it again. */
    if (!port_config_interpolate() && !port_vk_fsr_active() &&
        !port_upscale_temporal(port_config_upscaler())) {
        last_nb = 0;
        return;
    }
#endif
    last_pos = grow(last_pos, &cap_last_pos, nverts + 1, sizeof *last_pos);
    for (unsigned i = 0; i < nverts; i++)
        memcpy(last_pos[i], verts[i].pos, sizeof last_pos[i]);
    last_b = grow(last_b, &cap_last_b, nbatches + 1, sizeof *last_b);
    last_nb = 0;
    for (unsigned i = 0; i < nbatches; i++) {
        if (batch_is_capture(&batches[i])) continue;
        last_b[last_nb].sig = batch_sig(&batches[i]);
        last_b[last_nb].state_sig = batch_state_sig(&batches[i]);
        last_b[last_nb].geometry = batches[i].geometry;
        last_b[last_nb].first = batches[i].first;
        last_b[last_nb].count = batches[i].count;
        last_nb++;
    }
}
