#include "gfx_bloom_internal.h"
#include "gfx_device_internal.h"
#include "gfx_options_internal.h"
#include "gfx_post_internal.h"
#include "gfx_replay_internal.h"

#include <stdlib.h>
#include <math.h>
#include "config_file.h"
#include "port_debug_menu_bridge.h"

/* Dual-Kawase bloom chain: level 0 is half the post target, each further level
   half of the one before (1/2 .. 1/32 of the target); rebuilt on size change. */
static GfxTexture *bloom_chain[BLOOM_LEVELS];
static unsigned bloom_w, bloom_h; /* post target size the chain was built for */
GfxTextureFormat bloom_format;
GfxPipeline *bloom_down_pipe, *bloom_up_pipe, *bloom_composite_pipe;
int bloom_unavailable_logged;
/* Light glare modes share a quarter-resolution target. */
static GfxTexture *glare_target;
static unsigned glare_w, glare_h;
GfxPipeline *glare_pipe, *solar_glare_pipe;
GfxPipeline *sun_shafts_pipe;
static GfxTexture *sun_shafts_mask, *sun_shafts_color;
static unsigned sun_shafts_w, sun_shafts_h;
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
GfxPipeline *solar_glare_probe_pipe;
static GfxTexture *solar_glare_probe;
#endif
/* ---- Dual-Kawase bloom (SIGGRAPH 2015) ---------------------------------------------
   The scene is LDR, so the bright pass thresholds on 0..1 brightness with a
   soft knee. The chain starts at half the post target and each level halves
   again (1/2 .. 1/32); the up passes accumulate additively and the composite
   adds only rgb onto the post target, so alpha is left as it was. */

int bloom_env_off(void)
{
    static int cached = -1;
    if (cached < 0) {
        const char *value = SDL_getenv("ZOIDS_BLOOM");
        cached = value && !strcmp(value, "0");
    }
    return cached;
}

/* Tuning knobs, read once. The defaults keep the GameCube look from washing out. */
static void bloom_params(float *threshold, float *knee, float *intensity)
{
    static int initialized;
    static float t, k, i;
    if (!initialized) {
        t = 0.80f;
        k = 0.50f;
        i = 0.14f;
        const char *env = SDL_getenv("ZOIDS_BLOOM_THRESHOLD");
        if (env && *env) {
            float v = (float)atof(env);
            if (isfinite(v)) t = SDL_max(v, 0.0f);
        }
        env = SDL_getenv("ZOIDS_BLOOM_KNEE");
        if (env && *env) {
            float v = (float)atof(env);
            if (isfinite(v)) k = SDL_max(v, 0.0f);
        }
        env = SDL_getenv("ZOIDS_BLOOM_INTENSITY");
        if (env && *env) {
            float v = (float)atof(env);
            if (isfinite(v)) i = SDL_max(v, 0.0f);
        }
        initialized = 1;
    }
    *threshold = t;
    *knee = k;
    *intensity = i;
}

void bloom_release(void)
{
    for (int i = 0; i < BLOOM_LEVELS; ++i) {
        if (bloom_chain[i])
            gfx_gpu_release_texture(gpu, bloom_chain[i]);
        bloom_chain[i] = NULL;
    }
    if (glare_target)
        gfx_gpu_release_texture(gpu, glare_target);
    glare_target = NULL;
    if (sun_shafts_mask)
        gfx_gpu_release_texture(gpu, sun_shafts_mask);
    if (sun_shafts_color)
        gfx_gpu_release_texture(gpu, sun_shafts_color);
    sun_shafts_mask = sun_shafts_color = NULL;
    sun_shafts_w = sun_shafts_h = 0;
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
    if (solar_glare_probe)
        gfx_gpu_release_texture(gpu, solar_glare_probe);
    solar_glare_probe = NULL;
#endif
    glare_w = glare_h = 0;
    bloom_w = bloom_h = 0;
}

