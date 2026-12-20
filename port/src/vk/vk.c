/* Swapchain presentation: shared GX replay or the diagnostic clear graph. */
#include "vk.h"
#include "vk_internal.h"
#include "vk_fsr.h"
#include "vk_upscale.h"
#include "../port.h"
#include <stdlib.h>
#include <string.h>

static PortVkCore core;
static PortVkSwapchain swapchain;
static PortVkFrames frames;
static PortVkPipelineCache cache;
static PortVkSamplerCache samplers;
static PortVkContext context = { &core, &swapchain, &frames, &cache, &samplers, &frames.current };
static PortVkGraph *graphs[PORT_VK_FRAMES_IN_FLIGHT];
static PortVkGraphState *swap_states;
static SDL_Window *window;
static int failed;
static int clear_only;
static VkFilter blit_filter;
static uint64_t last_source, last_present_count;
static double source_age_sum;
static unsigned age_samples, fresh_sources;

PortVkContext *port_vk_context(void)
{
    return &context;
}

typedef struct Blit {
    VkImage src, dst;
    VkImageBlit region;
} Blit;

static void blit_pass(VkCommandBuffer cmd, void *user)
{
    Blit *b = user;
    vkCmdBlitImage(cmd, b->src, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                   b->dst, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &b->region, blit_filter);
}

int port_vk_init(SDL_Window *win, int vsync, int validation, const char *ini_path)
{
    window = win;
    failed = 0;
    if (!port_vk_core_init(&core, win, validation) ||
        !(samplers.mutex = SDL_CreateMutex()) ||
        !port_vk_frames_init(&core, &frames) ||
        !port_vk_pipeline_cache_init(&core, &cache, ini_path))
        goto fail;
    VkFormatProperties props;
    vkGetPhysicalDeviceFormatProperties(core.physical, VK_FORMAT_R8G8B8A8_UNORM, &props);
    if (!(props.optimalTilingFeatures & VK_FORMAT_FEATURE_BLIT_SRC_BIT)) {
        port_log("vulkan: EFB format does not support blitting\n");
        goto fail;
    }
    blit_filter = (props.optimalTilingFeatures & VK_FORMAT_FEATURE_SAMPLED_IMAGE_FILTER_LINEAR_BIT)
        ? VK_FILTER_LINEAR : VK_FILTER_NEAREST;
    clear_only = port_config_vk_clear_only();
    if (clear_only) {
        for (unsigned i = 0; i < PORT_VK_FRAMES_IN_FLIGHT; ++i)
            if (!(graphs[i] = port_vk_graph_create(&core))) goto fail;
    }
    swapchain.vsync = !!vsync;
    swapchain.dirty = 1;
    return 1;
fail:
    port_vk_shutdown();
    return 0;
}

/* Pipeline creation and cache saves both run on the window thread. */
void port_vk_save_cache(void)
{
    if (cache.handle) port_vk_pipeline_cache_save(&core, &cache);
}

void port_vk_shutdown(void)
{
    if (core.device) {
        port_vk_fsr_wait(&swapchain);
        VK_CHECK(port_vk_wait_idle(&core));
    }
    port_vk_save_cache();
    for (unsigned i = 0; i < PORT_VK_FRAMES_IN_FLIGHT; ++i) {
        port_vk_graph_destroy(graphs[i]);
        graphs[i] = NULL;
    }
    free(swap_states); swap_states = NULL;
    if (core.device) {
        port_vk_swapchain_destroy(&core, &swapchain);
        gfx_gpu_vk_commands_destroy(&core);
        port_vk_sampler_cache_destroy(&core, &samplers);
        SDL_DestroyMutex(samplers.mutex);
        samplers.mutex = NULL;
        port_vk_pipeline_cache_destroy(&core, &cache);
        port_vk_frames_destroy(&core, &frames);
    }
    port_vk_core_shutdown(&core);
    window = NULL;
}

void port_vk_resize(void) { port_vk_swapchain_resize(&swapchain); }
void port_vk_set_vsync(int vsync) { port_vk_swapchain_set_vsync(&swapchain, vsync); }

