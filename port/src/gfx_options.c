#include "gfx_options_internal.h"
#include "render_options.h"
#include "gfx_bloom_internal.h"
#include "gfx_device_internal.h"
#include "gfx_particles_internal.h"
#include "gfx_post_internal.h"
#include "gfx_record_internal.h"
#include "gfx_replay_internal.h"
#include "gfx_upscale_internal.h"

#include <math.h>
#include <string.h>
#include <float.h>
#include "config_file.h"
#include "port_host.h"
#include "port_game.h"
#include "port_ui_game.h"
#include "vk/vk_dlss.h"
#include "vk/vk_upscale.h"

/* the world renders at EFB_SCALE (render_scale in zoids_pc.ini) times the GameCube's 640x480
   EFB, the 2D layer at DISP_SCALE. Widescreen makes both targets wider than 4:3 by `widen`:
   full-width perspective views of the world fill them (gx_geom.c squeezes their x), everything
   else draws into the 4:3 area in the middle. */
_Atomic float EFB_SCALE = 2, DISP_SCALE = 2; /* any scale: 2.25 is 1080 lines */
_Atomic float widen = 1.0f;
_Atomic unsigned EFB_W = 640 * 2, EFB_H = EFB_LINES * 2, EFB_SHOWN_H = 480 * 2;
_Atomic unsigned DISP_W = 640 * 2, DISP_SHOWN_H = 480 * 2;
_Atomic unsigned DISP_H = EFB_LINES * 2;

/* Generation tags travel with recorded frames; loading/old slots cannot release
   the black hold. The alpha clock is presentation-thread-only (also headless). */
static SDL_AtomicInt scene_fade_generation;
static SDL_AtomicInt battle_loading;
static _Atomic Uint64 battle_fade_start;
static const Uint64 loading_fade_ns = 250000000;
SDL_AtomicInt scene_fade_recorded, scene_fade_rendered;
void port_scene_fade_begin(void)
{
    SDL_SetAtomicInt(&scene_fade_recorded, 0);
    SDL_SetAtomicInt(&scene_fade_rendered, 0);
    SDL_AddAtomicInt(&scene_fade_generation, 1);
}
void port_battle_loading_begin(void)
{
    port_scene_fade_begin();
    port_battle_loading_update(PORT_LOAD_LOCAL);
}
void port_battle_loading_update(PortBattleLoad state)
{
    SDL_SetAtomicInt(&battle_loading, state);
}
PortBattleLoad port_battle_loading_state(void)
{
    if (SDL_GetAtomicInt(&scene_fade_rendered) == SDL_GetAtomicInt(&scene_fade_generation))
        return PORT_LOAD_HIDDEN;
    return (PortBattleLoad)SDL_GetAtomicInt(&battle_loading);
}
// Start darkening the loading screen only after both peers are ready.
// The first recorded arena frame then releases the regular scene fade.
int port_battle_fade_ready(void)
{
    const Uint64 now = SDL_GetTicksNS();
    if (!battle_fade_start)
        battle_fade_start = now;
    return now - battle_fade_start >= loading_fade_ns;
}
void port_battle_fade_end(void)
{
    port_battle_loading_update(PORT_LOAD_HIDDEN);
    battle_fade_start = 0;
}
void port_scene_fade_record(void)
{
    SDL_SetAtomicInt(&scene_fade_recorded, SDL_GetAtomicInt(&scene_fade_generation));
}
float port_scene_fade_alpha(void)
{
    static int generation;
    static Uint64 start;
    const Uint64 loading = battle_fade_start;
    int current = SDL_GetAtomicInt(&scene_fade_generation);
    if (!current || (!loading && (!port_menu_scene_active() || port_frame_is_loading()))) return 0;
    if (generation != current) {
        generation = current;
        start = 0;
    }
    Uint64 now = SDL_GetTicksNS();
    if (loading && now - loading < loading_fade_ns)
        return (float)(now - loading) / (float)loading_fade_ns;
    if (SDL_GetAtomicInt(&scene_fade_rendered) != current) return 1;
    if (!start) start = now;
    float alpha = 1.f - (float)((double)(now - start) / 600000000.0);
    return alpha > 0 ? alpha : 0;
}

