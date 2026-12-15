#include "gfx_gpu.h"
#include "port.h"
#include "gfx_vk_profile_internal.h"
#include "vk/vk_fsr.h"
#include "vk/vk_upscale.h"
#include <stdlib.h>
#include <string.h>
struct GfxDevice { PortVkContext *context; };
struct GfxSampler { VkSampler handle; };
struct GfxShader {
    VkShaderModule module;
    VkShaderStageFlagBits stage;
    uint32_t samplers, uniforms;
    char entry[];
};
struct GfxBuffer {
    PortVkDeferred retirement;
    PortVkBuffer buffer;
    bool stream;
    VkBuffer stream_buffer;
    VkDeviceSize stream_offset;
};
struct GfxTransfer {
    GfxTransferInfo info;
    Staging *current;
};
GfxDevice *gfx_gpu_vk_device(void)
{
    static GfxDevice device;
    if (!device.context) device.context = port_vk_context();
    return device.context->core->device ? &device : NULL;
}

static VkFormat texture_format(unsigned format)
{
    switch (format) {
    case SDL_GPU_TEXTUREFORMAT_R32_FLOAT: return VK_FORMAT_R32_SFLOAT;
    case SDL_GPU_TEXTUREFORMAT_R8_UNORM: return VK_FORMAT_R8_UNORM;
    case SDL_GPU_TEXTUREFORMAT_R8G8_UNORM: return VK_FORMAT_R8G8_UNORM;
    case SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM: return VK_FORMAT_R8G8B8A8_UNORM;
    case SDL_GPU_TEXTUREFORMAT_BC7_RGBA_UNORM: return VK_FORMAT_BC7_UNORM_BLOCK;
    case SDL_GPU_TEXTUREFORMAT_R16G16_FLOAT: return VK_FORMAT_R16G16_SFLOAT;
    case SDL_GPU_TEXTUREFORMAT_R16G16B16A16_FLOAT: return VK_FORMAT_R16G16B16A16_SFLOAT;
    case SDL_GPU_TEXTUREFORMAT_R11G11B10_UFLOAT: return VK_FORMAT_B10G11R11_UFLOAT_PACK32;
    case SDL_GPU_TEXTUREFORMAT_B8G8R8A8_UNORM: return VK_FORMAT_B8G8R8A8_UNORM;
    case SDL_GPU_TEXTUREFORMAT_D32_FLOAT: return VK_FORMAT_D32_SFLOAT;
    case SDL_GPU_TEXTUREFORMAT_D24_UNORM: return VK_FORMAT_X8_D24_UNORM_PACK32;
    case SDL_GPU_TEXTUREFORMAT_D24_UNORM_S8_UINT: return VK_FORMAT_D24_UNORM_S8_UINT;
    default: return VK_FORMAT_UNDEFINED;
    }
}

static inline VkImageUsageFlags texture_usage(unsigned u)
{
    const unsigned storage = SDL_GPU_TEXTUREUSAGE_GRAPHICS_STORAGE_READ |
        SDL_GPU_TEXTUREUSAGE_COMPUTE_STORAGE_READ | SDL_GPU_TEXTUREUSAGE_COMPUTE_STORAGE_WRITE |
        SDL_GPU_TEXTUREUSAGE_COMPUTE_STORAGE_SIMULTANEOUS_READ_WRITE;
    if (!u || (u & ~(storage | SDL_GPU_TEXTUREUSAGE_SAMPLER | SDL_GPU_TEXTUREUSAGE_COLOR_TARGET |
                     SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET))) return 0;
    VkImageUsageFlags flags = VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
    if (u & storage) flags |= VK_IMAGE_USAGE_STORAGE_BIT;
    if (u & SDL_GPU_TEXTUREUSAGE_SAMPLER) flags |= VK_IMAGE_USAGE_SAMPLED_BIT;
    if (u & SDL_GPU_TEXTUREUSAGE_COLOR_TARGET) flags |= VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
    if (u & SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET) flags |= VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;
    return flags;
}

static bool vk_format(GfxDevice *d, unsigned f, unsigned u);
static void transition(VkCommandBuffer command, GfxTexture *texture, VkImageLayout old, VkImageLayout layout)
{
    VkImageMemoryBarrier2 barrier = { .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2,
        .srcStageMask = old == VK_IMAGE_LAYOUT_UNDEFINED ?
            VK_PIPELINE_STAGE_2_NONE : VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT,
        .srcAccessMask = old == VK_IMAGE_LAYOUT_UNDEFINED ? 0 :
            VK_ACCESS_2_MEMORY_READ_BIT | VK_ACCESS_2_MEMORY_WRITE_BIT,
        .dstStageMask = layout == VK_IMAGE_LAYOUT_PRESENT_SRC_KHR ?
            VK_PIPELINE_STAGE_2_NONE : VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT,
        .dstAccessMask = layout == VK_IMAGE_LAYOUT_PRESENT_SRC_KHR ? 0 :
            VK_ACCESS_2_MEMORY_READ_BIT | VK_ACCESS_2_MEMORY_WRITE_BIT,
        .oldLayout = old, .newLayout = layout,
        .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED, .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .image = texture->image.handle,
        .subresourceRange = { .aspectMask = texture->aspect, .levelCount = texture->image.mip_levels,
                              .layerCount = texture->layer_count } };
    VkDependencyInfo dep = { .sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO,
        .imageMemoryBarrierCount = 1, .pImageMemoryBarriers = &barrier };
    vkCmdPipelineBarrier2(command, &dep);
}

static void destroy_texture(PortVkCore *core, void *data);

static GfxTexture *vk_texture_info(GfxDevice *d, const GfxTextureCreateInfo *i)
{
    const bool cube = i && i->type == SDL_GPU_TEXTURETYPE_CUBE;
    if (!d || !i || (!cube && i->type != SDL_GPU_TEXTURETYPE_2D) ||
        i->layer_count_or_depth != (cube ? 6u : 1u) ||
        i->sample_count != SDL_GPU_SAMPLECOUNT_1 || !vk_format(d, i->format, i->usage))
        return NULL;
    VkImageUsageFlags usage = texture_usage(i->usage);
    GfxTexture *texture = calloc(1, sizeof *texture);
    if (!texture) return NULL;
    texture->aspect = i->format == SDL_GPU_TEXTUREFORMAT_D24_UNORM_S8_UINT ?
        VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT :
        (i->format == SDL_GPU_TEXTUREFORMAT_D32_FLOAT || i->format == SDL_GPU_TEXTUREFORMAT_D24_UNORM ?
         VK_IMAGE_ASPECT_DEPTH_BIT : VK_IMAGE_ASPECT_COLOR_BIT);
    PortVkCore *core = d->context->core;
    VkExtent2D extent = {i->width, i->height};
    VkFormat format = texture_format(i->format);
    texture->layer_count = i->layer_count_or_depth;
    if (!(cube ? texture->aspect == VK_IMAGE_ASPECT_COLOR_BIT &&
                 port_vk_image_create_cube(core, extent, format, i->num_levels, usage, &texture->image) :
                 port_vk_image_create(core, extent, format, i->num_levels, usage, texture->aspect, &texture->image))) {
        free(texture);
        return NULL;
    }
    if (cube && (usage & VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT)) {
        VkImageViewCreateInfo view = { .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
            .image = texture->image.handle, .viewType = VK_IMAGE_VIEW_TYPE_2D, .format = format,
            .subresourceRange = { .aspectMask = texture->aspect, .levelCount = 1, .layerCount = 1 } };
        for (unsigned face = 0; face < texture->layer_count; ++face) {
            view.subresourceRange.baseArrayLayer = face;
            if (!VK_CHECK(vkCreateImageView(core->device, &view, NULL, &texture->face[face]))) {
                destroy_texture(core, texture);
                free(texture);
                return NULL;
            }
        }
    }
    texture->layout = VK_IMAGE_LAYOUT_UNDEFINED;
    return texture;
}

