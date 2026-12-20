#ifndef ZOIDS_VK_INTERNAL_H
#define ZOIDS_VK_INTERNAL_H

#include <volk.h>
#include <vk_mem_alloc.h>
#include <SDL3/SDL.h>

typedef struct PortVkCore {
    VkInstance instance;
    VkDebugUtilsMessengerEXT debug;
    VkSurfaceKHR surface;
    VkPhysicalDevice physical;
    VkDevice device;
    VkQueue queue, fsr_present, fsr_acquire;
    uint32_t fsr_present_family, fsr_acquire_family;
    uint32_t sl_graphics_family, sl_graphics_index, sl_compute_family, sl_compute_index;
    /* Loader-native presentation entry points. Streamline only takes part in
       instance/device creation; with kFeatureDLSS it must not see swapchain,
       acquire or present calls, even when FidelityFX owns the swapchain. */
    PFN_vkCreateSwapchainKHR native_create_swapchain;
    PFN_vkDestroySwapchainKHR native_destroy_swapchain;
    PFN_vkGetSwapchainImagesKHR native_get_swapchain_images;
    PFN_vkAcquireNextImageKHR native_acquire_next_image;
    PFN_vkQueuePresentKHR native_queue_present;
    PFN_vkDeviceWaitIdle native_device_wait_idle;
    SDL_Mutex *queue_mutex;
    uint32_t queue_family;
    float max_sampler_anisotropy; /* zero when feature is unavailable */
    float max_sampler_lod_bias;   /* VkPhysicalDeviceLimits::maxSamplerLodBias */
    VkBool32 fill_mode_non_solid, depth_clamp;
    int xess_available, profile_counters;
    VkBool32 pipeline_statistics;
    VmaAllocator allocator;
} PortVkCore;

/* Vulkan SDKs such as FidelityFX must receive loader-native entry points even
   when the renderer itself routes Streamline hooks through Volk. */
PFN_vkGetDeviceProcAddr port_vk_native_device_proc_addr(void);

typedef struct PortVkSwapchain {
    VkSwapchainKHR handle;
    struct PortVkFsr *fsr;
    PFN_vkGetSwapchainImagesKHR get_images;
    PFN_vkAcquireNextImageKHR acquire_image;
    PFN_vkQueuePresentKHR present_image;
    VkFormat format;
    VkExtent2D extent;
    VkImage *images;
    VkImageView *views;
    uint32_t image_count;
    uint64_t generation;
#ifdef __ANDROID__
    bool compositor_rotation;
#endif
    int dirty;
    int vsync;
    int readback;
} PortVkSwapchain;

typedef void (*PortVkDestroyFn)(PortVkCore *core, void *data);
/* Each entry is freed after its callback; it may be the first field of a
   resource wrapper so releasing that resource never needs an allocation. */
typedef struct PortVkDeferred {
    PortVkDestroyFn destroy;
    void *data;
    struct PortVkDeferred *next;
} PortVkDeferred;

typedef struct PortVkFrame {
    VkCommandPool pool;
    VkCommandBuffer command;
    VkFence fence;
    struct GfxFence *replay_fence; /* held until this frame slot is reused */
    VkSemaphore acquire;
    VkBuffer upload;
    VmaAllocation upload_allocation;
    void *upload_map;
    VkDeviceSize upload_size;
    VkDeviceSize upload_used;
    PortVkDeferred *deferred;
} PortVkFrame;

#define PORT_VK_FRAMES_IN_FLIGHT 2
typedef struct PortVkFrames {
    PortVkFrame frames[PORT_VK_FRAMES_IN_FLIGHT];
    SDL_SpinLock pending_lock;
    PortVkDeferred *pending;
    VkSemaphore *finished;
    uint32_t finished_count;
    uint32_t current;
    uint32_t image_index;
    uint64_t generation;
    int active;
    int suboptimal;
} PortVkFrames;

/* Recreate returns 1 on success, 0 for a minimized window, -1 on error.
   Call only between frames; it waits for the device before replacing images and views. */
int port_vk_swapchain_recreate(PortVkCore *core, PortVkSwapchain *swapchain,
                               SDL_Window *window, int vsync);
void port_vk_swapchain_destroy(PortVkCore *core, PortVkSwapchain *swapchain);
void port_vk_swapchain_resize(PortVkSwapchain *swapchain);
void port_vk_swapchain_set_vsync(PortVkSwapchain *swapchain, int vsync);

int port_vk_frames_init(PortVkCore *core, PortVkFrames *frames);
void port_vk_frames_destroy(PortVkCore *core, PortVkFrames *frames);
/* Begin returns 1 when recording, 0 when recreation is needed, -1 on error.
   After begin/end returns -1, shut down rather than reusing the frame.
   After a successful begin the caller must submit or shut down the backend. */
