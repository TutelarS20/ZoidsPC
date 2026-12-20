/* Frame slots are recycled only after their submission fence has signalled.
   Present semaphores belong to swapchain images, not frame slots. */
#include "vk_internal.h"
#include "../gfx_gpu.h"
#include "../port.h"
#include <stdlib.h>
#include <string.h>

/* Releases can arrive on either thread, including between submissions. Move
   these entries onto a slot only AFTER waiting and draining its old fence. */
void port_vk_frames_retire(PortVkFrames *frames, PortVkDeferred *entry)
{
    SDL_LockSpinlock(&frames->pending_lock);
    entry->next = frames->pending;
    frames->pending = entry;
    SDL_UnlockSpinlock(&frames->pending_lock);
}

typedef struct OldUpload {
    VkBuffer buffer;
    VmaAllocation allocation;
} OldUpload;

static void destroy_upload(PortVkCore *core, void *data)
{
    OldUpload *old = data;
    vmaDestroyBuffer(core->allocator, old->buffer, old->allocation);
    free(old);
}

void port_vk_frame_drain(PortVkCore *core, PortVkFrame *frame)
{
    while (frame->deferred) {
        PortVkDeferred *item = frame->deferred;
        frame->deferred = item->next;
        item->destroy(core, item->data);
        free(item);
    }
}

int port_vk_frame_defer(PortVkFrame *frame, PortVkDestroyFn destroy, void *data)
{
    if (!destroy)
        return 0;
    PortVkDeferred *item = malloc(sizeof *item);
    if (!item)
        return 0;
    item->destroy = destroy;
    item->data = data;
    item->next = frame->deferred;
    frame->deferred = item;
    return 1;
}

int port_vk_frames_init(PortVkCore *core, PortVkFrames *frames)
{
    memset(frames, 0, sizeof *frames);
    for (unsigned i = 0; i < PORT_VK_FRAMES_IN_FLIGHT; ++i) {
        PortVkFrame *frame = &frames->frames[i];
        VkCommandPoolCreateInfo pool = { .sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
            .flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT, .queueFamilyIndex = core->queue_family };
        if (!VK_CHECK(vkCreateCommandPool(core->device, &pool, NULL, &frame->pool)))
            goto fail;
        VkCommandBufferAllocateInfo command = { .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
            .commandPool = frame->pool, .level = VK_COMMAND_BUFFER_LEVEL_PRIMARY, .commandBufferCount = 1 };
        if (!VK_CHECK(vkAllocateCommandBuffers(core->device, &command, &frame->command)))
            goto fail;
        VkFenceCreateInfo fence = { .sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO, .flags = VK_FENCE_CREATE_SIGNALED_BIT };
        if (!VK_CHECK(vkCreateFence(core->device, &fence, NULL, &frame->fence)))
            goto fail;
        VkSemaphoreCreateInfo semaphore = { .sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO };
        if (!VK_CHECK(vkCreateSemaphore(core->device, &semaphore, NULL, &frame->acquire)))
            goto fail;
    }
    return 1;
fail:
    port_vk_frames_destroy(core, frames);
    return 0;
}

void port_vk_frames_destroy(PortVkCore *core, PortVkFrames *frames)
{
    if (core->device)
        VK_CHECK(port_vk_wait_idle(core));
    for (uint32_t i = 0; i < frames->finished_count; ++i)
        if (frames->finished[i])
            vkDestroySemaphore(core->device, frames->finished[i], NULL);
    free(frames->finished);
    for (unsigned i = 0; i < PORT_VK_FRAMES_IN_FLIGHT; ++i) {
        PortVkFrame *frame = &frames->frames[i];
        port_vk_frame_drain(core, frame);
        if (i == 0) {
            frame->deferred = frames->pending;
            frames->pending = NULL;
            port_vk_frame_drain(core, frame);
        }
        if (frame->upload)
            vmaDestroyBuffer(core->allocator, frame->upload, frame->upload_allocation);
        if (frame->acquire) vkDestroySemaphore(core->device, frame->acquire, NULL);
        if (frame->fence) vkDestroyFence(core->device, frame->fence, NULL);
        if (frame->pool) vkDestroyCommandPool(core->device, frame->pool, NULL);
    }
    memset(frames, 0, sizeof *frames);
}