static int ensure_bloom_chain(unsigned target_w, unsigned target_h)
{
    if (bloom_chain[0] && bloom_w == target_w && bloom_h == target_h)
        return 1;
    if (!bloom_down_pipe || !bloom_up_pipe || !bloom_composite_pipe || !post_linear)
        return 0;
    GfxTexture *created[BLOOM_LEVELS] = {0};
    unsigned w = (target_w + 1u) / 2u, h = (target_h + 1u) / 2u;
    int ok = 1;
    for (int i = 0; i < BLOOM_LEVELS; ++i) {
        GfxTextureCreateInfo info = {
            .type = SDL_GPU_TEXTURETYPE_2D,
            .format = bloom_format,
            .usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER,
            .width = w ? w : 1u,
            .height = h ? h : 1u,
            .layer_count_or_depth = 1,
            .num_levels = 1
        };
        created[i] = gfx_gpu_create_texture_info(gpu, &info);
        if (!created[i]) {
            ok = 0;
            break;
        }
        w = (w + 1u) / 2u;
        h = (h + 1u) / 2u;
    }
    if (!ok) {
        for (int i = 0; i < BLOOM_LEVELS; ++i)
            if (created[i])
                gfx_gpu_release_texture(gpu, created[i]);
        if (!bloom_unavailable_logged) {
            bloom_unavailable_logged = 1;
            port_log("gfx: bloom targets unavailable; bloom disabled: %s\n", SDL_GetError());
        }
        return 0;
    }
    bloom_release();
    for (int i = 0; i < BLOOM_LEVELS; ++i)
        bloom_chain[i] = created[i];
    bloom_w = target_w;
    bloom_h = target_h;
    return 1;
}

/* Quarter of the post target (half of bloom level 0). Only allocated when
   light glare is enabled, so Off keeps today's memory use unchanged. */
static int ensure_glare_target(unsigned target_w, unsigned target_h)
{
    unsigned w = (target_w + 3u) / 4u, h = (target_h + 3u) / 4u;
    w = w ? w : 1u;
    h = h ? h : 1u;
    if (glare_target && glare_w == w && glare_h == h)
        return 1;
    GfxTextureCreateInfo info = {
        .type = SDL_GPU_TEXTURETYPE_2D,
        .format = bloom_format,
        .usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER,
        .width = w,
        .height = h,
        .layer_count_or_depth = 1,
        .num_levels = 1
    };
    GfxTexture *created = gfx_gpu_create_texture_info(gpu, &info);
    if (!created) {
        port_log("gfx: glare target unavailable; light glare disabled: %s\n",
                 SDL_GetError());
        return 0;
    }
    if (glare_target)
        gfx_gpu_release_texture(gpu, glare_target);
    glare_target = created;
    glare_w = w;
    glare_h = h;
    port_log("gfx: glare target %ux%u\n", w, h);
    return 1;
}

/* One bloom pass: src -> dst, with mode selecting the shader branch. tex_w/tex_h
   are the source texture's full size (for the texel step) and rect maps the
   destination viewport onto it; the post target may be taller than the rows
   the post pass wrote. */
