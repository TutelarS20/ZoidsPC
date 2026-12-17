/* Renderer on SDL_GPU. The primitives decoded by the GX layer
   (port/game/gx_geom.c) are collected with their state for the whole frame and drawn when the
   game copies the EFB to the display (GXCopyDisp), into an offscreen "EFB" at EFB_SCALE times
   the GameCube's 640x480. Each retrace the window shows the last such frame, letterboxed 4:3.

   Primitives are expanded to triangle / line / point lists on the CPU; batches split where
   the pipeline state or the scissor changes. Pipelines are created on first use per state.

   EFB-to-texture copies (GXCopyTex) are recorded where they fall in the batch list. The EFB
   is then drawn in segments, as the hardware filled it: the batches up to a copy, the copy
   (a pass converting the region to the copy format into a render target that texture
   lookups of the destination return, port/src/gfx_tex.c), the clear if the copy asked for
   one, and on. Draws after the copy that sample it see it, as on the GameCube.

   --shot N[/P] --shots DIR: saves displayed frame N (and every P-th after) as a BMP. */
#include <stdlib.h>
#include <string.h>

#include <SDL3/SDL.h>

#include "port.h"
#include "config_file.h"
#include "gfx_internal.h"
#include "gfx_state.h"
#include "gfx_bloom_internal.h"
#include "gfx_device_internal.h"
#include "gfx_draw_internal.h"
#include "gfx_dust_internal.h"
#include "gfx_options_internal.h"
#include "gfx_particles_internal.h"
#include "gfx_pipeline_internal.h"
#include "gfx_post_internal.h"
#include "gfx_replay_internal.h"
#include "gfx_gpu.h"
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
#include "port_debug_menu_bridge.h"
#endif

#include "geom_vert.h"
#include "geom_tl_vert.h"
#include "shadow_depth_frag.h"
#include "shadow_clear_vert.h"
#include "shadow_depth_vert.h"
#include "shadow_tl_vert.h"
#include "geom_frag.h"
#ifdef ENABLE_DEBUG_MENU
#include "geom_profile_frag.h"
GfxShader *profile_flat_fs;
int profile_gx_audit;
#endif
#include "paint_frag.h"
#include "paint.h"
#include "copy_vert.h"
#include "copy_frag.h"
#include "fxaa_frag.h"
#include "post_vert.h"
#include "post_frag.h"
#include "froxel_scan_frag.h"
#include "dust_sim_frag.h"
#include "bloom_frag.h"
#include "glare_frag.h"
#include "solar_glare_frag.h"
#include "sun_shafts_frag.h"
#include "fog_temporal_frag.h"
#include "gtao_frag.h"
#include "gtao_blur_frag.h"
#include "ssgi_frag.h"
#include "ssgi_temporal_frag.h"
#include "ambient_light_frag.h"
#include "particle_depth_frag.h"
#include "particle_composite_frag.h"

#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
#include "sky_vert.h"
#include "sky_glare_probe_frag.h"
#include "sky_frag.h"
#include "sky_bake_frag.h"
#include "sky_cache_resolve_frag.h"
#include "sky_cached_frag.h"
#endif
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
#include "rain_vert.h"
#include "rain_frag.h"
#include "drift_vert.h"
#include "drift_frag.h"
#endif

GfxDevice *gpu;
SDL_Mutex *gfx_lock; /* the frame slots and the render targets (game thread and window) */
SDL_Condition *fsr_frame_ready;
GfxShader *vs, *raw_vs, *fs;
GfxShader *paint_fs;
GfxShader *shadow_vs, *shadow_raw_vs, *shadow_fs;
static GfxShader *copy_vs, *copy_fs;
GfxPipeline *copy_pipe;
GfxPipeline *scene_fade_pipe;
GfxPipeline *reactive_pipe, *fxaa_pipe;
GfxSampler *copy_near, *copy_linear;
static GfxShader *post_vs, *post_fs;
static void bloom_init(void);
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
static GfxShader *rain_vs, *rain_fs;
GfxPipeline *rain_pipe;
GfxPipeline *drift_pipe;
GfxSampler *rain_sampler;
#endif

/* ---- setup ------------------------------------------------------------------------------- */
static GfxShader *shader(const void *code, size_t size, GfxShaderStage stage, Uint32 samplers, Uint32 uniforms)
{
    GfxShaderInfo ci = {0};
    ci.num_samplers = samplers;
    ci.num_uniform_buffers = uniforms;
    ci.code = code;
    ci.code_size = size;
    ci.entrypoint = "main";
    ci.format = SDL_GPU_SHADERFORMAT_SPIRV;
    ci.stage = stage;
    return gfx_gpu_create_shader(gpu, &ci);
}

static int init_env_cube(void)
{
    GfxTextureCreateInfo ci = {0};
    ci.type = SDL_GPU_TEXTURETYPE_CUBE;
    ci.format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
    ci.usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER;
    ci.layer_count_or_depth = PORT_ENV_FACES;
    ci.num_levels = 1;
    ci.width = ci.height = 1;
    env_cube_fallback = gfx_gpu_create_texture_info(gpu, &ci);
    GfxSamplerCreateInfo sampler = {0};
    sampler.min_filter = sampler.mag_filter = SDL_GPU_FILTER_LINEAR;
    sampler.address_mode_u = sampler.address_mode_v = sampler.address_mode_w = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
    env_cube_sampler = gfx_gpu_create_sampler_info(gpu, &sampler);
    if (!env_cube_fallback || !env_cube_sampler)
        return 0;
    GfxCmd *cmd = gfx_gpu_acquire_command(gpu);
    if (!cmd) return 0;
    GfxColorTarget color = {0};
    color.texture = gfx_gpu_sdl_texture(env_cube_fallback);
    color.clear_color = env_clear;
    color.load_op = SDL_GPU_LOADOP_CLEAR;
    color.store_op = SDL_GPU_STOREOP_STORE;
    for (unsigned face = 0; face < PORT_ENV_FACES; ++face) {
        color.layer_or_depth_plane = face;
        GfxPass *pass = gfx_gpu_begin_render(cmd, &color, 1, NULL);
        if (!pass) {
            gfx_gpu_release_command(cmd);
            return 0;
        }
        gfx_gpu_end_render(pass);
    }
    if (!gfx_gpu_submit(cmd)) return 0;

    env_size = (unsigned)port_config_env_cubemap_size();
    ci.width = ci.height = env_size;
    env_cube = gfx_gpu_create_texture_info(gpu, &ci);
    ci.type = SDL_GPU_TEXTURETYPE_2D;
    ci.layer_count_or_depth = 1;
    ci.format = depth_format;
    ci.usage = SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET;
    env_cube_depth = gfx_gpu_create_texture_info(gpu, &ci);
    if (!env_cube || !env_cube_depth)
        port_log("gfx: live env cubemap targets unavailable: %s\n", SDL_GetError());
    env_valid_mask = env_generation = 0;
    last_env_serial = env_ready = 0;
    port_gfx_env_request_refresh();
    return 1;
}

