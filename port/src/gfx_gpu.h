#ifndef ZOIDS_GFX_GPU_H
#define ZOIDS_GFX_GPU_H

#include <SDL3/SDL.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct GfxDevice GfxDevice;
typedef struct GfxTexture GfxTexture;
typedef struct GfxSampler GfxSampler;
typedef struct GfxBuffer GfxBuffer;
typedef struct GfxTransfer GfxTransfer;
typedef struct GfxPipeline GfxPipeline;
typedef struct GfxShader GfxShader;
typedef struct GfxCmd GfxCmd;
typedef struct GfxPass GfxPass;
typedef struct GfxFence GfxFence;

typedef SDL_GPUGraphicsPipelineCreateInfo GfxPipelineInfo;
typedef SDL_GPUShaderCreateInfo GfxShaderInfo;
typedef SDL_GPUBufferCreateInfo GfxBufferInfo;
typedef SDL_GPUColorTargetInfo GfxColorTarget;
typedef SDL_GPUDepthStencilTargetInfo GfxDepthTarget;
typedef SDL_GPUViewport GfxViewport;
typedef SDL_Rect GfxRect;
typedef SDL_GPUBlitInfo GfxBlitInfo;
typedef SDL_GPUBufferBinding GfxVertexBinding;
typedef SDL_GPUVertexBufferDescription GfxVertexBufferDescription;
typedef SDL_GPUVertexAttribute GfxVertexAttribute;
typedef SDL_GPUColorTargetDescription GfxColorTargetDescription;
typedef SDL_GPUTextureCreateInfo GfxTextureCreateInfo;
typedef SDL_GPUSamplerCreateInfo GfxSamplerCreateInfo;
typedef SDL_GPUTextureSamplerBinding GfxSdlTextureSamplerBinding;
typedef SDL_GPUTextureFormat GfxTextureFormat;
typedef SDL_GPUBlendFactor GfxBlendFactor;
typedef SDL_GPUShaderStage GfxShaderStage;

/* Descriptor values shared by the graphics backends. */
#define GFX_TEXTUREFORMAT_INVALID SDL_GPU_TEXTUREFORMAT_INVALID
#define GFX_TEXTUREFORMAT_R8G8B8A8_UNORM SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM
#define GFX_TEXTUREFORMAT_R16G16_FLOAT SDL_GPU_TEXTUREFORMAT_R16G16_FLOAT
#define GFX_TEXTUREUSAGE_COLOR_TARGET SDL_GPU_TEXTUREUSAGE_COLOR_TARGET
#define GFX_SHADERFORMAT_SPIRV SDL_GPU_SHADERFORMAT_SPIRV
#define GFX_SHADERSTAGE_VERTEX SDL_GPU_SHADERSTAGE_VERTEX
#define GFX_SHADERSTAGE_FRAGMENT SDL_GPU_SHADERSTAGE_FRAGMENT
#define GFX_VERTEXINPUTRATE_VERTEX SDL_GPU_VERTEXINPUTRATE_VERTEX
#define GFX_VERTEXELEMENTFORMAT_FLOAT2 SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2
#define GFX_VERTEXELEMENTFORMAT_UBYTE4_NORM SDL_GPU_VERTEXELEMENTFORMAT_UBYTE4_NORM
#define GFX_COLORCOMPONENT_R SDL_GPU_COLORCOMPONENT_R
#define GFX_COLORCOMPONENT_G SDL_GPU_COLORCOMPONENT_G
#define GFX_COLORCOMPONENT_B SDL_GPU_COLORCOMPONENT_B
#define GFX_BLENDOP_ADD SDL_GPU_BLENDOP_ADD
#define GFX_BLENDOP_REVERSE_SUBTRACT SDL_GPU_BLENDOP_REVERSE_SUBTRACT
#define GFX_BLENDFACTOR_ZERO SDL_GPU_BLENDFACTOR_ZERO
#define GFX_BLENDFACTOR_ONE SDL_GPU_BLENDFACTOR_ONE
#define GFX_BLENDFACTOR_SRC_ALPHA SDL_GPU_BLENDFACTOR_SRC_ALPHA
#define GFX_BLENDFACTOR_ONE_MINUS_SRC_ALPHA SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA
#define GFX_BLENDFACTOR_DST_ALPHA SDL_GPU_BLENDFACTOR_DST_ALPHA
#define GFX_BLENDFACTOR_ONE_MINUS_DST_ALPHA SDL_GPU_BLENDFACTOR_ONE_MINUS_DST_ALPHA
#define GFX_BLENDFACTOR_SRC_COLOR SDL_GPU_BLENDFACTOR_SRC_COLOR
#define GFX_BLENDFACTOR_ONE_MINUS_SRC_COLOR SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_COLOR
#define GFX_BLENDFACTOR_DST_COLOR SDL_GPU_BLENDFACTOR_DST_COLOR
#define GFX_BLENDFACTOR_ONE_MINUS_DST_COLOR SDL_GPU_BLENDFACTOR_ONE_MINUS_DST_COLOR
#define GFX_PRIMITIVETYPE_TRIANGLELIST SDL_GPU_PRIMITIVETYPE_TRIANGLELIST
#define GFX_FILLMODE_FILL SDL_GPU_FILLMODE_FILL
#define GFX_CULLMODE_NONE SDL_GPU_CULLMODE_NONE
#define GFX_FRONTFACE_COUNTER_CLOCKWISE SDL_GPU_FRONTFACE_COUNTER_CLOCKWISE
#define GFX_SAMPLECOUNT_1 SDL_GPU_SAMPLECOUNT_1
#define GFX_SAMPLERADDRESSMODE_CLAMP_TO_EDGE SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE
#define GFX_FILTER_LINEAR SDL_GPU_FILTER_LINEAR
#define GFX_FILTER_NEAREST SDL_GPU_FILTER_NEAREST
#define GFX_SAMPLERMIPMAPMODE_LINEAR SDL_GPU_SAMPLERMIPMAPMODE_LINEAR
#define GFX_SAMPLERMIPMAPMODE_NEAREST SDL_GPU_SAMPLERMIPMAPMODE_NEAREST
#define GFX_TRANSFERBUFFERUSAGE_UPLOAD SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD
#define GFX_BUFFERUSAGE_VERTEX SDL_GPU_BUFFERUSAGE_VERTEX
#define GFX_BUFFERUSAGE_INDEX SDL_GPU_BUFFERUSAGE_INDEX
/* Command-local geometry: cycle a full upload at offset zero before each use. */
#define GFX_BUFFERUSAGE_STREAM (1u << 31)
#define GFX_TEXTUREUSAGE_SAMPLER SDL_GPU_TEXTUREUSAGE_SAMPLER
#define GFX_LOADOP_LOAD SDL_GPU_LOADOP_LOAD
#define GFX_STOREOP_STORE SDL_GPU_STOREOP_STORE

