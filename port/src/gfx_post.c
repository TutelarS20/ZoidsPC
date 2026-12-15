#include "gfx_post_internal.h"
#include "gfx_bloom_internal.h"
#include "gfx_device_internal.h"
#include "gfx_dust_internal.h"
#include "gfx_options_internal.h"
#include "gfx_replay_internal.h"
#include "gfx_upscale_internal.h"

#include <string.h>
#include <math.h>
#include "config_file.h"
#include "port_debug_menu_bridge.h"

GfxPipeline *post_pipe;
GfxPipeline *fog_pipe;
GfxTexture *fog_half;
/* The raw atlases ping-pong the medium coefficients used for history.
   froxel_integrated receives today's segments, then the final prefix scan
   that the post pass samples. */
GfxTexture *froxel_raw[2], *froxel_integrated;
int froxel_raw_index;
/* The slice integration (radix-8 prefix scan) is its own tiny pipeline. */
GfxPipeline *froxel_scan_pipe, *froxel_inject_pipe;
/* Interactive ground dust: a 2D simulation ping-ponged over a square window
   around the camera, read by the froxel inject (post.frag dust_density). */
static int fog_froxel_mode(void)
{
    static int cached = -1;
    if (cached < 0) {
        const char *env = SDL_getenv("ZOIDS_VOLFOG_FROXEL");
        cached = env && !strcmp(env, "0") ? FOG_FROXEL_OFF
               : env && !strcmp(env, "split") ? FOG_FROXEL_SPLIT
               : FOG_FROXEL_ON;
    }
    return cached;
}
/* ZOIDS_VOLFOG_FROXEL_TEMPORAL=0 disables the froxel medium history (A/B
   against today's slice-centre inject): history valid = 0, jitter = 0.5.
   The volfog_temporal INI option also gates it, so turning that off disables
   both the legacy fog temporal path and the froxel history. Only the env read
   is cached; the INI option is live, so it is queried every call. */
static int fog_froxel_temporal_requested(void)
{
    static int env_off = -1;
    if (env_off < 0) {
        const char *env = SDL_getenv("ZOIDS_VOLFOG_FROXEL_TEMPORAL");
        env_off = env && !strcmp(env, "0");
    }
    return !env_off && port_config_volfog_temporal();
}
unsigned fog_grid_size(unsigned extent, unsigned divisor)
{
    return (extent + divisor - 1) / divisor;
}

unsigned fog_grid_w(void) { return fog_grid_size(DISP_W, port_config_volfog_divisor()); }
unsigned fog_grid_h(void) { return fog_grid_size(DISP_SHOWN_H, port_config_volfog_divisor()); }


GfxPipeline *fog_temporal_pipe;
GfxTexture *fog_history_texture[2];
GfxTexture *fog_depth_history[2];
FogHistory fog_history, fog_pending;
int fog_pending_ready;
int fog_recording_picture, fog_picture_has_history;

/* Sky volumetric cloud parameters of the last cloud bake (prepare_sky_cache),
   published to post.frag as fog_cloud_layer / fog_cloud. fogcloud_serial is the
   frame whose bake produced them; post only uses them when it equals f->serial,
   so a frame without the sky cloud path falls back to no cloud shadow. */
long fogcloud_serial = -1;
float fogcloud_base_h, fogcloud_top_h, fogcloud_coverage, fogcloud_scale, fogcloud_radius;
float fogcloud_wind_x, fogcloud_wind_z;

FroxelSnapshot froxel_prev;
unsigned froxel_generation;
unsigned froxel_jitter_cycle;

static int fog_temporal_available(void)
{
    return port_config_volfog_temporal() &&
           efb_depth && fog_half && fog_pipe && fog_temporal_pipe &&
           fog_history_texture[0] && fog_history_texture[1] &&
           fog_depth_history[0] && fog_depth_history[1] &&
           copy_near;
}
GfxTexture *fog_noise;
GfxSampler *fog_noise_sampler;
GfxTexture *gtao_raw, *gtao_blur;
GfxPipeline *gtao_pipe, *gtao_blur_pipe;
GfxPipeline *ambient_light_filter_pipe, *ambient_light_composite_pipe;
static GfxTexture *ambient_light_textures[2];
static unsigned ambient_light_w, ambient_light_h;

float ssgi_strength(void)
{
    const int override = port_dbg_int("ssgi_override");
    const float strength = port_dbg_menu_get_ssgi_strength();
    return override < 0 ? 0.0f : override > 0 && strength <= 0.0f ? 1.0f : strength;
}

uint64_t post_lighting_key(void)
{
    return ((uint64_t)port_dbg_menu_post_strength_revision() << 8) |
           ((unsigned)port_config_temporal_ssgi() << 7) |
           ((unsigned)port_config_local_lights() << 6) |
           ((unsigned)port_config_emissive_glow() << 4) |
           ((unsigned)port_config_light_glare() << 2) |
           ((unsigned)port_config_fog_godrays() << 1) |
           (unsigned)port_config_bloom();
}
/* Scoped same-frame capture overrides; never changed by ordinary rendering. */
int surface_compare_mode = -1;
GfxSampler *post_linear;
int efb_depth_sampleable;
void post_projection(float uniform[POST_FLOATS], const float projection[7],
                            const float viewport[6], float camera_widen)
{
    memcpy(uniform + POST_PROJECTION, projection, 7 * sizeof(float));
    float *vp = uniform + POST_VIEWPORT;
    vp[0] = viewport[0] * (float)EFB_W / 640.0f;
    vp[1] = viewport[1] * (float)EFB_H / EFB_LINES;
    vp[2] = viewport[2] * (float)EFB_W / 640.0f;
    vp[3] = viewport[3] * (float)EFB_H / EFB_LINES;
    vp[4] = viewport[4];
    vp[5] = viewport[5];
    vp[6] = camera_widen;
}