float port_gfx_widen(void) { return widen; }

/* a target width in pixels for the picture's aspect, even */
unsigned px(float scale, unsigned n) { return (unsigned)(n * scale + 0.5f); }

unsigned wide_width(float scale, float aspect)
{
    unsigned w = (unsigned)(640.0f * scale * aspect * 0.75f + 1.0f) & ~1u;
    return w < px(scale, 640) ? px(scale, 640) : w;
}

/* Producer only publishes a request; it never acquires gfx_lock/menu lock
   in reverse order or waits for the presentation thread. */
static SDL_SpinLock options_lock;
static int options_pending;
static PortRenderOptions requested;
void port_gfx_request_options(PortRenderOptions options)
{
    SDL_LockSpinlock(&options_lock);
    requested = options;
    options_pending = 1;
    SDL_UnlockSpinlock(&options_lock);
}

/* Presentation owner, with gfx_lock, before recording any render passes.
   Texture release is deferred by the GPU API until submitted users complete.
   Allocate the entire replacement set before publishing any dimensions. */
static float desktop_layer_scale(void)
{
    const SDL_DisplayMode *desktop = SDL_GetDesktopDisplayMode(SDL_GetPrimaryDisplay());
    return desktop && desktop->h > 0 ? SDL_clamp(desktop->h / 480.f, 2.f, 8.f) : 2.f;
}

float display_layer_scale(float world_scale)
{
    return SDL_max(world_scale, 2.f);
}

static float upscale_preset_ratio(int preset)
{
    switch (preset) {
    case PORT_UPSCALE_PRESET_NATIVE: return 1.0f;
    case PORT_UPSCALE_PRESET_QUALITY: return 1.5f;
    case PORT_UPSCALE_PRESET_BALANCED: return 1.7f;
    case PORT_UPSCALE_PRESET_PERFORMANCE: return 2.0f;
    case PORT_UPSCALE_PRESET_ULTRA: return 3.0f;
    }
    return 0.0f;
}

static int upscale_preset_logged = -1;
static unsigned upscale_logged_world_w, upscale_logged_world_h;
static unsigned upscale_logged_output_w, upscale_logged_output_h;

/* Mip LOD bias for the 3D world while a temporal upscaler reconstructs it.
   The world is drawn at the internal (render) resolution and the display gets the
   reconstructed image. The hardware picks mip levels from the internal resolution's
   screen-space derivatives, so the world looks one mip blurrier than at native output.
   AMD and NVIDIA ask for bias = log2(render/display) (Quality 1280x720 -> 1920x1080 is
   -0.585, Balanced -0.79, Performance -1.0). Only mipmapped world draws use it; the
   2D/HUD layer is drawn at the display resolution and never does (see gfx_tex.c).
   ZOIDS_UPSCALE_LOD_BIAS=0 disables it for A/B captures. */
float port_gfx_upscale_lod_bias(void)
{
    static float logged = FLT_MAX;
    const char *off = SDL_getenv("ZOIDS_UPSCALE_LOD_BIAS");
    const int disabled = off && SDL_strcmp(off, "0") == 0;
    float bias = 0.0f;
    const int mode = port_config_upscaler();
    if (!disabled && port_upscale_temporal(mode) && EFB_W && EFB_W < DISP_W)
        bias = log2f((float)EFB_W / (float)DISP_W);
    if (bias != logged) {
        port_log("upscale: world LOD bias %.4f (render %ux%u, display %ux%u%s)\n", bias,
                 EFB_W, EFB_H, DISP_W, DISP_H,
                 disabled ? ", disabled by ZOIDS_UPSCALE_LOD_BIAS=0" : "");
        logged = bias;
    }
    return bias;
}