static int sync_images(PortVkCore *core, PortVkSwapchain *swapchain, PortVkFrames *frames)
{
    if (frames->generation == swapchain->generation && frames->finished_count == swapchain->image_count)
        return 1;
    /* swapchain_recreate waited for all submissions and presentations. */
    for (uint32_t i = 0; i < frames->finished_count; ++i)
        vkDestroySemaphore(core->device, frames->finished[i], NULL);
    free(frames->finished);
    frames->finished = calloc(swapchain->image_count, sizeof *frames->finished);
    frames->finished_count = 0;
    if (!frames->finished)
        return 0;
    VkSemaphoreCreateInfo info = { .sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO };
    for (uint32_t i = 0; i < swapchain->image_count; ++i) {
        if (!VK_CHECK(vkCreateSemaphore(core->device, &info, NULL, &frames->finished[i])))
            return 0;
        ++frames->finished_count;
    }
    frames->generation = swapchain->generation;
    return 1;
}

int port_vk_frame_begin(PortVkCore *core, PortVkSwapchain *swapchain, PortVkFrames *frames, int graph)
{
    if (frames->active)
        return -1;
    if (swapchain->dirty || !swapchain->handle)
        return 0;
    if (!sync_images(core, swapchain, frames))
        return -1;
    PortVkFrame *frame = &frames->frames[frames->current];
    if (frame->replay_fence) {
        GfxDevice *device = gfx_gpu_vk_device();
        if (!gfx_gpu_wait_fence(device, frame->replay_fence)) return -1;
        gfx_gpu_release_fence(device, frame->replay_fence);
        frame->replay_fence = NULL;
    } else if (!VK_CHECK(vkWaitForFences(core->device, 1, &frame->fence, VK_TRUE, UINT64_MAX)))
        return -1;
    port_vk_frame_drain(core, frame);
    frame->upload_used = 0;
    VkResult result = swapchain->acquire_image(core->device, swapchain->handle, UINT64_MAX,
                                             frame->acquire, VK_NULL_HANDLE, &frames->image_index);
    if (result == VK_ERROR_OUT_OF_DATE_KHR) {
        swapchain->dirty = 1;
        return 0;
    }
    frames->suboptimal = result == VK_SUBOPTIMAL_KHR;
    if (!frames->suboptimal && !VK_CHECK(result))
        return -1;
    if (graph && !VK_CHECK(vkResetCommandPool(core->device, frame->pool, 0)))
        return -1;
    VkCommandBufferBeginInfo begin = { .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
        .flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT };
    if (graph && !VK_CHECK(vkBeginCommandBuffer(frame->command, &begin)))
        return -1;
    SDL_LockSpinlock(&frames->pending_lock);
    frame->deferred = frames->pending;
    frames->pending = NULL;
    SDL_UnlockSpinlock(&frames->pending_lock);
    frames->active = 1;
    return 1;
}

int port_vk_frame_end(PortVkCore *core, PortVkSwapchain *swapchain, PortVkFrames *frames)
{
    if (!frames->active)
        return -1;
    PortVkFrame *frame = &frames->frames[frames->current];
    if (frame->upload && !port_vk_frame_flush(core, frame, 0, frame->upload_used))
        return -1;
    if (!VK_CHECK(vkEndCommandBuffer(frame->command)))
        return -1;
    if (!VK_CHECK(vkResetFences(core->device, 1, &frame->fence)))
        return -1;
    VkSemaphoreSubmitInfo wait = { .sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO,
        .semaphore = frame->acquire, .stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT };
    VkSemaphoreSubmitInfo signal = { .sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO,
        .semaphore = frames->finished[frames->image_index], .stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT };
    VkCommandBufferSubmitInfo command = { .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO,
        .commandBuffer = frame->command };
    VkSubmitInfo2 submit = { .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO_2, .waitSemaphoreInfoCount = 1,
        .pWaitSemaphoreInfos = &wait, .commandBufferInfoCount = 1, .pCommandBufferInfos = &command,
        .signalSemaphoreInfoCount = 1, .pSignalSemaphoreInfos = &signal };
    SDL_LockMutex(core->queue_mutex);
    int ok = VK_CHECK(vkQueueSubmit2(core->queue, 1, &submit, frame->fence));
    SDL_UnlockMutex(core->queue_mutex);
    return ok ? port_vk_frame_present(core, swapchain, frames) : -1;
}

