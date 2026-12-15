/* VMA resources and uploads recorded into the current frame. */
#include "vk_internal.h"
#include <stdlib.h>
#include <string.h>

int port_vk_buffer_create(PortVkCore *core, VkDeviceSize size, VkBufferUsageFlags usage,
                          VmaMemoryUsage memory_usage, VmaAllocationCreateFlags flags,
                          VkMemoryPropertyFlags required, PortVkBuffer *buffer)
{
    memset(buffer, 0, sizeof *buffer);
    if (!size || !usage)
        return 0;
    VkBufferCreateInfo info = { .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
        .size = size, .usage = usage, .sharingMode = VK_SHARING_MODE_EXCLUSIVE };
    VmaAllocationCreateInfo alloc = { .usage = memory_usage, .flags = flags, .requiredFlags = required };
    VmaAllocationInfo details;
    if (!VK_CHECK(vmaCreateBuffer(core->allocator, &info, &alloc, &buffer->handle,
                                  &buffer->allocation, &details)))
        return 0;
    buffer->size = size;
    buffer->mapped = details.pMappedData;
    return 1;
}

void port_vk_buffer_destroy(PortVkCore *core, PortVkBuffer *buffer)
{
    if (buffer->handle)
        vmaDestroyBuffer(core->allocator, buffer->handle, buffer->allocation);
    memset(buffer, 0, sizeof *buffer);
}

static int image_create(PortVkCore *core, VkExtent2D extent, VkFormat format, uint32_t mip_levels,
                        VkImageUsageFlags usage, VkImageAspectFlags aspect, int cube, PortVkImage *image)
{
    memset(image, 0, sizeof *image);
    if (!extent.width || !extent.height || !mip_levels || !usage || !aspect)
        return 0;
    VkImageCreateInfo info = { .sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
        .flags = cube ? VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT : 0,
        .imageType = VK_IMAGE_TYPE_2D, .format = format,
        .extent = { extent.width, extent.height, 1 }, .mipLevels = mip_levels,
        .arrayLayers = cube ? 6 : 1, .samples = VK_SAMPLE_COUNT_1_BIT, .tiling = VK_IMAGE_TILING_OPTIMAL,
        .usage = usage, .sharingMode = VK_SHARING_MODE_EXCLUSIVE, .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED };
    VmaAllocationCreateInfo alloc = { .usage = VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE };
    if (!VK_CHECK(vmaCreateImage(core->allocator, &info, &alloc, &image->handle, &image->allocation, NULL)))
        return 0;
    VkImageViewCreateInfo view = { .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
        .image = image->handle, .viewType = cube ? VK_IMAGE_VIEW_TYPE_CUBE : VK_IMAGE_VIEW_TYPE_2D,
        .format = format,
        .subresourceRange = { .aspectMask = aspect, .levelCount = mip_levels, .layerCount = info.arrayLayers } };
    if (!VK_CHECK(vkCreateImageView(core->device, &view, NULL, &image->view))) {
        port_vk_image_destroy(core, image);
        return 0;
    }
    image->format = format;
    image->extent = extent;
    image->mip_levels = mip_levels;
    return 1;
}

int port_vk_image_create(PortVkCore *core, VkExtent2D extent, VkFormat format, uint32_t mip_levels,
                         VkImageUsageFlags usage, VkImageAspectFlags aspect, PortVkImage *image)
{
    return image_create(core, extent, format, mip_levels, usage, aspect, 0, image);
}

int port_vk_image_create_cube(PortVkCore *core, VkExtent2D extent, VkFormat format, uint32_t mip_levels,
                              VkImageUsageFlags usage, PortVkImage *image)
{
    return extent.width == extent.height &&
           image_create(core, extent, format, mip_levels, usage, VK_IMAGE_ASPECT_COLOR_BIT, 1, image);
}

void port_vk_image_destroy(PortVkCore *core, PortVkImage *image)
{
    if (image->view)
        vkDestroyImageView(core->device, image->view, NULL);
    if (image->handle)
        vmaDestroyImage(core->allocator, image->handle, image->allocation);
    memset(image, 0, sizeof *image);
}

struct PortVkSamplerEntry {
    PortVkSamplerKey key;
    VkSampler sampler;
    PortVkSamplerEntry *next;
};

static int sampler_equal(const PortVkSamplerKey *a, const PortVkSamplerKey *b)
{
    return a->mag_filter == b->mag_filter && a->min_filter == b->min_filter &&
        a->mipmap_mode == b->mipmap_mode && a->address_u == b->address_u &&
        a->address_v == b->address_v && a->address_w == b->address_w &&
        a->mip_lod_bias == b->mip_lod_bias && a->min_lod == b->min_lod &&
        a->max_lod == b->max_lod && a->anisotropy_enable == b->anisotropy_enable &&
        a->max_anisotropy == b->max_anisotropy && a->compare_enable == b->compare_enable &&
        a->compare_op == b->compare_op && a->border_color == b->border_color &&
        a->unnormalized_coordinates == b->unnormalized_coordinates;
}