static int init_fog_noise(void)
{
    GfxTextureCreateInfo ti = {0};
    ti.type = SDL_GPU_TEXTURETYPE_2D;
    ti.format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
    ti.usage = SDL_GPU_TEXTUREUSAGE_SAMPLER;
    ti.layer_count_or_depth = ti.num_levels = 1;
    ti.width = ti.height = 256;
    fog_noise = gfx_gpu_create_texture_info(gpu, &ti);

    GfxSamplerCreateInfo si = {0};
    si.min_filter = si.mag_filter = SDL_GPU_FILTER_LINEAR;
    si.address_mode_u = si.address_mode_v = si.address_mode_w = SDL_GPU_SAMPLERADDRESSMODE_REPEAT;
    fog_noise_sampler = gfx_gpu_create_sampler_info(gpu, &si);
    if (!fog_noise || !fog_noise_sampler)
        goto fail;

    static uint8_t pixels[256 * 256 * 4];
    static uint8_t r[256][256];
    for (unsigned y = 0; y < 256; ++y)
        for (unsigned x = 0; x < 256; ++x) {
            uint32_t n = x * 0x8da6b343u ^ y * 0xd8163841u;
            n ^= n >> 16; n *= 0x7feb352du; n ^= n >> 15;
            n *= 0x846ca68bu; n ^= n >> 16;
            r[y][x] = (uint8_t)(n >> 24);
        }
    for (unsigned y = 0; y < 256; ++y)
        for (unsigned x = 0; x < 256; ++x) {
            size_t i = ((size_t)y * 256 + x) * 4;
            pixels[i] = r[y][x];
            pixels[i + 1] = r[(y + 17) & 255][(x + 37) & 255];
            pixels[i + 2] = 0;
            pixels[i + 3] = 255;
        }

    GfxTransferInfo tci = {SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD, sizeof pixels};
    GfxTransfer *transfer = gfx_gpu_create_transfer(gpu, &tci);
    if (!transfer)
        goto fail;
    void *map = gfx_gpu_map_transfer(gpu, transfer, true);
    if (!map) {
        gfx_gpu_release_transfer(gpu, transfer);
        goto fail;
    }
    memcpy(map, pixels, sizeof pixels);
    gfx_gpu_unmap_transfer(gpu, transfer);
    GfxCmd *cmd = gfx_gpu_acquire_command(gpu);
    if (!cmd) {
        gfx_gpu_release_transfer(gpu, transfer);
        goto fail;
    }
    GfxPass *cp = gfx_gpu_begin_copy(cmd);
    if (!cp) {
        gfx_gpu_release_command(cmd);
        gfx_gpu_release_transfer(gpu, transfer);
        goto fail;
    }
    GfxTextureUpload src = {transfer, 0, 256, 256};
    gfx_gpu_upload_texture(cp, &src, fog_noise, 0);
    gfx_gpu_end_copy(cp);
    GfxFence *fence = gfx_gpu_submit_fence(cmd);
    if (!fence) {
        gfx_gpu_release_transfer(gpu, transfer);
        goto fail;
    }
    bool ready = gfx_gpu_wait_fence(gpu, fence);
    gfx_gpu_release_fence(gpu, fence);
    gfx_gpu_release_transfer(gpu, transfer);
    if (!ready)
        goto fail;
    return 1;

fail:
    if (fog_noise) {
        gfx_gpu_release_texture(gpu, fog_noise);
        fog_noise = NULL;
    }
    if (fog_noise_sampler) {
        gfx_gpu_release_sampler(gpu, fog_noise_sampler);
        fog_noise_sampler = NULL;
    }
    port_log("gfx: fog noise texture unavailable\n");
    return 0;
}

