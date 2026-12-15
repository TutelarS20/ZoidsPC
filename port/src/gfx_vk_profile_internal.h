#ifndef ZOIDS_GFX_VK_PROFILE_INTERNAL_H
#define ZOIDS_GFX_VK_PROFILE_INTERNAL_H

#include "gfx_gpu.h"
#include "vk/vk_internal.h"

struct GfxTexture {
    PortVkDeferred retirement; /* frame queue frees this wrapper after destruction */
    PortVkImage image;
    VkImageLayout layout;
    VkImageAspectFlags aspect;
    unsigned layer_count;
    VkImageView face[6];
};
struct GfxPipeline {
    PortVkDeferred retirement;
    VkPipeline handle;
    PortVkPipelineLayout layout;
    uint32_t counts[4];
    VkPrimitiveTopology topology;
};
typedef struct Staging {
    PortVkBuffer buffer;
    SDL_AtomicInt refs;
} Staging;
struct GfxFence {
    VkFence handle;
    SDL_AtomicInt held;
};
typedef struct ImageUse {
    GfxTexture *texture;
    VkImageLayout first, last;
} ImageUse;
typedef struct UniformPool {
    VkDescriptorPool handle;
    unsigned used;
    struct UniformPool *next;
} UniformPool;
enum { PROF_WORLD = 2, PROF_OVERLAY = 8, PROF_PASSES = 20 };

typedef struct ProfileDraws {
    uint64_t draws, triangles, binds, blended_draws, effect_draws, effect_triangles;
} ProfileDraws;

enum { COPY_EFB, COPY_RESOLVE, COPY_HUDLESS, COPY_PRESENT, COPY_DEPTH, COPY_VELOCITY, COPY_COUNT };
typedef struct ProfileCopy {
    uint64_t count, bytes, blits;
    unsigned sw, sh, dw, dh;
} ProfileCopy;

typedef struct ProfileCounters {
    ProfileDraws draw[2]; /* world, then GX overlay */
    uint64_t fragments[2], fragment_samples[2], world_replays;
    uint64_t texture_uploads, texture_bytes, buffer_bytes, readback_bytes, image_copy_bytes;
    uint64_t pipelines, pipeline_ns;
    ProfileCopy copies[COPY_COUNT];
} ProfileCounters;

struct GfxCmd {
    PortVkCore *core;
    VkCommandPool pool;
    VkCommandBuffer command, preamble;
    GfxFence fence;
    VkSemaphore acquire, finished;
    bool recording, pending, failed;
    bool rendering;
    VkRenderingInfo render;
    VkRenderingAttachmentInfo color[8], depth, stencil;
    GfxTexture *color_target[8], *depth_target;
    GfxPipeline *pipeline;
    VkDescriptorImageInfo sampled[16];
    PortVkFrame uploads;
    VkDeviceSize uniform_alignment;
    VkDescriptorBufferInfo uniforms[2][4]; /* SDL GPU uniform slots per stage */
    VkPipelineLayout uniform_layout[2];
    VkDescriptorBufferInfo bound_uniforms[2][4];
    VkQueryPool prof_queries, prof_fragments;
    uint32_t fragment_mask;
    ProfileCounters counters;
    bool prof_blended, prof_effect;
    uint32_t prof_mask;
    int prof_open;
    uint32_t prof_name;

    unsigned char bound_uniform_valid[2];
    UniformPool *pools, *current_pool;
    Staging **used;
    size_t count, capacity;
    ImageUse *images;
    size_t image_count, image_capacity;
    struct GfxCmd *thread_next, *all_next;
};

int prof_name_id(const char *name);
void prof_collect(GfxCmd *c);
int prof_draw_scope(const GfxCmd *c);
void vk_prof_begin(GfxCmd *c,const char *name);
void vk_prof_end(GfxCmd *c);
void profile_report(PortVkCore *core);
uint64_t profile_image_bytes(const GfxTexture *t, unsigned w, unsigned h);
void profile_reset(void);
void profile_create_queries(PortVkCore *core, GfxCmd *c);
void profile_merge(PortVkCore *core, GfxCmd *c);
void profile_copy(GfxCmd *cmd, unsigned slot, GfxTexture *dst,
                         unsigned sw, unsigned sh, unsigned dw, unsigned dh, bool blit);
void profile_pipeline(PortVkCore *core, Uint64 start_ns);
void vk_classify_draw(GfxPass *p, bool blended, bool effect);
void profile_draw(GfxCmd *c, unsigned n, unsigned instances);

#endif
