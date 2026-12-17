#include "gfx_replay_internal.h"
#include "gfx_draw_internal.h"
#include "gfx_post_internal.h"

#include <string.h>
#include "config_file.h"

GfxTexture *efb, *efb_depth, *efb_velocity, *efb_coverage, *efb_effects, *shadow_atlas;
GfxTexture *portrait_texture, *portrait_depth;
GfxTexture *portrait_precache_texture, *portrait_precache_depth;
GfxSampler *shadow_sampler;
int shadow_atlas_size, shadow_atlas_sampleable;
SDL_AtomicInt live_atlas_size;
int port_gfx_shadow_map_size(void) { return SDL_GetAtomicInt(&live_atlas_size); }
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
long last_shadow_serial;
unsigned atlas_valid_mask, atlas_generation;
float atlas_tile_clip[PORT_CSM_CASCADES][4][4];
unsigned atlas_tile_tick[PORT_CSM_CASCADES];
GfxPipeline *shadow_clear_pipe;

int port_gfx_csm_partial_supported(void) { return shadow_clear_pipe != NULL; }
#endif
GfxTexture *disp;                /* the displayed frame: the world plus the 2D layer */
GfxTexture *disp_depth;
GfxTextureFormat depth_format;
GfxTexture *env_cube, *env_cube_depth, *env_cube_fallback;
GfxSampler *env_cube_sampler;
const SDL_FColor env_clear = {0.42f, 0.46f, 0.49f, 1.0f};
unsigned env_size;
unsigned env_valid_mask, env_generation;
long last_env_serial;
int env_ready;
static SDL_AtomicInt env_refresh_requested;

typedef struct GarageFxStats {
    unsigned frames, shadow_batches, env_replays;
    double shadow_ms, env_ms, frame_ms;
    Uint64 window_start;
    unsigned shadow_reject[11], env_reject[4];
    int csm_active, csm_garage, garage_active, garage_valid, garage_depth_valid;
    unsigned csm_generation, update_mask;
    int env_ready;
} GarageFxStats;
static GarageFxStats garage_fx_stats;

int garage_fx_log_enabled(void)
{
    static int initialized, enabled;
    if (!initialized) {
        const char *value = SDL_getenv("ZOIDS_GARAGE_FX_LOG");
        enabled = value && !strcmp(value, "1");
        initialized = 1;
    }
    return enabled;
}

static void garage_fx_reject(unsigned *counts, unsigned reason, unsigned count)
{
    if (garage_fx_log_enabled())
        counts[reason] += count;
}

int port_gfx_env_enabled(void)
{
#ifdef ENABLE_DEBUG_MENU
    return env_cube && env_cube_depth && port_dbg_menu_get_env_cubemap();
#else
    return env_cube && env_cube_depth && port_config_env_cubemap();
#endif
}

int port_gfx_env_take_refresh_request(void)
{
    return SDL_CompareAndSwapAtomicInt(&env_refresh_requested, 1, 0);
}

