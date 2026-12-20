/* This software contains source code provided by NVIDIA Corporation.
   NVIDIA Streamline 2.14.16 DLSS Super Resolution integration.
   Keep NVIDIA headers and ABI details out of the C renderer. */
#include "vk_dlss.h"

#ifdef __ANDROID__
/* No desktop SDK or runtime DLL on Android. */
int port_vk_dlss_startup(void) { return 0; }
void port_vk_dlss_shutdown(void) {}
void *port_vk_dlss_instance_proc_addr(void) { return 0; }
int port_vk_dlss_active(void) { return 0; }
int port_vk_dlss_supported(void) { return 0; }
uint32_t port_vk_dlss_instance_extensions(const char ***names) { *names = NULL; return 0; }
uint32_t port_vk_dlss_device_extensions(const char ***names) { *names = NULL; return 0; }
uint32_t port_vk_dlss_compute_queues(void) { return 0; }
uint32_t port_vk_dlss_graphics_queues(void) { return 0; }
int port_vk_dlss_merge_features(VkPhysicalDeviceVulkan12Features *features12,
                                VkPhysicalDeviceVulkan13Features *features13) { return 0; }
int port_vk_dlss_adapter_supported(VkPhysicalDevice physical) { return 0; }
int port_vk_dlss_device_ready(VkInstance instance, VkPhysicalDevice physical,
                              VkDevice device, uint32_t graphics_family,
                              uint32_t graphics_index, uint32_t compute_family,
                              uint32_t compute_index) { return 0; }
void port_vk_dlss_set_preset(int preset, int model) {}
int port_vk_dlss_optimal_size(int preset, unsigned w, unsigned h, unsigned *input_w, unsigned *input_h) { return 0; }
int port_vk_dlss_dispatch(VkCommandBuffer cmd, const PortFsrFrame *frame,
                          const PortVkImage *color, const PortVkImage *depth,
                          const PortVkImage *velocity, const PortVkImage *output,
                          float jitter_x, float jitter_y) { return 0; }
void port_vk_dlss_free_resources(void) {}
#else
#include "../port.h"

#include <sl.h>
#include <sl_dlss.h>
#include <sl_helpers_vk.h>
#if !defined(__MINGW32__)
#include <sl_security.h>
#else
#include <softpub.h>
#include <wintrust.h>
#endif

#include <SDL3/SDL.h>
#include <windows.h>
#include <cmath>
#include <cstring>
#include <utility>

