#include "gfx_draw_internal.h"
#include "gfx_bloom_internal.h"
#include "gfx_device_internal.h"
#include "gfx_options_internal.h"
#include "gfx_particles_internal.h"
#include "gfx_pipeline_internal.h"
#include "gfx_record_internal.h"
#include "gfx_replay_internal.h"
#include "gfx_upscale_internal.h"

#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stdio.h>
#include "config_file.h"
#include "gfx_tl_ref.h"
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
#include "port_debug_menu_bridge.h"
#endif

long frames;
int debug_view; /* ZOIDS_GFX_DEBUG=1: no blending, coordinates as colors */
int debug_skip_batch = -1;
int debug_no_shadow;
int debug_no_particles;
/* ZOIDS_DRAW_MERGE=1: concatenate adjacent compatible triangle-list batches. */
int draw_merge_enabled;
unsigned long long draw_merge_batches, draw_merge_draws;
unsigned draw_merge_frame_count;
int draw_merge_blocked(void)
{
    static int env_blocked = -1;
    if (env_blocked < 0) {
        const char *skip = getenv("ZOIDS_PROF_SKIP_KIND");
        const char *wet = getenv("ZOIDS_WET_DEBUG");
        const char *paint = getenv("ZOIDS_PAINT_DEBUG");
        int wet_value = wet ? atoi(wet) : 0;
        env_blocked = getenv("ZOIDS_GFX_DUMP") != NULL ||
                      getenv("ZOIDS_PROF_WORLD_SCISSOR") != NULL ||
                      getenv("ZOIDS_PROF_WORLD_WHITE") != NULL ||
                      (skip && atoi(skip) > 0) ||
                      (wet_value >= 1 && wet_value <= 6) ||
                      (paint && !strcmp(paint, "1"));
    }
    int blocked = env_blocked || debug_skip_batch >= 0 || debug_no_shadow ||
                  debug_no_particles;
#ifdef ENABLE_DEBUG_MENU
    blocked |= profile_gx_audit || port_dbg_menu_get_render_flags() != 0 ||
               port_dbg_int("tint2d") != 0;
#endif
    return blocked;
}
unsigned long long stat_prims;
/* batches [from, to) into a pass on a target of w x h (scale times the EFB, w wider than 4:3
   with widescreen) */
/* A strict candidate can be concatenated in place, keeping triangle order.
   Every Batch field that draw_batches or the frame's binding/paint pass reads
   is compared. geometry, source, occurrence and owner are recording metadata
   and do not change the submitted draw. */
static int batch_same_draw(const Batch *a, const Batch *b)
{
    return a->key == b->key && (a->key & 3u) == 0 &&
           a->count % 3 == 0 && b->count % 3 == 0 &&
           a->raw == b->raw && (!b->raw || (a->xform == b->xform && a->prev_xform == b->prev_xform)) &&
           a->tev == b->tev && a->kind == b->kind && a->layer == b->layer &&
           a->particle_bank == b->particle_bank && a->particle_group == b->particle_group &&
           a->particle_pose == b->particle_pose && a->particle_seed == b->particle_seed &&
           a->particle_effect == b->particle_effect &&
           a->shadow_cascade == b->shadow_cascade && a->env_face == b->env_face &&
           a->portrait == b->portrait && a->wide == b->wide &&
           a->perspective == b->perspective && a->explicit_menu_ui == b->explicit_menu_ui &&
           a->interp_cut == b->interp_cut && a->frame_side == b->frame_side &&
           a->ghost_head == b->ghost_head && a->ghost_run == b->ghost_run &&
           a->ghost_break == b->ghost_break &&
           a->paint_pack == b->paint_pack &&
           !memcmp(a->tex, b->tex, sizeof a->tex) &&
           !memcmp(a->scissor, b->scissor, sizeof a->scissor) &&
           !memcmp(a->frame_clip, b->frame_clip, sizeof a->frame_clip) &&
           !memcmp(&a->paint, &b->paint, sizeof a->paint) &&
           !memcmp(a->paint_layers, b->paint_layers, sizeof a->paint_layers);
}

#ifdef ENABLE_DEBUG_MENU
void profile_vertex_residency(void)
{
    static PortGfxGpuVertex *previous;
    static unsigned capacity, previous_count, serial;
    static unsigned char *seen;
    static unsigned seen_capacity;
    static size_t bytes[6], repeats[6], tagged[6];
    static size_t totals[3];
    seen = grow(seen, &seen_capacity, nraw_verts + 1, sizeof *seen);
    memset(seen, 0, nraw_verts);
    for (unsigned i = 0; i < nbatches; ++i) {
        const Batch *b = &batches[i];
        if (!b->raw || seen[b->first]) continue;
        seen[b->first] = 1;
        const unsigned group = b->kind < SDL_arraysize(bytes) ? b->kind : 0;
        const size_t size = (size_t)b->count * sizeof *raw_verts;
        bytes[group] += size;
        if (b->source) {
            tagged[group] += size;
            if (b->first + b->count <= previous_count &&
                memcmp(previous + b->first, raw_verts + b->first, size) == 0)
                repeats[group] += size;
        }
    }
    previous = grow(previous, &capacity, nraw_verts + 1, sizeof *previous);
    if (nraw_verts)
        memcpy(previous, raw_verts, nraw_verts * sizeof *raw_verts);
    previous_count = nraw_verts;
    totals[0] += (size_t)nraw_verts * sizeof *raw_verts;
    totals[1] += (size_t)nverts * sizeof *verts;
    totals[2] += (size_t)nverts * 16;
    if (++serial % 60 == 0) {
        port_log("gx-vertex-audit: raw=%zu cpu=%zu prev=%zu stage=%zu stage_tagged=%zu stage_repeat=%zu "
                 "zoid=%zu zoid_tagged=%zu zoid_repeat=%zu repeat=%zu\n",
                 totals[0], totals[1], totals[2],
                 bytes[PORT_GFX_KIND_STAGE], tagged[PORT_GFX_KIND_STAGE], repeats[PORT_GFX_KIND_STAGE],
                 bytes[PORT_GFX_KIND_ZOID], tagged[PORT_GFX_KIND_ZOID], repeats[PORT_GFX_KIND_ZOID],
                 repeats[0] + repeats[1] + repeats[2] + repeats[3] + repeats[4] + repeats[5]);
        memset(bytes, 0, sizeof bytes);
        memset(repeats, 0, sizeof repeats);
        memset(tagged, 0, sizeof tagged);
        memset(totals, 0, sizeof totals);
    }
}
#endif

