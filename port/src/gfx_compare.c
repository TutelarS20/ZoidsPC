#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <float.h>

#include <SDL3/SDL.h>

#include "port.h"
#include "config_file.h"
#include "port_ui_game.h"
#include "port_debug.h"
#include "port_host.h"
#include "gfx_internal.h"
#include "gfx_state.h"
#include "gfx_gpu.h"
#include "vk/vk_fsr.h"
#include "vk/vk_dlss.h"
#include "vk/vk_upscale.h"
#include "port_game.h"
#include "gfx_tl_ref.h"
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
#include "port_debug_menu_bridge.h"
#endif

#include "paint.h"


/* ---- TEV specialization A/B (ZOIDS_TEV_COMPARE=1 with ZOIDS_TEV_SPEC=1) ---- */
typedef struct TevReplayState {
    FogHistory fog_history, fog_pending;
    int fog_pending_ready, fog_picture_has_history, fog_recording_picture;
    unsigned env_valid_mask, env_generation;
    long last_env_serial;
    int env_ready;
    int portrait_precache_rendered;
    unsigned particle_half_frame, particle_half_runs, particle_half_batches;
    int tev_spec_enabled;
    int draw_merge_enabled;
    unsigned long long draw_merge_batches, draw_merge_draws;
    unsigned draw_merge_frame_count;
#ifdef ENABLE_DEBUG_MENU
    long last_shadow_serial;
    unsigned atlas_valid_mask, atlas_generation;
    float atlas_tile_clip[PORT_CSM_CASCADES][4][4];
    unsigned atlas_tile_tick[PORT_CSM_CASCADES];
#endif
} TevReplayState;

static void tev_replay_save(TevReplayState *s)
{
    s->fog_history = fog_history;
    s->fog_pending = fog_pending;
    s->fog_pending_ready = fog_pending_ready;
    s->fog_picture_has_history = fog_picture_has_history;
    s->fog_recording_picture = fog_recording_picture;
    s->env_valid_mask = env_valid_mask;
    s->env_generation = env_generation;
    s->last_env_serial = last_env_serial;
    s->env_ready = env_ready;
    s->portrait_precache_rendered = portrait_precache_rendered;
    s->particle_half_frame = particle_half_frame;
    s->particle_half_runs = particle_half_runs;
    s->particle_half_batches = particle_half_batches;
    s->tev_spec_enabled = tev_spec_enabled;
    s->draw_merge_enabled = draw_merge_enabled;
    s->draw_merge_batches = draw_merge_batches;
    s->draw_merge_draws = draw_merge_draws;
    s->draw_merge_frame_count = draw_merge_frame_count;
#ifdef ENABLE_DEBUG_MENU
    s->last_shadow_serial = last_shadow_serial;
    s->atlas_valid_mask = atlas_valid_mask;
    s->atlas_generation = atlas_generation;
    memcpy(s->atlas_tile_clip, atlas_tile_clip, sizeof s->atlas_tile_clip);
    memcpy(s->atlas_tile_tick, atlas_tile_tick, sizeof s->atlas_tile_tick);
#endif
}

static void tev_replay_restore(const TevReplayState *s)
{
    fog_history = s->fog_history;
    fog_pending = s->fog_pending;
    fog_pending_ready = s->fog_pending_ready;
    fog_picture_has_history = s->fog_picture_has_history;
    fog_recording_picture = s->fog_recording_picture;
    env_valid_mask = s->env_valid_mask;
    env_generation = s->env_generation;
    last_env_serial = s->last_env_serial;
    env_ready = s->env_ready;
    portrait_precache_rendered = s->portrait_precache_rendered;
    particle_half_frame = s->particle_half_frame;
    particle_half_runs = s->particle_half_runs;
    particle_half_batches = s->particle_half_batches;
    tev_spec_enabled = s->tev_spec_enabled;
    draw_merge_enabled = s->draw_merge_enabled;
    draw_merge_batches = s->draw_merge_batches;
    draw_merge_draws = s->draw_merge_draws;
    draw_merge_frame_count = s->draw_merge_frame_count;
#ifdef ENABLE_DEBUG_MENU
    last_shadow_serial = s->last_shadow_serial;
    atlas_valid_mask = s->atlas_valid_mask;
    atlas_generation = s->atlas_generation;
    memcpy(atlas_tile_clip, s->atlas_tile_clip, sizeof atlas_tile_clip);
    memcpy(atlas_tile_tick, s->atlas_tile_tick, sizeof atlas_tile_tick);
#endif
}