namespace {
using InitFn = PFun_slInit *;
using ShutdownFn = PFun_slShutdown *;
using SupportedFn = PFun_slIsFeatureSupported *;
using RequirementsFn = PFun_slGetFeatureRequirements *;
using SetVulkanFn = PFun_slSetVulkanInfo *;
using TokenFn = PFun_slGetNewFrameToken *;
using ConstantsFn = PFun_slSetConstants *;
using TagFn = PFun_slSetTagForFrame *;
using EvaluateFn = PFun_slEvaluateFeature *;
using FreeFn = PFun_slFreeResources *;
using FeatureFn = PFun_slGetFeatureFunction *;
using SetOptionsFn = PFun_slDLSSSetOptions *;
using OptimalFn = PFun_slDLSSGetOptimalSettings *;

SDL_SharedObject *module;
InitFn sl_init;
ShutdownFn sl_shutdown;
SupportedFn sl_supported;
RequirementsFn sl_requirements;
SetVulkanFn sl_set_vulkan;
TokenFn sl_get_token;
ConstantsFn sl_set_constants;
TagFn sl_set_tag;
EvaluateFn sl_evaluate;
FreeFn sl_free;
FeatureFn sl_get_function;
SetOptionsFn dlss_options;
OptimalFn dlss_optimal;
PFN_vkGetInstanceProcAddr sl_gipa;
sl::FeatureRequirements reqs{};
bool initialized, available, logged_failure, logged_success;
sl::ViewportHandle viewport{1};
int selected_preset = PORT_UPSCALE_PRESET_QUALITY;
int selected_model = PORT_DLSS_AUTO;
int options_set;
unsigned option_w, option_h;
sl::DLSSMode option_mode = sl::DLSSMode::eOff;

void fail(const char *where, sl::Result result)
{
    if (!logged_failure) {
        port_log("dlss: %s failed (Streamline result %u); disabling DLSS SR for this session\n",
                 where, (unsigned)result);
        logged_failure = true;
    }
    available = false;
}

void *load_symbol(const char *name)
{
    return module ? reinterpret_cast<void *>(SDL_LoadFunction(module, name)) : nullptr;
}

bool verify_streamline_signature(const wchar_t *path)
{
#if !defined(__MINGW32__)
    return sl::security::verifyEmbeddedSignature(path);
#else
    /* MinGW's bundled WinTrust headers predate the secondary-signature fields
       required by sl_security.h. Verify the embedded Authenticode signature
       with the same Windows trust service, failing closed on any error. */
    WINTRUST_FILE_INFO file{};
    file.cbStruct = sizeof(file);
    file.pcwszFilePath = path;
    WINTRUST_DATA data{};
    data.cbStruct = sizeof(data);
    data.dwUIChoice = WTD_UI_NONE;
    data.fdwRevocationChecks = WTD_REVOKE_NONE;
    data.dwUnionChoice = WTD_CHOICE_FILE;
    data.pFile = &file;
    data.dwStateAction = WTD_STATEACTION_VERIFY;
    GUID policy = WINTRUST_ACTION_GENERIC_VERIFY_V2;
    LONG status = WinVerifyTrust(nullptr, &policy, &data);
    data.dwStateAction = WTD_STATEACTION_CLOSE;
    WinVerifyTrust(nullptr, &policy, &data);
    return status == ERROR_SUCCESS;
#endif
}

sl::DLSSMode mode_for_preset(int preset)
{
    switch (preset) {
    case PORT_UPSCALE_PRESET_NATIVE: return sl::DLSSMode::eDLAA;
    case PORT_UPSCALE_PRESET_BALANCED: return sl::DLSSMode::eBalanced;
    case PORT_UPSCALE_PRESET_PERFORMANCE: return sl::DLSSMode::eMaxPerformance;
    case PORT_UPSCALE_PRESET_ULTRA: return sl::DLSSMode::eUltraPerformance;
    case PORT_UPSCALE_PRESET_QUALITY:
    case PORT_UPSCALE_PRESET_CUSTOM:
    default: return sl::DLSSMode::eMaxQuality;
    }
}

sl::DLSSOptions make_options(sl::DLSSMode mode, unsigned w, unsigned h, int model)
{
    sl::DLSSOptions options{};
    options.mode = mode;
    options.outputWidth = w;
    options.outputHeight = h;
    options.colorBuffersHDR = sl::Boolean::eFalse;
    constexpr sl::DLSSPreset models[PORT_DLSS_COUNT] = {
        sl::DLSSPreset::eDefault, sl::DLSSPreset::ePresetJ, sl::DLSSPreset::ePresetK,
        sl::DLSSPreset::ePresetL, sl::DLSSPreset::ePresetM
    };
    options.dlaaPreset = options.qualityPreset = options.balancedPreset =
        options.performancePreset = options.ultraPerformancePreset = models[model];
    return options;
}

bool set_options(unsigned w, unsigned h, unsigned input_w, unsigned input_h)
{
    const sl::DLSSMode mode = mode_for_preset(selected_preset);
    if (options_set && option_w == w && option_h == h && option_mode == mode)
        return true;
    auto options = make_options(mode, w, h, selected_model);
    sl::DLSSOptimalSettings optimal{};
    sl::Result result = dlss_optimal(options, optimal);
    if (result != sl::Result::eOk) {
        fail("slDLSSGetOptimalSettings", result);
        return false;
    }
    if (input_w < optimal.renderWidthMin || input_h < optimal.renderHeightMin ||
        input_w > optimal.renderWidthMax || input_h > optimal.renderHeightMax) {
        port_log("dlss: port render %ux%u is outside preset range %ux%u..%ux%u; using standard presentation\n",
                 input_w,input_h,optimal.renderWidthMin,optimal.renderHeightMin,
                 optimal.renderWidthMax,optimal.renderHeightMax);
        return false;
    }
    port_log("dlss: preset=%d output=%ux%u render=%ux%u optimal=%ux%u supported=%ux%u..%ux%u\n",
             selected_preset, w, h, input_w,input_h,optimal.optimalRenderWidth, optimal.optimalRenderHeight,
             optimal.renderWidthMin, optimal.renderHeightMin, optimal.renderWidthMax, optimal.renderHeightMax);
    result = dlss_options(viewport, options);
    if (result != sl::Result::eOk) {
        fail("slDLSSSetOptions", result);
        return false;
    }
    port_log("dlss: model preference accepted (%u)\n", (unsigned)options.qualityPreset);
    option_w = w; option_h = h; option_mode = mode; options_set = 1;
    return true;
}

void mat_identity(float m[4][4])
{
    std::memset(m, 0, sizeof(float) * 16);
    for (int i = 0; i < 4; ++i) m[i][i] = 1.0f;
}

void view4(const float in[3][4], float out[4][4])
{
    mat_identity(out);
    for (int r = 0; r < 3; ++r)
        for (int c = 0; c < 4; ++c)
            out[r][c] = in[r][c];
}

void mul(const float a[4][4], const float b[4][4], float out[4][4])
{
    float tmp[4][4]{};
    for (int r=0;r<4;r++) for (int c=0;c<4;c++) for (int k=0;k<4;k++) tmp[r][c]+=a[r][k]*b[k][c];
    std::memcpy(out,tmp,sizeof tmp);
}

bool inverse(const float in[4][4], float out[4][4])
{
    float a[4][8]{};
    for(int r=0;r<4;r++) { for(int c=0;c<4;c++) a[r][c]=in[r][c]; a[r][r+4]=1.0f; }
    for(int c=0;c<4;c++) {
        int pivot=c;
        for(int r=c+1;r<4;r++) if(std::fabs(a[r][c])>std::fabs(a[pivot][c])) pivot=r;
        if(std::fabs(a[pivot][c])<1e-9f) return false;
        if(pivot!=c) for(int k=0;k<8;k++) std::swap(a[pivot][k],a[c][k]);
        float d=a[c][c]; for(int k=0;k<8;k++) a[c][k]/=d;
        for(int r=0;r<4;r++) if(r!=c) { float f=a[r][c]; for(int k=0;k<8;k++) a[r][k]-=f*a[c][k]; }
    }
    for(int r=0;r<4;r++) for(int c=0;c<4;c++) out[r][c]=a[r][c+4];
    return true;
}

void projection(float near_z, float far_z, float fov, float aspect, float out[4][4])
{
    std::memset(out,0,sizeof(float)*16);
    const float y=1.0f/std::tan(fov*0.5f);
    out[0][0]=y/aspect;
    out[1][1]=-y; /* Vulkan framebuffer Y points down; GX projection uses positive up. */
    out[2][2]=far_z/(near_z-far_z);
    out[2][3]=(far_z*near_z)/(near_z-far_z);
    out[3][2]=-1.0f;
}

void resource(const PortVkImage *image, VkImageLayout layout, VkImageUsageFlags usage,
              sl::Resource &out)
{
    out = sl::Resource{sl::ResourceType::eTex2d,
        reinterpret_cast<void *>(image->handle), nullptr,
        reinterpret_cast<void *>(image->view), layout};
    out.width = image->extent.width; out.height = image->extent.height;
    out.nativeFormat = image->format; out.mipLevels = image->mip_levels; out.arrayLayers = 1;
    out.usage = usage;
}

void add_feature_extensions(VkPhysicalDeviceVulkan12Features *dst,
                            const VkPhysicalDeviceVulkan12Features &src)
{
#define MERGE12(n) dst->n = dst->n || src.n
    MERGE12(samplerMirrorClampToEdge); MERGE12(drawIndirectCount); MERGE12(storageBuffer8BitAccess);
    MERGE12(uniformAndStorageBuffer8BitAccess); MERGE12(storagePushConstant8); MERGE12(shaderBufferInt64Atomics);
    MERGE12(shaderSharedInt64Atomics); MERGE12(shaderFloat16); MERGE12(shaderInt8); MERGE12(descriptorIndexing);
    MERGE12(shaderInputAttachmentArrayDynamicIndexing); MERGE12(shaderUniformTexelBufferArrayDynamicIndexing);
    MERGE12(shaderStorageTexelBufferArrayDynamicIndexing); MERGE12(shaderUniformBufferArrayNonUniformIndexing);
    MERGE12(shaderSampledImageArrayNonUniformIndexing); MERGE12(shaderStorageBufferArrayNonUniformIndexing);
    MERGE12(shaderStorageImageArrayNonUniformIndexing); MERGE12(shaderInputAttachmentArrayNonUniformIndexing);
    MERGE12(shaderUniformTexelBufferArrayNonUniformIndexing); MERGE12(shaderStorageTexelBufferArrayNonUniformIndexing);
    MERGE12(descriptorBindingUniformBufferUpdateAfterBind); MERGE12(descriptorBindingSampledImageUpdateAfterBind);
    MERGE12(descriptorBindingStorageImageUpdateAfterBind); MERGE12(descriptorBindingStorageBufferUpdateAfterBind);
    MERGE12(descriptorBindingUniformTexelBufferUpdateAfterBind); MERGE12(descriptorBindingStorageTexelBufferUpdateAfterBind);
    MERGE12(descriptorBindingUpdateUnusedWhilePending); MERGE12(descriptorBindingPartiallyBound);
    MERGE12(descriptorBindingVariableDescriptorCount); MERGE12(runtimeDescriptorArray); MERGE12(samplerFilterMinmax);
    MERGE12(scalarBlockLayout); MERGE12(imagelessFramebuffer); MERGE12(uniformBufferStandardLayout);
    MERGE12(shaderSubgroupExtendedTypes); MERGE12(separateDepthStencilLayouts); MERGE12(hostQueryReset);
    MERGE12(timelineSemaphore); MERGE12(bufferDeviceAddress); MERGE12(bufferDeviceAddressCaptureReplay);
    MERGE12(bufferDeviceAddressMultiDevice); MERGE12(vulkanMemoryModel); MERGE12(vulkanMemoryModelDeviceScope);
    MERGE12(vulkanMemoryModelAvailabilityVisibilityChains); MERGE12(shaderOutputViewportIndex); MERGE12(shaderOutputLayer);
    MERGE12(subgroupBroadcastDynamicId);
#undef MERGE12
}

void add_feature_extensions(VkPhysicalDeviceVulkan13Features *dst,
                            const VkPhysicalDeviceVulkan13Features &src)
{
#define MERGE13(n) dst->n = dst->n || src.n
    MERGE13(robustImageAccess); MERGE13(inlineUniformBlock); MERGE13(descriptorBindingInlineUniformBlockUpdateAfterBind);
    MERGE13(pipelineCreationCacheControl); MERGE13(privateData); MERGE13(shaderDemoteToHelperInvocation);
    MERGE13(shaderTerminateInvocation); MERGE13(subgroupSizeControl); MERGE13(computeFullSubgroups);
    MERGE13(synchronization2); MERGE13(textureCompressionASTC_HDR); MERGE13(shaderZeroInitializeWorkgroupMemory);
    MERGE13(dynamicRendering); MERGE13(shaderIntegerDotProduct); MERGE13(maintenance4);
#undef MERGE13
}
}