static int draw_gtao_pass(GfxCmd *cmd, GfxPipeline *pipe, GfxTexture *dst, GfxTexture *src,
                          const float rect[4], const float *params, unsigned param_size)
{
    GfxColorTarget color = {0};
    color.texture = gfx_gpu_sdl_texture(dst);
    color.load_op = SDL_GPU_LOADOP_DONT_CARE;
    color.store_op = SDL_GPU_STOREOP_STORE;
    GfxPass *pass = gfx_gpu_begin_render(cmd, &color, 1, NULL);
    if (!pass) return 0;
    gfx_gpu_bind_pipeline(pass, pipe);
    GfxTextureSamplerBinding binding = {src, copy_near};
    gfx_gpu_bind_fragment_samplers(pass, 0, &binding, 1);
    gfx_gpu_push_vertex_uniform(cmd, 0, rect, 4 * sizeof(float));
    gfx_gpu_push_fragment_uniform(cmd, 0, params, param_size);
    GfxViewport vp = {0, 0, (float)fog_grid_w(), (float)fog_grid_h(), 0, 1};
    gfx_gpu_viewport(pass, &vp);
    gfx_gpu_draw(pass, 3, 1, 0, 0);
    gfx_gpu_end_render(pass);
    return 1;
}

static int draw_gtao(GfxCmd *cmd, const float uniform[POST_FLOATS])
{
    if (!gtao_raw || !gtao_blur) return 0;
    float gather[20];
    memcpy(gather, uniform + POST_PROJECTION, 16 * sizeof(float));
    float radius = uniform[POST_AO_RADIUS];
    gather[16] = radius;
    gather[17] = (float)fog_grid_w();
    gather[18] = (float)fog_grid_h();
    gather[19] = (float)EFB_SHOWN_H;
    float horizontal[4] = {1, 0, radius, 0};
    float vertical[4] = {0, 1, radius, 0};
    // Reuse the raw target as the final output; never read and write one target in a pass.
    return draw_gtao_pass(cmd, gtao_pipe, gtao_raw, efb_depth, uniform, gather, sizeof gather) &&
           draw_gtao_pass(cmd, gtao_blur_pipe, gtao_blur, gtao_raw, uniform, horizontal, sizeof horizontal) &&
           draw_gtao_pass(cmd, gtao_blur_pipe, gtao_raw, gtao_blur, uniform, vertical, sizeof vertical);
}

static int fog_history_accept(const float uniform[POST_FLOATS],
                              const FogHistoryKey *key)
{
    const FogHistoryKey *old = &fog_history.key;
    const float *previous = fog_history.uniform;

    if (!fog_history.valid ||
        key->epoch != old->epoch ||
        key->generation != old->generation ||
        key->scene != old->scene ||
        key->stage != old->stage ||
        key->interpolate != old->interpolate ||
        key->source != old->source ||
        key->serial < old->serial ||
        key->serial - old->serial > 2)
        return 0;

    /* Rect, GX projection, scaled viewport, and camera widen. */
    if (memcmp(uniform, previous, 4 * sizeof(float)) ||
        memcmp(uniform + POST_PROJECTION, previous + POST_PROJECTION,
               16 * sizeof(float)))
        return 0;

    /*
     * Fog configuration and effective step changes invalidate history.
     * Continuously changing rain and sun are handled by the neighborhood clamp.
     * Exclude wind time and game/picture counters: they normally advance.
     * Atlas contents/matrices also normally advance and are not configuration.
     */
    if (memcmp(uniform + 112, previous + 112, 12 * sizeof(float)) ||
        uniform[130] != previous[130])
        return 0;

    if (fabsf(uniform[128] - previous[128]) > 0.25f)
        return 0;
    if (key->serial == old->serial)
        return 1;

    /* Match the existing post_inv_view()/GX cut thresholds. */
    float dot_back = 0.0f, rotation = 0.0f, eye_jump_sq = 0.0f;
    for (int i = 0; i < 3; ++i) {
        dot_back += previous[20 + 4*i + 2] * uniform[20 + 4*i + 2];
        float delta = uniform[20 + 4*i + 3] - previous[20 + 4*i + 3];
        eye_jump_sq += delta * delta;
        for (int j = 0; j < 3; ++j)
            rotation += previous[20 + 4*i + j] * uniform[20 + 4*i + j];
    }

    return dot_back > 0.5f && rotation >= 2.8f && eye_jump_sq <= 400.0f;
}

/* Invert a rigid world-from-view matrix stored in the inv_view[12] (vec4[3])
   layout: R^T and -R^T * eye. Also used for the froxel history view. */
static void rigid_inverse(float out[12], const float inverse[12])
{
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j)
            out[4*i + j] = inverse[4*j + i];
        out[4*i + 3] = -(out[4*i] * inverse[3] +
                         out[4*i + 1] * inverse[7] +
                         out[4*i + 2] * inverse[11]);
    }
}