/* One synchronous replay with a scoped specialization toggle. The elapsed
   time covers only command recording, submission and the fence wait. */
static int tev_compare_replay(Frame *f, int on, const char *suffix,
                              unsigned char **pixels, double *ms)
{
    TevReplayState saved;
    tev_replay_save(&saved);
    tev_spec_enabled = on;
    Uint64 start = SDL_GetTicksNS();
    int ok = 0;
    GfxCmd *cmd = gfx_gpu_acquire_command(gpu);
    if (cmd) {
        render_frame(f, 1.0f, cmd);
        GfxFence *fence = gfx_gpu_submit_fence(cmd);
        if (fence) {
            ok = gfx_gpu_wait_fence(gpu, fence);
            gfx_gpu_release_fence(gpu, fence);
        } else {
            gfx_gpu_release_command(cmd);
        }
    }
    const Uint64 elapsed = SDL_GetTicksNS() - start;
    tev_replay_restore(&saved);
    if (ms)
        *ms = elapsed / 1e6;
    if (ok && suffix)
        save_texture((GfxTexture *)disp, DISP_W, DISP_SHOWN_H, suffix);
    if (ok && pixels)
        *pixels = read_texture_rgba((GfxTexture *)disp, DISP_W, DISP_SHOWN_H);
    return ok;
}

static void tev_pixel_diff(const unsigned char *a, const unsigned char *b,
                           size_t pixels, unsigned *diff_pixels,
                           unsigned *max_channel)
{
    unsigned diff = 0, max_channel_diff = 0;
    for (size_t i = 0; i < pixels; i++) {
        unsigned changed = 0;
        for (unsigned c = 0; c < 4; c++) {
            unsigned av = a[i * 4 + c], bv = b[i * 4 + c];
            unsigned d = av > bv ? av - bv : bv - av;
            changed |= d != 0;
            if (d > max_channel_diff)
                max_channel_diff = d;
        }
        diff += changed;
    }
    *diff_pixels = diff;
    *max_channel = max_channel_diff;
}

static int tev_double_cmp(const void *a, const void *b)
{
    double da = *(const double *)a, db = *(const double *)b;
    return da < db ? -1 : da > db;
}

static double tev_median(double *values, unsigned count)
{
    if (!count)
        return 0.0;
    qsort(values, count, sizeof *values, tev_double_cmp);
    return values[count / 2];
}

