/* Add a pass: import or acquire its images, declare one use per image, then
   register a name and recording callback. Attachment uses automatically begin
   dynamic rendering; transfer/present-only callbacks run outside rendering.
   Register in execution order and reset only after this graph's fence signals. */
#include "vk_internal.h"
#include "../port.h"
#include <stdlib.h>
#include <string.h>

#define GRAPH_MAX_COLORS 8

typedef struct GraphPass {
    struct GraphPass *next;
    char *name;
    PortVkGraphCallback callback;
    void *user;
    PortVkGraphUse *uses;
    uint32_t count;
} GraphPass;

struct PortVkGraphImage {
    struct PortVkGraphImage *next;
    PortVkGraph *owner;
    PortVkGraphImageDesc desc;
    PortVkImage owned;
    VkImage image;
    VkImageView view;
    PortVkGraphState state;
    PortVkGraphState *external;
    int active;
};

struct PortVkGraph {
    PortVkCore *core;
    PortVkGraphImage *images;
    GraphPass *first, *last;
    int executed;
};

static int valid_desc(const PortVkGraphImageDesc *d)
{
    return d && d->extent.width && d->extent.height && d->format != VK_FORMAT_UNDEFINED &&
        d->mip_levels && d->usage && d->aspect &&
        !(d->aspect & ~(VK_IMAGE_ASPECT_COLOR_BIT | VK_IMAGE_ASPECT_DEPTH_BIT |
                        VK_IMAGE_ASPECT_STENCIL_BIT)) &&
        !((d->aspect & VK_IMAGE_ASPECT_COLOR_BIT) &&
          (d->aspect & (VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT)));
}

static int same_desc(const PortVkGraphImageDesc *a, const PortVkGraphImageDesc *b)
{
    return a->extent.width == b->extent.width && a->extent.height == b->extent.height &&
        a->format == b->format && a->mip_levels == b->mip_levels &&
        a->usage == b->usage && a->aspect == b->aspect;
}

PortVkGraph *port_vk_graph_create(PortVkCore *core)
{
    if (!core || !core->device || !core->allocator)
        return NULL;
    PortVkGraph *graph = calloc(1, sizeof *graph);
    if (graph)
        graph->core = core;
    return graph;
}

void port_vk_graph_reset(PortVkGraph *graph)
{
    if (!graph)
        return;
    while (graph->first) {
        GraphPass *pass = graph->first;
        graph->first = pass->next;
        free(pass->name);
        free(pass->uses);
        free(pass);
    }
    graph->last = NULL;
    PortVkGraphImage **link = &graph->images;
    while (*link) {
        PortVkGraphImage *image = *link;
        if (!image->owned.handle) {
            *link = image->next;
            free(image);
        } else {
            image->active = 0;
            link = &image->next;
        }
    }
    graph->executed = 0;
}

void port_vk_graph_destroy(PortVkGraph *graph)
{
    if (!graph)
        return;
    port_vk_graph_reset(graph);
    while (graph->images) {
        PortVkGraphImage *image = graph->images;
        graph->images = image->next;
        port_vk_image_destroy(graph->core, &image->owned);
        free(image);
    }
    free(graph);
}

PortVkGraphImage *port_vk_graph_import(PortVkGraph *graph, VkImage image, VkImageView view,
                                      const PortVkGraphImageDesc *desc, PortVkGraphState *state)
{
    if (!graph || graph->executed || !image || !valid_desc(desc) || !state)
        return NULL;
    for (PortVkGraphImage *p = graph->images; p; p = p->next)
        if (p->active && p->image == image)
            return NULL;
    PortVkGraphImage *entry = calloc(1, sizeof *entry);
    if (!entry)
        return NULL;
    entry->owner = graph;
    entry->desc = *desc;
    entry->image = image;
    entry->view = view;
    entry->external = state;
    entry->active = 1;
    entry->next = graph->images;
    graph->images = entry;
    return entry;
}