unsigned apply_upscale_preset(int mode, float aspect, float *world, float *output)
{
#ifdef __ANDROID__
    /* Separate 3D cost from the HUD. Leave the configured desktop scale
       intact so switching presets restores it without rewriting the ini. */
    if (port_config_android_profile()) {
        *world = 384.f / 480.f;
        *output = 720.f / 480.f;
        return wide_width(*world, aspect);
    }
#endif
    const int preset = port_config_upscale_preset();
    /* During a live switch the active mode still belongs to the previous frame. */
    if (!port_upscale_temporal(mode) || preset == PORT_UPSCALE_PRESET_CUSTOM) {
        if (port_upscale_temporal(mode)) *output = SDL_max(*output, desktop_layer_scale());
        upscale_preset_logged = -1;
        return wide_width(*world, aspect);
    }
    *output = desktop_layer_scale();
    *world = *output / upscale_preset_ratio(preset);
    const unsigned output_w = wide_width(*output, aspect), output_h = px(*output, 480);
    unsigned world_w = wide_width(*world, aspect), world_h = px(*world, 480);
    /* DLSS can require an exact input below the original 480 visible lines.
       Keep the driver's width instead of rounding it to an even EFB width. */
    if (mode == PORT_UPSCALE_DLSS)
        port_vk_dlss_optimal_size(preset, output_w, output_h, &world_w, &world_h);
    else if (mode == PORT_UPSCALE_XESS)
        port_gfx_vk_xess_optimal_size(preset, output_w, output_h, &world_w, &world_h);
    *world = world_h / 480.f;
    if (preset != upscale_preset_logged || world_w != upscale_logged_world_w ||
        world_h != upscale_logged_world_h || output_w != upscale_logged_output_w ||
        output_h != upscale_logged_output_h) {
        port_log("upscale: preset %s world %ux%u output %ux%u\n", port_config_upscale_preset_name(),
                 world_w, world_h, output_w, output_h);
        upscale_preset_logged = preset;
        upscale_logged_world_w = world_w; upscale_logged_world_h = world_h;
        upscale_logged_output_w = output_w; upscale_logged_output_h = output_h;
    }
    return world_w;
}

