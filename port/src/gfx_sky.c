/* Procedural sky: cloud cache state, progressive cloud bake and sky draw, split out of gfx.c. */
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
#include "gfx_bloom_internal.h"
#include "gfx_gpu.h"
#include "vk/vk_fsr.h"
#include "vk/vk_dlss.h"
#include "vk/vk_upscale.h"
#include "port_game.h"
#include "gfx_tl_ref.h"
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
#include "port_debug_menu_bridge.h"
#endif

#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
GfxShader *sky_vs, *sky_fs;
GfxPipeline *sky_pipe, *sky_cube_pipe;
/* Dimensions always match the currently installed textures. */
static int sky_cache_w, sky_cache_h;
GfxPipeline *sky_bake_pipe, *sky_cached_pipe;
GfxPipeline *sky_cache_resolve_pipe;
GfxTexture *sky_cache[2]; /* ping-pong: resolve reads one, writes the other */
int sky_cache_index;      /* cache written by the last resolve (sampled this frame) */
GfxTexture *sky_phase_tex;
GfxSampler *sky_cache_sampler;
GfxSampler *sky_phase_sampler;        /* nearest: phase resolve fetches texels */
static long sky_cache_serial;
typedef struct SkyCloudUBO {
    float cam_pos[4];    /* xyz camera world position, w = phase index (0..N-1) */
    float layer[4];      /* base, top, planet radius, max distance */
    float phase[4];      /* xy = phase grid (gx, gy), zw = phase offset (ox, oy) */
    float cache_size[4]; /* xy = cache texels, z = 1 = coarse full refresh, w = 1 history valid */
    float prev_cam[4];   /* xyz camera of the previous resolve (history reprojection) */
    float wind_delta[4]; /* xyz world displacement of the cloud pattern since the previous resolve */
} SkyCloudUBO;
/* One frame bakes one interleaved phase of the cache into sky_phase_tex, then
   sky_cache_resolve.frag copies that phase into sky_cache[dst] and reprojects
   every other texel from sky_cache[src] with the frame's wind/camera delta. N is
   the number of phases (4 -> 2x2, 8 -> 4x2, 12 -> 4x3, 16 -> 4x4); the quality
   profile picks it, ZOIDS_CLOUD_PHASES overrides it. */
static int sky_cloud_phases = 4;
static int sky_phase_gx, sky_phase_gy;
static int sky_phase_w, sky_phase_h;
static int sky_phase_order_x[16], sky_phase_order_y[16];
static int sky_phase_index;
int sky_cache_has_content;
static int sky_cache_stage = -1;
static float sky_cache_cam[3];
static float sky_cache_prev_cam[3];    /* camera of the previous resolve */
static float sky_cache_prev_time;      /* cloud clock of the previous resolve */
int sky_cache_ready;

/* Bayer 4x4 dither matrix: orders the phase cells so consecutive frames are
   spatially spread instead of sweeping the cache in raster order. */
static const int sky_bayer4[16] = {
     0,  8,  2, 10,
    12,  4, 14,  6,
     3, 11,  1,  9,
    15,  7, 13,  5
};

GfxTextureCreateInfo sky_cache_info(void)
{
    return (GfxTextureCreateInfo){
        .type = SDL_GPU_TEXTURETYPE_2D,
        .format = SDL_GPU_TEXTUREFORMAT_R16G16B16A16_FLOAT,
        .usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER,
        .layer_count_or_depth = 1, .num_levels = 1
    };
}

static GfxTexture *cloud_texture(int width, int height)
{
    GfxTextureCreateInfo info = sky_cache_info();
    info.width = width;
    info.height = height;
    return gfx_gpu_create_texture_info(gpu, &info);
}

static void sky_phase_setup(void)
{
    /* Stable insertion sort of the gx*gy cells by Bayer rank. */
    int key[16];
    int count = 0;
    for (int y = 0; y < sky_phase_gy; ++y) {
        for (int x = 0; x < sky_phase_gx; ++x) {
            int rank = sky_bayer4[y * 4 + x];
            int i = count++;
            while (i > 0 && key[i - 1] > rank) {
                key[i] = key[i - 1];
                sky_phase_order_x[i] = sky_phase_order_x[i - 1];
                sky_phase_order_y[i] = sky_phase_order_y[i - 1];
                --i;
            }
            key[i] = rank;
            sky_phase_order_x[i] = x;
            sky_phase_order_y[i] = y;
        }
    }
    sky_phase_index = 0;
    port_log("gfx: sky cloud phases %d (%dx%d grid, phase target %dx%d)\n",
             sky_cloud_phases, sky_phase_gx, sky_phase_gy,
             sky_phase_w, sky_phase_h);
}