int port_vk_frame_begin(PortVkCore *core, PortVkSwapchain *swapchain, PortVkFrames *frames, int graph);
int port_vk_frame_end(PortVkCore *core, PortVkSwapchain *swapchain, PortVkFrames *frames);
int port_vk_frame_present(PortVkCore *core, PortVkSwapchain *swapchain, PortVkFrames *frames);
int port_vk_frame_defer(PortVkFrame *frame, PortVkDestroyFn destroy, void *data);
void port_vk_frame_drain(PortVkCore *core, PortVkFrame *frame);
void port_vk_frames_retire(PortVkFrames *frames, PortVkDeferred *entry);
/* Finish writing each allocation before requesting another: growing the ring
   flushes and retires its previous buffer. Offsets remain valid for GPU use. */
int port_vk_frame_upload(PortVkCore *core, PortVkFrame *frame, VkDeviceSize size,
                         VkDeviceSize alignment, VkBuffer *buffer, VkDeviceSize *offset, void **mapped);
int port_vk_frame_flush(PortVkCore *core, PortVkFrame *frame, VkDeviceSize offset, VkDeviceSize size);

typedef struct PortVkBuffer {
    VkBuffer handle;
    VmaAllocation allocation;
    VkDeviceSize size;
    void *mapped;
} PortVkBuffer;

typedef struct PortVkImage {
    VkImage handle;
    VmaAllocation allocation;
    VkImageView view;
    VkFormat format;
    VkExtent2D extent;
    uint32_t mip_levels;
} PortVkImage;

/* The caller owns GPU synchronization and must destroy resources only after use completes. */
int port_vk_buffer_create(PortVkCore *core, VkDeviceSize size, VkBufferUsageFlags usage,
                          VmaMemoryUsage memory_usage, VmaAllocationCreateFlags flags,
                          VkMemoryPropertyFlags required, PortVkBuffer *buffer);
void port_vk_buffer_destroy(PortVkCore *core, PortVkBuffer *buffer);
int port_vk_image_create(PortVkCore *core, VkExtent2D extent, VkFormat format, uint32_t mip_levels,
                         VkImageUsageFlags usage, VkImageAspectFlags aspect, PortVkImage *image);
int port_vk_image_create_cube(PortVkCore *core, VkExtent2D extent, VkFormat format, uint32_t mip_levels,
                              VkImageUsageFlags usage, PortVkImage *image);
void port_vk_image_destroy(PortVkCore *core, PortVkImage *image);

typedef struct PortVkSamplerKey {
    VkFilter mag_filter, min_filter;
    VkSamplerMipmapMode mipmap_mode;
    VkSamplerAddressMode address_u, address_v, address_w;
    float mip_lod_bias, min_lod, max_lod;
    VkBool32 anisotropy_enable;
    float max_anisotropy;
    VkBool32 compare_enable;
    VkCompareOp compare_op;
    VkBorderColor border_color;
    VkBool32 unnormalized_coordinates;
} PortVkSamplerKey;
typedef struct PortVkSamplerEntry PortVkSamplerEntry;
typedef struct PortVkSamplerCache {
    PortVkSamplerEntry *entries;
    SDL_Mutex *mutex;
} PortVkSamplerCache;
int port_vk_sampler_get(PortVkCore *core, PortVkSamplerCache *cache,
                        const PortVkSamplerKey *key, VkSampler *sampler);
void port_vk_sampler_cache_destroy(PortVkCore *core, PortVkSamplerCache *cache);

/* Records a copy into an actively recording frame, not a submission. The region's
   bufferOffset must be zero; alignment must satisfy the format's copy alignment.
   Layout/access scopes describe the whole selected image subresource range.
   The caller must supply correctly sized data and keep the image alive until completion. */
int port_vk_image_upload(PortVkCore *core, PortVkFrame *frame, PortVkImage *image,
                         const void *data, VkDeviceSize size, VkDeviceSize alignment,
                         const VkBufferImageCopy *region, VkImageLayout old_layout,
                         VkPipelineStageFlags2 src_stage, VkAccessFlags2 src_access,
                         VkImageLayout new_layout, VkPipelineStageFlags2 dst_stage,
                         VkAccessFlags2 dst_access);

typedef struct PortVkPipelineLayout {
    VkDescriptorSetLayout sets[4];
    VkPipelineLayout handle;
} PortVkPipelineLayout;
/* Each count produces consecutive bindings starting at zero, one descriptor per
   binding. Sets 0/2 are combined image samplers, sets 1/3 uniform buffers. */
int port_vk_pipeline_layout_create(PortVkCore *core, const uint32_t counts[4],
                                   PortVkPipelineLayout *layout);