int apply_render_options(int mode)
{
    SDL_LockSpinlock(&options_lock);
    const int pending = options_pending;
    if (!pending && mode < 0) {
        SDL_UnlockSpinlock(&options_lock);
        return 1;
    }
    const PortRenderOptions options = requested;
    options_pending = 0;
    SDL_UnlockSpinlock(&options_lock);
    if (!gpu) return 0;
    float scale = pending ? options.scale : port_config_render_scale();
    float aspect = pending ? options.aspect : port_config_aspect();
    const int atlas = pending ? options.atlas : shadow_atlas_size;
    const int clouds = pending ? options.cloud_quality : port_config_cloud_quality();
    const int divisor = pending ? options.fog_divisor : port_config_volfog_divisor();
    if (scale <= 0 || aspect <= 0) {
        const SDL_DisplayMode *m = SDL_GetDesktopDisplayMode(SDL_GetPrimaryDisplay());
        if (scale <= 0) scale = m && m->h > 0 ? m->h / 480.f : 2.f;
        if (aspect <= 0) aspect = m && m->h > 0 ? (float)m->w / m->h : 16.f/9.f;
    }
    scale = SDL_clamp(scale, 1.f, 8.f);
    aspect = SDL_max(aspect, 4.f/3.f);
    float ds = display_layer_scale(scale);
    unsigned ew = apply_upscale_preset(mode < 0 ? port_config_upscaler() : mode, aspect, &scale, &ds);
    unsigned eh = px(scale, EFB_LINES);
    unsigned dw = wide_width(ds, aspect), dh = px(ds, EFB_LINES);
    unsigned shown_h = px(ds, 480);
    enum {
        RT_WORLD_COLOR, RT_WORLD_VELOCITY, RT_WORLD_DEPTH, RT_WORLD_COVERAGE, RT_WORLD_EFFECTS,
        RT_DISPLAY_COLOR, RT_DISPLAY_DEPTH, RT_SHADOW,
        RT_FOG, RT_AO_RAW, RT_AO_BLUR,
        RT_FOG_HISTORY_0, RT_FOG_HISTORY_1, RT_FOG_DEPTH_0, RT_FOG_DEPTH_1
    };
    GfxTexture **slots[] = {
        [RT_WORLD_COLOR] = &efb, [RT_WORLD_VELOCITY] = &efb_velocity, [RT_WORLD_DEPTH] = &efb_depth,
        [RT_WORLD_COVERAGE] = &efb_coverage, [RT_WORLD_EFFECTS] = &efb_effects,
        [RT_DISPLAY_COLOR] = &disp, [RT_DISPLAY_DEPTH] = &disp_depth, [RT_SHADOW] = &shadow_atlas,
        [RT_FOG] = &fog_half, [RT_AO_RAW] = &gtao_raw, [RT_AO_BLUR] = &gtao_blur,
        [RT_FOG_HISTORY_0] = &fog_history_texture[0], [RT_FOG_HISTORY_1] = &fog_history_texture[1],
        [RT_FOG_DEPTH_0] = &fog_depth_history[0], [RT_FOG_DEPTH_1] = &fog_depth_history[1]
    };
    GfxTexture *replacement[SDL_arraysize(slots)] = {0};
    const int resize_world = ew != EFB_W || eh != EFB_H;
    const int resize_output = dw != DISP_W || dh != DISP_H;
    const int resize_post = dw != DISP_W || shown_h != DISP_SHOWN_H;
    const int resize_grid = resize_post || divisor != port_config_volfog_divisor();
    const int resize_atlas = atlas != shadow_atlas_size;
    for (unsigned i = 0; i < SDL_arraysize(slots); ++i) {
        const int world = i <= RT_WORLD_EFFECTS;
        const int post = i >= RT_FOG;
        const int resize = i == RT_SHADOW ? resize_atlas : world ? resize_world : post ? resize_grid : resize_output;
        if (!resize || !*slots[i]) continue;
        GfxTextureCreateInfo ti = {0};
        ti.type = SDL_GPU_TEXTURETYPE_2D;
        ti.layer_count_or_depth = ti.num_levels = 1;
        ti.width = world ? ew : dw;
        ti.height = world ? eh : dh;
        ti.format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
        ti.usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER;
        if (i == RT_WORLD_VELOCITY) ti.format = SDL_GPU_TEXTUREFORMAT_R16G16_FLOAT;
        if (i == RT_WORLD_DEPTH || i == RT_DISPLAY_DEPTH || i == RT_SHADOW) {
            ti.format = i == RT_SHADOW ? shadow_depth_format : depth_format;
            ti.usage = SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET;
            if ((i == RT_WORLD_DEPTH && efb_depth_sampleable) || (i == RT_SHADOW && shadow_atlas_sampleable))
                ti.usage |= SDL_GPU_TEXTUREUSAGE_SAMPLER;
        }
        if (post) {
            ti.width = fog_grid_size(dw, divisor);
            ti.height = fog_grid_size(shown_h, divisor);
            if (i == RT_FOG || i == RT_FOG_HISTORY_0 || i == RT_FOG_HISTORY_1)
                ti.format = SDL_GPU_TEXTUREFORMAT_R16G16B16A16_FLOAT;
            else if (i == RT_FOG_DEPTH_0 || i == RT_FOG_DEPTH_1)
                ti.format = SDL_GPU_TEXTUREFORMAT_R32_FLOAT;
            else
                ti.format = SDL_GPU_TEXTUREFORMAT_R16G16_FLOAT;
        }
        if (i == RT_SHADOW) ti.width = ti.height = atlas;
        replacement[i] = gfx_gpu_create_texture_info(gpu, &ti);
        if (!replacement[i]) goto allocation_failed;
    }
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
    /* Last fallible step. The sky also keeps its previous textures on failure. */
    if (clouds != port_config_cloud_quality() && !sky_resize_cache(clouds))
        goto allocation_failed;
#endif
    port_config_apply_atmosphere(clouds, divisor);
    if (resize_grid) froxel_prev.valid = 0;
    for (unsigned i = 0; i < SDL_arraysize(slots); ++i) {
        if (!replacement[i]) continue;
        gfx_gpu_release_texture(gpu, *slots[i]);
        *slots[i] = replacement[i];
    }
    if (resize_world)
        particle_half_release();
    if (resize_world || resize_post)
        bloom_release();
    EFB_SCALE = scale; DISP_SCALE = ds;
    EFB_W = ew; EFB_H = eh; EFB_SHOWN_H = px(scale,480);
    DISP_W = dw; DISP_H = dh; DISP_SHOWN_H = shown_h;
    if (mode >= 0)
        port_config_apply_upscaler(mode);
    /* preset or display size changed: recompute and report the upscaler world bias */
    port_gfx_upscale_lod_bias();
    widen = ew / (640.f * scale);
    shadow_atlas_size = atlas;
    SDL_SetAtomicInt(&live_atlas_size, atlas);
    efb_valid = 0;
    fog_history.valid = 0;
    fog_pending_ready = 0;
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
    atlas_valid_mask = 0;
    last_shadow_serial = 0;
    port_csm_request_refresh();
#endif
    port_gfx_env_request_refresh();
    port_log("gfx: live targets EFB %ux%u, 2D %ux%u, aspect %.4f, atlas %d, fog/AO %ux%u\n",
             ew, eh, dw, dh, aspect, atlas, fog_grid_w(), fog_grid_h());
    return 1;

allocation_failed:
    for (unsigned i = 0; i < SDL_arraysize(slots); ++i)
        if (replacement[i]) gfx_gpu_release_texture(gpu, replacement[i]);
    port_log("gfx: live target allocation failed; retaining previous targets: %s\n", SDL_GetError());
    return 0;
}

