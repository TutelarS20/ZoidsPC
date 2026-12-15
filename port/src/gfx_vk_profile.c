#include "gfx_vk_profile_internal.h"
#include "port.h"
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
#endif

static const char *const prof_names[PROF_PASSES] = {
    "shadow", "env", "world", "gtao", "fog", "clouds", "post", "ui", "overlay",
    "weather", "upscale", "world_copy", "hudless", "fg_prepare", "present_copy",
    "fog_scan", "bloom", "dust_sim", "reactive", "ssgi"
};
static double prof_sum[PROF_PASSES], prof_period;
static ProfileCounters counters_sum;
static SDL_SpinLock counters_lock;
static uint64_t prof_frames;
static int prof_checked, prof_enabled;
int prof_name_id(const char *name)
{
    for (int i=0;i<PROF_PASSES;i++) if (name && !strcmp(name,prof_names[i])) return i;
    return -1;
}
static void prof_init(PortVkCore *core)
{
    if (prof_checked) return;
    prof_checked=1;
    const char *env=getenv("ZOIDS_GPU_PROF");
    if ((!env || strcmp(env,"1")) && !core->profile_counters) return;
    VkPhysicalDeviceProperties p;
    vkGetPhysicalDeviceProperties(core->physical,&p);
    if (!p.limits.timestampComputeAndGraphics || p.limits.timestampPeriod <= 0.0f) return;
    prof_period=p.limits.timestampPeriod;
    prof_enabled=1;
}
void prof_collect(GfxCmd *c)
{
    if (c->fragment_mask) {
        for (unsigned i = 0; i < 2; ++i) {
            uint64_t data[2];
            if ((c->fragment_mask & (1u << i)) &&
                vkGetQueryPoolResults(c->core->device, c->prof_fragments, i, 1,
                    sizeof data, data, sizeof data,
                    VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WITH_AVAILABILITY_BIT) == VK_SUCCESS && data[1]) {
                SDL_LockSpinlock(&counters_lock);
                counters_sum.fragments[i] += data[0];
                ++counters_sum.fragment_samples[i];
                SDL_UnlockSpinlock(&counters_lock);
            }
        }
    }
    if (!c->prof_queries || !c->prof_mask) return;
    uint64_t data[4];
    int any=0;
    for (int i=0;i<PROF_PASSES;i++) if (c->prof_mask&(1u<<i)) {
        if (vkGetQueryPoolResults(c->core->device,c->prof_queries,(uint32_t)i*2,2,sizeof data,data,
            sizeof(uint64_t)*2,VK_QUERY_RESULT_64_BIT|VK_QUERY_RESULT_WITH_AVAILABILITY_BIT)!=VK_SUCCESS ||
            !data[1] || !data[3]) continue;
        prof_sum[i] += (double)(data[2]-data[0])*prof_period/1.0e6;
        any=1;
    }
    if (!any) return;
    prof_frames++;
    if (prof_frames >= 120) {
        char stages[512];
        size_t used = 0;
        double total = 0.0;
        for (int i = 0; i < PROF_PASSES; ++i) {
            const double average = prof_sum[i] / prof_frames;
            const int length = SDL_snprintf(stages + used, sizeof stages - used, "%s=%.2fms ",
                                            prof_names[i], average);
            if (length < 0 || (size_t)length >= sizeof stages - used)
                break;
            used += (size_t)length;
            total += average;
        }
        SDL_Log("gpu-prof: %stotal=%.2fms", stages, total);
        memset(prof_sum,0,sizeof prof_sum); prof_frames=0;
    }
}
int prof_draw_scope(const GfxCmd *c)
{
    if (!c->core->profile_counters || !c->prof_open)
        return -1;
    if (c->prof_name == PROF_WORLD)
        return 0;
    return c->prof_name == PROF_OVERLAY ? 1 : -1;
}