/* Used both at startup and between frames. High and Ultra share the full
   cache size, but their interleaved phase textures have different extents. */
int sky_resize_cache(int quality)
{
    static const struct { int width, height, phases; } profiles[] = {
        {1024, 512, 16}, {1536, 768, 12}, {2048, 1024, 8}, {2048, 1024, 4}
    };
    if (!sky_bake_pipe || !sky_cache_resolve_pipe) return 1;
    const int w = profiles[quality].width, h = profiles[quality].height;
    const char *override = getenv("ZOIDS_CLOUD_PHASES");
    int n = override ? atoi(override) : 0;
    if (n != 4 && n != 8 && n != 12 && n != 16) {
        n = profiles[quality].phases;
#ifdef __ANDROID__
        /* Amortize the 2K cloud bake over the existing 4x4 reprojection
           grid. A 2x2 phase alone took over 40 ms on Adreno 725. */
        if (w == 2048) n = 16;
#endif
    }
    const int gx = n == 4 ? 2 : 4, gy = n / gx;
    const int pw = (w + gx - 1) / gx, ph = (h + gy - 1) / gy;
    const int resize = !sky_cache[0] || !sky_cache[1] || w != sky_cache_w || h != sky_cache_h;
    GfxTexture *phase = cloud_texture(pw, ph);
    if (!phase) return 0;
    if (resize) {
        GfxTexture *a = cloud_texture(w, h);
        GfxTexture *b = a ? cloud_texture(w, h) : NULL;
        if (!b) {
            if (a) gfx_gpu_release_texture(gpu, a);
            gfx_gpu_release_texture(gpu, phase);
            return 0;
        }
        for (int i = 0; i < 2; ++i)
            if (sky_cache[i]) gfx_gpu_release_texture(gpu, sky_cache[i]);
        sky_cache[0] = a;
        sky_cache[1] = b;
    }
    if (sky_phase_tex) gfx_gpu_release_texture(gpu, sky_phase_tex);
    sky_phase_tex = phase;
    sky_cache_w = w;
    sky_cache_h = h;
    sky_cloud_phases = n;
    sky_phase_gx = gx;
    sky_phase_gy = gy;
    sky_phase_w = pw;
    sky_phase_h = ph;
    sky_cache_index = 0;
    sky_cache_ready = 0;
    sky_cache_serial = 0;
    sky_cache_has_content = 0;
    sky_phase_setup();
    port_log("gfx: cloud quality %d: cache %dx%d, %d phases\n", quality, w, h, n);
    return 1;
}
#endif

#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
void norm3f(float v[3])
{
    float l = sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
    if (l > 1e-6f) {
        v[0] /= l;
        v[1] /= l;
        v[2] /= l;
    }
}

static float sky_cloud_env(const char *name, float def)
{
    const char *s = getenv(name);
    return s && *s ? (float)atof(s) : def;
}

/* Sky palette/sun signature: only used to decide whether the progressive bake
   can run at half rate, never to force a refresh. */
static unsigned sky_palette_mix(unsigned h, float v)
{
    unsigned bits;
    memcpy(&bits, &v, sizeof bits);
    return (h ^ bits) * 16777619u;
}

static unsigned sky_palette_key(const PortDbgSkyUBO *u)
{
    const float *const parts[6] = {
        u->zenith_col, u->horizon_col, u->ground_col, u->sun_col, u->cloud_col,
        u->fog_tint
    };
    unsigned h = 2166136261u;
    for (int i = 0; i < 3; ++i)
        h = sky_palette_mix(h, u->sun_dir[i]);
    for (int p = 0; p < 6; ++p)
        for (int i = 0; i < 4; ++i)
            h = sky_palette_mix(h, parts[p][i]);
    h = sky_palette_mix(h, u->zi[0]);
    h = sky_palette_mix(h, u->zi[1]);
    h = sky_palette_mix(h, u->zi[3]);
    return h;
}