/* Store opaque handles in the shared SDL-layout descriptors. */
static inline void gfx_pipeline_shaders(GfxPipelineInfo *info, GfxShader *vs, GfxShader *fs)
{
    info->vertex_shader = (SDL_GPUShader *)vs;
    info->fragment_shader = (SDL_GPUShader *)fs;
}
static inline GfxVertexBinding gfx_buffer_binding(GfxBuffer *buffer, uint32_t offset)
{
    GfxVertexBinding binding = {(SDL_GPUBuffer *)buffer, offset};
    return binding;
}
static inline void gfx_color_target_texture(GfxColorTarget *color, GfxTexture *texture)
{
    color->texture = (SDL_GPUTexture *)texture;
}

typedef struct { unsigned width, height, levels, usage; } GfxTextureInfo;
typedef struct { GfxTexture *texture; GfxSampler *sampler; } GfxTextureSamplerBinding;
typedef struct { unsigned usage, size; } GfxTransferInfo;
typedef struct { GfxTransfer *transfer; uint32_t offset; unsigned width, height, x, y; } GfxTextureUpload;
typedef struct { GfxTexture *texture; unsigned level, width, height; } GfxTextureTarget;
typedef struct { float min_lod, max_lod, bias; unsigned mag_filter, min_filter, mipmap_mode, address_u, address_v, address_w; bool enable_anisotropy; float max_anisotropy; } GfxSamplerInfo;

/* Fragment specialization constants. The SDL backend ignores them. */
typedef struct { uint32_t id; uint32_t value; } GfxSpecializationConstant;

