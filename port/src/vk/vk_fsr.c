
#include "vk_fsr.h"

#ifdef __ANDROID__
/* No desktop SDK or runtime DLL on Android. */
int port_vk_fsr_active(void) { return 0; }
int port_vk_fsr_create(PortVkCore *core, const VkSwapchainCreateInfoKHR *info, PortVkSwapchain *swap, float hz) { return 0; }
void port_vk_fsr_destroy(PortVkCore *core, PortVkSwapchain *swap) {}
void port_vk_fsr_wait(PortVkSwapchain *swap) {}
struct GfxTexture *port_vk_fsr_hudless(PortVkSwapchain *swap, unsigned slot) { return 0; }
void port_vk_fsr_prepare(PortVkCore *core, PortVkSwapchain *swap, VkCommandBuffer cmd,
    const PortFsrFrame *frame, const PortVkImage *depth, const PortVkImage *velocity,
    const PortVkImage *hudless, int x, int y, int w, int h) {}
void port_vk_fsr_finish_capture(PortVkCore *core, PortVkSwapchain *swap) {}
uint64_t port_vk_fsr_present_count(const PortVkSwapchain *swap) { return 0; }
#else
#include "../gfx_gpu.h"
#include "../port.h"
#include "../port_debug.h"
#include <math.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
/* AMD's Vulkan header uses the C++ spelling for these public struct names. */
typedef struct FfxApiResource FfxApiResource;
typedef struct FfxApiResourceDescription FfxApiResourceDescription;
typedef struct VkQueueInfoFFXAPI VkQueueInfoFFXAPI;
#include "../../third_party/fidelityfx/ffx_framegeneration.h"
#include "../../third_party/fidelityfx/vk/ffx_api_vk.h"

typedef struct PortVkFsr {
    SDL_SharedObject *dll;
    ffxContext swapchain, generation;
    PfnFfxCreateContext create;
    PfnFfxDestroyContext destroy;
    PfnFfxQuery query;
    PfnFfxConfigure configure;
    PfnFfxDispatch dispatch;
    PFN_getLastPresentCountFFXAPI presents;
    GfxTexture *hudless[PORT_VK_FRAMES_IN_FLIGHT];
    unsigned width, height;
    int enabled, reset, broken;
#ifdef ENABLE_DEBUG_MENU
    PortVkCore *core;
    const char *farm_capture_path, *combat_capture_dir;
    char combat_capture_path[4096];
    const char *capture_path;
    int capture_index, pending_capture_index;
    float previous_forward[3], turn_speed;
    uint64_t previous_serial;
    PortVkBuffer capture;
    uint32_t capture_format, capture_w, capture_h;
    unsigned garage_frames;
#endif
} PortVkFsr;

static SDL_AtomicInt active;
static PortVkCore *game_queue_core;

int port_vk_fsr_active(void) { return SDL_GetAtomicInt(&active); }

static VkResult submit_game_queue(uint32_t count, const VkSubmitInfo *infos, VkFence fence)
{
    PortVkCore *core = game_queue_core;
    SDL_LockMutex(core->queue_mutex);
    VkResult result = vkQueueSubmit(core->queue, count, infos, fence);
    SDL_UnlockMutex(core->queue_mutex);
    return result;
}

void port_vk_fsr_wait(PortVkSwapchain *swap)
{
    if (swap->fsr && swap->fsr->swapchain) {
        struct ffxDispatchDescFrameGenerationSwapChainWaitForPresentsVK wait = {
            .header.type = FFX_API_DISPATCH_DESC_TYPE_FGSWAPCHAIN_WAIT_FOR_PRESENTS_VK
        };
        swap->fsr->dispatch(&swap->fsr->swapchain, &wait.header);
    }
}

