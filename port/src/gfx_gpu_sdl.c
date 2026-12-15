#include "gfx_gpu.h"

static void sdl_prof_begin(GfxCmd *c,const char *n) { (void)c; (void)n; }
static void sdl_prof_end(GfxCmd *c) { (void)c; }
GfxDevice *gfx_gpu_sdl_device(SDL_GPUDevice *d) { return (GfxDevice *)d; }
static GfxTexture *sdl_create_texture_info(GfxDevice *d, const GfxTextureCreateInfo *i) { return (GfxTexture *)SDL_CreateGPUTexture((SDL_GPUDevice *)d, i); }
static GfxSampler *sdl_create_sampler_info(GfxDevice *d, const GfxSamplerCreateInfo *i) { return (GfxSampler *)SDL_CreateGPUSampler((SDL_GPUDevice *)d, i); }
static GfxPipeline *sdl_create_pipeline(GfxDevice *d, const GfxPipelineInfo *i) { return (GfxPipeline *)SDL_CreateGPUGraphicsPipeline((SDL_GPUDevice *)d, i); }
static GfxPipeline *sdl_create_pipeline_spec(GfxDevice *d, const GfxPipelineInfo *i,
                                             const GfxSpecializationConstant *c, unsigned n)
{
    (void)c; (void)n;
    return sdl_create_pipeline(d, i);
}
static void sdl_release_pipeline(GfxDevice *d, GfxPipeline *p) { SDL_ReleaseGPUGraphicsPipeline((SDL_GPUDevice *)d, (SDL_GPUGraphicsPipeline *)p); }
static GfxShader *sdl_create_shader(GfxDevice *d, const GfxShaderInfo *i) { return (GfxShader *)SDL_CreateGPUShader((SDL_GPUDevice *)d, i); }
static void sdl_release_shader(GfxDevice *d, GfxShader *s) { SDL_ReleaseGPUShader((SDL_GPUDevice *)d, (SDL_GPUShader *)s); }
static GfxBuffer *sdl_create_buffer(GfxDevice *d, const GfxBufferInfo *i)
{
    GfxBufferInfo info = *i;
    info.usage &= ~GFX_BUFFERUSAGE_STREAM;
    return (GfxBuffer *)SDL_CreateGPUBuffer((SDL_GPUDevice *)d, &info);
}
static GfxPass *sdl_begin_render(GfxCmd *c, const GfxColorTarget *t, unsigned n, const GfxDepthTarget *depth) { return (GfxPass *)SDL_BeginGPURenderPass((SDL_GPUCommandBuffer *)c, t, n, depth); }
static void sdl_end_render(GfxPass *p) { SDL_EndGPURenderPass((SDL_GPURenderPass *)p); }
static void sdl_bind_pipeline(GfxPass *p, GfxPipeline *v) { SDL_BindGPUGraphicsPipeline((SDL_GPURenderPass *)p, (SDL_GPUGraphicsPipeline *)v); }
static void sdl_bind_vertex_buffers(GfxPass *p, unsigned slot, const GfxVertexBinding *b, unsigned n) { SDL_BindGPUVertexBuffers((SDL_GPURenderPass *)p, slot, b, n); }
static void sdl_bind_index_buffer(GfxPass *p, const GfxVertexBinding *b, bool i32) { SDL_BindGPUIndexBuffer((SDL_GPURenderPass *)p, b, i32 ? SDL_GPU_INDEXELEMENTSIZE_32BIT : SDL_GPU_INDEXELEMENTSIZE_16BIT); }
static void sdl_bind_fragment_samplers(GfxPass *p, unsigned slot, GfxTextureSamplerBinding *b, unsigned n) { SDL_BindGPUFragmentSamplers((SDL_GPURenderPass *)p, slot, (SDL_GPUTextureSamplerBinding *)b, n); }
static void sdl_push_vertex_uniform(GfxCmd *c, unsigned slot, const void *p, size_t n) { SDL_PushGPUVertexUniformData((SDL_GPUCommandBuffer *)c, slot, p, (Uint32)n); }
static void sdl_push_fragment_uniform(GfxCmd *c, unsigned slot, const void *p, size_t n) { SDL_PushGPUFragmentUniformData((SDL_GPUCommandBuffer *)c, slot, p, (Uint32)n); }
static void sdl_viewport(GfxPass *p, const GfxViewport *v) { SDL_SetGPUViewport((SDL_GPURenderPass *)p, v); }
static void sdl_scissor(GfxPass *p, const GfxRect *r) { SDL_SetGPUScissor((SDL_GPURenderPass *)p, r); }
static void sdl_draw(GfxPass *p, unsigned n, unsigned instances, unsigned first, unsigned first_instance) { SDL_DrawGPUPrimitives((SDL_GPURenderPass *)p, n, instances, first, first_instance); }
static void sdl_draw_indexed(GfxPass *p, unsigned n, unsigned instances, unsigned first, int vertex, unsigned first_instance) { SDL_DrawGPUIndexedPrimitives((SDL_GPURenderPass *)p, n, instances, first, vertex, first_instance); }
static void sdl_blit(GfxCmd *c, const GfxBlitInfo *i) { SDL_BlitGPUTexture((SDL_GPUCommandBuffer *)c, i); }