typedef struct GfxGpuBackend {
    GfxTexture *(*create_texture)(GfxDevice *, const GfxTextureInfo *);
    GfxTexture *(*create_texture_info)(GfxDevice *, const GfxTextureCreateInfo *);
    void (*release_texture)(GfxDevice *, GfxTexture *);
    GfxSampler *(*create_sampler)(GfxDevice *, const GfxSamplerInfo *);
    GfxSampler *(*create_sampler_info)(GfxDevice *, const GfxSamplerCreateInfo *);
    void (*release_sampler)(GfxDevice *, GfxSampler *);
    GfxTransfer *(*create_transfer)(GfxDevice *, const GfxTransferInfo *);
    void (*release_transfer)(GfxDevice *, GfxTransfer *);
    void *(*map_transfer)(GfxDevice *, GfxTransfer *, bool);
    void (*unmap_transfer)(GfxDevice *, GfxTransfer *);
    GfxPass *(*begin_copy)(GfxCmd *);
    void (*upload_texture)(GfxPass *, const GfxTextureUpload *, GfxTexture *, unsigned);
    void (*upload_buffer)(GfxPass *, GfxTransfer *, GfxBuffer *, size_t, size_t, bool);
    void (*download_texture)(GfxPass *, GfxTexture *, GfxTransfer *, unsigned, unsigned);
    void (*end_copy)(GfxPass *);
    const char *(*driver)(GfxDevice *);
    bool (*supports_format)(GfxDevice *, unsigned, unsigned);
    /* VkPhysicalDeviceLimits::maxSamplerLodBias (0 when the backend has no such limit) */
    float (*max_sampler_lod_bias)(GfxDevice *);
    GfxBuffer *(*create_buffer)(GfxDevice *, const GfxBufferInfo *);
    void (*release_buffer)(GfxDevice *, GfxBuffer *);
    GfxCmd *(*acquire_command)(GfxDevice *);
    bool (*submit)(GfxCmd *);
    GfxFence *(*submit_fence)(GfxCmd *);
    bool (*wait_fence)(GfxDevice *, GfxFence *);
    void (*release_fence)(GfxDevice *, GfxFence *);
    void (*release_command)(GfxCmd *);
    GfxPipeline *(*create_pipeline)(GfxDevice *, const GfxPipelineInfo *);
    GfxPipeline *(*create_pipeline_spec)(GfxDevice *, const GfxPipelineInfo *,
                                         const GfxSpecializationConstant *, unsigned);
    void (*release_pipeline)(GfxDevice *, GfxPipeline *);
    GfxShader *(*create_shader)(GfxDevice *, const GfxShaderInfo *);
    void (*release_shader)(GfxDevice *, GfxShader *);
    GfxPass *(*begin_render)(GfxCmd *, const GfxColorTarget *, unsigned, const GfxDepthTarget *);
    void (*end_render)(GfxPass *);
    void (*bind_pipeline)(GfxPass *, GfxPipeline *);
    void (*bind_vertex_buffers)(GfxPass *, unsigned, const GfxVertexBinding *, unsigned);
    void (*bind_index_buffer)(GfxPass *, const GfxVertexBinding *, bool index32);
    void (*bind_fragment_samplers)(GfxPass *, unsigned first_slot, GfxTextureSamplerBinding *, unsigned);
    void (*push_vertex_uniform)(GfxCmd *, unsigned, const void *, size_t);
    void (*push_fragment_uniform)(GfxCmd *, unsigned, const void *, size_t);
    void (*viewport)(GfxPass *, const GfxViewport *);
    void (*scissor)(GfxPass *, const GfxRect *);
    void (*draw)(GfxPass *, unsigned, unsigned, unsigned, unsigned);
    void (*draw_indexed)(GfxPass *, unsigned index_count, unsigned instances, unsigned first_index, int vertex_offset, unsigned first_instance);
    void (*blit)(GfxCmd *, const GfxBlitInfo *);
    void *(*sdl_texture)(GfxTexture *);
    void (*set_scissor)(GfxPass *, const GfxRect *);
    void (*prof_begin)(GfxCmd *, const char *);
    void (*prof_end)(GfxCmd *);
    void (*prof_classify_draw)(GfxPass *, bool blended, bool effect);
} GfxGpuBackend;