int port_vk_sampler_get(PortVkCore *core, PortVkSamplerCache *cache,
                        const PortVkSamplerKey *key, VkSampler *sampler)
{
    *sampler = VK_NULL_HANDLE;
    for (PortVkSamplerEntry *e = cache->entries; e; e = e->next)
        if (sampler_equal(&e->key, key)) {
            *sampler = e->sampler;
            return 1;
        }
    if (key->anisotropy_enable && !(key->max_anisotropy >= 1.0f &&
                                    key->max_anisotropy <= core->max_sampler_anisotropy))
        return 0;
    PortVkSamplerEntry *entry = malloc(sizeof *entry);
    if (!entry)
        return 0;
    VkSamplerCreateInfo info = { .sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO,
        .magFilter = key->mag_filter, .minFilter = key->min_filter, .mipmapMode = key->mipmap_mode,
        .addressModeU = key->address_u, .addressModeV = key->address_v, .addressModeW = key->address_w,
        .mipLodBias = key->mip_lod_bias, .anisotropyEnable = key->anisotropy_enable,
        .maxAnisotropy = key->max_anisotropy, .compareEnable = key->compare_enable,
        .compareOp = key->compare_op, .minLod = key->min_lod, .maxLod = key->max_lod,
        .borderColor = key->border_color, .unnormalizedCoordinates = key->unnormalized_coordinates };
    if (!VK_CHECK(vkCreateSampler(core->device, &info, NULL, &entry->sampler))) {
        free(entry);
        return 0;
    }
    entry->key = *key;
    entry->next = cache->entries;
    cache->entries = entry;
    *sampler = entry->sampler;
    return 1;
}

void port_vk_sampler_cache_destroy(PortVkCore *core, PortVkSamplerCache *cache)
{
    while (cache->entries) {
        PortVkSamplerEntry *entry = cache->entries;
        cache->entries = entry->next;
        vkDestroySampler(core->device, entry->sampler, NULL);
        free(entry);
    }
}

int port_vk_image_upload(PortVkCore *core, PortVkFrame *frame, PortVkImage *image,
                         const void *data, VkDeviceSize size, VkDeviceSize alignment,
                         const VkBufferImageCopy *region, VkImageLayout old_layout,
                         VkPipelineStageFlags2 src_stage, VkAccessFlags2 src_access,
                         VkImageLayout new_layout, VkPipelineStageFlags2 dst_stage,
                         VkAccessFlags2 dst_access)
{
    if (!data || !region || region->bufferOffset || !alignment || alignment % 4 ||
        size > SIZE_MAX || !image->handle || !region->imageSubresource.aspectMask ||
        region->imageSubresource.mipLevel >= image->mip_levels ||
        region->imageSubresource.baseArrayLayer || region->imageSubresource.layerCount != 1)
        return 0;
    VkBuffer buffer;
    VkDeviceSize offset;
    void *mapped;
    if (!port_vk_frame_upload(core, frame, size, alignment, &buffer, &offset, &mapped))
        return 0;
    memcpy(mapped, data, (size_t)size);
    VkImageMemoryBarrier2 barrier = { .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2,
        .srcStageMask = src_stage, .srcAccessMask = src_access,
        .dstStageMask = VK_PIPELINE_STAGE_2_COPY_BIT, .dstAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT,
        .oldLayout = old_layout, .newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
        .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED, .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .image = image->handle, .subresourceRange = { .aspectMask = region->imageSubresource.aspectMask,
            .baseMipLevel = region->imageSubresource.mipLevel, .levelCount = 1, .layerCount = 1 } };
    VkDependencyInfo dep = { .sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO,
        .imageMemoryBarrierCount = 1, .pImageMemoryBarriers = &barrier };
    vkCmdPipelineBarrier2(frame->command, &dep);
    VkBufferImageCopy copy = *region;
    copy.bufferOffset = offset;
    vkCmdCopyBufferToImage(frame->command, buffer, image->handle, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &copy);
    barrier.srcStageMask = VK_PIPELINE_STAGE_2_COPY_BIT;
    barrier.srcAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT;
    barrier.dstStageMask = dst_stage;
    barrier.dstAccessMask = dst_access;
    barrier.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
    barrier.newLayout = new_layout;
    vkCmdPipelineBarrier2(frame->command, &dep);
    return 1;
}