void port_gfx_env_request_refresh(void) { SDL_SetAtomicInt(&env_refresh_requested, 1); }
GfxTextureFormat shadow_depth_format;
int replay_shadow_filter = -1;
int recording_env = -1, replay_env_filter = -1;
int replay_portrait_filter = -1;
unsigned long long requested_portrait_hash;
static unsigned long long portrait_precache_attempted_hash;
int portrait_precache_rendered;
void garage_fx_log_frame(const Frame *f, Uint64 frame_start,
                                double shadow_ms, double env_ms, unsigned shadow_batches,
                                unsigned env_replays)
{
    GarageFxStats *stats = &garage_fx_stats;
    if (!f->garage.active || !garage_fx_log_enabled())
        return;
    Uint64 now = SDL_GetPerformanceCounter();
    stats->frames++;
    stats->shadow_ms += shadow_ms;
    stats->env_ms += env_ms;
    stats->frame_ms += (double)(now - frame_start) * 1000.0 / SDL_GetPerformanceFrequency();
    stats->shadow_batches += shadow_batches;
    stats->env_replays += env_replays;
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
    stats->csm_active = f->csm.active;
    stats->csm_garage = f->csm.garage;
    stats->update_mask = f->csm.update_mask;
    stats->csm_generation = f->csm.generation;
#else
    stats->csm_active = 0;
    stats->csm_garage = 0;
    stats->update_mask = 0;
    stats->csm_generation = 0;
#endif
    stats->garage_active = f->garage.active;
    stats->garage_valid = f->garage.valid;
    stats->garage_depth_valid = f->garage.depth_valid;
    stats->env_ready = env_ready;
    if (stats->frames >= 60) {
        static const char *shadow_names[] = {"none", "csm_inactive", "csm_garage_mismatch", "garage_invalid", "depth_invalid", "update_mask", "generation", "atlas_sample", "sampler", "no_caster", "pass_null"};
        static const char *env_names[] = {"none", "disabled_or_generation_zero", "garage_mismatch", "pass_null"};
        unsigned sr = 0, er = 0;
        for (unsigned i = 1; i < SDL_arraysize(stats->shadow_reject); ++i)
            if (stats->shadow_reject[i] > stats->shadow_reject[sr]) sr = i;
        for (unsigned i = 1; i < SDL_arraysize(stats->env_reject); ++i)
            if (stats->env_reject[i] > stats->env_reject[er]) er = i;
        SDL_Log("garage-fx: frames=%u shadow_ms=%.2f env_ms=%.2f frame_ms=%.2f shadow_batches=%u env_replays=%u shadow_reject=%s:%u csm_active=%d csm_garage=%d garage_active=%d garage_valid=%d garage_depth_valid=%d csm_generation=0x%08X update_mask=%u env_reject=%s:%u env_ready=%d ao=%d post=%d",
                stats->frames, stats->shadow_ms, stats->env_ms, stats->frame_ms,
                stats->shadow_batches, stats->env_replays,
                shadow_names[sr], stats->shadow_reject[sr], stats->csm_active,
                stats->csm_garage, stats->garage_active, stats->garage_valid,
                stats->garage_depth_valid, stats->csm_generation, stats->update_mask,
                env_names[er], stats->env_reject[er], stats->env_ready,
                port_config_gtao() && gtao_pipe && gtao_blur_pipe,
                port_config_post_fx() && post_pipe && post_linear);
        memset(stats, 0, sizeof *stats);
    }
}
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
static void shadow_tile_view(GfxPass *pass, int cascade)
{
    int tile = shadow_atlas_size / 2;
    int x = (cascade % 2) * tile, y = (cascade / 2) * tile;
    GfxViewport vp = {(float)x, (float)y, (float)tile, (float)tile, 0, 1};
    GfxRect sc = {x, y, tile, tile};
    gfx_gpu_viewport(pass, &vp);
    gfx_gpu_scissor(pass, &sc);
}