void port_vk_fsr_destroy(PortVkCore *core, PortVkSwapchain *swap)
{
    PortVkFsr *fsr = swap->fsr;
    if (!fsr)
        return;
    port_vk_fsr_wait(swap);
    port_vk_wait_idle(core);
    if (fsr->swapchain) {
        fsr->destroy(&fsr->swapchain, NULL);
        swap->handle = VK_NULL_HANDLE;
    }
    if (fsr->generation)
        fsr->destroy(&fsr->generation, NULL);
    for (unsigned i = 0; i < PORT_VK_FRAMES_IN_FLIGHT; ++i)
        if (fsr->hudless[i])
            gfx_gpu_release_texture(gfx_gpu_vk_device(), fsr->hudless[i]);
#ifdef ENABLE_DEBUG_MENU
    port_vk_buffer_destroy(core, &fsr->capture);
#endif
    if (fsr->dll)
        SDL_UnloadObject(fsr->dll);
    free(fsr);
    swap->fsr = NULL;
    game_queue_core = NULL;
    SDL_SetAtomicInt(&active, 0);
}

static SDL_SharedObject *load_sdk(void)
{
    const char *base = SDL_GetBasePath();
    if (!base)
        return NULL;
    char *path = NULL;
    if (SDL_asprintf(&path, "%samd_fidelityfx_vk.dll", base) < 0)
        return NULL;
    SDL_SharedObject *dll = SDL_LoadObject(path);
    SDL_free(path);
    return dll;
}

int port_vk_fsr_create(PortVkCore *core, const VkSwapchainCreateInfoKHR *info, PortVkSwapchain *swap, float hz)
{
    if (!core->fsr_present || !core->fsr_acquire) {
        port_log("fsr: graphics/compute and separate present/acquire queues unavailable; using normal presentation\n");
        return 0;
    }
    PortVkFsr *fsr = calloc(1, sizeof *fsr);
    if (!fsr)
        return 0;
    swap->fsr = fsr;
#ifdef ENABLE_DEBUG_MENU
    fsr->core = core;
    fsr->farm_capture_path = getenv("ZOIDS_FSR_FARM_SHOT");
    fsr->combat_capture_dir = getenv("ZOIDS_FSR_COMBAT_SHOTS");
#endif
    fsr->dll = load_sdk();
    if (!fsr->dll) {
        port_log("fsr: amd_fidelityfx_vk.dll unavailable (%s); using normal presentation\n", SDL_GetError());
        goto fail;
    }
    fsr->create = (PfnFfxCreateContext)SDL_LoadFunction(fsr->dll, "ffxCreateContext");
    fsr->destroy = (PfnFfxDestroyContext)SDL_LoadFunction(fsr->dll, "ffxDestroyContext");
    fsr->query = (PfnFfxQuery)SDL_LoadFunction(fsr->dll, "ffxQuery");
    fsr->configure = (PfnFfxConfigure)SDL_LoadFunction(fsr->dll, "ffxConfigure");
    fsr->dispatch = (PfnFfxDispatch)SDL_LoadFunction(fsr->dll, "ffxDispatch");
    if (!fsr->create || !fsr->destroy || !fsr->query || !fsr->configure || !fsr->dispatch) {
        port_log("fsr: incomplete FidelityFX API; using normal presentation\n");
        goto fail;
    }
    /* Let the SDK compose directly into the present image when the queue
       supports graphics and compute. Transfer-only queues keep the copy path. */
    struct ffxCreateContextDescFrameGenerationSwapChainVK desc = {
        .header.type = FFX_API_CREATE_CONTEXT_DESC_TYPE_FGSWAPCHAIN_VK,
        .physicalDevice = core->physical, .device = core->device, .swapchain = &swap->handle,
        .createInfo = *info,
        .gameQueue = {core->queue, core->queue_family, submit_game_queue},
        .presentQueue = {core->fsr_present, core->fsr_present_family, NULL},
        .imageAcquireQueue = {core->fsr_acquire, core->fsr_acquire_family, NULL}
    };
    game_queue_core = core;
    ffxReturnCode_t code = fsr->create(&fsr->swapchain, &desc.header, NULL);
    if (code != FFX_API_RETURN_OK) {
        port_log("fsr: swapchain creation returned %u; using normal presentation\n", code);
        goto fail;
    }
    struct ffxQueryDescSwapchainReplacementFunctionsVK functions = {
        .header.type = FFX_API_QUERY_DESC_TYPE_FGSWAPCHAIN_FUNCTIONS_VK
    };
    if (fsr->query(&fsr->swapchain, &functions.header) || !functions.pOutGetSwapchainImagesKHR ||
        !functions.pOutAcquireNextImageKHR || !functions.pOutQueuePresentKHR) {
        port_log("fsr: swapchain entry points unavailable; using normal presentation\n");
        goto fail;
    }
    swap->get_images = functions.pOutGetSwapchainImagesKHR;
    swap->acquire_image = functions.pOutAcquireNextImageKHR;
    swap->present_image = functions.pOutQueuePresentKHR;
    fsr->presents = functions.pOutGetLastPresentCountFFXAPI;
    const char *pacing_env = SDL_getenv("ZOIDS_FSR_FG_PACING");
    if ((!pacing_env || strcmp(pacing_env, "0")) &&
        info->presentMode == VK_PRESENT_MODE_FIFO_KHR && hz >= 119.0f && hz <= 121.0f) {
        /* At 120 Hz FIFO, hand off to VSync earlier instead of spinning
           until nearly the end of the 8.33 ms interval in the SDK. */
        FfxApiSwapchainFramePacingTuning tuning = {
            .safetyMarginInMs = 1.25f, .varianceFactor = 0.1f, .hybridSpinTime = 2
        };
        struct ffxConfigureDescFrameGenerationSwapChainKeyValueVK pacing = {
            .header.type = FFX_API_CONFIGURE_DESC_TYPE_FRAMEGENERATIONSWAPCHAIN_KEYVALUE_VK,
            .key = FFX_API_CONFIGURE_FG_SWAPCHAIN_KEY_FRAMEPACINGTUNING,
            .ptr = &tuning
        };
        /* SDK 1.1.4 updates the Vulkan pacing fields before returning an
           error from its key/value wrapper. Keep the result diagnostic. */
        ffxReturnCode_t status = fsr->configure(&fsr->swapchain, &pacing.header);
        port_log("fsr: requested 1.25 ms pacing margin at %.1f Hz FIFO (SDK status %u)\n",
                 hz, status);
    }
    SDL_SetAtomicInt(&active, 1);
    port_log("fsr: Vulkan frame generation swapchain at %ux%u, %.2f Hz, FIFO %d\n",
             swap->extent.width, swap->extent.height, hz, info->presentMode == VK_PRESENT_MODE_FIFO_KHR);
    return 1;

fail:
    port_vk_fsr_destroy(core, swap);
    return 0;
}