static bool has_nvidia_adapter()
{
    DISPLAY_DEVICEW adapter{};
    adapter.cb = sizeof(adapter);
    for (DWORD i = 0; EnumDisplayDevicesW(nullptr, i, &adapter, 0); ++i)
        if (wcsstr(adapter.DeviceID, L"VEN_10DE")) return true;
    return false;
}

extern "C" int port_vk_dlss_startup(void)
{
    if (initialized) return available;
    // Explicit requests still reach the Vulkan check on render-only laptop GPUs.
    if (port_config_upscaler() != PORT_UPSCALE_DLSS && !has_nvidia_adapter()) return 0;
    const char *base = SDL_GetBasePath();
    char *dll_path = nullptr;
    if (!base || SDL_asprintf(&dll_path, "%ssl.interposer.dll", base) < 0) return 0;
    const DWORD interposer_attributes = GetFileAttributesA(dll_path);
    if (interposer_attributes == INVALID_FILE_ATTRIBUTES ||
        (interposer_attributes & FILE_ATTRIBUTE_DIRECTORY)) {
        port_log("dlss: sl.interposer.dll is missing beside the executable; using standard upscaling\n");
        SDL_free(dll_path);
        return 0;
    }
    char *ngx_path = nullptr;
    if (SDL_asprintf(&ngx_path, "%snvngx_dlss.dll", base) < 0) {
        SDL_free(dll_path);
        return 0;
    }
    const DWORD ngx_attributes = GetFileAttributesA(ngx_path);
    SDL_free(ngx_path);
    if (ngx_attributes == INVALID_FILE_ATTRIBUTES || (ngx_attributes & FILE_ATTRIBUTE_DIRECTORY)) {
        port_log("dlss: nvngx_dlss.dll is missing beside the executable; using standard upscaling\n");
        SDL_free(dll_path);
        return 0;
    }
    int wide_count = MultiByteToWideChar(CP_UTF8, 0, dll_path, -1, nullptr, 0);
    wchar_t *wide = wide_count ? static_cast<wchar_t *>(SDL_malloc(wide_count * sizeof(wchar_t))) : nullptr;
    if (wide) MultiByteToWideChar(CP_UTF8, 0, dll_path, -1, wide, wide_count);
    const bool signed_ok = wide && verify_streamline_signature(wide);
    SDL_free(wide);
    if (!signed_ok) { port_log("dlss: Streamline interposer signature invalid or unavailable\n"); return 0; }
    port_log("dlss: Streamline interposer Authenticode signature verified\n");
    module = SDL_LoadObject(dll_path);
    SDL_free(dll_path);
    if (!module) { port_log("dlss: cannot load sl.interposer.dll: %s\n", SDL_GetError()); return 0; }
    sl_init = reinterpret_cast<InitFn>(load_symbol("slInit"));
    sl_shutdown = reinterpret_cast<ShutdownFn>(load_symbol("slShutdown"));
    sl_supported = reinterpret_cast<SupportedFn>(load_symbol("slIsFeatureSupported"));
    sl_requirements = reinterpret_cast<RequirementsFn>(load_symbol("slGetFeatureRequirements"));
    sl_set_vulkan = reinterpret_cast<SetVulkanFn>(load_symbol("slSetVulkanInfo"));
    sl_get_token = reinterpret_cast<TokenFn>(load_symbol("slGetNewFrameToken"));
    sl_set_constants = reinterpret_cast<ConstantsFn>(load_symbol("slSetConstants"));
    sl_set_tag = reinterpret_cast<TagFn>(load_symbol("slSetTagForFrame"));
    sl_evaluate = reinterpret_cast<EvaluateFn>(load_symbol("slEvaluateFeature"));
    sl_free = reinterpret_cast<FreeFn>(load_symbol("slFreeResources"));
    sl_get_function = reinterpret_cast<FeatureFn>(load_symbol("slGetFeatureFunction"));
    sl_gipa = reinterpret_cast<PFN_vkGetInstanceProcAddr>(load_symbol("vkGetInstanceProcAddr"));
    if (!sl_init || !sl_shutdown || !sl_supported || !sl_requirements || !sl_set_vulkan || !sl_get_token ||
        !sl_set_constants || !sl_set_tag || !sl_evaluate || !sl_free || !sl_get_function || !sl_gipa) {
        port_log("dlss: Streamline interposer is missing required exports\n");
        SDL_UnloadObject(module); module = nullptr; return 0;
    }
    const sl::Feature feature = sl::kFeatureDLSS;
    sl::Preferences pref{};
    pref.flags |= sl::PreferenceFlags::eUseManualHooking | sl::PreferenceFlags::eUseFrameBasedResourceTagging;
    pref.featuresToLoad = &feature; pref.numFeaturesToLoad = 1;
    pref.engine = sl::EngineType::eCustom; pref.engineVersion = "1.0.0";
    pref.projectId = "7E0DF48C-41D1-4D5D-9318-3F04CF04D2A1";
    pref.renderAPI = sl::RenderAPI::eVulkan;
    int base_count = MultiByteToWideChar(CP_UTF8, 0, base, -1, nullptr, 0);
    wchar_t *base_wide = base_count ? static_cast<wchar_t *>(SDL_malloc(base_count * sizeof(wchar_t))) : nullptr;
    if (!base_wide) {
        port_log("dlss: cannot convert executable path\n");
        SDL_UnloadObject(module); module=nullptr; return 0;
    }
    MultiByteToWideChar(CP_UTF8, 0, base, -1, base_wide, base_count);
    const wchar_t *plugin_paths[] = {base_wide};
    pref.pathsToPlugins = plugin_paths;
    pref.numPathsToPlugins = 1;
    const char *log_env = SDL_getenv("ZOIDS_SL_LOG");
    if (log_env && !std::strcmp(log_env,"1")) pref.pathToLogsAndData = base_wide;
    sl::Result init_result = sl_init(pref,sl::kSDKVersion);
    SDL_free(base_wide);
    if(init_result!=sl::Result::eOk) { fail("slInit",init_result); goto init_failed; }
    initialized=true;
    if(sl_requirements(feature,reqs)!=sl::Result::eOk) { port_log("dlss: requirements unavailable\n"); goto init_failed; }
    initialized=true;
    available=true;
    port_log("dlss: Streamline 2.14.16 initialized for DLSS SR manual Vulkan hooking; requirements: struct_version=%u instance_ext=%u device_ext=%u feature12=%u feature13=%u graphics/compute_queues=%u/%u\n",
        (unsigned)reqs.structVersion, reqs.vkNumInstanceExtensions, reqs.vkNumDeviceExtensions,
        reqs.vkNumFeatures12, reqs.vkNumFeatures13,
        reqs.vkNumGraphicsQueuesRequired, reqs.vkNumComputeQueuesRequired);
    for(uint32_t i=0;i<reqs.vkNumInstanceExtensions;++i)
        port_log("dlss: required instance extension: %s\n", reqs.vkInstanceExtensions[i]);
    for(uint32_t i=0;i<reqs.vkNumDeviceExtensions;++i)
        port_log("dlss: required device extension: %s\n", reqs.vkDeviceExtensions[i]);
    for(uint32_t i=0;i<reqs.vkNumFeatures12;++i)
        port_log("dlss: required Vulkan 1.2 feature: %s\n", reqs.vkFeatures12[i]);
    for(uint32_t i=0;i<reqs.vkNumFeatures13;++i)
        port_log("dlss: required Vulkan 1.3 feature: %s\n", reqs.vkFeatures13[i]);
    port_log("dlss: kFeatureDLSS needs instance/device registration only (slInit, vkCreateInstance/vkCreateDevice proxies, slSetConstants/slSetTagForFrame/slEvaluateFeature); FeatureRequirements %s has no vkNumHooks/hook list. sl_hooks.h lists the Vulkan Present/CreateSwapchainKHR/DestroySwapchainKHR/GetSwapchainImagesKHR/AcquireNextImageKHR/DeviceWaitIdle/surface hooks globally, for DLSS-G, Reflex and PCL; this build loads only kFeatureDLSS and keeps those calls native\n",
        (unsigned)reqs.structVersion>=2?"V2":"legacy");
    return 1;
init_failed:
    if(initialized) sl_shutdown();
    initialized=false; available=false;
    SDL_UnloadObject(module); module=nullptr;
    return 0;
}