static GfxTexture *draw_fog_temporal(GfxCmd *cmd,
                                    const float uniform[POST_FLOATS],
                                    const FogHistoryKey *key)
{
    int accepted = fog_history_accept(uniform, key);
    int read = fog_history.index;
    int write = 1 - read;

    /*
     * FogTemporal std140 layout: 20 vec4s, 80 floats, 320 bytes.
     * Capture current inverse view from the actual post draw, not from Frame's
     * uninterpolated game-camera snapshot.
     */
    float temporal[80] = {0};
    memcpy(temporal, uniform, 4 * sizeof(float));
    memcpy(temporal + 4, uniform + 20, 12 * sizeof(float));
    memcpy(temporal + 16, uniform + POST_PROJECTION, 16 * sizeof(float));

    if (accepted) {
        const float *previous = fog_history.uniform;
        const float *inverse = previous + 20;
        memcpy(temporal + 32, inverse, 12 * sizeof(float));

        /* Invert rigid world-from-view: R^T and -R^T * eye. */
        rigid_inverse(temporal + 44, inverse);

        memcpy(temporal + 56, previous + POST_PROJECTION, 16 * sizeof(float));
        memcpy(temporal + 72, previous, 4 * sizeof(float));
    }

    temporal[76] = (float)accepted;
    temporal[77] = uniform[113] * 1.2f;

    GfxColorTarget targets[2] = {{0}};
    targets[0].texture = gfx_gpu_sdl_texture(fog_history_texture[write]);
    targets[1].texture = gfx_gpu_sdl_texture(fog_depth_history[write]);
    for (int i = 0; i < 2; ++i) {
        targets[i].load_op = SDL_GPU_LOADOP_DONT_CARE;
        targets[i].store_op = SDL_GPU_STOREOP_STORE;
    }

    GfxPass *pass = gfx_gpu_begin_render(cmd, targets, 2, NULL);
    if (!pass)
        return NULL;

    gfx_gpu_bind_pipeline(pass, fog_temporal_pipe);

    /*
     * Never bind an uninitialized history for first-frame reads.
     * The shader returns before history accesses when accepted == 0.
     * These initialized fallbacks also avoid binding a render destination.
     */
    GfxTextureSamplerBinding bindings[] = {
        {fog_half, copy_near},
        {efb_depth, copy_near},
        {accepted ? fog_history_texture[read] : fog_half, copy_near},
        {accepted ? fog_depth_history[read] : efb_depth, copy_near}
    };
    gfx_gpu_bind_fragment_samplers(pass, 0, bindings, SDL_arraysize(bindings));
    gfx_gpu_push_vertex_uniform(cmd, 0, uniform, 4 * sizeof(float));
    gfx_gpu_push_fragment_uniform(cmd, 0, temporal, sizeof temporal);

    GfxViewport vp = {0, 0, uniform[POST_FOG_GRID],
                     uniform[POST_FOG_GRID + 1], 0, 1};
    gfx_gpu_viewport(pass, &vp);
    gfx_gpu_draw(pass, 3, 1, 0, 0);
    gfx_gpu_end_render(pass);

    /*
     * Pending only: present_done() commits after command submission succeeds.
     * No CPU wait or GPU fence is needed between ordered submissions.
     */
    fog_pending = fog_history;
    fog_pending.valid = 1;
    fog_pending.index = write;
    fog_pending.key = *key;
    memcpy(fog_pending.uniform, uniform, sizeof fog_pending.uniform);
    fog_pending_ready = 1;
    fog_picture_has_history = 1;

    return fog_history_texture[write];
}

static int draw_post_pass(GfxCmd *cmd, const float uniform[POST_FLOATS],
                          int gather, GfxTexture *resolved_fog, int low_resolution)
{
    GfxColorTarget color = {0};
    color.texture = gfx_gpu_sdl_texture(gather ? fog_half : low_resolution ? world_post_color : disp);
    color.load_op = SDL_GPU_LOADOP_DONT_CARE;
    color.store_op = SDL_GPU_STOREOP_STORE;
    GfxPass *pass = gfx_gpu_begin_render(cmd, &color, 1, NULL);
    if (!pass) return 0;
    gfx_gpu_bind_pipeline(pass, gather ? fog_pipe : post_pipe);
    GfxTextureSamplerBinding src[] = {
        {efb, post_linear},
        {efb_depth_sampleable ? efb_depth : efb, copy_near ? copy_near : post_linear},
        {efb_velocity, post_linear},
        {shadow_atlas_sampleable ? shadow_atlas : efb, shadow_sampler ? shadow_sampler : post_linear},
        {!gather && uniform[POST_FOG_RESOLVE] > 0.5f && resolved_fog
            ? resolved_fog : efb, post_linear},
        {!gather && uniform[POST_AO_STRENGTH] > 0.0f ? gtao_raw : efb, copy_near ? copy_near : post_linear},
        {!gather && uniform[POST_VIEW] == 8.0f && env_ready ? env_cube : env_cube_fallback, env_cube_sampler},
        {efb_coverage, post_linear},
        {fog_noise ? fog_noise : efb, fog_noise_sampler ? fog_noise_sampler : post_linear},
        {gather ? efb : efb_effects, post_linear}, /* froxel inject uses this slot for dust instead */
        {!gather && uniform[POST_SSGI] > 0.0f ? ssgi_result() : efb, copy_near ? copy_near : post_linear}
    };
    gfx_gpu_bind_fragment_samplers(pass, 0, src, SDL_arraysize(src));
    gfx_gpu_push_vertex_uniform(cmd, 0, uniform, 4 * sizeof(float));
    gfx_gpu_push_fragment_uniform(cmd, 0, uniform, POST_FLOATS * sizeof(float));
    GfxViewport vp = {0, 0, gather ? uniform[POST_FOG_GRID] : (float)(low_resolution ? EFB_W : DISP_W),
                       gather ? uniform[POST_FOG_GRID + 1] : (float)(low_resolution ? EFB_SHOWN_H : DISP_SHOWN_H), 0, 1};
    gfx_gpu_viewport(pass, &vp);
    gfx_gpu_draw(pass, 3, 1, 0, 0);
    gfx_gpu_end_render(pass);
    return 1;
}

