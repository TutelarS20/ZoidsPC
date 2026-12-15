/* Vulkan device bootstrap. The window must have SDL_WINDOW_VULKAN. */
#include "vk_internal.h"
#include "vk_upscale.h"
#include "vk_dlss.h"
#include <SDL3/SDL_vulkan.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../port.h"
#include "../port_menu_settings.h"

static PFN_vkGetInstanceProcAddr native_instance_proc_addr;
static PFN_vkGetDeviceProcAddr native_device_proc_addr;

PFN_vkGetDeviceProcAddr port_vk_native_device_proc_addr(void)
{
    return native_device_proc_addr;
}

int port_vk_check(VkResult result, const char *file, int line)
{
    if (result == VK_SUCCESS)
        return 1;
    const char *name;
    switch (result) {
    case VK_NOT_READY: name = "VK_NOT_READY"; break;
    case VK_TIMEOUT: name = "VK_TIMEOUT"; break;
    case VK_INCOMPLETE: name = "VK_INCOMPLETE"; break;
    case VK_ERROR_OUT_OF_HOST_MEMORY: name = "VK_ERROR_OUT_OF_HOST_MEMORY"; break;
    case VK_ERROR_OUT_OF_DEVICE_MEMORY: name = "VK_ERROR_OUT_OF_DEVICE_MEMORY"; break;
    case VK_ERROR_INITIALIZATION_FAILED: name = "VK_ERROR_INITIALIZATION_FAILED"; break;
    case VK_ERROR_DEVICE_LOST: name = "VK_ERROR_DEVICE_LOST"; break;
    case VK_ERROR_LAYER_NOT_PRESENT: name = "VK_ERROR_LAYER_NOT_PRESENT"; break;
    case VK_ERROR_EXTENSION_NOT_PRESENT: name = "VK_ERROR_EXTENSION_NOT_PRESENT"; break;
    case VK_ERROR_FEATURE_NOT_PRESENT: name = "VK_ERROR_FEATURE_NOT_PRESENT"; break;
    case VK_ERROR_INCOMPATIBLE_DRIVER: name = "VK_ERROR_INCOMPATIBLE_DRIVER"; break;
    case VK_ERROR_SURFACE_LOST_KHR: name = "VK_ERROR_SURFACE_LOST_KHR"; break;
    case VK_ERROR_OUT_OF_DATE_KHR: name = "VK_ERROR_OUT_OF_DATE_KHR"; break;
    case VK_SUBOPTIMAL_KHR: name = "VK_SUBOPTIMAL_KHR"; break;
    default: name = "unknown VkResult"; break;
    }
    port_log("vulkan: %s:%d: %s (%d)\n", file, line, name, (int)result);
    return 0;
}

static VKAPI_ATTR VkBool32 VKAPI_CALL debug_message(
    VkDebugUtilsMessageSeverityFlagBitsEXT severity, VkDebugUtilsMessageTypeFlagsEXT type,
    const VkDebugUtilsMessengerCallbackDataEXT *data, void *user)
{
    (void)severity; (void)type; (void)user;
    port_log("vulkan validation: %s\n", data->pMessage);
    return VK_FALSE;
}

static int layer_available(const char *name)
{
    uint32_t count = 0;
    if (!VK_CHECK(vkEnumerateInstanceLayerProperties(&count, NULL)))
        return 0;
    VkLayerProperties *layers = count ? malloc(count * sizeof *layers) : NULL;
    if (count && !layers)
        return 0;
    VkResult result = vkEnumerateInstanceLayerProperties(&count, layers);
    int found = 0;
    if (VK_CHECK(result))
        for (uint32_t i = 0; i < count; ++i)
            if (!strcmp(layers[i].layerName, name))
                found = 1;
    free(layers);
    return found;
}

static int has_swapchain(VkPhysicalDevice physical)
{
    uint32_t count = 0;
    if (!VK_CHECK(vkEnumerateDeviceExtensionProperties(physical, NULL, &count, NULL)))
        return 0;
    VkExtensionProperties *extensions = count ? malloc(count * sizeof *extensions) : NULL;
    if (count && !extensions)
        return 0;
    VkResult result = vkEnumerateDeviceExtensionProperties(physical, NULL, &count, extensions);
    int found = 0;
    if (VK_CHECK(result))
        for (uint32_t i = 0; i < count; ++i)
            if (!strcmp(extensions[i].extensionName, VK_KHR_SWAPCHAIN_EXTENSION_NAME))
                found = 1;
    free(extensions);
    return found;
}