/* The TEV state as the shader actually sees it for this batch: volumetric fog may
   disable TEV fog, and the debug flags may cut the copying last stage. */
static void tev_effective(const Frame *f, const Batch *b, int skip_world_fog, unsigned dbg_rflags,
                          PortGfxTev *out, int *shadow_cut)
{
    *out = f->tevs[b->tev];
    *shadow_cut = 0;
    if (b->layer == PORT_GFX_LAYER_WORLD && skip_world_fog)
        out->misc[2] &= ~7u;
    unsigned last = out->misc[0] ? out->misc[0] - 1 : 0;
    unsigned map = (out->stage[last][2] >> 4) & 15u;
    int no_sh = b->env_face >= 0 || debug_no_shadow;
#ifdef ENABLE_DEBUG_MENU
    if (dbg_rflags & PORT_DBG_RFLAG_NO_SHADOWS)
        no_sh = 1;
#endif
    if (no_sh && map < PORT_GFX_TEX_MAPS && gfx_tex_is_copy(b->tex[map])) {
        out->misc[0] = last;
        *shadow_cut = 1;
    }
#ifdef ENABLE_DEBUG_MENU
    if (b->env_face < 0 && (dbg_rflags & PORT_DBG_RFLAG_NO_FOG))
        out->misc[2] &= ~7u;
#endif
}

/* Additive emissive particles: explosions, fire and sparks get a gain in
   geom.frag (DebugTint flags[1], float bits) so their HDR values survive into
   the bloom prefilter. Only while the bloom chain actually runs, so the
   low-quality look without bloom is unchanged. ZOIDS_EMISSIVE_PARTICLES=0
   turns it off. */
static const float EMISSIVE_GAIN = 1.8f;

static int emissive_particles_on(void)
{
    static int cached = -1;
    if (cached < 0) {
        const char *value = SDL_getenv("ZOIDS_EMISSIVE_PARTICLES");
        cached = !(value && !strcmp(value, "0"));
    }
    return cached && port_config_post_fx() && port_config_bloom() && !bloom_env_off();
}

/* Procedural smoke (phase 1): ZOIDS_PROC_SMOKE=1 replaces the TEX MAP 0 sample
   of the bank-20 smoke particles with a puff generated in geom.frag. Off by
   default and no INI option yet. ZOIDS_PROC_SMOKE_GROUPS=0,2,4 overrides the
   texture groups treated as smoke (default 0,1,2,4; group 9 cloud_1 is out). */
static int proc_smoke_on(void)
{
    static int cached = -1;
    if (cached < 0) {
        const char *value = SDL_getenv("ZOIDS_PROC_SMOKE");
        cached = value && !strcmp(value, "1");
    }
    return cached;
}

static unsigned proc_smoke_group_mask(void)
{
    static unsigned mask = ~0u;
    if (mask == ~0u) {
        const char *value = SDL_getenv("ZOIDS_PROC_SMOKE_GROUPS");
        mask = 1u << 0 | 1u << 1 | 1u << 2 | 1u << 4; /* 0, 1, 2, 4 */
        if (value && *value) {
            mask = 0;
            for (const char *p = value; *p;) {
                char *end;
                long group = strtol(p, &end, 10);
                if (end == p) {
                    ++p;
                    continue;
                }
                if (group >= 0 && group < 16)
                    mask |= 1u << group;
                p = end;
                if (*p == ',')
                    ++p;
            }
        }
    }
    return mask;
}

/* GX blend state for bank 20: dst INVSRCALPHA (5, alpha smoke) or ONE (1,
   additive dust/light). Bank and group come from the particle hook, so no
   texture binding id or content hash (HD packs) is involved. */
static int proc_smoke_kind(const Batch *b, unsigned dst)
{
    unsigned group = b->particle_group;
    if (b->particle_bank != 20u || group >= 16u || !(proc_smoke_group_mask() & (1u << group)))
        return 0;
    if (dst == 5u)
        return 1;
    if (group == 4u && dst == 1u)
        return 2;
    return 0;
}

/* Seconds since startup, wrapped to 1024 s and passed as float bits; the
   shader only needs a slow, continuous clock for the billowing motion. */
static unsigned proc_smoke_time_bits(void)
{
    static Uint64 start_ns;
    Uint64 now = SDL_GetTicksNS();
    if (!start_ns)
        start_ns = now;
    float t = (float)((double)(now - start_ns) * 1e-9);
    t = t - 1024.0f * SDL_floorf(t / 1024.0f);
    unsigned bits;
    memcpy(&bits, &t, sizeof bits);
    return bits;
}

/* ZOIDS_PROC_SMOKE=1 diagnostics (audit 6.6): does any smoke particle carry a
   real alpha test? Logs each distinct compare word (modes + refs) seen per
   particle texture group, once. */
static void proc_smoke_log_alpha(unsigned group, const PortGfxTev *t)
{
    static unsigned seen[16][8];
    static unsigned char count[16];
    unsigned word = t->misc[1] & 0xFFFFFFu;
    unsigned i;
    if (group >= 16u)
        return;
    for (i = 0; i < count[group] && i < 8u; ++i)
        if (seen[group][i] == word)
            return;
    if (i >= 8u)
        return;
    seen[group][i] = word;
    count[group] = (unsigned char)(i + 1);
    port_log("proc-smoke: bank=20 group=%u cmp=0x%02X ref0=%u ref1=%u op=%u\n", group,
             word & 255u, (word >> 8) & 255u, (word >> 16) & 255u, (word >> 6) & 3u);
}