/* Halton (base 2) radical inverse over the 16-entry cycle: 0.5, 0.25, 0.75,
   0.125, ...; index 0 is unused so the first inject keeps today's 0.5. */
static float froxel_halton(unsigned index)
{
    unsigned n = index % 16u + 1u, bit = 0x80000000u;
    float r = 0.0f;
    for (; n; n >>= 1, bit >>= 1)
        if (n & 1u) r += (float)bit / 4294967296.0f;
    return r;
}

static int froxel_close(float a, float b)
{
    float m = SDL_max(SDL_max(fabsf(a), fabsf(b)), 1e-6f);
    return fabsf(a - b) <= 1e-4f * m;
}

/*
 * The raw atlas this frame injects into was written by the previous inject,
 * which is only meaningful as history when the atlases still exist, the froxel
 * mode is unchanged, and the camera, projection, viewport, crop and slice
 * range all still match the snapshot (a cut, FOV change, resize or fog range
 * change starts over).
 */
static int froxel_history_valid(const float uniform[POST_FLOATS], const FogHistoryKey *key, int mode,
                                float zn, float zf)
{
    if (!fog_froxel_temporal_requested() || !froxel_prev.valid)
        return 0;
    if (froxel_prev.generation != froxel_generation || froxel_prev.mode != mode)
        return 0;
    if (froxel_prev.epoch != key->epoch || froxel_prev.scene != key->scene)
        return 0;
    for (int i = 0; i < 16; ++i)
        if (!froxel_close(uniform[POST_PROJECTION + i],
                          froxel_prev.projection[i]))
            return 0;
    for (int i = 0; i < 4; ++i)
        if (!froxel_close(uniform[i], froxel_prev.src_rect[i]))
            return 0;
    if (fabsf(zn - froxel_prev.zn) > 0.01f * froxel_prev.zn ||
        fabsf(zf - froxel_prev.zf) > 0.01f * froxel_prev.zf)
        return 0;
    float eye_jump_sq = 0.0f;
    for (int i = 0; i < 3; ++i) {
        float delta = uniform[20 + 4*i + 3] - froxel_prev.inv_view[4*i + 3];
        eye_jump_sq += delta * delta;
    }
    return eye_jump_sq < 400.0f * 400.0f;
}

/* History uniforms at POST_FROXEL_TEMPORAL(tail of the post block). */
static void froxel_fill_history(float uniform[POST_FLOATS], float jitter,
                                int valid)
{
    memset(uniform + POST_FROXEL_PREV, 0,
           (POST_FOG_CLOUD_LAYER - POST_FROXEL_PREV) * sizeof(float));
    uniform[POST_FROXEL_TEMPORAL] = jitter;
    if (!valid)
        return;
    rigid_inverse(uniform + POST_FROXEL_PREV, froxel_prev.inv_view);
    memcpy(uniform + POST_FROXEL_PREV_PROJ0, froxel_prev.projection,
           16 * sizeof(float));
    memcpy(uniform + POST_FROXEL_PREV_SRC_RECT, froxel_prev.src_rect,
           4 * sizeof(float));
    uniform[POST_FROXEL_TEMPORAL + 1] = 1.0f;
    uniform[POST_FROXEL_TEMPORAL + 2] = froxel_prev.zn;
    uniform[POST_FROXEL_TEMPORAL + 3] = froxel_prev.zf;
}

static void froxel_snapshot(const float uniform[POST_FLOATS], const FogHistoryKey *key,
                            float zn, float zf, int mode)
{
    memcpy(froxel_prev.inv_view, uniform + 20, sizeof froxel_prev.inv_view);
    memcpy(froxel_prev.projection, uniform + POST_PROJECTION,
           sizeof froxel_prev.projection);
    memcpy(froxel_prev.src_rect, uniform, sizeof froxel_prev.src_rect);
    froxel_prev.zn = zn;
    froxel_prev.zf = zf;
    froxel_prev.epoch = key->epoch;
    froxel_prev.scene = key->scene;
    froxel_prev.generation = froxel_generation;
    froxel_prev.mode = mode;
    froxel_prev.valid = 1;
}