GfxTexture *port_vk_fsr_hudless(PortVkSwapchain *swap, unsigned slot)
{
    PortVkFsr *fsr = swap->fsr;
    if (!fsr || fsr->broken)
        return NULL;
    if (!fsr->hudless[slot]) {
        GfxTextureCreateInfo info = {
            .type = SDL_GPU_TEXTURETYPE_2D, .format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM,
            .usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER,
            .width = swap->extent.width, .height = swap->extent.height,
            .layer_count_or_depth = 1, .num_levels = 1
        };
        fsr->hudless[slot] = gfx_gpu_create_texture_info(gfx_gpu_vk_device(), &info);
        if (!fsr->hudless[slot]) {
            fsr->broken = 1;
            SDL_SetAtomicInt(&active, 0);
            port_log("fsr: could not allocate HUDless color\n");
        }
    }
    return fsr->hudless[slot];
}

static VKAPI_ATTR PFN_vkVoidFunction VKAPI_CALL sdk_device_proc(VkDevice device, const char *name)
{
    PFN_vkGetDeviceProcAddr native_gdpa = port_vk_native_device_proc_addr();
    if (!native_gdpa)
        return NULL;
    /* SDK 1.1.4 requests the extension spelling even on Vulkan 1.3. */
    const char *resolved = strcmp(name, "vkGetBufferMemoryRequirements2KHR") == 0
        ? "vkGetBufferMemoryRequirements2" : name;
    PFN_vkVoidFunction function = native_gdpa(device, resolved);
    return function;
}