#ifdef __cplusplus
extern "C" {
#endif
void gfx_gpu_set_backend(const GfxGpuBackend *);
void gfx_gpu_prof_begin(GfxCmd *, const char *);
void gfx_gpu_prof_end(GfxCmd *);
void gfx_gpu_prof_classify_draw(GfxPass *, bool blended, bool effect);
void gfx_gpu_use_sdl(void);
void gfx_gpu_use_vulkan(void);
void gfx_gpu_sdl_backend(GfxGpuBackend *);
void gfx_gpu_vk_backend(GfxGpuBackend *);

GfxTexture *gfx_gpu_create_texture(GfxDevice *, const GfxTextureInfo *);
void gfx_gpu_release_texture(GfxDevice *, GfxTexture *);
GfxSampler *gfx_gpu_create_sampler(GfxDevice *, const GfxSamplerInfo *);
GfxTransfer *gfx_gpu_create_transfer(GfxDevice *, const GfxTransferInfo *);
void gfx_gpu_release_transfer(GfxDevice *, GfxTransfer *);
void *gfx_gpu_map_transfer(GfxDevice *, GfxTransfer *, bool);
void gfx_gpu_unmap_transfer(GfxDevice *, GfxTransfer *);
GfxPass *gfx_gpu_begin_copy(GfxCmd *);
void gfx_gpu_upload_texture(GfxPass *, const GfxTextureUpload *, GfxTexture *, unsigned level);
void gfx_gpu_end_copy(GfxPass *);

/* Remaining replay API, shared by SDL and Vulkan implementations. */
const char *gfx_gpu_driver(GfxDevice *);
bool gfx_gpu_supports_format(GfxDevice *, unsigned format, unsigned usage);
float gfx_gpu_max_sampler_lod_bias(GfxDevice *);
GfxBuffer *gfx_gpu_create_buffer(GfxDevice *, const GfxBufferInfo *);
void gfx_gpu_release_buffer(GfxDevice *, GfxBuffer *);
GfxCmd *gfx_gpu_acquire_command(GfxDevice *);
bool gfx_gpu_submit(GfxCmd *);
GfxFence *gfx_gpu_submit_fence(GfxCmd *);
bool gfx_gpu_wait_fence(GfxDevice *, GfxFence *);
void gfx_gpu_release_fence(GfxDevice *, GfxFence *);
void gfx_gpu_upload_buffer(GfxPass *, GfxTransfer *, GfxBuffer *, size_t, size_t, bool);
void gfx_gpu_download_texture(GfxPass *, GfxTexture *, GfxTransfer *, unsigned, unsigned);
void gfx_gpu_release_command(GfxCmd *);
void gfx_gpu_release_sampler(GfxDevice *, GfxSampler *);
GfxPipeline *gfx_gpu_create_pipeline(GfxDevice *, const GfxPipelineInfo *);
GfxPipeline *gfx_gpu_create_pipeline_spec(GfxDevice *, const GfxPipelineInfo *,
                                          const GfxSpecializationConstant *, unsigned);
GfxShader *gfx_gpu_create_shader(GfxDevice *, const GfxShaderInfo *);
GfxPass *gfx_gpu_begin_render(GfxCmd *, const GfxColorTarget *, unsigned, const GfxDepthTarget *);
void gfx_gpu_end_render(GfxPass *);
void gfx_gpu_bind_pipeline(GfxPass *, GfxPipeline *);
void gfx_gpu_bind_vertex_buffers(GfxPass *, unsigned, const GfxVertexBinding *, unsigned);
void gfx_gpu_bind_index_buffer(GfxPass *, const GfxVertexBinding *, bool index32);
void gfx_gpu_bind_fragment_samplers(GfxPass *, unsigned first_slot, GfxTextureSamplerBinding *, unsigned);
void gfx_gpu_push_vertex_uniform(GfxCmd *, unsigned, const void *, size_t);
void gfx_gpu_push_fragment_uniform(GfxCmd *, unsigned, const void *, size_t);
void gfx_gpu_viewport(GfxPass *, const GfxViewport *);
void gfx_gpu_scissor(GfxPass *, const GfxRect *);
void gfx_gpu_draw(GfxPass *, unsigned, unsigned, unsigned, unsigned);
void gfx_gpu_blit(GfxCmd *, const GfxBlitInfo *);
void *gfx_gpu_sdl_texture(GfxTexture *);
GfxDevice *gfx_gpu_sdl_device(SDL_GPUDevice *);
GfxDevice *gfx_gpu_vk_device(void);
void gfx_gpu_release_pipeline(GfxDevice *, GfxPipeline *);
void gfx_gpu_release_shader(GfxDevice *, GfxShader *);
GfxTexture *gfx_gpu_create_texture_info(GfxDevice *, const GfxTextureCreateInfo *);
GfxSampler *gfx_gpu_create_sampler_info(GfxDevice *, const GfxSamplerCreateInfo *);
void gfx_gpu_set_scissor(GfxPass *, const GfxRect *);
void gfx_gpu_draw_indexed(GfxPass *, unsigned index_count, unsigned instances, unsigned first_index, int vertex_offset, unsigned first_instance);
#ifdef __cplusplus
}
#endif

#endif