int port_gfx_init(GfxDevice *device)
{
    gpu = device;
    port_paint_set_gpu(device && port_renderer_vulkan());
    debug_view = getenv("ZOIDS_GFX_DEBUG") && atoi(getenv("ZOIDS_GFX_DEBUG"));
    tev_spec_enabled = device && port_renderer_vulkan() && getenv("ZOIDS_TEV_SPEC") &&
                       !strcmp(getenv("ZOIDS_TEV_SPEC"), "1");
    draw_merge_enabled = getenv("ZOIDS_DRAW_MERGE") && !strcmp(getenv("ZOIDS_DRAW_MERGE"), "1");
    vtx_cache_enabled = getenv("ZOIDS_VTX_CACHE") && !strcmp(getenv("ZOIDS_VTX_CACHE"), "1");
    vtx_cache_compare_enabled = getenv("ZOIDS_VTX_COMPARE") && !strcmp(getenv("ZOIDS_VTX_COMPARE"), "1");
    gfx_lock = SDL_CreateMutex();
    if (device && port_renderer_vulkan() && !fsr_frame_ready)
        fsr_frame_ready = SDL_CreateCondition();
    if (device) {
    vs = shader(geom_vert, sizeof geom_vert, SDL_GPU_SHADERSTAGE_VERTEX, 0, 1);
    if (port_config_gpu_tl() == 1)
        raw_vs = shader(geom_tl_vert, sizeof geom_tl_vert, SDL_GPU_SHADERSTAGE_VERTEX, 0, 3);
    fs = shader(geom_frag, sizeof geom_frag, SDL_GPU_SHADERSTAGE_FRAGMENT, PORT_GFX_TEX_MAPS + 1, 3);
    if (port_paint_gpu()) {
        paint_fs = shader(paint_frag, sizeof paint_frag, SDL_GPU_SHADERSTAGE_FRAGMENT, 9 + PAINT_LAYERS, 4);
        if (!paint_fs) port_fatal("paint: shader creation failed");
    }
#ifdef ENABLE_DEBUG_MENU
    profile_gx_audit = SDL_getenv("ZOIDS_PROF_GX_AUDIT") != NULL;
    if (profile_gx_audit)
        profile_flat_fs = shader(geom_profile_frag, sizeof geom_profile_frag, SDL_GPU_SHADERSTAGE_FRAGMENT, 0, 0);
#endif
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
    shadow_fs = shader(shadow_depth_frag, sizeof shadow_depth_frag, SDL_GPU_SHADERSTAGE_FRAGMENT, 0, 0);
    shadow_vs = shader(shadow_depth_vert, sizeof shadow_depth_vert, SDL_GPU_SHADERSTAGE_VERTEX, 0, 0);
    if (raw_vs)
        shadow_raw_vs = shader(shadow_tl_vert, sizeof shadow_tl_vert, SDL_GPU_SHADERSTAGE_VERTEX, 0, 1);
#endif
    if (!vs || !fs || (port_config_gpu_tl() == 1 && !raw_vs)) {
        port_log("gfx: shaders failed: %s\n", SDL_GetError());
        gpu = NULL;
        return 0;
    }
    }
    {
        float aspect = port_config_aspect();
        float scale = port_config_render_scale();
        /* the 2D layer at the world's resolution, but never under 2x (sharp text at 1x) */
        float ds = display_layer_scale(scale);
        EFB_W = apply_upscale_preset(port_config_upscaler(), aspect, &scale, &ds);
        EFB_SCALE = scale;
        DISP_SCALE = ds;
        EFB_H = px(EFB_SCALE, EFB_LINES);
        EFB_SHOWN_H = px(EFB_SCALE, 480);
        widen = (float)EFB_W / (640.0f * EFB_SCALE);
        DISP_W = wide_width(DISP_SCALE, aspect);
        DISP_H = px(DISP_SCALE, EFB_LINES);
        DISP_SHOWN_H = px(DISP_SCALE, 480);
    }
    /* report the chosen upscaler world bias at startup and whenever it changes */
    port_gfx_upscale_lod_bias();
    if (!device)
        return gfx_lock != NULL;
    depth_format = gfx_gpu_supports_format(gpu, SDL_GPU_TEXTUREFORMAT_D32_FLOAT, SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET)
                       ? SDL_GPU_TEXTUREFORMAT_D32_FLOAT : SDL_GPU_TEXTUREFORMAT_D24_UNORM;
    if (!init_env_cube()) {
        port_log("gfx: fallback env cubemap initialization failed: %s\n", SDL_GetError());
        gpu = NULL;
        return 0;
    }
    GfxTextureCreateInfo ti = {0};
    ti.type = SDL_GPU_TEXTURETYPE_2D;
    ti.format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
    ti.usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER;
    ti.width = EFB_W;
    ti.height = EFB_H;
    ti.layer_count_or_depth = 1;
    ti.num_levels = 1;
    efb = gfx_gpu_create_texture_info(gpu, &ti);
    ti.format = SDL_GPU_TEXTUREFORMAT_R16G16_FLOAT;
    efb_velocity = gfx_gpu_create_texture_info(gpu, &ti);
    ti.format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
    efb_coverage = gfx_gpu_create_texture_info(gpu, &ti);
    efb_effects = gfx_gpu_create_texture_info(gpu, &ti);
    ti.width = DISP_W;
    ti.height = DISP_H;
    disp = gfx_gpu_create_texture_info(gpu, &ti);
    ti.format = depth_format;
    ti.usage = SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET;
    disp_depth = gfx_gpu_create_texture_info(gpu, &ti);
    ti.width = EFB_W;
    ti.height = EFB_H;
    efb_depth_sampleable = gfx_gpu_supports_format(gpu, depth_format,
        SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER);
    if (efb_depth_sampleable)
        ti.usage |= SDL_GPU_TEXTUREUSAGE_SAMPLER;
    efb_depth = gfx_gpu_create_texture_info(gpu, &ti);
    if (!efb_depth && efb_depth_sampleable) {
        efb_depth_sampleable = 0;
        ti.usage = SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET;
        efb_depth = gfx_gpu_create_texture_info(gpu, &ti);
    }
    ti.width = ti.height = 512;
    ti.format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
    ti.usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER;
    portrait_texture = gfx_gpu_create_texture_info(gpu, &ti);
    ti.format = depth_format;
    ti.usage = SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET;
    portrait_depth = gfx_gpu_create_texture_info(gpu, &ti);
    ti.format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
    ti.usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER;
    portrait_precache_texture = gfx_gpu_create_texture_info(gpu, &ti);
    ti.format = depth_format;
    ti.usage = SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET;
    portrait_precache_depth = gfx_gpu_create_texture_info(gpu, &ti);
    shadow_atlas_size = port_config_shadow_map_size();
    SDL_SetAtomicInt(&live_atlas_size, shadow_atlas_size);
    shadow_depth_format = gfx_gpu_supports_format(gpu, SDL_GPU_TEXTUREFORMAT_D32_FLOAT,
        SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER) ?
        SDL_GPU_TEXTUREFORMAT_D32_FLOAT : SDL_GPU_TEXTUREFORMAT_D24_UNORM;
    ti.format = shadow_depth_format;
    ti.width = ti.height = (unsigned)shadow_atlas_size;
    ti.usage = SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER;
    shadow_atlas_sampleable = gfx_gpu_supports_format(gpu, shadow_depth_format, ti.usage);
    if (shadow_atlas_sampleable)
        shadow_atlas = gfx_gpu_create_texture_info(gpu, &ti);
    if (!shadow_atlas && shadow_depth_format == SDL_GPU_TEXTUREFORMAT_D32_FLOAT &&
        gfx_gpu_supports_format(gpu, SDL_GPU_TEXTUREFORMAT_D24_UNORM,
            SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER)) {
        shadow_depth_format = SDL_GPU_TEXTUREFORMAT_D24_UNORM;
        ti.format = shadow_depth_format;
        shadow_atlas_sampleable = 1;
        shadow_atlas = gfx_gpu_create_texture_info(gpu, &ti);
    }
    if (!shadow_atlas) {
        ti.usage = SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET;
        shadow_atlas = gfx_gpu_create_texture_info(gpu, &ti);
        shadow_atlas_sampleable = 0;
    }
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
    atlas_valid_mask = 0;
    last_shadow_serial = 0;
    if (shadow_atlas_sampleable)
        port_csm_request_refresh();
    shadow_clear_pipe = NULL;
    if (shadow_atlas_sampleable && shadow_fs && port_config_csm_stagger()) {
        GfxShader *clear_vs = shader(shadow_clear_vert, sizeof shadow_clear_vert,
                                     SDL_GPU_SHADERSTAGE_VERTEX, 0, 0);
        if (clear_vs) {
            GfxPipelineInfo ci = {0};
            ci.vertex_shader = (SDL_GPUShader *)clear_vs;
            ci.fragment_shader = (SDL_GPUShader *)shadow_fs;
            ci.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
            ci.rasterizer_state.fill_mode = SDL_GPU_FILLMODE_FILL;
            ci.rasterizer_state.cull_mode = SDL_GPU_CULLMODE_NONE;
            ci.rasterizer_state.enable_depth_clip = true;
            // Vulkan requires depth testing enabled to write depth.
            ci.depth_stencil_state.enable_depth_test = true;
            ci.depth_stencil_state.enable_depth_write = true;
            ci.depth_stencil_state.compare_op = SDL_GPU_COMPAREOP_ALWAYS;
            ci.target_info.depth_stencil_format = shadow_depth_format;
            ci.target_info.has_depth_stencil_target = true;
            shadow_clear_pipe = gfx_gpu_create_pipeline(gpu, &ci);
            gfx_gpu_release_shader(gpu, clear_vs);
        }
        if (!shadow_clear_pipe)
            port_log("gfx: CSM tile clear unavailable; redrawing all four tiles\n");
    }
#endif
    copy_vs = shader(copy_vert, sizeof copy_vert, SDL_GPU_SHADERSTAGE_VERTEX, 0, 1);
    copy_fs = shader(copy_frag, sizeof copy_frag, SDL_GPU_SHADERSTAGE_FRAGMENT, 1, 1);
    if (copy_vs && copy_fs) {
        GfxColorTargetDescription ct = {0};
        ct.format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
        GfxPipelineInfo ci = {0};
        ci.vertex_shader = (SDL_GPUShader *)copy_vs;
        ci.fragment_shader = (SDL_GPUShader *)copy_fs;
        ci.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
        ci.rasterizer_state.fill_mode = SDL_GPU_FILLMODE_FILL;
        ci.rasterizer_state.cull_mode = SDL_GPU_CULLMODE_NONE;
        ci.target_info.color_target_descriptions = &ct;
        ci.target_info.num_color_targets = 1;
        copy_pipe = gfx_gpu_create_pipeline(gpu, &ci);
        GfxColorTargetDescription mct = {0};
        mct.format = SDL_GPU_TEXTUREFORMAT_R8_UNORM;
        GfxPipelineInfo mci = ci;
        mci.target_info.color_target_descriptions = &mct;
        mci.target_info.num_color_targets = 1;
        reactive_pipe = gfx_gpu_create_pipeline(gpu, &mci);
        GfxShader *fxaa_fs = shader(fxaa_frag, sizeof fxaa_frag, SDL_GPU_SHADERSTAGE_FRAGMENT, 1, 1);
        if (fxaa_fs) {
            GfxPipelineInfo fxaa = ci;
            fxaa.fragment_shader = (SDL_GPUShader *)fxaa_fs;
            fxaa_pipe = gfx_gpu_create_pipeline(gpu, &fxaa);
            gfx_gpu_release_shader(gpu, fxaa_fs);
        }
        ct.blend_state.enable_blend = true;
        ct.blend_state.src_color_blendfactor = SDL_GPU_BLENDFACTOR_SRC_ALPHA;
        ct.blend_state.dst_color_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
        ct.blend_state.color_blend_op = SDL_GPU_BLENDOP_ADD;
        ct.blend_state.src_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ZERO;
        ct.blend_state.dst_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE;
        ct.blend_state.alpha_blend_op = SDL_GPU_BLENDOP_ADD;
        scene_fade_pipe = gfx_gpu_create_pipeline(gpu, &ci);
    }
    GfxSamplerCreateInfo sci = {0};
    sci.address_mode_u = sci.address_mode_v = sci.address_mode_w = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
    copy_near = gfx_gpu_create_sampler_info(gpu, &sci);
    sci.min_filter = sci.mag_filter = SDL_GPU_FILTER_LINEAR;
    copy_linear = gfx_gpu_create_sampler_info(gpu, &sci);
    post_vs = shader(post_vert, sizeof post_vert, SDL_GPU_SHADERSTAGE_VERTEX, 0, 1);
    post_fs = shader(post_frag, sizeof post_frag, SDL_GPU_SHADERSTAGE_FRAGMENT, 11, 1);
    if (post_vs && post_fs) {
        GfxColorTargetDescription pct = {0};
        pct.format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
        GfxPipelineInfo pci = {0};
        gfx_pipeline_shaders(&pci, post_vs, post_fs);
        pci.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
        pci.rasterizer_state.fill_mode = SDL_GPU_FILLMODE_FILL;
        pci.rasterizer_state.cull_mode = SDL_GPU_CULLMODE_NONE;
        pci.target_info.color_target_descriptions = &pct;
        pci.target_info.num_color_targets = 1;
        post_pipe = gfx_gpu_create_pipeline(gpu, &pci);
        if (post_pipe) {
            GfxShader *ambient_fs = shader(ambient_light_frag, sizeof ambient_light_frag,
                                          SDL_GPU_SHADERSTAGE_FRAGMENT, 1, 1);
            if (ambient_fs) {
                GfxColorTargetDescription target = {.format = SDL_GPU_TEXTUREFORMAT_R16G16B16A16_FLOAT};
                GfxPipelineInfo ambient = pci;
                gfx_pipeline_shaders(&ambient, post_vs, ambient_fs);
                ambient.target_info.color_target_descriptions = &target;
                ambient_light_filter_pipe = gfx_gpu_create_pipeline(gpu, &ambient);
                target.format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
                target.blend_state.enable_blend = true;
                target.blend_state.src_color_blendfactor = SDL_GPU_BLENDFACTOR_ONE;
                target.blend_state.dst_color_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_COLOR;
                target.blend_state.color_blend_op = SDL_GPU_BLENDOP_ADD;
                target.blend_state.src_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ZERO;
                target.blend_state.dst_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE;
                target.blend_state.alpha_blend_op = SDL_GPU_BLENDOP_ADD;
                ambient_light_composite_pipe = gfx_gpu_create_pipeline(gpu, &ambient);
                gfx_gpu_release_shader(gpu, ambient_fs);
            }
        }
        if (post_pipe && efb_depth_sampleable) {
            GfxPipeline **outputs[] = {&ssgi_pipe, &ssgi_temporal_pipe};
            GfxShader *shaders[] = {
                shader(ssgi_frag, sizeof ssgi_frag, SDL_GPU_SHADERSTAGE_FRAGMENT, 3, 1),
                shader(ssgi_temporal_frag, sizeof ssgi_temporal_frag, SDL_GPU_SHADERSTAGE_FRAGMENT, 3, 1)
            };
            GfxColorTargetDescription target = {.format = SDL_GPU_TEXTUREFORMAT_R16G16B16A16_FLOAT};
            for (unsigned i = 0; i < SDL_arraysize(shaders); ++i) {
                if (!shaders[i]) continue;
                GfxPipelineInfo pass = pci;
                gfx_pipeline_shaders(&pass, post_vs, shaders[i]);
                pass.target_info.color_target_descriptions = &target;
                *outputs[i] = gfx_gpu_create_pipeline(gpu, &pass);
                gfx_gpu_release_shader(gpu, shaders[i]);
            }
        }
        GfxTextureCreateInfo half_info = {
            .type = SDL_GPU_TEXTURETYPE_2D,
            .format = SDL_GPU_TEXTUREFORMAT_R16G16B16A16_FLOAT,
            .usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER,
            .width = fog_grid_w(),
            .height = fog_grid_h(),
            .layer_count_or_depth = 1,
            .num_levels = 1
        };
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
        if (post_pipe && efb_depth_sampleable && gfx_gpu_supports_format(gpu, half_info.format, half_info.usage)) {
            pct.format = half_info.format;
            fog_pipe = gfx_gpu_create_pipeline(gpu, &pci);
            if (fog_pipe) {
                fog_half = gfx_gpu_create_texture_info(gpu, &half_info);
                GfxTextureCreateInfo froxel_info = half_info;
                froxel_info.width = FROXEL_ATLAS_W;
                froxel_info.height = FROXEL_ATLAS_H;
                froxel_raw[0] = gfx_gpu_create_texture_info(gpu, &froxel_info);
                froxel_raw[1] = gfx_gpu_create_texture_info(gpu, &froxel_info);
                froxel_integrated = gfx_gpu_create_texture_info(gpu, &froxel_info);
                /* Interactive ground dust: two RGBA16F states, ping-pong. */
                GfxTextureCreateInfo dust_info = half_info;
                dust_info.width = DUST_SIM_RES;
                dust_info.height = DUST_SIM_RES;
                dust_sim_tex[0] = gfx_gpu_create_texture_info(gpu, &dust_info);
                dust_sim_tex[1] = gfx_gpu_create_texture_info(gpu, &dust_info);
                if (froxel_raw[0] && froxel_raw[1] && froxel_integrated) {
                    GfxColorTargetDescription inject_targets[] = {pct, pct};
                    GfxPipelineInfo inject = pci;
                    inject.target_info.color_target_descriptions = inject_targets;
                    inject.target_info.num_color_targets = SDL_arraysize(inject_targets);
                    froxel_inject_pipe = gfx_gpu_create_pipeline(gpu, &inject);
                    /* Slice integration: RGBA16F like the atlases, no depth, no
                       blend, one sampler and its own 32-byte uniform block. */
                    GfxShader *scan_fs = shader(froxel_scan_frag,
                                                sizeof froxel_scan_frag,
                                                SDL_GPU_SHADERSTAGE_FRAGMENT, 1, 1);
                    if (scan_fs) {
                        GfxPipelineInfo scan = pci;
                        gfx_pipeline_shaders(&scan, post_vs, scan_fs);
                        scan.target_info.color_target_descriptions = &pct;
                        scan.target_info.num_color_targets = 1;
                        froxel_scan_pipe = gfx_gpu_create_pipeline(gpu, &scan);
                        gfx_gpu_release_shader(gpu, scan_fs);
                    }
                    if (dust_sim_tex[0] && dust_sim_tex[1]) {
                        GfxShader *sim_fs = shader(dust_sim_frag,
                                                   sizeof dust_sim_frag,
                                                   SDL_GPU_SHADERSTAGE_FRAGMENT, 1, 1);
                        if (sim_fs) {
                            GfxPipelineInfo sim = pci;
                            gfx_pipeline_shaders(&sim, post_vs, sim_fs);
                            sim.target_info.color_target_descriptions = &pct;
                            sim.target_info.num_color_targets = 1;
                            dust_sim_pipe = gfx_gpu_create_pipeline(gpu, &sim);
                            gfx_gpu_release_shader(gpu, sim_fs);
                        }
                    }
                }
                if (!froxel_raw[0] || !froxel_raw[1] || !froxel_integrated ||
                    !froxel_scan_pipe || !froxel_inject_pipe) {
                    for (int i = 0; i < 2; ++i) {
                        if (froxel_raw[i])
                            gfx_gpu_release_texture(gpu, froxel_raw[i]);
                    }
                    if (froxel_integrated) gfx_gpu_release_texture(gpu, froxel_integrated);
                    if (froxel_scan_pipe) gfx_gpu_release_pipeline(gpu, froxel_scan_pipe);
                    if (froxel_inject_pipe) gfx_gpu_release_pipeline(gpu, froxel_inject_pipe);
                    froxel_raw[0] = froxel_raw[1] = froxel_integrated = NULL;
                    froxel_scan_pipe = froxel_inject_pipe = NULL;
                    froxel_prev.valid = 0;
                    port_log("gfx: froxel fog targets unavailable; using legacy path\n");
                } else {
                    /* New atlases: any history from the old ones is invalid. */
                    froxel_generation++;
                    froxel_raw_index = 0;
                    froxel_prev.valid = 0;
                    froxel_jitter_cycle = 0;
                    port_log("gfx: froxel fog volume %ux%ux%u, atlas %ux%u\n",
                             FROXEL_X, FROXEL_Y, FROXEL_Z,
                             FROXEL_ATLAS_W, FROXEL_ATLAS_H);
                }
                if (!froxel_scan_pipe || !dust_sim_tex[0] || !dust_sim_tex[1] ||
                    !dust_sim_pipe) {
                    /* The simulation is optional: without it the froxel dust
                       still blows, it just does not react to Zoids. */
                    for (int i = 0; i < 2; ++i) {
                        if (dust_sim_tex[i])
                            gfx_gpu_release_texture(gpu, dust_sim_tex[i]);
                        dust_sim_tex[i] = NULL;
                    }
                    if (dust_sim_pipe) gfx_gpu_release_pipeline(gpu, dust_sim_pipe);
                    dust_sim_pipe = NULL;
                    dust_sim_ready = 0;
                    dust_sim_have_min = 0;
                    dust_sim_serial = -1;
                    if (froxel_scan_pipe)
                        port_log("gfx: interactive dust sim unavailable\n");
                } else {
                    dust_sim_index = 0;
                    dust_sim_ready = 0;
                    dust_sim_have_min = 0;
                    dust_sim_serial = -1;
                    for (int i = 0; i < DUST_SIM_MAX_BRUSH; ++i)
                        dust_sim_last[i].valid = 0;
                    port_log("gfx: interactive dust sim %dx%d over %.0f units\n",
                             DUST_SIM_RES, DUST_SIM_RES, DUST_SIM_SIZE);
                }
            }
        }
        if (fog_half && copy_near &&
            gfx_gpu_supports_format(gpu, SDL_GPU_TEXTUREFORMAT_R32_FLOAT,
                                     half_info.usage)) {
            GfxShader *fs = shader(fog_temporal_frag, sizeof fog_temporal_frag,
                                  SDL_GPU_SHADERSTAGE_FRAGMENT, 4, 1);
            if (fs) {
                GfxColorTargetDescription targets[2] = {{0}};
                targets[0].format = SDL_GPU_TEXTUREFORMAT_R16G16B16A16_FLOAT;
                targets[1].format = SDL_GPU_TEXTUREFORMAT_R32_FLOAT;

                GfxPipelineInfo temporal = pci;
                gfx_pipeline_shaders(&temporal, post_vs, fs);
                temporal.target_info.color_target_descriptions = targets;
                temporal.target_info.num_color_targets = 2;
                fog_temporal_pipe = gfx_gpu_create_pipeline(gpu, &temporal);
                gfx_gpu_release_shader(gpu, fs);
            }

            if (fog_temporal_pipe) {
                for (int i = 0; i < 2; ++i) {
                    half_info.format = SDL_GPU_TEXTUREFORMAT_R16G16B16A16_FLOAT;
                    fog_history_texture[i] = gfx_gpu_create_texture_info(gpu, &half_info);
                    half_info.format = SDL_GPU_TEXTUREFORMAT_R32_FLOAT;
                    fog_depth_history[i] = gfx_gpu_create_texture_info(gpu, &half_info);
                }

                if (!fog_history_texture[0] || !fog_history_texture[1] ||
                    !fog_depth_history[0] || !fog_depth_history[1]) {
                    for (int i = 0; i < 2; ++i) {
                        if (fog_history_texture[i])
                            gfx_gpu_release_texture(gpu, fog_history_texture[i]);
                        if (fog_depth_history[i])
                            gfx_gpu_release_texture(gpu, fog_depth_history[i]);
                        fog_history_texture[i] = NULL;
                        fog_depth_history[i] = NULL;
                    }
                    port_log("gfx: temporal fog target allocation failed; using legacy fog\n");
                } else {
                    port_log("gfx: temporal fog enabled (%ux%u history)\n",
                             half_info.width, half_info.height);
                }
            }
        } else {
            port_log("gfx: temporal fog unavailable (missing half fog, nearest sampler or R32_FLOAT); using legacy fog\n");
        }
#endif
        half_info.format = SDL_GPU_TEXTUREFORMAT_R16G16_FLOAT;
        if (post_pipe && efb_depth_sampleable && copy_near &&
            gfx_gpu_supports_format(gpu, half_info.format, half_info.usage)) {
            pct.format = half_info.format;
            GfxShader *fs_ao = shader(gtao_frag, sizeof gtao_frag, SDL_GPU_SHADERSTAGE_FRAGMENT, 1, 1);
            GfxShader *fs_blur = shader(gtao_blur_frag, sizeof gtao_blur_frag, SDL_GPU_SHADERSTAGE_FRAGMENT, 1, 1);
            if (fs_ao) {
                gfx_pipeline_shaders(&pci, post_vs, fs_ao);
                gtao_pipe = gfx_gpu_create_pipeline(gpu, &pci);
                gfx_gpu_release_shader(gpu, fs_ao);
            }
            if (fs_blur) {
                gfx_pipeline_shaders(&pci, post_vs, fs_blur);
                gtao_blur_pipe = gfx_gpu_create_pipeline(gpu, &pci);
                gfx_gpu_release_shader(gpu, fs_blur);
            }
            if (gtao_pipe && gtao_blur_pipe) {
                gtao_raw = gfx_gpu_create_texture_info(gpu, &half_info);
                gtao_blur = gfx_gpu_create_texture_info(gpu, &half_info);
            }
        }
    }
    init_fog_noise();
    post_linear = gfx_gpu_create_sampler_info(gpu, &sci);
    bloom_init();
    port_log("gfx: volumetric fog path: %s; target %ux%u; steps %d\n",
             fog_half && fog_pipe ? (port_config_volfog_divisor() == 4 ?
                 "1/4-resolution + depth-aware resolve" : "1/2-resolution + depth-aware resolve") :
                                    "full-resolution fallback",
             fog_grid_w(), fog_grid_h(),
             port_config_volfog_steps());
    sci.min_filter = sci.mag_filter = SDL_GPU_FILTER_NEAREST;
    shadow_sampler = gfx_gpu_create_sampler_info(gpu, &sci);
    if (!post_pipe || !post_linear)
        port_log("gfx: post-processing unavailable: %s\n", SDL_GetError());
    if (!efb_depth_sampleable)
        port_log("gfx: EFB depth sampling unsupported; depth-dependent post effects disabled\n");
    else if (post_pipe && (!gtao_raw || !gtao_blur))
        port_log("gfx: GTAO targets or pipelines unavailable; ambient occlusion disabled\n");
    if (!copy_pipe || !copy_near || !copy_linear)
        port_log("gfx: EFB copies unavailable: %s\n", SDL_GetError());
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
    sky_vs = shader(sky_vert, sizeof sky_vert, SDL_GPU_SHADERSTAGE_VERTEX, 0, 0);
    sky_fs = shader(sky_frag, sizeof sky_frag, SDL_GPU_SHADERSTAGE_FRAGMENT, 0, 1);
    if (sky_vs && sky_fs) {
        GfxColorTargetDescription sct[4] = {{0}};
        sct[0].format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
        sct[1].format = SDL_GPU_TEXTUREFORMAT_R16G16_FLOAT;
        sct[1].blend_state.enable_color_write_mask = true;
        sct[1].blend_state.color_write_mask = 0;
        sct[2].format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
        sct[2].blend_state.enable_color_write_mask = true;
        sct[2].blend_state.color_write_mask = 0;
        sct[3] = sct[2];
        GfxPipelineInfo sci2 = {0};
        gfx_pipeline_shaders(&sci2, sky_vs, sky_fs);
        sci2.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
        sci2.rasterizer_state.fill_mode = SDL_GPU_FILLMODE_FILL;
        sci2.rasterizer_state.cull_mode = SDL_GPU_CULLMODE_NONE;
        sci2.depth_stencil_state.enable_depth_test = false;
        sci2.depth_stencil_state.enable_depth_write = false;
        sci2.target_info.color_target_descriptions = sct;
        sci2.target_info.num_color_targets = 4;
        sci2.target_info.depth_stencil_format = depth_format;
        sci2.target_info.has_depth_stencil_target = true;
        sky_pipe = gfx_gpu_create_pipeline(gpu, &sci2);
        sci2.target_info.num_color_targets = 1;
        sky_cube_pipe = gfx_gpu_create_pipeline(gpu, &sci2);
        /*
         * Independent directional sky cache. Never sample the stage
         * environment probe as the visible sky.
         */
        GfxShader *cached_fs = shader(sky_cached_frag,
                                     sizeof sky_cached_frag,
                                     SDL_GPU_SHADERSTAGE_FRAGMENT, 1, 1);
        GfxShader *bake_fs = shader(sky_bake_frag,
                                   sizeof sky_bake_frag,
                                   SDL_GPU_SHADERSTAGE_FRAGMENT, 1, 2);

        GfxPipelineInfo cached_ci = sci2;
        cached_ci.target_info.num_color_targets = 4;
        if (cached_fs) {
            gfx_pipeline_shaders(&cached_ci, sky_vs, cached_fs);
            sky_cached_pipe = gfx_gpu_create_pipeline(gpu, &cached_ci);
        }
        GfxTextureCreateInfo cache_info = sky_cache_info();

        if (bake_fs && fog_noise && fog_noise_sampler &&
            gfx_gpu_supports_format(gpu, cache_info.format,
                                    cache_info.usage)) {
            GfxShader *resolve_fs = shader(sky_cache_resolve_frag,
                                           sizeof sky_cache_resolve_frag,
                                           SDL_GPU_SHADERSTAGE_FRAGMENT, 2, 1);
            GfxColorTargetDescription bake_ct = {0};
            bake_ct.format = cache_info.format;

            GfxPipelineInfo bake_ci = sci2;
            gfx_pipeline_shaders(&bake_ci, sky_vs, bake_fs);
            bake_ci.target_info.color_target_descriptions = &bake_ct;
            bake_ci.target_info.num_color_targets = 1;
            bake_ci.target_info.has_depth_stencil_target = false;
            sky_bake_pipe = gfx_gpu_create_pipeline(gpu, &bake_ci);

            if (resolve_fs) {
                GfxPipelineInfo resolve_ci = bake_ci;
                gfx_pipeline_shaders(&resolve_ci, sky_vs, resolve_fs);
                sky_cache_resolve_pipe =
                    gfx_gpu_create_pipeline(gpu, &resolve_ci);
            }

            sky_resize_cache(port_config_cloud_quality());

            if (resolve_fs) gfx_gpu_release_shader(gpu, resolve_fs);
        }

        GfxSamplerCreateInfo cache_sampler = {0};
        cache_sampler.min_filter = cache_sampler.mag_filter =
            SDL_GPU_FILTER_LINEAR;
        cache_sampler.address_mode_u = SDL_GPU_SAMPLERADDRESSMODE_REPEAT;
        cache_sampler.address_mode_v = cache_sampler.address_mode_w =
            SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
        sky_cache_sampler =
            gfx_gpu_create_sampler_info(gpu, &cache_sampler);
        GfxSamplerCreateInfo phase_sampler = {0};
        phase_sampler.min_filter = phase_sampler.mag_filter =
            SDL_GPU_FILTER_NEAREST;
        phase_sampler.address_mode_u = phase_sampler.address_mode_v =
            phase_sampler.address_mode_w =
            SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
        sky_phase_sampler =
            gfx_gpu_create_sampler_info(gpu, &phase_sampler);

        if (cached_fs) gfx_gpu_release_shader(gpu, cached_fs);
        if (bake_fs) gfx_gpu_release_shader(gpu, bake_fs);

        if (!sky_cached_pipe || !sky_bake_pipe || !sky_cache_resolve_pipe ||
            !sky_cache[0] || !sky_cache[1] || !sky_phase_tex || !sky_cache_sampler ||
            !sky_phase_sampler)
            port_log("gfx: sky cache unavailable; using procedural sky\n");
        if (!sky_pipe)
            port_log("gfx: procedural sky pipeline failed: %s\n", SDL_GetError());
    }
#endif
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
    rain_vs = shader(rain_vert, sizeof rain_vert, SDL_GPU_SHADERSTAGE_VERTEX, 0, 1);
    rain_fs = shader(rain_frag, sizeof rain_frag, SDL_GPU_SHADERSTAGE_FRAGMENT, 1, 1);
    if (rain_vs && rain_fs) {
        GfxColorTargetDescription rct[1] = {{0}};
        rct[0].format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
        rct[0].blend_state.enable_blend = true;
        /* Premultiplied snow/splashes, additive glints for airborne rain. */
        rct[0].blend_state.src_color_blendfactor = SDL_GPU_BLENDFACTOR_ONE;
        rct[0].blend_state.dst_color_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
        rct[0].blend_state.color_blend_op = SDL_GPU_BLENDOP_ADD;
        rct[0].blend_state.src_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE;
        rct[0].blend_state.dst_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
        rct[0].blend_state.alpha_blend_op = SDL_GPU_BLENDOP_ADD;
        GfxPipelineInfo rpi = {0};
        gfx_pipeline_shaders(&rpi, rain_vs, rain_fs);
        rpi.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
        rpi.rasterizer_state.fill_mode = SDL_GPU_FILLMODE_FILL;
        rpi.rasterizer_state.cull_mode = SDL_GPU_CULLMODE_NONE;
        rpi.target_info.color_target_descriptions = rct;
        rpi.target_info.num_color_targets = 1;
        rain_pipe = gfx_gpu_create_pipeline(gpu, &rpi);
        GfxShader *drift_vs = shader(drift_vert, sizeof drift_vert, SDL_GPU_SHADERSTAGE_VERTEX, 0, 1);
        GfxShader *drift_fs = shader(drift_frag, sizeof drift_frag, SDL_GPU_SHADERSTAGE_FRAGMENT, 3, 1);
        if (drift_vs && drift_fs) {
            gfx_pipeline_shaders(&rpi, drift_vs, drift_fs);
            drift_pipe = gfx_gpu_create_pipeline(gpu, &rpi);
        }
    }
    GfxSamplerCreateInfo rsi = {0};
    rsi.address_mode_u = rsi.address_mode_v = rsi.address_mode_w = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
    rain_sampler = gfx_gpu_create_sampler_info(gpu, &rsi);
#endif
    if (!efb || !efb_velocity || !efb_coverage || !efb_effects || !efb_depth || !disp || !disp_depth || !gfx_tex_init(gpu)) {
        port_log("gfx: render targets failed: %s\n", SDL_GetError());
        gpu = NULL;
        return 0;
    }
    /* The first HUD and weapon effects appear after the countdown. Compile
       their Vulkan pipelines here, before replay can block the game thread.
       These use the regular shaders even when paint preparation is disabled. */
    if (PORT_IS_VS3 && port_renderer_vulkan()) {
        /* Match the vertex format available when GPU T&L is disabled. */
        const unsigned raw = raw_vs ? 1u << 19 : 0, mrt = 1u << 21, translucent = 1u << 27;
        const unsigned glow = port_config_emissive_glow() > 0 ? 1u << 31 : 0;
        const unsigned blend = 0x26278u;
        pipeline(0x263f8u); /* alpha-blended HUD, depth compare ALWAYS */
        pipeline(raw | mrt | translucent | glow | blend);
        pipeline(raw | mrt | translucent | glow | (blend & ~8u));
        if (particle_half_enabled()) {
            const unsigned half = 1u << 29;
            pipeline(raw | half | blend);
            pipeline(raw | half | 0x36278u);
        }
    }
    /* GX state for opaque and alpha-blended Zoid meshes. World draws use
       raw vertices and MRT, FARM portraits use a separate coverage target.
       Keep these flags in sync with the draw keys in gfx_draw.c. */
    if (paint_fs && g_port.prepare_paint && PORT_IS_VS3) {
        const unsigned paint = 1u << 26, portrait = 1u << 28;
        const unsigned world = (raw_vs ? 1u << 19 : 0) | (1u << 21) |
            (port_config_emissive_glow() > 0 ? 1u << 31 : 0);
        const unsigned opaque = 0x20178u, blend = 0x26278u;
        const unsigned velocity = 1u << 22, translucent = 1u << 27;
        const unsigned alpha_write = 1u << 18;
        const unsigned keys[] = {
            0x201f8u, /* FARM menu, depth compare ALWAYS */
            paint | world | velocity | opaque,
            paint | world | translucent | blend,
            paint | world | translucent | (blend & ~8u),
            paint | portrait | alpha_write | opaque,
            paint | portrait | alpha_write | blend,
            paint | portrait | alpha_write | (blend & ~8u)
        };
        for (unsigned i = 0; i < SDL_arraysize(keys); ++i)
            pipeline(keys[i]);
    }
    port_log("gfx: EFB %ux%u (%.3gx, %.3f wide), 2D %ux%u, depth %s\n", EFB_W, EFB_H, (double)EFB_SCALE, (double)widen, DISP_W, DISP_H,
             depth_format == SDL_GPU_TEXTUREFORMAT_D32_FLOAT ? "D32F" : "D24");
    return 1;
}