/* Particle fog: particles write no depth, so post.frag would fog them with the
   opaque background's depth and wash them out against distant terrain or sky.
   geom.frag writes an alpha-weighted log-coded view distance into the coverage
   target (G/B) and post.frag fogs them at that distance. ZOIDS_PARTICLE_FOG=0
   keeps today's behaviour (post ignores G/B; the writes are cheap and the
   coverage R path is untouched). */
int particle_fog_on(void)
{
    static int cached = -1;
    if (cached < 0) {
        const char *value = SDL_getenv("ZOIDS_PARTICLE_FOG");
        cached = !(value && !strcmp(value, "0"));
    }
    return cached;
}

/* O1: draw_batches sends a scissor and the constant wet/interp uniforms for
   every batch. Skipping the identical ones saves three command-buffer writes
   per draw (scissor plus two descriptor sets in Vulkan). ZOIDS_STATE_CACHE=0
   keeps the old unconditional sends for A/B. */
static int state_cache_on(void)
{
    static int cached = -1;
    if (cached < 0) {
        const char *value = SDL_getenv("ZOIDS_STATE_CACHE");
        cached = !(value && !strcmp(value, "0"));
    }
    return cached;
}

void draw_batches(GfxCmd *cmd, GfxPass *pass, const Frame *f, float alpha, unsigned from,
                         unsigned to, int w, int h, float scale, int mrt)
{
    if (from >= to)
        return;
#ifdef ENABLE_DEBUG_MENU
    static int profile_scissor = -1, profile_white = -1;
    const Batch *audit_prev = NULL;
    unsigned audit_draws = 0, audit_join = 0, audit_pack = 0, audit_blend = 0;
    if (profile_scissor < 0) {
        profile_scissor = SDL_getenv("ZOIDS_PROF_WORLD_SCISSOR") != NULL;
        profile_white = SDL_getenv("ZOIDS_PROF_WORLD_WHITE") != NULL;
    }
    const int profile_world = replay_shadow_filter < 0 && replay_env_filter < 0 &&
                              replay_portrait_filter < 0;
    const int profile_variant = profile_gx_audit && profile_world ? port_dbg_int("prof_gx_variant") : 0;
    const int audit = profile_gx_audit && profile_world && f->serial % 60 == 0;
#endif
    float interp[4] = {alpha, 0, 0, 0};
    struct {
        float params[4], up_view[4], sky_color[4], sky_horizon[4];
        float view[3][4], inv_view[3][4], paint_tune[4][4], drift[DRIFT_LIGHTS][4];
        float ground[4], sky_fill[4], discharge[4];
    } wet = {0};
    static const float default_paint_tune[4][4] = {
        {1.60f, 0.60f, 0.70f, 0.45f},
        {0.20f, 0.35f, 0.22f, 0.80f},
        {0.85f, 1.00f, 64.0f, 0.00f},
        {1.00f, 0.50f, 0.00f, 0.00f}
    };
    memcpy(wet.paint_tune, default_paint_tune, sizeof default_paint_tune);
#ifdef ENABLE_DEBUG_MENU
    port_dbg_menu_get_paint_tune(&wet.paint_tune[0][0]);
#endif
    static int wet_debug = -1;
    static int paint_debug = -1;
    if (wet_debug < 0) {
        const char *value = SDL_getenv("ZOIDS_WET_DEBUG");
        wet_debug = value ? atoi(value) : 0;
        if (wet_debug < 0 || wet_debug > 6) wet_debug = 0;
    }
    if (paint_debug < 0) {
        const char *value = SDL_getenv("ZOIDS_PAINT_DEBUG");
        paint_debug = value && !strcmp(value, "1");
    }
    static int logged_stage_paths;
    static int logged_zoid_paths;
    const int emissive_on = emissive_particles_on();
    const int proc_smoke = proc_smoke_on();
    const unsigned proc_smoke_time = proc_smoke ? proc_smoke_time_bits() : 0u;
    const float effect_seconds = (float)((f->t % (40500000ULL * 1024)) / 40500000.0);
    /* Scene-light tint for alpha-blended smoke (audit V7). Computed once per
       call: the hue of the frame's light with its brightness divided out, so
       white smoke reads warm at sunset and cool at night without getting
       brighter or dimmer. It rides in DebugTint flags[2] as 10-bit RGB with
       bit 30 set when valid. ZOIDS_PARTICLE_LIGHT=0 turns it off. */
    unsigned light_tint = 0;
    {
        static int light_on = -1;
        if (light_on < 0) {
            const char *value = SDL_getenv("ZOIDS_PARTICLE_LIGHT");
            light_on = !(value && !strcmp(value, "0"));
        }
        /* Only the sky frame carries the scene light: its sun colour and the
           sky colour around the horizon stand in for the ambient term. Without
           it (garage, no sky on this stage) everything keeps the neutral tint.
           Frame.sky exists when enhanced sky rendering is compiled. */
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
        if (light_on && f->sky.active) {
            const float *sun = f->sky.ubo.sun_col;
            const float *amb = f->sky.ubo.horizon_col;
            float l[3], luma;
            for (int c = 0; c < 3; ++c)
                l[c] = 0.6f * sun[c] + 0.4f * amb[c];
            luma = 0.299f * l[0] + 0.587f * l[1] + 0.114f * l[2];
            if (luma > 1e-3f) {
                unsigned packed = 0;
                for (int c = 0; c < 3; ++c) {
                    float t = l[c] / luma;
                    t = 1.0f + (t - 1.0f) * 0.6f;
                    t = t < 0.6f ? 0.6f : t > 1.4f ? 1.4f : t;
                    unsigned q = (unsigned)((t - 0.6f) * (1023.0f / 0.8f) + 0.5f);
                    packed = (packed << 10) | (q > 1023u ? 1023u : q);
                }
                light_tint = packed | 0x40000000u;
            }
        }
#else
        (void)light_on;
#endif
    }
    if (!logged_zoid_paths) {
        unsigned zoid_gpu = 0, zoid_cpu = 0;
        for (unsigned bi = from; bi < to; ++bi) {
            const Batch *batch = &f->batches[bi];
            if (batch->kind == PORT_GFX_KIND_ZOID && !batch_is_capture(batch))
                batch->raw ? ++zoid_gpu : ++zoid_cpu;
        }
        if (zoid_gpu || zoid_cpu) {
            port_log("gfx: battle-start ZOID batches/frame: GPU-TL %u, CPU %u (frame %ld)\n",
                     zoid_gpu, zoid_cpu, frames);
            logged_zoid_paths = 1;
        }
    }
    if (!logged_stage_paths) {
        unsigned stage_gpu = 0, stage_cpu = 0;
        for (unsigned bi = from; bi < to; ++bi) {
            const Batch *batch = &f->batches[bi];
            if (batch->kind == PORT_GFX_KIND_STAGE && !batch_is_capture(batch))
                batch->raw ? ++stage_gpu : ++stage_cpu;
        }
        if (stage_gpu || stage_cpu) {
            port_log("gfx: battle-start STAGE batches/frame: GPU-TL %u, CPU %u (frame %ld)\n",
                     stage_gpu, stage_cpu, frames);
            logged_stage_paths = 1;
        }
    }
    const int merge_active = draw_merge_enabled && !draw_merge_blocked();
    float frame_wetness = 0.0f;
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
    if (replay_env_filter < 0 && replay_shadow_filter < 0 && !f->garage.active &&
        f->sky.active && f->sky.paint_light_strength > 0.0f && f->post_camera_valid) {
        const PortDbgSkyUBO *sky = &f->sky.ubo;
        const float az = sky->lightning[1];
        for (int c = 0; c < 3; ++c) {
            wet.sky_fill[c] = 0.65f * sky->horizon_col[c] + 0.35f * sky->zenith_col[c];
            wet.up_view[c] = f->post_camera_view[c][1];
            const float *row = f->post_camera_view[c];
            wet.discharge[c] = row[0]*sinf(az) + row[1]*0.32f + row[2]*cosf(az);
        }
        wet.sky_fill[3] = f->sky.paint_light_strength;
        wet.discharge[3] = sky->lightning[0];
    }
    if (replay_env_filter < 0 && port_config_gpu_tl() == 1 && f->rain_valid) {
        const PortDbgRainFrame rain_frame = f->rain;
        if (port_config_rain_mode() != 2)
            frame_wetness = rain_frame.wetness;
        wet.params[1] = rain_frame.time;
        wet.params[2] = rain_frame.intensity;
        wet.ground[0] = rain_frame.ground_roughness_boost;
        wet.ground[1] = f->post_camera_stage == PORT_STAGE_CREDITS;
        if (replay_shadow_filter < 0 && f->drift.count)
            memcpy(wet.drift, f->drift.lights, sizeof wet.drift);
        memcpy(wet.view, rain_frame.view, sizeof wet.view);
        /* GX Mtx is row-major 3x4: p_view = R*p_world+t. Invert its
           orthonormal camera rotation and affine translation on the CPU. */
        for (int r = 0; r < 3; ++r)
            for (int c = 0; c < 3; ++c)
                wet.inv_view[r][c] = wet.view[c][r];
        for (int r = 0; r < 3; ++r)
            wet.inv_view[r][3] = -(wet.inv_view[r][0] * wet.view[0][3] +
                                     wet.inv_view[r][1] * wet.view[1][3] +
                                     wet.inv_view[r][2] * wet.view[2][3]);
        wet.up_view[0] = wet.view[0][1];
        wet.up_view[1] = wet.view[1][1];
        wet.up_view[2] = wet.view[2][1];
        wet.sky_color[0] = rain_frame.tint[0];
        wet.sky_color[1] = rain_frame.tint[1];
        wet.sky_color[2] = rain_frame.tint[2];
        memcpy(wet.sky_horizon, wet.sky_color, sizeof wet.sky_horizon);
        if (f->sky.active) {
            for (int c = 0; c < 3; ++c) {
                wet.sky_color[c] = f->sky.ubo.zenith_col[c];
                wet.sky_horizon[c] = f->sky.ubo.horizon_col[c];
            }
        }
    }
#endif
    if (f->garage.active && f->garage.valid &&
        replay_env_filter < 0 && replay_shadow_filter < 0) {
        memcpy(wet.view, f->garage.view, sizeof wet.view);
        memcpy(wet.inv_view, f->garage.inv_view, sizeof wet.inv_view);
        wet.up_view[0] = wet.view[0][1];
        wet.up_view[1] = wet.view[1][1];
        wet.up_view[2] = wet.view[2][1];
    }
    wet.sky_color[3] = f->visor_emission;
    wet.sky_horizon[3] = env_ready && replay_env_filter < 0 && replay_shadow_filter < 0 &&
                         !(f->garage.active && !f->garage.valid);
    GfxTextureSamplerBinding env_binding = {
        wet.sky_horizon[3] > 0.5f ? env_cube : env_cube_fallback, env_cube_sampler
    };
    /* vertices are in the EFB's clip space (640x528): the same viewport on any target, which
       clips what does not fit. Widescreen: the 4:3 area is centered (off pixels from the left),
       and wide batches use the whole width */
    int off = (w - (int)px(scale, 640)) / 2;
    GfxViewport vp43 = {(float)off + world_jitter_x, world_jitter_y, 640 * scale, EFB_LINES * scale, 0, 1};
    GfxViewport vpwide = {world_jitter_x, world_jitter_y, (float)w, EFB_LINES * scale, 0, 1};
    if (replay_portrait_filter >= 0) {
        vp43 = (GfxViewport){0, 0, (float)w, (float)h, 0, 1};
        vpwide = vp43;
    }
    int bound_wide = -1;
    GfxVertexBinding bind[2] = {{(SDL_GPUBuffer *)f->vbuf, 0}, {(SDL_GPUBuffer *)f->pbuf, 0}};
    GfxVertexBinding raw_bind = {(SDL_GPUBuffer *)f->raw_vbuf, 0};
    GfxVertexBinding cache_bind = {(SDL_GPUBuffer *)vtx_cache_buffer, 0};
    int bound_cache = -1;
    GfxPipeline *bound = NULL;
    PortPaintParams bound_paint = {0};
    GfxTextureSamplerBinding bound_paint_layers[PAINT_LAYERS] = {{0}};
    int paint_bound = 0;
    unsigned bound_tex[PORT_GFX_TEX_MAPS], bound_tev = ~0u;
    unsigned bound_tint = ~0u, bound_gain = ~0u, bound_light = ~0u;
    unsigned bound_smoke[4] = {~0u, ~0u, ~0u, ~0u};
    unsigned bound_xform = ~0u, bound_prev_xform = ~0u;
    int bound_prev_from_current = 0;
    int have_bound_xform = 0, have_bound_prev_xform = 0;
    int last_skip_world_fog = -1;
    unsigned tev_dbg_flags = 0;
    /* Redundant-state caches. Everything here is local to this call, so a new
       render pass (the callers begin one before calling, and both backends drop
       their dynamic state when it ends) always starts with them empty. A
       pipeline change is the only event inside the loop that can invalidate a
       bound uniform descriptor set (the Vulkan layout may differ), and it is
       already the point where the TEV/xform caches are reset. */
    const int state_cache = state_cache_on();
    int have_scissor = 0;
    GfxRect bound_scissor = {0, 0, 0, 0};
    int have_wet = 0, have_interp = 0;
    unsigned char last_wet[sizeof wet];
    float last_interp[4];
    memset(bound_tex, 0xFF, sizeof bound_tex);
#ifdef ENABLE_DEBUG_MENU
    const int dbg_rflags = port_dbg_menu_get_render_flags() |
        (profile_world && (profile_white || profile_variant == 1) ? PORT_DBG_RFLAG_NO_TEXTURES : 0);
    tev_dbg_flags = (unsigned)dbg_rflags;
    GfxTextureSamplerBinding white_binds[PORT_GFX_TEX_MAPS];
    int bound_white = 0;
    if (dbg_rflags & PORT_DBG_RFLAG_NO_TEXTURES) {
        GfxTextureSamplerBinding wb = gfx_tex_binding(0);
        for (unsigned m = 0; m < PORT_GFX_TEX_MAPS; m++)
            white_binds[m] = wb;
    }
#endif
    for (unsigned i = from; i < to; i++) {
        const unsigned bi = i;
        if ((int)i == debug_skip_batch)
            continue;
        const Batch *b = &f->batches[i];
        if (replay_portrait_filter >= 0 && b->portrait != replay_portrait_filter)
            continue;
        if (replay_shadow_filter >= 0) {
            if (b->shadow_cascade != replay_shadow_filter || ((b->key >> 9) & 3u) == 1u ||
                ((b->key >> 9) & 3u) == 3u)
                continue;
        } else if (replay_env_filter >= 0) {
            unsigned blend = (b->key >> 9) & 3u;
            /* Keep sky blends, but only opaque stage draws. ONE/ZERO is
               an opaque replacement even when GX enabled blending. */
            if (b->env_face != replay_env_filter ||
                (b->kind == PORT_GFX_KIND_STAGE && (blend == 1u || blend == 3u) &&
                 !(blend == 1u && ((b->key >> 11) & 63u) == 1u)))
                continue;
        } else if (batch_is_capture(b) && replay_portrait_filter < 0) {
            continue;
        }
        if (debug_no_particles && (b->kind == PORT_GFX_KIND_PARTICLE || b->kind == PORT_GFX_KIND_EFFECT))
            continue;
        static int prof_skip_kind = -1;
        if (prof_skip_kind < 0) {
            const char *value = getenv("ZOIDS_PROF_SKIP_KIND");
            prof_skip_kind = value ? atoi(value) : 0;
        }
        if (prof_skip_kind > 0 && !batch_is_capture(b) && (int)b->kind == prof_skip_kind)
            continue;
        if (b->raw && (b->xform >= f->nxforms ||
                       (b->prev_xform != ~0u && b->prev_xform >= f->nprev_xforms))) {
            static int warned_xform;
            if (!warned_xform++)
                port_log("gfx: skipping raw batch with invalid xform %u (count %u)\n", b->xform, f->nxforms);
            continue;
        }
        const int shadow = b->shadow_cascade >= 0;
        const int depth_only = shadow && shadow_fs && (b->raw ? shadow_raw_vs : shadow_vs) &&
                               port_tev_alpha_always_passes(f->tevs[b->tev].misc[1]);
        int skip_world_fog = b->env_face < 0 && b->layer == PORT_GFX_LAYER_WORLD &&
                             f->volfog_density > 0.0f;
        unsigned pkey = shadow ? (b->key & (3u | (1u << 19) | (1u << 23))) |
                                  ((unsigned)depth_only << 24) :
            b->key | (mrt ? (1u << 21) : 0) |
            ((mrt && b->layer == PORT_GFX_LAYER_WORLD && ((b->key >> 9) & 3u) != 1 &&
              ((b->key >> 9) & 3u) != 3) ? (1u << 22) : 0);
        if (b->portrait)
            pkey |= 1u << 28;
        if (particle_half_pipeline)
            pkey |= 1u << 29;
        unsigned blend = (b->key >> 9) & 3u;
        int translucent = blend == 3u ||
            (blend == 1u && ((b->key >> 11) & 63u) != 1u);
        if (mrt && (b->layer != PORT_GFX_LAYER_WORLD || translucent ||
                    b->kind == PORT_GFX_KIND_PARTICLE || b->kind == PORT_GFX_KIND_EFFECT ||
                    b->kind == PORT_GFX_KIND_PROJECTILE || b->kind == PORT_GFX_KIND_MOVIE))
            pkey |= (1u << 27);
        if (mrt && port_config_emissive_glow() > 0 && b->layer == PORT_GFX_LAYER_WORLD)
            pkey |= (1u << 31);
#ifdef ENABLE_DEBUG_MENU
        if (!batch_is_capture(b) && (dbg_rflags & PORT_DBG_RFLAG_WIREFRAME) &&
            b->layer == PORT_GFX_LAYER_WORLD && (pkey & 3u) == 0u)
            pkey |= (1u << 20);
#endif
        if (!depth_only && b->paint.control[2] > 0 && paint_fs)
            pkey |= (1u << 26);
#ifdef ENABLE_DEBUG_MENU
        if (b->layer == PORT_GFX_LAYER_WORLD && (profile_variant == 3 || profile_variant == 5) && profile_flat_fs)
            pkey |= 1u << 30;
        if (b->layer == PORT_GFX_LAYER_WORLD && (profile_variant == 4 || profile_variant == 5))
            pkey &= ~((1u << 4) | (1u << 8));
#endif
        GfxPipeline *p = NULL;
        /* Bake the TEV configuration only for ordinary world layers: the world fragment
           shader must be the plain geom.frag, and depth/capture/paint paths keep their
           own shaders or target setup. */
        if (tev_spec_enabled && !depth_only && !shadow && !batch_is_capture(b) &&
            b->layer == PORT_GFX_LAYER_WORLD && (pkey & ((1u << 26) | (1u << 30))) == 0u) {
            PortGfxTev st;
            int cut;
            tev_effective(f, b, skip_world_fog, tev_dbg_flags, &st, &cut);
            unsigned ns = st.misc[0] ? st.misc[0] : 1u;
            if (ns <= 4u) {
                unsigned v[TEV_SPEC_COUNT];
                tev_spec_values(&st, v);
                p = tev_spec_pipeline(pkey, v);
                if (p)
                    ++tev_spec_batches;
                else
                    ++tev_general_batches;
            }
        }
        if (!p)
            p = pipeline(pkey);
        if (!p && (pkey & (1u << 20)))
            p = pipeline(pkey & ~(1u << 20));
        if (!p)
            continue;
        if (p != bound) {
            gfx_gpu_bind_pipeline(pass, p);
            int want_cache = b->raw && b->cached && !vtx_cache_replay_off;
            gfx_gpu_bind_vertex_buffers(pass, 0,
                want_cache ? &cache_bind : b->raw ? &raw_bind : bind,
                b->raw || depth_only ? 1 : 2);
            bound_cache = b->raw ? want_cache : -1;
            bound = p;
            paint_bound = 0;
            memset(bound_tex, 0xFF, sizeof bound_tex);
#ifdef ENABLE_DEBUG_MENU
            bound_white = 0;
#endif
            bound_tev = ~0u;
            /* A new pipeline may have a different descriptor layout: re-push
               the debug/uniform block on the next batch. */
            bound_tint = bound_gain = bound_light = ~0u;
            memset(bound_smoke, 0xFF, sizeof bound_smoke);
            have_bound_xform = have_bound_prev_xform = 0;
            have_wet = have_interp = 0;
            if (!depth_only)
                gfx_gpu_bind_fragment_samplers(pass, PORT_GFX_TEX_MAPS, &env_binding, 1);
        }
        int use_cache = b->raw && b->cached && !vtx_cache_replay_off;
        if (b->raw && bound_cache != use_cache) {
            gfx_gpu_bind_vertex_buffers(pass, 0, use_cache ? &cache_bind : &raw_bind, 1);
            bound_cache = use_cache;
        }
        unsigned first_vertex = use_cache ? b->cache_offset : b->first;
        unsigned draw_count = b->count;
        unsigned merged_batches = 1;
        /* Text insertions and particle-half runs split the ranges passed here,
           so a merged draw can never cross either one. */
        if (merge_active) {
            while (i + 1 < to) {
                const Batch *next = &f->batches[i + 1];
                int next_cache = next->raw && next->cached && !vtx_cache_replay_off;
                if (next_cache != use_cache ||
                    (use_cache ? b->cache_offset + draw_count != next->cache_offset
                               : b->first + draw_count != next->first) ||
                    !batch_same_draw(b, next))
                    break;
                draw_count += next->count;
                ++merged_batches;
                ++i;
            }
        }
        if (depth_only) {
            if (b->raw && (!have_bound_xform || bound_xform != b->xform)) {
                const PortGfxXform *x = &f->xforms[b->xform];
                struct { float pos[30][4], clip[4][4]; } ubo;
                memcpy(ubo.pos, x->xf_mem, sizeof ubo.pos);
                memcpy(ubo.clip, x->clip, sizeof ubo.clip);
                gfx_gpu_push_vertex_uniform(cmd, 0, &ubo, sizeof ubo);
                bound_xform = b->xform;
                have_bound_xform = 1;
                have_interp = 0; /* slot 0 now holds the depth xform */
            }
            if (draw_merge_enabled) {
                draw_merge_batches += merged_batches;
                ++draw_merge_draws;
            }
            gfx_gpu_draw(pass, draw_count, 1, first_vertex, 0);
            continue;
        }
        if (pkey & (1u << 26)) {
            if (!paint_bound || memcmp(bound_paint_layers, b->paint_layers, sizeof bound_paint_layers)) {
                gfx_gpu_bind_fragment_samplers(pass, 9, (GfxTextureSamplerBinding *)b->paint_layers, PAINT_LAYERS);
                memcpy(bound_paint_layers, b->paint_layers, sizeof bound_paint_layers);
            }
            if (!paint_bound || memcmp(&bound_paint, &b->paint, sizeof bound_paint)) {
                gfx_gpu_push_fragment_uniform(cmd, 3, &b->paint, sizeof b->paint);
                bound_paint = b->paint;
            }
            paint_bound = 1;
        }
        interp[1] = (mrt && b->layer == PORT_GFX_LAYER_WORLD &&
                     ((b->key >> 9) & 3u) != 1 && ((b->key >> 9) & 3u) != 3) ? 1.0f : 0.0f;
        interp[2] = (float)b->kind;
        interp[3] = (((b->key >> 9) & 3u) == 1 || ((b->key >> 9) & 3u) == 3) ? 1.0f : 0.0f;
        wet.params[0] = (!batch_is_capture(b) && b->raw && b->layer == PORT_GFX_LAYER_WORLD &&
                          ((b->key >> 9) & 3u) == 0) ? frame_wetness : 0.0f;
        if (!batch_is_capture(b) && b->kind == PORT_GFX_KIND_ZOID &&
            b->layer == PORT_GFX_LAYER_WORLD && ((b->key >> 9) & 3u) == 0 &&
            wet.paint_tune[2][3] > 0.0f)
            wet.params[0] = SDL_max(wet.params[0], wet.paint_tune[2][3]);
        int wet_debug_stage = b->kind == PORT_GFX_KIND_STAGE &&
                              b->layer == PORT_GFX_LAYER_WORLD &&
                              ((b->key >> 9) & 3u) == 0;
        wet.params[3] = !batch_is_capture(b) && paint_debug && b->kind == PORT_GFX_KIND_ZOID &&
                        b->layer == PORT_GFX_LAYER_WORLD && ((b->key >> 9) & 3u) == 0 ? 7.0f :
                        !batch_is_capture(b) && wet_debug && b->layer == PORT_GFX_LAYER_WORLD &&
                        (wet_debug < 5 || wet_debug_stage) ? (float)wet_debug : 0.0f;
        wet.up_view[3] = b->raw ? 1.0f : 0.0f;
        wet.ground[2] = wet.sky_fill[3] > 0.0f && b->raw && !batch_is_capture(b) &&
                        b->kind == PORT_GFX_KIND_ZOID && b->layer == PORT_GFX_LAYER_WORLD &&
                        ((b->key >> 9) & 3u) == 0;
        if (!state_cache || !have_wet || memcmp(&wet, last_wet, sizeof wet)) {
            gfx_gpu_push_fragment_uniform(cmd, 2, &wet, sizeof wet);
            memcpy(last_wet, &wet, sizeof wet);
            have_wet = 1;
        }
        if (!state_cache || !have_interp || memcmp(interp, last_interp, sizeof interp)) {
            gfx_gpu_push_vertex_uniform(cmd, 0, interp, sizeof interp);
            memcpy(last_interp, interp, sizeof interp);
            have_interp = 1;
        }
#ifdef ENABLE_DEBUG_MENU
        if ((dbg_rflags & PORT_DBG_RFLAG_NO_TEXTURES) && b->shadow_cascade < 0 &&
            b->layer == PORT_GFX_LAYER_WORLD) {
            if (!bound_white) {
                gfx_gpu_bind_fragment_samplers(pass, 0, white_binds, PORT_GFX_TEX_MAPS);
                memset(bound_tex, 0xFF, sizeof bound_tex);
                bound_white = 1;
            }
        } else if (bound_white || memcmp(b->tex, bound_tex, sizeof bound_tex)) {
            gfx_gpu_bind_fragment_samplers(pass, 0, (GfxTextureSamplerBinding *)&f->binds[(size_t)bi * PORT_GFX_TEX_MAPS], PORT_GFX_TEX_MAPS);
            memcpy(bound_tex, b->tex, sizeof bound_tex);
            bound_white = 0;
        }
#else
        if (memcmp(b->tex, bound_tex, sizeof bound_tex)) {
            gfx_gpu_bind_fragment_samplers(pass, 0, (GfxTextureSamplerBinding *)&f->binds[(size_t)bi * PORT_GFX_TEX_MAPS], PORT_GFX_TEX_MAPS);
            memcpy(bound_tex, b->tex, sizeof bound_tex);
        }
#endif
        if (skip_world_fog != last_skip_world_fog) {
            bound_tev = ~0u;
            last_skip_world_fog = skip_world_fog;
        }
        if (b->tev != bound_tev) {
            PortGfxTev t;
            int shadow_cut;
            tev_effective(f, b, skip_world_fog, tev_dbg_flags, &t, &shadow_cut);
            gfx_gpu_push_fragment_uniform(cmd, 0, &t, sizeof t);
#ifdef ENABLE_DEBUG_MENU
            bound_tev = shadow_cut ? ~0u : b->tev;
#else
            bound_tev = b->tev;
#endif
        }
        unsigned tint = !batch_is_capture(b) && port_dbg_int("tint2d") && batch_is_2d_ui(b, bi, f->split)
                            ? (b->kind == PORT_GFX_KIND_PARTICLE || b->kind == PORT_GFX_KIND_EFFECT ? 2u : 1u)
                            : 0u;
        /* Additive emissive gain for particle/effect batches, as float bits in
           flags[1] (geom.frag multiplies o_color.rgb by it). */
        float gain = emissive_on && !batch_is_capture(b) && b->layer == PORT_GFX_LAYER_WORLD &&
                     (b->kind == PORT_GFX_KIND_PARTICLE || b->kind == PORT_GFX_KIND_EFFECT) &&
                     ((b->key >> 9) & 3u) == 1u && ((b->key >> 14) & 7u) == 1u
                         ? EMISSIVE_GAIN : 0.0f;
        unsigned gain_bits;
        memcpy(&gain_bits, &gain, sizeof gain_bits);
        /* Alpha-blended (not additive) particle/effect smoke takes the scene
           light hue in flags[2]: GX_BM_BLEND with ONE_MINUS_SRC_ALPHA as the
           destination factor is the smoke/explosion haze path. */
        unsigned light = light_tint && !batch_is_capture(b) &&
                         b->layer == PORT_GFX_LAYER_WORLD &&
                         (b->kind == PORT_GFX_KIND_PARTICLE || b->kind == PORT_GFX_KIND_EFFECT) &&
                         ((b->key >> 9) & 3u) == 1u && ((b->key >> 14) & 7u) == 5u
                             ? light_tint : 0u;
        /* Procedural smoke: only real particle batches of a world pass, never
           a capture (shadow/env/portrait), with the GX blend state already
           checked by proc_smoke_kind. flags[4..7] carry kind, group, seed and
           the wrapped frame clock (float bits) for geom.frag. */
        unsigned smoke_kind = 0, smoke_group = 0, smoke_seed = 0, smoke_time = 0;
        if ((proc_smoke || b->particle_effect) && !batch_is_capture(b) && b->layer == PORT_GFX_LAYER_WORLD &&
            b->kind == PORT_GFX_KIND_PARTICLE && ((b->key >> 9) & 3u) == 1u) {
            unsigned dst = (b->key >> 14) & 7u;
            if (b->particle_effect && (dst == 1u || dst == 5u))
                smoke_kind = dst == 1u ? 3u : 4u; /* death flash / smoke */
            else if (proc_smoke)
                smoke_kind = (unsigned)proc_smoke_kind(b, dst);
            if (smoke_kind) {
                smoke_group = b->particle_group;
                smoke_seed = b->particle_seed;
                smoke_time = proc_smoke_time;
                if (smoke_kind >= 3u) {
                    memcpy(&smoke_time, &effect_seconds, sizeof effect_seconds);
                } else if (b->tev < f->ntevs) {
                    proc_smoke_log_alpha(smoke_group, &f->tevs[b->tev]);
                }
            }
        }
        if (tint != bound_tint || gain_bits != bound_gain || light != bound_light ||
            smoke_kind != bound_smoke[0] || smoke_group != bound_smoke[1] ||
            smoke_seed != bound_smoke[2] || smoke_time != bound_smoke[3]) {
            /* flags[3] marks the half-res particle run: its second target takes
               the particle fog depth (G/B of the coverage target) in place of
               the velocity output, since the run has no velocity attachment.
               flags[4..7] are the procedural smoke tuple (DebugTint.smoke). */
            unsigned flags[8] = {tint, gain_bits, light, particle_half_pipeline ? 1u : 0u,
                                 smoke_kind, smoke_group, smoke_seed, smoke_time};
            gfx_gpu_push_fragment_uniform(cmd, 1, flags, sizeof flags);
            bound_tint = tint;
            bound_gain = gain_bits;
            bound_light = light;
            bound_smoke[0] = smoke_kind;
            bound_smoke[1] = smoke_group;
            bound_smoke[2] = smoke_seed;
            bound_smoke[3] = smoke_time;
        }
        if (!batch_is_capture(b)) {
            if (b->wide != bound_wide) {
                gfx_gpu_viewport(pass, b->wide ? &vpwide : &vp43);
                bound_wide = b->wide;
            }
            int x = (int)px(scale, b->scissor[0]) + off;
            int y = (int)px(scale, b->scissor[1]);
            int sw = (int)px(scale, b->scissor[0] + b->scissor[2]) + off - x;
            int sh = (int)px(scale, b->scissor[1] + b->scissor[3]) - y;
            if (b->wide && b->scissor[0] == 0 && b->scissor[2] >= 640) /* the whole picture */
                x = 0, sw = w;
            if(b->frame_side) {
                float unit=scale/2.25f, origin=off*(1+b->frame_side);
                int right=SDL_min(x+sw,(int)SDL_floorf(origin+b->frame_clip[2]*unit));
                int bottom=SDL_min(y+sh,(int)SDL_floorf(b->frame_clip[3]*unit));
                x=SDL_max(x,(int)SDL_ceilf(origin+b->frame_clip[0]*unit));
                y=SDL_max(y,(int)SDL_ceilf(b->frame_clip[1]*unit));
                sw=right-x; sh=bottom-y;
            }
            if (x >= w || y >= h || sw <= 0 || sh <= 0)
                continue;
            if (x + sw > w)
                sw = w - x;
            if (y + sh > h)
                sh = h - y;
#ifdef ENABLE_DEBUG_MENU
            if (profile_world && (profile_scissor || profile_variant == 2) && b->layer == PORT_GFX_LAYER_WORLD) {
                const int right = SDL_min(x + sw, w - w / 4);
                const int bottom = SDL_min(y + sh, h - h / 4);
                x = SDL_max(x, w / 4);
                y = SDL_max(y, h / 4);
                sw = SDL_max(0, right - x);
                sh = SDL_max(0, bottom - y);
            }
#endif
            GfxRect sc = {x, y, sw, sh};
            if (!state_cache || !have_scissor || memcmp(&sc, &bound_scissor, sizeof sc)) {
                gfx_gpu_scissor(pass, &sc);
                bound_scissor = sc;
                have_scissor = 1;
            }
        }
        if (b->raw && (!have_bound_xform || bound_xform != b->xform)) {
            gfx_gpu_push_vertex_uniform(cmd, 1, &f->xforms[b->xform], sizeof(PortGfxXform));
            bound_xform = b->xform;
            have_bound_xform = 1;
        }
        unsigned prev_xform = b->prev_xform == ~0u ? b->xform : b->prev_xform;
        int prev_from_current = b->prev_xform == ~0u;
        if (b->raw && (!have_bound_prev_xform || bound_prev_xform != prev_xform ||
                       bound_prev_from_current != prev_from_current)) {
            gfx_gpu_push_vertex_uniform(cmd, 2, b->prev_xform == ~0u
                ? &f->xforms[b->xform] : &f->prev_xforms[b->prev_xform], sizeof(PortGfxXform));
            bound_prev_xform = prev_xform;
            bound_prev_from_current = prev_from_current;
            have_bound_prev_xform = 1;
        }
#ifdef ENABLE_DEBUG_MENU
        if (audit && b->layer == PORT_GFX_LAYER_WORLD) {
            ++audit_draws;
            if (audit_prev && audit_prev + 1 == b && batch_same_draw(audit_prev, b)) {
                ++audit_pack;
                if (audit_prev->first + audit_prev->count == b->first) {
                    ++audit_join;
                    audit_blend += translucent;
                }
            }
            audit_prev = b;
        }
#endif
        const bool effect = b->kind == PORT_GFX_KIND_PARTICLE || b->kind == PORT_GFX_KIND_EFFECT;
        if (translucent || effect)
            gfx_gpu_prof_classify_draw(pass, translucent, effect);
        if (draw_merge_enabled) {
            draw_merge_batches += merged_batches;
            ++draw_merge_draws;
        }
        gfx_gpu_draw(pass, draw_count, 1, first_vertex, 0);
    }
#ifdef ENABLE_DEBUG_MENU
    if (audit_draws)
        port_log("gx-draw-audit: serial=%ld draws=%u join=%u packed=%u blend=%u\n",
                 f->serial, audit_draws, audit_join, audit_pack, audit_blend);
#endif
}