void tev_compare_capture(Frame *f)
{
    const char *compare = getenv("ZOIDS_TEV_COMPARE");
    const char *spec = getenv("ZOIDS_TEV_SPEC");
    if (!tev_spec_enabled || !compare || strcmp(compare, "1") ||
        !spec || strcmp(spec, "1") || !f->nbatches)
        return;

    static int timing_logged;
    if (!timing_logged) {
        timing_logged = 1;
        port_log("tev-compare: timing=fence (Vulkan timestamp profiler is aggregated, not per shot)\n");
    }

    /* Warm the specialized pipelines before any timed replay. */
    tev_compare_replay(f, 1, NULL, NULL, NULL);

    unsigned char *off_pixels = NULL, *off2_pixels = NULL, *on_pixels = NULL;
    tev_compare_replay(f, 0, "_tev_off", &off_pixels, NULL);
    tev_compare_replay(f, 0, "_tev_off2", &off2_pixels, NULL);

    const unsigned long long spec_before = tev_spec_batches;
    const unsigned long long general_before = tev_general_batches;
    tev_compare_replay(f, 1, "_tev_on", &on_pixels, NULL);
    const unsigned long long specialized = tev_spec_batches - spec_before;
    const unsigned long long general = tev_general_batches - general_before;

    long off_off_diff = -1, off_on_diff = -1, max_channel_diff = -1;
    const size_t pixels = (size_t)DISP_W * DISP_SHOWN_H;
    if (off_pixels && off2_pixels && on_pixels) {
        unsigned diff, max_channel;
        tev_pixel_diff(off_pixels, off2_pixels, pixels, &diff, &max_channel);
        off_off_diff = (long)diff;
        tev_pixel_diff(off_pixels, on_pixels, pixels, &diff, &max_channel);
        off_on_diff = (long)diff;
        max_channel_diff = (long)max_channel;
    }

    enum { PAIRS = 16 };
    double off_ms[PAIRS], on_ms[PAIRS];
    unsigned noff = 0, non = 0;
    for (unsigned pair = 0; pair < PAIRS; pair++) {
        for (unsigned order = 0; order < 2; order++) {
            const unsigned on = order ^ (pair & 1);
            double ms = 0.0;
            if (tev_compare_replay(f, on, NULL, NULL, &ms)) {
                if (on)
                    on_ms[non++] = ms;
                else
                    off_ms[noff++] = ms;
            }
        }
    }

    port_log("tev-compare: frame=%ld off_off_diff_pixels=%ld off_on_diff_pixels=%ld "
             "max_channel_diff=%ld off_ms=%.4f on_ms=%.4f specialized_batches=%llu "
             "general_batches=%llu\n",
             frames, off_off_diff, off_on_diff, max_channel_diff,
             tev_median(off_ms, noff), tev_median(on_ms, non),
             specialized, general);
    free(off_pixels);
    free(off2_pixels);
    free(on_pixels);
}

/* ---- draw merging A/B (ZOIDS_MERGE_COMPARE=1 with ZOIDS_DRAW_MERGE=1) ---- */
static int merge_compare_replay(Frame *f, int on, const char *suffix,
                                unsigned char **pixels, double *ms)
{
    TevReplayState saved;
    tev_replay_save(&saved);
    draw_merge_enabled = on;
    Uint64 start = SDL_GetTicksNS();
    int ok = 0;
    GfxCmd *cmd = gfx_gpu_acquire_command(gpu);
    if (cmd) {
        render_frame(f, 1.0f, cmd);
        GfxFence *fence = gfx_gpu_submit_fence(cmd);
        if (fence) {
            ok = gfx_gpu_wait_fence(gpu, fence);
            gfx_gpu_release_fence(gpu, fence);
        } else {
            gfx_gpu_release_command(cmd);
        }
    }
    const Uint64 elapsed = SDL_GetTicksNS() - start;
    tev_replay_restore(&saved);
    if (ms)
        *ms = elapsed / 1e6;
    if (ok && suffix)
        save_texture((GfxTexture *)disp, DISP_W, DISP_SHOWN_H, suffix);
    if (ok && pixels)
        *pixels = read_texture_rgba((GfxTexture *)disp, DISP_W, DISP_SHOWN_H);
    return ok;
}

