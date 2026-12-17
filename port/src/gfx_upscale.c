#include "gfx_upscale_internal.h"
#include "gfx_device_internal.h"
#include "gfx_post_internal.h"
#include "gfx_publish_internal.h"
#include "gfx_present_internal.h"
#include "gfx_replay_internal.h"

#include <stdlib.h>
#include <math.h>
#include "config_file.h"

GfxTexture *world_post_color, *upscale_result, *upscale_depth, *upscale_velocity;
GfxTexture *reactive_mask;
static unsigned reactive_w, reactive_h;
uint64_t reactive_serial;
/* ZOIDS_DEBUG_VELOCITY=1: colour-coded copy of the motion vector target,
   saved next to the frame capture as frame_NNNNN_velocity.bmp. */
GfxTexture *debug_velocity_tex;
unsigned debug_velocity_w, debug_velocity_h;
int debug_velocity_enabled(void);
GfxTexture *debug_reactive_tex;
unsigned debug_reactive_w, debug_reactive_h;
int debug_reactive_enabled(void);
static unsigned world_post_w, world_post_h;
static unsigned upscale_input_w, upscale_input_h, upscale_output_w, upscale_output_h;
float world_jitter_x, world_jitter_y;
/* Replay into the EFB and display texture at alpha between the previous and current frame. */

int get_temporal_inputs(const Frame *f, PortFsrFrame *output)
{
    /* The battle fade is composited after reconstruction. Let the first
       arena frames initialize SR and frame generation under the loading
       overlay, before the camera is visible. Keep menu transitions gated. */
    if (!f->split || !efb_depth_sampleable || depth_format != SDL_GPU_TEXTUREFORMAT_D32_FLOAT ||
        f->generic_background || (!f->battle_scene && port_scene_fade_alpha() > 0.0f))
        return 0;
    const float *projection = NULL;
    const float (*inverse)[4] = NULL;
    float post_inverse[3][4];
    if (f->garage.valid && f->garage.depth_valid) {
        projection = f->garage.projection;
        inverse = f->garage.inv_view;
    } else if (f->fog_camera_valid) {
#ifdef ENABLE_DEBUG_MENU
        projection = f->rain.projection;
#else
        projection = f->post_projection;
#endif
        inverse = f->fog_inv_view;
    } else if (f->post_camera_valid &&
               fog_camera_inverse(f->post_camera_view, f->post_projection, f->post_viewport, post_inverse)) {
        /* The credits have a perspective camera but no battle weather frame. */
        projection = f->post_projection;
        inverse = post_inverse;
    }
    if (!projection || projection[0] != 0.0f || projection[3] <= 0.0f || projection[5] >= 0.0f)
        return 0;
    const float near_z = projection[6] / (projection[5] - 1.0f);
    const float far_z = projection[6] / projection[5];
    if (!isfinite(near_z) || !isfinite(far_z) || far_z <= near_z || near_z <= 0.0f)
        return 0;
    output->garage = f->garage.active;
    output->camera_near = near_z;
    output->camera_far = far_z;
    output->camera_fov = 2.0f * atanf(1.0f / projection[3]);
    output->frame_ms = SDL_clamp((float)(f->t - f->t_prev) * (1000.0f / TICKS_PER_SEC), 1.0f, 1000.0f);
    if (f->garage.valid && f->garage.depth_valid) {
        memcpy(output->view, f->garage.view, sizeof output->view);
        memcpy(output->prev_view, f->garage.view, sizeof output->prev_view);
        output->has_prev_view = 0;
    } else {
        memcpy(output->view, f->post_camera_view, sizeof output->view);
        memcpy(output->prev_view, f->post_camera_view_prev, sizeof output->prev_view);
        output->has_prev_view = f->has_post_camera_prev;
    }
    if (inverse) {
        for (int i = 0; i < 3; ++i) {
            output->position[i] = inverse[i][3];
            output->right[i] = inverse[i][0];
            output->up[i] = inverse[i][1];
            output->forward[i] = -inverse[i][2];
        }
    } else {
        output->right[0] = output->up[1] = 1.0f;
        output->forward[2] = -1.0f;
    }
    output->width = EFB_W;
    output->height = EFB_SHOWN_H;
    output->display_width = DISP_W;
    output->display_height = DISP_SHOWN_H;
    output->depth = efb_depth;
    output->velocity = efb_velocity;
    return 1;
}

/* Replace the world blit. With Post FX off, read the original EFB directly
   and clamp the filter footprint to the visible rows above overscan. */