void prepare_sky_cache(GfxCmd *cmd, const Frame *f)
{
    static int enabled = -1;
    if (enabled < 0) {
        const char *s = getenv("ZOIDS_SKY_CACHE");
        enabled = !s || strcmp(s, "0");
    }

    /*
     * Star presets use the cache too; point stars are drawn at full resolution
     * in sky_cached.frag.
     */
    if (!enabled || !f->sky.active ||
        !sky_cache[0] || !sky_cache[1] || !sky_cache_sampler ||
        !sky_bake_pipe || !sky_cache_resolve_pipe || !sky_cached_pipe ||
        !sky_phase_tex || !sky_phase_sampler) {
        sky_cache_ready = 0;
        sky_cache_has_content = 0;
        return;
    }

    if (sky_cache_ready && sky_cache_serial == f->serial)
        return;

    sky_cache_ready = 0;

    static float base_h = -1.0f, top_h, radius, max_dist;
    if (base_h < 0.0f) {
        base_h = sky_cloud_env("ZOIDS_CLOUD_BASE", 1800.0f);
        top_h = sky_cloud_env("ZOIDS_CLOUD_TOP", 4200.0f);
        radius = sky_cloud_env("ZOIDS_CLOUD_RADIUS", 120000.0f);
        max_dist = sky_cloud_env("ZOIDS_CLOUD_MAXDIST", 60000.0f);
        if (top_h < base_h + 100.0f)
            top_h = base_h + 100.0f;
    }

    float cam[3] = {sky_cache_cam[0], sky_cache_cam[1], sky_cache_cam[2]};
    if (f->fog_camera_valid) {
        cam[0] = f->fog_inv_view[0][3];
        cam[1] = f->fog_inv_view[1][3];
        cam[2] = f->fog_inv_view[2][3];
    }
    const PortDbgSkyUBO *u = &f->sky.ubo;
    /* CLOUD_WIND_SPEED and the wind direction in sky_impl.glsl (march_clouds);
       horizon_col.w is forced to 1 there, so time is the only variable. */
    const float cloud_wind_speed = 22.0f;
    const float wind_dir[2] = {1.0f, 0.42f};
    const float time_now = u->cam_up[3];

    /* The parameters march_clouds() draws this bake with: coverage is
       zenith_col.w, scale cloud_col.w (same clamp as the shader), wind is
       vec3(1,0,0.42) * time * speed * CLOUD_WIND_SPEED with speed forced to 1
       in gfx. post.frag reuses them so the fog's cloud shadow is the sky's
       cloud layer. */
    fogcloud_serial = f->serial;
    fogcloud_base_h = base_h;
    fogcloud_top_h = top_h;
    fogcloud_radius = radius;
    fogcloud_coverage = u->zenith_col[3];
    fogcloud_scale = SDL_max(u->cloud_col[3], 0.2f);
    fogcloud_wind_x = time_now * cloud_wind_speed;
    fogcloud_wind_z = wind_dir[1] * time_now * cloud_wind_speed;

    /* Per-frame motion, for the adaptive bake rate (never for refreshes). */
    static int frame_seen;
    static float frame_time, frame_cam[3];
    static unsigned frame_palette;
    static int rate_parity;
    float frame_dt = frame_seen ? time_now - frame_time : 0.0f;
    if (frame_dt < 0.0f)
        frame_dt = 0.0f;
    float cam_move = 0.0f;
    if (frame_seen) {
        float mx = cam[0] - frame_cam[0], my = cam[1] - frame_cam[1],
              mz = cam[2] - frame_cam[2];
        cam_move = sqrtf(mx * mx + my * my + mz * mz);
    }
    unsigned palette = sky_palette_key(u);
    int palette_changed = frame_seen && palette != frame_palette;
    frame_time = time_now;
    memcpy(frame_cam, cam, sizeof frame_cam);
    frame_palette = palette;
    frame_seen = 1;
    /* World displacement of the cloud pattern over this frame (length of the
       wind delta sky_cache_map.glsl reprojects), converted to cache texels so
       the bake gate follows what the cache actually sees. */
    float wind_disp = frame_dt * cloud_wind_speed * sqrtf(1.0f + wind_dir[1] * wind_dir[1]);
    float wind_angle = wind_disp / (base_h > 1.0f ? base_h : 1.0f);
    float wind_texels = wind_angle / (6.28318530718f / (float)sky_cache_w);

    static int last_zi_mode, last_zi_preset;
    const int zi_mode = (int)u->zi[3];
    if (zi_mode != last_zi_mode ||
        (zi_mode != 0 && f->sky.resolved_preset != last_zi_preset))
        sky_cache_has_content = 0;
    last_zi_mode = zi_mode;
    last_zi_preset = f->sky.resolved_preset;
    /*
     * Palette/sun changes no longer force a full refresh: the progressive
     * phases converge within sky_cloud_phases frames. Only first content, a
     * stage change or a large camera jump start over.
     */
    int full = !sky_cache_has_content || f->sky.stage_id != sky_cache_stage ||
               time_now < sky_cache_prev_time;
    float dx = cam[0] - sky_cache_cam[0], dy = cam[1] - sky_cache_cam[1], dz = cam[2] - sky_cache_cam[2];
    if (dx * dx + dy * dy + dz * dz > 400.0f * 400.0f)
        full = 1;
    int history_valid = !full && sky_cache_has_content;
    memcpy(sky_cache_cam, cam, sizeof cam);
    if (full) {
        sky_cache_stage = f->sky.stage_id;
        sky_phase_index = 0;
    }

    static int logged;
    if (!logged) {
        logged = 1;
        port_log("gfx: volumetric clouds in sky cache (base %.0f, top %.0f, camera %.0f %.0f %.0f)\n",
                 base_h, top_h, cam[0], cam[1], cam[2]);
    }

    /* Adaptive rate: with reprojection keeping stale texels current, a still
       camera and wind under a tenth of a cache texel per frame only need a new
       phase every second frame; anything faster bakes every frame (and never
       more than one phase per frame either way). */
    int half = !full && !palette_changed && wind_texels < 0.1f && cam_move < 1.0f;
    int bake_now = 1;
    if (half) {
        bake_now = rate_parity == 0;
        rate_parity ^= 1;
    } else {
        rate_parity = 0;
    }

    static Uint64 rate_log_ms;
    Uint64 now_ms = SDL_GetTicks();
    if (now_ms - rate_log_ms >= 10000) {
        rate_log_ms = now_ms;
        port_log("gfx: sky cache rate: %s (%.3f texels/frame, camera %.2f u/frame, palette %s)\n",
                 half ? (bake_now ? "1/2 frames, bake" : "1/2 frames, resolve only")
                      : "1/1 frames",
                 wind_texels, cam_move, palette_changed ? "changed" : "steady");
    }

    if (!bake_now && frame_dt == 0.0f && cam_move == 0.0f) {
        /* Nothing moved at all: keep the cache and skip the resolve too. */
        sky_cache_serial = f->serial;
        sky_cache_ready = 1;
        return;
    }

    int phase = 0;
    float ox, oy;
    if (full) {
        /* Coarse full sphere in one bake: one ray per gx*gy cache block. */
        ox = 0.5f * (float)(sky_phase_gx - 1);
        oy = 0.5f * (float)(sky_phase_gy - 1);
    } else if (bake_now) {
        phase = sky_phase_index;
        ox = (float)sky_phase_order_x[phase];
        oy = (float)sky_phase_order_y[phase];
        sky_phase_index = (sky_phase_index + 1) % sky_cloud_phases;
    } else {
        /* No fresh phase. Reproject every texel, including the last phase. */
        phase = -1;
        ox = oy = 0.0f;
    }

    /* History: the cache written last frame and the cloud clock/camera it had. */
    float dt = time_now - sky_cache_prev_time;
    if (!history_valid)
        dt = 0.0f;
    float wind_delta[3] = {
        -wind_dir[0] * dt * cloud_wind_speed,
        0.0f,
        -wind_dir[1] * dt * cloud_wind_speed
    };

    int dst = sky_cache_index ^ 1;
    SkyCloudUBO cu = {
        {cam[0], cam[1], cam[2], (float)phase},
        {base_h, top_h, radius, max_dist},
        {(float)sky_phase_gx, (float)sky_phase_gy, ox, oy},
        {(float)sky_cache_w, (float)sky_cache_h, full ? 1.0f : 0.0f,
         history_valid ? 1.0f : 0.0f},
        {sky_cache_prev_cam[0], sky_cache_prev_cam[1], sky_cache_prev_cam[2], 0.0f},
        {wind_delta[0], wind_delta[1], wind_delta[2], 0.0f}
    };

    gfx_gpu_prof_begin(cmd, "clouds");

    if (bake_now) {
        /* 1. Bake one dense phase into sky_phase_tex (no phase discard). */
        GfxColorTarget color = {0};
        color.texture = gfx_gpu_sdl_texture(sky_phase_tex);
        color.load_op = SDL_GPU_LOADOP_DONT_CARE;
        color.store_op = SDL_GPU_STOREOP_STORE;
        GfxPass *pass = gfx_gpu_begin_render(cmd, &color, 1, NULL);
        if (!pass) {
            gfx_gpu_prof_end(cmd);
            return;
        }
        GfxViewport vp = {0, 0, (float)sky_phase_w, (float)sky_phase_h, 0, 1};
        GfxRect sc = {0, 0, sky_phase_w, sky_phase_h};
        gfx_gpu_viewport(pass, &vp);
        gfx_gpu_scissor(pass, &sc);
        gfx_gpu_bind_pipeline(pass, sky_bake_pipe);
        gfx_gpu_push_fragment_uniform(cmd, 0, &f->sky.ubo, sizeof f->sky.ubo);
        gfx_gpu_push_fragment_uniform(cmd, 1, &cu, sizeof cu);
        GfxTextureSamplerBinding nb = {fog_noise, fog_noise_sampler};
        gfx_gpu_bind_fragment_samplers(pass, 0, &nb, 1);
        gfx_gpu_draw(pass, 3, 1, 0, 0);
        gfx_gpu_end_render(pass);
    }

    /* 2. Resolve: this phase's texels from sky_phase_tex, every other texel
       reprojected from the cache written last frame (wind + camera delta). */
    GfxColorTarget color = {0};
    color.texture = gfx_gpu_sdl_texture(sky_cache[dst]);
    color.load_op = SDL_GPU_LOADOP_DONT_CARE;
    color.store_op = SDL_GPU_STOREOP_STORE;
    GfxPass *pass = gfx_gpu_begin_render(cmd, &color, 1, NULL);
    if (!pass) {
        gfx_gpu_prof_end(cmd);
        return;
    }
    GfxViewport vp = {0, 0, (float)sky_cache_w, (float)sky_cache_h, 0, 1};
    GfxRect sc = {0, 0, sky_cache_w, sky_cache_h};
    gfx_gpu_viewport(pass, &vp);
    gfx_gpu_scissor(pass, &sc);
    gfx_gpu_bind_pipeline(pass, sky_cache_resolve_pipe);
    gfx_gpu_push_fragment_uniform(cmd, 0, &cu, sizeof cu);
    GfxTextureSamplerBinding binds[2] = {
        {sky_phase_tex, sky_phase_sampler},
        {sky_cache[sky_cache_index], sky_cache_sampler}
    };
    gfx_gpu_bind_fragment_samplers(pass, 0, binds, 2);
    gfx_gpu_draw(pass, 3, 1, 0, 0);
    gfx_gpu_end_render(pass);
    gfx_gpu_prof_end(cmd);

    sky_cache_index = dst;
    sky_cache_prev_cam[0] = cam[0];
    sky_cache_prev_cam[1] = cam[1];
    sky_cache_prev_cam[2] = cam[2];
    sky_cache_prev_time = time_now;
    sky_cache_has_content = 1;
    sky_cache_serial = f->serial;
    sky_cache_ready = 1;
}