int port_gfx_apply_vk_upscaler(PortVkCore *core, PortVkSwapchain *swap)
{
    const int next = port_config_take_upscaler();
    const int previous = port_config_upscaler();
    if (next < 0 || next == previous || !gpu || port_config_vk_clear_only())
        return 1;
    if (next == PORT_UPSCALE_DLSS && (!port_vk_dlss_active() || !port_vk_dlss_supported()))
        return 1;
    if (next == PORT_UPSCALE_XESS && !core->xess_available) {
        port_log("upscale: XeSS unavailable on this Vulkan device\n");
        return 1;
    }
    port_vk_fsr_wait(swap);
    if (port_vk_wait_idle(core) != VK_SUCCESS)
        return 0;
    SDL_LockMutex(gfx_lock);
    if (apply_render_options(next)) {
        port_vk_upscale_reset();
        GfxTexture **targets[] = {&upscale_result, &upscale_depth, &upscale_velocity, &reactive_mask};
        for (unsigned i = 0; i < SDL_arraysize(targets); ++i) {
            if (*targets[i])
                gfx_gpu_release_texture(gpu, *targets[i]);
            *targets[i] = NULL;
        }
        reactive_serial = 0;
        port_log("upscale: live switch %d -> %d\n", previous, next);
    }
    SDL_UnlockMutex(gfx_lock);
    return 1;
}
void port_gfx_disp_size(unsigned *w, unsigned *h, unsigned *shown_h)
{
    *w = DISP_W;
    *h = DISP_H;
    *shown_h = DISP_SHOWN_H;
}