static int bloom_pass(GfxCmd *cmd, GfxPipeline *pipe, GfxTexture *dst,
                      unsigned dst_w, unsigned dst_h, GfxTexture *src,
                      unsigned tex_w, unsigned tex_h, const float rect[4],
                      int mode, float prefilter_scene, const float knee[4],
                      float glow_gain, float composite_gain, GfxTexture *glare,
                      float glare_gain, SDL_GPULoadOp load_op)
{
    GfxColorTarget color = {0};
    color.texture = gfx_gpu_sdl_texture(dst);
    color.load_op = load_op;
    color.store_op = SDL_GPU_STOREOP_STORE;
    GfxPass *pass = gfx_gpu_begin_render(cmd, &color, 1, NULL);
    if (!pass) return 0;
    gfx_gpu_bind_pipeline(pass, pipe);
    GfxTextureSamplerBinding bindings[3] = {
        {src, post_linear}, {efb_coverage, post_linear},
        {glare ? glare : src, post_linear}
    };
    gfx_gpu_bind_fragment_samplers(pass, 0, bindings, 3);
    gfx_gpu_push_vertex_uniform(cmd, 0, rect, 4 * sizeof(float));
    /* The post target can be cropped to the visible rows, but coverage
       always includes the EFB's overscan. Map the same screen point to both. */
    const float coverage_y_scale = mode == 0 ? ((float)EFB_SHOWN_H / EFB_H) / rect[3] : 1.0f;
    struct { float texel[4], knee[4], params[4]; } u = {
        {1.0f / (float)tex_w, 1.0f / (float)tex_h, prefilter_scene, (float)mode},
        {knee[0], knee[1], knee[2], knee[3]},
        {glow_gain, composite_gain, glare_gain, coverage_y_scale}
    };
    gfx_gpu_push_fragment_uniform(cmd, 0, &u, sizeof u);
    GfxViewport vp = {0, 0, (float)dst_w, (float)dst_h, 0, 1};
    gfx_gpu_viewport(pass, &vp);
    gfx_gpu_draw(pass, 3, 1, 0, 0);
    gfx_gpu_end_render(pass);
    return 1;
}

/* One glare pass: bloom level 0 -> quarter-resolution streaks. */
static int glare_pass(GfxCmd *cmd, GfxTexture *src, unsigned src_w, unsigned src_h,
                      GfxTexture *dst, unsigned dst_w, unsigned dst_h, int high,
                      const float world_rect[4])
{
    GfxColorTarget color = {0};
    color.texture = gfx_gpu_sdl_texture(dst);
    color.load_op = SDL_GPU_LOADOP_DONT_CARE;
    color.store_op = SDL_GPU_STOREOP_STORE;
    GfxPass *pass = gfx_gpu_begin_render(cmd, &color, 1, NULL);
    if (!pass) return 0;
    gfx_gpu_bind_pipeline(pass, glare_pipe);
    GfxTextureSamplerBinding bindings[] = {{src, post_linear}, {efb, post_linear}};
    gfx_gpu_bind_fragment_samplers(pass, 0, bindings, SDL_arraysize(bindings));
    const float rect[4] = {0.0f, 0.0f, 1.0f, 1.0f};
    gfx_gpu_push_vertex_uniform(cmd, 0, rect, sizeof rect);
    struct { float texel[4], params[4], world_rect[4]; } u = {
        /* Reach is a fraction of the visible height, including with DLSS. */
        {1.0f / (float)src_w, 1.0f / (float)src_h,
         (float)src_h * (high ? 0.009f : 0.007f), 0.08f},
        {(float)port_config_glare_streaks(),
         port_config_glare_rotation() * (3.14159265f / 180.0f),
         high ? 12.0f : 8.0f, high ? 0.16f : 0.25f},
        {world_rect[0], world_rect[1], world_rect[2], world_rect[3]}
    };
    gfx_gpu_push_fragment_uniform(cmd, 0, &u, sizeof u);
    GfxViewport vp = {0, 0, (float)dst_w, (float)dst_h, 0, 1};
    gfx_gpu_viewport(pass, &vp);
    gfx_gpu_draw(pass, 3, 1, 0, 0);
    gfx_gpu_end_render(pass);
    return 1;
}

#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
/* The uncached sky uses the same cloud-opacity shader at the sun direction.
   This probe only runs in the direct sky path, where there is no cache alpha. */