int draw_fxaa(GfxCmd *cmd, GfxTexture *source, unsigned source_height)
{
    GfxColorTarget target = {0};
    target.texture = gfx_gpu_sdl_texture(disp);
    target.load_op = SDL_GPU_LOADOP_DONT_CARE;
    target.store_op = SDL_GPU_STOREOP_STORE;
    GfxPass *pass = gfx_gpu_begin_render(cmd, &target, 1, NULL);
    if (!pass) return 0;
    const float rect[] = {0, 0, 1, (float)EFB_SHOWN_H / source_height};
    const float dx = 0.5f / EFB_W, dy = 0.5f / source_height;
    const float bounds[] = {dx, dy, 1 - dx, rect[3] - dy};
    GfxViewport vp = {0, 0, (float)DISP_W, (float)DISP_SHOWN_H, 0, 1};
    GfxTextureSamplerBinding sampler = {source, copy_linear};
    gfx_gpu_viewport(pass, &vp);
    gfx_gpu_push_vertex_uniform(cmd, 0, rect, sizeof rect);
    gfx_gpu_push_fragment_uniform(cmd, 0, bounds, sizeof bounds);
    gfx_gpu_bind_pipeline(pass, fxaa_pipe);
    gfx_gpu_bind_fragment_samplers(pass, 0, &sampler, 1);
    gfx_gpu_draw(pass, 3, 1, 0, 0);
    gfx_gpu_end_render(pass);
    return 1;
}

int ensure_world_post_color(void)
{
    if (world_post_color && world_post_w == EFB_W && world_post_h == EFB_SHOWN_H)
        return 1;
    GfxTextureCreateInfo info = {
        .type = SDL_GPU_TEXTURETYPE_2D, .num_levels = 1, .layer_count_or_depth = 1,
        .width = EFB_W, .height = EFB_SHOWN_H, .format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM,
        .usage = SDL_GPU_TEXTUREUSAGE_SAMPLER | SDL_GPU_TEXTUREUSAGE_COLOR_TARGET
    };
    GfxTexture *color = gfx_gpu_create_texture_info(gpu, &info);
    if (!color)
        return 0;
    if (world_post_color)
        gfx_gpu_release_texture(gpu, world_post_color);
    world_post_color = color;
    world_post_w = EFB_W;
    world_post_h = EFB_SHOWN_H;
    return 1;
}

int ensure_temporal_targets(void)
{
    if (upscale_depth && upscale_velocity &&
        upscale_input_w == EFB_W && upscale_input_h == EFB_SHOWN_H)
        return 1;
    GfxTextureCreateInfo info = {
        .type = SDL_GPU_TEXTURETYPE_2D, .num_levels = 1, .layer_count_or_depth = 1,
        .width = EFB_W, .height = EFB_SHOWN_H,
        .format = SDL_GPU_TEXTUREFORMAT_R16G16_FLOAT,
        .usage = SDL_GPU_TEXTUREUSAGE_SAMPLER | SDL_GPU_TEXTUREUSAGE_COLOR_TARGET
    };
    GfxTexture *velocity = gfx_gpu_create_texture_info(gpu, &info);
    info.format = SDL_GPU_TEXTUREFORMAT_D32_FLOAT;
    info.usage = SDL_GPU_TEXTUREUSAGE_SAMPLER | SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET;
    GfxTexture *depth = gfx_gpu_create_texture_info(gpu, &info);
    if (!depth || !velocity) {
        if (depth) gfx_gpu_release_texture(gpu, depth);
        if (velocity) gfx_gpu_release_texture(gpu, velocity);
        return 0;
    }
    if (upscale_depth) gfx_gpu_release_texture(gpu, upscale_depth);
    if (upscale_velocity) gfx_gpu_release_texture(gpu, upscale_velocity);
    upscale_depth = depth;
    upscale_velocity = velocity;
    upscale_input_w = EFB_W; upscale_input_h = EFB_SHOWN_H;
    return 1;
}

int ensure_upscale_targets(unsigned width, unsigned height)
{
    if (upscale_result && upscale_output_w == width && upscale_output_h == height)
        return 1;
    const GfxTextureCreateInfo info = {
        .type = SDL_GPU_TEXTURETYPE_2D, .num_levels = 1, .layer_count_or_depth = 1,
        .width = width, .height = height,
        .format = SDL_GPU_TEXTUREFORMAT_R16G16B16A16_FLOAT,
        .usage = SDL_GPU_TEXTUREUSAGE_SAMPLER | SDL_GPU_TEXTUREUSAGE_COMPUTE_STORAGE_WRITE
    };
    GfxTexture *output = gfx_gpu_create_texture_info(gpu, &info);
    if (!output)
        return 0;
    if (upscale_result) gfx_gpu_release_texture(gpu, upscale_result);
    upscale_result = output;
    upscale_output_w = width; upscale_output_h = height;
    return 1;
}

