#include "gfx_pipeline_internal.h"
#include "gfx_device_internal.h"
#include "gfx_draw_internal.h"
#include "gfx_replay_internal.h"

#include <stdlib.h>
#include <string.h>
#include "config_file.h"

/* ---- pipelines --------------------------------------------------------------------------- */
typedef struct Pipe {
    unsigned key;
    GfxPipeline *p;
} Pipe;
static Pipe pipes[1024];
int npipes;

/* ---- specialized TEV pipelines (ZOIDS_TEV_SPEC=1) --------------------------------------- */
#define TEV_SPEC_CACHE_CAP 512
typedef struct TevSpecPipe {
    unsigned hash, key;
    unsigned v[TEV_SPEC_COUNT];
    GfxPipeline *p;
    unsigned char used;
} TevSpecPipe;
static TevSpecPipe tev_spec_cache[TEV_SPEC_CACHE_CAP];
static unsigned tev_spec_cache_count;
int tev_spec_enabled;
unsigned tev_spec_created;
double tev_spec_create_ms_total, tev_spec_create_ms_max;
unsigned long long tev_spec_batches, tev_general_batches;

/* Cache keyed by (pipeline key, baked TEV signature). A NULL result falls back to
   the normal pipeline, either because the cache is full or creation failed. */
static unsigned tev_spec_hash(unsigned key, const unsigned *v)
{
    unsigned h = 2166136261u ^ key;
    for (unsigned i = 0; i < TEV_SPEC_COUNT; ++i) {
        h ^= v[i];
        h *= 16777619u;
    }
    return h;
}

static GfxBlendFactor blend_factor(unsigned f, int is_dst)
{
    switch (f) {
    case 0: return SDL_GPU_BLENDFACTOR_ZERO;
    case 1: return SDL_GPU_BLENDFACTOR_ONE;
    case 2: return is_dst ? SDL_GPU_BLENDFACTOR_SRC_COLOR : SDL_GPU_BLENDFACTOR_DST_COLOR;
    case 3: return is_dst ? SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_COLOR : SDL_GPU_BLENDFACTOR_ONE_MINUS_DST_COLOR;
    case 4: return SDL_GPU_BLENDFACTOR_SRC_ALPHA;
    case 5: return SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
    case 6: return SDL_GPU_BLENDFACTOR_DST_ALPHA;
    default: return SDL_GPU_BLENDFACTOR_ONE_MINUS_DST_ALPHA;
    }
}