static GfxTexture *vk_texture(GfxDevice *d, const GfxTextureInfo *i)
{
    if (!i) return NULL;
    GfxTextureCreateInfo ci = {0};
    ci.type = SDL_GPU_TEXTURETYPE_2D;
    ci.format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
    ci.usage = i->usage;
    ci.width = i->width; ci.height = i->height;
    ci.layer_count_or_depth = 1; ci.num_levels = i->levels;
    return vk_texture_info(d, &ci);
}
static void destroy_texture(PortVkCore *core, void *data)
{
    GfxTexture *texture = data;
    for (unsigned i = 0; i < SDL_arraysize(texture->face); ++i)
        if (texture->face[i])
            vkDestroyImageView(core->device, texture->face[i], NULL);
    port_vk_image_destroy(core, &texture->image);
}
static void vk_texture_release(GfxDevice *d, GfxTexture *texture)
{
    if (!d || !texture) return;
    texture->retirement.destroy = destroy_texture;
    texture->retirement.data = texture;
    port_vk_frames_retire(d->context->frames, &texture->retirement);
}
static GfxSampler *vk_sampler_info(GfxDevice *d, const GfxSamplerCreateInfo *i);
static GfxSampler *vk_sampler(GfxDevice *d, const GfxSamplerInfo *i)
{
    if (!i) return NULL;
    GfxSamplerCreateInfo ci = {0};
    ci.mag_filter = (SDL_GPUFilter)i->mag_filter; ci.min_filter = (SDL_GPUFilter)i->min_filter;
    ci.mipmap_mode = (SDL_GPUSamplerMipmapMode)i->mipmap_mode;
    ci.address_mode_u = (SDL_GPUSamplerAddressMode)i->address_u;
    ci.address_mode_v = (SDL_GPUSamplerAddressMode)i->address_v;
    ci.address_mode_w = (SDL_GPUSamplerAddressMode)i->address_w;
    ci.mip_lod_bias = i->bias; ci.min_lod = i->min_lod; ci.max_lod = i->max_lod;
    ci.enable_anisotropy = i->enable_anisotropy; ci.max_anisotropy = i->max_anisotropy;
    return vk_sampler_info(d, &ci);
}
static GfxSampler *vk_sampler_info(GfxDevice *d, const GfxSamplerCreateInfo *i)
{
    if (!d || !i || i->min_filter > SDL_GPU_FILTER_LINEAR || i->mag_filter > SDL_GPU_FILTER_LINEAR ||
        i->mipmap_mode > SDL_GPU_SAMPLERMIPMAPMODE_LINEAR ||
        i->address_mode_u > SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE ||
        i->address_mode_v > SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE ||
        i->address_mode_w > SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE ||
        (i->enable_compare && (i->compare_op < SDL_GPU_COMPAREOP_NEVER ||
                               i->compare_op > SDL_GPU_COMPAREOP_ALWAYS)))
        return NULL;
    const float limit = d->context->core->max_sampler_anisotropy;
    VkBool32 anisotropy = i->enable_anisotropy && limit >= 1.0f ? VK_TRUE : VK_FALSE;
    float max_anisotropy = anisotropy ? SDL_clamp(i->max_anisotropy, 1.0f, limit) : 1.0f;
    PortVkSamplerKey key = {
        .mag_filter = (VkFilter)i->mag_filter, .min_filter = (VkFilter)i->min_filter,
        .mipmap_mode = (VkSamplerMipmapMode)i->mipmap_mode,
        .address_u = (VkSamplerAddressMode)i->address_mode_u,
        .address_v = (VkSamplerAddressMode)i->address_mode_v,
        .address_w = (VkSamplerAddressMode)i->address_mode_w,
        .mip_lod_bias = i->mip_lod_bias, .min_lod = i->min_lod, .max_lod = i->max_lod,
        .anisotropy_enable = anisotropy, .max_anisotropy = max_anisotropy,
        .compare_enable = i->enable_compare,
        .compare_op = i->enable_compare ? (VkCompareOp)(i->compare_op - SDL_GPU_COMPAREOP_NEVER) : VK_COMPARE_OP_ALWAYS,
        .border_color = VK_BORDER_COLOR_FLOAT_TRANSPARENT_BLACK
    };
    GfxSampler *sampler = malloc(sizeof *sampler);
    if (!sampler) return NULL;
    PortVkSamplerCache *cache = d->context->sampler_cache;
    SDL_LockMutex(cache->mutex);
    int ok = port_vk_sampler_get(d->context->core, cache, &key, &sampler->handle);
    SDL_UnlockMutex(cache->mutex);
    if (!ok) {
        free(sampler);
        return NULL;
    }
    return sampler;
}
static void vk_sampler_release(GfxDevice *d, GfxSampler *sampler)
{
    (void)d;
    /* The cache owns the VkSampler until device shutdown. */
    free(sampler);
}
static Staging *create_staging(PortVkCore *core, const GfxTransferInfo *i)
{
    bool upload = i->usage == SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
    Staging *s = calloc(1, sizeof *s);
    if (!s) return NULL;
    if (!port_vk_buffer_create(core, i->size, upload ? VK_BUFFER_USAGE_TRANSFER_SRC_BIT :
            VK_BUFFER_USAGE_TRANSFER_DST_BIT, VMA_MEMORY_USAGE_AUTO_PREFER_HOST,
            VMA_ALLOCATION_CREATE_MAPPED_BIT | (upload ? VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT :
            VMA_ALLOCATION_CREATE_HOST_ACCESS_RANDOM_BIT), VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT, &s->buffer)) {
        free(s);
        return NULL;
    }
    SDL_SetAtomicInt(&s->refs, 1);
    return s;
}

static GfxTransfer *vk_transfer(GfxDevice *d, const GfxTransferInfo *i)
{
    if (!d || !i || (i->usage != SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD &&
                      i->usage != SDL_GPU_TRANSFERBUFFERUSAGE_DOWNLOAD)) return NULL;
    GfxTransfer *t = malloc(sizeof *t);
    if (t) {
        t->info = *i;
        t->current = create_staging(d->context->core, i);
        if (!t->current) { free(t); return NULL; }
    }
    return t;
}
static void drop_staging(PortVkCore *core, Staging *s)
{
    if (SDL_AtomicDecRef(&s->refs)) {
        port_vk_buffer_destroy(core, &s->buffer);
        free(s);
    }
}

static void vk_release_transfer(GfxDevice *d, GfxTransfer *t)
{
    if (!t) return;
    drop_staging(d->context->core, t->current);
    free(t);
}
static void *vk_map(GfxDevice *d, GfxTransfer *t, bool cycle)
{
    if (!t) return NULL;
    PortVkCore *core = d->context->core;
    if (cycle && SDL_GetAtomicInt(&t->current->refs) > 1) {
        Staging *next = create_staging(core, &t->info);
        if (!next) return NULL;
        drop_staging(core, t->current);
        t->current = next;
    }
    if (t->info.usage == SDL_GPU_TRANSFERBUFFERUSAGE_DOWNLOAD &&
        !VK_CHECK(vmaInvalidateAllocation(core->allocator, t->current->buffer.allocation,
                                          0, VK_WHOLE_SIZE))) return NULL;
    return t->current->buffer.mapped;
}
static void vk_unmap(GfxDevice *d, GfxTransfer *t)
{
    if (t && t->info.usage == SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD)
        VK_CHECK(vmaFlushAllocation(d->context->core->allocator, t->current->buffer.allocation,
                                    0, VK_WHOLE_SIZE));
}
static GfxPass *vk_copy(GfxCmd *c) { return (GfxPass *)c; }
/* Hold the exact mapped allocation used when the copy was recorded, even if
   the caller cycles or releases its transfer handle before submission. */
static bool use_staging(GfxCmd *c, Staging *s)
{
    for (size_t i = 0; i < c->count; ++i)
        if (c->used[i] == s) return true;
    if (c->count == c->capacity) {
        size_t n = c->capacity ? 2 * c->capacity : 4;
        Staging **used = realloc(c->used, n * sizeof *used);
        if (!used) { c->failed = true; return false; }
        c->used = used;
        c->capacity = n;
    }
    SDL_AtomicIncRef(&s->refs);
    c->used[c->count++] = s;
    return true;
}

static bool use_image(GfxCmd *c, GfxTexture *t, VkImageLayout layout)
{
    for (size_t i = 0; i < c->image_count; ++i) {
        ImageUse *u = &c->images[i];
        if (u->texture == t) {
            transition(c->command, t, u->last, layout);
            u->last = layout;
            return true;
        }
    }
    if (c->image_count == c->image_capacity) {
        size_t n = c->image_capacity ? 2 * c->image_capacity : 8;
        ImageUse *images = realloc(c->images, n * sizeof *images);
        if (!images) { c->failed = true; return false; }
        c->images = images;
        c->image_capacity = n;
    }
    c->images[c->image_count++] = (ImageUse){t, layout, layout};
    return true;
}

static VkBufferImageCopy2 image_region(GfxTexture *t, unsigned level, unsigned w, unsigned h,
                                        VkDeviceSize offset)
{
    return (VkBufferImageCopy2){ .sType = VK_STRUCTURE_TYPE_BUFFER_IMAGE_COPY_2,
        .bufferOffset = offset, .imageSubresource = {
            t->aspect & VK_IMAGE_ASPECT_COLOR_BIT ? VK_IMAGE_ASPECT_COLOR_BIT : VK_IMAGE_ASPECT_DEPTH_BIT,
            level, 0, 1 }, .imageExtent = {w, h, 1} };
}

static void vk_upload_texture(GfxPass *p, const GfxTextureUpload *u, GfxTexture *t, unsigned level)
{
    GfxCmd *c = (GfxCmd *)p;
    Staging *s = u->transfer->current;
    if (!use_staging(c, s) || !use_image(c, t, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL)) return;
    VkBufferImageCopy2 region = image_region(t, level, u->width, u->height, u->offset);
    region.imageOffset = (VkOffset3D){(int32_t)u->x, (int32_t)u->y, 0};
    VkCopyBufferToImageInfo2 copy = { .sType = VK_STRUCTURE_TYPE_COPY_BUFFER_TO_IMAGE_INFO_2,
        .srcBuffer = s->buffer.handle, .dstImage = t->image.handle,
        .dstImageLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, .regionCount = 1, .pRegions = &region };
    vkCmdCopyBufferToImage2(c->command, &copy);
    if (c->core->profile_counters) {
        ++c->counters.texture_uploads;
        c->counters.texture_bytes += profile_image_bytes(t, u->width, u->height);
    }
}
static void buffer_barrier(GfxCmd *c, VkBuffer buffer, VkDeviceSize offset, VkDeviceSize size,
                           VkPipelineStageFlags2 src, VkAccessFlags2 read,
                           VkPipelineStageFlags2 dst, VkAccessFlags2 write)
{
    VkBufferMemoryBarrier2 barrier = { .sType = VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER_2,
        .srcStageMask = src, .srcAccessMask = read, .dstStageMask = dst, .dstAccessMask = write,
        .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED, .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .buffer = buffer, .offset = offset, .size = size };
    VkDependencyInfo dep = { .sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO,
        .bufferMemoryBarrierCount = 1, .pBufferMemoryBarriers = &barrier };
    vkCmdPipelineBarrier2(c->command, &dep);
}