void merge_compare_capture(Frame *f)
{
    const char *compare = getenv("ZOIDS_MERGE_COMPARE");
    if (!draw_merge_enabled || draw_merge_blocked() || !compare || strcmp(compare, "1") ||
        !f->nbatches)
        return;

    static int timing_logged;
    if (!timing_logged) {
        timing_logged = 1;
        port_log("merge-compare: timing=fence (Vulkan timestamp profiler is aggregated, not per shot)\n");
    }

    /* Warm the merged path before any timed replay. */
    merge_compare_replay(f, 1, NULL, NULL, NULL);

    unsigned char *off_pixels = NULL, *on_pixels = NULL;
    merge_compare_replay(f, 0, "_merge_off", &off_pixels, NULL);
    merge_compare_replay(f, 1, "_merge_on", &on_pixels, NULL);

    long diff_pixels = -1, max_channel_diff = -1;
    const size_t pixels = (size_t)DISP_W * DISP_SHOWN_H;
    if (off_pixels && on_pixels) {
        unsigned diff, max_channel;
        tev_pixel_diff(off_pixels, on_pixels, pixels, &diff, &max_channel);
        diff_pixels = (long)diff;
        max_channel_diff = (long)max_channel;
    }

    enum { PAIRS = 16 };
    double off_ms[PAIRS], on_ms[PAIRS];
    unsigned noff = 0, non = 0;
    for (unsigned pair = 0; pair < PAIRS; pair++) {
        for (unsigned order = 0; order < 2; order++) {
            const unsigned on = order ^ (pair & 1);
            double ms = 0.0;
            if (merge_compare_replay(f, on, NULL, NULL, &ms)) {
                if (on)
                    on_ms[non++] = ms;
                else
                    off_ms[noff++] = ms;
            }
        }
    }
    /* Leave the captured frame displayed in its merged form. */
    merge_compare_replay(f, 1, NULL, NULL, NULL);

    port_log("merge-compare: frame=%ld diff_pixels=%ld max_channel_diff=%ld "
             "off_ms=%.4f on_ms=%.4f\n",
             frames, diff_pixels, max_channel_diff,
             tev_median(off_ms, noff), tev_median(on_ms, non));
    free(off_pixels);
    free(on_pixels);
}

/* ---- vertex cache A/B (ZOIDS_VTX_COMPARE=1 with ZOIDS_VTX_CACHE=1) ---- */
static int vtx_compare_replay(Frame *f, int on, const char *suffix,
                              unsigned char **pixels, double *ms)
{
    TevReplayState saved;
    tev_replay_save(&saved);
    unsigned saved_off = vtx_cache_replay_off;
    vtx_cache_replay_off = on ? 0u : 1u;
    Uint64 start = SDL_GetTicksNS();
    int ok = 0;
    GfxCmd *cmd = gfx_gpu_acquire_command(gpu);
    if (cmd) {
        render_frame(f, 1.0f, cmd);
        GfxFence *fence = gfx_gpu_submit_fence(cmd);
        if (fence) {
            ok = gfx_gpu_wait_fence(gpu, fence);
            gfx_gpu_release_fence(gpu, fence);
        } else {
            gfx_gpu_release_command(cmd);
        }
    }
    const Uint64 elapsed = SDL_GetTicksNS() - start;
    vtx_cache_replay_off = saved_off;
    tev_replay_restore(&saved);
    if (ms)
        *ms = elapsed / 1e6;
    if (ok && suffix)
        save_texture((GfxTexture *)disp, DISP_W, DISP_SHOWN_H, suffix);
    if (ok && pixels)
        *pixels = read_texture_rgba((GfxTexture *)disp, DISP_W, DISP_SHOWN_H);
    return ok;
}