/* FSR 3.1 reactive mask. The coverage target already accumulates the alpha of
   particle/effect draws (geom.frag coverage_out, particle_composite and the
   half-res particle run) with the same over-compositing as scene colour, so it
   is the reactive signal the upscaler wants at no extra draw cost. Resolve its
   red channel into an R8_UNORM image at the internal render size once per
   source frame. ZOIDS_FSR_REACTIVE=0 disables it for A/B captures. */
int fsr_reactive_enabled(void)
{
    static int cached = -1;
    if (cached < 0) {
        const char *value = SDL_getenv("ZOIDS_FSR_REACTIVE");
        cached = !(value && !strcmp(value, "0"));
    }
    return cached;
}

int ensure_reactive_mask(void)
{
    if (reactive_mask && reactive_w == EFB_W && reactive_h == EFB_SHOWN_H)
        return 1;
    GfxTextureCreateInfo info = {
        .type = SDL_GPU_TEXTURETYPE_2D, .num_levels = 1, .layer_count_or_depth = 1,
        .width = EFB_W, .height = EFB_SHOWN_H,
        .format = SDL_GPU_TEXTUREFORMAT_R8_UNORM,
        .usage = SDL_GPU_TEXTUREUSAGE_SAMPLER | SDL_GPU_TEXTUREUSAGE_COLOR_TARGET
    };
    GfxTexture *mask = gfx_gpu_create_texture_info(gpu, &info);
    if (!mask)
        return 0;
    if (reactive_mask)
        gfx_gpu_release_texture(gpu, reactive_mask);
    reactive_mask = mask;
    reactive_w = EFB_W;
    reactive_h = EFB_SHOWN_H;
    reactive_serial = 0;
    return 1;
}

/* Red channel of the EFB coverage target -> R8_UNORM reactive mask. The copy
   shader's R8 mode writes vec4(c.r); only the picture rows are kept, matching
   the blit that presents the EFB. */
void draw_reactive_mask(GfxCmd *cmd)
{
    if (!reactive_pipe || !reactive_mask || !efb_coverage || !copy_near)
        return;
    GfxColorTarget color = {0};
    color.texture = gfx_gpu_sdl_texture(reactive_mask);
    color.load_op = SDL_GPU_LOADOP_DONT_CARE;
    color.store_op = SDL_GPU_STOREOP_STORE;
    GfxPass *pass = gfx_gpu_begin_render(cmd, &color, 1, NULL);
    if (!pass)
        return;
    GfxTextureSamplerBinding tb = {efb_coverage, copy_near};
    struct {
        unsigned mode[4];
        float rect[4];
    } copy_u = {{0x28u, 0, 0, 0}, {0, 0, 1, (float)EFB_SHOWN_H / (float)EFB_H}};
    gfx_gpu_push_vertex_uniform(cmd, 0, copy_u.rect, sizeof copy_u.rect);
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
    gfx_gpu_push_fragment_uniform(cmd, 0, &copy_u, sizeof copy_u);
#else
    gfx_gpu_push_fragment_uniform(cmd, 0, copy_u.mode, sizeof copy_u.mode);
#endif
    gfx_gpu_bind_pipeline(pass, reactive_pipe);
    gfx_gpu_bind_fragment_samplers(pass, 0, &tb, 1);
    gfx_gpu_draw(pass, 3, 1, 0, 0);
    gfx_gpu_end_render(pass);
}

int debug_velocity_enabled(void)
{
    static int cached = -1;
    if (cached < 0) {
        const char *value = SDL_getenv("ZOIDS_DEBUG_VELOCITY");
        cached = value && !strcmp(value, "1");
    }
    return cached;
}

int ensure_debug_velocity(void)
{
    if (debug_velocity_tex && debug_velocity_w == EFB_W && debug_velocity_h == EFB_SHOWN_H)
        return 1;
    GfxTextureCreateInfo info = {
        .type = SDL_GPU_TEXTURETYPE_2D, .num_levels = 1, .layer_count_or_depth = 1,
        .width = EFB_W, .height = EFB_SHOWN_H,
        .format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM,
        .usage = SDL_GPU_TEXTUREUSAGE_SAMPLER | SDL_GPU_TEXTUREUSAGE_COLOR_TARGET
    };
    GfxTexture *tex = gfx_gpu_create_texture_info(gpu, &info);
    if (!tex)
        return 0;
    if (debug_velocity_tex)
        gfx_gpu_release_texture(gpu, debug_velocity_tex);
    debug_velocity_tex = tex;
    debug_velocity_w = EFB_W;
    debug_velocity_h = EFB_SHOWN_H;
    return 1;
}

