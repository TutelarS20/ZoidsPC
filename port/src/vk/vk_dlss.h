#ifndef ZOIDS_VK_DLSS_H
#define ZOIDS_VK_DLSS_H

#include "vk_fsr.h"

#ifdef __cplusplus
extern "C" {
#endif

int port_vk_dlss_startup(void);
void port_vk_dlss_shutdown(void);
void *port_vk_dlss_instance_proc_addr(void);
int port_vk_dlss_active(void);
int port_vk_dlss_supported(void);
uint32_t port_vk_dlss_instance_extensions(const char ***names);
uint32_t port_vk_dlss_device_extensions(const char ***names);
uint32_t port_vk_dlss_compute_queues(void);
uint32_t port_vk_dlss_graphics_queues(void);
int port_vk_dlss_merge_features(VkPhysicalDeviceVulkan12Features *features12,
                                VkPhysicalDeviceVulkan13Features *features13);
int port_vk_dlss_adapter_supported(VkPhysicalDevice physical);
int port_vk_dlss_device_ready(VkInstance instance, VkPhysicalDevice physical,
                              VkDevice device, uint32_t graphics_family,
                              uint32_t graphics_index, uint32_t compute_family,
                              uint32_t compute_index);
void port_vk_dlss_set_preset(int preset, int model);
int port_vk_dlss_optimal_size(int preset, unsigned w, unsigned h, unsigned *input_w, unsigned *input_h);
int port_vk_dlss_dispatch(VkCommandBuffer cmd, const PortFsrFrame *frame,
                          const PortVkImage *color, const PortVkImage *depth,
                          const PortVkImage *velocity, const PortVkImage *output,
                          float jitter_x, float jitter_y);
void port_vk_dlss_free_resources(void);

#ifdef __cplusplus
}
#endif

#endif