static void project_sun(SunFrame *solar, const PortDbgSkyUBO *sky, int cached)
{
    const float *s = sky->sun_dir;
    const float *forward = sky->cam_fwd, *right = sky->cam_right, *up = sky->cam_up;
    const float z = s[0] * forward[0] + s[1] * forward[1] + s[2] * forward[2];
    if (z <= 0.05f || s[1] <= -0.04f || s[3] <= 0.0f)
        return;

    const float scale = 0.5f / (z * forward[3]);
    const float aspect = right[3];
    const float radius = 0.018f * scale;
    const float x = 0.5f + (s[0] * right[0] + s[1] * right[1] + s[2] * right[2]) * scale / aspect;
    const float y = 0.5f - (s[0] * up[0] + s[1] * up[1] + s[2] * up[2]) * scale;
    if (x < -radius / aspect || x > 1.0f + radius / aspect || y < -radius || y > 1.0f + radius)
        return;

    SolarGlareUniform *u = &solar->uniform;
    u->screen[0] = x;
    u->screen[1] = y;
    u->screen[2] = aspect;
    u->screen[3] = radius;
    memcpy(u->sun, s, sizeof u->sun);
    u->animation[0] = up[3];
    u->animation[1] = port_config_glare_rotation() / 360.0f;
    u->animation[2] = (float)cached;
    solar->sky = *sky;
}