int port_vk_frame_present(PortVkCore *core, PortVkSwapchain *swapchain, PortVkFrames *frames)
{
    VkPresentInfoKHR present = { .sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR,
        .waitSemaphoreCount = 1, .pWaitSemaphores = &frames->finished[frames->image_index],
        .swapchainCount = 1, .pSwapchains = &swapchain->handle, .pImageIndices = &frames->image_index };
    if (!swapchain->fsr)
        SDL_LockMutex(core->queue_mutex);
    VkResult result = swapchain->present_image(core->queue, &present);
    if (!swapchain->fsr)
        SDL_UnlockMutex(core->queue_mutex);
    frames->active = 0;
    frames->current = (frames->current + 1) % PORT_VK_FRAMES_IN_FLIGHT;
    bool suboptimal = result == VK_SUBOPTIMAL_KHR || frames->suboptimal;
#ifdef __ANDROID__
    /* A rotated surface can report SUBOPTIMAL for every unrotated image.
       SDL resize/restore and OUT_OF_DATE still trigger a rebuild. */
    if (suboptimal && swapchain->compositor_rotation) {
        if (swapchain->generation == 1) {
            static bool logged;
            if (!logged) port_log("vulkan: compositor rotation, keeping usable SUBOPTIMAL swapchain\n");
            logged = true;
        }
        suboptimal = false;
    }
#endif
    if (result == VK_ERROR_OUT_OF_DATE_KHR || suboptimal)
        swapchain->dirty = 1;
    if (result != VK_SUCCESS && result != VK_ERROR_OUT_OF_DATE_KHR && result != VK_SUBOPTIMAL_KHR) {
        VK_CHECK(result);
        return -1;
    }
    return swapchain->dirty ? 0 : 1;
}

int port_vk_frame_flush(PortVkCore *core, PortVkFrame *frame, VkDeviceSize offset, VkDeviceSize size)
{
    if (!size)
        return 1;
    if (!frame->upload || offset > frame->upload_size || size > frame->upload_size - offset)
        return 0;
    return VK_CHECK(vmaFlushAllocation(core->allocator, frame->upload_allocation, offset, size));
}

int port_vk_frame_upload(PortVkCore *core, PortVkFrame *frame, VkDeviceSize size,
                         VkDeviceSize alignment, VkBuffer *buffer, VkDeviceSize *offset, void **mapped)
{
    if (!size || !buffer || !offset || !mapped)
        return 0;
    if (!alignment) alignment = 1;
    VkDeviceSize padding = (alignment - frame->upload_used % alignment) % alignment;
    if (frame->upload_used > UINT64_MAX - padding || frame->upload_used + padding > UINT64_MAX - size)
        return 0;
    VkDeviceSize start = frame->upload_used + padding;
    if (start + size > frame->upload_size) {
        VkDeviceSize capacity = frame->upload_size ? frame->upload_size : 65536;
        if (frame->upload_size && capacity <= UINT64_MAX / 2)
            capacity *= 2;
        while (capacity < size) {
            if (capacity > UINT64_MAX / 2) { capacity = size; break; }
            capacity *= 2;
        }
        VkBufferCreateInfo info = { .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
            .size = capacity, .usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT | VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT |
                                    VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_INDEX_BUFFER_BIT,
            .sharingMode = VK_SHARING_MODE_EXCLUSIVE };
        VmaAllocationCreateInfo alloc = { .flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT |
                                                  VMA_ALLOCATION_CREATE_MAPPED_BIT,
                                          .usage = VMA_MEMORY_USAGE_AUTO };
        VkBuffer new_buffer;
        VmaAllocation allocation;
        VmaAllocationInfo details;
        if (!VK_CHECK(vmaCreateBuffer(core->allocator, &info, &alloc, &new_buffer, &allocation, &details)))
            return 0;
        if (frame->upload) {
            OldUpload *old = malloc(sizeof *old);
            if (!old || !port_vk_frame_flush(core, frame, 0, frame->upload_used)) {
                free(old);
                vmaDestroyBuffer(core->allocator, new_buffer, allocation);
                return 0;
            }
            old->buffer = frame->upload;
            old->allocation = frame->upload_allocation;
            if (!port_vk_frame_defer(frame, destroy_upload, old)) {
                free(old);
                vmaDestroyBuffer(core->allocator, new_buffer, allocation);
                return 0;
            }
        }
        frame->upload = new_buffer;
        frame->upload_allocation = allocation;
        frame->upload_map = details.pMappedData;
        frame->upload_size = capacity;
        start = 0;
    }
    *buffer = frame->upload;
    *offset = start;
    *mapped = (char *)frame->upload_map + start;
    frame->upload_used = start + size;
    return 1;
}