GfxTextureFormat port_vk_swapchain_format(void)
{
    switch (swapchain.format) {
    case VK_FORMAT_R8G8B8A8_UNORM: return GFX_TEXTUREFORMAT_R8G8B8A8_UNORM;
    case VK_FORMAT_B8G8R8A8_UNORM: return SDL_GPU_TEXTUREFORMAT_B8G8R8A8_UNORM;
    default: return GFX_TEXTUREFORMAT_INVALID;
    }
}

int port_vk_prepare_swapchain(void)
{
    if (failed || !window) return -1;
    if (SDL_GetWindowFlags(window) & SDL_WINDOW_MINIMIZED) return 0;
    const int fg_changed = port_config_apply_vk_fsr();
    if (fg_changed) swapchain.dirty = 1;
    if (swapchain.dirty || !swapchain.handle) {
        int rc = port_vk_swapchain_recreate(&core, &swapchain, window, swapchain.vsync);
        if (rc <= 0) { if (rc < 0) failed = 1; return rc; }
        last_source = last_present_count = 0;
        free(swap_states);
        swap_states = calloc(swapchain.image_count, sizeof *swap_states);
        if (!swap_states) { failed = 1; return -1; }
        if (fg_changed)
            port_log("fsr: live swapchain change, frame generation %s\n",
                     swapchain.fsr ? "on" : "off");
    }
    return 1;
}

int port_vk_frame(void)
{
#if defined(ZOIDS_QA_FARM_SAMPLE) && defined(_WIN64) && defined(__x86_64__)
    extern void qa_render_sample(void);
    qa_render_sample();
#endif
    int rc = port_window_threaded() ? 1 : port_vk_prepare_swapchain();
    if (rc <= 0) return rc;
    if (!port_gfx_apply_vk_upscaler(&core, &swapchain)) return -1;
#ifdef __ANDROID__
    /* Give the producer time to publish before replaying an unchanged scene. */
    if (last_source && port_window_threaded() && !port_config_interpolate() && !port_vk_fsr_active())
        port_gfx_vk_wait_source(last_source);
#endif
    if (port_vk_fsr_active() && port_window_threaded() && !port_gfx_vk_wait_source(last_source))
        return 0;
    rc = port_vk_frame_begin(&core, &swapchain, &frames, clear_only);
    if (rc <= 0) { if (rc < 0) failed = 1; return rc; }
    if (!clear_only) {
        rc = gfx_gpu_vk_replay(&context, &swap_states[frames.image_index].layout)
            ? port_vk_frame_present(&core, &swapchain, &frames) : -1;
        if (rc < 0) failed = 1;
        if (rc >= 0) port_vk_fsr_finish_capture(&core, &swapchain);
        if (rc > 0) {
            uint64_t rendered = port_gfx_presented_source();
            fresh_sources += rendered && rendered != last_source;
            last_source = rendered;
            source_age_sum += port_gfx_present_age_ms();
            ++age_samples;
        }
        return rc;
    }
    PortVkGraph *graph = graphs[frames.current];
    port_vk_graph_reset(graph);
    unsigned w, h, shown;
    port_gfx_disp_size(&w, &h, &shown);
    if (!w || !h || !shown || shown > h) { w = 640; h = shown = 480; }
    PortVkGraphImageDesc efb_desc = { {w, h}, VK_FORMAT_R8G8B8A8_UNORM, 1,
        VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT, VK_IMAGE_ASPECT_COLOR_BIT };
    PortVkGraphImageDesc dst_desc = { swapchain.extent, swapchain.format, 1,
        VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT, VK_IMAGE_ASPECT_COLOR_BIT };
    PortVkGraphImage *efb = port_vk_graph_transient(graph, &efb_desc);
    PortVkGraphImage *dst = port_vk_graph_import(graph, swapchain.images[frames.image_index],
        swapchain.views[frames.image_index], &dst_desc, &swap_states[frames.image_index]);
    float color[4];
    port_gfx_vk_clear(color);
    PortVkGraphUse clear = { .image = efb, .usage = PORT_VK_GRAPH_COLOR,
        .load_op = VK_ATTACHMENT_LOAD_OP_CLEAR, .store_op = VK_ATTACHMENT_STORE_OP_STORE };
    memcpy(clear.clear.color.float32, color, sizeof color);
    PortVkGraphUse black = { .image = dst, .usage = PORT_VK_GRAPH_COLOR,
        .load_op = VK_ATTACHMENT_LOAD_OP_CLEAR, .store_op = VK_ATTACHMENT_STORE_OP_STORE,
        .clear.color.float32 = {0, 0, 0, 1} };
    int x, y, pw, ph;
    port_gfx_picture_rect(swapchain.extent.width, swapchain.extent.height, &x, &y, &pw, &ph);
    Blit blit = { .src = port_vk_graph_image(efb), .dst = port_vk_graph_image(dst),
        .region = { .srcSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 },
            .srcOffsets = {{0,0,0}, {(int32_t)w,(int32_t)shown,1}},
            .dstSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 },
            .dstOffsets = {{x,y,0}, {x+pw,y+ph,1}} } };
    PortVkGraphUse uses[] = {{ .image = efb, .usage = PORT_VK_GRAPH_TRANSFER_SRC },
                             { .image = dst, .usage = PORT_VK_GRAPH_TRANSFER_DST }};
    PortVkGraphUse present = { .image = dst, .usage = PORT_VK_GRAPH_PRESENT };
    if (!efb || !dst || !pw || !ph ||
        !port_vk_graph_add_pass(graph, "EFB clear", NULL, NULL, &clear, 1) ||
        !port_vk_graph_add_pass(graph, "letterbox", NULL, NULL, &black, 1) ||
        !port_vk_graph_add_pass(graph, "present blit", blit_pass, &blit, uses, 2) ||
        !port_vk_graph_add_pass(graph, "present", NULL, NULL, &present, 1) ||
        !port_vk_graph_execute(graph, frames.frames[frames.current].command)) {
        failed = 1;
        return -1;
    }
    rc = port_vk_frame_end(&core, &swapchain, &frames);
    if (rc < 0) failed = 1;
    return rc;
}