void vtx_compare_capture(Frame *f)
{
    if (!vtx_cache_enabled || !vtx_cache_compare_enabled || !vtx_cache_buffer ||
        !f->nbatches)
        return;

    static int timing_logged;
    if (!timing_logged) {
        timing_logged = 1;
        port_log("vtx-compare: timing=fence (Vulkan timestamp profiler is aggregated, not per shot)\n");
    }

    /* Warm the cached path before any timed replay. */
    vtx_compare_replay(f, 1, NULL, NULL, NULL);

    /* The off replay bypasses the cache and reads the per-frame buffer, which
       is no longer fully refreshed on ordinary frames. Fill it for this shot. */
    vtx_cache_upload_raw_snapshot(f);

    unsigned char *off_pixels = NULL, *on_pixels = NULL;
    vtx_compare_replay(f, 0, "_vtx_off", &off_pixels, NULL);
    vtx_compare_replay(f, 1, "_vtx_on", &on_pixels, NULL);

    long diff_pixels = -1, max_channel_diff = -1;
    const size_t pixels = (size_t)DISP_W * DISP_SHOWN_H;
    if (off_pixels && on_pixels) {
        unsigned diff, max_channel;
        tev_pixel_diff(off_pixels, on_pixels, pixels, &diff, &max_channel);
        diff_pixels = (long)diff;
        max_channel_diff = (long)max_channel;
    }

    enum { PAIRS = 16 };
    double off_ms[PAIRS], on_ms[PAIRS];
    unsigned noff = 0, non = 0;
    for (unsigned pair = 0; pair < PAIRS; pair++) {
        for (unsigned order = 0; order < 2; order++) {
            const unsigned on = order ^ (pair & 1);
            double ms = 0.0;
            if (vtx_compare_replay(f, on, NULL, NULL, &ms)) {
                if (on)
                    on_ms[non++] = ms;
                else
                    off_ms[noff++] = ms;
            }
        }
    }
    /* Leave the captured frame displayed with the cache enabled. */
    vtx_compare_replay(f, 1, NULL, NULL, NULL);

    port_log("vtx-compare: frame=%ld diff_pixels=%ld max_channel_diff=%ld "
             "off_ms=%.4f on_ms=%.4f\n",
             frames, diff_pixels, max_channel_diff,
             tev_median(off_ms, noff), tev_median(on_ms, non));
    free(off_pixels);
    free(on_pixels);
}

/* ---- FARM reuse A/B (ZOIDS_FARM_COMPARE=1) ---- */
void farm_compare_capture(Frame *f)
{
    if (!farm_compare_enabled() || !f->garage.active ||
        !farm_cache_matches(f, farm_render_flags()) ||
        port_scene_fade_alpha() > 0.0f)
        return;

    /* The shot itself is the full redraw. Keep its pixels, record a reused
       presentation of the same source frame, then restore the full redraw. */
    unsigned char *full_pixels = read_texture_rgba((GfxTexture *)disp, DISP_W, DISP_SHOWN_H);
    if (!full_pixels)
        return;
    TevReplayState saved;
    tev_replay_save(&saved);
    unsigned char *reused_pixels = NULL;
    GfxCmd *cmd = gfx_gpu_acquire_command(gpu);
    if (cmd) {
        render_reused_frame(f, cmd);
        GfxFence *fence = gfx_gpu_submit_fence(cmd);
        if (fence) {
            if (gfx_gpu_wait_fence(gpu, fence))
                reused_pixels = read_texture_rgba((GfxTexture *)disp, DISP_W, DISP_SHOWN_H);
            gfx_gpu_release_fence(gpu, fence);
        } else {
            gfx_gpu_release_command(cmd);
        }
    }
    cmd = gfx_gpu_acquire_command(gpu);
    if (cmd) {
        render_frame(f, 1.0f, cmd);
        GfxFence *fence = gfx_gpu_submit_fence(cmd);
        if (fence) {
            gfx_gpu_wait_fence(gpu, fence);
            gfx_gpu_release_fence(gpu, fence);
        } else {
            gfx_gpu_release_command(cmd);
        }
    }
    tev_replay_restore(&saved);

    long diff_pixels = -1, max_channel_diff = -1;
    if (reused_pixels) {
        unsigned diff = 0, max_channel = 0;
        const size_t pixels = (size_t)DISP_W * DISP_SHOWN_H;
        tev_pixel_diff(full_pixels, reused_pixels, pixels, &diff, &max_channel);
        diff_pixels = (long)diff;
        max_channel_diff = (long)max_channel;
    }
    port_log("farm-compare: frame=%ld diff_pixels=%ld max_channel_diff=%ld\n",
             frames, diff_pixels, max_channel_diff);
    free(full_pixels);
    free(reused_pixels);
}