static GfxPipeline *build_pipeline(unsigned key, const GfxSpecializationConstant *spec,
                                   unsigned spec_count)
{
    int raw = (key >> 19) & 1, shadow = (key >> 23) & 1;
    int depth_only = (key >> 24) & 1;
    int mrt = (key >> 21) & 1, velocity_write = (key >> 22) & 1;
    int half_particle = (key >> 29) & 1;
    unsigned cls = key & 3, cull = (key >> 2) & 3, zt = (key >> 4) & 1, zf = (key >> 5) & 7, zw = (key >> 8) & 1;
    unsigned bm = (key >> 9) & 3, src = (key >> 11) & 7, dst = (key >> 14) & 7;
    unsigned cu = (key >> 17) & 1, au = (key >> 18) & 1;

    GfxVertexBufferDescription vb[2] = {{0, sizeof(PortGfxVertex), SDL_GPU_VERTEXINPUTRATE_VERTEX, 0},
                                            {1, 16, SDL_GPU_VERTEXINPUTRATE_VERTEX, 0}}; /* previous positions */
    GfxVertexAttribute attrs[8 + PORT_GFX_TEX_COORDS] = {
        {0, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4, offsetof(PortGfxVertex, pos)},
        {1, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3, offsetof(PortGfxVertex, nrm)},
        {2, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT, offsetof(PortGfxVertex, flags)},
        {3, 0, SDL_GPU_VERTEXELEMENTFORMAT_UBYTE4_NORM, offsetof(PortGfxVertex, color[0])},
        {4, 0, SDL_GPU_VERTEXELEMENTFORMAT_UBYTE4_NORM, offsetof(PortGfxVertex, color[1])},
        {5, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT, offsetof(PortGfxVertex, eye_z)},
    };
    for (unsigned i = 0; i < PORT_GFX_TEX_COORDS; i++)
        attrs[6 + i] = (GfxVertexAttribute){6 + i, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3,
                                                (Uint32)(offsetof(PortGfxVertex, tc) + i * sizeof(float[3]))};
    attrs[6 + PORT_GFX_TEX_COORDS] = (GfxVertexAttribute){6 + PORT_GFX_TEX_COORDS, 1, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4, 0};
    attrs[7 + PORT_GFX_TEX_COORDS] = (GfxVertexAttribute){15, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3, offsetof(PortGfxVertex, paint_coord)};
    GfxVertexBufferDescription raw_vb = {0, sizeof(PortGfxGpuVertex), SDL_GPU_VERTEXINPUTRATE_VERTEX, 0};
    GfxVertexAttribute raw_attrs[] = {
        {0, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4, offsetof(PortGfxGpuVertex, pos)},
        {1, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4, offsetof(PortGfxGpuVertex, nrm)},
        {2, 0, SDL_GPU_VERTEXELEMENTFORMAT_UINT2, offsetof(PortGfxGpuVertex, color)},
        {3, 0, SDL_GPU_VERTEXELEMENTFORMAT_UINT2, offsetof(PortGfxGpuVertex, texmtx)},
        {4, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4, offsetof(PortGfxGpuVertex, uv01)},
        {5, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4, offsetof(PortGfxGpuVertex, uv23)},
        {6, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4, offsetof(PortGfxGpuVertex, uv45)},
        {7, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4, offsetof(PortGfxGpuVertex, uv67)}
    };
    GfxColorTargetDescription ct = {0};
    ct.format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
    ct.blend_state.enable_color_write_mask = true;
    ct.blend_state.color_write_mask = (cu ? SDL_GPU_COLORCOMPONENT_R | SDL_GPU_COLORCOMPONENT_G | SDL_GPU_COLORCOMPONENT_B : 0) |
                                      (au ? SDL_GPU_COLORCOMPONENT_A : 0);
    if (!debug_view && (bm == 1 || bm == 3)) { /* GX_BM_BLEND, GX_BM_SUBTRACT (dst - src, factors ignored) */
        ct.blend_state.enable_blend = true;
        ct.blend_state.src_color_blendfactor = bm == 3 ? SDL_GPU_BLENDFACTOR_ONE : blend_factor(src, 0);
        ct.blend_state.dst_color_blendfactor = bm == 3 ? SDL_GPU_BLENDFACTOR_ONE : blend_factor(dst, 1);
        ct.blend_state.color_blend_op = bm == 3 ? SDL_GPU_BLENDOP_REVERSE_SUBTRACT : SDL_GPU_BLENDOP_ADD;
        ct.blend_state.src_alpha_blendfactor = ct.blend_state.src_color_blendfactor;
        ct.blend_state.dst_alpha_blendfactor = ct.blend_state.dst_color_blendfactor;
        ct.blend_state.alpha_blend_op = ct.blend_state.color_blend_op;
    }
    if (key & (1u << 28)) {
        /* Keep GX color blending, but accumulate coverage into the portrait
           alpha channel so its transparent clear survives ImGui composition. */
        ct.blend_state.src_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE;
        ct.blend_state.dst_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
        ct.blend_state.alpha_blend_op = SDL_GPU_BLENDOP_ADD;
    }
    if (half_particle) {
        /* Premultiplied particle target: RGB is SRC_ALPHA-blended and A accumulates opacity. */
        ct.blend_state.enable_color_write_mask = true;
        ct.blend_state.color_write_mask = SDL_GPU_COLORCOMPONENT_R | SDL_GPU_COLORCOMPONENT_G |
                                          SDL_GPU_COLORCOMPONENT_B | SDL_GPU_COLORCOMPONENT_A;
        ct.blend_state.enable_blend = true;
        ct.blend_state.src_color_blendfactor = SDL_GPU_BLENDFACTOR_SRC_ALPHA;
        ct.blend_state.dst_color_blendfactor = dst == 1 ? SDL_GPU_BLENDFACTOR_ONE :
                                                          SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
        ct.blend_state.color_blend_op = SDL_GPU_BLENDOP_ADD;
        ct.blend_state.src_alpha_blendfactor = dst == 1 ? SDL_GPU_BLENDFACTOR_ZERO :
                                                          SDL_GPU_BLENDFACTOR_ONE;
        ct.blend_state.dst_alpha_blendfactor = dst == 1 ? SDL_GPU_BLENDFACTOR_ONE :
                                                          SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
        ct.blend_state.alpha_blend_op = SDL_GPU_BLENDOP_ADD;
    }
    GfxColorTargetDescription targets[4] = {ct};
    if (half_particle) {
        /* Second half-res target, written by geom.frag in place of the velocity
           output (the half pass has no velocity target): R = summed particle
           coverage alpha, G = summed alpha * log-coded view distance. Both are
           summed with ONE/ONE, so the R:G ratio is the alpha-weighted mean
           distance and no source alpha (undefined for a vec2 output) is needed.
           particle_composite.frag folds it into the full-res coverage target so
           half-res particle runs are fogged at their own distance too. */
        targets[1].format = SDL_GPU_TEXTUREFORMAT_R16G16_FLOAT;
        targets[1].blend_state.enable_color_write_mask = true;
        targets[1].blend_state.color_write_mask = SDL_GPU_COLORCOMPONENT_R | SDL_GPU_COLORCOMPONENT_G;
        targets[1].blend_state.enable_blend = true;
        targets[1].blend_state.src_color_blendfactor = SDL_GPU_BLENDFACTOR_ONE;
        targets[1].blend_state.dst_color_blendfactor = SDL_GPU_BLENDFACTOR_ONE;
        targets[1].blend_state.color_blend_op = SDL_GPU_BLENDOP_ADD;
        targets[1].blend_state.src_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ZERO;
        targets[1].blend_state.dst_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ZERO;
        targets[1].blend_state.alpha_blend_op = SDL_GPU_BLENDOP_ADD;
    }
    if (mrt) {
        /* Track the visible effect color with the same depth test, draw order and
           GX blend as the scene. Ordinary surfaces write zero effect color. */
        targets[3] = ct;
        if (key & (1u << 30)) /* flat profiling shader has no effect output */
            targets[3].blend_state.color_write_mask = 0;
        targets[1].format = SDL_GPU_TEXTUREFORMAT_R16G16_FLOAT;
        targets[1].blend_state.enable_color_write_mask = true;
        targets[1].blend_state.color_write_mask = velocity_write ?
            SDL_GPU_COLORCOMPONENT_R | SDL_GPU_COLORCOMPONENT_G : 0;
        /* Coverage follows the same scissor/depth/discard as scene color.
           Opaque replacement resets it; overlays accumulate a + (1-a)*old.
           No-color-write draws (depth prepasses) must leave it untouched.
           G/B carry the particle fog distance/coverage (see geom.frag), blended
           exactly like R so their ratio survives any mix of particles and
           non-particle overlays. */
        targets[2].format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
        targets[2].blend_state.enable_color_write_mask = true;
        targets[2].blend_state.color_write_mask = cu ?
            SDL_GPU_COLORCOMPONENT_R | SDL_GPU_COLORCOMPONENT_G | SDL_GPU_COLORCOMPONENT_B : 0;
        /* Alpha stores the emissive mask only for the opt-in glow. Opaque draws
           replace it; blended draws composite. Off keeps the old coverage path. */
        if (key & (1u << 31))
            targets[2].blend_state.color_write_mask |= SDL_GPU_COLORCOMPONENT_A;
        targets[2].blend_state.enable_blend = true;
        targets[2].blend_state.src_color_blendfactor = (key & (1u << 27)) ?
            ((bm == 1 || bm == 3) ? SDL_GPU_BLENDFACTOR_SRC_ALPHA : SDL_GPU_BLENDFACTOR_ONE) :
            SDL_GPU_BLENDFACTOR_ZERO;
        targets[2].blend_state.dst_color_blendfactor = (key & (1u << 27)) && (bm == 1 || bm == 3) ?
            SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA : SDL_GPU_BLENDFACTOR_ZERO;
        targets[2].blend_state.color_blend_op = SDL_GPU_BLENDOP_ADD;
        /* Alpha is written only for the emissive mask (bit 31); with the glow
           off the alpha write mask is clear, but SDL still validates the blend
           factors, so keep them at a defined replace value instead of the
           zero-initialized invalid enum. */
        targets[2].blend_state.src_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE;
        targets[2].blend_state.dst_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ZERO;
        if (key & (1u << 31)) {
            targets[2].blend_state.src_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE;
            targets[2].blend_state.dst_alpha_blendfactor = (key & (1u << 27))
                ? SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA : SDL_GPU_BLENDFACTOR_ZERO;
        }
        targets[2].blend_state.alpha_blend_op = SDL_GPU_BLENDOP_ADD;
    }

    GfxPipelineInfo ci = {0};
    ci.vertex_shader = (SDL_GPUShader *)(raw ? raw_vs : vs);
    ci.fragment_shader = (SDL_GPUShader *)((key & (1u << 26)) ? paint_fs : fs);
#ifdef ENABLE_DEBUG_MENU
    if (key & (1u << 30))
        ci.fragment_shader = (SDL_GPUShader *)profile_flat_fs;
#endif
    ci.vertex_input_state.vertex_buffer_descriptions = raw ? &raw_vb : vb;
    ci.vertex_input_state.num_vertex_buffers = raw ? 1 : 2;
    ci.vertex_input_state.vertex_attributes = raw ? raw_attrs : attrs;
    ci.vertex_input_state.num_vertex_attributes = raw ? SDL_arraysize(raw_attrs) : 8 + PORT_GFX_TEX_COORDS;
    if (depth_only) {
        ci.vertex_shader = (SDL_GPUShader *)(raw ? shadow_raw_vs : shadow_vs);
        ci.fragment_shader = (SDL_GPUShader *)shadow_fs;
        ci.vertex_input_state.num_vertex_buffers = 1;
        ci.vertex_input_state.num_vertex_attributes = 1;
    }
    ci.primitive_type = cls == 0 ? SDL_GPU_PRIMITIVETYPE_TRIANGLELIST
                        : cls == 1 ? SDL_GPU_PRIMITIVETYPE_LINELIST : SDL_GPU_PRIMITIVETYPE_POINTLIST;
#ifdef ENABLE_DEBUG_MENU
    ci.rasterizer_state.fill_mode = (key & (1u << 20)) ? SDL_GPU_FILLMODE_LINE : SDL_GPU_FILLMODE_FILL;
#else
    ci.rasterizer_state.fill_mode = SDL_GPU_FILLMODE_FILL;
#endif
    ci.rasterizer_state.cull_mode = cull == 1 ? SDL_GPU_CULLMODE_FRONT : cull == 2 ? SDL_GPU_CULLMODE_BACK : SDL_GPU_CULLMODE_NONE;
    /* GX fronts are clockwise; the cube's clip-X reflection reverses them. */
    ci.rasterizer_state.front_face = key & (1u << 25) ?
        SDL_GPU_FRONTFACE_COUNTER_CLOCKWISE : SDL_GPU_FRONTFACE_CLOCKWISE;
    ci.rasterizer_state.enable_depth_clip = true;
    ci.depth_stencil_state.enable_depth_test = zt != 0;
    ci.depth_stencil_state.enable_depth_write = zw != 0;
    ci.depth_stencil_state.compare_op = (SDL_GPUCompareOp)(zf + 1); /* GXCompare NEVER.. ALWAYS */
    ci.target_info.color_target_descriptions = shadow ? NULL : targets;
    ci.target_info.num_color_targets = shadow ? 0 : half_particle ? 2 : mrt ? 4 : 1;
    ci.target_info.depth_stencil_format = shadow ? shadow_depth_format : depth_format;
    ci.target_info.has_depth_stencil_target = true;
    if (shadow) {
        ci.rasterizer_state.cull_mode = SDL_GPU_CULLMODE_NONE;
        /* Shadow casters in front of the light near plane are clamped to depth
           0 instead of clipped (pancaking), so tall casters toward a low sun
           still cast. */
        ci.rasterizer_state.enable_depth_clip = false;
        ci.depth_stencil_state.enable_depth_test = true;
        ci.depth_stencil_state.enable_depth_write = true;
        ci.depth_stencil_state.compare_op = SDL_GPU_COMPAREOP_LESS;
        ci.rasterizer_state.depth_bias_constant_factor = port_config_shadow_bias();
        ci.rasterizer_state.depth_bias_slope_factor = port_config_shadow_slope_bias();
        ci.rasterizer_state.enable_depth_bias = true;
    }

    Uint64 t0 = SDL_GetTicksNS();
    GfxPipeline *p = spec_count ? gfx_gpu_create_pipeline_spec(gpu, &ci, spec, spec_count)
                                : gfx_gpu_create_pipeline(gpu, &ci);
    if (!p) {
        const char *error = SDL_GetError();
        port_log("gfx: pipeline 0x%X failed: %s\n", key, error && *error ? error : "backend did not provide an error");
    }
    else
        port_log("gfx: pipeline 0x%05X created in %.1f ms\n", key, (SDL_GetTicksNS() - t0) / 1e6);
    return p;
}

