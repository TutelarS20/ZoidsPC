#include "vk_upscale.h"

#ifdef __ANDROID__
/* No desktop SDK or runtime DLL on Android. */
int port_vk_xess_instance_extensions(uint32_t *count, const char *const **names) { *count = 0; *names = NULL; return 0; }
int port_vk_xess_device_extensions(PortVkCore *core, uint32_t *count, const char *const **names) { *count = 0; *names = NULL; return 0; }
int port_vk_xess_device_features(PortVkCore *core, void **features) { *features = NULL; return 0; }
int port_vk_xess_optimal_size(PortVkCore *core, int preset, unsigned w, unsigned h,
                              unsigned *input_w, unsigned *input_h) { return 0; }
int port_vk_upscale_ready(PortVkCore *core, unsigned w, unsigned h, unsigned out_w, unsigned out_h) { return 0; }
int port_vk_upscale_jitter_phase_count(unsigned render_w, unsigned display_w) { return 1; }
int port_vk_upscale_cached(uint64_t serial) { return 0; }
int port_vk_upscale_dispatch(VkCommandBuffer cmd, const PortFsrFrame *frame,
    const PortVkImage *color, const PortVkImage *depth, const PortVkImage *velocity,
    const PortVkImage *reactive, const PortVkImage *output, float jitter_x, float jitter_y) { return 0; }
void port_vk_upscale_destroy(void) {}
void port_vk_upscale_reset(void) {}
#else
#include "vk_dlss.h"
#include "../port.h"
#include "../../third_party/xess/xess_vk.h"
typedef struct FfxApiResource FfxApiResource;
typedef struct FfxApiResourceDescription FfxApiResourceDescription;
typedef struct VkQueueInfoFFXAPI VkQueueInfoFFXAPI;
#include "../../third_party/fidelityfx/ffx_upscale.h"
#include "../../third_party/fidelityfx/vk/ffx_api_vk.h"
#include <string.h>

static SDL_SharedObject *xess_dll, *fsr_dll;
static xess_context_handle_t xess;
static ffxContext fsr;
static PfnFfxCreateContext fsr_create;
static PfnFfxDestroyContext fsr_destroy;
static PfnFfxDispatch fsr_dispatch;
static unsigned width, height, output_width, output_height;
static int unavailable, context_preset, context_model;
static int dlss_active;
static uint64_t last_serial;
static int jitter_phases;
static unsigned jitter_phases_render_w, jitter_phases_display_w;

static SDL_SharedObject *load_runtime(const char *name)
{
    char *path = NULL;
    const char *base = SDL_GetBasePath();
    if (!base || SDL_asprintf(&path, "%s%s", base, name) < 0)
        return NULL;
    SDL_SharedObject *dll = SDL_LoadObject(path);
    SDL_free(path);
    if (!dll)
        port_log("upscale: %s unavailable: %s\n", name, SDL_GetError());
    return dll;
}

#define XESS_PROC(fn) ((__typeof__(&fn))SDL_LoadFunction(xess_dll, #fn))

/* FSR recommends a jitter phase count of 8*(display/render)^2, obtained with
   ffxQuery (32 for Performance 2x, 18 for Quality 1.5x). The query does not
   need an upscale context, so DLSS/XeSS use the same sequence. */