PortVkGraphImage *port_vk_graph_transient(PortVkGraph *graph, const PortVkGraphImageDesc *desc)
{
    if (!graph || graph->executed || !valid_desc(desc))
        return NULL;
    for (PortVkGraphImage *p = graph->images; p; p = p->next)
        if (p->owned.handle && !p->active && same_desc(&p->desc, desc)) {
            p->active = 1;
            return p;
        }
    PortVkGraphImage *entry = calloc(1, sizeof *entry);
    if (!entry)
        return NULL;
    if (!port_vk_image_create(graph->core, desc->extent, desc->format, desc->mip_levels,
                              desc->usage, desc->aspect, &entry->owned)) {
        free(entry);
        return NULL;
    }
    entry->owner = graph;
    entry->desc = *desc;
    entry->image = entry->owned.handle;
    entry->view = entry->owned.view;
    entry->state.layout = VK_IMAGE_LAYOUT_UNDEFINED;
    entry->active = 1;
    entry->next = graph->images;
    graph->images = entry;
    return entry;
}

VkImage port_vk_graph_image(const PortVkGraphImage *image)
{
    return image && image->active ? image->image : VK_NULL_HANDLE;
}

VkImageView port_vk_graph_view(const PortVkGraphImage *image)
{
    return image && image->active ? image->view : VK_NULL_HANDLE;
}

int port_vk_graph_add_pass(PortVkGraph *graph, const char *name, PortVkGraphCallback callback,
                           void *user, const PortVkGraphUse *uses, uint32_t count)
{
    if (!graph || graph->executed || !name || !name[0] || (count && !uses))
        return 0;
    for (uint32_t i = 0; i < count; ++i) {
        if (!uses[i].image || uses[i].image->owner != graph || !uses[i].image->active ||
            uses[i].usage < PORT_VK_GRAPH_COLOR || uses[i].usage > PORT_VK_GRAPH_PRESENT)
            return 0;
        for (uint32_t j = 0; j < i; ++j)
            if (uses[i].image == uses[j].image)
                return 0;
    }
    GraphPass *pass = calloc(1, sizeof *pass);
    if (!pass)
        return 0;
    size_t len = strlen(name) + 1;
    pass->name = malloc(len);
    pass->uses = count ? malloc((size_t)count * sizeof *uses) : NULL;
    if (!pass->name || (count && !pass->uses)) {
        free(pass->name);
        free(pass->uses);
        free(pass);
        return 0;
    }
    memcpy(pass->name, name, len);
    if (count)
        memcpy(pass->uses, uses, (size_t)count * sizeof *uses);
    pass->count = count;
    pass->callback = callback;
    pass->user = user;
    if (graph->last)
        graph->last->next = pass;
    else
        graph->first = pass;
    graph->last = pass;
    return 1;
}

static PortVkGraphState usage_state(PortVkGraphUsage usage)
{
    switch (usage) {
    case PORT_VK_GRAPH_COLOR:
        return (PortVkGraphState){ VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
            VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
            VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT };
    case PORT_VK_GRAPH_DEPTH:
        return (PortVkGraphState){ VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL,
            VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT,
            VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT };
    case PORT_VK_GRAPH_SAMPLED:
        return (PortVkGraphState){ VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
            VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT };
    case PORT_VK_GRAPH_TRANSFER_SRC:
        return (PortVkGraphState){ VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
            VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_READ_BIT };
    case PORT_VK_GRAPH_TRANSFER_DST:
        return (PortVkGraphState){ VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
            VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT };
    default:
        return (PortVkGraphState){ VK_IMAGE_LAYOUT_PRESENT_SRC_KHR, VK_PIPELINE_STAGE_2_NONE, 0 };
    }
}

