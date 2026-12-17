#include "gfx_render_internal.h"
#include "gfx_bloom_internal.h"
#include "gfx_device_internal.h"
#include "gfx_draw_internal.h"
#include "gfx_dust_internal.h"
#include "gfx_options_internal.h"
#include "gfx_particles_internal.h"
#include "gfx_post_internal.h"
#include "gfx_present_internal.h"
#include "gfx_record_internal.h"
#include "gfx_replay_internal.h"
#include "gfx_upscale_internal.h"

#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "config_file.h"
#include "port_ui_game.h"
#include "port_debug_menu_bridge.h"
#include "vk/vk_fsr.h"
#include "vk/vk_dlss.h"
#include "vk/vk_upscale.h"
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
#include "port_debug_menu_bridge.h"
#endif

/* ---- FARM world reuse ---------------------------------------------------------------
   ZOIDS_FARM_REUSE=1 reuses only the 3D world result (world pass, shadows, environment
   cube and world post-processing) when the presentation repeats the same source frame.
   The HUD, 2D layer and ImGui underlay are still recorded every presentation. Store the
   world copy before the overlay so the dynamic parts are never part of the cached image. */
typedef struct FarmReuseCache {
    int valid;
    const Frame *frame;
    long serial;
    int render_flags, ui_mark, fade_generation;
    unsigned split;
    unsigned disp_w, disp_h, efb_w, efb_h;
    float efb_scale, disp_scale, widen;
    unsigned long long settings;
} FarmReuseCache;

static GfxTexture *farm_world_cache;
static unsigned farm_world_cache_w, farm_world_cache_h;
static FarmReuseCache farm_cache;

int farm_reuse_enabled(void)
{
    static int initialized, enabled;
    if (!initialized) {
        const char *value = SDL_getenv("ZOIDS_FARM_REUSE");
        enabled = value && !strcmp(value, "1");
        initialized = 1;
    }
    return enabled;
}

int farm_compare_enabled(void)
{
    static int initialized, enabled;
    if (!initialized) {
        const char *value = SDL_getenv("ZOIDS_FARM_COMPARE");
        enabled = value && !strcmp(value, "1");
        initialized = 1;
    }
    return enabled;
}

static int farm_cache_enabled(void)
{
    return farm_reuse_enabled() || farm_compare_enabled();
}

int farm_render_flags(void)
{
#ifdef ENABLE_DEBUG_MENU
    return port_dbg_menu_get_render_flags();
#else
    return 0;
#endif
}

static unsigned long long farm_hash_add(unsigned long long h, unsigned long long v)
{
    h ^= v;
    h *= 1099511628211ull;
    return h;
}

static unsigned long long farm_hash_float(unsigned long long h, float v)
{
    Uint32 bits;
    memcpy(&bits, &v, sizeof bits);
    return farm_hash_add(h, bits);
}

static unsigned long long farm_settings_hash(void)
{
    unsigned long long h = 1469598103934665603ull;
    h = farm_hash_add(h, (unsigned)port_config_vk_fsr());
    h = farm_hash_add(h, (unsigned)port_config_upscaler());
    h = farm_hash_add(h, (unsigned)port_config_upscale_preset());
    h = farm_hash_add(h, (unsigned)port_config_anisotropy());
    h = farm_hash_add(h, (unsigned)port_config_gpu_tl());
    h = farm_hash_add(h, (unsigned)port_config_post_fx());
    h = farm_hash_add(h, (unsigned)port_config_volumetric_fog());
    h = farm_hash_add(h, (unsigned)port_config_volfog_steps());
    h = farm_hash_add(h, (unsigned)port_config_volfog_temporal_steps());
    h = farm_hash_add(h, (unsigned)port_config_volfog_temporal());
    h = farm_hash_add(h, (unsigned)port_config_volfog_divisor());
    h = farm_hash_add(h, (unsigned)port_config_gtao());
    h = farm_hash_float(h, ssgi_strength());
    h = farm_hash_float(h, port_dbg_menu_get_ambient_light());
    h = farm_hash_add(h, post_lighting_key());
    h = farm_hash_add(h, (unsigned)port_config_env_cubemap());
    h = farm_hash_add(h, (unsigned)port_config_env_cubemap_size());
    h = farm_hash_add(h, (unsigned)port_config_procedural_sky());
    h = farm_hash_add(h, (unsigned)port_config_shadow_map_size());
    h = farm_hash_add(h, (unsigned)port_config_csm_stagger());
    h = farm_hash_add(h, (unsigned)port_config_garage_fx());
    h = farm_hash_add(h, (unsigned)port_config_interpolate());
    h = farm_hash_float(h, port_config_render_scale());
    h = farm_hash_float(h, port_config_aspect());
    h = farm_hash_float(h, port_config_shadow_bias());
    h = farm_hash_float(h, port_config_shadow_slope_bias());
    h = farm_hash_float(h, port_config_csm_distance());
    h = farm_hash_float(h, port_config_csm_lambda());
#ifdef ENABLE_DEBUG_MENU
    PortDbgSkyConfig sky = {0};
    float hd_sun[3] = {0}, hd_radius = 0.0f, paint[PORT_DBG_PAINT_TUNE_COUNT] = {0};
    int hd_intensity = 0, hd_weapons = 0;
    port_dbg_menu_get_sky_config(&sky);
    port_dbg_menu_get_hd_shadow_params(hd_sun, &hd_radius, &hd_intensity, &hd_weapons);
    port_dbg_menu_get_paint_tune(paint);
    h = farm_hash_add(h, (unsigned)port_dbg_menu_get_render_flags());
    h = farm_hash_add(h, (unsigned)port_dbg_menu_is_open());
    h = farm_hash_add(h, (unsigned)port_dbg_menu_is_freecam_active());
    h = farm_hash_add(h, (unsigned)port_dbg_menu_is_overlay_active());
    h = farm_hash_add(h, (unsigned)port_dbg_menu_get_post_view());
    h = farm_hash_add(h, (unsigned)port_dbg_menu_get_gtao());
    h = farm_hash_add(h, (unsigned)port_dbg_menu_get_volumetric_fog());
    h = farm_hash_add(h, (unsigned)port_dbg_menu_get_split_weapons());
    h = farm_hash_add(h, (unsigned)port_dbg_menu_get_env_cubemap());
    h = farm_hash_add(h, (unsigned)port_dbg_menu_get_shadow_mode());
    h = farm_hash_float(h, port_dbg_menu_get_ao_strength());
    h = farm_hash_float(h, port_dbg_menu_get_ao_radius());
    h = farm_hash_float(h, port_dbg_menu_get_fog_density());
    h = farm_hash_float(h, port_dbg_menu_get_fog_height_falloff());
    h = farm_hash_float(h, port_dbg_menu_get_rain_override());
    h = farm_hash_float(h, port_dbg_menu_get_snow_override());
    h = farm_hash_float(h, port_dbg_menu_get_shadow_softness());
    h = farm_hash_float(h, hd_sun[0]);
    h = farm_hash_float(h, hd_sun[1]);
    h = farm_hash_float(h, hd_sun[2]);
    h = farm_hash_float(h, hd_radius);
    h = farm_hash_add(h, (unsigned)hd_intensity);
    h = farm_hash_add(h, (unsigned)hd_weapons);
    h = farm_hash_add(h, (unsigned)sky.enabled);
    h = farm_hash_add(h, (unsigned)sky.preset);
    h = farm_hash_add(h, (unsigned)sky.custom_sun);
    h = farm_hash_add(h, (unsigned)sky.sync_lighting);
    h = farm_hash_add(h, (unsigned)sky.shadow_mode);
    h = farm_hash_add(h, (unsigned)sky.shadow_weapons);
    h = farm_hash_add(h, (unsigned)sky.dynamic_weather);
    h = farm_hash_float(h, sky.sun_elev_deg);
    h = farm_hash_float(h, sky.sun_azim_deg);
    h = farm_hash_float(h, sky.cloud_coverage);
    h = farm_hash_float(h, sky.cloud_speed);
    h = farm_hash_float(h, sky.haze_strength);
    h = farm_hash_float(h, sky.star_strength);
    h = farm_hash_float(h, sky.fog_blend);
    h = farm_hash_float(h, sky.light_strength);
    h = farm_hash_float(h, sky.shadow_radius);
    h = farm_hash_float(h, sky.shadow_darkness);
    h = farm_hash_float(h, sky.weather_period);
    h = farm_hash_float(h, sky.shadow_softness);
    for (unsigned i = 0; i < PORT_DBG_PAINT_TUNE_COUNT; ++i)
        h = farm_hash_float(h, paint[i]);
#endif
    return h;
}

