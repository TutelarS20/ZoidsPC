/* Half-resolution indirect lighting. Only temporal mode owns history. */
#include "gfx_post_internal.h"
#include "gfx_device_internal.h"
#include "gfx_replay_internal.h"
#include <string.h>

GfxPipeline *ssgi_pipe, *ssgi_temporal_pipe;
static struct {
    GfxTexture *raw, *history[2], *result;
    unsigned width, height;
    FogHistoryKey key;
    int valid, index;
} gi;

typedef struct {
    float camera[16], sizes[4], temporal[4];
} GiParams;

static void release_target(GfxTexture **texture)
{
    if (*texture) gfx_gpu_release_texture(gpu, *texture);
    *texture = NULL;
}

void ssgi_reset(void)
{
    release_target(&gi.raw);
    release_target(&gi.history[0]);
    release_target(&gi.history[1]);
    gi.result = NULL;
    gi.valid = 0;
}

GfxTexture *ssgi_result(void) { return gi.result; }

static int ensure_targets(unsigned width, unsigned height, int temporal)
{
    const GfxTextureCreateInfo info = {
        .type = SDL_GPU_TEXTURETYPE_2D, .format = SDL_GPU_TEXTUREFORMAT_R16G16B16A16_FLOAT,
        .usage = SDL_GPU_TEXTUREUSAGE_SAMPLER | SDL_GPU_TEXTUREUSAGE_COLOR_TARGET,
        .width = width, .height = height, .layer_count_or_depth = 1, .num_levels = 1
    };
    if (width != gi.width || height != gi.height) {
        ssgi_reset();
        gi.width = width;
        gi.height = height;
    }
    if (!gi.raw) gi.raw = gfx_gpu_create_texture_info(gpu, &info);
    if (!gi.raw) return 0;
    if (!temporal) gi.valid = 0;
    for (int i = 0; i < 2; ++i) {
        if (!temporal) release_target(&gi.history[i]);
        else if (!gi.history[i]) {
            gi.history[i] = gfx_gpu_create_texture_info(gpu, &info);
            if (!gi.history[i]) return 0;
        }
    }
    return 1;
}

static int draw_pass(GfxCmd *cmd, GfxPipeline *pipe, GfxTexture *target,
                     GfxTextureSamplerBinding inputs[3], const float *rect, const GiParams *params)
{
    GfxColorTarget color = {
        .texture = gfx_gpu_sdl_texture(target),
        .load_op = SDL_GPU_LOADOP_DONT_CARE, .store_op = SDL_GPU_STOREOP_STORE
    };
    GfxPass *pass = gfx_gpu_begin_render(cmd, &color, 1, NULL);
    if (!pass) return 0;
    const GfxViewport viewport = {0, 0, (float)gi.width, (float)gi.height, 0, 1};
    gfx_gpu_bind_pipeline(pass, pipe);
    gfx_gpu_bind_fragment_samplers(pass, 0, inputs, 3);
    gfx_gpu_push_vertex_uniform(cmd, 0, rect, 4 * sizeof(float));
    gfx_gpu_push_fragment_uniform(cmd, 0, params, sizeof *params);
    gfx_gpu_viewport(pass, &viewport);
    gfx_gpu_draw(pass, 3, 1, 0, 0);
    gfx_gpu_end_render(pass);
    return 1;
}

static int same_camera(const FogHistoryKey *key)
{
    const FogHistoryKey *old = &gi.key;
    return gi.valid && key->epoch == old->epoch && key->stage == old->stage &&
           key->generation == old->generation && key->source == old->source &&
           key->scene == old->scene && key->interpolate == old->interpolate;
}

int draw_ssgi(GfxCmd *cmd, const float *uniform, const FogHistoryKey *key)
{
    const int temporal = port_config_temporal_ssgi() && ssgi_temporal_pipe && efb_velocity;
    const unsigned w = EFB_W, h = EFB_SHOWN_H;
    if (!ensure_targets((w + 1) / 2, (h + 1) / 2, temporal)) {
        ssgi_reset();
        return 0;
    }
    const int same = same_camera(key);
    /* Repeated presentation must not feed the result back into itself. */
    if (same && key->serial == gi.key.serial && !key->interpolate) return 1;
    const int reuse = same && key->serial == gi.key.serial + 1;
    GiParams params = {
        .sizes = {(float)w, (float)h, (float)gi.width, (float)gi.height},
        .temporal = {temporal, reuse, (float)(key->serial & 31), 0}
    };
    memcpy(params.camera, uniform + POST_PROJECTION, sizeof params.camera);
    GfxTextureSamplerBinding gather[] = {
        {efb_depth, copy_near}, {efb, copy_near}, {efb_effects, copy_near}
    };
    gi.valid = 0;
    if (!draw_pass(cmd, ssgi_pipe, gi.raw, gather, uniform, &params)) return 0;
    gi.result = gi.raw;
    if (!temporal) return 1;

    GfxTextureSamplerBinding resolve[] = {
        {gi.raw, copy_near}, {reuse ? gi.history[gi.index] : gi.raw, post_linear},
        {efb_velocity, copy_near}
    };
    const int next = 1 - gi.index;
    if (draw_pass(cmd, ssgi_temporal_pipe, gi.history[next], resolve, uniform, &params)) {
        static int reported_history;
        if (reuse && !reported_history) {
            reported_history = 1;
            if (SDL_getenv("ZOIDS_GPU_PROF"))
                port_log("ssgi: temporal reprojection active at %ux%u, sources %ld -> %ld\n",
                         gi.width, gi.height, gi.key.serial, key->serial);
        }
        gi.index = next;
        gi.result = gi.history[next];
        gi.key = *key;
        gi.valid = 1;
    }
    return 1;
}