static void vk_upload_buffer(GfxPass *p, GfxTransfer *t, GfxBuffer *b, size_t offset, size_t size, bool cycle)
{
    GfxCmd *c = (GfxCmd *)p;
    if (b->stream) {
        void *mapped;
        /* Each ImGui pass gets its own slice. The command arena is recycled
           only after its fence signals; no GPU copy or overwrite barrier. */
        if (!cycle || offset || size > t->info.size ||
            !port_vk_frame_upload(c->core, &c->uploads, size, 4,
                                  &b->stream_buffer, &b->stream_offset, &mapped)) {
            c->failed = true;
            return;
        }
        memcpy(mapped, t->current->buffer.mapped, size);
        return;
    }
    if (!size || !use_staging(c, t->current)) return;
    /* GX buffers can be bound by other commands; keep their backing stable. */
    buffer_barrier(c, b->buffer.handle, offset, size,
        VK_PIPELINE_STAGE_2_VERTEX_INPUT_BIT | VK_PIPELINE_STAGE_2_COPY_BIT,
        VK_ACCESS_2_VERTEX_ATTRIBUTE_READ_BIT | VK_ACCESS_2_INDEX_READ_BIT | VK_ACCESS_2_TRANSFER_WRITE_BIT,
        VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
    VkBufferCopy2 region = { .sType = VK_STRUCTURE_TYPE_BUFFER_COPY_2, .dstOffset = offset, .size = size };
    VkCopyBufferInfo2 copy = { .sType = VK_STRUCTURE_TYPE_COPY_BUFFER_INFO_2,
        .srcBuffer = t->current->buffer.handle, .dstBuffer = b->buffer.handle,
        .regionCount = 1, .pRegions = &region };
    vkCmdCopyBuffer2(c->command, &copy);
    if (c->core->profile_counters)
        c->counters.buffer_bytes += size;
    buffer_barrier(c, b->buffer.handle, offset, size, VK_PIPELINE_STAGE_2_COPY_BIT,
        VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_2_VERTEX_INPUT_BIT,
        VK_ACCESS_2_VERTEX_ATTRIBUTE_READ_BIT | VK_ACCESS_2_INDEX_READ_BIT);
}
static void vk_download(GfxPass *p, GfxTexture *t, GfxTransfer *b, unsigned w, unsigned h)
{
    GfxCmd *c = (GfxCmd *)p;
    Staging *s = b->current;
    if (!use_staging(c, s) || !use_image(c, t, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL)) return;
    VkBufferImageCopy2 region = image_region(t, 0, w, h, 0);
    VkCopyImageToBufferInfo2 copy = { .sType = VK_STRUCTURE_TYPE_COPY_IMAGE_TO_BUFFER_INFO_2,
        .srcImage = t->image.handle, .srcImageLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
        .dstBuffer = s->buffer.handle, .regionCount = 1, .pRegions = &region };
    vkCmdCopyImageToBuffer2(c->command, &copy);
    if (c->core->profile_counters)
        c->counters.readback_bytes += profile_image_bytes(t, w, h);
    buffer_barrier(c, s->buffer.handle, 0, VK_WHOLE_SIZE, VK_PIPELINE_STAGE_2_COPY_BIT,
        VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_2_HOST_BIT, VK_ACCESS_2_HOST_READ_BIT);
}
static void vk_end_copy(GfxPass *p) { (void)p; }
static const char *vk_driver(GfxDevice *d) {(void)d;return "vulkan";}
static bool vk_format(GfxDevice *d, unsigned f, unsigned u)
{
    VkFormat format = texture_format(f);
    VkImageUsageFlags usage = texture_usage(u);
    if (!d || !d->context || !d->context->core->physical || !usage ||
        format == VK_FORMAT_UNDEFINED) return false;
    VkImageFormatProperties props;
    if (vkGetPhysicalDeviceImageFormatProperties(d->context->core->physical, format,
            VK_IMAGE_TYPE_2D, VK_IMAGE_TILING_OPTIMAL, usage, 0, &props) != VK_SUCCESS)
        return false;
    /* Require only what the usage actually implies. COLOR_ATTACHMENT_BLEND_BIT
       is deliberately not required: gfx.c also asks for R32_FLOAT color targets
       (fog depth history) that are never blended, and many GPUs cannot blend
       R32F. The blended targets used here are still safe - RGBA16F blending is
       mandatory in Vulkan, and B10G11R11 blending is supported wherever it is
       a color attachment on desktop GPUs. */
    VkFormatProperties features;
    vkGetPhysicalDeviceFormatProperties(d->context->core->physical, format, &features);
    VkFormatFeatureFlags need = 0;
    if (usage & VK_IMAGE_USAGE_SAMPLED_BIT)
        need |= VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT;
    if (usage & VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT)
        need |= VK_FORMAT_FEATURE_COLOR_ATTACHMENT_BIT;
    return (features.optimalTilingFeatures & need) == need;
}
static GfxBuffer *vk_buffer(GfxDevice *d, const GfxBufferInfo *i)
{
    if (!d || !i) return NULL;
    unsigned kind = i->usage & ~GFX_BUFFERUSAGE_STREAM;
    if (kind != GFX_BUFFERUSAGE_VERTEX && kind != GFX_BUFFERUSAGE_INDEX) return NULL;
    VkBufferUsageFlags usage = kind == GFX_BUFFERUSAGE_INDEX ? VK_BUFFER_USAGE_INDEX_BUFFER_BIT : VK_BUFFER_USAGE_VERTEX_BUFFER_BIT;
    GfxBuffer *b = calloc(1, sizeof *b);
    if (b && (i->usage & GFX_BUFFERUSAGE_STREAM)) {
        b->stream = true;
        return b;
    }
    if (b && !port_vk_buffer_create(d->context->core, i->size,
            usage | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
            VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE, 0, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, &b->buffer)) {
        free(b);
        return NULL;
    }
    return b;
}
static void destroy_buffer(PortVkCore *core, void *data)
{
    port_vk_buffer_destroy(core, &((GfxBuffer *)data)->buffer);
}

static void vk_release_buffer(GfxDevice *d, GfxBuffer *b)
{
    if (!b) return;
    if (b->stream) { free(b); return; } /* The command owns the storage. */
    b->retirement.destroy = destroy_buffer;
    b->retirement.data = b;
    port_vk_frames_retire(d->context->frames, &b->retirement);
}
/* Only the acquiring thread touches its pools. The device list lets shutdown
   reclaim them even if a recording thread has already exited. */
static GfxCmd *all_commands;
static unsigned generation = 1;
static _Thread_local struct { unsigned generation; GfxCmd *head; } thread_pools;

void gfx_gpu_vk_commands_destroy(PortVkCore *core)
{
    while (all_commands) {
        GfxCmd *c = all_commands;
        all_commands = c->all_next;
        for (size_t j = 0; j < c->count; ++j) drop_staging(core, c->used[j]);
        free(c->used);
        free(c->images);
        while (c->pools) {
            UniformPool *pool = c->pools;
            c->pools = pool->next;
            vkDestroyDescriptorPool(core->device, pool->handle, NULL);
            free(pool);
        }
        port_vk_frame_drain(core, &c->uploads);
        if (c->uploads.upload)
            vmaDestroyBuffer(core->allocator, c->uploads.upload, c->uploads.upload_allocation);
        vkDestroyFence(core->device, c->fence.handle, NULL);
        if (c->prof_queries) vkDestroyQueryPool(core->device,c->prof_queries,NULL);
        if (c->prof_fragments) vkDestroyQueryPool(core->device,c->prof_fragments,NULL);
        vkDestroyCommandPool(core->device, c->pool, NULL);
        free(c);
    }
    ++generation;
    profile_reset();
}

static GfxCmd *vk_command(GfxDevice *d)
{
    PortVkCore *core = d->context->core;
    if (thread_pools.generation != generation) {
        thread_pools.generation = generation;
        thread_pools.head = NULL;
    }
    GfxCmd *c;
    for (c = thread_pools.head; c; c = c->thread_next) {
        if (c->recording || SDL_GetAtomicInt(&c->fence.held)) continue;
        if (c->pending) {
            VkResult status = vkGetFenceStatus(core->device, c->fence.handle);
            if (status == VK_NOT_READY) continue;
            if (!VK_CHECK(status)) return NULL;
            prof_collect(c);
        }
        if (!VK_CHECK(vkResetCommandPool(core->device, c->pool, 0))) return NULL;
        port_vk_frame_drain(core, &c->uploads);
        c->uploads.upload_used = 0;
        for (UniformPool *pool = c->pools; pool && pool->used; pool = pool->next) {
            if (!VK_CHECK(vkResetDescriptorPool(core->device, pool->handle, 0))) return NULL;
            pool->used = 0;
        }
        c->current_pool = c->pools;
        for (size_t j = 0; j < c->count; ++j) drop_staging(core, c->used[j]);
        c->count = c->image_count = 0;
        c->pending = false;
        c->prof_mask=0; c->prof_open=0;
        break;
    }
    if (!c) {
        c = calloc(1, sizeof *c);
        if (!c) return NULL;
        c->core = core;
        VkPhysicalDeviceProperties properties;
        vkGetPhysicalDeviceProperties(core->physical, &properties);
        c->uniform_alignment = properties.limits.minUniformBufferOffsetAlignment;
        VkCommandPoolCreateInfo pool = { .sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
            .flags = VK_COMMAND_POOL_CREATE_TRANSIENT_BIT, .queueFamilyIndex = core->queue_family };
        VkFenceCreateInfo fence = { .sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO };
        VkCommandBuffer commands[2];
        if (!VK_CHECK(vkCreateCommandPool(core->device, &pool, NULL, &c->pool))) { free(c); return NULL; }
        VkCommandBufferAllocateInfo alloc = { .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
            .commandPool = c->pool, .level = VK_COMMAND_BUFFER_LEVEL_PRIMARY, .commandBufferCount = 2 };
        if (!VK_CHECK(vkAllocateCommandBuffers(core->device, &alloc, commands)) ||
            !VK_CHECK(vkCreateFence(core->device, &fence, NULL, &c->fence.handle))) {
            vkDestroyCommandPool(core->device, c->pool, NULL);
            if (c->prof_queries) vkDestroyQueryPool(core->device,c->prof_queries,NULL);
            if (c->prof_fragments) vkDestroyQueryPool(core->device,c->prof_fragments,NULL);
            free(c);
            return NULL;
        }
        profile_create_queries(core, c);
        c->command = commands[0];
        c->preamble = commands[1];
        c->thread_next = thread_pools.head;
        thread_pools.head = c;
        SDL_LockMutex(core->queue_mutex);
        c->all_next = all_commands;
        all_commands = c;
        SDL_UnlockMutex(core->queue_mutex);
    }
    VkCommandBufferBeginInfo begin = { .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
        .flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT };
    if (!VK_CHECK(vkBeginCommandBuffer(c->command, &begin))) return NULL;
    c->recording = true;
    c->failed = false;
    c->rendering = false;
    if (c->prof_queries) vkCmdResetQueryPool(c->command,c->prof_queries,0,PROF_PASSES * 2);
    if (c->prof_fragments) vkCmdResetQueryPool(c->command,c->prof_fragments,0,2);
    c->fragment_mask = 0;
    c->prof_blended = c->prof_effect = false;
    if (core->profile_counters)
        c->counters = (ProfileCounters){0};
    c->prof_mask=0; c->prof_open=0;
    c->pipeline = NULL;
    memset(c->uniforms, 0, sizeof c->uniforms);
    memset(c->uniform_layout, 0, sizeof c->uniform_layout);
    memset(c->bound_uniform_valid, 0, sizeof c->bound_uniform_valid);
    c->acquire = c->finished = VK_NULL_HANDLE;
    return c;
}
void gfx_gpu_vk_submit_sync(GfxCmd *c, VkSemaphore acquire, VkSemaphore finished)
{
    c->acquire = acquire;
    c->finished = finished;
}
static bool vk_submit(GfxCmd *c)
{
    if (!c || !c->recording) return false;
    c->recording = false;
    if (c->failed || !port_vk_frame_flush(c->core, &c->uploads, 0, c->uploads.upload_used) ||
        !VK_CHECK(vkEndCommandBuffer(c->command))) return false;
    PortVkCore *core = c->core;
    VkSemaphoreSubmitInfo wait = { .sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO,
        .semaphore = c->acquire, .stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT };
    VkSemaphoreSubmitInfo signal = { .sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO,
        .semaphore = c->finished, .stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT };
    VkCommandBufferSubmitInfo cmds[] = {
        { .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO, .commandBuffer = c->preamble },
        { .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO, .commandBuffer = c->command } };
    VkSubmitInfo2 submit = { .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO_2,
        .waitSemaphoreInfoCount = !!c->acquire, .pWaitSemaphoreInfos = &wait,
        .commandBufferInfoCount = c->image_count ? 2 : 1, .pCommandBufferInfos = c->image_count ? cmds : cmds + 1,
        .signalSemaphoreInfoCount = !!c->finished, .pSignalSemaphoreInfos = &signal };
    if (!VK_CHECK(vkResetFences(core->device, 1, &c->fence.handle))) return false;
    SDL_LockMutex(core->queue_mutex);
    /* First-use layouts depend on submission order, not recording order. */
    if (c->image_count) {
        VkCommandBufferBeginInfo begin = { .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
            .flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT };
        if (!VK_CHECK(vkBeginCommandBuffer(c->preamble, &begin))) goto done;
        for (size_t i = 0; i < c->image_count; ++i) {
            ImageUse *u = &c->images[i];
            transition(c->preamble, u->texture, u->texture->layout, u->first);
        }
        if (!VK_CHECK(vkEndCommandBuffer(c->preamble))) goto done;
    }
    c->pending = VK_CHECK(vkQueueSubmit2(core->queue, 1, &submit, c->fence.handle));
    if (c->pending)
        for (size_t i = 0; i < c->image_count; ++i)
            c->images[i].texture->layout = c->images[i].last;
done:
    SDL_UnlockMutex(core->queue_mutex);
    profile_merge(core, c);
    return c->pending;
}
static GfxFence *vk_submit_fence(GfxCmd *c)
{
    if (!vk_submit(c)) return NULL;
    SDL_SetAtomicInt(&c->fence.held, 1);
    return &c->fence;
}

int port_gfx_vk_xess_optimal_size(int preset, unsigned w, unsigned h, unsigned *input_w, unsigned *input_h)
{
    GfxDevice *dev = gfx_gpu_vk_device();
    return dev && port_vk_xess_optimal_size(dev->context->core, preset, w, h, input_w, input_h);
}

int port_gfx_vk_upscale_ready(unsigned w, unsigned h, unsigned out_w, unsigned out_h)
{
    GfxDevice *dev = gfx_gpu_vk_device();
    return dev && port_vk_upscale_ready(dev->context->core, w, h, out_w, out_h);
}

/* The mip LOD bias the device accepts before it clamps it (maxSamplerLodBias). */
static float vk_max_sampler_lod_bias(GfxDevice *d)
{
    if (!d || !d->context || !d->context->core)
        return 0.0f;
    return d->context->core->max_sampler_lod_bias;
}

static int crop_upscale_input(GfxCmd *cmd, GfxTexture *src, GfxTexture *dst)
{
    if (!use_image(cmd, src, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL) ||
        !use_image(cmd, dst, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL))
        return 0;
    VkImageCopy region = {
        .srcSubresource = {src->aspect, 0, 0, 1}, .dstSubresource = {dst->aspect, 0, 0, 1},
        .extent = {dst->image.extent.width, dst->image.extent.height, 1}
    };
    vkCmdCopyImage(cmd->command, src->image.handle, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                   dst->image.handle, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &region);
    profile_copy(cmd, src->aspect & VK_IMAGE_ASPECT_DEPTH_BIT ? COPY_DEPTH : COPY_VELOCITY,
                 dst, src->image.extent.width, src->image.extent.height,
                 region.extent.width, region.extent.height, false);
    return 1;
}

int port_gfx_vk_crop_temporal_inputs(GfxCmd *cmd, PortFsrFrame *frame,
                                   GfxTexture *depth, GfxTexture *velocity)
{
    if (!crop_upscale_input(cmd, frame->depth, depth) ||
        !crop_upscale_input(cmd, frame->velocity, velocity))
        return 0;
    frame->depth = depth;
    frame->velocity = velocity;
    return 1;
}

int port_gfx_vk_upscale(GfxCmd *cmd, const PortFsrFrame *frame, GfxTexture *color,
                        GfxTexture *output,
                        GfxTexture *reactive, float jitter_x, float jitter_y)
{
    if (!frame->reset && port_vk_upscale_cached(frame->serial))
        return 1;
    GfxTexture *depth = frame->depth, *velocity = frame->velocity;
    if (!use_image(cmd, color, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL) ||
        !use_image(cmd, depth, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL) ||
        !use_image(cmd, velocity, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL) ||
        (reactive && !use_image(cmd, reactive, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL)) ||
        !use_image(cmd, output, VK_IMAGE_LAYOUT_GENERAL))
        return 0;
    return port_vk_upscale_dispatch(cmd->command, frame, &color->image, &depth->image,
                                   &velocity->image, reactive ? &reactive->image : NULL,
                                   &output->image, jitter_x, jitter_y);
}

/* Only the swapchain owns the image and view. The wrapper is needed through
   submit (for the first-use preamble); only its final layout survives. */
int gfx_gpu_vk_replay(PortVkContext *ctx, VkImageLayout *layout)
{
    PortVkSwapchain *swap = ctx->swapchain;
    PortVkFrames *frames = ctx->frames;
    uint32_t i = frames->image_index;
    PortVkFrame *slot = &frames->frames[frames->current];
    GfxTexture target = {
        .image = { .handle = swap->images[i], .view = swap->views[i], .extent = swap->extent,
                   .format = swap->format, .mip_levels = 1 },
        .aspect = VK_IMAGE_ASPECT_COLOR_BIT, .layout = *layout, .layer_count = 1
    };
    GfxCmd *cmd = vk_command(gfx_gpu_vk_device());
    if (!cmd) return 0;
    int threaded = port_window_threaded();
    PortFsrFrame fg = {0};
    GfxTexture *hudless = threaded ? port_vk_fsr_hudless(swap, frames->current) : NULL;
    if (threaded)
        port_gfx_present_fsr_frame(cmd, &target, swap->extent.width, swap->extent.height,
                                  hudless, port_vk_fsr_active() ? &fg : NULL);
    else
        port_gfx_present(cmd, &target, swap->extent.width, swap->extent.height);
    gfx_gpu_prof_begin(cmd, "ui");
    port_ui_render(cmd, &target, swap->extent.width, swap->extent.height);
    int ui_shot = (swap->readback || swap->fsr) &&
                  port_gfx_ui_shot_record(cmd, &target, swap->extent.width, swap->extent.height,
                                          swap->format == VK_FORMAT_B8G8R8A8_UNORM);
    gfx_gpu_prof_end(cmd);
    if (swap->fsr) {
        const int ready = fg.depth && fg.velocity && hudless &&
            use_image(cmd, fg.depth, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL) &&
            use_image(cmd, fg.velocity, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL) &&
            use_image(cmd, hudless, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
        int x, y, w, h;
        port_gfx_picture_rect(swap->extent.width, swap->extent.height, &x, &y, &w, &h);
        gfx_gpu_prof_begin(cmd, "fg_prepare");
        port_vk_fsr_prepare(ctx->core, swap, cmd->command, &fg,
            ready ? &fg.depth->image : NULL, ready ? &fg.velocity->image : NULL,
            ready ? &hudless->image : NULL, x, y, w, h);
        gfx_gpu_prof_end(cmd);
    }
    use_image(cmd, &target, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR);
    gfx_gpu_vk_submit_sync(cmd, slot->acquire, frames->finished[i]);
    slot->replay_fence = vk_submit_fence(cmd);
    if (ui_shot && slot->replay_fence &&
        gfx_gpu_wait_fence(gfx_gpu_vk_device(), slot->replay_fence))
        port_gfx_ui_shot_finish();
    if (threaded) port_gfx_present_done(slot->replay_fence != NULL);
    *layout = target.layout;
    if (ctx->core->profile_counters)
        profile_report(ctx->core);
    return slot->replay_fence != NULL;
}
static bool vk_wait(GfxDevice *d, GfxFence *f)
{
    return f && VK_CHECK(vkWaitForFences(d->context->core->device, 1, &f->handle, VK_TRUE, UINT64_MAX));
}
static void vk_release_fence(GfxDevice *d, GfxFence *f)
{
    (void)d;
    if (f) SDL_SetAtomicInt(&f->held, 0);
}
static void vk_release_command(GfxCmd *c)
{
    /* An unsubmitted recording can be discarded by the next pool reset. */
    if (c) c->recording = false;
}
static GfxPipeline *vk_pipeline_create(GfxDevice *d, const GfxPipelineInfo *i,
                                       const GfxSpecializationConstant *spec, unsigned spec_count)
{
    static const VkPrimitiveTopology topologies[] = {
        [SDL_GPU_PRIMITIVETYPE_TRIANGLELIST] = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST,
        [SDL_GPU_PRIMITIVETYPE_TRIANGLESTRIP] = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP,
        [SDL_GPU_PRIMITIVETYPE_LINELIST] = VK_PRIMITIVE_TOPOLOGY_LINE_LIST,
        [SDL_GPU_PRIMITIVETYPE_LINESTRIP] = VK_PRIMITIVE_TOPOLOGY_LINE_STRIP,
        [SDL_GPU_PRIMITIVETYPE_POINTLIST] = VK_PRIMITIVE_TOPOLOGY_POINT_LIST
    };
    static const VkFormat formats[] = {
        [SDL_GPU_VERTEXELEMENTFORMAT_FLOAT] = VK_FORMAT_R32_SFLOAT,
        [SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2] = VK_FORMAT_R32G32_SFLOAT,
        [SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3] = VK_FORMAT_R32G32B32_SFLOAT,
        [SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4] = VK_FORMAT_R32G32B32A32_SFLOAT,
        [SDL_GPU_VERTEXELEMENTFORMAT_INT] = VK_FORMAT_R32_SINT,
        [SDL_GPU_VERTEXELEMENTFORMAT_INT2] = VK_FORMAT_R32G32_SINT,
        [SDL_GPU_VERTEXELEMENTFORMAT_INT3] = VK_FORMAT_R32G32B32_SINT,
        [SDL_GPU_VERTEXELEMENTFORMAT_INT4] = VK_FORMAT_R32G32B32A32_SINT,
        [SDL_GPU_VERTEXELEMENTFORMAT_UINT] = VK_FORMAT_R32_UINT,
        [SDL_GPU_VERTEXELEMENTFORMAT_UINT2] = VK_FORMAT_R32G32_UINT,
        [SDL_GPU_VERTEXELEMENTFORMAT_UINT3] = VK_FORMAT_R32G32B32_UINT,
        [SDL_GPU_VERTEXELEMENTFORMAT_UINT4] = VK_FORMAT_R32G32B32A32_UINT,
        [SDL_GPU_VERTEXELEMENTFORMAT_UBYTE4_NORM] = VK_FORMAT_R8G8B8A8_UNORM
    };
    static const VkBlendFactor factors[] = {
        VK_BLEND_FACTOR_ZERO, /* INVALID (unused when blending is disabled) */
        VK_BLEND_FACTOR_ZERO, VK_BLEND_FACTOR_ONE, VK_BLEND_FACTOR_SRC_COLOR, VK_BLEND_FACTOR_ONE_MINUS_SRC_COLOR,
        VK_BLEND_FACTOR_DST_COLOR, VK_BLEND_FACTOR_ONE_MINUS_DST_COLOR, VK_BLEND_FACTOR_SRC_ALPHA,
        VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA, VK_BLEND_FACTOR_DST_ALPHA, VK_BLEND_FACTOR_ONE_MINUS_DST_ALPHA,
        VK_BLEND_FACTOR_CONSTANT_COLOR, VK_BLEND_FACTOR_ONE_MINUS_CONSTANT_COLOR, VK_BLEND_FACTOR_SRC_ALPHA_SATURATE
    };
    if (!d || !i || !i->vertex_shader || !i->fragment_shader ||
        (unsigned)i->primitive_type >= SDL_arraysize(topologies) ||
        i->multisample_state.sample_count != SDL_GPU_SAMPLECOUNT_1 ||
        i->depth_stencil_state.enable_stencil_test) return NULL;
    PortVkCore *core = d->context->core;
    GfxShader *vs = (GfxShader *)i->vertex_shader, *fs = (GfxShader *)i->fragment_shader;
    if (vs->samplers || vs->uniforms > 4 || fs->uniforms > 4 || fs->samplers > 16) return NULL;
    if (vs->stage != VK_SHADER_STAGE_VERTEX_BIT || fs->stage != VK_SHADER_STAGE_FRAGMENT_BIT) return NULL;
    VkPipelineShaderStageCreateInfo stages[] = {
        { .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, .stage = vs->stage,
          .module = vs->module, .pName = vs->entry },
        { .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, .stage = fs->stage,
          .module = fs->module, .pName = fs->entry }
    };
    VkSpecializationMapEntry spec_map[64];
    uint32_t spec_values[64];
    VkSpecializationInfo spec_info = {0};
    if (spec_count) {
        /* Specialization constants belong to the fragment stage. */
        if (spec_count > SDL_arraysize(spec_map)) return NULL;
        for (unsigned n = 0; n < spec_count; ++n) {
            spec_map[n].constantID = spec[n].id;
            spec_map[n].offset = n * sizeof(uint32_t);
            spec_map[n].size = sizeof(uint32_t);
            spec_values[n] = spec[n].value;
        }
        spec_info.mapEntryCount = spec_count;
        spec_info.pMapEntries = spec_map;
        spec_info.dataSize = spec_count * sizeof(uint32_t);
        spec_info.pData = spec_values;
        stages[1].pSpecializationInfo = &spec_info;
    }
    const SDL_GPUVertexInputState *input = &i->vertex_input_state;
    VkVertexInputBindingDescription bindings[16];
    VkVertexInputAttributeDescription attrs[32];
    if (input->num_vertex_buffers > SDL_arraysize(bindings) || input->num_vertex_attributes > SDL_arraysize(attrs))
        return NULL;
    for (unsigned n = 0; n < input->num_vertex_buffers; ++n) {
        const GfxVertexBufferDescription *b = &input->vertex_buffer_descriptions[n];
        bindings[n] = (VkVertexInputBindingDescription){ b->slot, b->pitch,
            b->input_rate == SDL_GPU_VERTEXINPUTRATE_INSTANCE ? VK_VERTEX_INPUT_RATE_INSTANCE : VK_VERTEX_INPUT_RATE_VERTEX };
    }
    for (unsigned n = 0; n < input->num_vertex_attributes; ++n) {
        const GfxVertexAttribute *a = &input->vertex_attributes[n];
        if ((unsigned)a->format >= SDL_arraysize(formats) || !formats[a->format]) {
            SDL_SetError("Vulkan: unsupported vertex format %u at attribute %u", (unsigned)a->format, n);
            return NULL;
        }
        attrs[n] = (VkVertexInputAttributeDescription){ a->location, a->buffer_slot, formats[a->format], a->offset };
    }
    VkPipelineVertexInputStateCreateInfo vertex = { .sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO,
        .vertexBindingDescriptionCount = input->num_vertex_buffers, .pVertexBindingDescriptions = bindings,
        .vertexAttributeDescriptionCount = input->num_vertex_attributes, .pVertexAttributeDescriptions = attrs };
    VkPipelineInputAssemblyStateCreateInfo assembly = { .sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO,
        .topology = topologies[i->primitive_type] };
    const SDL_GPURasterizerState *r = &i->rasterizer_state;
    if ((r->fill_mode == SDL_GPU_FILLMODE_LINE && !core->fill_mode_non_solid) ||
        (r->enable_depth_bias && r->depth_bias_clamp != 0)) return NULL;
    VkPipelineRasterizationStateCreateInfo raster = { .sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO,
        .polygonMode = r->fill_mode == SDL_GPU_FILLMODE_LINE ? VK_POLYGON_MODE_LINE : VK_POLYGON_MODE_FILL,
        .cullMode = r->cull_mode == SDL_GPU_CULLMODE_FRONT ? VK_CULL_MODE_FRONT_BIT :
                    r->cull_mode == SDL_GPU_CULLMODE_BACK ? VK_CULL_MODE_BACK_BIT : VK_CULL_MODE_NONE,
        .frontFace = r->front_face == SDL_GPU_FRONTFACE_CLOCKWISE ? VK_FRONT_FACE_CLOCKWISE : VK_FRONT_FACE_COUNTER_CLOCKWISE,
        .depthClampEnable = !r->enable_depth_clip && core->depth_clamp,
        .depthBiasEnable = r->enable_depth_bias, .depthBiasConstantFactor = r->depth_bias_constant_factor,
        .depthBiasSlopeFactor = r->depth_bias_slope_factor, .lineWidth = 1.0f };
    const SDL_GPUDepthStencilState *z = &i->depth_stencil_state;
    VkPipelineDepthStencilStateCreateInfo depth = { .sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO,
        .depthTestEnable = z->enable_depth_test, .depthWriteEnable = z->enable_depth_write,
        .depthCompareOp = z->enable_depth_test ? (VkCompareOp)(z->compare_op - SDL_GPU_COMPAREOP_NEVER) : VK_COMPARE_OP_ALWAYS };
    const SDL_GPUGraphicsPipelineTargetInfo *t = &i->target_info;
    VkFormat color_format[8] = {0};
    VkPipelineColorBlendAttachmentState attachment[8] = {{0}};
    if (t->num_color_targets > SDL_arraysize(color_format)) return NULL;
    for (unsigned n = 0; n < t->num_color_targets; ++n) {
        const GfxColorTargetDescription *color = &t->color_target_descriptions[n];
        color_format[n] = texture_format(color->format);
        if (!color_format[n]) return NULL;
        const SDL_GPUColorTargetBlendState *b = &color->blend_state;
        attachment[n].colorWriteMask = b->enable_color_write_mask ? b->color_write_mask :
            VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
        if (b->enable_blend) {
            if ((unsigned)b->src_color_blendfactor >= SDL_arraysize(factors) ||
                (unsigned)b->dst_color_blendfactor >= SDL_arraysize(factors) ||
                (unsigned)b->src_alpha_blendfactor >= SDL_arraysize(factors) ||
                (unsigned)b->dst_alpha_blendfactor >= SDL_arraysize(factors) ||
                b->color_blend_op < SDL_GPU_BLENDOP_ADD || b->color_blend_op > SDL_GPU_BLENDOP_MAX ||
                b->alpha_blend_op < SDL_GPU_BLENDOP_ADD || b->alpha_blend_op > SDL_GPU_BLENDOP_MAX) return NULL;
            attachment[n].blendEnable = VK_TRUE;
            attachment[n].srcColorBlendFactor = factors[b->src_color_blendfactor];
            attachment[n].dstColorBlendFactor = factors[b->dst_color_blendfactor];
            attachment[n].srcAlphaBlendFactor = factors[b->src_alpha_blendfactor];
            attachment[n].dstAlphaBlendFactor = factors[b->dst_alpha_blendfactor];
            attachment[n].colorBlendOp = (VkBlendOp)(b->color_blend_op - SDL_GPU_BLENDOP_ADD);
            attachment[n].alphaBlendOp = (VkBlendOp)(b->alpha_blend_op - SDL_GPU_BLENDOP_ADD);
        }
    }
    VkPipelineColorBlendStateCreateInfo blend = { .sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO,
        .attachmentCount = t->num_color_targets, .pAttachments = attachment };
    VkFormat depth_format = t->has_depth_stencil_target ? texture_format(t->depth_stencil_format) : VK_FORMAT_UNDEFINED;
    if (t->has_depth_stencil_target && !depth_format) return NULL;
    VkPipelineRenderingCreateInfo rendering = { .sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO,
        .colorAttachmentCount = t->num_color_targets, .pColorAttachmentFormats = color_format,
        .depthAttachmentFormat = depth_format,
        .stencilAttachmentFormat = depth_format == VK_FORMAT_D24_UNORM_S8_UINT ? depth_format : VK_FORMAT_UNDEFINED };
    VkPipelineMultisampleStateCreateInfo samples = { .sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO,
        .rasterizationSamples = VK_SAMPLE_COUNT_1_BIT };
    VkPipelineViewportStateCreateInfo viewport = { .sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO,
        .viewportCount = 1, .scissorCount = 1 };
    VkDynamicState states[] = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR };
    VkPipelineDynamicStateCreateInfo dynamic = { .sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO,
        .dynamicStateCount = SDL_arraysize(states), .pDynamicStates = states };
    GfxPipeline *p = calloc(1, sizeof *p);
    if (!p) return NULL;
    p->counts[0] = vs->samplers; p->counts[1] = vs->uniforms;
    p->counts[2] = fs->samplers; p->counts[3] = fs->uniforms;
    if (!port_vk_pipeline_layout_create(core, p->counts, &p->layout)) { free(p); return NULL; }
    VkGraphicsPipelineCreateInfo info = { .sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
        .pNext = &rendering, .stageCount = SDL_arraysize(stages), .pStages = stages,
        .pVertexInputState = &vertex, .pInputAssemblyState = &assembly, .pViewportState = &viewport,
        .pRasterizationState = &raster, .pMultisampleState = &samples, .pDepthStencilState = &depth,
        .pColorBlendState = &blend, .pDynamicState = &dynamic, .layout = p->layout.handle };
    p->topology = assembly.topology;
    Uint64 start_ns = core->profile_counters ? SDL_GetTicksNS() : 0;
    VkResult result = vkCreateGraphicsPipelines(core->device, d->context->pipeline_cache->handle, 1, &info, NULL, &p->handle);
    profile_pipeline(core, start_ns);
    if (!VK_CHECK(result)) {
        port_vk_pipeline_layout_destroy(core, &p->layout);
        free(p);
        return NULL;
    }
    return p;
}
static GfxPipeline *vk_pipeline(GfxDevice *d, const GfxPipelineInfo *i)
{
    return vk_pipeline_create(d, i, NULL, 0);
}
static GfxPipeline *vk_pipeline_spec(GfxDevice *d, const GfxPipelineInfo *i,
                                     const GfxSpecializationConstant *spec, unsigned spec_count)
{
    return vk_pipeline_create(d, i, spec, spec_count);
}
static void destroy_pipeline(PortVkCore *core, void *data)
{
    GfxPipeline *p = data;
    vkDestroyPipeline(core->device, p->handle, NULL);
    port_vk_pipeline_layout_destroy(core, &p->layout);
}
static void vk_release_pipeline(GfxDevice *d, GfxPipeline *p)
{
    if (!p) return;
    p->retirement.destroy = destroy_pipeline;
    p->retirement.data = p;
    port_vk_frames_retire(d->context->frames, &p->retirement);
}

static GfxShader *vk_shader(GfxDevice *d, const GfxShaderInfo *i)
{
    if (!d || !i || i->format != SDL_GPU_SHADERFORMAT_SPIRV || !i->entrypoint ||
        !*i->entrypoint || !i->code || !i->code_size || i->code_size % sizeof(uint32_t) ||
        i->num_storage_textures || i->num_storage_buffers ||
        (i->stage != SDL_GPU_SHADERSTAGE_VERTEX && i->stage != SDL_GPU_SHADERSTAGE_FRAGMENT))
        return NULL;
    size_t length = strlen(i->entrypoint) + 1;
    GfxShader *s = malloc(sizeof *s + length);
    if (!s) return NULL;
    /* GfxShaderInfo accepts byte arrays; Vulkan requires word alignment. */
    uint32_t *words = malloc(i->code_size);
    if (!words) { free(s); return NULL; }
    memcpy(words, i->code, i->code_size);
    int ok = port_vk_shader_create(d->context->core, words, i->code_size, &s->module);
    free(words);
    if (!ok) { free(s); return NULL; }
    memcpy(s->entry, i->entrypoint, length);
    s->stage = i->stage == SDL_GPU_SHADERSTAGE_VERTEX ? VK_SHADER_STAGE_VERTEX_BIT : VK_SHADER_STAGE_FRAGMENT_BIT;
    s->samplers = i->num_samplers;
    s->uniforms = i->num_uniform_buffers;
    return s;
}
static void vk_release_shader(GfxDevice *d, GfxShader *s)
{
    if (!s) return;
    vkDestroyShaderModule(d->context->core->device, s->module, NULL);
    free(s);
}
static void vk_viewport(GfxPass *p, const GfxViewport *v);
static void vk_scissor(GfxPass *p, const GfxRect *r);

static GfxPass *vk_render(GfxCmd *c, const GfxColorTarget *t, unsigned n, const GfxDepthTarget *z)
{
    /* GX pipelines use one-level color targets and optional depth. */
    GfxTexture *color = n ? (GfxTexture *)t[0].texture : NULL;
    GfxTexture *depth = z ? (GfxTexture *)z->texture : NULL;
    if (n > 8 || (!color && !depth) ||
        (n && (!color || color->image.mip_levels != 1)) ||
        (z && (!depth || z->mip_level || z->layer || depth->image.mip_levels != 1 ||
               depth->layer_count != 1))) {
        c->failed = true;
        return (GfxPass *)c;
    }
    VkExtent2D extent = color ? color->image.extent : depth->image.extent;
    for (unsigned i = 0; i < n; ++i) {
        GfxTexture *ct = (GfxTexture *)t[i].texture;
        unsigned face = t[i].layer_or_depth_plane;
        if (!ct || t[i].mip_level || face >= ct->layer_count || ct->image.mip_levels != 1 ||
            (ct->layer_count > 1 && !ct->face[face]) ||
            ct->image.extent.width != extent.width || ct->image.extent.height != extent.height) {
            c->failed = true;
            return (GfxPass *)c;
        }
        c->color_target[i] = ct;
        if (!use_image(c, ct, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL)) return (GfxPass *)c;
        c->color[i] = (VkRenderingAttachmentInfo){ .sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
             .imageView = ct->layer_count > 1 ? ct->face[face] : ct->image.view,
             .imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
            .loadOp = (VkAttachmentLoadOp)t[i].load_op, .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
            .clearValue.color.float32 = {t[i].clear_color.r, t[i].clear_color.g, t[i].clear_color.b, t[i].clear_color.a} };
    }
    c->render = (VkRenderingInfo){ .sType = VK_STRUCTURE_TYPE_RENDERING_INFO,
        .renderArea.extent = extent, .layerCount = 1, .colorAttachmentCount = n,
        .pColorAttachments = c->color };
    c->depth_target = depth;
    c->pipeline = NULL;
    memset(c->sampled, 0, sizeof c->sampled);
    /* LOAD/CLEAR/DONT_CARE have identical SDL and Vulkan values. Promote
       discard stores to STORE: sampler barriers can split any logical pass,
       and every intermediate segment must preserve its attachment contents. */
    if (depth) {
        if (!use_image(c, depth, VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL)) return (GfxPass *)c;
        c->depth = (VkRenderingAttachmentInfo){ .sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
            .imageView = depth->image.view, .imageLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL,
            .loadOp = (VkAttachmentLoadOp)z->load_op, .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
            .clearValue.depthStencil = { z->clear_depth, z->clear_stencil } };
        c->render.pDepthAttachment = &c->depth;
        if (depth->aspect & VK_IMAGE_ASPECT_STENCIL_BIT) {
            c->stencil = c->depth;
            c->stencil.loadOp = (VkAttachmentLoadOp)z->stencil_load_op;
            /* GX pipelines never enable stencil testing. */
            c->stencil.storeOp = z->stencil_store_op == SDL_GPU_STOREOP_STORE ?
                VK_ATTACHMENT_STORE_OP_STORE : VK_ATTACHMENT_STORE_OP_DONT_CARE;
            c->render.pStencilAttachment = &c->stencil;
        }
    }
    vkCmdBeginRendering(c->command, &c->render);
    c->rendering = true;
    vk_viewport((GfxPass *)c, &(GfxViewport){0, 0, (float)extent.width, (float)extent.height, 0, 1});
    vk_scissor((GfxPass *)c, &(GfxRect){0, 0, (int)extent.width, (int)extent.height});
    return (GfxPass *)c;
}
static void vk_end_render(GfxPass *p)
{
    GfxCmd *c = (GfxCmd *)p;
    if (c->rendering) vkCmdEndRendering(c->command);
    c->rendering = false;
    c->pipeline = NULL;
}
/* Snapshot a stage's bindings into a fresh set: updating a set referenced
   by an earlier draw would change (or invalidate) that draw. */
static void bind_uniforms(GfxCmd *c, unsigned stage)
{
    GfxPipeline *p = c->pipeline;
    unsigned set = 1 + 2 * stage;
    if (!p || !p->counts[set] || c->failed) return;
    bool changed = c->uniform_layout[stage] != p->layout.handle;
    for (unsigned i = 0; i < p->counts[set]; ++i) {
        VkDescriptorBufferInfo *info = &c->uniforms[stage][i];
        if (info->buffer &&
            (!(c->bound_uniform_valid[stage] & (1u << i)) ||
             memcmp(info, &c->bound_uniforms[stage][i], sizeof *info)))
            changed = true;
    }
    if (!changed) return;
    VkWriteDescriptorSet writes[4];
    unsigned n = 0;
    for (unsigned i = 0; i < p->counts[set]; ++i) {
        if (!c->uniforms[stage][i].buffer) continue;
        writes[n++] = (VkWriteDescriptorSet){ .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
            .dstBinding = i, .descriptorCount = 1, .descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
            .pBufferInfo = &c->uniforms[stage][i] };
    }
    if (!n) return;
    UniformPool **link = c->current_pool ? &c->current_pool : &c->pools;
    if (*link && (*link)->used == 256) link = &(*link)->next;
    if (!*link) {
        UniformPool *pool = calloc(1, sizeof *pool);
        VkDescriptorPoolSize size = { VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 256 * 4 };
        VkDescriptorPoolCreateInfo info = { .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,
            .maxSets = 256, .poolSizeCount = 1, .pPoolSizes = &size };
        if (!pool || !VK_CHECK(vkCreateDescriptorPool(c->core->device, &info, NULL, &pool->handle))) {
            free(pool);
            c->failed = true;
            return;
        }
        *link = pool;
    }
    c->current_pool = *link;
    VkDescriptorSetAllocateInfo alloc = { .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,
        .descriptorPool = (*link)->handle, .descriptorSetCount = 1, .pSetLayouts = &p->layout.sets[set] };
    VkDescriptorSet descriptor;
    if (!VK_CHECK(vkAllocateDescriptorSets(c->core->device, &alloc, &descriptor))) {
        c->failed = true;
        return;
    }
    ++(*link)->used;
    for (unsigned i = 0; i < n; ++i) writes[i].dstSet = descriptor;
    vkUpdateDescriptorSets(c->core->device, n, writes, 0, NULL);
    vkCmdBindDescriptorSets(c->command, VK_PIPELINE_BIND_POINT_GRAPHICS, p->layout.handle,
                            set, 1, &descriptor, 0, NULL);
    c->uniform_layout[stage] = p->layout.handle;
    c->bound_uniform_valid[stage] = 0;
    for (unsigned i = 0; i < p->counts[set]; ++i) {
        if (!c->uniforms[stage][i].buffer) continue;
        c->bound_uniforms[stage][i] = c->uniforms[stage][i];
        c->bound_uniform_valid[stage] |= (unsigned char)(1u << i);
    }
}
static void push_samplers(GfxCmd *c)
{
    GfxPipeline *p = c->pipeline;
    if (!p) return;
    VkWriteDescriptorSet writes[16];
    unsigned n = 0;
    for (unsigned i = 0; i < p->counts[2]; ++i) {
        if (!c->sampled[i].imageView) continue;
        writes[n++] = (VkWriteDescriptorSet){ .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
            .dstBinding = i, .descriptorCount = 1, .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
            .pImageInfo = &c->sampled[i] };
    }
    if (n) vkCmdPushDescriptorSetKHR(c->command, VK_PIPELINE_BIND_POINT_GRAPHICS, p->layout.handle, 2, n, writes);
}

static void vk_bind_pipeline(GfxPass *pass, GfxPipeline *p)
{
    GfxCmd *c = (GfxCmd *)pass;
    if (c->pipeline == p || c->failed) return;
    vkCmdBindPipeline(c->command, VK_PIPELINE_BIND_POINT_GRAPHICS, p->handle);
    c->pipeline = p;
    const int scope = prof_draw_scope(c);
    if (scope >= 0)
        ++c->counters.draw[scope].binds;
    /* A layout without a stage's uniforms may disturb that stage's old
       set when it binds another set. Do not reuse the old cached binding. */
    if (!p->counts[1]) c->uniform_layout[0] = VK_NULL_HANDLE;
    if (!p->counts[3]) c->uniform_layout[1] = VK_NULL_HANDLE;
    bind_uniforms(c, 0);
    push_samplers(c);
    bind_uniforms(c, 1);
}

static void vk_bind_vb(GfxPass *p, unsigned slot, const GfxVertexBinding *b, unsigned n)
{
    GfxCmd *c = (GfxCmd *)p;
    if (c->failed) return;
    for (unsigned j = 0; j < n; ++j) {
        GfxBuffer *buffer = (GfxBuffer *)b[j].buffer;
        VkDeviceSize offset = b[j].offset;
        VkBuffer handle = buffer->buffer.handle;
        if (buffer->stream) {
            handle = buffer->stream_buffer;
            offset += buffer->stream_offset;
        }
        vkCmdBindVertexBuffers(c->command, slot + j, 1, &handle, &offset);
    }
}
static void vk_bind_index_buffer(GfxPass *p, const GfxVertexBinding *b, bool index32)
{
    GfxCmd *c = (GfxCmd *)p;
    if (c->failed) return;
    GfxBuffer *buffer = (GfxBuffer *)b->buffer;
    VkBuffer handle = buffer->stream ? buffer->stream_buffer : buffer->buffer.handle;
    VkDeviceSize offset = b->offset + (buffer->stream ? buffer->stream_offset : 0);
    vkCmdBindIndexBuffer(c->command, handle, offset,
        index32 ? VK_INDEX_TYPE_UINT32 : VK_INDEX_TYPE_UINT16);
}
static void vk_bind_fragment_samplers(GfxPass *pass, unsigned slot, GfxTextureSamplerBinding *b, unsigned n)
{
    GfxCmd *c = (GfxCmd *)pass;
    if (c->failed) return;
    if (slot > SDL_arraysize(c->sampled) || n > SDL_arraysize(c->sampled) - slot) { c->failed = true; return; }
    bool split = false;
    for (unsigned i = 0; i < n; ++i) {
        GfxTexture *t = b[i].texture;
        bool is_target = false;
        for (unsigned a = 0; a < c->render.colorAttachmentCount; ++a)
            is_target |= t == c->color_target[a];
        if (!t || !b[i].sampler || is_target || t == c->depth_target) {
            port_log("vulkan: invalid sampler slot %u texture=%p sampler=%p target=%d depth=%d\n",
                     slot+i, (void *)t, (void *)b[i].sampler, is_target, t == c->depth_target);
            c->failed = true;
            return;
        }
        size_t j = 0;
        while (j < c->image_count && c->images[j].texture != t) ++j;
        if (j == c->image_count || c->images[j].last != VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL) {
            /* First use gets its barrier in the submission preamble. Only a
               previous, incompatible use in THIS command requires a split. */
            if (j < c->image_count && !split) {
                vkCmdEndRendering(c->command);
                c->rendering = false;
                split = true;
            }
            if (!use_image(c, t, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL)) return;
        }
        c->sampled[slot + i] = (VkDescriptorImageInfo){ b[i].sampler->handle, t->image.view,
                                                VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL };
    }
    if (split) {
        for (unsigned a = 0; a < c->render.colorAttachmentCount; ++a) {
            if (!use_image(c, c->color_target[a], c->color[a].imageLayout)) return;
            c->color[a].loadOp = VK_ATTACHMENT_LOAD_OP_LOAD;
        }
        if (c->depth_target && !use_image(c, c->depth_target, c->depth.imageLayout)) return;
        c->depth.loadOp = VK_ATTACHMENT_LOAD_OP_LOAD;
        c->stencil.loadOp = c->stencil.storeOp == VK_ATTACHMENT_STORE_OP_STORE ?
            VK_ATTACHMENT_LOAD_OP_LOAD : VK_ATTACHMENT_LOAD_OP_DONT_CARE;
        vkCmdBeginRendering(c->command, &c->render);
        c->rendering = true;
    }
    push_samplers(c);
}
static void push_uniform(GfxCmd *c, unsigned stage, unsigned slot, const void *data, size_t size)
{
    VkDescriptorBufferInfo info = { .range = size };
    void *mapped;
    if (c->failed) return;
    if (slot >= SDL_arraysize(c->uniforms[stage]) || !data ||
        !port_vk_frame_upload(c->core, &c->uploads, size, c->uniform_alignment,
                              &info.buffer, &info.offset, &mapped)) {
        port_log("vulkan: uniform upload failed stage=%u slot=%u size=%llu\n",
                 stage, slot, (unsigned long long)size);
        c->failed = true;
        return;
    }
    memcpy(mapped, data, size);
    c->uniforms[stage][slot] = info;
    if (c->pipeline && slot < c->pipeline->counts[1 + 2 * stage]) bind_uniforms(c, stage);
}

static void vk_push_vertex_uniform(GfxCmd *c, unsigned slot, const void *data, size_t size)
{
    push_uniform(c, 0, slot, data, size);
}
static void vk_push_fragment_uniform(GfxCmd *c, unsigned slot, const void *data, size_t size)
{
    push_uniform(c, 1, slot, data, size);
}
static void vk_viewport(GfxPass *p, const GfxViewport *v)
{
    VkViewport viewport = { v->x, v->y + v->h, v->w, -v->h, v->min_depth, v->max_depth };
    vkCmdSetViewport(((GfxCmd *)p)->command, 0, 1, &viewport);
}
static void vk_scissor(GfxPass *p, const GfxRect *r)
{
    GfxCmd *c = (GfxCmd *)p;
    VkExtent2D extent = c->render.renderArea.extent;
    int32_t x = SDL_clamp(r->x, 0, (int32_t)extent.width);
    int32_t y = SDL_clamp(r->y, 0, (int32_t)extent.height);
    int64_t right = SDL_clamp((int64_t)r->x + r->w, x, (int64_t)extent.width);
    int64_t bottom = SDL_clamp((int64_t)r->y + r->h, y, (int64_t)extent.height);
    VkRect2D rect = { {x, y}, {(uint32_t)(right - x), (uint32_t)(bottom - y)} };
    vkCmdSetScissor(c->command, 0, 1, &rect);
}
static void vk_draw(GfxPass *p, unsigned n, unsigned instances, unsigned first, unsigned first_instance)
{
    GfxCmd *c = (GfxCmd *)p;
    if (c->failed) return;
    vkCmdDraw(c->command, n, instances, first, first_instance);
    if (c->core->profile_counters) profile_draw(c, n, instances);
}
static void vk_draw_indexed(GfxPass *p, unsigned n, unsigned instances, unsigned first, int vertex, unsigned first_instance)
{
    GfxCmd *c = (GfxCmd *)p;
    if (c->failed) return;
    vkCmdDrawIndexed(c->command, n, instances, first, vertex, first_instance);
    if (c->core->profile_counters) profile_draw(c, n, instances);
}
static void vk_blit(GfxCmd *c, const GfxBlitInfo *i)
{
    const SDL_GPUBlitRegion *s = &i->source, *d = &i->destination;
    GfxTexture *src = (GfxTexture *)s->texture, *dst = (GfxTexture *)d->texture;
    if (c->rendering || !src || !dst || src == dst) { c->failed = true; return; }
    if (!use_image(c, src, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL) ||
        !use_image(c, dst, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL)) return;
    if (i->load_op == SDL_GPU_LOADOP_CLEAR) {
        VkClearColorValue clear = { .float32 = {i->clear_color.r, i->clear_color.g,
                                               i->clear_color.b, i->clear_color.a} };
        VkImageSubresourceRange range = { dst->aspect, d->mip_level, 1, d->layer_or_depth_plane, 1 };
        vkCmdClearColorImage(c->command, dst->image.handle, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                             &clear, 1, &range);
        if (!use_image(c, dst, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL)) return;
    }
    unsigned copy_slot = COPY_EFB;
    if (c->core->profile_counters && c->prof_open) {
        if (c->prof_name == (unsigned)prof_name_id("world_copy")) copy_slot = COPY_RESOLVE;
        if (c->prof_name == (unsigned)prof_name_id("hudless")) copy_slot = COPY_HUDLESS;
        if (c->prof_name == (unsigned)prof_name_id("present_copy")) copy_slot = COPY_PRESENT;
    }
    bool xflip = (i->flip_mode & SDL_FLIP_HORIZONTAL) != 0;
    bool yflip = (i->flip_mode & SDL_FLIP_VERTICAL) != 0;
    if (!xflip && !yflip && s->w && s->h && s->w == d->w && s->h == d->h &&
        src->image.format == dst->image.format &&
        (src->image.format == VK_FORMAT_R8G8B8A8_UNORM || src->image.format == VK_FORMAT_B8G8R8A8_UNORM)) {
        VkImageCopy region = {
            .srcSubresource = {src->aspect, s->mip_level, s->layer_or_depth_plane, 1},
            .dstSubresource = {dst->aspect, d->mip_level, d->layer_or_depth_plane, 1},
            .srcOffset = {s->x, s->y, 0}, .dstOffset = {d->x, d->y, 0}, .extent = {s->w, s->h, 1}
        };
        vkCmdCopyImage(c->command, src->image.handle, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                       dst->image.handle, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &region);
        profile_copy(c, copy_slot, dst, s->w, s->h, d->w, d->h, false);
        return;
    }
    VkImageBlit2 region = { .sType = VK_STRUCTURE_TYPE_IMAGE_BLIT_2,
        .srcSubresource = {src->aspect, s->mip_level, s->layer_or_depth_plane, 1},
        .dstSubresource = {dst->aspect, d->mip_level, d->layer_or_depth_plane, 1},
        .srcOffsets = {{s->x + (xflip ? s->w : 0), s->y + (yflip ? s->h : 0), 0},
                       {s->x + (xflip ? 0 : s->w), s->y + (yflip ? 0 : s->h), 1}},
        .dstOffsets = {{d->x, d->y, 0}, {d->x + d->w, d->y + d->h, 1}} };
    VkBlitImageInfo2 blit = { .sType = VK_STRUCTURE_TYPE_BLIT_IMAGE_INFO_2,
        .srcImage = src->image.handle, .srcImageLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
        .dstImage = dst->image.handle, .dstImageLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
        .regionCount = 1, .pRegions = &region,
        .filter = i->filter == SDL_GPU_FILTER_LINEAR ? VK_FILTER_LINEAR : VK_FILTER_NEAREST };
    vkCmdBlitImage2(c->command, &blit);
    profile_copy(c, copy_slot, dst, s->w, s->h, d->w, d->h, true);
}
/* gfx.c carries opaque backend handles through SDL-typed description fields. */
static void *vk_texture_handle(GfxTexture *t) { return t; }
void gfx_gpu_vk_backend(GfxGpuBackend *b)
{
    memset(b,0,sizeof *b);
    b->create_texture=vk_texture;b->create_texture_info=vk_texture_info;b->release_texture=vk_texture_release;
    b->create_sampler=vk_sampler;b->create_sampler_info=vk_sampler_info;b->release_sampler=vk_sampler_release;
    b->create_transfer=vk_transfer;b->release_transfer=vk_release_transfer;b->map_transfer=vk_map;b->unmap_transfer=vk_unmap;
    b->begin_copy=vk_copy;b->upload_texture=vk_upload_texture;b->upload_buffer=vk_upload_buffer;b->download_texture=vk_download;b->end_copy=vk_end_copy;
    b->driver=vk_driver;b->supports_format=vk_format;b->max_sampler_lod_bias=vk_max_sampler_lod_bias;b->create_buffer=vk_buffer;b->release_buffer=vk_release_buffer;
    b->acquire_command=vk_command;b->submit=vk_submit;b->submit_fence=vk_submit_fence;b->wait_fence=vk_wait;b->release_fence=vk_release_fence;b->release_command=vk_release_command;
    b->create_pipeline=vk_pipeline;b->create_pipeline_spec=vk_pipeline_spec;b->release_pipeline=vk_release_pipeline;b->create_shader=vk_shader;b->release_shader=vk_release_shader;
    b->begin_render=vk_render;b->end_render=vk_end_render;b->bind_pipeline=vk_bind_pipeline;b->bind_vertex_buffers=vk_bind_vb;b->bind_fragment_samplers=vk_bind_fragment_samplers;
    b->bind_index_buffer=vk_bind_index_buffer;b->draw_indexed=vk_draw_indexed;
     b->push_vertex_uniform=vk_push_vertex_uniform;b->push_fragment_uniform=vk_push_fragment_uniform;b->viewport=vk_viewport;b->scissor=vk_scissor;b->set_scissor=vk_scissor;b->draw=vk_draw;b->blit=vk_blit;b->sdl_texture=vk_texture_handle;
     b->prof_begin=vk_prof_begin;b->prof_end=vk_prof_end;
     const char *env = SDL_getenv("ZOIDS_GPU_COUNTERS");
     if (env && !strcmp(env, "1")) b->prof_classify_draw=vk_classify_draw;
}