void port_vk_report_frame_rates(Uint64 elapsed_ns, unsigned submitted)
{
    if (SDL_getenv("ZOIDS_VK_ALLOC_STATS")) {
        VmaTotalStatistics stats;
        vmaCalculateStatistics(core.allocator, &stats);
        const VkPhysicalDeviceMemoryProperties *memory;
        vmaGetMemoryProperties(core.allocator, &memory);
        for (unsigned i = 0; i < memory->memoryHeapCount; ++i) {
            const VmaStatistics *heap = &stats.memoryHeap[i].statistics;
            if (!heap->blockCount) continue;
            port_log("vulkan: VMA heap=%u local=%d blocks=%u reserved=%llu allocations=%u used=%llu\n",
                     i, !!(memory->memoryHeaps[i].flags & VK_MEMORY_HEAP_DEVICE_LOCAL_BIT),
                     heap->blockCount, (unsigned long long)heap->blockBytes,
                     heap->allocationCount, (unsigned long long)heap->allocationBytes);
        }
    }
    uint64_t count = port_vk_fsr_present_count(&swapchain);
    uint64_t visible = swapchain.fsr ? count - last_present_count : submitted;
    double seconds = (double)elapsed_ns / 1e9;
    port_log("vulkan pacing: %s %.1f distinct replays/s, %.1f submits/s, %.1f presents/s, %.1f ms scene age at replay\n",
        port_vk_fsr_active() ? "FSR" : port_config_interpolate() ? "interpolation" : "native",
        fresh_sources / seconds, submitted / seconds, visible / seconds, age_samples ? source_age_sum / age_samples : 0.0);
    last_present_count = count;
    source_age_sum = 0.0;
    age_samples = fresh_sources = 0;
}