static int update_solar_glare_probe(GfxCmd *cmd, const PortDbgSkyUBO *sky)
{
    if (!solar_glare_probe_pipe)
        return 0;
    if (!solar_glare_probe) {
        const GfxTextureCreateInfo info = {
            .type = SDL_GPU_TEXTURETYPE_2D,
            .format = bloom_format,
            .usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER,
            .width = 1, .height = 1, .layer_count_or_depth = 1, .num_levels = 1
        };
        solar_glare_probe = gfx_gpu_create_texture_info(gpu, &info);
        if (!solar_glare_probe)
            return 0;
    }
    GfxColorTarget color = {0};
    color.texture = gfx_gpu_sdl_texture(solar_glare_probe);
    color.load_op = SDL_GPU_LOADOP_DONT_CARE;
    color.store_op = SDL_GPU_STOREOP_STORE;
    GfxPass *pass = gfx_gpu_begin_render(cmd, &color, 1, NULL);
    if (!pass)
        return 0;
    gfx_gpu_bind_pipeline(pass, solar_glare_probe_pipe);
    const float rect[4] = {0.0f, 0.0f, 1.0f, 1.0f};
    gfx_gpu_push_vertex_uniform(cmd, 0, rect, sizeof rect);
    gfx_gpu_push_fragment_uniform(cmd, 0, sky, sizeof *sky);
    const GfxViewport vp = {0, 0, 1, 1, 0, 1};
    gfx_gpu_viewport(pass, &vp);
    gfx_gpu_draw(pass, 3, 1, 0, 0);
    gfx_gpu_end_render(pass);
    return 1;
}
#endif

static GfxTextureSamplerBinding sun_cloud_binding(GfxCmd *cmd, SunFrame *solar)
{
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
    if (!solar->clouds.texture) {
        if (solar->uniform.animation[2] > 0.5f)
            solar->clouds = (GfxTextureSamplerBinding){sky_cache[sky_cache_index], sky_cache_sampler};
        else if (update_solar_glare_probe(cmd, &solar->sky))
            solar->clouds = (GfxTextureSamplerBinding){solar_glare_probe, post_linear};
    }
#else
    (void)cmd;
#endif
    return solar->clouds;
}

static int solar_glare_pass(GfxCmd *cmd, SunFrame *solar, const float world_rect[4])
{
    GfxTextureSamplerBinding clouds = sun_cloud_binding(cmd, solar);
    if (!clouds.texture)
        return 0;
    GfxColorTarget color = {0};
    color.texture = gfx_gpu_sdl_texture(glare_target);
    color.load_op = SDL_GPU_LOADOP_DONT_CARE;
    color.store_op = SDL_GPU_STOREOP_STORE;
    GfxPass *pass = gfx_gpu_begin_render(cmd, &color, 1, NULL);
    if (!pass)
        return 0;
    gfx_gpu_bind_pipeline(pass, solar_glare_pipe);
    GfxTextureSamplerBinding bindings[] = {{efb_depth, copy_near}, clouds};
    gfx_gpu_bind_fragment_samplers(pass, 0, bindings, SDL_arraysize(bindings));
    const float rect[4] = {0.0f, 0.0f, 1.0f, 1.0f};
    gfx_gpu_push_vertex_uniform(cmd, 0, rect, sizeof rect);
    SolarGlareUniform u = solar->uniform;
    memcpy(u.world_rect, world_rect, sizeof u.world_rect);
    gfx_gpu_push_fragment_uniform(cmd, 0, &u, sizeof u);
    const GfxViewport vp = {0, 0, (float)glare_w, (float)glare_h, 0, 1};
    gfx_gpu_viewport(pass, &vp);
    gfx_gpu_draw(pass, 3, 1, 0, 0);
    gfx_gpu_end_render(pass);
    return 1;
}