unsigned replay_shadow_atlas(Frame *f, GfxCmd *cmd)
{
    if (f->garage.active) {
        if (!f->csm.active) garage_fx_reject(garage_fx_stats.shadow_reject, 1, 1);
        else if (!!f->csm.garage != !!f->garage.active) garage_fx_reject(garage_fx_stats.shadow_reject, 2, 1);
        else if (!f->garage.valid) garage_fx_reject(garage_fx_stats.shadow_reject, 3, 1);
        else if (!f->garage.depth_valid) garage_fx_reject(garage_fx_stats.shadow_reject, 4, 1);
        else if (f->csm.update_mask != 1u) garage_fx_reject(garage_fx_stats.shadow_reject, 5, 1);
        else if (!(f->csm.generation & 0x80000000u)) garage_fx_reject(garage_fx_stats.shadow_reject, 6, 1);
        else if (!shadow_atlas_sampleable) garage_fx_reject(garage_fx_stats.shadow_reject, 7, 1);
        else if (!shadow_sampler) garage_fx_reject(garage_fx_stats.shadow_reject, 8, 1);
    }
    if (!f->csm.active || !!f->csm.garage != !!f->garage.active ||
        (f->csm.garage && (!f->garage.valid || !f->garage.depth_valid ||
         f->csm.update_mask != 1u || !(f->csm.generation & 0x80000000u))) ||
        !shadow_atlas_sampleable || !shadow_sampler) {
        atlas_valid_mask = 0;
        last_shadow_serial = 0;
        return 0;
    }
    if (atlas_generation != f->csm.generation || last_shadow_serial > f->serial) {
        atlas_generation = f->csm.generation;
        atlas_valid_mask = 0;
        last_shadow_serial = 0;
    }
    const int new_serial = f->serial != last_shadow_serial;
    const unsigned needed = f->csm.update_mask & PORT_CSM_ALL_TILES;
    if (f->csm.garage && new_serial) {
        int has_caster = 0;
        for (unsigned i = 0; i < f->nbatches; ++i) {
            const Batch *b = &f->batches[i];
            unsigned blend = (b->key >> 9) & 3u;
            if (b->shadow_cascade == 0 && blend != 1u && blend != 3u) {
                has_caster = 1;
                break;
            }
        }
        if (!has_caster) {
            garage_fx_reject(garage_fx_stats.shadow_reject, 9, 1);
            atlas_valid_mask = 0;
            last_shadow_serial = 0;
            return 0;
        }
    }
    if (new_serial && needed) {
        const int whole_clear = f->csm.garage || needed == PORT_CSM_ALL_TILES || !atlas_valid_mask;
        GfxDepthTarget depth = {0};
        depth.texture = gfx_gpu_sdl_texture(shadow_atlas);
        depth.clear_depth = 1.0f;
        depth.load_op = whole_clear ? SDL_GPU_LOADOP_CLEAR : SDL_GPU_LOADOP_LOAD;
        depth.store_op = SDL_GPU_STOREOP_STORE;
        depth.stencil_load_op = SDL_GPU_LOADOP_DONT_CARE;
        depth.stencil_store_op = SDL_GPU_STOREOP_DONT_CARE;
        GfxPass *pass = whole_clear || shadow_clear_pipe ?
                        gfx_gpu_begin_render(cmd, NULL, 0, &depth) : NULL;
        if (pass) {
            if (f->csm.garage)
                atlas_valid_mask = 0;
            /* On an empty atlas a partial frame can only seed the tiles it
               actually recorded. A clear is not a substitute for casters. */
            for (int c = 0; c < PORT_CSM_CASCADES; ++c) {
                const unsigned bit = 1u << c;
                if (!(needed & bit))
                    continue;
                shadow_tile_view(pass, c);
                if (!whole_clear) {
                    gfx_gpu_bind_pipeline(pass, shadow_clear_pipe);
                    gfx_gpu_draw(pass, 3, 1, 0, 0);
                }
                replay_shadow_filter = c;
                draw_batches(cmd, pass, f, 1.0f, 0, f->nbatches,
                             shadow_atlas_size, shadow_atlas_size, 1.0f, 0);
                memcpy(atlas_tile_clip[c], f->csm.world_to_light_clip[c], sizeof atlas_tile_clip[c]);
                atlas_tile_tick[c] = f->csm.tile_tick[c];
                atlas_valid_mask |= bit;
            }
            replay_shadow_filter = -1;
            gfx_gpu_end_render(pass);
            last_shadow_serial = f->serial;
        } else {
            if (f->garage.active) garage_fx_reject(garage_fx_stats.shadow_reject, 10, 1);
            atlas_valid_mask = 0;
        }
    }

    unsigned usable = atlas_valid_mask;
    if (f->csm.garage)
        return usable & 1u;
    int missed = usable != PORT_CSM_ALL_TILES;
    for (int c = 0; c < PORT_CSM_CASCADES; ++c) {
        const unsigned bit = 1u << c;
        if ((usable & bit) && atlas_tile_tick[c] != f->csm.tile_tick[c]) {
            /* The producer reused a refresh we never replayed. Keep using our
               older tile only where its matrix still covers the entire slice. */
            missed = 1;
            if (!port_csm_slice_fits(f->csm.slice_sphere[c], atlas_tile_clip[c]))
                usable &= ~bit;
        }
    }
    if (new_serial && missed)
        port_csm_request_refresh();
    return usable;
}
#endif

