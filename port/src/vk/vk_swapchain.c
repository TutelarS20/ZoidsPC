/* Swapchain images are owned by Vulkan; only their views are ours. */
#include "vk_internal.h"
#include "vk_fsr.h"
#include "../port.h"
#include <stdlib.h>
#include <string.h>

static void release_images(PortVkCore *core, PortVkSwapchain *s)
{
    for (uint32_t i = 0; i < s->image_count; ++i)
        if (s->views && s->views[i])
            vkDestroyImageView(core->device, s->views[i], NULL);
    free(s->views);
    free(s->images);
    if (s->fsr)
        port_vk_fsr_destroy(core, s);
    if (s->handle) {
        PFN_vkDestroySwapchainKHR destroy = core->native_destroy_swapchain
            ? core->native_destroy_swapchain : vkDestroySwapchainKHR;
        destroy(core->device, s->handle, NULL);
    }
    s->handle = VK_NULL_HANDLE;
    s->images = NULL;
    s->views = NULL;
    s->image_count = 0;
}

void port_vk_swapchain_destroy(PortVkCore *core, PortVkSwapchain *s)
{
    if (core->device) {
        port_vk_fsr_wait(s);
        VK_CHECK(port_vk_wait_idle(core));
    }
    release_images(core, s);
    memset(s, 0, sizeof *s);
}

void port_vk_swapchain_resize(PortVkSwapchain *s)
{
    s->dirty = 1;
}

void port_vk_swapchain_set_vsync(PortVkSwapchain *s, int vsync)
{
    vsync = !!vsync;
    if (s->vsync != vsync) {
        s->vsync = vsync;
        s->dirty = 1;
    }
}