void draw_procedural_sky(GfxCmd *cmd, GfxPass *pass,
                                const Frame *f, float alpha, int face, SunFrame *solar)
{
    int cached = face < 0 && sky_cache_ready &&
                 sky_cache_serial == f->serial;
    GfxPipeline *pipe = face >= 0 ? sky_cube_pipe :
                        cached ? sky_cached_pipe : sky_pipe;
    if (!pipe || !f->sky.active)
        return;
    PortDbgSkyUBO ubo = f->sky.ubo;
    if (face >= 0) {
        const PortEnvBasis *basis = &port_env_basis[face];
        memcpy(ubo.cam_fwd, basis->fwd, sizeof basis->fwd);
        memcpy(ubo.cam_up, basis->up, sizeof basis->up);
        memcpy(ubo.cam_right, basis->right, sizeof basis->right);
        ubo.cam_fwd[3] = ubo.cam_right[3] = 1.0f;
    } else if (f->has_sky_prev && alpha < 0.999f) {
        const PortDbgSkyUBO *p = &f->sky_prev.ubo;
        const PortDbgSkyUBO *c = &f->sky.ubo;
        float dot_f = p->cam_fwd[0] * c->cam_fwd[0] + p->cam_fwd[1] * c->cam_fwd[1] + p->cam_fwd[2] * c->cam_fwd[2];
        /* Avoid interpolating across camera cuts */
        if (dot_f > 0.5f) {
            for (int i = 0; i < 3; i++) {
                ubo.cam_fwd[i]   = p->cam_fwd[i]   + (c->cam_fwd[i]   - p->cam_fwd[i])   * alpha;
                ubo.cam_up[i]    = p->cam_up[i]    + (c->cam_up[i]    - p->cam_up[i])    * alpha;
            }
            norm3f(ubo.cam_fwd);
            /* Re-orthogonalize right = normalize(cross(fwd, up)), up = cross(right, fwd) */
            ubo.cam_right[0] = ubo.cam_fwd[1] * ubo.cam_up[2] - ubo.cam_fwd[2] * ubo.cam_up[1];
            ubo.cam_right[1] = ubo.cam_fwd[2] * ubo.cam_up[0] - ubo.cam_fwd[0] * ubo.cam_up[2];
            ubo.cam_right[2] = ubo.cam_fwd[0] * ubo.cam_up[1] - ubo.cam_fwd[1] * ubo.cam_up[0];
            norm3f(ubo.cam_right);
            ubo.cam_up[0] = ubo.cam_right[1] * ubo.cam_fwd[2] - ubo.cam_right[2] * ubo.cam_fwd[1];
            ubo.cam_up[1] = ubo.cam_right[2] * ubo.cam_fwd[0] - ubo.cam_right[0] * ubo.cam_fwd[2];
            ubo.cam_up[2] = ubo.cam_right[0] * ubo.cam_fwd[1] - ubo.cam_right[1] * ubo.cam_fwd[0];
            ubo.cam_fwd[3] = p->cam_fwd[3] + (c->cam_fwd[3] - p->cam_fwd[3]) * alpha;
            ubo.cam_up[3]  = p->cam_up[3]  + (c->cam_up[3]  - p->cam_up[3])  * alpha;
        }
    }
    if (face < 0)
        ubo.cam_right[3] *= widen;
    /* Use the exact camera and crop of the visible sky, including interpolation. */
    if (solar && (port_config_light_glare() == PORT_LIGHT_GLARE_SOLAR_ANIME ||
                  port_config_fog_godrays()) &&
        f->sky.resolved_preset != PORT_DBG_SKY_NIGHT && ubo.zi[3] != 2.0f)
        project_sun(solar, &ubo, cached);
    unsigned w = face >= 0 ? env_size : EFB_W, h = face >= 0 ? env_size : EFB_SHOWN_H;
    GfxViewport vp = {0, 0, (float)w, (float)h, 0, 1};
    GfxRect sc = {0, 0, (int)w, (int)h};
    gfx_gpu_viewport(pass, &vp);
    gfx_gpu_scissor(pass, &sc);
    gfx_gpu_push_fragment_uniform(cmd, 0, &ubo, sizeof ubo);
    gfx_gpu_bind_pipeline(pass, pipe);
    if (cached) {
        GfxTextureSamplerBinding binding = {
            sky_cache[sky_cache_index], sky_cache_sampler
        };
        gfx_gpu_bind_fragment_samplers(pass, 0, &binding, 1);
    }
    gfx_gpu_draw(pass, 3, 1, 0, 0);
}
#endif