GfxPipeline *pipeline(unsigned key)
{
    for (int i = 0; i < npipes; i++)
        if (pipes[i].key == key)
            return pipes[i].p;
    if (npipes == (int)(sizeof pipes / sizeof pipes[0])) {
        /* Startup paint pipelines require extra bindings. Never substitute
           one of them for a regular draw when the cache is exhausted. */
        if (key & ((1u << 23) | (1u << 25))) return NULL;
        for (int i = 0; i < npipes; i++)
            if (!(pipes[i].key & (1u << 26))) return pipes[i].p;
        return NULL;
    }
    GfxPipeline *p = build_pipeline(key, NULL, 0);
    if (!p) return NULL;
    pipes[npipes].key = key;
    pipes[npipes].p = p;
    npipes++;
    return p;
}

void tev_spec_values(const PortGfxTev *t, unsigned *v)
{
    memset(v, 0, TEV_SPEC_COUNT * sizeof *v);
    unsigned ns = t->misc[0] ? t->misc[0] : 1u;
    if (ns > 4u)
        ns = 4u;
    v[TEV_SPEC_ID_ON] = 1u;
    v[TEV_SPEC_ID_NSTAGES] = ns;
    for (unsigned s = 0; s < ns; ++s)
        for (unsigned w = 0; w < 4; ++w)
            v[TEV_SPEC_ID_STAGE0 + s * 4 + w] = t->stage[s][w];
    v[TEV_SPEC_ID_ALPHA_CMP] = t->misc[1] & 255u;
    v[TEV_SPEC_ID_ALPHA_ALWAYS] = port_tev_alpha_always_passes(t->misc[1]) ? 1u : 0u;
    v[TEV_SPEC_ID_MISC_Z] = t->misc[2];
    for (unsigned table = 0; table < 4; ++table) {
        const unsigned *s = t->swap[table];
        v[TEV_SPEC_ID_SWAP0 + table] = (s[0] & 255u) | (s[1] & 255u) << 8 |
                                       (s[2] & 255u) << 16 | (s[3] & 255u) << 24;
    }
}