extern "C" void port_vk_dlss_shutdown(void)
{
    if (initialized) {
        sl_free(sl::kFeatureDLSS,viewport);
        sl_shutdown();
    }
    initialized=available=false;
    sl_gipa=nullptr;
    if(module) SDL_UnloadObject(module);
    module=nullptr;
}

extern "C" void *port_vk_dlss_instance_proc_addr(void) { return reinterpret_cast<void *>(sl_gipa); }
extern "C" int port_vk_dlss_active(void) { return initialized; }
extern "C" int port_vk_dlss_supported(void) { return available; }
extern "C" uint32_t port_vk_dlss_instance_extensions(const char ***names) { *names=reqs.vkInstanceExtensions; return reqs.vkNumInstanceExtensions; }
extern "C" uint32_t port_vk_dlss_device_extensions(const char ***names) { *names=reqs.vkDeviceExtensions; return reqs.vkNumDeviceExtensions; }
extern "C" uint32_t port_vk_dlss_compute_queues(void) { return reqs.vkNumComputeQueuesRequired; }
extern "C" uint32_t port_vk_dlss_graphics_queues(void) { return reqs.vkNumGraphicsQueuesRequired; }
extern "C" int port_vk_dlss_merge_features(VkPhysicalDeviceVulkan12Features *f12,VkPhysicalDeviceVulkan13Features *f13)
{
    if(!available) return 1;
    add_feature_extensions(f12,sl::getVkPhysicalDeviceVulkan12Features(reqs.vkNumFeatures12,reqs.vkFeatures12));
    add_feature_extensions(f13,sl::getVkPhysicalDeviceVulkan13Features(reqs.vkNumFeatures13,reqs.vkFeatures13));
    return 1;
}