void vk_prof_begin(GfxCmd *c,const char *name)
{
    if (!c || c->rendering || c->prof_open || (!c->prof_queries && !c->core->profile_counters)) return;
    int id=prof_name_id(name);
    if (id<0 || (c->prof_mask&(1u<<id))) return;
    c->prof_name=(uint32_t)id; c->prof_open=1;
    if (c->prof_queries)
        vkCmdWriteTimestamp2(c->command,VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT,c->prof_queries,(uint32_t)id*2);
    int scope = prof_draw_scope(c);
    if (scope >= 0 && c->prof_fragments)
        vkCmdBeginQuery(c->command, c->prof_fragments, (uint32_t)scope, 0);
    if (scope == 0)
        ++c->counters.world_replays;
}
void vk_prof_end(GfxCmd *c)
{
    if (!c || !c->prof_open || c->rendering) return;
    uint32_t id=c->prof_name;
    int scope = prof_draw_scope(c);
    if (scope >= 0 && c->prof_fragments) {
        vkCmdEndQuery(c->command, c->prof_fragments, (uint32_t)scope);
        c->fragment_mask |= 1u << scope;
    }
    if (c->prof_queries)
        vkCmdWriteTimestamp2(c->command,VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT,c->prof_queries,id*2+1);
    c->prof_mask|=1u<<id; c->prof_open=0;
}

#ifdef _WIN32
static HMODULE profile_nvml;
static void *profile_nvml_device;
static int (*profile_nvml_clock)(void *, int, unsigned *);
static int (*profile_nvml_shutdown)(void);
static bool profile_nvml_ready;

static void profile_clock_close(void)
{
    if (profile_nvml_ready)
        profile_nvml_shutdown();
    if (profile_nvml)
        FreeLibrary(profile_nvml);
    profile_nvml = NULL;
    profile_nvml_ready = false;
    profile_nvml_device = NULL;
}