static int ensure_farm_world_cache(void)
{
    if (farm_world_cache && farm_world_cache_w == DISP_W && farm_world_cache_h == DISP_SHOWN_H)
        return 1;
    if (!gpu)
        return 0;
    GfxTextureCreateInfo info = {
        .type = SDL_GPU_TEXTURETYPE_2D, .num_levels = 1, .layer_count_or_depth = 1,
        .width = DISP_W, .height = DISP_SHOWN_H, .format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM,
        .usage = SDL_GPU_TEXTUREUSAGE_SAMPLER | SDL_GPU_TEXTUREUSAGE_COLOR_TARGET
    };
    GfxTexture *texture = gfx_gpu_create_texture_info(gpu, &info);
    if (!texture)
        return 0;
    if (farm_world_cache)
        gfx_gpu_release_texture(gpu, farm_world_cache);
    farm_world_cache = texture;
    farm_world_cache_w = DISP_W;
    farm_world_cache_h = DISP_SHOWN_H;
    farm_cache.valid = 0;
    return 1;
}

int farm_cache_matches(const Frame *f, int render_flags)
{
    if (!farm_cache.valid || !f || farm_cache.frame != f || farm_cache.serial != f->serial)
        return 0;
    if (farm_cache.render_flags != render_flags ||
        farm_cache.ui_mark != f->ui_mark ||
        farm_cache.fade_generation != f->scene_fade_generation)
        return 0;
    if (farm_cache.disp_w != DISP_W || farm_cache.disp_h != DISP_SHOWN_H ||
        farm_cache.efb_w != EFB_W || farm_cache.efb_h != EFB_SHOWN_H ||
        farm_cache.efb_scale != EFB_SCALE || farm_cache.disp_scale != DISP_SCALE ||
        farm_cache.widen != widen)
        return 0;
    return farm_cache.settings == farm_settings_hash();
}

/* Record everything after the world result. Both the normal frame and a reused world
   call this, so HUD, 2D, ImGui and the scene fade stay per-presentation. */