static int has_push_descriptor(VkPhysicalDevice physical)
{
    uint32_t count = 0;
    if (!VK_CHECK(vkEnumerateDeviceExtensionProperties(physical, NULL, &count, NULL)))
        return 0;
    VkExtensionProperties *extensions = count ? malloc(count * sizeof *extensions) : NULL;
    if (count && !extensions)
        return 0;
    VkResult result = vkEnumerateDeviceExtensionProperties(physical, NULL, &count, extensions);
    int found = 0;
    if (VK_CHECK(result))
        for (uint32_t i = 0; i < count; ++i)
            if (!strcmp(extensions[i].extensionName, VK_KHR_PUSH_DESCRIPTOR_EXTENSION_NAME))
                found = 1;
    free(extensions);
    return found;
}

static int device_family(PortVkCore *core, VkPhysicalDevice physical, uint32_t *family)
{
    VkPhysicalDeviceProperties properties;
    vkGetPhysicalDeviceProperties(physical, &properties);
    if (properties.apiVersion < VK_API_VERSION_1_3 || !has_swapchain(physical) || !has_push_descriptor(physical))
        return 0;
    VkPhysicalDeviceVulkan13Features f13 = { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES };
    VkPhysicalDeviceVulkan12Features f12 = { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES, .pNext = &f13 };
    VkPhysicalDeviceFeatures2 features = { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, .pNext = &f12 };
    vkGetPhysicalDeviceFeatures2(physical, &features);
    if (!f13.dynamicRendering || !f13.synchronization2 || !f12.descriptorIndexing ||
        !f12.runtimeDescriptorArray || !f12.descriptorBindingPartiallyBound ||
        !f12.shaderSampledImageArrayNonUniformIndexing || !f12.bufferDeviceAddress)
        return 0;
    uint32_t count = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(physical, &count, NULL);
    VkQueueFamilyProperties *families = count ? malloc(count * sizeof *families) : NULL;
    if (count && !families)
        return 0;
    vkGetPhysicalDeviceQueueFamilyProperties(physical, &count, families);
    int found = 0;
    for (uint32_t i = 0; i < count; ++i) {
        VkBool32 present = VK_FALSE;
        if (!VK_CHECK(vkGetPhysicalDeviceSurfaceSupportKHR(physical, i, core->surface, &present)))
            continue;
        if (families[i].queueCount && (families[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) && present) {
            *family = i;
            found = 1;
            break;
        }
    }
    free(families);
    return found;
}

static void append_extensions(const char **out, uint32_t *count,
                              const char *const *names, uint32_t added)
{
    for (uint32_t i = 0; i < added; ++i) {
        uint32_t j = 0;
        while (j < *count && strcmp(out[j], names[i])) ++j;
        if (j == *count) out[(*count)++] = names[i];
    }
}

/* Load the native per-instance entry points and remember the native
   vkGetDeviceProcAddr for third-party SDKs (FidelityFX, XeSS). */
static void load_instance_functions(PortVkCore *core)
{
    /* native_instance_proc_addr is captured before Streamline may replace the
       global loader; third-party SDKs must never receive SL entry points. */
    native_device_proc_addr = native_instance_proc_addr
        ? (PFN_vkGetDeviceProcAddr)native_instance_proc_addr(core->instance, "vkGetDeviceProcAddr")
        : NULL;
    volkLoadInstance(core->instance);
}

/* Resolve the swapchain and present entry points from the native loader, not
   from whatever function table Streamline installed while creating device.
   These pointers are the only ones the renderer and FidelityFX may use. */
static void load_native_presentation(PortVkCore *core)
{
    PFN_vkGetDeviceProcAddr gdpa = native_device_proc_addr;
    if (!gdpa && native_instance_proc_addr)
        gdpa = (PFN_vkGetDeviceProcAddr)native_instance_proc_addr(core->instance, "vkGetDeviceProcAddr");
    if (!gdpa)
        return;
    core->native_create_swapchain = (PFN_vkCreateSwapchainKHR)gdpa(core->device, "vkCreateSwapchainKHR");
    core->native_destroy_swapchain = (PFN_vkDestroySwapchainKHR)gdpa(core->device, "vkDestroySwapchainKHR");
    core->native_get_swapchain_images = (PFN_vkGetSwapchainImagesKHR)gdpa(core->device, "vkGetSwapchainImagesKHR");
    core->native_acquire_next_image = (PFN_vkAcquireNextImageKHR)gdpa(core->device, "vkAcquireNextImageKHR");
    core->native_queue_present = (PFN_vkQueuePresentKHR)gdpa(core->device, "vkQueuePresentKHR");
    core->native_device_wait_idle = (PFN_vkDeviceWaitIdle)gdpa(core->device, "vkDeviceWaitIdle");
    if (!core->native_create_swapchain || !core->native_destroy_swapchain ||
        !core->native_get_swapchain_images || !core->native_acquire_next_image ||
        !core->native_queue_present || !core->native_device_wait_idle)
        port_log("vulkan: native presentation entry points incomplete; falling back to Volk table\n");
}

static int attach_instance_window(PortVkCore *core, SDL_Window *window,
                                  const VkDebugUtilsMessengerCreateInfoEXT *debug,
                                  int validation)
{
    load_instance_functions(core);
    if (validation) {
        if (!vkCreateDebugUtilsMessengerEXT) {
            port_log("vulkan: debug messenger entry point unavailable\n");
            return 0;
        }
        if (!VK_CHECK(vkCreateDebugUtilsMessengerEXT(core->instance, debug, NULL, &core->debug)))
            return 0;
    }
    if (!SDL_Vulkan_CreateSurface(window, core->instance, NULL, &core->surface)) {
        port_log("vulkan: SDL surface: %s\n", SDL_GetError());
        return 0;
    }
    return 1;
}

static int select_physical_device(PortVkCore *core)
{
    uint32_t count = 0;
    if (!VK_CHECK(vkEnumeratePhysicalDevices(core->instance, &count, NULL)) || !count)
        return 0;
    VkPhysicalDevice *devices = malloc(count * sizeof *devices);
    if (!devices)
        return 0;
    VkResult result = vkEnumeratePhysicalDevices(core->instance, &count, devices);
    if (!VK_CHECK(result)) {
        free(devices);
        return 0;
    }
    int best = -1;
    core->physical = VK_NULL_HANDLE;
    for (uint32_t i = 0; i < count; ++i) {
        uint32_t family;
        VkPhysicalDeviceProperties properties;
        if (!device_family(core, devices[i], &family))
            continue;
        vkGetPhysicalDeviceProperties(devices[i], &properties);
        int score = properties.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU ? 1 : 0;
        if (score > best) {
            best = score;
            core->physical = devices[i];
            core->queue_family = family;
        }
    }
    free(devices);
    return core->physical != VK_NULL_HANDLE;
}

int port_vk_core_init(PortVkCore *core, SDL_Window *window, int validation)
{
    memset(core, 0, sizeof *core);
    /* Streamline needs creation hooks even when SR is first selected in CONFIG. */
    int want_dlss = port_renderer_vulkan() && !port_config_vk_clear_only();
    if (!VK_CHECK(volkInitialize()))
        return 0;
    native_instance_proc_addr = vkGetInstanceProcAddr;
    native_device_proc_addr = NULL;
    if (want_dlss && port_vk_dlss_startup()) {
        /* Manual hooking: Streamline only participates in vkCreateInstance and
           vkCreateDevice so it can apply its own requirements and register the
           device. The proxies are dropped again right after device creation;
           swapchain, acquire and present stay native. Only kFeatureDLSS is
           loaded, so no DLSS-G/Reflex/PCL present hook is needed. */
        PFN_vkGetInstanceProcAddr sl_gipa = (PFN_vkGetInstanceProcAddr)port_vk_dlss_instance_proc_addr();
        if (!sl_gipa) {
            port_log("dlss: Streamline Vulkan loader proxy unavailable; using native Vulkan\n");
            port_vk_dlss_shutdown();
            want_dlss = 0;
        } else {
            volkInitializeCustom(sl_gipa);
        }
    } else {
        want_dlss = 0;
    }
    const char *layer = "VK_LAYER_KHRONOS_validation";
    if (validation && !layer_available(layer)) {
        port_log("vulkan: validation layer unavailable; continuing without it\n");
        validation = 0;
    }
    uint32_t sdl_count = 0;
    const char *const *sdl_extensions = SDL_Vulkan_GetInstanceExtensions(&sdl_count);
    if (!sdl_extensions) {
        port_log("vulkan: SDL instance extensions: %s\n", SDL_GetError());
        if (want_dlss) port_vk_dlss_shutdown();
        return 0;
    }
    const char *const *xess_instance_names = NULL;
    uint32_t xess_instance_count = 0;
    int xess_instance = port_vk_xess_instance_extensions(&xess_instance_count, &xess_instance_names);
    const char **dlss_instance_names = NULL;
    uint32_t dlss_instance_count = want_dlss ? port_vk_dlss_instance_extensions(&dlss_instance_names) : 0;
    const char **extensions = malloc((sdl_count + 1 + xess_instance_count + dlss_instance_count) * sizeof *extensions);
    if (!extensions) {
        if (want_dlss) port_vk_dlss_shutdown();
        return 0;
    }
    memcpy(extensions, sdl_extensions, sdl_count * sizeof *extensions);
    if (validation)
        extensions[sdl_count++] = VK_EXT_DEBUG_UTILS_EXTENSION_NAME;
    const uint32_t base_instance_count = sdl_count;
    if (xess_instance) append_extensions(extensions, &sdl_count, xess_instance_names, xess_instance_count);
    uint32_t native_instance_count = sdl_count;
    const char *debug_extension = VK_EXT_DEBUG_UTILS_EXTENSION_NAME;
    if (want_dlss) {
        append_extensions(extensions, &sdl_count, &debug_extension, 1);
        append_extensions(extensions, &sdl_count, dlss_instance_names, dlss_instance_count);
    }
    VkApplicationInfo app = { .sType = VK_STRUCTURE_TYPE_APPLICATION_INFO,
                              .pApplicationName = "Zoids", .apiVersion = VK_API_VERSION_1_3 };
    VkDebugUtilsMessengerCreateInfoEXT debug = {
        .sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT,
        .messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT |
                           VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT,
        .messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT |
                       VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT |
                       VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT,
        .pfnUserCallback = debug_message
    };
    if (validation == 2)
        debug.messageSeverity |= VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT |
                                 VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT;
    VkInstanceCreateInfo instance = {
        .sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO, .pNext = validation ? &debug : NULL,
        .pApplicationInfo = &app, .enabledExtensionCount = sdl_count, .ppEnabledExtensionNames = extensions,
        .enabledLayerCount = validation ? 1u : 0u, .ppEnabledLayerNames = validation ? &layer : NULL
    };
    VkResult result = vkCreateInstance(&instance, NULL, &core->instance);
    if (result != VK_SUCCESS && xess_instance) {
        port_log("upscale: retrying Vulkan instance creation without XeSS extensions\n");
        xess_instance = 0;
        native_instance_count = sdl_count = base_instance_count;
        if (want_dlss) {
            append_extensions(extensions, &sdl_count, &debug_extension, 1);
            append_extensions(extensions, &sdl_count, dlss_instance_names, dlss_instance_count);
        }
        instance.enabledExtensionCount = sdl_count;
        result = vkCreateInstance(&instance, NULL, &core->instance);
    }
    if (result != VK_SUCCESS && want_dlss) {
        port_log("dlss: Vulkan instance extensions/create failed; retrying without Streamline\n");
        port_vk_dlss_shutdown();
        want_dlss = 0;
        instance.enabledExtensionCount = native_instance_count;
        if (!VK_CHECK(volkInitialize())) { free(extensions); return 0; }
        result = vkCreateInstance(&instance, NULL, &core->instance);
    }
    if (!VK_CHECK(result)) {
        free(extensions);
        goto fail;
    }
    if (!attach_instance_window(core, window, &debug, validation)) {
        free(extensions);
        goto fail;
    }
    if (!select_physical_device(core)) {
        port_log("vulkan: no suitable Vulkan 1.3 graphics/present device\n");
        free(extensions);
        goto fail;
    }
    if (want_dlss && !port_vk_dlss_adapter_supported(core->physical)) {
        port_log("dlss: selected adapter is unsupported; rebuilding Vulkan without Streamline\n");
        vkDestroySurfaceKHR(core->instance, core->surface, NULL);
        core->surface = VK_NULL_HANDLE;
        if (core->debug) {
            vkDestroyDebugUtilsMessengerEXT(core->instance, core->debug, NULL);
            core->debug = VK_NULL_HANDLE;
        }
        vkDestroyInstance(core->instance, NULL);
        core->instance = VK_NULL_HANDLE;
        core->physical = VK_NULL_HANDLE;
        port_vk_dlss_shutdown();
        want_dlss = 0;
        if (!VK_CHECK(volkInitialize())) {
            free(extensions);
            goto fail;
        }
        instance.enabledExtensionCount = native_instance_count;
        result = vkCreateInstance(&instance, NULL, &core->instance);
        if (!VK_CHECK(result) || !attach_instance_window(core, window, &debug, validation) ||
            !select_physical_device(core)) {
            free(extensions);
            goto fail;
        }
        port_log("dlss: continuing with native Vulkan; standard presentation/upscaling selected\n");
    }
    free(extensions);
    VkPhysicalDeviceProperties properties;
    vkGetPhysicalDeviceProperties(core->physical, &properties);
    port_log("vulkan: %s, driver %u, API %u.%u.%u\n", properties.deviceName, properties.driverVersion,
             VK_API_VERSION_MAJOR(properties.apiVersion), VK_API_VERSION_MINOR(properties.apiVersion),
             VK_API_VERSION_PATCH(properties.apiVersion));
    const float priority[8] = {1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f};
    VkDeviceQueueCreateInfo queues[8] = {{ .sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
        .queueFamilyIndex = core->queue_family, .queueCount = 1, .pQueuePriorities = priority }};
    uint32_t queue_count = 1, present_index = UINT32_MAX, acquire_index = UINT32_MAX;
    VkPhysicalDeviceVulkan12Features support12 = {
        .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES
    };
    VkPhysicalDeviceFeatures2 support = {
        .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, .pNext = &support12
    };
    vkGetPhysicalDeviceFeatures2(core->physical, &support);
    /* FidelityFX 1.1.4 requires different graphics, present, and acquire
       queues even with async generation disabled. The last two can share a family. */
    if (!port_config_vk_clear_only() && support12.timelineSemaphore) {
        uint32_t families = 0;
        vkGetPhysicalDeviceQueueFamilyProperties(core->physical, &families, NULL);
        VkQueueFamilyProperties *props = calloc(families, sizeof *props);
        if (props) {
            vkGetPhysicalDeviceQueueFamilyProperties(core->physical, &families, props);
            if (props[core->queue_family].queueFlags & VK_QUEUE_COMPUTE_BIT) {
                for (uint32_t role = 0; role < 2; ++role) {
                    for (uint32_t n = 0; n < families; ++n) {
                        const uint32_t family = (n + core->queue_family) % families;
                        uint32_t j = 0;
                        while (j < queue_count && queues[j].queueFamilyIndex != family) ++j;
                        uint32_t index = j < queue_count ? queues[j].queueCount : 0;
                        if (index >= props[family].queueCount) continue;
                        if (role == 0) {
                            VkBool32 present = VK_FALSE;
                            VkQueueFlags required = VK_QUEUE_TRANSFER_BIT | VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT;
                            if (!(props[family].queueFlags & required) ||
                                vkGetPhysicalDeviceSurfaceSupportKHR(core->physical, family, core->surface, &present) != VK_SUCCESS ||
                                !present) continue;
                            core->fsr_present_family = family;
                            present_index = index;
                        } else {
                            core->fsr_acquire_family = family;
                            acquire_index = index;
                        }
                        if (j == queue_count) {
                            queues[j] = (VkDeviceQueueCreateInfo){ .sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
                                .queueFamilyIndex = family, .pQueuePriorities = priority };
                            ++queue_count;
                        }
                        ++queues[j].queueCount;
                        break;
                    }
                }
            }
            free(props);
        }
    }
    const int have_fsr_queues = present_index != UINT32_MAX && acquire_index != UINT32_MAX;
    VkDeviceQueueCreateInfo host_queues[8];
    const uint32_t host_queue_count = queue_count;
    memcpy(host_queues, queues, sizeof queues);
    uint32_t sl_graphics_index = UINT32_MAX, sl_compute_index = UINT32_MAX;
    uint32_t sl_graphics_family = core->queue_family, sl_compute_family = core->queue_family;
    VkPhysicalDeviceVulkan13Features f13 = { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES,
        .dynamicRendering = VK_TRUE, .synchronization2 = VK_TRUE };
    VkPhysicalDeviceVulkan12Features f12 = { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES,
        .pNext = &f13, .descriptorIndexing = VK_TRUE, .runtimeDescriptorArray = VK_TRUE,
        .descriptorBindingPartiallyBound = VK_TRUE, .shaderSampledImageArrayNonUniformIndexing = VK_TRUE,
        .bufferDeviceAddress = VK_TRUE, .timelineSemaphore = have_fsr_queues,
        .shaderFloat16 = support12.shaderFloat16 };
    VkPhysicalDeviceVulkan13Features host13 = f13;
    VkPhysicalDeviceVulkan12Features host12 = f12;
    const char *device_extensions[64] = { VK_KHR_SWAPCHAIN_EXTENSION_NAME, VK_KHR_PUSH_DESCRIPTOR_EXTENSION_NAME };
    VkPhysicalDeviceFeatures supported, enabled = {0};
    vkGetPhysicalDeviceFeatures(core->physical, &supported);
    core->fill_mode_non_solid = enabled.fillModeNonSolid = supported.fillModeNonSolid;
    core->depth_clamp = enabled.depthClamp = supported.depthClamp;
    const char *counter_env = SDL_getenv("ZOIDS_GPU_COUNTERS");
    core->profile_counters = counter_env && !strcmp(counter_env, "1");
    core->pipeline_statistics = enabled.pipelineStatisticsQuery =
        core->profile_counters && supported.pipelineStatisticsQuery;
    enabled.textureCompressionBC = supported.textureCompressionBC;
    enabled.samplerAnisotropy = supported.samplerAnisotropy;
    enabled.shaderInt16 = supported.shaderInt16;
    enabled.shaderStorageImageWriteWithoutFormat = supported.shaderStorageImageWriteWithoutFormat;
    enabled.shaderStorageImageReadWithoutFormat = supported.shaderStorageImageReadWithoutFormat;
    enabled.shaderStorageImageExtendedFormats = supported.shaderStorageImageExtendedFormats;
    {
        VkPhysicalDeviceProperties properties;
        vkGetPhysicalDeviceProperties(core->physical, &properties);
        core->max_sampler_lod_bias = properties.limits.maxSamplerLodBias;
        if (enabled.samplerAnisotropy)
            core->max_sampler_anisotropy = properties.limits.maxSamplerAnisotropy;
    }
    VkDeviceCreateInfo device = { .sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO, .pNext = &f12,
        .pEnabledFeatures = &enabled,
        .queueCreateInfoCount = queue_count, .pQueueCreateInfos = queues,
        .enabledExtensionCount = 2, .ppEnabledExtensionNames = device_extensions };
    const char *const *xess_device_names = NULL;
    uint32_t xess_device_count = 0;
    VkPhysicalDeviceVulkan13Features original13 = host13;
    VkPhysicalDeviceVulkan12Features original12 = host12;
    if (xess_instance && port_vk_xess_device_extensions(core, &xess_device_count, &xess_device_names) &&
        xess_device_count <= SDL_arraysize(device_extensions) - device.enabledExtensionCount) {
        VkPhysicalDeviceFeatures2 features = {
            .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, .pNext = &f12, .features = enabled
        };
        void *chain = &features;
        if (port_vk_xess_device_features(core, &chain)) {
            VkDeviceCreateInfo with_xess = device;
            with_xess.pEnabledFeatures = NULL;
            with_xess.pNext = chain;
            append_extensions(device_extensions, &with_xess.enabledExtensionCount,
                              xess_device_names, xess_device_count);
            result = vkCreateDevice(core->physical, &with_xess, NULL, &core->device);
            core->xess_available = result == VK_SUCCESS;
        }
    }
    if (!core->xess_available) {
        f12 = original12; f13 = original13;
        result = vkCreateDevice(core->physical, &device, NULL, &core->device);
        if (result != VK_SUCCESS && want_dlss) {
            port_log("dlss: Vulkan device creation failed with Streamline requirements; retrying without DLSS\n");
            port_vk_dlss_shutdown(); want_dlss = 0;
            device.enabledExtensionCount = 2;
            queue_count = host_queue_count;
            memcpy(queues, host_queues, sizeof queues);
            f12 = host12; f13 = host13;
            if (!VK_CHECK(volkInitialize()))
                goto fail;
            native_instance_proc_addr = vkGetInstanceProcAddr;
            load_instance_functions(core);
            if (!VK_CHECK(vkCreateDevice(core->physical, &device, NULL, &core->device)))
                goto fail;
        } else if (!VK_CHECK(result)) {
            goto fail;
        }
    }
    if (want_dlss) {
        /* Instance and device are registered with Streamline. Drop the proxy
           function table now: swapchain, acquire and present must be native so
           FidelityFX's replacement swapchain never crosses an SL hook. */
        if (!VK_CHECK(volkInitialize()))
            goto fail;
        native_instance_proc_addr = vkGetInstanceProcAddr;
        load_instance_functions(core);
        port_log("dlss: Streamline bootstrap proxies released; swapchain and present use native Vulkan entry points\n");
    }
    volkLoadDevice(core->device);
    load_native_presentation(core);
    if (want_dlss) {
        core->sl_graphics_family = sl_graphics_family; core->sl_graphics_index = sl_graphics_index;
        core->sl_compute_family = sl_compute_family; core->sl_compute_index = sl_compute_index;
        if (!port_vk_dlss_device_ready(core->instance, core->physical, core->device,
                sl_graphics_family, sl_graphics_index, sl_compute_family, sl_compute_index)) {
            port_log("dlss: adapter support/init failed; SR disabled for this run\n");
            (void)volkInitialize();
            volkLoadInstance(core->instance);
            volkLoadDevice(core->device);
            native_device_proc_addr = vkGetDeviceProcAddr;
            load_native_presentation(core);
            port_vk_dlss_shutdown();
        }
    }
    if (!(core->queue_mutex = SDL_CreateMutex()))
        goto fail;
    vkGetDeviceQueue(core->device, core->queue_family, 0, &core->queue);
    if (have_fsr_queues) {
        vkGetDeviceQueue(core->device, core->fsr_present_family, present_index, &core->fsr_present);
        vkGetDeviceQueue(core->device, core->fsr_acquire_family, acquire_index, &core->fsr_acquire);
        if (core->fsr_present == core->queue || core->fsr_acquire == core->queue ||
            core->fsr_present == core->fsr_acquire)
            core->fsr_present = core->fsr_acquire = VK_NULL_HANDLE;
    }
    VmaVulkanFunctions functions = { .vkGetInstanceProcAddr = vkGetInstanceProcAddr,
                                      .vkGetDeviceProcAddr = vkGetDeviceProcAddr };
    VmaAllocatorCreateInfo allocator = { .flags = VMA_ALLOCATOR_CREATE_BUFFER_DEVICE_ADDRESS_BIT,
        /* Limit unused space when a small target spills into a new VMA block.
           Larger resources can still request their own dedicated allocation. */
        .preferredLargeHeapBlockSize = 8ull * 1024 * 1024,
        .physicalDevice = core->physical, .device = core->device, .pVulkanFunctions = &functions,
        .instance = core->instance, .vulkanApiVersion = VK_API_VERSION_1_3 };
    if (!VK_CHECK(vmaCreateAllocator(&allocator, &core->allocator)))
        goto fail;
    port_config_set_upscaler_support(core->xess_available, port_vk_dlss_supported());
    return 1;
fail:
    port_vk_core_shutdown(core);
    return 0;
}

VkResult port_vk_wait_idle(PortVkCore *core)
{
    SDL_LockMutex(core->queue_mutex);
    VkResult result = core->native_device_wait_idle
        ? core->native_device_wait_idle(core->device)
        : vkDeviceWaitIdle(core->device);
    SDL_UnlockMutex(core->queue_mutex);
    return result;
}

void port_vk_core_shutdown(PortVkCore *core)
{
    if (core->device)
        VK_CHECK(port_vk_wait_idle(core));
    if (core->instance) {
        /* Drop Streamline's dispatch trampolines before unloading its DLL. */
        (void)volkInitialize();
        volkLoadInstance(core->instance);
        if (core->device) volkLoadDevice(core->device);
    }
    port_vk_dlss_shutdown();
    port_vk_upscale_destroy();
    SDL_DestroyMutex(core->queue_mutex);
    if (core->allocator)
        vmaDestroyAllocator(core->allocator);
    if (core->device)
        vkDestroyDevice(core->device, NULL);
    if (core->surface)
        vkDestroySurfaceKHR(core->instance, core->surface, NULL);
    if (core->debug)
        vkDestroyDebugUtilsMessengerEXT(core->instance, core->debug, NULL);
    if (core->instance)
        vkDestroyInstance(core->instance, NULL);
    memset(core, 0, sizeof *core);
}