/* Prefilter + glare + 4 downs + 4 ups + composite = up to 11 small passes. */
void draw_bloom(GfxCmd *cmd, GfxTexture *target, unsigned target_w,
                       unsigned target_h, float visor_emission, const float world_rect[4],
                       SunFrame *solar)
{
    if (!port_config_post_fx())
        return;
    const int scene_bloom = port_config_bloom() && !bloom_env_off();
    const int glow_level = visor_emission > 0.0f ? port_config_emissive_glow() : 0;
    const int glare_level = port_config_light_glare();
    const float glare_strength = port_config_glare_intensity() *
        port_dbg_menu_get_post_strength(PORT_DBG_POST_GLARE);
    const int classic_glare = glare_strength > 0.0f && glare_pipe &&
        (glare_level == PORT_LIGHT_GLARE_LOW || glare_level == PORT_LIGHT_GLARE_HIGH);
    const int solar_glare = glare_strength > 0.0f && solar_glare_pipe &&
        glare_level == PORT_LIGHT_GLARE_SOLAR_ANIME &&
        solar->uniform.sun[3] > 0.0f && efb_depth_sampleable && copy_near;
    /* Independent of scene bloom. Medium is tuned for a legible halo around
       subpixel lenses while the source/core remains the shader's LDR color. */
    static const float glow_gain[] = {0.0f, 0.65f, 1.20f, 1.80f};
    float threshold, knee, intensity;
    bloom_params(&threshold, &knee, &intensity);
    if (intensity <= 0.0f)
        intensity = 0.14f;
    const float scene_gain = scene_bloom ? intensity *
        port_dbg_menu_get_post_strength(PORT_DBG_POST_BLOOM) : 0.0f;
    const float visor_gain = glow_gain[glow_level] *
        port_dbg_menu_get_post_strength(PORT_DBG_POST_VISOR_GLOW);
    /* Keep the emitter's prefilter gain bounded as the scene bloom goes to zero. */
    const float composite_gain = visor_gain > 0.0f
        ? SDL_max(scene_gain, scene_bloom ? SDL_max(intensity, 0.14f) : 1.0f) : scene_gain;
    const float prefilter_scene = composite_gain > 0.0f ? scene_gain / composite_gain : 0.0f;
    const float emitter_gain = composite_gain > 0.0f ? visor_gain / composite_gain : 0.0f;
    const float glare_gain = glare_strength *
        (solar_glare ? 1.0f : glare_level == PORT_LIGHT_GLARE_HIGH ? 1.4f : 0.65f);
    if (composite_gain <= 0.0f && !classic_glare && !solar_glare)
        return;
    if (!ensure_bloom_chain(target_w, target_h))
        return;
    const float k[4] = {threshold, threshold - knee, 2.0f * knee,
                        0.25f / (knee + 1e-5f)};

    unsigned w = (target_w + 1u) / 2u, h = (target_h + 1u) / 2u;
    unsigned dims[BLOOM_LEVELS][2];
    for (int i = 0; i < BLOOM_LEVELS; ++i) {
        dims[i][0] = w ? w : 1u;
        dims[i][1] = h ? h : 1u;
        w = (w + 1u) / 2u;
        h = (h + 1u) / 2u;
    }

    /* disp keeps the EFB's overscan rows, so the post target's texture can be
       taller than the rows the post pass wrote; map only the written part. */
    const float full_rect[4] = {0.0f, 0.0f, 1.0f, 1.0f};
    const unsigned tex_w = target_w;
    const unsigned tex_h = target == disp ? DISP_H : target_h;
    const float pre_rect[4] = {0.0f, 0.0f, 1.0f,
                               (float)target_h / (float)tex_h};

    /* Classic glare reads level zero at the original input scale. */
    const float prefilter_first_scene = classic_glare ? 1.0f : prefilter_scene;
    const float prefilter_first_emitter = classic_glare
        ? visor_gain / (scene_bloom ? SDL_max(intensity, 0.14f) : 1.0f) : emitter_gain;
    if (!bloom_pass(cmd, bloom_down_pipe, bloom_chain[0], dims[0][0], dims[0][1],
                    target, tex_w, tex_h, pre_rect, 0, prefilter_first_scene,
                    k, prefilter_first_emitter, composite_gain,
                    NULL, 0.0f, SDL_GPU_LOADOP_DONT_CARE))
        return;
    /* Glare reads the prefiltered level 0 before the up passes add into it. */
    int glare_ok = 0;
    if ((classic_glare || solar_glare) && ensure_glare_target(target_w, target_h)) {
        if (solar_glare)
            glare_ok = solar_glare_pass(cmd, solar, world_rect);
        else
            glare_ok = glare_pass(cmd, bloom_chain[0], dims[0][0], dims[0][1], glare_target,
                                  glare_w, glare_h, glare_level == PORT_LIGHT_GLARE_HIGH, world_rect);
    }
    if (composite_gain > 0.0f) {
        if ((prefilter_first_scene != prefilter_scene || prefilter_first_emitter != emitter_gain) &&
            !bloom_pass(cmd, bloom_down_pipe, bloom_chain[0], dims[0][0], dims[0][1],
                        target, tex_w, tex_h, pre_rect, 0, prefilter_scene, k, emitter_gain,
                        composite_gain, NULL, 0.0f, SDL_GPU_LOADOP_DONT_CARE))
            return;
        for (int i = 0; i + 1 < BLOOM_LEVELS; ++i)
            if (!bloom_pass(cmd, bloom_down_pipe, bloom_chain[i + 1],
                            dims[i + 1][0], dims[i + 1][1], bloom_chain[i],
                            dims[i][0], dims[i][1], full_rect, 1, 0.0f, k, 0.0f, composite_gain,
                            NULL, 0.0f, SDL_GPU_LOADOP_DONT_CARE))
                return;
        for (int i = BLOOM_LEVELS - 1; i > 0; --i)
            if (!bloom_pass(cmd, bloom_up_pipe, bloom_chain[i - 1],
                            dims[i - 1][0], dims[i - 1][1], bloom_chain[i],
                            dims[i][0], dims[i][1], full_rect, 2, 0.0f, k, 0.0f, composite_gain,
                            NULL, 0.0f, SDL_GPU_LOADOP_LOAD))
                return;
    }
    bloom_pass(cmd, bloom_composite_pipe, target, target_w, target_h,
               bloom_chain[0], dims[0][0], dims[0][1], full_rect, 3, 0.0f, k,
               0.0f, composite_gain, glare_ok ? glare_target : NULL,
               glare_ok ? glare_gain : 0.0f, SDL_GPU_LOADOP_LOAD);
}