static int create_effect(PortVkCore *core, PortVkSwapchain *swap, unsigned w, unsigned h)
{
    PortVkFsr *fsr = swap->fsr;
    if (fsr->generation) {
        if (fsr->width == w && fsr->height == h)
            return 1;
        port_vk_fsr_wait(swap);
        port_vk_wait_idle(core);
        fsr->destroy(&fsr->generation, NULL);
    }
    struct ffxCreateContextDescFrameGenerationHudless hud = {
        .header.type = FFX_API_CREATE_CONTEXT_DESC_TYPE_FRAMEGENERATION_HUDLESS,
        .hudlessBackBufferFormat = FFX_API_SURFACE_FORMAT_R8G8B8A8_UNORM
    };
    struct ffxCreateBackendVKDesc backend = {
        .header = {FFX_API_CREATE_CONTEXT_DESC_TYPE_BACKEND_VK, &hud.header},
        .vkDevice = core->device, .vkPhysicalDevice = core->physical, .vkDeviceProcAddr = sdk_device_proc
    };
    struct ffxCreateContextDescFrameGeneration desc = {
        .header = {FFX_API_CREATE_CONTEXT_DESC_TYPE_FRAMEGENERATION, &backend.header},
        .displaySize = {swap->extent.width, swap->extent.height},
        .maxRenderSize = {w, h},
        .backBufferFormat = ffxApiGetSurfaceFormatVK(swap->format)
    };
    ffxReturnCode_t code = fsr->create(&fsr->generation, &desc.header, NULL);
    if (code != FFX_API_RETURN_OK) {
        port_log("fsr: frame generation context returned %u\n", code);
        fsr->broken = 1;
        SDL_SetAtomicInt(&active, 0);
        return 0;
    }
    fsr->width = w;
    fsr->height = h;
    fsr->reset = 1;
    fsr->enabled = 0;
    struct ffxQueryGetProviderVersion version = { .header.type = FFX_API_QUERY_DESC_TYPE_GET_PROVIDER_VERSION };
    fsr->query(&fsr->generation, &version.header);
    port_log("fsr: Frame Generation 2x ready, provider %s, input %ux%u\n",
             version.versionName ? version.versionName : "unknown", w, h);
    return 1;
}

static FfxApiResource resource(const PortVkImage *img, VkImageUsageFlags usage)
{
    VkImageCreateInfo desc = { .imageType = VK_IMAGE_TYPE_2D, .format = img->format,
        .extent = {img->extent.width, img->extent.height, 1}, .mipLevels = 1, .arrayLayers = 1, .usage = usage };
    return ffxApiGetResourceVK((void *)img->handle, ffxApiGetImageResourceDescriptionVK(img->handle, desc, 0),
                              FFX_API_RESOURCE_STATE_COMPUTE_READ);
}

#ifdef ENABLE_DEBUG_MENU
static void record_generated_capture(PortVkFsr *fsr, const ffxDispatchDescFrameGeneration *job)
{
    if (!fsr->capture_path || fsr->capture.handle || job->reset)
        return;
    const struct FfxApiResource *output = &job->outputs[0];
    fsr->capture_w = output->description.width;
    fsr->capture_h = output->description.height;
    fsr->capture_format = output->description.format;
    if (fsr->capture_format != FFX_API_SURFACE_FORMAT_B8G8R8A8_UNORM &&
        fsr->capture_format != FFX_API_SURFACE_FORMAT_R8G8B8A8_UNORM)
        return;
    VkDeviceSize bytes = (VkDeviceSize)fsr->capture_w * fsr->capture_h * 4u;
    if (!port_vk_buffer_create(fsr->core, bytes, VK_BUFFER_USAGE_TRANSFER_DST_BIT,
        VMA_MEMORY_USAGE_AUTO, VMA_ALLOCATION_CREATE_HOST_ACCESS_RANDOM_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT,
        0, &fsr->capture))
        return;

    VkImageMemoryBarrier2 barrier = { .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2,
        .srcStageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, .srcAccessMask = VK_ACCESS_2_MEMORY_WRITE_BIT,
        .dstStageMask = VK_PIPELINE_STAGE_2_COPY_BIT, .dstAccessMask = VK_ACCESS_2_TRANSFER_READ_BIT,
        .oldLayout = VK_IMAGE_LAYOUT_GENERAL, .newLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
        .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED, .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .image = (VkImage)output->resource, .subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1} };
    const VkDependencyInfo dep = { .sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO,
        .imageMemoryBarrierCount = 1, .pImageMemoryBarriers = &barrier };
    VkCommandBuffer cmd = job->commandList;
    vkCmdPipelineBarrier2(cmd, &dep);
    VkBufferImageCopy copy = { .imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1},
        .imageExtent = { fsr->capture_w, fsr->capture_h, 1 } };
    vkCmdCopyImageToBuffer(cmd, barrier.image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, fsr->capture.handle, 1, &copy);
    barrier.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
    barrier.newLayout = VK_IMAGE_LAYOUT_GENERAL;
    barrier.srcStageMask = VK_PIPELINE_STAGE_2_COPY_BIT;
    barrier.srcAccessMask = VK_ACCESS_2_TRANSFER_READ_BIT;
    barrier.dstStageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
    barrier.dstAccessMask = VK_ACCESS_2_MEMORY_READ_BIT | VK_ACCESS_2_MEMORY_WRITE_BIT;
    vkCmdPipelineBarrier2(cmd, &dep);
}
#endif