static void render_frame_overlay(Frame *f, float alpha, GfxCmd *cmd, unsigned split,
                                 unsigned text, const char **underlay_path)
{
    const unsigned n = f->nbatches;
    GfxColorTarget color = {0};
    color.texture = gfx_gpu_sdl_texture(disp);
    color.load_op = SDL_GPU_LOADOP_LOAD;
    GfxDepthTarget depth = {0};
    depth.texture = gfx_gpu_sdl_texture(disp_depth);
    if (f->post_camera_stage == PORT_STAGE_CREDITS)
        depth.clear_depth = 1.0f; /* The original perspective staff roll tests LEQUAL. */
    depth.load_op = SDL_GPU_LOADOP_CLEAR; /* 2D depth tests against its own draws only */
    depth.store_op = SDL_GPU_STOREOP_STORE;
    GfxPass *pass;
    if (split < n || f->ui_mark >= 0 || text < f->ntext) {
        unsigned mark = f->ui_mark < 0 ? n : SDL_clamp((unsigned)f->ui_mark, split, n);
        pass = gfx_gpu_begin_render(cmd, &color, 1, &depth);
        unsigned text_end = f->ui_mark >= 0 && (unsigned)f->ui_mark >= split
                                ? f->ui_text_mark : f->ntext;
        draw_text_batches(cmd, &pass, &color, 1, &color, &depth, f, alpha, split, mark,
                          &text, text_end, DISP_W, DISP_H, DISP_SHOWN_H, DISP_SCALE, 0);
        gfx_gpu_end_render(pass);
        if (f->ui_mark >= 0 && (unsigned)f->ui_mark >= split) {
            *underlay_path = "disp";
            PortUiTarget target = {disp, DISP_W, DISP_H, (DISP_W - px(DISP_SCALE, 640)) / 2,
                0, px(DISP_SCALE, 640), DISP_SHOWN_H, DISP_SHOWN_H};
            port_ui_underlay(cmd, &target);
        }
        if (mark < n || text < f->ntext) {
            depth.load_op = SDL_GPU_LOADOP_LOAD;
            pass = gfx_gpu_begin_render(cmd, &color, 1, &depth);
            draw_text_batches(cmd, &pass, &color, 1, &color, &depth, f, alpha, mark, n,
                              &text, f->ntext, DISP_W, DISP_H, DISP_SHOWN_H, DISP_SCALE, 0);
            gfx_gpu_end_render(pass);
        }
    }
    if (!*underlay_path) {
        PortUiTarget target = {disp, DISP_W, DISP_H, (DISP_W - px(DISP_SCALE, 640)) / 2,
            0, px(DISP_SCALE, 640), DISP_SHOWN_H, DISP_SHOWN_H};
        port_ui_underlay(cmd, &target);
        *underlay_path = "after";
    }
    /* Headless captures have no window foreground compositor. Apply the same
       black overlay here, after all game 2D, without changing EFB copy textures. */
    if (!threaded && scene_fade_pipe) {
        float a = port_scene_fade_alpha();
        if (a > 0) {
            GfxColorTarget fade_color = {0};
            fade_color.texture = gfx_gpu_sdl_texture(disp);
            fade_color.load_op = SDL_GPU_LOADOP_LOAD;
            fade_color.store_op = SDL_GPU_STOREOP_STORE;
            GfxPass *fade_pass = gfx_gpu_begin_render(cmd, &fade_color, 1, NULL);
            float rect[4] = {0, 0, 1, 1};
            unsigned uniform[8] = {0x100u, (unsigned)(a * 65535.f + .5f)};
            GfxTextureSamplerBinding tb = {efb, copy_near};
            gfx_gpu_push_vertex_uniform(cmd, 0, rect, sizeof rect);
            gfx_gpu_push_fragment_uniform(cmd, 0, uniform, sizeof uniform);
            gfx_gpu_bind_pipeline(fade_pass, scene_fade_pipe);
            gfx_gpu_bind_fragment_samplers(fade_pass, 0, &tb, 1);
            gfx_gpu_draw(fade_pass, 3, 1, 0, 0);
            gfx_gpu_end_render(fade_pass);
        }
    }
    if (f->scene_fade_generation)
        SDL_SetAtomicInt(&scene_fade_rendered, f->scene_fade_generation);
}