/* Write the medium coefficients for history and today's slice segments for the scan. */
static int draw_froxel_pass(GfxCmd *cmd, const float uniform[POST_FLOATS],
                            GfxTexture *medium, GfxTexture *segments, GfxTexture *history,
                            GfxTexture *sim)
{
    GfxColorTarget colors[] = {
        {.texture = gfx_gpu_sdl_texture(medium), .load_op = SDL_GPU_LOADOP_DONT_CARE,
         .store_op = SDL_GPU_STOREOP_STORE},
        {.texture = gfx_gpu_sdl_texture(segments), .load_op = SDL_GPU_LOADOP_DONT_CARE,
         .store_op = SDL_GPU_STOREOP_STORE}
    };
    GfxPass *pass = gfx_gpu_begin_render(cmd, colors, SDL_arraysize(colors), NULL);
    if (!pass) return 0;
    gfx_gpu_bind_pipeline(pass, froxel_inject_pipe);
    GfxTextureSamplerBinding src[] = {
        {efb, post_linear},
        {efb_depth_sampleable ? efb_depth : efb, copy_near ? copy_near : post_linear},
        {efb_velocity, post_linear},
        {shadow_atlas_sampleable ? shadow_atlas : efb, shadow_sampler ? shadow_sampler : post_linear},
        {history ? history : efb, copy_near ? copy_near : post_linear},
        {efb, copy_near ? copy_near : post_linear},
        {env_cube_fallback, env_cube_sampler ? env_cube_sampler : post_linear},
        {efb_coverage, post_linear},
        {fog_noise ? fog_noise : efb, fog_noise_sampler ? fog_noise_sampler : post_linear},
        {sim ? sim : efb, post_linear},
        {efb, post_linear}
    };
    gfx_gpu_bind_fragment_samplers(pass, 0, src, SDL_arraysize(src));
    gfx_gpu_push_vertex_uniform(cmd, 0, uniform, 4 * sizeof(float));
    gfx_gpu_push_fragment_uniform(cmd, 0, uniform, POST_FLOATS * sizeof(float));
    GfxViewport vp = {0, 0, (float)FROXEL_ATLAS_W, (float)FROXEL_ATLAS_H, 0, 1};
    gfx_gpu_viewport(pass, &vp);
    gfx_gpu_draw(pass, 3, 1, 0, 0);
    gfx_gpu_end_render(pass);
    return 1;
}

/* One radix-8 slice-scan pass through froxel_scan.frag: the atlas is the whole
   target and the only input, so this pass costs 32 bytes of uniforms. */
static int draw_froxel_scan_pass(GfxCmd *cmd, const float uniform[POST_FLOATS],
                                 GfxTexture *dst, GfxTexture *src, int offset)
{
    struct { float grid[4]; float scan[4]; } scan = {
        {(float)FROXEL_X, (float)FROXEL_Y, (float)FROXEL_Z, (float)FROXEL_TILES},
        {(float)offset, 0.0f, 0.0f, 0.0f}
    };
    GfxColorTarget color = {0};
    color.texture = gfx_gpu_sdl_texture(dst);
    color.load_op = SDL_GPU_LOADOP_DONT_CARE;
    color.store_op = SDL_GPU_STOREOP_STORE;
    GfxPass *pass = gfx_gpu_begin_render(cmd, &color, 1, NULL);
    if (!pass) return 0;
    gfx_gpu_bind_pipeline(pass, froxel_scan_pipe);
    GfxTextureSamplerBinding src_tex = {src, copy_near ? copy_near : post_linear};
    gfx_gpu_bind_fragment_samplers(pass, 0, &src_tex, 1);
    gfx_gpu_push_vertex_uniform(cmd, 0, uniform, 4 * sizeof(float));
    gfx_gpu_push_fragment_uniform(cmd, 0, &scan, sizeof scan);
    GfxViewport vp = {0, 0, (float)FROXEL_ATLAS_W, (float)FROXEL_ATLAS_H, 0, 1};
    gfx_gpu_viewport(pass, &vp);
    gfx_gpu_draw(pass, 3, 1, 0, 0);
    gfx_gpu_end_render(pass);
    return 1;
}

static int ambient_light_pass(GfxCmd *cmd, GfxTexture *src, GfxTexture *dst,
                              unsigned src_w, unsigned src_h, unsigned shown_h,
                              unsigned dst_w, unsigned dst_h, unsigned mode, float strength)
{
    GfxColorTarget target = {
        .texture = gfx_gpu_sdl_texture(dst),
        .load_op = mode == 2 ? SDL_GPU_LOADOP_LOAD : SDL_GPU_LOADOP_DONT_CARE,
        .store_op = SDL_GPU_STOREOP_STORE
    };
    GfxPass *pass = gfx_gpu_begin_render(cmd, &target, 1, NULL);
    if (!pass) return 0;
    const float rect[] = {0.0f, 0.0f, 1.0f, (float)shown_h / src_h};
    const float uniform[] = {
        1.0f / src_w, 1.0f / src_h, ((float)shown_h - 0.5f) / src_h, (float)mode,
        strength, 0.0f, 0.0f, 0.0f
    };
    const GfxViewport viewport = {0, 0, (float)dst_w, (float)dst_h, 0, 1};
    GfxTextureSamplerBinding binding = {src, post_linear};
    gfx_gpu_bind_pipeline(pass, mode == 2 ? ambient_light_composite_pipe : ambient_light_filter_pipe);
    gfx_gpu_bind_fragment_samplers(pass, 0, &binding, 1);
    gfx_gpu_push_vertex_uniform(cmd, 0, rect, sizeof rect);
    gfx_gpu_push_fragment_uniform(cmd, 0, uniform, sizeof uniform);
    gfx_gpu_viewport(pass, &viewport);
    gfx_gpu_draw(pass, 3, 1, 0, 0);
    gfx_gpu_end_render(pass);
    return 1;
}