static ffxReturnCode_t generate(ffxDispatchDescFrameGeneration *job, void *user)
{
    PortVkFsr *fsr = user;
    job->numGeneratedFrames = 1;
    job->reset = job->reset || fsr->reset;
    fsr->reset = 0;
    ffxReturnCode_t result = fsr->dispatch(&fsr->generation, &job->header);
#ifdef ENABLE_DEBUG_MENU
    if (!result && job->numGeneratedFrames)
        record_generated_capture(fsr, job);
#endif
    return result;
}

void port_vk_fsr_prepare(PortVkCore *core, PortVkSwapchain *swap, VkCommandBuffer cmd,
    const PortFsrFrame *frame, const PortVkImage *depth, const PortVkImage *velocity,
    const PortVkImage *hudless, int x, int y, int w, int h)
{
    PortVkFsr *fsr = swap->fsr;
    if (!fsr)
        return;

    struct ffxConfigureDescFrameGeneration config = {
        .header.type = FFX_API_CONFIGURE_DESC_TYPE_FRAMEGENERATION,
        .swapChain = (void *)swap->handle
    };
    if (fsr->broken || !depth || !velocity || !hudless || w < 32 || h < 32 ||
        !create_effect(core, swap, frame->width, frame->height)) {
        if (fsr->enabled && fsr->generation) {
            fsr->configure(&fsr->generation, &config.header);
            fsr->reset = 1;
        }
        fsr->enabled = 0;
        return;
    }

#ifdef ENABLE_DEBUG_MENU
    fsr->garage_frames = frame->garage ? fsr->garage_frames + 1 : 0;
    fsr->capture_path = fsr->garage_frames >= 60 ? fsr->farm_capture_path : NULL;
    if (fsr->combat_capture_dir && !frame->garage) {
        const uint64_t span = frame->serial - fsr->previous_serial;
        if (fsr->previous_serial && span && span <= 3) {
            float dot = 0;
            for (int i = 0; i < 3; ++i)
                dot += frame->forward[i] * fsr->previous_forward[i];
            fsr->turn_speed = acosf(SDL_clamp(dot, -1.0f, 1.0f)) * 57295.78f / (frame->frame_ms * span);
            const int shot = port_dbg_int("fsr_capture");
            if (shot > 0 && shot != fsr->capture_index && fsr->turn_speed >= 45.0f) {
                snprintf(fsr->combat_capture_path, sizeof fsr->combat_capture_path,
                         "%s/fg_%03d.bmp", fsr->combat_capture_dir, shot);
                fsr->capture_path = fsr->combat_capture_path;
                fsr->pending_capture_index = shot;
            }
        }
        fsr->previous_serial = frame->serial;
        memcpy(fsr->previous_forward, frame->forward, sizeof fsr->previous_forward);
    }
#endif
    config.frameGenerationEnabled = true;
    config.frameGenerationCallback = generate;
    config.frameGenerationCallbackUserContext = fsr;
    config.HUDLessColor = resource(hudless, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT);
    config.generationRect = (struct FfxApiRect2D){x, y, w, h};
    config.frameID = frame->serial;
    fsr->reset |= frame->reset;
    ffxReturnCode_t result = fsr->configure(&fsr->generation, &config.header);
    if (!result) {
        struct ffxDispatchDescFrameGenerationPrepareCameraInfo camera = {
            .header.type = FFX_API_DISPATCH_DESC_TYPE_FRAMEGENERATION_PREPARE_CAMERAINFO
        };
        memcpy(camera.cameraPosition, frame->position, sizeof camera.cameraPosition);
        memcpy(camera.cameraUp, frame->up, sizeof camera.cameraUp);
        memcpy(camera.cameraRight, frame->right, sizeof camera.cameraRight);
        memcpy(camera.cameraForward, frame->forward, sizeof camera.cameraForward);
        struct ffxDispatchDescFrameGenerationPrepare prep = {
            .header = {FFX_API_DISPATCH_DESC_TYPE_FRAMEGENERATION_PREPARE, &camera.header},
            .commandList = cmd, .frameID = frame->serial, .frameTimeDelta = frame->frame_ms,
            .renderSize = {frame->width, frame->height},
            .motionVectorScale = {-(float)frame->width, -(float)frame->height},
            .jitterOffset = {frame->jitter_x, frame->jitter_y},
            .viewSpaceToMetersFactor = 1.0f,
            .cameraNear = frame->camera_near, .cameraFar = frame->camera_far,
            .cameraFovAngleVertical = frame->camera_fov,
            .depth = resource(depth, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT),
            .motionVectors = resource(velocity, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT)
        };
        result = fsr->dispatch(&fsr->generation, &prep.header);
    }
    fsr->enabled = !result;
    if (result) {
        port_log("fsr: prepare/configure returned %u; disabling generation for this swapchain\n", result);
        config.frameGenerationEnabled = false;
        fsr->configure(&fsr->generation, &config.header);
        fsr->broken = 1;
        SDL_SetAtomicInt(&active, 0);
    }
}