void port_gfx_init_offscreen(void)
{
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        port_log("gfx: SDL_Init failed: %s\n", SDL_GetError());
        return;
    }
    SDL_GPUDevice *d = SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_SPIRV, true, NULL);
    if (!d) {
        port_log("gfx: no GPU device: %s\n", SDL_GetError());
        return;
    }
    port_log("gfx: offscreen, GPU driver %s\n", SDL_GetGPUDeviceDriver(d));
    gfx_gpu_use_sdl(); /* also after a failed native Vulkan window initialization */
    if (port_gfx_init(gfx_gpu_sdl_device(d)))
        port_ui_init(gfx_gpu_sdl_device(d), SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM, NULL);
    port_gfx_init_debug_capture();
}

int particle_half_prepare(void)
{
    if (!particle_half_enabled() || particle_half_failed || !gpu || !efb_depth ||
        !efb_depth_sampleable || !post_vs || !copy_near)
        return 0;

    unsigned hw = (EFB_W + 1u) / 2u, hh = (EFB_H + 1u) / 2u;
    if (!hw || !hh)
        return 0;

    if (!particle_depth_pipe || !particle_composite_pipe) {
        GfxShader *depth_fs = shader(particle_depth_frag, sizeof particle_depth_frag,
                                     SDL_GPU_SHADERSTAGE_FRAGMENT, 1, 0);
        GfxShader *composite_fs = shader(particle_composite_frag, sizeof particle_composite_frag,
                                         SDL_GPU_SHADERSTAGE_FRAGMENT, 4, 0);
        if (depth_fs && !particle_depth_pipe) {
            GfxPipelineInfo ci = {0};
            gfx_pipeline_shaders(&ci, post_vs, depth_fs);
            ci.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
            ci.rasterizer_state.fill_mode = SDL_GPU_FILLMODE_FILL;
            ci.rasterizer_state.cull_mode = SDL_GPU_CULLMODE_NONE;
            ci.rasterizer_state.enable_depth_clip = true;
            ci.depth_stencil_state.enable_depth_test = true;
            ci.depth_stencil_state.enable_depth_write = true;
            ci.depth_stencil_state.compare_op = SDL_GPU_COMPAREOP_ALWAYS;
            ci.target_info.depth_stencil_format = depth_format;
            ci.target_info.has_depth_stencil_target = true;
            particle_depth_pipe = gfx_gpu_create_pipeline(gpu, &ci);
        }
        if (composite_fs && !particle_composite_pipe) {
            GfxColorTargetDescription targets[4] = {{0}};
            targets[0].format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
            targets[0].blend_state.enable_blend = true;
            targets[0].blend_state.src_color_blendfactor = SDL_GPU_BLENDFACTOR_ONE;
            targets[0].blend_state.dst_color_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
            targets[0].blend_state.color_blend_op = SDL_GPU_BLENDOP_ADD;
            targets[0].blend_state.src_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ZERO;
            targets[0].blend_state.dst_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE;
            targets[0].blend_state.alpha_blend_op = SDL_GPU_BLENDOP_ADD;
            targets[1].format = SDL_GPU_TEXTUREFORMAT_R16G16_FLOAT;
            targets[1].blend_state.enable_color_write_mask = true;
            targets[1].blend_state.color_write_mask = 0;
            targets[2].format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
            targets[2].blend_state.enable_color_write_mask = true;
            targets[2].blend_state.color_write_mask = SDL_GPU_COLORCOMPONENT_R |
                                                      SDL_GPU_COLORCOMPONENT_G |
                                                      SDL_GPU_COLORCOMPONENT_B;
            targets[2].blend_state.enable_blend = true;
            targets[2].blend_state.src_color_blendfactor = SDL_GPU_BLENDFACTOR_ONE;
            targets[2].blend_state.dst_color_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
            targets[2].blend_state.color_blend_op = SDL_GPU_BLENDOP_ADD;
            targets[2].blend_state.src_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ZERO;
            targets[2].blend_state.dst_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE;
            targets[2].blend_state.alpha_blend_op = SDL_GPU_BLENDOP_ADD;

            targets[3] = targets[0];
            GfxPipelineInfo ci = {0};
            gfx_pipeline_shaders(&ci, post_vs, composite_fs);
            ci.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
            ci.rasterizer_state.fill_mode = SDL_GPU_FILLMODE_FILL;
            ci.rasterizer_state.cull_mode = SDL_GPU_CULLMODE_NONE;
            ci.target_info.color_target_descriptions = targets;
            ci.target_info.num_color_targets = 4;
            particle_composite_pipe = gfx_gpu_create_pipeline(gpu, &ci);
        }
        if (depth_fs)
            gfx_gpu_release_shader(gpu, depth_fs);
        if (composite_fs)
            gfx_gpu_release_shader(gpu, composite_fs);
        if (!particle_depth_pipe || !particle_composite_pipe) {
            particle_half_fail("pipeline");
            return 0;
        }
    }

    if (particle_half_color && particle_half_depth && particle_half_cov &&
        particle_half_w == hw && particle_half_h == hh)
        return 1;

    particle_half_release();
    GfxTextureCreateInfo ti = {0};
    ti.type = SDL_GPU_TEXTURETYPE_2D;
    ti.width = hw;
    ti.height = hh;
    ti.layer_count_or_depth = 1;
    ti.num_levels = 1;
    ti.format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
    ti.usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER;
    particle_half_color = gfx_gpu_create_texture_info(gpu, &ti);
    /* Particle fog depth of the half-res surface: R = summed coverage alpha,
       G = summed alpha * log-coded distance (geom.frag writes it into the
       velocity output of this run). */
    ti.format = SDL_GPU_TEXTUREFORMAT_R16G16_FLOAT;
    particle_half_cov = gfx_gpu_create_texture_info(gpu, &ti);
    ti.format = depth_format;
    ti.usage = SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER;
    particle_half_depth = gfx_gpu_create_texture_info(gpu, &ti);
    if (!particle_half_color || !particle_half_depth || !particle_half_cov) {
        particle_half_release();
        particle_half_fail("targets");
        return 0;
    }
    particle_half_w = hw;
    particle_half_h = hh;
    return 1;
}

