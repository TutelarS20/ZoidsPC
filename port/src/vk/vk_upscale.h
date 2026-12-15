#ifndef ZOIDS_VK_UPSCALE_H
#define ZOIDS_VK_UPSCALE_H

#include "vk_fsr.h"

int port_vk_xess_instance_extensions(uint32_t *count, const char *const **names);
int port_vk_xess_device_extensions(PortVkCore *core, uint32_t *count, const char *const **names);
int port_vk_xess_device_features(PortVkCore *core, void **features);
int port_vk_xess_optimal_size(PortVkCore *core, int preset, unsigned w, unsigned h,
                              unsigned *input_w, unsigned *input_h);
int port_gfx_vk_xess_optimal_size(int preset, unsigned w, unsigned h, unsigned *input_w, unsigned *input_h);
int port_vk_upscale_ready(PortVkCore *core, unsigned w, unsigned h, unsigned out_w, unsigned out_h);
int port_vk_upscale_jitter_phase_count(unsigned render_w, unsigned display_w);
int port_vk_upscale_cached(uint64_t serial);
int port_vk_upscale_dispatch(VkCommandBuffer cmd, const PortFsrFrame *frame,
    const PortVkImage *color, const PortVkImage *depth, const PortVkImage *velocity,
    const PortVkImage *reactive, const PortVkImage *output, float jitter_x, float jitter_y);
void port_vk_upscale_destroy(void);
void port_vk_upscale_reset(void);
int port_gfx_apply_vk_upscaler(PortVkCore *core, PortVkSwapchain *swap);

#endif