static void draw_ambient_light(GfxCmd *cmd, GfxTexture *target, unsigned width, unsigned height,
                               float strength)
{
    if (strength <= 0.0f || !ambient_light_filter_pipe || !ambient_light_composite_pipe)
        return;
    const unsigned w = (width + 15) / 16, h = (height + 15) / 16;
    if (!ambient_light_textures[0] || w != ambient_light_w || h != ambient_light_h) {
        const GfxTextureCreateInfo info = {
            .type = SDL_GPU_TEXTURETYPE_2D, .format = SDL_GPU_TEXTUREFORMAT_R16G16B16A16_FLOAT,
            .usage = SDL_GPU_TEXTUREUSAGE_SAMPLER | SDL_GPU_TEXTUREUSAGE_COLOR_TARGET,
            .width = w, .height = h, .num_levels = 1, .layer_count_or_depth = 1
        };
        GfxTexture *first = gfx_gpu_create_texture_info(gpu, &info);
        GfxTexture *second = first ? gfx_gpu_create_texture_info(gpu, &info) : NULL;
        if (!second) {
            if (first) gfx_gpu_release_texture(gpu, first);
            return;
        }
        for (unsigned i = 0; i < SDL_arraysize(ambient_light_textures); ++i)
            if (ambient_light_textures[i]) gfx_gpu_release_texture(gpu, ambient_light_textures[i]);
        ambient_light_textures[0] = first;
        ambient_light_textures[1] = second;
        ambient_light_w = w;
        ambient_light_h = h;
    }

    const unsigned source_h = target == disp ? DISP_H : height;
    if (ambient_light_pass(cmd, target, ambient_light_textures[0], width, source_h, height, w, h, 0, strength) &&
        ambient_light_pass(cmd, ambient_light_textures[0], ambient_light_textures[1], w, h, h, w, h, 1, strength))
        ambient_light_pass(cmd, ambient_light_textures[1], target, w, h, h, width, height, 2, strength);
}

