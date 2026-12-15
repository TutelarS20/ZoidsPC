
#ifndef ZOIDS_VK_FSR_H
#define ZOIDS_VK_FSR_H

#include "vk_internal.h"

struct GfxTexture;
typedef struct PortFsrFrame {
    struct GfxTexture *depth, *velocity;
    unsigned width, height;
    unsigned display_width, display_height;
    uint64_t serial;
    float camera_near, camera_far, camera_fov, frame_ms;
    float jitter_x, jitter_y;
    float position[3], up[3], right[3], forward[3];
    float view[3][4], prev_view[3][4]; /* world-to-view; reserved for future DLSS constants */
    int has_prev_view;
    int reset, garage;
} PortFsrFrame;

int port_vk_fsr_active(void);
int port_gfx_vk_upscale_ready(unsigned w, unsigned h, unsigned out_w, unsigned out_h);
int port_gfx_vk_crop_temporal_inputs(struct GfxCmd *cmd, PortFsrFrame *frame,
    struct GfxTexture *depth, struct GfxTexture *velocity);
int port_gfx_vk_upscale(struct GfxCmd *cmd, const PortFsrFrame *frame,
    struct GfxTexture *color, struct GfxTexture *output, struct GfxTexture *reactive,
    float jitter_x, float jitter_y);
int port_gfx_vk_wait_source(uint64_t submitted);
double port_gfx_present_age_ms(void);
uint64_t port_gfx_presented_source(void);
void port_gfx_present_fsr_frame(struct GfxCmd *cmd, struct GfxTexture *target,
    unsigned w, unsigned h, struct GfxTexture *hudless, PortFsrFrame *output);
int port_vk_fsr_create(PortVkCore *core, const VkSwapchainCreateInfoKHR *info, PortVkSwapchain *swap, float hz);
void port_vk_fsr_destroy(PortVkCore *core, PortVkSwapchain *swap);
void port_vk_fsr_wait(PortVkSwapchain *swap);
struct GfxTexture *port_vk_fsr_hudless(PortVkSwapchain *swap, unsigned slot);
void port_vk_fsr_prepare(PortVkCore *core, PortVkSwapchain *swap, VkCommandBuffer cmd,
    const PortFsrFrame *frame, const PortVkImage *depth, const PortVkImage *velocity,
    const PortVkImage *hudless, int x, int y, int w, int h);
void port_vk_fsr_finish_capture(PortVkCore *core, PortVkSwapchain *swap);
uint64_t port_vk_fsr_present_count(const PortVkSwapchain *swap);

#endif