static GfxTexture *sdl_create_texture(GfxDevice *d, const GfxTextureInfo *i)
{
    SDL_GPUTextureCreateInfo ci = {0};
    ci.type = SDL_GPU_TEXTURETYPE_2D;
    ci.format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
    ci.usage = (SDL_GPUTextureUsageFlags)i->usage;
    ci.width = i->width; ci.height = i->height; ci.layer_count_or_depth = 1; ci.num_levels = i->levels;
    return (GfxTexture *)SDL_CreateGPUTexture((SDL_GPUDevice *)d, &ci);
}
static void sdl_release_texture(GfxDevice *d, GfxTexture *t) { SDL_ReleaseGPUTexture((SDL_GPUDevice *)d, (SDL_GPUTexture *)t); }
static GfxSampler *sdl_create_sampler(GfxDevice *d, const GfxSamplerInfo *i)
{
    SDL_GPUSamplerCreateInfo ci = {0};
    ci.mag_filter = (SDL_GPUFilter)i->mag_filter; ci.min_filter = (SDL_GPUFilter)i->min_filter;
    ci.mipmap_mode = (SDL_GPUSamplerMipmapMode)i->mipmap_mode;
    ci.address_mode_u = (SDL_GPUSamplerAddressMode)i->address_u;
    ci.address_mode_v = (SDL_GPUSamplerAddressMode)i->address_v;
    ci.address_mode_w = (SDL_GPUSamplerAddressMode)i->address_w;
    ci.mip_lod_bias = i->bias; ci.min_lod = i->min_lod; ci.max_lod = i->max_lod;
    ci.enable_anisotropy = i->enable_anisotropy; ci.max_anisotropy = i->max_anisotropy;
    return (GfxSampler *)SDL_CreateGPUSampler((SDL_GPUDevice *)d, &ci);
}
static GfxTransfer *sdl_create_transfer(GfxDevice *d, const GfxTransferInfo *i)
{
    SDL_GPUTransferBufferCreateInfo ci = {(SDL_GPUTransferBufferUsage)i->usage, i->size, 0};
    return (GfxTransfer *)SDL_CreateGPUTransferBuffer((SDL_GPUDevice *)d, &ci);
}
static void sdl_release_transfer(GfxDevice *d, GfxTransfer *t) { SDL_ReleaseGPUTransferBuffer((SDL_GPUDevice *)d, (SDL_GPUTransferBuffer *)t); }
static void *sdl_map_transfer(GfxDevice *d, GfxTransfer *t, bool cycle) { return SDL_MapGPUTransferBuffer((SDL_GPUDevice *)d, (SDL_GPUTransferBuffer *)t, cycle); }
static void sdl_unmap_transfer(GfxDevice *d, GfxTransfer *t) { SDL_UnmapGPUTransferBuffer((SDL_GPUDevice *)d, (SDL_GPUTransferBuffer *)t); }
static GfxPass *sdl_begin_copy(GfxCmd *c) { return (GfxPass *)SDL_BeginGPUCopyPass((SDL_GPUCommandBuffer *)c); }
static void sdl_upload_texture(GfxPass *p, const GfxTextureUpload *u, GfxTexture *t, unsigned level)
{
    SDL_GPUTextureTransferInfo src = {(SDL_GPUTransferBuffer *)u->transfer, u->offset, u->width, u->height};
    SDL_GPUTextureRegion dst = {(SDL_GPUTexture *)t, level, 0, u->x, u->y, 0, u->width, u->height, 1};
    SDL_UploadToGPUTexture((SDL_GPUCopyPass *)p, &src, &dst, false);
}
static void sdl_end_copy(GfxPass *p) { SDL_EndGPUCopyPass((SDL_GPUCopyPass *)p); }
static void sdl_release_sampler(GfxDevice *d, GfxSampler *s) { SDL_ReleaseGPUSampler((SDL_GPUDevice *)d, (SDL_GPUSampler *)s); }
static void sdl_release_buffer(GfxDevice *d, GfxBuffer *b) { SDL_ReleaseGPUBuffer((SDL_GPUDevice *)d, (SDL_GPUBuffer *)b); }
static GfxCmd *sdl_acquire_command(GfxDevice *d) { return (GfxCmd *)SDL_AcquireGPUCommandBuffer((SDL_GPUDevice *)d); }
static bool sdl_submit(GfxCmd *c) { return SDL_SubmitGPUCommandBuffer((SDL_GPUCommandBuffer *)c); }
static GfxFence *sdl_submit_fence(GfxCmd *c) { return (GfxFence *)SDL_SubmitGPUCommandBufferAndAcquireFence((SDL_GPUCommandBuffer *)c); }
static bool sdl_wait_fence(GfxDevice *d, GfxFence *f)
{
    SDL_GPUFence *fence = (SDL_GPUFence *)f;
    bool ready = SDL_WaitForGPUFences((SDL_GPUDevice *)d, true, &fence, 1);
    return ready;
}
static void sdl_release_fence(GfxDevice *d, GfxFence *f) { SDL_ReleaseGPUFence((SDL_GPUDevice *)d, (SDL_GPUFence *)f); }
static const char *sdl_driver(GfxDevice *d) { return SDL_GetGPUDeviceDriver((SDL_GPUDevice *)d); }
static bool sdl_supports_format(GfxDevice *d, unsigned f, unsigned usage)
{
    return SDL_GPUTextureSupportsFormat((SDL_GPUDevice *)d, (SDL_GPUTextureFormat)f, SDL_GPU_TEXTURETYPE_2D, (SDL_GPUTextureUsageFlags)usage);
}
static void *sdl_texture(GfxTexture *t) { return t; }
static void sdl_release_command(GfxCmd *c) { (void)c; }
static void sdl_download_texture(GfxPass *p, GfxTexture *t, GfxTransfer *b, unsigned w, unsigned h)
{
    SDL_GPUTextureRegion src = {(SDL_GPUTexture *)t, 0, 0, 0, 0, 0, w, h, 1};
    SDL_GPUTextureTransferInfo dst = {(SDL_GPUTransferBuffer *)b, 0, w, h};
    SDL_DownloadFromGPUTexture((SDL_GPUCopyPass *)p, &src, &dst);
}
static void sdl_upload_buffer(GfxPass *p, GfxTransfer *t, GfxBuffer *b, size_t offset, size_t size, bool cycle)
{
    SDL_GPUTransferBufferLocation src = {(SDL_GPUTransferBuffer *)t, 0};
    SDL_GPUBufferRegion dst = {(SDL_GPUBuffer *)b, (Uint32)offset, (Uint32)size};
    SDL_UploadToGPUBuffer((SDL_GPUCopyPass *)p, &src, &dst, cycle);
}