static void profile_clock_open(PortVkCore *core)
{
    VkPhysicalDeviceIDProperties id = { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ID_PROPERTIES };
    VkPhysicalDeviceProperties2 props = { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2, .pNext = &id };
    vkGetPhysicalDeviceProperties2(core->physical, &props);
    if (props.properties.vendorID != 0x10de)
        return;
    profile_nvml = LoadLibraryExW(L"nvml.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!profile_nvml)
        return;
    int (*init)(void) = (void *)GetProcAddress(profile_nvml, "nvmlInit_v2");
    int (*get_device)(const char *, void **) = (void *)GetProcAddress(profile_nvml, "nvmlDeviceGetHandleByUUID");
    profile_nvml_clock = (void *)GetProcAddress(profile_nvml, "nvmlDeviceGetClockInfo");
    profile_nvml_shutdown = (void *)GetProcAddress(profile_nvml, "nvmlShutdown");
    if (!init || !get_device || !profile_nvml_clock || !profile_nvml_shutdown || init() != 0) {
        profile_clock_close();
        return;
    }
    profile_nvml_ready = true;
    const uint8_t *b = id.deviceUUID;
    char uuid[41];
    SDL_snprintf(uuid, sizeof uuid, "GPU-%02x%02x%02x%02x-%02x%02x-%02x%02x-%02x%02x-%02x%02x%02x%02x%02x%02x",
        b[0], b[1], b[2], b[3], b[4], b[5], b[6], b[7], b[8], b[9], b[10], b[11], b[12], b[13], b[14], b[15]);
    if (get_device(uuid, &profile_nvml_device) != 0)
        profile_clock_close();
}
#endif

static Uint64 counters_start;

void profile_report(PortVkCore *core)
{
    const Uint64 now = SDL_GetTicksNS();
    if (!counters_start) {
        counters_start = now;
#ifdef _WIN32
        profile_clock_open(core);
#endif
        return;
    }
    if (now - counters_start < SDL_NS_PER_SECOND)
        return;
    const double seconds = (double)(now - counters_start) / SDL_NS_PER_SECOND;
    counters_start = now;
    SDL_LockSpinlock(&counters_lock);
    ProfileCounters totals = counters_sum;
    counters_sum = (ProfileCounters){0};
    SDL_UnlockSpinlock(&counters_lock);
    char clock_text[16] = "na";
#ifdef _WIN32
    unsigned mhz;
    /* NVML_CLOCK_GRAPHICS = 0. Match the Vulkan device by UUID. */
    if (profile_nvml_device && !profile_nvml_clock(profile_nvml_device, 0, &mhz))
        SDL_snprintf(clock_text, sizeof clock_text, "%u", mhz);
#endif
    char world_fragments[32] = "na", overlay_fragments[32] = "na";
    if (totals.fragment_samples[0])
        SDL_snprintf(world_fragments, sizeof world_fragments, "%llu",
                     (unsigned long long)totals.fragments[0]);
    if (totals.fragment_samples[1])
        SDL_snprintf(overlay_fragments, sizeof overlay_fragments, "%llu",
                     (unsigned long long)totals.fragments[1]);
    const ProfileDraws *world = &totals.draw[0], *overlay = &totals.draw[1];
    port_log("gpu-counters: window_s=%.3f world_fps=%.1f world_draws=%llu world_triangles=%llu "
             "world_fragments=%s world_fragment_frames=%llu world_binds=%llu blended_draws=%llu "
             "effect_draws=%llu effect_triangles=%llu overlay_draws=%llu overlay_triangles=%llu "
             "overlay_fragments=%s overlay_fragment_frames=%llu overlay_binds=%llu "
             "pipeline_creates=%llu pipeline_create_ms=%.2f texture_uploads=%llu texture_bytes=%llu "
             "buffer_bytes=%llu readback_bytes=%llu image_copy_bytes=%llu gpu_mhz=%s\n",
             seconds, totals.world_replays / seconds,
             (unsigned long long)world->draws, (unsigned long long)world->triangles, world_fragments,
             (unsigned long long)totals.fragment_samples[0], (unsigned long long)world->binds,
             (unsigned long long)world->blended_draws, (unsigned long long)world->effect_draws,
             (unsigned long long)world->effect_triangles, (unsigned long long)overlay->draws,
             (unsigned long long)overlay->triangles, overlay_fragments,
             (unsigned long long)totals.fragment_samples[1], (unsigned long long)overlay->binds,
             (unsigned long long)totals.pipelines, totals.pipeline_ns * 1e-6,
             (unsigned long long)totals.texture_uploads, (unsigned long long)totals.texture_bytes,
             (unsigned long long)totals.buffer_bytes, (unsigned long long)totals.readback_bytes,
             (unsigned long long)totals.image_copy_bytes, clock_text);
    static const char *const names[COPY_COUNT] = {
        "efb", "resolve", "hudless", "present", "depth", "velocity"
    };
    for (unsigned i = 0; i < COPY_COUNT; ++i) {
        const ProfileCopy *copy = &totals.copies[i];
        if (copy->count)
            port_log("gpu-image-copy: name=%s count=%llu bytes=%llu blits=%llu "
                     "src=%ux%u dst=%ux%u\n", names[i], (unsigned long long)copy->count,
                     (unsigned long long)copy->bytes, (unsigned long long)copy->blits,
                     copy->sw, copy->sh, copy->dw, copy->dh);
    }
}

uint64_t profile_image_bytes(const GfxTexture *t, unsigned w, unsigned h)
{
    const uint64_t pixels = (uint64_t)w * h;
    switch (t->image.format) {
    case VK_FORMAT_BC7_UNORM_BLOCK: return (((uint64_t)w + 3) / 4) * (((uint64_t)h + 3) / 4) * 16;
    case VK_FORMAT_R8G8_UNORM: return pixels * 2;
    case VK_FORMAT_R16G16B16A16_SFLOAT: return pixels * 8;
    case VK_FORMAT_B10G11R11_UFLOAT_PACK32: return pixels * 4;
    default: return pixels * 4;
    }
}

void profile_reset(void)
{
#ifdef _WIN32
    profile_clock_close();
#endif
    counters_start = 0;
    counters_sum = (ProfileCounters){0};
    prof_checked = prof_enabled = 0;
    prof_frames = 0;
    memset(prof_sum, 0, sizeof prof_sum);
}

void profile_create_queries(PortVkCore *core, GfxCmd *c)
{
    {
        prof_init(core);
        if (prof_enabled) {
            VkQueryPoolCreateInfo qi={.sType=VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO,
                .queryType=VK_QUERY_TYPE_TIMESTAMP,.queryCount=PROF_PASSES * 2};
            if (!VK_CHECK(vkCreateQueryPool(core->device,&qi,NULL,&c->prof_queries)))
                c->prof_queries=VK_NULL_HANDLE;
        }
        if (core->pipeline_statistics) {
            VkQueryPoolCreateInfo qi = { .sType = VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO,
                .queryType = VK_QUERY_TYPE_PIPELINE_STATISTICS, .queryCount = 2,
                .pipelineStatistics = VK_QUERY_PIPELINE_STATISTIC_FRAGMENT_SHADER_INVOCATIONS_BIT };
            if (!VK_CHECK(vkCreateQueryPool(core->device, &qi, NULL, &c->prof_fragments)))
                c->prof_fragments = VK_NULL_HANDLE;
        }
    }
}

void profile_merge(PortVkCore *core, GfxCmd *c)
{
    if (c->pending && core->profile_counters) {
        SDL_LockSpinlock(&counters_lock);
        for (unsigned i = 0; i < 2; ++i) {
            ProfileDraws *total = &counters_sum.draw[i];
            const ProfileDraws *recorded = &c->counters.draw[i];
            total->draws += recorded->draws;
            total->triangles += recorded->triangles;
            total->binds += recorded->binds;
            total->blended_draws += recorded->blended_draws;
            total->effect_draws += recorded->effect_draws;
            total->effect_triangles += recorded->effect_triangles;
        }
        counters_sum.world_replays += c->counters.world_replays;
        counters_sum.texture_uploads += c->counters.texture_uploads;
        counters_sum.texture_bytes += c->counters.texture_bytes;
        counters_sum.buffer_bytes += c->counters.buffer_bytes;
        counters_sum.readback_bytes += c->counters.readback_bytes;
        counters_sum.image_copy_bytes += c->counters.image_copy_bytes;
        for (unsigned i = 0; i < COPY_COUNT; ++i) {
            ProfileCopy *total = &counters_sum.copies[i];
            const ProfileCopy *copy = &c->counters.copies[i];
            if (!copy->count) continue;
            total->count += copy->count;
            total->bytes += copy->bytes;
            total->blits += copy->blits;
            total->sw = copy->sw;
            total->sh = copy->sh;
            total->dw = copy->dw;
            total->dh = copy->dh;
        }
        SDL_UnlockSpinlock(&counters_lock);
    }
}

void profile_copy(GfxCmd *cmd, unsigned slot, GfxTexture *dst,
                         unsigned sw, unsigned sh, unsigned dw, unsigned dh, bool blit)
{
    if (!cmd->core->profile_counters) return;
    ProfileCopy *copy = &cmd->counters.copies[slot];
    const uint64_t bytes = profile_image_bytes(dst, dw, dh);
    cmd->counters.image_copy_bytes += bytes;
    ++copy->count;
    copy->bytes += bytes;
    copy->blits += blit;
    copy->sw = sw;
    copy->sh = sh;
    copy->dw = dw;
    copy->dh = dh;
}

void profile_pipeline(PortVkCore *core, Uint64 start_ns)
{
    if (core->profile_counters) {
        const Uint64 elapsed = SDL_GetTicksNS() - start_ns;
        SDL_LockSpinlock(&counters_lock);
        ++counters_sum.pipelines;
        counters_sum.pipeline_ns += elapsed;
        SDL_UnlockSpinlock(&counters_lock);
    }
}

void vk_classify_draw(GfxPass *p, bool blended, bool effect)
{
    GfxCmd *c = (GfxCmd *)p;
    c->prof_blended = blended;
    c->prof_effect = effect;
}

void profile_draw(GfxCmd *c, unsigned n, unsigned instances)
{
    const int scope = prof_draw_scope(c);
    if (scope >= 0) {
        uint64_t triangles = 0;
        if (c->pipeline->topology == VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST)
            triangles = n / 3;
        else if (c->pipeline->topology == VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP && n > 2)
            triangles = n - 2;
        triangles *= instances;
        ProfileDraws *draws = &c->counters.draw[scope];
        ++draws->draws;
        draws->triangles += triangles;
        draws->blended_draws += c->prof_blended;
        draws->effect_draws += c->prof_effect;
        if (c->prof_effect)
            draws->effect_triangles += triangles;
    }
    c->prof_blended = c->prof_effect = false;
}