extern "C" int port_vk_dlss_adapter_supported(VkPhysicalDevice physical)
{
    if (!available || !physical) return 0;
    const char *force = SDL_getenv("ZOIDS_DLSS_FORCE_UNSUPPORTED");
    if (force && !std::strcmp(force, "1")) {
        port_log("dlss: unsupported (forced by ZOIDS_DLSS_FORCE_UNSUPPORTED=1)\n");
        available = false;
        return 0;
    }
    sl::AdapterInfo adapter{};
    adapter.vkPhysicalDevice = physical;
    const sl::Result r = sl_supported(sl::kFeatureDLSS, adapter);
    if (r != sl::Result::eOk) {
        fail("slIsFeatureSupported(DLSS)", r);
        return 0;
    }
    port_log("dlss: DLSS Super Resolution supported on selected Vulkan adapter\n");
    return 1;
}

extern "C" int port_vk_dlss_device_ready(VkInstance instance,VkPhysicalDevice physical,VkDevice device,
    uint32_t graphics_family,uint32_t graphics_index,uint32_t compute_family,uint32_t compute_index)
{
    if(!available) return 0;
    (void)instance; (void)physical; (void)device;
    (void)graphics_family; (void)graphics_index; (void)compute_family; (void)compute_index;
    /* Vulkan instance/device creation went through Streamline's optional
       create proxies. They register the active device and auto-apply the
       queried feature requirements; slSetVulkanInfo is only for native
       vkCreateInstance/vkCreateDevice and would reject this proxy path. */
    if(sl_get_function(sl::kFeatureDLSS,"slDLSSSetOptions",reinterpret_cast<void*&>(dlss_options))!=sl::Result::eOk ||
       sl_get_function(sl::kFeatureDLSS,"slDLSSGetOptimalSettings",reinterpret_cast<void*&>(dlss_optimal))!=sl::Result::eOk) {
        port_log("dlss: DLSS SR API functions unavailable after device registration\n"); available=false; return 0;
    }
    return 1;
}
extern "C" int port_vk_dlss_optimal_size(int preset, unsigned w, unsigned h,
                                          unsigned *input_w, unsigned *input_h)
{
    if (!available || !dlss_optimal) return 0;
    auto options = make_options(mode_for_preset(preset), w, h, port_config_dlss_model());
    sl::DLSSOptimalSettings optimal{};
    if (dlss_optimal(options, optimal) != sl::Result::eOk ||
        !optimal.optimalRenderWidth || !optimal.optimalRenderHeight ||
        optimal.optimalRenderWidth > w || optimal.optimalRenderHeight > h)
        return 0;
    *input_w = optimal.optimalRenderWidth;
    *input_h = optimal.optimalRenderHeight;
    return 1;
}