int port_vk_upscale_jitter_phase_count(unsigned render_w, unsigned display_w)
{
    if (!render_w || !display_w)
        return 18;
    if (jitter_phases > 0 && jitter_phases_render_w == render_w &&
        jitter_phases_display_w == display_w)
        return jitter_phases;
    int32_t count = 0;
    const char *source = "formula";
    if (!fsr_dll)
        fsr_dll = load_runtime("amd_fidelityfx_vk.dll");
    PfnFfxQuery query = fsr_dll ? (PfnFfxQuery)SDL_LoadFunction(fsr_dll, "ffxQuery") : NULL;
    if (query) {
        struct ffxQueryDescUpscaleGetJitterPhaseCount desc = {
            .header.type = FFX_API_QUERY_DESC_TYPE_UPSCALE_GETJITTERPHASECOUNT,
            .renderWidth = render_w, .displayWidth = display_w, .pOutPhaseCount = &count
        };
        if (query(NULL, &desc.header) == FFX_API_RETURN_OK && count > 0)
            source = "ffxQuery";
    }
    if (count <= 0) {
        float ratio = (float)display_w / (float)render_w;
        count = (int)(8.0f * ratio * ratio + 0.5f);
        if (count < 1) count = 1;
    }
    jitter_phases = count;
    jitter_phases_render_w = render_w;
    jitter_phases_display_w = display_w;
    port_log("upscale: jitter phases %d for render width %u -> display width %u (%s)\n",
             count, render_w, display_w, source);
    return count;
}

int port_vk_xess_instance_extensions(uint32_t *count, const char *const **names)
{
    xess_dll = load_runtime("libxess.dll");
    if (!xess_dll)
        return 0;
    __typeof__(&xessVKGetRequiredInstanceExtensions) query = XESS_PROC(xessVKGetRequiredInstanceExtensions);
    uint32_t api = 0;
    return query && query(count, names, &api) == XESS_RESULT_SUCCESS && api <= VK_API_VERSION_1_3;
}

int port_vk_xess_device_extensions(PortVkCore *core, uint32_t *count, const char *const **names)
{
    if (!xess_dll)
        return 0;
    __typeof__(&xessVKGetRequiredDeviceExtensions) query = XESS_PROC(xessVKGetRequiredDeviceExtensions);
    return query && query(core->instance, core->physical, count, names) == XESS_RESULT_SUCCESS;
}

int port_vk_xess_device_features(PortVkCore *core, void **features)
{
    __typeof__(&xessVKGetRequiredDeviceFeatures) query = XESS_PROC(xessVKGetRequiredDeviceFeatures);
    return query && query(core->instance, core->physical, features) == XESS_RESULT_SUCCESS;
}

static void destroy_context(void)
{
    if (xess) {
        __typeof__(&xessDestroyContext) destroy = XESS_PROC(xessDestroyContext);
        if (destroy) destroy(xess);
        xess = NULL;
    }
    if (fsr) {
        fsr_destroy(&fsr, NULL);
        fsr = NULL;
    }
    if (dlss_active) port_vk_dlss_free_resources();
    dlss_active = 0;
    last_serial = 0;
}

void port_vk_upscale_destroy(void)
{
    destroy_context();
    if (xess_dll) SDL_UnloadObject(xess_dll);
    if (fsr_dll) SDL_UnloadObject(fsr_dll);
    xess_dll = fsr_dll = NULL;
    unavailable = 0;
}

void port_vk_upscale_reset(void)
{
    destroy_context();
    unavailable = 0;
}

static VKAPI_ATTR PFN_vkVoidFunction VKAPI_CALL sdk_device_proc(VkDevice device, const char *name)
{
    if (!strcmp(name, "vkGetBufferMemoryRequirements2KHR"))
        name = "vkGetBufferMemoryRequirements2";
    return vkGetDeviceProcAddr(device, name);
}

