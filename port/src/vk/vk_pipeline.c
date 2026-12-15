/* Shader and layout helpers, plus the driver's persistent pipeline cache. */
#include "vk_internal.h"
#include "../port.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int port_vk_shader_create(PortVkCore *core, const uint32_t *spirv, size_t size, VkShaderModule *shader)
{
    *shader = VK_NULL_HANDLE;
    if (!spirv || !size || size % sizeof(uint32_t))
        return 0;
    VkShaderModuleCreateInfo info = { .sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
        .codeSize = size, .pCode = spirv };
    return VK_CHECK(vkCreateShaderModule(core->device, &info, NULL, shader));
}

int port_vk_pipeline_layout_create(PortVkCore *core, const uint32_t counts[4], PortVkPipelineLayout *layout)
{
    memset(layout, 0, sizeof *layout);
    if (!counts)
        return 0;
    for (unsigned set = 0; set < 4; ++set) {
        uint32_t count = counts[set];
        VkDescriptorSetLayoutBinding *bindings = count ? calloc(count, sizeof *bindings) : NULL;
        if (count && !bindings)
            goto fail;
        for (uint32_t i = 0; i < count; ++i) {
            bindings[i].binding = i;
            bindings[i].descriptorType = (set == 0 || set == 2) ?
                VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER : VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
            bindings[i].descriptorCount = 1;
            bindings[i].stageFlags = set < 2 ? VK_SHADER_STAGE_VERTEX_BIT : VK_SHADER_STAGE_FRAGMENT_BIT;
        }
        VkDescriptorSetLayoutCreateInfo info = { .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
            /* VUID-VkPipelineLayoutCreateInfo-pSetLayouts-00293: at most one
               push set. Fragment textures change most frequently in GX replay. */
            .flags = set == 2 ? VK_DESCRIPTOR_SET_LAYOUT_CREATE_PUSH_DESCRIPTOR_BIT_KHR : 0,
            .bindingCount = count, .pBindings = bindings };
        VkResult result = vkCreateDescriptorSetLayout(core->device, &info, NULL, &layout->sets[set]);
        free(bindings);
        if (!VK_CHECK(result))
            goto fail;
    }
    VkPipelineLayoutCreateInfo info = { .sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
        .setLayoutCount = 4, .pSetLayouts = layout->sets };
    if (!VK_CHECK(vkCreatePipelineLayout(core->device, &info, NULL, &layout->handle)))
        goto fail;
    return 1;
fail:
    port_vk_pipeline_layout_destroy(core, layout);
    return 0;
}

void port_vk_pipeline_layout_destroy(PortVkCore *core, PortVkPipelineLayout *layout)
{
    if (layout->handle)
        vkDestroyPipelineLayout(core->device, layout->handle, NULL);
    for (unsigned i = 0; i < 4; ++i)
        if (layout->sets[i])
            vkDestroyDescriptorSetLayout(core->device, layout->sets[i], NULL);
    memset(layout, 0, sizeof *layout);
}

static void *read_cache(PortVkCore *core, const char *path, size_t *size)
{
    *size = 0;
    FILE *file = fopen(path, "rb");
    if (!file)
        return NULL;
    void *data = NULL;
    if (fseek(file, 0, SEEK_END) != 0)
        goto done;
    long length = ftell(file);
    if (length < (long)sizeof(VkPipelineCacheHeaderVersionOne) || length > 64 * 1024 * 1024 ||
        fseek(file, 0, SEEK_SET) != 0)
        goto done;
    data = malloc((size_t)length);
    if (!data)
        goto done;
    if (fread(data, 1, (size_t)length, file) != (size_t)length)
        goto invalid;
    VkPipelineCacheHeaderVersionOne header;
    memcpy(&header, data, sizeof header);
    VkPhysicalDeviceProperties properties;
    vkGetPhysicalDeviceProperties(core->physical, &properties);
    if (header.headerSize < sizeof header || header.headerSize > (size_t)length ||
        header.headerVersion != VK_PIPELINE_CACHE_HEADER_VERSION_ONE ||
        header.vendorID != properties.vendorID || header.deviceID != properties.deviceID ||
        memcmp(header.pipelineCacheUUID, properties.pipelineCacheUUID, VK_UUID_SIZE))
        goto invalid;
    *size = (size_t)length;
    goto done;
invalid:
    free(data);
    data = NULL;
done:
    fclose(file);
    return data;
}

int port_vk_pipeline_cache_init(PortVkCore *core, PortVkPipelineCache *cache, const char *ini_path)
{
    memset(cache, 0, sizeof *cache);
    if (!ini_path || !*ini_path)
        return 0;
    const char *slash = strrchr(ini_path, '/');
    const char *backslash = strrchr(ini_path, '\\');
    if (!slash || (backslash && backslash > slash))
        slash = backslash;
    size_t prefix = slash ? (size_t)(slash - ini_path + 1) : 0;
    static const char filename[] = "vk_pipeline_cache.bin";
    if (prefix > SIZE_MAX - sizeof filename)
        return 0;
    cache->path = malloc(prefix + sizeof filename);
    if (!cache->path)
        return 0;
    memcpy(cache->path, ini_path, prefix);
    memcpy(cache->path + prefix, filename, sizeof filename);
    size_t size;
    void *data = read_cache(core, cache->path, &size);
    VkPipelineCacheCreateInfo info = { .sType = VK_STRUCTURE_TYPE_PIPELINE_CACHE_CREATE_INFO,
        .initialDataSize = size, .pInitialData = data };
    VkResult result = vkCreatePipelineCache(core->device, &info, NULL, &cache->handle);
    free(data);
    if (result != VK_SUCCESS && size) {
        VK_CHECK(result);
        port_log("vulkan: retrying without pipeline cache data\n");
        info.initialDataSize = 0;
        info.pInitialData = NULL;
        result = vkCreatePipelineCache(core->device, &info, NULL, &cache->handle);
    }
    if (!VK_CHECK(result)) {
        free(cache->path);
        memset(cache, 0, sizeof *cache);
        return 0;
    }
    return 1;
}

int port_vk_pipeline_cache_save(PortVkCore *core, PortVkPipelineCache *cache)
{
    if (!cache->handle || !cache->path)
        return 0;
    size_t size = 0;
    if (!VK_CHECK(vkGetPipelineCacheData(core->device, cache->handle, &size, NULL)))
        return 0;
    if (!size)
        return 0;
    void *data = malloc(size);
    if (!data)
        return 0;
    if (!VK_CHECK(vkGetPipelineCacheData(core->device, cache->handle, &size, data))) {
        free(data);
        return 0;
    }
    FILE *file = fopen(cache->path, "wb");
    int ok = 0;
    if (file) {
        ok = fwrite(data, 1, size, file) == size;
        if (fclose(file) != 0)
            ok = 0;
    }
    if (!ok)
        port_log("vulkan: cannot save pipeline cache %s\n", cache->path);
    free(data);
    return ok;
}

void port_vk_pipeline_cache_destroy(PortVkCore *core, PortVkPipelineCache *cache)
{
    if (cache->handle)
        vkDestroyPipelineCache(core->device, cache->handle, NULL);
    free(cache->path);
    memset(cache, 0, sizeof *cache);
}