#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
typedef struct SunShaftsUniform {
    float screen[4], color[4], world_rect[4], forward[4], right[4], up[4], params[4];
    float projection1[4], viewport1[4];
} SunShaftsUniform;

static int ensure_sun_shafts_targets(unsigned target_w, unsigned target_h)
{
    const unsigned w = (target_w + 3u) / 4u;
    const unsigned h = (target_h + 3u) / 4u;
    if (sun_shafts_mask && sun_shafts_w == w && sun_shafts_h == h)
        return 1;
    const GfxTextureCreateInfo info = {
        .type = SDL_GPU_TEXTURETYPE_2D,
        .format = bloom_format,
        .usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER,
        .width = w, .height = h, .layer_count_or_depth = 1, .num_levels = 1
    };
    GfxTexture *mask = gfx_gpu_create_texture_info(gpu, &info);
    if (!mask)
        return 0;
    GfxTexture *color = gfx_gpu_create_texture_info(gpu, &info);
    if (!color) {
        gfx_gpu_release_texture(gpu, mask);
        return 0;
    }
    if (sun_shafts_mask)
        gfx_gpu_release_texture(gpu, sun_shafts_mask);
    if (sun_shafts_color)
        gfx_gpu_release_texture(gpu, sun_shafts_color);
    sun_shafts_mask = mask;
    sun_shafts_color = color;
    sun_shafts_w = w;
    sun_shafts_h = h;
    return 1;
}