static int create_fsr(PortVkCore *core, unsigned w, unsigned h, unsigned out_w, unsigned out_h)
{
    if (!fsr_dll)
        fsr_dll = load_runtime("amd_fidelityfx_vk.dll");
    if (!fsr_dll) return 0;
    fsr_create = (PfnFfxCreateContext)SDL_LoadFunction(fsr_dll, "ffxCreateContext");
    fsr_destroy = (PfnFfxDestroyContext)SDL_LoadFunction(fsr_dll, "ffxDestroyContext");
    fsr_dispatch = (PfnFfxDispatch)SDL_LoadFunction(fsr_dll, "ffxDispatch");
    if (!fsr_create || !fsr_destroy || !fsr_dispatch) return 0;
    struct ffxCreateBackendVKDesc backend = {
        .header.type = FFX_API_CREATE_CONTEXT_DESC_TYPE_BACKEND_VK,
        .vkDevice = core->device, .vkPhysicalDevice = core->physical, .vkDeviceProcAddr = sdk_device_proc
    };
    struct ffxCreateContextDescUpscale config = {
        .header = {FFX_API_CREATE_CONTEXT_DESC_TYPE_UPSCALE, &backend.header},
        .flags = FFX_UPSCALE_ENABLE_AUTO_EXPOSURE | FFX_UPSCALE_ENABLE_NON_LINEAR_COLORSPACE,
        .maxRenderSize = {w, h}, .maxUpscaleSize = {out_w, out_h}
    };
    ffxReturnCode_t result = fsr_create(&fsr, &config.header, NULL);
    if (result)
        port_log("upscale: FSR context returned %u\n", result);
    return result == FFX_API_RETURN_OK;
}

static xess_quality_settings_t xess_quality(int preset, unsigned h, unsigned out_h)
{
    switch (preset) {
    case PORT_UPSCALE_PRESET_NATIVE: return XESS_QUALITY_SETTING_AA;
    case PORT_UPSCALE_PRESET_QUALITY: return XESS_QUALITY_SETTING_QUALITY;
    case PORT_UPSCALE_PRESET_BALANCED: return XESS_QUALITY_SETTING_BALANCED;
    case PORT_UPSCALE_PRESET_PERFORMANCE: return XESS_QUALITY_SETTING_PERFORMANCE;
    case PORT_UPSCALE_PRESET_ULTRA: return XESS_QUALITY_SETTING_ULTRA_PERFORMANCE;
    }
    /* Custom uses the requested render scale. */
    if (h == out_h) return XESS_QUALITY_SETTING_AA;
    const float ratio = (float)out_h / h;
    if (ratio > 2.3f) return XESS_QUALITY_SETTING_ULTRA_PERFORMANCE;
    if (ratio >= 1.99f) return XESS_QUALITY_SETTING_PERFORMANCE;
    if (ratio >= 1.69f) return XESS_QUALITY_SETTING_BALANCED;
    return XESS_QUALITY_SETTING_QUALITY;
}

/* Query the installed SDK before allocating world targets. A context can
   answer sizing questions before initialization, without building pipelines. */
int port_vk_xess_optimal_size(PortVkCore *core, int preset, unsigned w, unsigned h,
                              unsigned *input_w, unsigned *input_h)
{
    if (!core->xess_available) return 0;
    __typeof__(&xessGetInputResolution) query = XESS_PROC(xessGetInputResolution);
    __typeof__(&xessVKCreateContext) create = XESS_PROC(xessVKCreateContext);
    __typeof__(&xessDestroyContext) destroy = XESS_PROC(xessDestroyContext);
    if (!query || !create || !destroy) return 0;
    xess_context_handle_t context = xess;
    if (!context && create(core->instance, core->physical, core->device, &context) != XESS_RESULT_SUCCESS)
        return 0;
    const xess_2d_t output = {w, h};
    xess_2d_t input;
    xess_result_t result = query(context, &output, xess_quality(preset, *input_h, h), &input);
    if (!xess) destroy(context);
    if (result != XESS_RESULT_SUCCESS || !input.x || !input.y || input.x > w || input.y > h) return 0;
    *input_w = input.x;
    *input_h = input.y;
    return 1;
}