void render_frame_with_fsr(Frame *f, float alpha, GfxCmd *cmd, GfxTexture *hudless, PortFsrFrame *fg,
                                  unsigned hudless_w, unsigned hudless_h)
{
    const int garage_log = f->garage.active && garage_fx_log_enabled();
    const Uint64 garage_frame_start = garage_log ? SDL_GetPerformanceCounter() : 0;
    double garage_shadow_ms = 0, garage_env_ms = 0;
    unsigned garage_shadow_batches = 0, garage_env_replays = 0;
    if (f->garage.active)
        alpha = 1.0f;
    const char *underlay_path = NULL;
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
    const PortDbgRainFrame rain = f->rain;
    const PortGfxXform *rain_xform = NULL;
    int rain_frame_valid = f->rain_valid;
#endif
    GfxColorTarget colors[4] = {{0}};
    GfxColorTarget *color = &colors[0];
    color->texture = gfx_gpu_sdl_texture(efb);
    color->clear_color = (SDL_FColor){f->clear_rgba[0], f->clear_rgba[1], f->clear_rgba[2], f->clear_rgba[3]};
    color->store_op = SDL_GPU_STOREOP_STORE;
    colors[1].texture = gfx_gpu_sdl_texture(efb_velocity);
    colors[1].clear_color = (SDL_FColor){0, 0, 0, 0};
    colors[1].store_op = SDL_GPU_STOREOP_STORE;
    colors[2].texture = gfx_gpu_sdl_texture(efb_coverage);
    colors[2].clear_color = (SDL_FColor){0, 0, 0, 0};
    colors[2].store_op = SDL_GPU_STOREOP_STORE;
    colors[3].texture = gfx_gpu_sdl_texture(efb_effects);
    colors[3].clear_color.a = f->clear_rgba[3];
    colors[3].store_op = SDL_GPU_STOREOP_STORE;
    GfxDepthTarget depth = {0};
    depth.texture = gfx_gpu_sdl_texture(efb_depth);
    depth.clear_depth = 1.0f;
    depth.store_op = SDL_GPU_STOREOP_STORE;
    depth.stencil_load_op = SDL_GPU_LOADOP_DONT_CARE;
    depth.stencil_store_op = SDL_GPU_STOREOP_DONT_CARE;
    /* the EFB in segments, each ending in a copy; a copy that clears starts the next afresh */
    unsigned from = 0, split = f->split, n = f->nbatches, text=0;
    int clear_next = f->efb_clear;
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
    prepare_sky_cache(cmd, f);
#endif
    gfx_gpu_prof_begin(cmd, "env");
    if (garage_log) {
        Uint64 start = SDL_GetPerformanceCounter();
        long previous_serial = last_env_serial;
        replay_env_cube(f, cmd);
        garage_env_ms = (double)(SDL_GetPerformanceCounter() - start) * 1000.0 /
                        SDL_GetPerformanceFrequency();
        garage_env_replays = previous_serial != f->serial && last_env_serial == f->serial;
    } else {
        replay_env_cube(f, cmd);
    }
    gfx_gpu_prof_end(cmd);
    replay_portrait(f, cmd);
    replay_portrait_precache(f, cmd);
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
    unsigned usable_shadow_tiles;
    gfx_gpu_prof_begin(cmd, "shadow");
    if (garage_log) {
        Uint64 start = SDL_GetPerformanceCounter();
        long previous_serial = last_shadow_serial;
        usable_shadow_tiles = replay_shadow_atlas(f, cmd);
        garage_shadow_ms = (double)(SDL_GetPerformanceCounter() - start) * 1000.0 /
                           SDL_GetPerformanceFrequency();
        if (previous_serial != f->serial && last_shadow_serial == f->serial)
            garage_shadow_batches = f->nbatches;
    } else {
        usable_shadow_tiles = replay_shadow_atlas(f, cmd);
    }
    gfx_gpu_prof_end(cmd);
#endif
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
    unsigned sky_seg = ~0u;
    if (f->sky.active && sky_pipe) {
        int cflag = f->efb_clear;
        for (unsigned sk = 0; sk <= f->ncopies; sk++) {
            if (cflag)
                sky_seg = sk;
            if (sk < f->ncopies)
                cflag = f->copies[sk].clear;
        }
        if (sky_seg == ~0u)
            sky_seg = f->ncopies;
    }
#endif
    const int post_enabled = port_config_post_fx() && post_pipe && post_linear;
    if (!post_enabled && ssgi_result()) ssgi_reset();
    int view = 0, csm_visibility = 0;
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
    csm_visibility = usable_shadow_tiles != 0;
#endif
#ifdef ENABLE_DEBUG_MENU
    if (post_enabled)
        view = port_dbg_menu_get_post_view();
    if ((!efb_depth_sampleable && (view == 1 || (view >= 4 && view <= 7))) ||
        (!csm_visibility && (view == 3 || view == 4)))
        view = 0;
#endif
    /* Buffer views have no matching scene colors or motion history. Present
       them directly and reset temporal reconstruction when returning to Normal. */
    static int reset_history = 1;
    PortFsrFrame temporal = {.serial = f->serial};
    const int mode = port_config_upscaler();
    const int use_fsr = mode == PORT_UPSCALE_FSR;
    const int menu = port_menu_scene_active();
    const int clean_world = f->ui_mark < 0 || (unsigned)f->ui_mark >= split;
    const int upscale = !view && port_upscale_temporal(mode) && fog_recording_picture && clean_world &&
        get_temporal_inputs(f, &temporal) &&
        port_gfx_vk_upscale_ready(EFB_W, EFB_SHOWN_H, DISP_W, DISP_SHOWN_H) &&
        ensure_world_post_color() && ensure_upscale_targets(DISP_W, DISP_SHOWN_H) && ensure_temporal_targets();
    if (mode && fog_recording_picture && !upscale)
        reset_history = 1;
    float jitter_x = 0, jitter_y = 0;
    if (upscale) {
        static unsigned epoch;
        static int scene, garage, previous_menu;
        static float previous_ssgi, previous_ambient;
        static uint64_t previous_post_lighting;
        const float current_ssgi = ssgi_strength();
        const float current_ambient = port_dbg_menu_get_ambient_light();
        const uint64_t current_post_lighting = post_lighting_key();
        /* The title, garage and arena have independent camera histories. */
        temporal.reset = reset_history || epoch != f->fog_history_epoch || scene != f->scene_fade_generation ||
                         garage != f->garage.active || previous_menu != menu ||
                         previous_ssgi != current_ssgi || previous_ambient != current_ambient ||
                         previous_post_lighting != current_post_lighting;
        if (temporal.reset)
            port_log("upscale: temporal reset frame=%ld camera_epoch=%u scene=%d menu=%d garage=%d\n",
                     f->serial, f->fog_history_epoch, f->scene_fade_generation, menu, f->garage.active);
        epoch = f->fog_history_epoch;
        scene = f->scene_fade_generation;
        garage = f->garage.active;
        previous_menu = menu;
        previous_ssgi = current_ssgi;
        previous_ambient = current_ambient;
        previous_post_lighting = current_post_lighting;
        alpha = 1.f;
        unsigned phase_count = (unsigned)port_vk_upscale_jitter_phase_count(EFB_W, DISP_W);
        unsigned phase = (unsigned)f->serial % phase_count + 1;
        world_jitter_x = jitter_x = jitter_sample(phase, 2);
        world_jitter_y = jitter_y = jitter_sample(phase, 3);
    }
    GfxPass *pass;
    SunFrame solar = {0};
    const int saved_no_particles = debug_no_particles;
    if (port_dbg_int("prof_skip_fx"))
        debug_no_particles = 1;
    gfx_gpu_prof_begin(cmd, "world");
    for (unsigned k = 0; k <= f->ncopies; k++) {
        unsigned to = k < f->ncopies ? f->copies[k].at : split > from ? split : from;
        float segment_alpha = k < f->ncopies && f->copies[k].current_positions ? 1.0f : alpha;
        if (to > n)
            to = n;
        unsigned text_end = k<f->ncopies ? f->copies[k].text_at : text;
        if (k==f->ncopies)
            while (text_end<f->ntext && f->text_at[text_end]<to) ++text_end;
        color->load_op = colors[1].load_op = colors[2].load_op = colors[3].load_op = depth.load_op = clear_next ? SDL_GPU_LOADOP_CLEAR : SDL_GPU_LOADOP_LOAD;
        pass = gfx_gpu_begin_render(cmd, colors, SDL_arraysize(colors), &depth);
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
        if (k == sky_seg)
            draw_procedural_sky(cmd, pass, f, segment_alpha, -1, &solar);
#endif
        int efb_underlay = f->ui_mark >= 0 && (unsigned)f->ui_mark >= from &&
                           (unsigned)f->ui_mark < to && (unsigned)f->ui_mark < split;
        if (efb_underlay) {
            underlay_path = "efb";
            unsigned mark = (unsigned)f->ui_mark;
            draw_world_text_batches(cmd,&pass,colors,SDL_arraysize(colors),color,&depth,f,segment_alpha,from,mark,&text,
                              SDL_min(text_end,f->ui_text_mark),EFB_W,EFB_H,EFB_SHOWN_H,EFB_SCALE,1);
            gfx_gpu_end_render(pass);
            PortUiTarget target = {efb, EFB_W, EFB_H,
                (EFB_W - px(EFB_SCALE, 640)) / 2, 0, px(EFB_SCALE, 640), EFB_SHOWN_H, EFB_SHOWN_H};
            port_ui_underlay(cmd, &target);
            color->load_op = colors[1].load_op = colors[2].load_op = colors[3].load_op = depth.load_op = SDL_GPU_LOADOP_LOAD;
            pass = gfx_gpu_begin_render(cmd, colors, SDL_arraysize(colors), &depth);
            draw_world_text_batches(cmd,&pass,colors,SDL_arraysize(colors),color,&depth,f,segment_alpha,mark,to,&text,text_end,
                              EFB_W,EFB_H,EFB_SHOWN_H,EFB_SCALE,1);
        } else
            draw_world_text_batches(cmd,&pass,colors,SDL_arraysize(colors),color,&depth,f,segment_alpha,from,to,&text,text_end,
                              EFB_W,EFB_H,EFB_SHOWN_H,EFB_SCALE,1);
        gfx_gpu_end_render(pass);
        if (k < f->ncopies) {
#ifdef ENABLE_DEBUG_MENU
            if (profile_gx_audit && f->serial % 60 == 0) {
                const Copy *copy = &f->copies[k];
                port_log("gx-efb-event: serial=%ld fmt=%u src=%.4f,%.4f,%.4f,%.4f dst=%ux%u "
                         "target=%d clear=%d box=%d\n", f->serial, copy->fmt,
                         copy->rect[0], copy->rect[1], copy->rect[2], copy->rect[3],
                         copy->w, copy->h, copy->dst != NULL, copy->clear, copy->box);
            }
#endif
            run_copy((GfxCmd *)cmd, &f->copies[k]);
            clear_next = f->copies[k].clear;
        }
        from = to;
    }
    gfx_gpu_prof_end(cmd);
    debug_no_particles = saved_no_particles;
    particle_half_frame_tick();
    world_jitter_x = world_jitter_y = 0;
    if (split < from) /* 2D drawn before the last copy went into the EFB with it */
        split = from;


    if (debug_velocity_enabled() && ensure_debug_velocity()) {
        gfx_gpu_prof_begin(cmd, "velocity_debug");
        draw_debug_velocity(cmd);
        gfx_gpu_prof_end(cmd);
    }

    /* Reconstruct position and shadow derivatives on the same pixel grid as
       EFB depth before temporal reconstruction. */
    const int fxaa = mode == PORT_UPSCALE_FXAA && !view && clean_world && split && fxaa_pipe;
    const int world_post = upscale || (post_enabled &&
        (fxaa || EFB_W != DISP_W || EFB_SHOWN_H != DISP_SHOWN_H) && ensure_world_post_color());
    GfxBlitInfo bi = {0};
    bi.source.texture = gfx_gpu_sdl_texture(efb);
    bi.source.w = EFB_W;
    bi.source.h = EFB_SHOWN_H;
    bi.destination.texture = gfx_gpu_sdl_texture(world_post ? world_post_color : disp);
    bi.destination.w = world_post ? EFB_W : DISP_W;
    bi.destination.h = world_post ? EFB_SHOWN_H : DISP_SHOWN_H;
    bi.load_op = SDL_GPU_LOADOP_DONT_CARE;
    bi.filter = SDL_GPU_FILTER_LINEAR;
    if (post_enabled) {
        float rect[4] = {0, 0, 1, (float)EFB_SHOWN_H / EFB_H};
        if (view == 3)
            rect[3] = 1.0f; /* the atlas has no EFB overscan rows */
        /* std140: each slot group of four floats matches a vec4 in post.frag. */
        float post_uniform[POST_FLOATS] = {0};
        post_uniform[0]=rect[0]; post_uniform[1]=rect[1];
        post_uniform[2]=rect[2]; post_uniform[3]=rect[3];
        post_uniform[POST_VIEW]=(float)view;
        post_uniform[5]=(float)(efb_depth_sampleable && csm_visibility);
        post_uniform[11]=port_config_shadow_slope_bias();
        if (port_menu_scene_active()) {
            const char *soft = getenv("ZOIDS_SCENE_SHADOW_SOFT");
            const char *strength = getenv("ZOIDS_SCENE_SHADOW_STRENGTH");
            char *end;
            float s = 6.0f, k = 0.65f;
            if (soft && *soft) { float v=strtof(soft,&end); if(end!=soft && !*end && isfinite(v)) s=fmaxf(0.0f,fminf(v,32.0f)); }
            if (strength && *strength) { float v=strtof(strength,&end); if(end!=strength && !*end && isfinite(v)) k=fmaxf(0.0f,fminf(v,1.0f)); }
            post_uniform[POST_SCENE_SHADOW]=s;
            post_uniform[POST_SCENE_SHADOW+1]=k;
            post_uniform[POST_SCENE_SHADOW+2]=1.0f;
        }
        int ao_camera_valid = f->fog_camera_valid;
        int ao_enabled = port_config_gtao();
        float ao_strength = 1.0f, ao_radius = 3.0f;
#ifdef ENABLE_DEBUG_MENU
        ao_enabled = port_dbg_menu_get_gtao();
        ao_strength = port_dbg_menu_get_ao_strength();
        ao_radius = port_dbg_menu_get_ao_radius();
        if (f->fog_camera_valid) {
            post_inv_view(post_uniform+20, f->fog_inv_view, f->fog_inv_view_prev, f->has_fog_prev, alpha);
            post_projection(post_uniform, rain.projection, rain.viewport, widen);
        }
#else
        if (f->fog_camera_valid) {
            post_inv_view(post_uniform+20, f->fog_inv_view, f->fog_inv_view_prev, f->has_fog_prev, alpha);
            post_projection(post_uniform, f->post_projection, f->post_viewport, widen);
        }
#endif
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
        ao_camera_valid |= f->csm.active;
        if (f->csm.active) {
            memcpy(post_uniform+12, f->csm.split, sizeof(float)*4);
            post_uniform[16]=f->csm.split[4];
            post_inv_view(post_uniform+20, f->csm.inv_view, f->csm_prev.inv_view, f->has_csm_prev, alpha);
            post_projection(post_uniform, f->csm.gx_projection, f->csm.gx_viewport, f->csm.widen);
            post_uniform[47]=f->csm.darkness;
            post_uniform[10] = (float)usable_shadow_tiles;
            for (int c = 0; c < PORT_CSM_CASCADES; ++c)
                if (atlas_valid_mask & (1u << c))
                    memcpy(post_uniform+48+c*16, atlas_tile_clip[c], sizeof atlas_tile_clip[c]);
            if (f->csm.garage) {
                memcpy(post_uniform+17, f->csm.garage_floor, sizeof f->csm.garage_floor);
                post_uniform[POST_SCENE_SHADOW+3] = 1.0f;
            }
        }
#endif
        if (f->garage.active) {
            ao_camera_valid = f->garage.valid && f->garage.depth_valid;
            if (ao_camera_valid)
                post_projection(post_uniform, f->garage.projection, f->garage.viewport, f->garage.widen);
        }
        const float *projection = post_uniform + POST_PROJECTION, *viewport = post_uniform + POST_VIEWPORT;
        if (ao_enabled && ao_strength > 0.0f && efb_depth_sampleable && ao_camera_valid &&
            (view == 0 || view == 7) &&
            projection[0] == 0.0f && projection[1] != 0.0f && projection[3] != 0.0f &&
            viewport[2] > 0.0f && viewport[3] > 0.0f && viewport[5] > viewport[4]) {
            post_uniform[POST_AO_STRENGTH] = ao_strength;
            post_uniform[POST_AO_RADIUS] = ao_radius;
        }
        post_uniform[112] = f->fog[0];
        post_uniform[113] = f->fog[1];
        {
            /* Sky cloud shadow in the fog: the same layer, wind and coverage the
               sky bake used this frame (post.frag fog_cloud_*).
               High or Ultra. This is ordinary fog lighting; screen-space
               shafts use their own cloud/terrain mask.
               ZOIDS_FOG_CLOUD_SHADOW=0 is the A/B switch. */
            static int cloud_shadow_on = -1;
            if (cloud_shadow_on < 0) {
                const char *s = getenv("ZOIDS_FOG_CLOUD_SHADOW");
                cloud_shadow_on = !(s && s[0] == '0' && s[1] == '\0');
            }
            const int cloud_shadow = cloud_shadow_on && port_config_cloud_quality() >= 2 &&
                fogcloud_serial == f->serial && fogcloud_coverage > 0.01f;
            post_uniform[POST_FOG_CLOUD_LAYER] = fogcloud_base_h;
            post_uniform[POST_FOG_CLOUD_LAYER + 1] = fogcloud_top_h;
            post_uniform[POST_FOG_CLOUD_LAYER + 2] = fogcloud_coverage;
            post_uniform[POST_FOG_CLOUD_LAYER + 3] = fogcloud_scale;
            post_uniform[POST_FOG_CLOUD] = fogcloud_wind_x;
            post_uniform[POST_FOG_CLOUD + 1] = fogcloud_wind_z;
            post_uniform[POST_FOG_CLOUD + 2] = (float)cloud_shadow;
            post_uniform[POST_FOG_CLOUD + 3] = fogcloud_radius;
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
            /* Only the battle camera has world-space receivers for this sky. */
            if (cloud_shadow && !view && f->sky.active && !f->garage.active &&
                ao_camera_valid && efb_depth_sampleable &&
                fog_noise && fog_noise_sampler)
                post_uniform[POST_CLOUD_SHADE] = 0.28f * SDL_clamp(f->sky.ubo.sun_dir[3], 0.f, 1.f) *
                    SDL_clamp(f->sky.ubo.sun_dir[1] * 2.f, 0.f, 1.f);
#endif
        }
        post_uniform[114] = (float)(f->fog_misc[2] & 7u);
        post_uniform[POST_FOG_DENSITY] = f->volfog_density;
        unsigned fc=f->fog_misc[3];
        post_uniform[116]=(float)(fc&255u)/255.0f;
        post_uniform[117]=(float)((fc>>8)&255u)/255.0f;
        post_uniform[118]=(float)((fc>>16)&255u)/255.0f;
        post_uniform[119]=1.0f;
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
        if (f->sky.active) {
            int preset = f->sky.resolved_preset;
            if (f->sky.ubo.zi[1] > 0.0f) {
                // Match the horizon hue while preserving the authored fog luminance.
                const float *tint = f->sky.ubo.horizon_col;
                float luma = 0.299f * post_uniform[116] + 0.587f * post_uniform[117] + 0.114f * post_uniform[118];
                float scale = luma / SDL_max(0.299f * tint[0] + 0.587f * tint[1] + 0.114f * tint[2], 0.001f);
                for (int c = 0; c < 3; ++c)
                    post_uniform[116+c] = tint[c] * scale;
            }
            post_uniform[POST_SKY_STYLE] = f->sky.ubo.zi[0];
            if (!view && !f->garage.active && !port_menu_scene_active())
                post_uniform[POST_SKY_STYLE] = SDL_max(post_uniform[POST_SKY_STYLE], 0.6f);
            /* Dunes and Desert Hill only. Use the camera and weather from this
               world frame, never the title backdrop that also uses stage 26. */
            if ((f->sky.stage_id == 26 || f->sky.stage_id == 5) &&
                (preset == PORT_DBG_SKY_DESERT || preset == PORT_DBG_SKY_CLEAR_DAY) &&
                !view && !f->garage.active && !port_menu_scene_active() &&
                efb_depth_sampleable && ao_camera_valid && fog_noise && fog_noise_sampler &&
                !port_dbg_int("heat_haze_off")) {
                post_uniform[POST_HEAT_HAZE] = SDL_clamp(f->sky.ubo.sun_dir[3], 0.0f, 1.0f);
            }
            if (preset == PORT_DBG_SKY_SUNSET || preset == PORT_DBG_SKY_DESERT_DUSK)
                post_uniform[119] = 0.72f;
        }
#endif
        post_uniform[128]=f->fog_wind_time;
        post_uniform[129]=(float)f->serial;
        post_uniform[130]=(float)port_config_volfog_steps();
        memcpy(post_uniform+132, f->fog_sun_dir, sizeof f->fog_sun_dir);
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
        if (f->csm.garage)
            memcpy(post_uniform+132, f->csm.garage_light, sizeof f->csm.garage_light);
#endif
        post_uniform[135]=(float)csm_visibility;
        memcpy(post_uniform+136, f->fog_sun_color, sizeof f->fog_sun_color);
#ifdef ENABLE_DEBUG_MENU
        post_uniform[123]=port_dbg_menu_get_fog_height_falloff();
#endif
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
        if (rain_frame_valid)
            post_uniform[122]=rain.ground_y;
        if (efb_depth_sampleable && (f->fog_camera_valid || f->csm.active))
            post_uniform[8] = SDL_max(rain.intensity, rain.snow * 0.5f);
#endif
        {
            /* Dust needs a ground height. The rain frame's target y is the
               value the rain code uses; without it (debug menu off) the shader
               gets the camera eye y minus 30 (see dust_fill_post). */
            int dust_ground_valid = 0;
            float dust_ground = 0.0f;
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
            if (rain_frame_valid) {
                dust_ground = rain.ground_y;
                dust_ground_valid = 1;
            }
#endif
            dust_fill_post(f, post_uniform, dust_ground_valid, dust_ground);
        }
        /* .w of the dust_kick slot is free: tells post.frag that the coverage
           target carries the particle fog distance (G/B) and it may use it. */
        post_uniform[POST_DUST_KICK + 3] = particle_fog_on() ? 1.0f : 0.0f;
        if (surface_compare_mode >= 0) {
            post_uniform[POST_VIEW] = surface_compare_mode == 3 ? 7.0f : 0.0f;
            if (surface_compare_mode == 0) post_uniform[POST_AO_STRENGTH] = 0.0f;
            if (surface_compare_mode == 2) post_uniform[9] = 1.0f; /* old unmasked resolve */
            if (surface_compare_mode == 4) post_uniform[5] = 0.0f; /* CSM receivers off */
        }
        post_uniform[POST_LOCAL_LIGHTS] = port_config_local_lights();
        if (efb_depth_sampleable && f->focus_distance > 0.0f && !view) {
            post_projection(post_uniform, f->post_projection, f->post_viewport, widen);
            post_uniform[POST_LOCAL_LIGHTS+1] = f->focus_distance;
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
            if (f->sky.active) post_uniform[POST_LOCAL_LIGHTS+2] = f->sky.ubo.lightning[0];
#endif
        }
        if (f->fog_camera_valid && f->blasts[0][3] > 0.0f) {
            for (int i = 0; i < BLAST_LIMIT && f->blasts[i][3] > 0.0f; ++i) {
                float *blast = post_uniform + POST_BLAST + i*4;
                memcpy(blast, f->blasts[i], 4*sizeof(float));
                blast[3] = fmaxf(0.001f, blast[3] - (1.0f-alpha)/60.0f);
            }
        }
        if (f->fog_camera_valid && f->zoid_ground.wrecks[0][3] > 0.0f)
            memcpy(post_uniform + POST_WRECKS, f->zoid_ground.wrecks, sizeof f->zoid_ground.wrecks);
        FogHistoryKey fog_key = {0};
        fog_key.epoch = f->fog_history_epoch;
        fog_key.scene = f->scene_fade_generation;
        fog_key.interpolate = port_config_interpolate();
        fog_key.serial = f->serial;
#ifdef ENABLE_DEBUG_MENU
        fog_key.stage = f->rain.stage_id;
        if (f->csm.active) {
            fog_key.source = 1;
            fog_key.generation = f->csm.generation;
        } else if (f->fog_camera_valid) {
            fog_key.source = 2;
        }
#endif
        draw_post(cmd, f, post_uniform, &fog_key, world_post, &solar);
    } else if (!fxaa || !draw_fxaa(cmd, efb, EFB_H)) {
        gfx_gpu_blit(cmd, &bi);
    }

    /* The EFB includes GameCube overscan rows. Both SDKs need depth and
       motion textures that describe the same visible grid as world color. */
    int fg_ready = !view && hudless && fg && !underlay_path && get_temporal_inputs(f, fg);
    PortFsrFrame *inputs = upscale ? &temporal : fg_ready ? fg : NULL;
    int inputs_ready = inputs && ensure_temporal_targets() &&
        port_gfx_vk_crop_temporal_inputs(cmd, inputs, upscale_depth, upscale_velocity);
    int reconstructed = 0;
    if (upscale && inputs_ready) {
        static int reactive_logged;
        if (use_fsr && !reactive_logged) {
            port_log("upscale: FSR reactive mask %s\n", fsr_reactive_enabled()
                ? "from the coverage target (R8, internal resolution)"
                : "disabled by ZOIDS_FSR_REACTIVE=0");
            reactive_logged = 1;
        }
        GfxTexture *reactive = NULL;
        if (use_fsr && fsr_reactive_enabled() &&
            reactive_pipe && efb_coverage && copy_near && ensure_reactive_mask()) {
            if (reactive_serial != temporal.serial) {
                gfx_gpu_prof_begin(cmd, "reactive");
                draw_reactive_mask(cmd);
                gfx_gpu_prof_end(cmd);
                reactive_serial = temporal.serial;
                if (debug_reactive_enabled() && ensure_debug_reactive())
                    draw_debug_reactive(cmd);
            }
            reactive = reactive_mask;
        }
        gfx_gpu_prof_begin(cmd, "upscale");
        reconstructed = port_gfx_vk_upscale(cmd, &temporal, world_post_color,
                                            upscale_result, reactive, jitter_x, jitter_y);
        if (reconstructed)
            reset_history = 0;
        gfx_gpu_prof_end(cmd);
    }
    if (world_post && !(fxaa && draw_fxaa(cmd, world_post_color, EFB_SHOWN_H))) {
        gfx_gpu_prof_begin(cmd, "world_copy");
        bi.source.texture = gfx_gpu_sdl_texture(reconstructed ? upscale_result : world_post_color);
        bi.source.w = reconstructed ? DISP_W : EFB_W;
        bi.source.h = reconstructed ? DISP_SHOWN_H : EFB_SHOWN_H;
        bi.destination.texture = gfx_gpu_sdl_texture(disp);
        bi.destination.w = DISP_W;
        bi.destination.h = DISP_SHOWN_H;
        gfx_gpu_blit(cmd, &bi);
        gfx_gpu_prof_end(cmd);
    }

#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
    /* Composite after AO, grading and reconstruction, before HUD and frame generation. */
    if (!view && efb_depth_sampleable && rain_pipe && rain_sampler && rain_frame_valid &&
        (rain.intensity >= 0.01f || rain.snow >= 0.01f || f->drift.count)) {
        gfx_gpu_prof_begin(cmd, "weather");
        for (unsigned i = 0; i < SDL_min(split, f->nbatches); ++i) {
            const Batch *b = &f->batches[i];
            if (!batch_is_capture(b) && b->layer == PORT_GFX_LAYER_WORLD &&
                b->raw && b->xform < f->nxforms)
                rain_xform = &f->xforms[b->xform];
        }
        if (rain_xform) {
            GfxColorTarget target = {0};
            target.texture = gfx_gpu_sdl_texture(disp);
            target.load_op = SDL_GPU_LOADOP_LOAD;
            target.store_op = SDL_GPU_STOREOP_STORE;
            GfxPass *rain_pass = gfx_gpu_begin_render(cmd, &target, 1, NULL);
            if (rain_pass) {
                gfx_draw_weather(f, cmd, rain_pass, rain_xform, alpha);
                gfx_gpu_end_render(rain_pass);
            }
        }
        gfx_gpu_prof_end(cmd);
    }
#endif

    if (fg_ready && inputs_ready) {
        fg->depth = inputs->depth;
        fg->velocity = inputs->velocity;
        fg->jitter_x = jitter_x;
        fg->jitter_y = jitter_y;
        gfx_gpu_prof_begin(cmd, "hudless");
        present_disp(cmd, hudless, hudless_w, hudless_h, 1);
        gfx_gpu_prof_end(cmd);
    } else if (fg_ready) {
        fg->depth = fg->velocity = NULL;
    }

    /* The world result ends here. Keep it before any per-presentation UI so a
       repeated presentation can reuse it and still record a fresh HUD. */
    if (farm_cache_enabled() && f->garage.active &&
        !(f->ui_mark >= 0 && (unsigned)f->ui_mark < split) &&
        ensure_farm_world_cache()) {
        GfxBlitInfo cache_blit = {0};
        cache_blit.source.texture = gfx_gpu_sdl_texture(disp);
        cache_blit.source.w = DISP_W;
        cache_blit.source.h = DISP_SHOWN_H;
        cache_blit.destination.texture = gfx_gpu_sdl_texture(farm_world_cache);
        cache_blit.destination.w = DISP_W;
        cache_blit.destination.h = DISP_SHOWN_H;
        cache_blit.load_op = SDL_GPU_LOADOP_DONT_CARE;
        cache_blit.filter = SDL_GPU_FILTER_NEAREST;
        gfx_gpu_blit(cmd, &cache_blit);
        farm_cache = (FarmReuseCache){
            .valid = 1,
            .frame = f,
            .serial = f->serial,
            .render_flags = farm_render_flags(),
            .ui_mark = f->ui_mark,
            .fade_generation = f->scene_fade_generation,
            .split = split,
            .disp_w = DISP_W,
            .disp_h = DISP_SHOWN_H,
            .efb_w = EFB_W,
            .efb_h = EFB_SHOWN_H,
            .efb_scale = EFB_SCALE,
            .disp_scale = DISP_SCALE,
            .widen = widen,
            .settings = farm_settings_hash()
        };
    } else if (farm_cache_enabled()) {
        farm_cache.valid = 0;
    }

    gfx_gpu_prof_begin(cmd, "overlay");
    render_frame_overlay(f, alpha, cmd, split, text, &underlay_path);
    gfx_gpu_prof_end(cmd);
    if (port_dbg_int("marklog")) {
        static Uint64 last_log;
        Uint64 now = SDL_GetTicksNS();
        if (!last_log || now - last_log >= 1000000000ull) {
            last_log = now;
            port_log("gfx: mark=%d split=%u n=%u copies=%u path=%s\n",
                     f->ui_mark, f->split, f->nbatches, f->ncopies, underlay_path);
            int first = f->ui_mark - 3;
            if (first < 0)
                first = 0;
            for (int i = first; i < f->ui_mark + 3 && i < (int)f->nbatches; i++)
                port_log("gfx: batch %d layer=%u kind=%u\n", i,
                         f->batches[i].layer, f->batches[i].kind);
        }
    }
    garage_fx_log_frame(f, garage_frame_start, garage_shadow_ms, garage_env_ms,
                        garage_shadow_batches, garage_env_replays);
    draw_merge_frame_tick();
}