static GfxPipeline *create_glare_pipeline(const void *code, size_t size, unsigned samplers)
{
    GfxShader *fs = shader(code, size, SDL_GPU_SHADERSTAGE_FRAGMENT, samplers, 1);
    if (!fs)
        return NULL;
    GfxColorTargetDescription target = {.format = bloom_format};
    GfxPipelineInfo ci = {0};
    gfx_pipeline_shaders(&ci, post_vs, fs);
    ci.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
    ci.rasterizer_state.fill_mode = SDL_GPU_FILLMODE_FILL;
    ci.rasterizer_state.cull_mode = SDL_GPU_CULLMODE_NONE;
    ci.target_info.color_target_descriptions = &target;
    ci.target_info.num_color_targets = 1;
    GfxPipeline *pipe = gfx_gpu_create_pipeline(gpu, &ci);
    gfx_gpu_release_shader(gpu, fs);
    return pipe;
}

static void bloom_init(void)
{
    if (bloom_down_pipe || bloom_unavailable_logged || !gpu || !post_vs)
        return;
    const unsigned chain_usage =
        SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER;
    GfxShader *fs = shader(bloom_frag, sizeof bloom_frag,
                           SDL_GPU_SHADERSTAGE_FRAGMENT, 3, 1);
    if (!fs) {
        bloom_unavailable_logged = 1;
        port_log("gfx: bloom unavailable; bloom disabled: %s\n", SDL_GetError());
        return;
    }

    /* R11G11B10_UFLOAT is half the bandwidth when the device can render to
       it; otherwise (and if its pipelines fail, e.g. no blending) RGBA16F. */
    const GfxTextureFormat formats[2] = {
        SDL_GPU_TEXTUREFORMAT_R11G11B10_UFLOAT,
        SDL_GPU_TEXTUREFORMAT_R16G16B16A16_FLOAT
    };
    GfxPipeline *pipes[3] = {0};
    GfxTextureFormat chosen = GFX_TEXTUREFORMAT_INVALID;
    for (int attempt = 0; attempt < 2 && !pipes[0]; ++attempt) {
        if (!gfx_gpu_supports_format(gpu, formats[attempt], chain_usage))
            continue;
        GfxColorTargetDescription ct = {0};
        GfxPipelineInfo ci = {0};
        gfx_pipeline_shaders(&ci, post_vs, fs);
        ci.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
        ci.rasterizer_state.fill_mode = SDL_GPU_FILLMODE_FILL;
        ci.rasterizer_state.cull_mode = SDL_GPU_CULLMODE_NONE;
        ct.format = formats[attempt];
        ci.target_info.color_target_descriptions = &ct;
        ci.target_info.num_color_targets = 1;
        pipes[0] = gfx_gpu_create_pipeline(gpu, &ci);

        /* Up passes add onto the level below: ONE + ONE, alpha untouched. */
        ct.blend_state.enable_blend = true;
        ct.blend_state.src_color_blendfactor = GFX_BLENDFACTOR_ONE;
        ct.blend_state.dst_color_blendfactor = GFX_BLENDFACTOR_ONE;
        ct.blend_state.color_blend_op = GFX_BLENDOP_ADD;
        ct.blend_state.src_alpha_blendfactor = GFX_BLENDFACTOR_ZERO;
        ct.blend_state.dst_alpha_blendfactor = GFX_BLENDFACTOR_ONE;
        ct.blend_state.alpha_blend_op = GFX_BLENDOP_ADD;
        pipes[1] = gfx_gpu_create_pipeline(gpu, &ci);

        /* Composite adds rgb onto the RGBA8 post target and keeps its alpha. */
        ct = (GfxColorTargetDescription){0};
        ct.format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
        ct.blend_state.enable_blend = true;
        ct.blend_state.src_color_blendfactor = GFX_BLENDFACTOR_ONE;
        ct.blend_state.dst_color_blendfactor = GFX_BLENDFACTOR_ONE;
        ct.blend_state.color_blend_op = GFX_BLENDOP_ADD;
        ct.blend_state.src_alpha_blendfactor = GFX_BLENDFACTOR_ZERO;
        ct.blend_state.dst_alpha_blendfactor = GFX_BLENDFACTOR_ONE;
        ct.blend_state.alpha_blend_op = GFX_BLENDOP_ADD;
        ct.blend_state.enable_color_write_mask = true;
        ct.blend_state.color_write_mask = (Uint8)(GFX_COLORCOMPONENT_R |
            GFX_COLORCOMPONENT_G | GFX_COLORCOMPONENT_B);
        pipes[2] = gfx_gpu_create_pipeline(gpu, &ci);

        if (pipes[0] && pipes[1] && pipes[2]) {
            chosen = formats[attempt];
        } else {
            for (int i = 0; i < 3; ++i)
                if (pipes[i]) {
                    gfx_gpu_release_pipeline(gpu, pipes[i]);
                    pipes[i] = NULL;
                }
        }
    }
    gfx_gpu_release_shader(gpu, fs);

    if (chosen == GFX_TEXTUREFORMAT_INVALID) {
        bloom_unavailable_logged = 1;
        port_log("gfx: bloom pipelines unavailable; bloom disabled: %s\n", SDL_GetError());
        return;
    }
    bloom_format = chosen;
    bloom_down_pipe = pipes[0];
    bloom_up_pipe = pipes[1];
    bloom_composite_pipe = pipes[2];

    /* Light glare shares the bloom target format. */
    glare_pipe = create_glare_pipeline(glare_frag, sizeof glare_frag, 2);
    if (!glare_pipe)
        port_log("gfx: glare pipeline unavailable; light glare disabled: %s\n",
                 SDL_GetError());
    solar_glare_pipe = create_glare_pipeline(solar_glare_frag, sizeof solar_glare_frag, 2);
    if (!solar_glare_pipe)
        port_log("gfx: solar glare pipeline unavailable: %s\n", SDL_GetError());
    sun_shafts_pipe = create_glare_pipeline(sun_shafts_frag, sizeof sun_shafts_frag, 2);
    if (!sun_shafts_pipe)
        port_log("gfx: sun shafts pipeline unavailable: %s\n", SDL_GetError());
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
    solar_glare_probe_pipe = create_glare_pipeline(sky_glare_probe_frag, sizeof sky_glare_probe_frag, 0);
    if (!solar_glare_probe_pipe)
        port_log("gfx: direct sky solar probe unavailable: %s\n", SDL_GetError());
#endif

    port_log("gfx: bloom chain %s, %d levels from half the post target\n",
             chosen == SDL_GPU_TEXTUREFORMAT_R11G11B10_UFLOAT
                 ? "R11G11B10_UFLOAT" : "R16G16B16A16_FLOAT", BLOOM_LEVELS);
}