static int create_xess(PortVkCore *core, unsigned w, unsigned h, unsigned out_w, unsigned out_h)
{
    if (!core->xess_available) return 0;
    __typeof__(&xessVKCreateContext) create = XESS_PROC(xessVKCreateContext);
    __typeof__(&xessVKInit) init = XESS_PROC(xessVKInit);
    __typeof__(&xessSetVelocityScale) velocity_scale = XESS_PROC(xessSetVelocityScale);
    if (!create || !init || !velocity_scale || !XESS_PROC(xessVKExecute) ||
        !XESS_PROC(xessDestroyContext))
        return 0;
    xess_result_t result = create(core->instance, core->physical, core->device, &xess);
    if (result == XESS_RESULT_SUCCESS) {
        xess_vk_init_params_t params = {
            .outputResolution = {out_w, out_h},
            .qualitySetting = xess_quality(context_preset, h, out_h),
            .initFlags = XESS_INIT_FLAG_LDR_INPUT_COLOR
        };
        __typeof__(&xessGetOptimalInputResolution) query = XESS_PROC(xessGetOptimalInputResolution);
        xess_2d_t optimal, min_size, max_size;
        if (query && query(xess, &params.outputResolution, params.qualitySetting,
                           &optimal, &min_size, &max_size) == XESS_RESULT_SUCCESS)
            port_log("upscale: XeSS input %ux%u optimal %ux%u range %ux%u..%ux%u\n",
                     w, h, optimal.x, optimal.y, min_size.x, min_size.y, max_size.x, max_size.y);
        result = init(xess, &params);
        if (result == XESS_RESULT_SUCCESS)
            result = velocity_scale(xess, -(float)w, -(float)h);
    }
    if (result != XESS_RESULT_SUCCESS)
        port_log("upscale: XeSS context returned %d\n", result);
    return result == XESS_RESULT_SUCCESS;
}

int port_vk_upscale_ready(PortVkCore *core, unsigned w, unsigned h, unsigned out_w, unsigned out_h)
{
    const int mode = port_config_upscaler();
    const int preset = port_config_upscale_preset();
    const int model = mode == PORT_UPSCALE_DLSS ? port_config_dlss_model() : PORT_DLSS_AUTO;
    if (!w || !h || w > out_w || h > out_h)
        return 0;

    /* A failed request is cached only for its own input, output and preset.
       Backend changes already call port_vk_upscale_reset(). */
    const int same = width == w && height == h && output_width == out_w &&
                     output_height == out_h && context_preset == preset && context_model == model;
    if (same && unavailable) return 0;
    if (fsr || xess || dlss_active) {
        if (same) return 1;
        if (port_vk_wait_idle(core) != VK_SUCCESS) return 0;
        destroy_context();
    }
    unavailable = 0;
    context_preset = preset;
    context_model = model;
    width = w; height = h; output_width = out_w; output_height = out_h;
    if (!mode) return 0;
    int ready;
    if (mode == PORT_UPSCALE_FSR) ready = create_fsr(core, w, h, out_w, out_h);
    else if (mode == PORT_UPSCALE_XESS) ready = create_xess(core, w, h, out_w, out_h);
    else if (mode == PORT_UPSCALE_DLSS) {
        ready = port_vk_dlss_supported();
        if (ready) {
            port_vk_dlss_set_preset(preset, model);
            dlss_active = 1;
        }
    } else ready = 0;
    if (!ready) {
        unavailable = 1;
        destroy_context();
        port_log("upscale: using the standard presentation path\n");
        return 0;
    }
    port_log("upscale: %s ready (%ux%u to %ux%u)\n",
             fsr ? "FSR 3.1" : xess ? "XeSS" : "DLSS SR", w, h, out_w, out_h);
    return 1;
}

static FfxApiResource fsr_resource(const PortVkImage *image, VkImageUsageFlags usage,
                                  uint32_t state)
{
    VkImageCreateInfo desc = {
        .imageType = VK_IMAGE_TYPE_2D, .format = image->format,
        .extent = {image->extent.width, image->extent.height, 1},
        .mipLevels = 1, .arrayLayers = 1, .usage = usage
    };
    return ffxApiGetResourceVK((void *)image->handle,
        ffxApiGetImageResourceDescriptionVK(image->handle, desc, 0), state);
}

