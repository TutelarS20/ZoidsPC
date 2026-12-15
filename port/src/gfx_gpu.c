#include "gfx_gpu.h"
#include <string.h>

static GfxGpuBackend backend;
static int selected;

void gfx_gpu_set_backend(const GfxGpuBackend *b) { if (b) { backend = *b; selected = 1; } }
void gfx_gpu_use_sdl(void) { gfx_gpu_sdl_backend(&backend); selected = 1; }
void gfx_gpu_use_vulkan(void) { gfx_gpu_vk_backend(&backend); selected = 1; }
static GfxGpuBackend *api(void) { if (!selected) gfx_gpu_use_sdl(); return &backend; }
void gfx_gpu_prof_begin(GfxCmd *c,const char *n) { if (api()->prof_begin) api()->prof_begin(c,n); }
void gfx_gpu_prof_end(GfxCmd *c) { if (api()->prof_end) api()->prof_end(c); }
void gfx_gpu_prof_classify_draw(GfxPass *p, bool blended, bool effect)
{
    if (api()->prof_classify_draw) api()->prof_classify_draw(p, blended, effect);
}

GfxTexture *gfx_gpu_create_texture(GfxDevice *d,const GfxTextureInfo *i) { return api()->create_texture(d,i); }
GfxTexture *gfx_gpu_create_texture_info(GfxDevice *d,const GfxTextureCreateInfo *i) { return api()->create_texture_info(d,i); }
void gfx_gpu_release_texture(GfxDevice *d,GfxTexture *t) { api()->release_texture(d,t); }
GfxSampler *gfx_gpu_create_sampler(GfxDevice *d,const GfxSamplerInfo *i) { return api()->create_sampler(d,i); }GfxSampler *gfx_gpu_create_sampler_info(GfxDevice *d,const GfxSamplerCreateInfo *i) { return api()->create_sampler_info(d,i); }
void gfx_gpu_release_sampler(GfxDevice *d,GfxSampler *s) { api()->release_sampler(d,s); }
GfxTransfer *gfx_gpu_create_transfer(GfxDevice *d,const GfxTransferInfo *i) { return api()->create_transfer(d,i); }
void gfx_gpu_release_transfer(GfxDevice *d,GfxTransfer *t) { api()->release_transfer(d,t); }
void *gfx_gpu_map_transfer(GfxDevice *d,GfxTransfer *t,bool c) { return api()->map_transfer(d,t,c); }
void gfx_gpu_unmap_transfer(GfxDevice *d,GfxTransfer *t) { api()->unmap_transfer(d,t); }
GfxPass *gfx_gpu_begin_copy(GfxCmd *c) { return api()->begin_copy(c); }
void gfx_gpu_upload_texture(GfxPass *p,const GfxTextureUpload *u,GfxTexture *t,unsigned l) { api()->upload_texture(p,u,t,l); }
void gfx_gpu_upload_buffer(GfxPass *p,GfxTransfer *t,GfxBuffer *b,size_t o,size_t n,bool c) { api()->upload_buffer(p,t,b,o,n,c); }
void gfx_gpu_download_texture(GfxPass *p,GfxTexture *t,GfxTransfer *b,unsigned w,unsigned h) { api()->download_texture(p,t,b,w,h); }
void gfx_gpu_end_copy(GfxPass *p) { api()->end_copy(p); }
const char *gfx_gpu_driver(GfxDevice *d) { return api()->driver(d); }
bool gfx_gpu_supports_format(GfxDevice *d,unsigned f,unsigned u) { return api()->supports_format(d,f,u); }
float gfx_gpu_max_sampler_lod_bias(GfxDevice *d) { return api()->max_sampler_lod_bias ? api()->max_sampler_lod_bias(d) : 0.0f; }
GfxBuffer *gfx_gpu_create_buffer(GfxDevice *d,const GfxBufferInfo *i) { return api()->create_buffer(d,i); }
void gfx_gpu_release_buffer(GfxDevice *d,GfxBuffer *b) { api()->release_buffer(d,b); }
GfxCmd *gfx_gpu_acquire_command(GfxDevice *d) { return api()->acquire_command(d); }
bool gfx_gpu_submit(GfxCmd *c) { return api()->submit(c); }
GfxFence *gfx_gpu_submit_fence(GfxCmd *c) { return api()->submit_fence(c); }
bool gfx_gpu_wait_fence(GfxDevice *d,GfxFence *f) { return api()->wait_fence(d,f); }
void gfx_gpu_release_fence(GfxDevice *d,GfxFence *f) { api()->release_fence(d,f); }
void gfx_gpu_release_command(GfxCmd *c) { api()->release_command(c); }
GfxPipeline *gfx_gpu_create_pipeline(GfxDevice *d,const GfxPipelineInfo *i) { return api()->create_pipeline(d,i); }
GfxPipeline *gfx_gpu_create_pipeline_spec(GfxDevice *d,const GfxPipelineInfo *i,
                                          const GfxSpecializationConstant *c,unsigned n)
{
    if (api()->create_pipeline_spec) return api()->create_pipeline_spec(d,i,c,n);
    return api()->create_pipeline(d,i);
}
void gfx_gpu_release_pipeline(GfxDevice *d,GfxPipeline *p) { api()->release_pipeline(d,p); }
GfxShader *gfx_gpu_create_shader(GfxDevice *d,const GfxShaderInfo *i) { return api()->create_shader(d,i); }
void gfx_gpu_release_shader(GfxDevice *d,GfxShader *s) { api()->release_shader(d,s); }
GfxPass *gfx_gpu_begin_render(GfxCmd *c,const GfxColorTarget *t,unsigned n,const GfxDepthTarget *z) { return api()->begin_render(c,t,n,z); }
void gfx_gpu_end_render(GfxPass *p) { api()->end_render(p); }
void gfx_gpu_bind_pipeline(GfxPass *p,GfxPipeline *v) { api()->bind_pipeline(p,v); }
void gfx_gpu_bind_vertex_buffers(GfxPass *p,unsigned s,const GfxVertexBinding *b,unsigned n) { api()->bind_vertex_buffers(p,s,b,n); }
void gfx_gpu_bind_index_buffer(GfxPass *p,const GfxVertexBinding *b,bool i32) { api()->bind_index_buffer(p,b,i32); }
void gfx_gpu_bind_fragment_samplers(GfxPass *p,unsigned slot,GfxTextureSamplerBinding *b,unsigned n) { api()->bind_fragment_samplers(p,slot,b,n); }
void gfx_gpu_push_vertex_uniform(GfxCmd *c,unsigned s,const void *p,size_t n) { api()->push_vertex_uniform(c,s,p,n); }
void gfx_gpu_push_fragment_uniform(GfxCmd *c,unsigned s,const void *p,size_t n) { api()->push_fragment_uniform(c,s,p,n); }
void gfx_gpu_viewport(GfxPass *p,const GfxViewport *v) { api()->viewport(p,v); }
void gfx_gpu_scissor(GfxPass *p,const GfxRect *r) { api()->scissor(p,r); }
void gfx_gpu_set_scissor(GfxPass *p,const GfxRect *r) { api()->set_scissor(p,r); }
void gfx_gpu_draw(GfxPass *p,unsigned n,unsigned i,unsigned f,unsigned fi) { api()->draw(p,n,i,f,fi); }
void gfx_gpu_draw_indexed(GfxPass *p,unsigned n,unsigned i,unsigned f,int v,unsigned fi) { api()->draw_indexed(p,n,i,f,v,fi); }
void gfx_gpu_blit(GfxCmd *c,const GfxBlitInfo *i) { api()->blit(c,i); }
void *gfx_gpu_sdl_texture(GfxTexture *t) { return api()->sdl_texture(t); }