void replay_env_cube(const Frame *f, GfxCmd *cmd)
{
    env_ready = 0;
    if (!port_gfx_env_enabled() || !f->env.generation) {
        if (f->garage.active) garage_fx_reject(garage_fx_stats.env_reject, 1, 1);
        env_valid_mask = 0;
        last_env_serial = 0;
        return;
    }
    if (((f->env.generation >> 31) != 0) != !!f->garage.active) {
        if (f->garage.active) garage_fx_reject(garage_fx_stats.env_reject, 2, 1);
        env_valid_mask = 0;
        last_env_serial = 0;
        return;
    }
    if (env_generation != f->env.generation || last_env_serial > f->serial) {
        env_generation = f->env.generation;
        env_valid_mask = 0;
        last_env_serial = 0;
    }
    /* A stable producer publishes mask=0 after it has captured every face.
       Retry only while this generation still has missing faces; otherwise
       this request would restart all six captures every other frame. */
    if (!f->env.mask && env_valid_mask != PORT_ENV_ALL_FACES)
        port_gfx_env_request_refresh();
    if (last_env_serial != f->serial) {
        GfxColorTarget color = {0};
        color.texture = gfx_gpu_sdl_texture(env_cube);
        color.clear_color = env_clear;
        color.load_op = SDL_GPU_LOADOP_CLEAR;
        color.store_op = SDL_GPU_STOREOP_STORE;
        /* Never cycle the cube: only the selected face is replaced this pass. */
        GfxDepthTarget depth = {0};
        depth.texture = gfx_gpu_sdl_texture(env_cube_depth);
        depth.clear_depth = 1.0f;
        depth.load_op = SDL_GPU_LOADOP_CLEAR;
        depth.store_op = SDL_GPU_STOREOP_DONT_CARE;
        depth.stencil_load_op = SDL_GPU_LOADOP_DONT_CARE;
        depth.stencil_store_op = SDL_GPU_STOREOP_DONT_CARE;
        for (int face = 0; face < PORT_ENV_FACES; ++face) {
            unsigned bit = 1u << face;
            if (!(f->env.mask & bit))
                continue;
            color.layer_or_depth_plane = (unsigned)face;
            GfxPass *pass = gfx_gpu_begin_render(cmd, &color, 1, &depth);
            if (!pass) {
                if (f->garage.active) garage_fx_reject(garage_fx_stats.env_reject, 3, 1);
                env_valid_mask &= ~bit;
                continue;
            }
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
            draw_procedural_sky(cmd, pass, f, 1.0f, face, NULL);
#endif
            GfxViewport vp = {0, 0, (float)env_size, (float)env_size, 0, 1};
            GfxRect sc = {0, 0, (int)env_size, (int)env_size};
            gfx_gpu_viewport(pass, &vp);
            gfx_gpu_scissor(pass, &sc);
            replay_env_filter = face;
            draw_batches(cmd, pass, f, 1.0f, f->env.face[face].first, f->env.face[face].end,
                         (int)env_size, (int)env_size, 1.0f, 0);
            replay_env_filter = -1;
            gfx_gpu_end_render(pass);
            env_valid_mask |= bit;
        }
        last_env_serial = f->serial;
        if (env_valid_mask != PORT_ENV_ALL_FACES)
            port_gfx_env_request_refresh();
    }
    env_ready = env_valid_mask == PORT_ENV_ALL_FACES;
    if (f->post_camera_stage == PORT_STAGE_CREDITS && f->serial % 120 == 0 &&
        SDL_getenv("ZOIDS_CAMERA_TRACE"))
        port_log("credits probe: frame=%ld faces=%02x ready=%d\n", f->serial, env_valid_mask, env_ready);
}