static xess_vk_image_view_info xess_resource(const PortVkImage *image, VkImageAspectFlags aspect)
{
    return (xess_vk_image_view_info){
        .image = image->handle, .imageView = image->view,
        .format = image->format, .width = image->extent.width, .height = image->extent.height,
        .subresourceRange = {aspect, 0, 1, 0, 1}
    };
}

int port_vk_upscale_cached(uint64_t serial)
{
    return last_serial && last_serial == serial;
}

int port_vk_upscale_dispatch(VkCommandBuffer cmd, const PortFsrFrame *frame,
    const PortVkImage *color, const PortVkImage *depth, const PortVkImage *velocity,
    const PortVkImage *reactive, const PortVkImage *output, float jitter_x, float jitter_y)
{
    if (unavailable || (!fsr && !xess && !dlss_active))
        return 0;
    int reset = frame->reset || !last_serial || last_serial + 1 != frame->serial;
    int result;
    if (fsr) {
        const uint32_t read = FFX_API_RESOURCE_STATE_COMPUTE_READ;
        const float sharpness = SDL_clamp(port_config_fsr_sharpness(), 0.0f, 1.0f);
        struct ffxDispatchDescUpscale params = {
            .header.type = FFX_API_DISPATCH_DESC_TYPE_UPSCALE, .commandList = cmd,
            .color = fsr_resource(color, VK_IMAGE_USAGE_SAMPLED_BIT, read),
            .depth = fsr_resource(depth, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT, read),
            .motionVectors = fsr_resource(velocity, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT, read),
            .reactive = reactive ? fsr_resource(reactive, VK_IMAGE_USAGE_SAMPLED_BIT, read)
                                 : (FfxApiResource){0},
            .output = fsr_resource(output, VK_IMAGE_USAGE_STORAGE_BIT, FFX_API_RESOURCE_STATE_UNORDERED_ACCESS),
            .jitterOffset = {jitter_x, jitter_y},
            .motionVectorScale = {-(float)width, -(float)height},
            .renderSize = {width, height}, .upscaleSize = {output_width, output_height},
            .enableSharpening = sharpness > 0.0f, .sharpness = sharpness,
            .frameTimeDelta = frame->frame_ms, .preExposure = 1.0f, .reset = reset,
            .cameraNear = frame->camera_near, .cameraFar = frame->camera_far,
            .cameraFovAngleVertical = frame->camera_fov, .viewSpaceToMetersFactor = 1.0f,
            .flags = FFX_UPSCALE_FLAG_NON_LINEAR_COLOR_SRGB
        };
        result = (int)fsr_dispatch(&fsr, &params.header);
    } else if (xess) {
        __typeof__(&xessVKExecute) execute = XESS_PROC(xessVKExecute);
        xess_vk_execute_params_t params = {
            .colorTexture = xess_resource(color, VK_IMAGE_ASPECT_COLOR_BIT),
            .depthTexture = xess_resource(depth, VK_IMAGE_ASPECT_DEPTH_BIT),
            .velocityTexture = xess_resource(velocity, VK_IMAGE_ASPECT_COLOR_BIT),
            .outputTexture = xess_resource(output, VK_IMAGE_ASPECT_COLOR_BIT),
            .exposureScale = 1.0f, .resetHistory = reset,
            .inputWidth = width, .inputHeight = height,
            .jitterOffsetX = jitter_x, .jitterOffsetY = jitter_y
        };
        result = (int)execute(xess, cmd, &params);
    } else {
        PortFsrFrame dlss_frame = *frame;
        dlss_frame.reset = reset;
        result = port_vk_dlss_dispatch(cmd, &dlss_frame, color, depth, velocity, output, jitter_x, jitter_y) ? 0 : -1;
    }
    if (result) {
        unavailable = 1;
        if (!dlss_active)
            port_log("upscale: dispatch returned %d; using standard presentation\n", result);
        return 0;
    }
    if (!last_serial)
        port_log("upscale: first reconstructed 3D frame\n");
    last_serial = frame->serial;
    return 1;
}
#endif