extern "C" void port_vk_dlss_set_preset(int preset, int model)
{
    selected_preset = preset;
    selected_model = model;
    options_set = 0;
}
extern "C" void port_vk_dlss_free_resources(void) { if(initialized) { sl_free(sl::kFeatureDLSS,viewport); options_set=0; } }

extern "C" int port_vk_dlss_dispatch(VkCommandBuffer cmd,const PortFsrFrame *frame,
    const PortVkImage *color,const PortVkImage *depth,const PortVkImage *velocity,const PortVkImage *output,
    float jitter_x,float jitter_y)
{
    if(!available || !frame || !frame->width || !frame->height ||
       !set_options(frame->display_width,frame->display_height,frame->width,frame->height)) return 0;
    sl::FrameToken *token=nullptr;
    sl::Result r=sl_get_token(token,nullptr);
    if(r!=sl::Result::eOk || !token) { fail("slGetNewFrameToken",r); return 0; }
    /* slGetNewFrameToken advances SL's internal counter even without a present
       hook; log it now and then so the run proves the token keeps moving. */
    static uint32_t token_frames;
    const uint32_t token_index=(uint32_t)*token;
    if(token_frames==0 || token_frames%600u==0)
        port_log("dlss: frame token %u (SR frame %u)\n",token_index,token_frames);
    ++token_frames;
    sl::Constants c{};
    const float aspect=(float)frame->display_width/(float)frame->display_height;
    float p[4][4], ip[4][4], v[4][4], pv[4][4], delta[4][4];
    projection(frame->camera_near,frame->camera_far,frame->camera_fov,aspect,p);
    if(!inverse(p,ip)) return 0;
    view4(frame->view,v); view4(frame->has_prev_view?frame->prev_view:frame->view,pv);
    float invv[4][4]; if(!inverse(v,invv)) return 0;
    float clip_to_prev[4][4], prev_to_clip[4][4];
    mul(pv,invv,delta); mul(p,delta,delta); mul(delta,ip,clip_to_prev);
    if(!inverse(clip_to_prev,prev_to_clip)) return 0;
    std::memcpy(&c.cameraViewToClip[0].x,p,sizeof p);
    std::memcpy(&c.clipToCameraView[0].x,ip,sizeof ip);
    std::memcpy(&c.clipToPrevClip[0].x,clip_to_prev,sizeof clip_to_prev);
    std::memcpy(&c.prevClipToClip[0].x,prev_to_clip,sizeof prev_to_clip);
    c.jitterOffset={jitter_x,jitter_y}; c.mvecScale={-1.0f,-1.0f};
    c.cameraPos={frame->position[0],frame->position[1],frame->position[2]};
    c.cameraRight={frame->right[0],frame->right[1],frame->right[2]};
    c.cameraUp={frame->up[0],frame->up[1],frame->up[2]};
    c.cameraFwd={frame->forward[0],frame->forward[1],frame->forward[2]};
    c.cameraNear=frame->camera_near; c.cameraFar=frame->camera_far; c.cameraFOV=frame->camera_fov;
    c.cameraAspectRatio=aspect; c.depthInverted=sl::Boolean::eFalse; c.cameraMotionIncluded=sl::Boolean::eTrue;
    c.motionVectors3D=sl::Boolean::eFalse; c.motionVectorsJittered=sl::Boolean::eFalse;
    c.reset=(frame->reset || !frame->has_prev_view)?sl::Boolean::eTrue:sl::Boolean::eFalse;
    r=sl_set_constants(c,*token,viewport);
    if(r!=sl::Result::eOk) { fail("slSetConstants",r); return 0; }
    sl::Resource rc,rd,rv,ro;
    resource(color,VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,VK_IMAGE_USAGE_SAMPLED_BIT,rc);
    resource(depth,VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,VK_IMAGE_USAGE_SAMPLED_BIT|VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT,rd);
    resource(velocity,VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,VK_IMAGE_USAGE_SAMPLED_BIT|VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT,rv);
    resource(output,VK_IMAGE_LAYOUT_GENERAL,VK_IMAGE_USAGE_SAMPLED_BIT|VK_IMAGE_USAGE_STORAGE_BIT,ro);
    sl::ResourceTag tags[] = {
        {&rc,sl::kBufferTypeScalingInputColor,sl::ResourceLifecycle::eOnlyValidNow},
        {&rd,sl::kBufferTypeDepth,sl::ResourceLifecycle::eOnlyValidNow},
        {&rv,sl::kBufferTypeMotionVectors,sl::ResourceLifecycle::eOnlyValidNow},
        {&ro,sl::kBufferTypeScalingOutputColor,sl::ResourceLifecycle::eOnlyValidNow}
    };
    auto *cmd_ptr=reinterpret_cast<sl::CommandBuffer *>(cmd);
    r=sl_set_tag(*token,viewport,tags,4,cmd_ptr);
    if(r!=sl::Result::eOk) { fail("slSetTagForFrame",r); return 0; }
    const sl::BaseStructure *inputs[] = {&viewport};
    r=sl_evaluate(sl::kFeatureDLSS,*token,inputs,SDL_arraysize(inputs),cmd_ptr);
    if(r!=sl::Result::eOk) { fail("slEvaluateFeature",r); return 0; }
    if(!logged_success) { port_log("dlss: first SR frame evaluated\n"); logged_success=true; }
    return 1;
}
#endif