int port_vk_swapchain_recreate(PortVkCore *core, PortVkSwapchain *s,
                               SDL_Window *window, int vsync)
{
    int width, height;
    if (!SDL_GetWindowSizeInPixels(window, &width, &height)) {
        port_log("vulkan: window size: %s\n", SDL_GetError());
        return -1;
    }
    s->dirty = 1;
    s->vsync = !!vsync;
    if (width <= 0 || height <= 0 || (SDL_GetWindowFlags(window) & SDL_WINDOW_MINIMIZED))
        return 0;

    VkSurfaceCapabilitiesKHR caps;
    if (!VK_CHECK(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(core->physical, core->surface, &caps)))
        return -1;
    VkImageUsageFlags usage = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
    usage |= caps.supportedUsageFlags & VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
    if ((caps.supportedUsageFlags & usage) != usage) {
        port_log("vulkan: swapchain images lack transfer destination or color attachment support\n");
        return -1;
    }
    VkSurfaceTransformFlagBitsKHR transform = caps.currentTransform;
    VkExtent2D extent = caps.currentExtent;
#ifdef __ANDROID__
    /* Our projection and touch coordinates are already in SDL window space.
       Let Android rotate the buffer to the display's natural orientation. */
    if (caps.supportedTransforms & VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR) {
        transform = VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR;
        extent.width = UINT32_MAX; /* use the drawable size below */
    }
#endif
    if (extent.width == UINT32_MAX) {
        extent.width = (uint32_t)width;
        extent.height = (uint32_t)height;
        if (extent.width < caps.minImageExtent.width) extent.width = caps.minImageExtent.width;
        if (extent.width > caps.maxImageExtent.width) extent.width = caps.maxImageExtent.width;
        if (extent.height < caps.minImageExtent.height) extent.height = caps.minImageExtent.height;
        if (extent.height > caps.maxImageExtent.height) extent.height = caps.maxImageExtent.height;
    }
    if (!extent.width || !extent.height)
        return 0;

    uint32_t count = 0;
    if (!VK_CHECK(vkGetPhysicalDeviceSurfaceFormatsKHR(core->physical, core->surface, &count, NULL)) || !count)
        return -1;
    VkSurfaceFormatKHR *formats = malloc(count * sizeof *formats);
    if (!formats)
        return -1;
    VkResult result = vkGetPhysicalDeviceSurfaceFormatsKHR(core->physical, core->surface, &count, formats);
    if (!VK_CHECK(result)) {
        free(formats);
        return -1;
    }
    VkSurfaceFormatKHR format = { VK_FORMAT_UNDEFINED, VK_COLOR_SPACE_SRGB_NONLINEAR_KHR };
    for (uint32_t i = 0; i < count; ++i) {
        VkFormat candidate = formats[i].format == VK_FORMAT_UNDEFINED ? VK_FORMAT_B8G8R8A8_UNORM : formats[i].format;
        if (candidate != VK_FORMAT_B8G8R8A8_UNORM && candidate != VK_FORMAT_R8G8B8A8_UNORM)
            continue;
        VkFormatProperties props;
        vkGetPhysicalDeviceFormatProperties(core->physical, candidate, &props);
        if (!(props.optimalTilingFeatures & VK_FORMAT_FEATURE_BLIT_DST_BIT))
            continue;
        format = formats[i];
        format.format = candidate;
        if (candidate == VK_FORMAT_B8G8R8A8_UNORM && format.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR)
            break;
    }
    free(formats);
    if (format.format == VK_FORMAT_UNDEFINED) {
        port_log("vulkan: no supported UNORM swapchain blit format\n");
        return -1;
    }
    count = 0;
    if (!VK_CHECK(vkGetPhysicalDeviceSurfacePresentModesKHR(core->physical, core->surface, &count, NULL)) || !count)
        return -1;
    VkPresentModeKHR *modes = malloc(count * sizeof *modes);
    if (!modes)
        return -1;
    result = vkGetPhysicalDeviceSurfacePresentModesKHR(core->physical, core->surface, &count, modes);
    if (!VK_CHECK(result)) {
        free(modes);
        return -1;
    }
    VkPresentModeKHR mode = VK_PRESENT_MODE_FIFO_KHR;
    if (!vsync) {
        for (uint32_t i = 0; i < count; ++i)
            if (modes[i] == VK_PRESENT_MODE_MAILBOX_KHR)
                mode = VK_PRESENT_MODE_MAILBOX_KHR;
            else if (modes[i] == VK_PRESENT_MODE_IMMEDIATE_KHR && mode == VK_PRESENT_MODE_FIFO_KHR)
                mode = VK_PRESENT_MODE_IMMEDIATE_KHR;
    }
    free(modes);
    uint32_t image_count = caps.minImageCount + 1;
    if (caps.maxImageCount && image_count > caps.maxImageCount)
        image_count = caps.maxImageCount;
    VkCompositeAlphaFlagBitsKHR alpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    if (!(caps.supportedCompositeAlpha & alpha)) {
        const VkCompositeAlphaFlagBitsKHR choices[] = { VK_COMPOSITE_ALPHA_PRE_MULTIPLIED_BIT_KHR,
            VK_COMPOSITE_ALPHA_POST_MULTIPLIED_BIT_KHR, VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR };
        for (unsigned i = 0; i < sizeof choices / sizeof choices[0]; ++i)
            if (caps.supportedCompositeAlpha & choices[i]) { alpha = choices[i]; break; }
    }
    port_vk_fsr_wait(s);
    if (!VK_CHECK(port_vk_wait_idle(core)))
        return -1;
    VkSwapchainCreateInfoKHR info = { .sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR,
        .surface = core->surface, .minImageCount = image_count, .imageFormat = format.format,
        .imageColorSpace = format.colorSpace, .imageExtent = extent, .imageArrayLayers = 1,
        .imageUsage = usage, .imageSharingMode = VK_SHARING_MODE_EXCLUSIVE,
        .preTransform = transform, .compositeAlpha = alpha, .presentMode = mode,
        .clipped = VK_TRUE, .oldSwapchain = s->handle };
    /* Presentation stays on loader-native entry points: kFeatureDLSS does not
       install a present hook, and FidelityFX's replacement swapchain must never
       cross Streamline's device table. */
    PortVkSwapchain next = { .format = format.format, .extent = extent, .vsync = !!vsync,
        .generation = s->generation + 1, .dirty = 1,
        .readback = (usage & VK_IMAGE_USAGE_TRANSFER_SRC_BIT) != 0,
        .get_images = core->native_get_swapchain_images ? core->native_get_swapchain_images
                                                        : vkGetSwapchainImagesKHR,
        .acquire_image = core->native_acquire_next_image ? core->native_acquire_next_image
                                                        : vkAcquireNextImageKHR,
        .present_image = core->native_queue_present ? core->native_queue_present
                                                    : vkQueuePresentKHR };
    const int want_fsr = port_config_vk_fsr() && !port_config_vk_clear_only();
    if (s->fsr || want_fsr) {
        release_images(core, s);
        info.oldSwapchain = VK_NULL_HANDLE;
    }
    int fsr_started = 0;
    if (want_fsr) {
        SDL_DisplayID display_id = port_config_vk_hidden() ? SDL_GetPrimaryDisplay() : SDL_GetDisplayForWindow(window);
        const SDL_DisplayMode *display = SDL_GetCurrentDisplayMode(display_id);
        fsr_started = port_vk_fsr_create(core, &info, &next, display ? display->refresh_rate : 0.0f);
    }
    if (!fsr_started) {
        PFN_vkCreateSwapchainKHR create = core->native_create_swapchain
            ? core->native_create_swapchain : vkCreateSwapchainKHR;
        result = create(core->device, &info, NULL, &next.handle);
        release_images(core, s);
        if (!VK_CHECK(result))
            return -1;
    }
    if (!VK_CHECK(next.get_images(core->device, next.handle, &next.image_count, NULL)) || !next.image_count)
        goto fail;
    next.images = calloc(next.image_count, sizeof *next.images);
    next.views = calloc(next.image_count, sizeof *next.views);
    if (!next.images || !next.views)
        goto fail;
    if (!VK_CHECK(next.get_images(core->device, next.handle, &next.image_count, next.images)))
        goto fail;
    for (uint32_t i = 0; i < next.image_count; ++i) {
        VkImageViewCreateInfo view = { .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
            .image = next.images[i], .viewType = VK_IMAGE_VIEW_TYPE_2D, .format = next.format,
            .subresourceRange = { .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT, .levelCount = 1, .layerCount = 1 } };
        if (!VK_CHECK(vkCreateImageView(core->device, &view, NULL, &next.views[i])))
            goto fail;
    }
#ifdef __ANDROID__
    next.compositor_rotation = transform != caps.currentTransform;
    port_log("vulkan: swapchain %llu %ux%u, surface transform=%u, preTransform=%u\n",
             (unsigned long long)next.generation, extent.width, extent.height,
             caps.currentTransform, transform);
#endif
    next.dirty = 0;
    *s = next;
    return 1;
fail:
    release_images(core, &next);
    return -1;
}