void gfx_gpu_sdl_backend(GfxGpuBackend *b)
{
    memset(b, 0, sizeof *b);
    b->create_texture=sdl_create_texture; b->create_texture_info=sdl_create_texture_info; b->release_texture=sdl_release_texture;
    b->create_sampler=sdl_create_sampler; b->create_sampler_info=sdl_create_sampler_info; b->release_sampler=sdl_release_sampler;
    b->create_transfer=sdl_create_transfer; b->release_transfer=sdl_release_transfer; b->map_transfer=sdl_map_transfer; b->unmap_transfer=sdl_unmap_transfer;
    b->begin_copy=sdl_begin_copy; b->upload_texture=sdl_upload_texture; b->upload_buffer=sdl_upload_buffer; b->download_texture=sdl_download_texture; b->end_copy=sdl_end_copy;
    b->driver=sdl_driver; b->supports_format=sdl_supports_format; b->create_buffer=sdl_create_buffer; b->release_buffer=sdl_release_buffer;
    b->acquire_command=sdl_acquire_command; b->submit=sdl_submit; b->submit_fence=sdl_submit_fence; b->wait_fence=sdl_wait_fence; b->release_fence=sdl_release_fence; b->release_command=sdl_release_command;
    b->create_pipeline=sdl_create_pipeline; b->create_pipeline_spec=sdl_create_pipeline_spec; b->release_pipeline=sdl_release_pipeline; b->create_shader=sdl_create_shader; b->release_shader=sdl_release_shader;
    b->begin_render=sdl_begin_render; b->end_render=sdl_end_render; b->bind_pipeline=sdl_bind_pipeline; b->bind_vertex_buffers=sdl_bind_vertex_buffers;
    b->bind_index_buffer=sdl_bind_index_buffer; b->draw_indexed=sdl_draw_indexed;
    b->bind_fragment_samplers=sdl_bind_fragment_samplers; b->push_vertex_uniform=sdl_push_vertex_uniform; b->push_fragment_uniform=sdl_push_fragment_uniform;
    b->viewport=sdl_viewport; b->scissor=sdl_scissor; b->set_scissor=sdl_scissor; b->draw=sdl_draw; b->blit=sdl_blit; b->sdl_texture=sdl_texture;
    b->prof_begin=sdl_prof_begin; b->prof_end=sdl_prof_end;
}
