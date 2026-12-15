/* VMA's only implementation translation unit. Vulkan entry points are supplied
   by the backend through VmaVulkanFunctions, using volk's loader functions. */
#include <volk.h>

#define VMA_STATIC_VULKAN_FUNCTIONS 0
#define VMA_DYNAMIC_VULKAN_FUNCTIONS 1
#define VMA_IMPLEMENTATION
#include <vk_mem_alloc.h>