/* Cache keyed by (pipeline key, baked TEV signature). A NULL result falls back to
   the normal pipeline, either because the cache is full or creation failed. */
GfxPipeline *tev_spec_pipeline(unsigned key, const unsigned *v)
{
    if (tev_spec_cache_count >= TEV_SPEC_CACHE_CAP)
        return NULL;
    unsigned h = tev_spec_hash(key, v);
    unsigned slot = h & (TEV_SPEC_CACHE_CAP - 1);
    TevSpecPipe *free_slot = NULL;
    for (unsigned probe = 0; probe < TEV_SPEC_CACHE_CAP; ++probe) {
        TevSpecPipe *e = &tev_spec_cache[(slot + probe) & (TEV_SPEC_CACHE_CAP - 1)];
        if (!e->used) { free_slot = e; break; }
        if (e->hash == h && e->key == key && !memcmp(e->v, v, sizeof e->v))
            return e->p;
    }
    if (!free_slot || tev_spec_cache_count >= TEV_SPEC_CACHE_CAP)
        return NULL;

    GfxSpecializationConstant consts[TEV_SPEC_COUNT];
    for (unsigned i = 0; i < TEV_SPEC_COUNT; ++i) {
        consts[i].id = i;
        consts[i].value = v[i];
    }
    Uint64 t0 = SDL_GetTicksNS();
    GfxPipeline *p = build_pipeline(key, consts, TEV_SPEC_COUNT);
    double ms = (SDL_GetTicksNS() - t0) / 1e6;
    if (p)
        ++tev_spec_created;
    tev_spec_create_ms_total += ms;
    if (ms > tev_spec_create_ms_max)
        tev_spec_create_ms_max = ms;
    free_slot->hash = h;
    free_slot->key = key;
    free_slot->p = p;
    memcpy(free_slot->v, v, sizeof free_slot->v);
    free_slot->used = 1;
    ++tev_spec_cache_count;
    return p;
}