static int validate_pass(const GraphPass *pass)
{
    uint32_t colors = 0, depths = 0;
    VkExtent2D extent = { 0, 0 };
    for (uint32_t i = 0; i < pass->count; ++i) {
        const PortVkGraphUse *use = &pass->uses[i];
        const PortVkGraphImage *image = use->image;
        VkImageUsageFlags required = 0;
        switch (use->usage) {
        case PORT_VK_GRAPH_COLOR: required = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT; break;
        case PORT_VK_GRAPH_DEPTH: required = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT; break;
        case PORT_VK_GRAPH_SAMPLED: required = VK_IMAGE_USAGE_SAMPLED_BIT; break;
        case PORT_VK_GRAPH_TRANSFER_SRC: required = VK_IMAGE_USAGE_TRANSFER_SRC_BIT; break;
        case PORT_VK_GRAPH_TRANSFER_DST: required = VK_IMAGE_USAGE_TRANSFER_DST_BIT; break;
        case PORT_VK_GRAPH_PRESENT: break;
        }
        if ((image->desc.usage & required) != required)
            return 0;
        if (use->usage == PORT_VK_GRAPH_PRESENT && image->owned.handle)
            return 0;
        if (use->usage != PORT_VK_GRAPH_COLOR && use->usage != PORT_VK_GRAPH_DEPTH)
            continue;
        if (!image->view || image->desc.mip_levels != 1 ||
            (use->usage == PORT_VK_GRAPH_COLOR && (!(image->desc.aspect & VK_IMAGE_ASPECT_COLOR_BIT) || ++colors > GRAPH_MAX_COLORS)) ||
            (use->usage == PORT_VK_GRAPH_DEPTH && (!(image->desc.aspect & VK_IMAGE_ASPECT_DEPTH_BIT) || ++depths > 1)))
            return 0;
        if (!extent.width)
            extent = image->desc.extent;
        else if (extent.width != image->desc.extent.width || extent.height != image->desc.extent.height)
            return 0;
    }
    return 1;
}

int port_vk_graph_execute(PortVkGraph *graph, VkCommandBuffer command)
{
    if (!graph || graph->executed || !command)
        return 0;
    for (GraphPass *p = graph->first; p; p = p->next)
        if (!validate_pass(p)) {
            port_log("vulkan: invalid graph pass '%s'\n", p->name);
            return 0;
        }
    graph->executed = 1;
    for (GraphPass *p = graph->first; p; p = p->next) {
        VkRenderingAttachmentInfo colors[GRAPH_MAX_COLORS];
        VkRenderingAttachmentInfo depth = { 0 };
        uint32_t color_count = 0;
        VkExtent2D extent = { 0, 0 };
        int has_depth = 0, has_stencil = 0;
        for (uint32_t i = 0; i < p->count; ++i) {
            PortVkGraphUse *use = &p->uses[i];
            PortVkGraphImage *image = use->image;
            PortVkGraphState *old = image->external ? image->external : &image->state;
            PortVkGraphState next = usage_state(use->usage);
            VkImageMemoryBarrier2 barrier = {
                .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2,
                .srcStageMask = old->stage, .srcAccessMask = old->access,
                .dstStageMask = next.stage, .dstAccessMask = next.access,
                .oldLayout = old->layout, .newLayout = next.layout,
                .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
                .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
                .image = image->image,
                .subresourceRange = { image->desc.aspect, 0, image->desc.mip_levels, 0, 1 }
            };
            VkDependencyInfo dependency = { .sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO,
                .imageMemoryBarrierCount = 1, .pImageMemoryBarriers = &barrier };
            vkCmdPipelineBarrier2(command, &dependency);
            *old = next;
            if (use->usage == PORT_VK_GRAPH_COLOR || use->usage == PORT_VK_GRAPH_DEPTH) {
                VkRenderingAttachmentInfo attachment = {
                    .sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
                    .imageView = image->view, .imageLayout = next.layout,
                    .loadOp = use->load_op, .storeOp = use->store_op, .clearValue = use->clear
                };
                extent = image->desc.extent;
                if (use->usage == PORT_VK_GRAPH_COLOR)
                    colors[color_count++] = attachment;
                else {
                    depth = attachment;
                    has_depth = 1;
                    has_stencil = !!(image->desc.aspect & VK_IMAGE_ASPECT_STENCIL_BIT);
                }
            }
        }
        if (color_count || has_depth) {
            VkRenderingInfo rendering = { .sType = VK_STRUCTURE_TYPE_RENDERING_INFO,
                .renderArea = { { 0, 0 }, extent }, .layerCount = 1,
                .colorAttachmentCount = color_count, .pColorAttachments = colors,
                .pDepthAttachment = has_depth ? &depth : NULL,
                .pStencilAttachment = has_stencil ? &depth : NULL };
            vkCmdBeginRendering(command, &rendering);
        }
        if (p->callback)
            p->callback(command, p->user);
        if (color_count || has_depth)
            vkCmdEndRendering(command);
    }
    return 1;
}