void draw_post(GfxCmd *cmd, const Frame *f, float uniform[POST_FLOATS],
                      const FogHistoryKey *key, int low_resolution, SunFrame *solar)
{
    float view = uniform[POST_VIEW];
    GfxTexture *resolved_fog = NULL;

    /* The interactive dust sim only enables itself when it runs this frame. */
    uniform[POST_DUST_SIM + 3] = 0.0f;
    int froxel_mode = fog_froxel_mode();
    int froxel = froxel_mode != FOG_FROXEL_OFF && froxel_inject_pipe && froxel_scan_pipe &&
        froxel_raw[0] && froxel_raw[1] && froxel_integrated;
    /* Temporal history is only written on the froxel path; clear it here so the
       legacy path stays bit-identical to a build without it. The cloud shadow
       slots (POST_FOG_CLOUD_LAYER on) are filled per frame before draw_post and
       must survive. */
    memset(uniform + POST_FROXEL_PREV, 0,
           (POST_FOG_CLOUD_LAYER - POST_FROXEL_PREV) * sizeof(float));
    /* Same-frame A/B: the flag rides in a float nothing else uses (see
       POST_FROXEL_SPLIT). Always written so the legacy path stays bit-identical
       to a build without the split. */
    uniform[POST_FROXEL_SPLIT] =
        froxel_mode == FOG_FROXEL_SPLIT ? 1.0f : 0.0f;
    int wants_fog = (froxel || (fog_half && fog_pipe)) && fog_pipe &&
        uniform[114] > 1.5f &&
        uniform[POST_FOG_DENSITY] > 0.0f &&
        (view == 0.0f || view == 5.0f || view == 6.0f);
    /* Dust rides in the froxel atlas alone when the stage has no volumetric
       fog of its own; without the froxel path it is simply skipped. Either
       medium (ambient density or kicked density) keeps it on. */
    int dust_on = uniform[POST_DUST_COLOR + 3] > 0.0f ||
                  uniform[POST_DUST_KICK] > 0.0f;
    /* Publish whether our dust could replace the game's footstep puff: the
       path is available regardless of the kick window (see
       dust_path_available). port_footstep_mode() only uses it with
       ZOIDS_FOOTSTEP_DUST=1; by default the game's own puff is drawn. */
    if (view == 0.0f || view == 5.0f || view == 6.0f)
        SDL_SetAtomicInt(&footstep_dust_live, dust_path_available(f, froxel));
    int stage_fog = uniform[114] > 1.5f && uniform[POST_FOG_DENSITY] > 0.0f;
    if (dust_on && froxel && !stage_fog &&
        (view == 0.0f || view == 5.0f || view == 6.0f))
        wants_fog = 1;
    if (!froxel || !wants_fog)
        froxel_prev.valid = 0;

    const float *projection = uniform + POST_PROJECTION;
    const float *viewport = uniform + POST_VIEWPORT;

    int temporal = wants_fog && !froxel && fog_recording_picture &&
        surface_compare_mode < 0 && fog_temporal_available() &&
        key->source != 0 &&
        projection[0] == 0.0f &&
        projection[1] != 0.0f && projection[3] != 0.0f &&
        viewport[2] > 0.0f && viewport[3] > 0.0f &&
        viewport[5] > viewport[4] &&
        uniform[113] > 0.0f;

    uniform[POST_FOG_TEMPORAL] = (float)temporal;
    uniform[POST_PICTURE] = (float)((unsigned long)key->serial & 15u);
    uniform[130] = (float)(temporal
        ? port_config_volfog_temporal_steps()
        : port_config_volfog_steps());

    if (wants_fog) {
        uniform[POST_FOG_GRID] = (float)fog_grid_w();
        uniform[POST_FOG_GRID + 1] = (float)fog_grid_h();
    }
    /* Slice range in the same distance units march_volfog integrates. Dust
       with no stage fog range still needs a usable volume: 1 m to 3 km. */
    const int dust_only = dust_on && !stage_fog;
    const float froxel_zn = dust_only ? 1.0f : SDL_max(uniform[112], 1.0f);
    const float froxel_zf = dust_only ? 3000.0f
        : SDL_max(uniform[113] * 1.2f, froxel_zn * 1.0001f);
    if (froxel && wants_fog) {
        uniform[POST_FROXEL_X] = (float)FROXEL_X;
        uniform[POST_FROXEL_Y] = (float)FROXEL_Y;
        uniform[POST_FROXEL_Z] = (float)FROXEL_Z;
        uniform[POST_FROXEL_TILES] = (float)FROXEL_TILES;
        uniform[POST_FROXEL_ZNEAR] = froxel_zn;
        uniform[POST_FROXEL_ZFAR] = froxel_zf;
    }

    /* Reproject the medium, integrate it over today's slices, then accumulate
       those segments with two radix-8 prefix-scan passes. */
    if (froxel && wants_fog) {
        GfxTexture *cur = froxel_raw[froxel_raw_index];
        GfxTexture *prev = froxel_raw[1 - froxel_raw_index];
        GfxTexture *sim_texture = NULL;
        int history = froxel_history_valid(uniform, key, froxel_mode, froxel_zn,
                                           froxel_zf);
        /* Interactive ground dust: advance one step per game frame and feed
           the state texture to the inject through sampler 9. */
        if (dust_on && dust_sim_pipe && dust_sim_tex[0] && dust_sim_tex[1] &&
            dust_sim_requested()) {
            if (f->serial != dust_sim_serial)
                sim_texture = dust_sim_step(cmd, f, uniform);
            else if (dust_sim_ready)
                sim_texture = dust_sim_tex[dust_sim_index];
        }
        if (sim_texture) {
            uniform[POST_DUST_SIM] = dust_sim_min[0];
            uniform[POST_DUST_SIM + 1] = dust_sim_min[1];
            uniform[POST_DUST_SIM + 2] = 1.0f / DUST_SIM_SIZE;
            uniform[POST_DUST_SIM + 3] = 1.0f;
        }
        float jitter = fog_froxel_temporal_requested()
            ? froxel_halton(froxel_jitter_cycle) : 0.5f;
        froxel_fill_history(uniform, jitter, history);
        gfx_gpu_prof_begin(cmd, "fog");
        uniform[POST_FOG_GATHER] = 2.0f; /* inject */
        int ok = draw_froxel_pass(cmd, uniform, cur, froxel_integrated, history ? prev : NULL,
                                  sim_texture);
        gfx_gpu_prof_end(cmd);
        if (ok) {
            ++froxel_jitter_cycle;
            /* Next frame's history is the raw atlas just written. */
            froxel_snapshot(uniform, key, froxel_zn, froxel_zf, froxel_mode);
            /* Inject has finished reading prev, so reuse it for the first scan. */
            gfx_gpu_prof_begin(cmd, "fog_scan");
            ok = draw_froxel_scan_pass(cmd, uniform, prev, froxel_integrated, 1) &&
                 draw_froxel_scan_pass(cmd, uniform, froxel_integrated, prev, 8);
            gfx_gpu_prof_end(cmd);
            froxel_raw_index = 1 - froxel_raw_index;
        } else {
            froxel_prev.valid = 0;
        }
        uniform[POST_FOG_GATHER] = 0.0f;
        uniform[POST_FOG_RESOLVE] = (float)ok;
        resolved_fog = ok ? froxel_integrated : NULL;
    } else if (temporal && key->serial == fog_history.key.serial && fog_history_accept(uniform, key)) {
        /* Geometry interpolation can replay a source with a different alpha.
           Use its resolved fog without advancing the temporal history again. */
        resolved_fog = fog_history_texture[fog_history.index];
        uniform[POST_FOG_RESOLVE] = 1.0f;
        fog_picture_has_history = 1;
    } else if (wants_fog) {
        gfx_gpu_prof_begin(cmd, "fog");
        uniform[POST_FOG_GATHER] = 1.0f;
        uniform[POST_FOG_RESOLVE] = (float)draw_post_pass(cmd, uniform, 1, NULL, 0);
        uniform[POST_FOG_GATHER] = 0.0f;

        if (uniform[POST_FOG_RESOLVE] > 0.5f) {
            resolved_fog = fog_half;
            if (temporal) {
                GfxTexture *history = draw_fog_temporal(cmd, uniform, key);
                if (history) {
                    resolved_fog = history;
                } else {
                    /*
                     * Do not expose an unfiltered 12-step gather if the
                     * temporal pass cannot start. Regather with today's path.
                     */
                    uniform[POST_FOG_TEMPORAL] = 0.0f;
                    uniform[130] = (float)port_config_volfog_steps();
                    uniform[POST_FOG_GATHER] = 1.0f;
                    uniform[POST_FOG_RESOLVE] =
                        (float)draw_post_pass(cmd, uniform, 1, NULL, 0);
                    uniform[POST_FOG_GATHER] = 0.0f;
                    resolved_fog = uniform[POST_FOG_RESOLVE] > 0.5f
                        ? fog_half : NULL;
                }
            }
        } else {
            /* Full-resolution fallback also retains today's settings. */
            uniform[POST_FOG_TEMPORAL] = 0.0f;
            uniform[130] = (float)port_config_volfog_steps();
        }
        gfx_gpu_prof_end(cmd);
    }
    /* Without dust and the froxel path this frame the simulation does not run
       and the inject must not read it; the next run starts from a clean state. */
    if (!(froxel && wants_fog && dust_on)) {
        dust_sim_ready = 0;
        dust_sim_serial = -1;
    }

    if (uniform[POST_AO_STRENGTH] > 0.0f) {
        gfx_gpu_prof_begin(cmd, "gtao");
        if (!draw_gtao(cmd, uniform)) uniform[POST_AO_STRENGTH] = 0.0f;
        gfx_gpu_prof_end(cmd);
    }

    const float ssgi = ssgi_strength();
    if (ssgi > 0.0f && view == 0.0f && ssgi_pipe && copy_near && (key->source || f->fog_camera_valid) &&
        projection[0] == 0.0f && projection[1] > 0.0f && projection[3] > 0.0f &&
        viewport[2] > 0.0f && viewport[3] > 0.0f && viewport[5] > viewport[4]) {
        gfx_gpu_prof_begin(cmd, "ssgi");
        uniform[POST_SSGI] = draw_ssgi(cmd, uniform, key) ? ssgi : 0.0f;
        gfx_gpu_prof_end(cmd);
    } else if (ssgi_result()) {
        ssgi_reset();
    }
    gfx_gpu_prof_begin(cmd, "post");
    int post_ok = draw_post_pass(cmd, uniform, 0, resolved_fog, low_resolution);
    gfx_gpu_prof_end(cmd);
    if (post_ok && view == 0.0f) {
        /* Bloom on the texture the post pass just wrote, still before the
           upscaler, the 2D layer and any UI/HUD. */
        gfx_gpu_prof_begin(cmd, "bloom");
        GfxTexture *target = low_resolution ? world_post_color : disp;
        const unsigned target_w = low_resolution ? EFB_W : DISP_W;
        const unsigned target_h = low_resolution ? EFB_SHOWN_H : DISP_SHOWN_H;
        draw_bloom(cmd, target, target_w, target_h, f->visor_emission, uniform, solar);
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
        if (!f->garage.active && !port_menu_scene_active())
            draw_sun_shafts(cmd, target, target_w, target_h, uniform, uniform[8], solar);
#endif
        draw_ambient_light(cmd, target, target_w, target_h, port_dbg_menu_get_ambient_light());
        gfx_gpu_prof_end(cmd);
    } else if (!post_ok && fog_recording_picture) {
        fog_pending_ready = 0;
        fog_picture_has_history = 0;
        fog_history.valid = 0;
    }
}