void port_vk_fsr_finish_capture(PortVkCore *core, PortVkSwapchain *swap)
{
#ifdef ENABLE_DEBUG_MENU
    PortVkFsr *fsr = swap->fsr;
    if (!fsr || !fsr->capture.handle)
        return;
    port_vk_fsr_wait(swap);
    if (port_vk_wait_idle(core) == VK_SUCCESS &&
        vmaInvalidateAllocation(core->allocator, fsr->capture.allocation, 0, VK_WHOLE_SIZE) == VK_SUCCESS) {
        SDL_PixelFormat format = fsr->capture_format == FFX_API_SURFACE_FORMAT_B8G8R8A8_UNORM
            ? SDL_PIXELFORMAT_BGRA32 : SDL_PIXELFORMAT_RGBA32;
        SDL_Surface *surface = SDL_CreateSurfaceFrom(fsr->capture_w, fsr->capture_h,
            format, fsr->capture.mapped, fsr->capture_w * 4);
        if (surface && SDL_SaveBMP(surface, fsr->capture_path)) {
            if (fsr->capture_path == fsr->combat_capture_path)
                port_log("fsr: saved generated combat frame at %.1f deg/s to %s\n",
                         fsr->turn_speed, fsr->capture_path);
            else
                port_log("fsr: saved generated FARM frame to %s\n", fsr->capture_path);
        }
        SDL_DestroySurface(surface);
    }
    port_vk_buffer_destroy(core, &fsr->capture);
    if (fsr->capture_path == fsr->combat_capture_path)
        fsr->capture_index = fsr->pending_capture_index;
    else
        fsr->farm_capture_path = NULL;
    fsr->capture_path = NULL;
#endif
}

uint64_t port_vk_fsr_present_count(const PortVkSwapchain *swap)
{
    return swap->fsr && swap->fsr->presents ? swap->fsr->presents(swap->handle) : 0;
}
#endif