void render_frame(Frame *f, float alpha, GfxCmd *cmd)
{
    render_frame_with_fsr(f, alpha, cmd, NULL, NULL, 0, 0);
}

/* Reuse the cached world result and record a fresh overlay/HUD/fade on top. */
void render_reused_frame(Frame *f, GfxCmd *cmd)
{
    GfxBlitInfo blit = {0};
    blit.source.texture = gfx_gpu_sdl_texture(farm_world_cache);
    blit.source.w = DISP_W;
    blit.source.h = DISP_SHOWN_H;
    blit.destination.texture = gfx_gpu_sdl_texture(disp);
    blit.destination.w = DISP_W;
    blit.destination.h = DISP_SHOWN_H;
    blit.load_op = SDL_GPU_LOADOP_DONT_CARE;
    blit.filter = SDL_GPU_FILTER_NEAREST;
    gfx_gpu_blit(cmd, &blit);
    const unsigned split = farm_cache.split;
    unsigned text = 0;
    while (text < f->ntext && f->text_at[text] < split)
        ++text;
    const char *underlay_path = NULL;
    gfx_gpu_prof_begin(cmd, "overlay");
    render_frame_overlay(f, 1.0f, cmd, split, text, &underlay_path);
    gfx_gpu_prof_end(cmd);
}