/* Colour-coded motion vectors into an RGBA8 target (copy.frag mode 0x30), so
   the frame capture can include frame_NNNNN_velocity.bmp without a shader
   readback path. Red/green is the signed screen-space direction, brightness
   the length (2 internal pixels = full scale); static pixels stay black. */
void draw_debug_velocity(GfxCmd *cmd)
{
    if (!copy_pipe || !copy_near || !efb_velocity)
        return;
    GfxColorTarget color = {0};
    color.texture = gfx_gpu_sdl_texture(debug_velocity_tex);
    color.load_op = SDL_GPU_LOADOP_DONT_CARE;
    color.store_op = SDL_GPU_STOREOP_STORE;
    GfxPass *pass = gfx_gpu_begin_render(cmd, &color, 1, NULL);
    if (!pass)
        return;
    GfxTextureSamplerBinding tb = {efb_velocity, copy_near};
    struct {
        unsigned mode[4];
        float rect[4];
    } copy_u = {{0x30u, 0, 0, 0}, {0, 0, 1, (float)EFB_SHOWN_H / (float)EFB_H}};
    gfx_gpu_push_vertex_uniform(cmd, 0, copy_u.rect, sizeof copy_u.rect);
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
    gfx_gpu_push_fragment_uniform(cmd, 0, &copy_u, sizeof copy_u);
#else
    gfx_gpu_push_fragment_uniform(cmd, 0, copy_u.mode, sizeof copy_u.mode);
#endif
    gfx_gpu_bind_pipeline(pass, copy_pipe);
    gfx_gpu_bind_fragment_samplers(pass, 0, &tb, 1);
    gfx_gpu_draw(pass, 3, 1, 0, 0);
    gfx_gpu_end_render(pass);
}

int debug_reactive_enabled(void)
{
    static int cached = -1;
    if (cached < 0) {
        const char *value = SDL_getenv("ZOIDS_DEBUG_REACTIVE");
        cached = value && !strcmp(value, "1");
    }
    return cached;
}

int ensure_debug_reactive(void)
{
    if (debug_reactive_tex && debug_reactive_w == EFB_W && debug_reactive_h == EFB_SHOWN_H)
        return 1;
    GfxTextureCreateInfo info = {
        .type = SDL_GPU_TEXTURETYPE_2D, .num_levels = 1, .layer_count_or_depth = 1,
        .width = EFB_W, .height = EFB_SHOWN_H,
        .format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM,
        .usage = SDL_GPU_TEXTUREUSAGE_SAMPLER | SDL_GPU_TEXTUREUSAGE_COLOR_TARGET
    };
    GfxTexture *tex = gfx_gpu_create_texture_info(gpu, &info);
    if (!tex)
        return 0;
    if (debug_reactive_tex)
        gfx_gpu_release_texture(gpu, debug_reactive_tex);
    debug_reactive_tex = tex;
    debug_reactive_w = EFB_W;
    debug_reactive_h = EFB_SHOWN_H;
    return 1;
}

/* FSR reactive mask (R8) -> RGBA8 debug image: white means reactiveness 1. */
void draw_debug_reactive(GfxCmd *cmd)
{
    if (!copy_pipe || !copy_near || !reactive_mask)
        return;
    GfxColorTarget color = {0};
    color.texture = gfx_gpu_sdl_texture(debug_reactive_tex);
    color.load_op = SDL_GPU_LOADOP_DONT_CARE;
    color.store_op = SDL_GPU_STOREOP_STORE;
    GfxPass *pass = gfx_gpu_begin_render(cmd, &color, 1, NULL);
    if (!pass)
        return;
    GfxTextureSamplerBinding tb = {reactive_mask, copy_near};
    struct {
        unsigned mode[4];
        float rect[4];
    } copy_u = {{0x28u, 0, 0, 0}, {0, 0, 1, 1}};
    gfx_gpu_push_vertex_uniform(cmd, 0, copy_u.rect, sizeof copy_u.rect);
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
    gfx_gpu_push_fragment_uniform(cmd, 0, &copy_u, sizeof copy_u);
#else
    gfx_gpu_push_fragment_uniform(cmd, 0, copy_u.mode, sizeof copy_u.mode);
#endif
    gfx_gpu_bind_pipeline(pass, copy_pipe);
    gfx_gpu_bind_fragment_samplers(pass, 0, &tb, 1);
    gfx_gpu_draw(pass, 3, 1, 0, 0);
    gfx_gpu_end_render(pass);
}

float jitter_sample(unsigned index, unsigned base)
{    float value = 0, fraction = 1;    for (; index; index /= base) {
        fraction /= base;
        value += (index % base) * fraction;
    }
    return value - 0.5f;
}