static int replay_portrait_target(const Frame *f, GfxCmd *cmd,
                                  GfxTexture *color_texture, GfxTexture *depth_texture,
                                  int mode, unsigned first, unsigned end)
{
    if (!color_texture || !depth_texture || first >= end || end > f->nbatches)
        return 0;
    GfxColorTarget color = {0};
    color.texture = gfx_gpu_sdl_texture(color_texture);
    color.clear_color = (SDL_FColor){0, 0, 0, 0};
    color.load_op = SDL_GPU_LOADOP_CLEAR;
    color.store_op = SDL_GPU_STOREOP_STORE;
    GfxDepthTarget depth = {0};
    depth.texture = gfx_gpu_sdl_texture(depth_texture);
    depth.clear_depth = 1.0f;
    depth.load_op = SDL_GPU_LOADOP_CLEAR;
    depth.store_op = SDL_GPU_STOREOP_DONT_CARE;
    depth.stencil_load_op = SDL_GPU_LOADOP_DONT_CARE;
    depth.stencil_store_op = SDL_GPU_STOREOP_DONT_CARE;
    GfxPass *pass = gfx_gpu_begin_render(cmd, &color, 1, &depth);
    if (!pass) return 0;
    GfxViewport vp = {0, 0, 512, 512, 0, 1};
    GfxRect sc = {0, 0, 512, 512};
    gfx_gpu_viewport(pass, &vp);
    gfx_gpu_scissor(pass, &sc);
    replay_portrait_filter = mode;
    draw_batches(cmd, pass, f, 1.0f, first, end, 512, 512, 0.8f, 0);
    replay_portrait_filter = -1;
    gfx_gpu_end_render(pass);
    return 1;
}

void replay_portrait(const Frame *f, GfxCmd *cmd)
{
    if (!f->portrait_valid)
        return;
    replay_portrait_target(f, cmd, portrait_texture, portrait_depth, 1,
                           f->portrait_first, f->portrait_end);
}

void finish_portrait_precache(const Frame *f)
{
    const unsigned long long hash = f->portrait_precache_hash;
    if (!portrait_precache_rendered || !f->portrait_precache_valid || !hash ||
        hash == portrait_precache_attempted_hash || port_portrait_cache_exists(hash))
        return;

    // The boot pose is fixed when the model is loaded. One submitted render
    // is enough, unlike the live portrait of a Zoid being edited.
    portrait_precache_attempted_hash = hash;
    const int written = write_portrait_png_from(hash, portrait_precache_texture);
    const char *log = SDL_getenv("ZOIDS_GARAGE_FX_LOG");
    if (log && !strcmp(log, "1")) {
        if (written)
            port_log("portrait-precache: wrote %016llx\n", hash);
        else
            port_log("portrait-precache: write-failed %016llx (%s)\n", hash, SDL_GetError());
    }
}

void replay_portrait_precache(const Frame *f, GfxCmd *cmd)
{
    portrait_precache_rendered = 0;
    if (!f->portrait_precache_valid || !f->portrait_precache_hash ||
        f->portrait_precache_hash == portrait_precache_attempted_hash ||
        port_portrait_cache_exists(f->portrait_precache_hash))
        return;
    portrait_precache_rendered = replay_portrait_target(f, cmd, portrait_precache_texture, portrait_precache_depth, 2,
                           f->portrait_precache_first, f->portrait_precache_end);
}