void port_vk_pipeline_layout_destroy(PortVkCore *core, PortVkPipelineLayout *layout);
int port_vk_shader_create(PortVkCore *core, const uint32_t *spirv, size_t size, VkShaderModule *shader);

typedef struct PortVkPipelineCache {
    VkPipelineCache handle;
    char *path;
} PortVkPipelineCache;

typedef struct PortVkContext {
    PortVkCore *core;
    PortVkSwapchain *swapchain;
    PortVkFrames *frames;
    PortVkPipelineCache *pipeline_cache;
    PortVkSamplerCache *sampler_cache;
    uint32_t *current_frame_index;
} PortVkContext;
PortVkContext *port_vk_context(void);
int gfx_gpu_vk_replay(PortVkContext *ctx, VkImageLayout *layout);
struct GfxCmd;
void gfx_gpu_vk_commands_destroy(PortVkCore *core);
void gfx_gpu_vk_submit_sync(struct GfxCmd *cmd, VkSemaphore acquire, VkSemaphore finished);
VkResult port_vk_wait_idle(PortVkCore *core);
/* ini_path is the actual config file path (including a --config override).
   A missing or incompatible cache is ignored. Save after GPU work is idle. */
int port_vk_pipeline_cache_init(PortVkCore *core, PortVkPipelineCache *cache, const char *ini_path);
int port_vk_pipeline_cache_save(PortVkCore *core, PortVkPipelineCache *cache);
void port_vk_pipeline_cache_destroy(PortVkCore *core, PortVkPipelineCache *cache);

typedef struct PortVkGraph PortVkGraph;
typedef struct PortVkGraphImage PortVkGraphImage;
typedef enum PortVkGraphUsage {
    PORT_VK_GRAPH_COLOR,
    PORT_VK_GRAPH_DEPTH,
    PORT_VK_GRAPH_SAMPLED,
    PORT_VK_GRAPH_TRANSFER_SRC,
    PORT_VK_GRAPH_TRANSFER_DST,
    PORT_VK_GRAPH_PRESENT
} PortVkGraphUsage;

typedef struct PortVkGraphState {
    VkImageLayout layout;
    VkPipelineStageFlags2 stage;
    VkAccessFlags2 access;
} PortVkGraphState;

typedef struct PortVkGraphImageDesc {
    VkExtent2D extent;
    VkFormat format;
    uint32_t mip_levels;
    VkImageUsageFlags usage;
    VkImageAspectFlags aspect;
} PortVkGraphImageDesc;

typedef struct PortVkGraphUse {
    PortVkGraphImage *image;
    PortVkGraphUsage usage;
    /* Used for attachments only. LOAD requires previously defined contents. */
    VkAttachmentLoadOp load_op;
    VkAttachmentStoreOp store_op;
    VkClearValue clear;
} PortVkGraphUse;

typedef void (*PortVkGraphCallback)(VkCommandBuffer command, void *user);

/* One graph per frame in flight. Reset only after its submission has completed;
   destroy only after all graph GPU work is idle. Imported state must remain valid
   through execute and must describe prior queue use, including presentation.
   Image handles returned by the graph are valid until reset. */
PortVkGraph *port_vk_graph_create(PortVkCore *core);
void port_vk_graph_destroy(PortVkGraph *graph);
void port_vk_graph_reset(PortVkGraph *graph);
PortVkGraphImage *port_vk_graph_import(PortVkGraph *graph, VkImage image, VkImageView view,
                                      const PortVkGraphImageDesc *desc, PortVkGraphState *state);
PortVkGraphImage *port_vk_graph_transient(PortVkGraph *graph, const PortVkGraphImageDesc *desc);
VkImage port_vk_graph_image(const PortVkGraphImage *image);
VkImageView port_vk_graph_view(const PortVkGraphImage *image);
/* Uses and name are copied; callback user data must remain valid through execute.
   An image may appear only once per pass. Attachments must have matching extents. */
int port_vk_graph_add_pass(PortVkGraph *graph, const char *name, PortVkGraphCallback callback,
                           void *user, const PortVkGraphUse *uses, uint32_t count);
/* Validates all passes before recording, then emits barriers and invokes callbacks.
   Imported states are updated as commands are recorded: submit successfully or
   discard those states along with the command buffer. Execute only once per reset. */
int port_vk_graph_execute(PortVkGraph *graph, VkCommandBuffer command);

int port_vk_core_init(PortVkCore *core, SDL_Window *window, int validation);
void port_vk_core_shutdown(PortVkCore *core);
int port_vk_check(VkResult result, const char *file, int line);
#define VK_CHECK(result) port_vk_check((result), __FILE__, __LINE__)

#endif