#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
/* Geometry blends projected positions, not cameras. A rigid blend of the
   inverse views is the matching first-order reconstruction for small moves. */
void post_inv_view(float *dst, const float cur[3][4], const float prev[3][4],
                          int has_prev, float alpha)
{
    memcpy(dst, cur, 12 * sizeof(*dst));
    if (!has_prev || alpha >= 0.999f)
        return;

    float dot_back = 0, rotation = 0, eye_jump_sq = 0;
    for (int i = 0; i < 3; ++i) {
        dot_back += prev[i][2] * cur[i][2];
        float delta = cur[i][3] - prev[i][3];
        eye_jump_sq += delta * delta;
        for (int j = 0; j < 3; ++j)
            rotation += prev[i][j] * cur[i][j];
    }
    /* Match the stricter GX motion cut thresholds as well as checking forward. */
    if (!(dot_back > 0.5f && rotation >= 2.8f && eye_jump_sq <= 400.0f))
        return;

    float back[3], up[3], right[3];
    for (int i = 0; i < 3; ++i) {
        back[i] = prev[i][2] + alpha * (cur[i][2] - prev[i][2]);
        up[i] = prev[i][1] + alpha * (cur[i][1] - prev[i][1]);
    }
    norm3f(back);
    for (int i = 0; i < 3; ++i)
        right[i] = up[(i+1)%3] * back[(i+2)%3] - up[(i+2)%3] * back[(i+1)%3];
    norm3f(right);
    for (int i = 0; i < 3; ++i) {
        dst[4*i] = right[i];
        dst[4*i+1] = back[(i+1)%3] * right[(i+2)%3] - back[(i+2)%3] * right[(i+1)%3];
        dst[4*i+2] = back[i];
        dst[4*i+3] = prev[i][3] + alpha * (cur[i][3] - prev[i][3]);
    }
}

#endif

int post_camera_continuous(const float proj[7], const float prev[7],
                                  const float viewport[6], const float old_viewport[6])
{
    return memcmp(viewport, old_viewport, 6 * sizeof(float)) == 0 &&
           proj[0] == prev[0] &&
           fabsf(proj[1] - prev[1]) <= 0.2f * fabsf(prev[1]) &&
           fabsf(proj[3] - prev[3]) <= 0.2f * fabsf(prev[3]);
}