static int sun_shafts_pass(GfxCmd *cmd, GfxTexture *dst, GfxTextureSamplerBinding source,
                           const SunShaftsUniform *u)
{
    GfxColorTarget color = {0};
    color.texture = gfx_gpu_sdl_texture(dst);
    color.load_op = SDL_GPU_LOADOP_DONT_CARE;
    color.store_op = SDL_GPU_STOREOP_STORE;
    GfxPass *pass = gfx_gpu_begin_render(cmd, &color, 1, NULL);
    if (!pass)
        return 0;
    gfx_gpu_bind_pipeline(pass, sun_shafts_pipe);
    GfxTextureSamplerBinding bindings[] = {source, {efb_depth, copy_near}};
    gfx_gpu_bind_fragment_samplers(pass, 0, bindings, SDL_arraysize(bindings));
    const float rect[4] = {0.0f, 0.0f, 1.0f, 1.0f};
    gfx_gpu_push_vertex_uniform(cmd, 0, rect, sizeof rect);
    gfx_gpu_push_fragment_uniform(cmd, 0, u, sizeof *u);
    const GfxViewport vp = {0, 0, (float)sun_shafts_w, (float)sun_shafts_h, 0, 1};
    gfx_gpu_viewport(pass, &vp);
    gfx_gpu_draw(pass, 3, 1, 0, 0);
    gfx_gpu_end_render(pass);
    return 1;
}

void draw_sun_shafts(GfxCmd *cmd, GfxTexture *target, unsigned target_w, unsigned target_h,
                            const float *post, float rain, SunFrame *solar)
{
    const float strength = port_dbg_menu_get_post_strength(PORT_DBG_POST_GODRAYS);
    if (strength <= 0.0f || !port_config_fog_godrays() || !sun_shafts_pipe || !bloom_composite_pipe ||
        !efb_depth_sampleable || !copy_near || solar->uniform.sun[3] <= 0.0f ||
        !ensure_sun_shafts_targets(target_w, target_h))
        return;
    GfxTextureSamplerBinding clouds = sun_cloud_binding(cmd, solar);
    if (!clouds.texture)
        return;
    SunShaftsUniform u = {0};
    memcpy(u.screen, solar->uniform.screen, sizeof u.screen);
    memcpy(u.color, solar->sky.sun_col, sizeof u.color);
    memcpy(u.world_rect, post, sizeof u.world_rect);
    memcpy(u.projection1, post + POST_PROJECTION + 4, sizeof u.projection1);
    memcpy(u.viewport1, post + POST_VIEWPORT + 4, sizeof u.viewport1);
    memcpy(u.forward, solar->sky.cam_fwd, sizeof u.forward);
    memcpy(u.right, solar->sky.cam_right, sizeof u.right);
    memcpy(u.up, solar->sky.cam_up, sizeof u.up);
    u.params[1] = solar->uniform.animation[2];
    float daylight = SDL_clamp((solar->uniform.sun[1] + 0.015f) / 0.075f, 0.0f, 1.0f);
    u.params[2] = solar->uniform.sun[3] * daylight * (1.0f - 0.80f * SDL_clamp(rain, 0.0f, 1.0f));
    if (!sun_shafts_pass(cmd, sun_shafts_mask, clouds, &u))
        return;
    u.params[0] = 1.0f;
    const GfxTextureSamplerBinding mask = {sun_shafts_mask, post_linear};
    if (!sun_shafts_pass(cmd, sun_shafts_color, mask, &u))
        return;
    const float rect[4] = {0.0f, 0.0f, 1.0f, 1.0f};
    const float knee[4] = {0};
    bloom_pass(cmd, bloom_composite_pipe, target, target_w, target_h,
               sun_shafts_color, sun_shafts_w, sun_shafts_h, rect, 3, 0.0f, knee,
               0.0f, strength, NULL, 0.0f, SDL_GPU_LOADOP_LOAD);
}
#endif

