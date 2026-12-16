/* Textures on SDL_GPU: the GX layer's loaded textures (PortGfxTexDesc, port/game/gx_tex.c)
   become GPU textures and samplers here. Decoding is port/src/gx_texdecode.c.

   Two caches:
   - by content: an XXH64 of every mip level's texels and the palette (with format and size)
     names one decoded, uploaded texture; the same texels loaded from two places share it.
   - by source: (data and palette address, format, size) remembers the content hash, so a
     texture already seen is found without hashing. GXInvalidateTexAll (each frame from
     HSD_StartRender, and after SetTex2 rewrites texels in place) makes every remembered
     hash stale; the next use hashes the data again and, if it changed, decodes the new one.

   Uploads: a texture is decoded when first used and its levels are queued; the queue goes
   to the GPU in one copy pass at the start of the frame's command buffer (gfx_tex_upload),
   through one transfer buffer that grows as needed. Textures unused for TEX_KEEP_FRAMES are
   released (SDL_GPU defers the release until command buffers using them are done). Each
   texture counts the sources whose current content it is; one that loses its last source
   (its data was rewritten in place: every frame of a THP movie, which kept ~600 MB of past
   frames alive) is released after ORPHAN_KEEP_FRAMES without use instead.

   Replacement packs (optional): zoids_pc.ini hd_textures / texture_pack selects the folder;
   ZOIDS_TEXTURES=<dir> overrides those settings. A PNG under the folder (any depth)
   named like the texture (gxt_name_texture: Dolphin's tex1_... naming) is used instead of
   the decoded texels; without one, or if it cannot be read, the original texture is used.
   ZOIDS_TEX_DUMP=<dir> writes each texture once as <name>.png (decoded level 0) and
   <name>.gxt (the GameCube data, for port/tests/textest.c).

   EFB copies (GXCopyTex) are render targets in the same table, found by their destination
   address before any decoding, for as long as the destination's bytes are the ones the copy
   left there. */
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include <stdio.h>

#include "port.h"
#include "port_host.h"
#include "config_file.h"
#include "gfx_internal.h"
#include "gfx_gpu.h"
#include "portrait_bc7.h"
#include "port_game.h"
#include "gx_texdecode.h"
#include "paint.h"
#include "mod/mod_loader.h"

/* Estimate the color of the luminous part of a model from its visible,
   bright texels. The alpha/brightness weights reject transparent background
   and dark casing; chroma keeps the edge color around near-white beam cores. */
float port_game_projectile_texture_rgb(unsigned fmt, const void *data, unsigned w, unsigned h,
                                     const void *palette, unsigned palette_fmt, unsigned entries, float rgb[3])
{
    if (!data || !w || !h || !gxt_known(fmt) || (gxt_is_ci(fmt) && !palette))
        return 0.0f;
    const size_t count = (size_t)w * h;
    if (count > 512u * 512u)
        return 0.0f;
    uint8_t *pixels = malloc(4 * count);
    if (!pixels)
        return 0.0f;
    float total = 0.0f;
    if (gxt_decode(fmt, data, w, h, palette, palette_fmt, entries, pixels)) {
        for (size_t i = 0; i < count; ++i) {
            const uint8_t *p = pixels + i * 4;
            const float hi = fmaxf(p[0], fmaxf(p[1], p[2])) / 255.0f;
            const float lo = fminf(p[0], fminf(p[1], p[2])) / 255.0f;
            const float weight = (p[3] / 255.0f) * hi * hi * hi * hi * (0.25f + 2.0f * (hi - lo));
            for (int c = 0; c < 3; ++c)
                rgb[c] += weight * p[c];
            total += weight;
        }
    }
    free(pixels);
    if (total <= 0.0f)
        return 0.0f;
    for (int c = 0; c < 3; ++c)
        rgb[c] /= total;
    return total / count;
}

#define TEX_KEEP_FRAMES 600
#define ORPHAN_KEEP_FRAMES 30

typedef struct Entry {
    int paint_pack;
    int paint_variant;
    GfxTexture *paint_source; /* original alpha/sampler source, before HD replacement */
    unsigned paint_levels;
    uint64_t hash;               /* content */
    GfxTexture *tex;
    unsigned w, h, levels;
    unsigned long long bytes;
    long last_used;
    int hd, live, opaque;
    unsigned refs;               /* sources whose current content this is */
    int orphan;                  /* lost its last source: released soon once unused */
} Entry;

typedef struct Source {
    PortGfxTexDesc key;          /* data/palette address, format, size, palette format/count */
    uint64_t hash;
    unsigned entry;              /* index + 1, 0 = none */
    unsigned gen;                /* invalidation generation the hash was checked in */
} Source;

typedef struct Upload {
    GfxTexture *tex;
    unsigned level, w, h;
    size_t offset;
} Upload;

static GfxDevice *gpu;
static GfxTexture *white;
static GfxSampler *white_sampler;
static GfxTexture *paint_textures[PAINT_MAX_PACKS][11][PAINT_LAYERS]; /* model, original mip count, layer */
static GfxTexture *palette_textures[PAINT_MAX_PACKS][2]; /* integer map and curves, level zero only */
static struct {
    GfxTexture *texture;
    bool loaded;
} paint_decals[PAINT_MAX_PACKS][11][26]; /* model, original mip count, source variant */
static Entry *entries;
static unsigned nentries, cap_entries;
static unsigned *content_index;   /* open addressing: entry index + 1 */
static unsigned content_cap;
static Source *sources;           /* open addressing by source key */
static unsigned source_cap, nsources;
static unsigned gen = 1;
static long frame;
static unsigned norphans;
static unsigned stat_decoded, stat_hd;
static unsigned long long stat_copy_hits, stat_copy_stale;
static unsigned long long stat_invalidates, stat_hashed;

static GfxTexture *create_texture(unsigned w, unsigned h, unsigned levels);

typedef struct PortraitTexture {
    unsigned long long hash;
    GfxTexture *texture;
    unsigned long long used;
    GfxTexture *fallback;
    Uint64 retry_at;
    long ready_frame;
    int bc7;
} PortraitTexture;
static int portrait_bc7_supported;
static PortraitTexture portrait_textures[64];
static unsigned long long portrait_use_serial;
static long portrait_decode_frame = -1;

static uint8_t *staging;          /* queued texels */
static size_t staging_size, staging_cap;
static Upload *uploads;
static unsigned nuploads, cap_uploads;
static GfxTransfer *transfer;
static Uint32 transfer_size;

static const char *dump_dir, *pack_dir;
static long dump_after;

/* ---- samplers ---------------------------------------------------------------------------- */
typedef struct Sampler {
    unsigned key;
    float min_lod, max_lod, bias;
    GfxSampler *s;
} Sampler;
static Sampler samplers[256];
static unsigned nsamplers;

/* Upscaler LOD bias. The GX layer flags each primitive as a world 3D draw (perspective,
   not a 2D/HUD layer, not a shadow/environment/portrait capture); only there, and only for
   textures with mipmaps, log2(render/display) is added to the game's bias. The value is
   cached per frame because sampler lookups happen per texture per draw. */
static int tex_world;
static long bias_frame = -1;
static float bias_cached;
static int bias_applied;
static float bias_shown;
static int bias_count_logged;

void port_gfx_tex_world(int world) { tex_world = world != 0; }

static float sampler_bias_extra(void)
{
    if (!tex_world)
        return 0.0f;
    if (bias_frame != frame) {
        bias_frame = frame;
        bias_cached = port_gfx_upscale_lod_bias();
        const float limit = gfx_gpu_max_sampler_lod_bias(gpu);
        if (limit > 0.0f) {
            if (bias_cached < -limit) bias_cached = -limit;
            if (bias_cached > limit) bias_cached = limit;
        }
    }
    return bias_cached;
}

static unsigned wrap_mode(unsigned w)
{
    return w == 1 ? SDL_GPU_SAMPLERADDRESSMODE_REPEAT : w == 2 ? SDL_GPU_SAMPLERADDRESSMODE_MIRRORED_REPEAT
                                                             : SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
}

/* GXTexFilter: NEAR, LINEAR, NEAR_MIP_NEAR, LIN_MIP_NEAR, NEAR_MIP_LIN, LIN_MIP_LIN */
static unsigned sampler_index(const PortGfxTexDesc *d, unsigned levels)
{
    unsigned minf = d->min_filter <= 5 ? d->min_filter : 1;
    unsigned wrap_s = d->wrap_s & 3, wrap_t = d->wrap_t & 3;
    unsigned mag_filter = d->mag_filter ? SDL_GPU_FILTER_LINEAR : SDL_GPU_FILTER_NEAREST;
    unsigned min_filter = (minf == 0 || minf == 2 || minf == 4) ? SDL_GPU_FILTER_NEAREST : SDL_GPU_FILTER_LINEAR;
    unsigned key = wrap_s | wrap_t << 2 | minf << 4 | (d->mag_filter & 1) << 7;
    float max_lod = levels > 1 ? d->max_lod : 0.0f, min_lod = levels > 1 ? d->min_lod : 0.0f;
    if (max_lod > (float)(levels - 1))
        max_lod = (float)(levels - 1);
    if (min_lod > max_lod)
        min_lod = max_lod;
    float bias = levels > 1 ? d->lod_bias : 0.0f;
    const float extra = levels > 1 ? sampler_bias_extra() : 0.0f;
    if (extra != 0.0f) {
        /* a different bias is a different sampler (and a different binding); the table holds
           both the plain and the biased variant of the game's handful of combinations */
        bias += extra;
        bias_applied = 1;
        bias_shown = extra;
    }
    int anisotropy = port_config_anisotropy();
    int anisotropy_on = anisotropy > 1 && min_filter == SDL_GPU_FILTER_LINEAR &&
        mag_filter == SDL_GPU_FILTER_LINEAR && (levels > 1 || wrap_s == 1 || wrap_s == 2 ||
                                                wrap_t == 1 || wrap_t == 2);
    if (anisotropy_on)
        key |= (unsigned)anisotropy << 8; /* a live setting change is a new sampler */
    for (unsigned i = 0; i < nsamplers; i++)
        if (samplers[i].key == key && samplers[i].min_lod == min_lod && samplers[i].max_lod == max_lod &&
            samplers[i].bias == bias)
            return i;
    if (nsamplers == sizeof samplers / sizeof samplers[0])
        return 0; /* never seen in practice: the game uses a handful of combinations */
    GfxSamplerInfo ci = {0};
    ci.mag_filter = mag_filter;
    ci.min_filter = min_filter;
    ci.mipmap_mode = minf >= 4 ? SDL_GPU_SAMPLERMIPMAPMODE_LINEAR : SDL_GPU_SAMPLERMIPMAPMODE_NEAREST;
    ci.address_u = wrap_mode(d->wrap_s);
    ci.address_v = wrap_mode(d->wrap_t);
    ci.address_w = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
    ci.bias = bias;
    ci.min_lod = min_lod;
    ci.max_lod = minf <= 1 ? 0.0f : max_lod; /* NEAR / LINEAR: base level only */
    ci.enable_anisotropy = anisotropy_on;
    ci.max_anisotropy = anisotropy_on ? (float)anisotropy : 1.0f;
    Sampler *s = &samplers[nsamplers];
    s->key = key;
    s->min_lod = min_lod;
    s->max_lod = max_lod;
    s->bias = bias;
    s->s = gfx_gpu_create_sampler(gpu, &ci);
    if (!s->s) {
        port_log("gfx: sampler failed: %s\n", SDL_GetError());
        return 0;
    }
    return nsamplers++;
}

/* ---- bindings (per frame) ---------------------------------------------------------------- */
typedef struct Binding {
    unsigned entry, sampler, paint_sampler;
} Binding;
static Binding *bindings;
static unsigned nbindings, cap_bindings;
static unsigned bind_index[4096]; /* open addressing: binding id */

static unsigned binding_for(unsigned entry, unsigned sampler, unsigned paint_sampler)
{
    unsigned h = (entry * 2654435761u ^ sampler * 40503u) & 4095;
    for (unsigned i = 0; i < 4096; i++, h = (h + 1) & 4095) {
        unsigned id = bind_index[h];
        if (!id)
            break;
        if (bindings[id - 1].entry == entry && bindings[id - 1].sampler == sampler &&
            bindings[id - 1].paint_sampler == paint_sampler)
            return id;
    }
    if (nbindings >= 3500) /* the table is per frame; far more than a frame uses */
        return 0;
    if (nbindings == cap_bindings) {
        cap_bindings = cap_bindings ? cap_bindings * 2 : 256;
        bindings = realloc(bindings, cap_bindings * sizeof *bindings);
        if (!bindings)
            port_fatal("gfx: out of memory for texture bindings");
    }
    bindings[nbindings].entry = entry;
    bindings[nbindings].sampler = sampler;
    bindings[nbindings].paint_sampler = paint_sampler;
    bind_index[h] = ++nbindings;
    return nbindings;
}

/* ---- content table ----------------------------------------------------------------------- */
static void content_insert(unsigned idx)
{
    unsigned h = (unsigned)entries[idx].hash & (content_cap - 1);
    while (content_index[h])
        h = (h + 1) & (content_cap - 1);
    content_index[h] = idx + 1;
}

static void content_rebuild(unsigned cap)
{
    free(content_index);
    content_cap = cap;
    content_index = calloc(cap, sizeof *content_index);
    if (!content_index)
        port_fatal("gfx: out of memory for the texture table");
    for (unsigned i = 0; i < nentries; i++)
        if (entries[i].live)
            content_insert(i);
}

static unsigned content_find(uint64_t hash)
{
    if (!content_cap)
        return 0;
    unsigned h = (unsigned)hash & (content_cap - 1);
    for (unsigned id; (id = content_index[h]); h = (h + 1) & (content_cap - 1))
        if (entries[id - 1].live && entries[id - 1].hash == hash)
            return id;
    return 0;
}

/* ---- source table ------------------------------------------------------------------------ */
static uint64_t source_key_hash(const PortGfxTexDesc *d)
{
    struct {
        const void *data, *tlut;
        unsigned fmt, w, h, levels, tlut_fmt, n;
    } k = {d->data, d->tlut, d->fmt, d->width, d->height, d->levels, d->tlut_fmt, d->n_entries};
    return gxt_xxh64(&k, sizeof k, 0);
}

static int same_source(const PortGfxTexDesc *a, const PortGfxTexDesc *b)
{
    return a->data == b->data && a->tlut == b->tlut && a->fmt == b->fmt && a->width == b->width &&
           a->height == b->height && a->levels == b->levels && a->tlut_fmt == b->tlut_fmt && a->n_entries == b->n_entries;
}

static Source *source_slot(const PortGfxTexDesc *d)
{
    if (nsources * 2 >= source_cap) {
        Source *old = sources;
        unsigned old_cap = source_cap;
        source_cap = source_cap ? source_cap * 2 : 4096;
        sources = calloc(source_cap, sizeof *sources);
        if (!sources)
            port_fatal("gfx: out of memory for the texture sources");
        for (unsigned i = 0; i < old_cap; i++)
            if (old[i].key.data) {
                unsigned h = (unsigned)source_key_hash(&old[i].key) & (source_cap - 1);
                while (sources[h].key.data)
                    h = (h + 1) & (source_cap - 1);
                sources[h] = old[i];
            }
        free(old);
    }
    unsigned h = (unsigned)source_key_hash(d) & (source_cap - 1);
    while (sources[h].key.data && !same_source(&sources[h].key, d))
        h = (h + 1) & (source_cap - 1);
    if (!sources[h].key.data) {
        memset(&sources[h], 0, sizeof sources[h]);
        sources[h].key = *d;
        nsources++;
    }
    return &sources[h];
}

/* ---- decoding and uploads ---------------------------------------------------------------- */
static uint64_t content_hash(const PortGfxTexDesc *d)
{
    size_t size = gxt_size(d->fmt, d->width, d->height, d->levels);
    stat_hashed += size;
    uint64_t h = gxt_xxh64(d->data, size, (uint64_t)d->fmt << 48 ^ (uint64_t)d->width << 32 ^ (uint64_t)d->height << 16 ^ d->levels);
    if (gxt_is_ci(d->fmt) && d->tlut && d->n_entries)
        h ^= gxt_xxh64(d->tlut, (size_t)d->n_entries * 2, 0x7100 + d->tlut_fmt) * 0x9E3779B97F4A7C15ull;
    return h;
}

static uint8_t *queue_level_bytes(GfxTexture *tex, unsigned level, unsigned w, unsigned h,
                                  size_t bytes)
{
    if (staging_size + bytes > staging_cap) {
        while (staging_size + bytes > staging_cap)
            staging_cap = staging_cap ? staging_cap * 2 : (4u << 20);
        staging = realloc(staging, staging_cap);
        if (!staging)
            port_fatal("gfx: out of memory for texture uploads (%zu bytes)", staging_cap);
    }
    if (nuploads == cap_uploads) {
        cap_uploads = cap_uploads ? cap_uploads * 2 : 256;
        uploads = realloc(uploads, cap_uploads * sizeof *uploads);
        if (!uploads)
            port_fatal("gfx: out of memory for texture uploads");
    }
    Upload *u = &uploads[nuploads++];
    u->tex = tex;
    u->level = level;
    u->w = w;
    u->h = h;
    u->offset = staging_size;
    staging_size += bytes;
    return staging + u->offset;
}

static uint8_t *queue_level(GfxTexture *tex, unsigned level, unsigned w, unsigned h)
{
    return queue_level_bytes(tex, level, w, h, (size_t)w * h * 4);
}

static GfxTexture *upload_paint_layer(const uint8_t *base, unsigned levels)
{
    GfxTexture *texture = create_texture(512, 512, levels);
    if (!texture)
        port_fatal("paint: GPU texture allocation failed");
    uint8_t *prev = NULL;
    unsigned w = 512;
    for (unsigned level = 0; level < levels; level++) {
        uint8_t *pixels = malloc(w * w * 4);
        if (!pixels)
            port_fatal("paint: mip allocation failed");
        if (!level)
            memcpy(pixels, base, w * w * 4);
        else
            for (unsigned y = 0; y < w; y++)
                for (unsigned x = 0; x < w; x++)
                    for (unsigned q = 0; q < 4; q++)
                        pixels[(y*w+x)*4+q] = (uint8_t)((prev[((y*2)*(w*2)+x*2)*4+q] +
                            prev[((y*2)*(w*2)+x*2+1)*4+q] +
                            prev[((y*2+1)*(w*2)+x*2)*4+q] +
                            prev[((y*2+1)*(w*2)+x*2+1)*4+q]+2)/4);
        memcpy(queue_level(texture, level, w, w), pixels, w * w * 4);
        free(prev);
        prev = pixels;
        w = w > 1 ? w/2 : 1;
    }
    free(prev);
    return texture;
}

/* The UI can request a texture after the game has submitted its frame uploads.
   Submit the portrait copy before returning a texture the UI can sample. */
static int upload_portrait(GfxTexture *texture, const void *pixels, Uint32 bytes)
{
    GfxTransferInfo info = {SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD, bytes};
    GfxTransfer *buffer = gfx_gpu_create_transfer(gpu, &info);
    if (!buffer)
        return 0;
    int ok = 0;
    void *mapped = gfx_gpu_map_transfer(gpu, buffer, false);
    if (mapped) {
        memcpy(mapped, pixels, bytes);
        gfx_gpu_unmap_transfer(gpu, buffer);
        GfxCmd *cmd = gfx_gpu_acquire_command(gpu);
        if (cmd) {
            GfxPass *copy = gfx_gpu_begin_copy(cmd);
            if (copy) {
                const GfxTextureUpload src = {buffer, 0, 512, 512, 0, 0};
                gfx_gpu_upload_texture(copy, &src, texture, 0);
                gfx_gpu_end_copy(copy);
                ok = gfx_gpu_submit(cmd);
            } else {
                gfx_gpu_release_command(cmd);
            }
        }
    }
    gfx_gpu_release_transfer(gpu, buffer);
    return ok;
}


static int portrait_path(char path[1200], unsigned long long hash, const char *extension)
{
    const int n = SDL_snprintf(path, 1200, "%sportraits/%016llx.%s",
                               port_config_base_dir(), hash, extension);
    return n >= 0 && n < 1200;
}

int port_shop_portrait_exists(unsigned long long hash)
{
    char path[1200];
    return hash && (port_portrait_cache_exists(hash) ||
        (portrait_bc7_supported && portrait_path(path, hash, "dds") &&
         SDL_GetPathInfo(path, NULL)));
}

static GfxTexture *load_portrait_bc7(unsigned long long hash)
{
    char path[1200];
    if (!portrait_path(path, hash, "dds"))
        return NULL;
    unsigned char *dds = port_portrait_bc7_read(path);
    if (!dds)
        return NULL;
    GfxTextureCreateInfo info = {0};
    info.type = SDL_GPU_TEXTURETYPE_2D;
    info.format = SDL_GPU_TEXTUREFORMAT_BC7_RGBA_UNORM;
    info.usage = SDL_GPU_TEXTUREUSAGE_SAMPLER;
    info.width = info.height = 512;
    info.layer_count_or_depth = info.num_levels = 1;
    GfxTexture *texture = gfx_gpu_create_texture_info(gpu, &info);
    if (texture && !upload_portrait(texture, dds + PORT_PORTRAIT_DDS_HEADER,
                                     PORT_PORTRAIT_BC7_BYTES)) {
        gfx_gpu_release_texture(gpu, texture);
        texture = NULL;
    }
    SDL_free(dds);
    return texture;
}

static GfxTexture *load_portrait_png(unsigned long long hash)
{
    char path[1200];
    if (!portrait_path(path, hash, "png"))
        return NULL;
    SDL_Surface *loaded = SDL_LoadPNG(path);
    SDL_Surface *pixels = loaded ? SDL_ConvertSurface(loaded, SDL_PIXELFORMAT_ABGR8888) : NULL;
    SDL_DestroySurface(loaded);
    if (!pixels)
        return NULL;
    GfxTexture *texture = NULL;
    if (pixels->w == 512 && pixels->h == 512) {
        texture = create_texture(512, 512, 1);
        const Uint32 bytes = 512u * 512u * 4u;
        Uint8 *packed = NULL;
        const void *rgba = pixels->pixels;
        if (pixels->pitch != 512 * 4) {
            packed = SDL_malloc(bytes);
            if (packed)
                for (int y = 0; y < 512; ++y)
                    memcpy(packed + (size_t)y * 512 * 4,
                           (const Uint8 *)pixels->pixels + (size_t)y * pixels->pitch, 512 * 4);
            rgba = packed;
        }
        if (texture && (!rgba || !upload_portrait(texture, rgba, bytes))) {
            gfx_gpu_release_texture(gpu, texture);
            texture = NULL;
        }
        SDL_free(packed);
    }
    SDL_DestroySurface(pixels);
    return texture;
}

static void *portrait_cache_texture(unsigned long long hash, int shop)
{
    if (!hash || !gpu)
        return NULL;
    PortraitTexture *oldest = &portrait_textures[0];
    PortraitTexture *empty = NULL;
    PortraitTexture *hit = NULL;
    const int prefer_bc7 = shop && portrait_bc7_supported;
    for (unsigned i = 0; i < SDL_arraysize(portrait_textures); ++i) {
        PortraitTexture *e = &portrait_textures[i];
        if (e->texture && e->hash == hash) {
            hit = e;
            break;
        }
        if (!e->texture && !empty)
            empty = e;
        if (e->used < oldest->used)
            oldest = e;
    }

    if (hit) {
        hit->used = ++portrait_use_serial;
        if (hit->fallback && hit->ready_frame == frame)
            return hit->fallback;
        if (hit->fallback) {
            gfx_retire_texture(hit->fallback);
            hit->fallback = NULL;
        }
        if (!prefer_bc7 || hit->bc7 || portrait_decode_frame == frame ||
            SDL_GetTicks() < hit->retry_at)
            return hit->texture;

        hit->retry_at = SDL_GetTicks() + 1000;
        GfxTexture *bc7 = load_portrait_bc7(hash);
        if (!bc7)
            return hit->texture;
        portrait_decode_frame = frame;
        hit->fallback = hit->texture;
        hit->texture = bc7;
        hit->bc7 = 1;
        hit->ready_frame = frame;
        return hit->fallback;
    }

    // Portrait generation is asynchronous. A missing file must not consume
    // the only decode slot every frame and starve the other squad members.
    static struct { unsigned long long hash; Uint64 until; } misses[16];
    static unsigned next_miss;
    if (portrait_decode_frame == frame)
        return NULL;
    const Uint64 now = SDL_GetTicks();
    for (unsigned i = 0; i < SDL_arraysize(misses); ++i)
        if (misses[i].hash == hash && now < misses[i].until) return NULL;
    portrait_decode_frame = frame;
    GfxTexture *texture = prefer_bc7 ? load_portrait_bc7(hash) : NULL;
    const int bc7 = texture != NULL;
    if (!texture)
        texture = load_portrait_png(hash);
    if (!texture) {
        unsigned i = next_miss++ % SDL_arraysize(misses);
        misses[i].hash = hash;
        misses[i].until = now + 250;
        return NULL;
    }

    PortraitTexture *slot = empty ? empty : oldest;
    if (slot->texture)
        gfx_retire_texture(slot->texture);
    if (slot->fallback)
        gfx_retire_texture(slot->fallback);
    *slot = (PortraitTexture){.hash = hash, .texture = texture,
        .used = ++portrait_use_serial, .bc7 = bc7, .retry_at = SDL_GetTicks() + 1000};
    return texture;
}

void *port_portrait_cache_texture(unsigned long long hash)
{
    return portrait_cache_texture(hash, 0);
}

void *port_shop_portrait_texture(unsigned long long hash)
{
    return portrait_cache_texture(hash, 1);
}


static GfxTexture *create_texture(unsigned w, unsigned h, unsigned levels)
{
    GfxTextureInfo ti = {w, h, levels, SDL_GPU_TEXTUREUSAGE_SAMPLER};
    return gfx_gpu_create_texture(gpu, &ti);
}

/* ---- replacement packs and dumps ---------------------------------------------------------- */
typedef struct PackFile {
    char *name; /* file name without .png, lower case */
    char *path;
} PackFile;
typedef struct PackScanCtx {
    unsigned added;
    unsigned replaced;
} PackScanCtx;
static PackFile *pack_files;
static unsigned npack_files, cap_pack_files;
static unsigned int pack_mod_gen;
static unsigned paint_gen;

static void pack_clear(void)
{
    for (unsigned i = 0; i < npack_files; i++) {
        SDL_free(pack_files[i].name);
        SDL_free(pack_files[i].path);
    }
    npack_files = 0;
}

static SDL_EnumerationResult SDLCALL pack_scan(void *user, const char *dir, const char *name)
{
    PackScanCtx *ctx = user;
    char path[2048];
    snprintf(path, sizeof path, "%s%s", dir, name);
    SDL_PathInfo info;
    if (!SDL_GetPathInfo(path, &info))
        return SDL_ENUM_CONTINUE;
    if (info.type == SDL_PATHTYPE_DIRECTORY) {
        char sub[2048];
        snprintf(sub, sizeof sub, "%s/", path);
        SDL_EnumerateDirectory(sub, pack_scan, user);
        return SDL_ENUM_CONTINUE;
    }
    size_t n = strlen(name);
    if (n < 5 || SDL_strcasecmp(name + n - 4, ".png"))
        return SDL_ENUM_CONTINUE;
    char *lower = SDL_strndup(name, n - 4);
    if (!lower)
        return SDL_ENUM_FAILURE;
    for (char *c = lower; *c; c++)
        *c = (char)SDL_tolower((unsigned char)*c);
    for (unsigned i = 0; i < npack_files; i++) {
        if (!strcmp(pack_files[i].name, lower)) {
            char *dup = SDL_strdup(path);
            SDL_free(lower);
            if (!dup)
                return SDL_ENUM_FAILURE;
            SDL_free(pack_files[i].path);
            pack_files[i].path = dup;
            if (ctx)
                ctx->replaced++;
            return SDL_ENUM_CONTINUE;
        }
    }
    if (npack_files == cap_pack_files) {
        unsigned ncap = cap_pack_files ? cap_pack_files * 2 : 256;
        PackFile *np = realloc(pack_files, ncap * sizeof *pack_files);
        if (!np) {
            SDL_free(lower);
            return SDL_ENUM_FAILURE;
        }
        pack_files = np;
        cap_pack_files = ncap;
    }
    PackFile *f = &pack_files[npack_files++];
    f->name = lower;
    f->path = SDL_strdup(path);
    if (ctx)
        ctx->added++;
    return SDL_ENUM_CONTINUE;
}

static void pack_scan_mod(const char *mod_folder, const char *tex_dir, void *user)
{
    (void)user;
    char dir[2048];
    PackScanCtx ctx = {0, 0};
    snprintf(dir, sizeof dir, "%s/", tex_dir);
    SDL_EnumerateDirectory(dir, pack_scan, &ctx);
    port_log("mods: texture pack %s (%s): %u images (%u overrides)\n",
             mod_folder, tex_dir, ctx.added + ctx.replaced, ctx.replaced);
}

static void pack_reload(int initial)
{
    pack_clear();
    if (pack_dir && *pack_dir) {
        SDL_PathInfo info;
        char dir[2048];
        if (!SDL_GetPathInfo(pack_dir, &info) || info.type != SDL_PATHTYPE_DIRECTORY) {
            if (initial)
                port_log("gfx: texture pack %s does not exist; replacements off\n", pack_dir);
        } else {
            PackScanCtx ctx = {0, 0};
            snprintf(dir, sizeof dir, "%s/", pack_dir);
            SDL_EnumerateDirectory(dir, pack_scan, &ctx);
            if (initial)
                port_log("gfx: texture pack %s: %u images\n", pack_dir, npack_files);
        }
    }
    /* Enabled mods scan after the user's pack in load order; later entries replace earlier ones. */
    port_mod_visit_texture_dirs(pack_scan_mod, NULL);
    pack_mod_gen = port_mod_generation();
}

// Only the base layer carries the visor mask in its alpha channel.
static void pack_invalidate_cache(void)
{
    for (unsigned i = 0; i < nentries; i++) {
        Entry *e = &entries[i];
        if (!e->live)
            continue;
        gfx_retire_texture(e->tex);
        if (e->paint_source && e->paint_source != e->tex)
            gfx_retire_texture(e->paint_source);
        e->paint_source = NULL;
        e->tex = NULL;
        e->live = 0;
        e->refs = 0;
        e->orphan = 0;
    }
    norphans = 0;
    for (unsigned i = 0; i < source_cap; i++) {
        sources[i].entry = 0;
        sources[i].gen = 0;
    }
    if (content_cap)
        content_rebuild(content_cap);
    gen++;
}

static const char *pack_lookup(const char *name)
{
    for (unsigned i = 0; i < npack_files; i++)
        if (!strcmp(pack_files[i].name, name))
            return pack_files[i].path;
    return NULL;
}

static void texture_name(const PortGfxTexDesc *d, char *out, size_t size)
{
    gxt_name_texture(out, size, d->fmt, d->data, d->width, d->height, d->levels > 1, d->tlut, d->n_entries);
}

static void dump_texture(const PortGfxTexDesc *d, const char *name, const uint8_t *rgba)
{
    char path[2048];
    snprintf(path, sizeof path, "%s/%s.gxt", dump_dir, name);
    if (SDL_GetPathInfo(path, NULL))
        return;
    FILE *fp = fopen(path, "wb");
    if (!fp) {
        port_log("gfx: cannot write %s\n", path);
        return;
    }
    size_t size = gxt_size(d->fmt, d->width, d->height, d->levels);
    uint32_t tlut_size = gxt_is_ci(d->fmt) && d->tlut ? d->n_entries * 2 : 0;
    struct {
        char magic[4];
        uint32_t fmt, w, h, levels, tlut_fmt, n_entries, data_size, tlut_size;
    } hd = {{'G', 'X', 'T', '1'}, d->fmt, d->width, d->height, d->levels, d->tlut_fmt, tlut_size ? d->n_entries : 0,
            (uint32_t)size, tlut_size};
    fwrite(&hd, sizeof hd, 1, fp);
    fwrite(d->data, 1, size, fp);
    if (tlut_size)
        fwrite(d->tlut, 1, tlut_size, fp);
    fclose(fp);
    snprintf(path, sizeof path, "%s/%s.png", dump_dir, name);
    SDL_Surface *s = SDL_CreateSurfaceFrom((int)d->width, (int)d->height, SDL_PIXELFORMAT_ABGR8888, (void *)rgba, (int)d->width * 4);
    if (!s || !SDL_SavePNG(s, path))
        port_log("gfx: cannot write %s: %s\n", path, SDL_GetError());
    SDL_DestroySurface(s);
}

/* a pack image instead of the texels; 0 = none */
static unsigned load_replacement(const char *name, Entry *e)
{
    const char *path = pack_lookup(name);
    if (!path)
        return 0;
    SDL_Surface *s = SDL_LoadPNG(path);
    SDL_Surface *c = s ? SDL_ConvertSurface(s, SDL_PIXELFORMAT_ABGR8888) : NULL;
    SDL_DestroySurface(s);
    if (!c) {
        port_log("gfx: texture pack: cannot read %s (%s), using the original\n", path, SDL_GetError());
        return 0;
    }
    e->tex = create_texture((unsigned)c->w, (unsigned)c->h, 1);
    if (!e->tex) {
        SDL_DestroySurface(c);
        return 0;
    }
    uint8_t *dst = queue_level(e->tex, 0, (unsigned)c->w, (unsigned)c->h);
    for (int y = 0; y < c->h; y++)
        memcpy(dst + (size_t)y * c->w * 4, (const uint8_t *)c->pixels + (size_t)y * c->pitch, (size_t)c->w * 4);
    e->opaque=1;
    for(size_t i=0;i<(size_t)c->w*c->h;i++)
        if(dst[i*4+3]!=255) { e->opaque=0; break; }
    e->w = (unsigned)c->w;
    e->h = (unsigned)c->h;
    e->levels = 1;
    e->bytes = (unsigned long long)c->w * c->h * 4;
    e->hd = 1;
    SDL_DestroySurface(c);
    stat_hd++;
    return 1;
}

static unsigned new_entry(const PortGfxTexDesc *d, uint64_t hash)
{
    unsigned idx = nentries;
    for (unsigned i = 0; i < nentries; i++)
        if (!entries[i].live) {
            idx = i;
            break;
        }
    if (idx == nentries) {
        if (nentries == cap_entries) {
            cap_entries = cap_entries ? cap_entries * 2 : 1024;
            entries = realloc(entries, cap_entries * sizeof *entries);
            if (!entries)
                port_fatal("gfx: out of memory for textures");
        }
        nentries++;
    }
    Entry *e = &entries[idx];
    memset(e, 0, sizeof *e);
    e->paint_pack = port_paint_match(d->data, d->fmt, d->width, d->height, &e->paint_variant);
    e->hash = hash;
    e->live = 1;

    char name[160] = "";
    if (dump_dir || npack_files)
        texture_name(d, name, sizeof name);
    const uint8_t *paint = port_paint_gpu() ? NULL :
        port_paint_texture(d->data, d->fmt, d->width, d->height);
    if (e->paint_pack >= 0 && d->levels <= 10) {
        for (int layer = 0; layer < PAINT_LAYERS; layer++) {
            GfxTexture **t = &paint_textures[e->paint_pack][d->levels][layer];
            if (!*t) {
                const uint8_t *pixels = port_paint_layer(e->paint_pack, layer);
                *t = upload_paint_layer(pixels, d->levels);
            }
        }
        for (int l=0; l<2; ++l) {
            GfxTexture **tex = &palette_textures[e->paint_pack][l];
            const uint8_t *data = port_paint_palette_layer(e->paint_pack, l);
            if (data && !*tex) *tex = upload_paint_layer(data, 1);
        }
        int variant = e->paint_variant;
        if (variant >= 0 && !paint_decals[e->paint_pack][d->levels][variant].loaded) {
            uint8_t *pixels = port_paint_variant_decal(e->paint_pack, variant);
            if (pixels) {
                paint_decals[e->paint_pack][d->levels][variant].texture =
                    upload_paint_layer(pixels, d->levels);
                free(pixels);
            }
            paint_decals[e->paint_pack][d->levels][variant].loaded = true;
        }
        port_log("paint: GPU pack %d bound (mips=%u)\n", e->paint_pack, d->levels);
    }
    if (paint || e->paint_pack >= 0 || !(npack_files && load_replacement(name, e))) {
        e->w = d->width;
        e->h = d->height;
        e->levels = d->levels;
        e->tex = create_texture(d->width, d->height, d->levels);
        if (!e->tex) {
            port_log("gfx: texture %ux%u failed: %s\n", d->width, d->height, SDL_GetError());
            e->live = 0;
            return 0;
        }
        const uint8_t *src = d->data;
        e->opaque=1;
        unsigned w = d->width, h = d->height;
        for (unsigned l = 0; l < d->levels; l++) {
            uint8_t *dst = queue_level(e->tex, l, w, h);
            int r = gxt_decode(d->fmt, src, w, h, d->tlut, d->tlut_fmt, d->n_entries, dst);
            if (paint) {
                for (size_t p = 0; p < (size_t)w*h; p++)
                    memcpy(dst+p*4, paint+p*4, 3); /* retain original CMPR alpha */
                paint += (size_t)w*h*4;
            }
            if(e->opaque) for(size_t p=0;p<(size_t)w*h;p++) {
                if(dst[4*p+3]!=255) { e->opaque=0; break; }
            }
            if (r == 2) {
                static int warned;
                if (!warned++)
                    port_log("gfx: %s texture %ux%u uses palette entries past its %u (drawn transparent)\n",
                             gxt_name(d->fmt), d->width, d->height, d->n_entries);
            }
            if (l == 0 && dump_dir && frame >= dump_after)
                dump_texture(d, name, dst);
            e->bytes += (unsigned long long)w * h * 4;
            src += gxt_level_size(d->fmt, w, h);
            w = w > 1 ? w / 2 : 1;
            h = h > 1 ? h / 2 : 1;
        }
        stat_decoded++;
    }
    if (e->paint_pack >= 0) {
        e->paint_source = e->tex;
        e->paint_levels = e->levels;
        /* Unpainted users of the same model must still see their normal HD/mod
           replacement. Paint users retain the exact original texture's alpha. */
        Entry replacement = {0};
        if (npack_files && load_replacement(name, &replacement)) {
            e->tex = replacement.tex;
            e->w = replacement.w; e->h = replacement.h;
            e->levels = replacement.levels;
            e->bytes += replacement.bytes;
            e->hd = replacement.hd;
            e->opaque = replacement.opaque;
        }
    }
    if ((nentries + 1) * 2 > content_cap)
        content_rebuild(content_cap ? content_cap * 2 : 2048);
    else
        content_insert(idx);
    return idx + 1;
}

/* ---- EFB copies --------------------------------------------------------------------------- */
typedef struct CopyTarget {
    const void *dest;
    unsigned size;
    uint64_t hash;           /* of dest's bytes after the copy */
    unsigned gen;            /* invalidation generation the bytes were checked in */
    unsigned entry;          /* index + 1 */
    GfxTexture *tex;     /* to tell a released and reused entry */
} CopyTarget;
static CopyTarget copy_targets[32];
static unsigned ncopy_targets;

static int copy_live(const CopyTarget *c)
{
    return c->entry && entries[c->entry - 1].live && entries[c->entry - 1].tex == c->tex;
}

GfxTexture *gfx_tex_copy_target(const void *dest, unsigned size, unsigned w, unsigned h)
{
    CopyTarget *c = NULL;
    for (unsigned i = 0; i < ncopy_targets && !c; i++)
        if (copy_targets[i].dest == dest)
            c = &copy_targets[i];
    if (!c) {
        for (unsigned i = 0; i < ncopy_targets && !c; i++)
            if (!copy_live(&copy_targets[i]))
                c = &copy_targets[i];
        if (!c && ncopy_targets < sizeof copy_targets / sizeof copy_targets[0])
            c = &copy_targets[ncopy_targets++];
        if (!c) {
            static int warned;
            if (!warned++)
                port_log("gfx: more than %u EFB copy destinations in use\n", ncopy_targets);
            return NULL;
        }
        memset(c, 0, sizeof *c);
        c->dest = dest;
    }
    c->size = size;
    c->hash = gxt_xxh64(dest, size, 0xEFB);
    c->gen = gen;
    if (copy_live(c) && entries[c->entry - 1].w == w && entries[c->entry - 1].h == h) {
        entries[c->entry - 1].last_used = frame;
        return c->tex;
    }
    if (copy_live(c)) { /* resized: the old target goes */
        Entry *old = &entries[c->entry - 1];
        gfx_retire_texture(old->tex);
        old->tex = NULL;
        old->live = 0;
    }
    GfxTextureInfo ti = {w, h, 1, SDL_GPU_TEXTUREUSAGE_SAMPLER | SDL_GPU_TEXTUREUSAGE_COLOR_TARGET};
    GfxTexture *tex = gfx_gpu_create_texture(gpu, &ti);
    if (!tex) {
        port_log("gfx: EFB copy target %ux%u failed: %s\n", w, h, SDL_GetError());
        c->entry = 0;
        return NULL;
    }
    unsigned idx = nentries;
    for (unsigned i = 0; i < nentries; i++)
        if (!entries[i].live) {
            idx = i;
            break;
        }
    if (idx == nentries) {
        if (nentries == cap_entries) {
            cap_entries = cap_entries ? cap_entries * 2 : 1024;
            entries = realloc(entries, cap_entries * sizeof *entries);
            if (!entries)
                port_fatal("gfx: out of memory for textures");
        }
        nentries++;
    }
    Entry *e = &entries[idx];
    memset(e, 0, sizeof *e);
    e->hash = c->hash ^ 0xC0B1C0B1C0B1C0B1ull; /* not a decoded texture's content */
    e->tex = tex;
    e->w = w, e->h = h, e->levels = 1;
    e->bytes = (unsigned long long)w * h * 4;
    e->last_used = frame;
    e->live = 1;
    if ((nentries + 1) * 2 > content_cap)
        content_rebuild(content_cap ? content_cap * 2 : 2048);
    else
        content_insert(idx);
    c->entry = idx + 1;
    c->tex = tex;
    return tex;
}

/* whether a binding samples an EFB copy (for the frame dump) */
int gfx_tex_is_copy(unsigned id)
{
    if (!id || id > nbindings)
        return 0;
    for (unsigned i = 0; i < ncopy_targets; i++)
        if (copy_live(&copy_targets[i]) && copy_targets[i].entry - 1 == bindings[id - 1].entry)
            return 1;
    return 0;
}

/* the copy a texture at data samples, or 0 */
int gfx_tex_paint(unsigned id, int pack, int palette, GfxTextureSamplerBinding layers[PAINT_LAYERS],
                  GfxTextureSamplerBinding *source)
{
    if (pack < 0 || pack >= PAINT_MAX_PACKS || !id || id > nbindings || gfx_tex_is_copy(id))
        return 0;
    Binding *b = &bindings[id-1];
    Entry *e = &entries[b->entry];
    if (e->paint_pack != pack || !e->paint_source || e->paint_levels > 10 ||
        !paint_textures[pack][e->paint_levels][0]) return 0;
    for (int l = 0; l < PAINT_LAYERS; l++) {
        layers[l].texture = paint_textures[pack][e->paint_levels][l];
        layers[l].sampler = samplers[b->paint_sampler].s;
    }
    if (palette) {
        if (!palette_textures[pack][0] || !palette_textures[pack][1]) return 0;
        layers[1].texture = palette_textures[pack][0];
        layers[2].texture = palette_textures[pack][1];
    }
    if (e->paint_variant >= 0) {
        GfxTexture *decal = paint_decals[pack][e->paint_levels][e->paint_variant].texture;
        if (decal)
            layers[4].texture = decal;
    }
    source->texture = e->paint_source;
    source->sampler = samplers[b->paint_sampler].s;
    return 1;
}

int gfx_tex_paint_auto(unsigned id, int *pack, int *variant)
{
    if (!id || id > nbindings || gfx_tex_is_copy(id))
        return 0;
    Binding *b = &bindings[id-1];
    Entry *e = &entries[b->entry];
    if (e->paint_pack < 0 || e->paint_variant < 0)
        return 0;
    *pack = e->paint_pack;
    *variant = e->paint_variant;
    return 1;
}

static unsigned copy_lookup(const PortGfxTexDesc *d)
{
    for (unsigned i = 0; i < ncopy_targets; i++) {
        CopyTarget *c = &copy_targets[i];
        if (c->dest != d->data || !copy_live(c))
            continue;
        if (c->gen != gen) { /* texels may have changed: once per GXInvalidateTexAll */
            if (gxt_xxh64(c->dest, c->size, 0xEFB) != c->hash) { /* written since: a texture of its own now */
                stat_copy_stale++;
                c->dest = NULL;
                return 0;
            }
            c->gen = gen;
        }
        entries[c->entry - 1].last_used = frame;
        stat_copy_hits++;
        return binding_for(c->entry - 1, sampler_index(d, 1), sampler_index(d, 1));
    }
    return 0;
}

/* ---- API --------------------------------------------------------------------------------- */
unsigned port_gfx_texture(const PortGfxTexDesc *d)
{
    static unsigned warned_fmt;
    if (!gpu || !d->data || !d->width || !d->height || !d->levels)
        return 0;
    if (ncopy_targets) {
        unsigned id = copy_lookup(d);
        if (id)
            return id;
    }
    if (!gxt_known(d->fmt)) {
        if (!(warned_fmt & (1u << (d->fmt & 31)))) {
            warned_fmt |= 1u << (d->fmt & 31);
            port_log("gfx: texture format 0x%X not handled (%ux%u)\n", d->fmt, d->width, d->height);
        }
        return 0;
    }
    if (gxt_is_ci(d->fmt) && (!d->tlut || !d->n_entries)) {
        if (!(warned_fmt & 0x80000000u)) {
            warned_fmt |= 0x80000000u;
            port_log("gfx: color-indexed texture %ux%u without a palette loaded\n", d->width, d->height);
        }
        return 0;
    }
    Source *s = source_slot(d);
    if (!s->entry || s->gen != gen || !entries[s->entry - 1].live) {
        uint64_t h = content_hash(d);
        if (!s->entry || h != s->hash || !entries[s->entry - 1].live || entries[s->entry - 1].hash != h) {
            unsigned old = s->entry, id = content_find(h);
            uint64_t old_hash = s->hash;
            s->entry = id ? id : new_entry(d, h);
            s->hash = h;
            if (s->entry != old) {
                if (s->entry) {
                    Entry *n = &entries[s->entry - 1];
                    n->refs++;
                    if (n->orphan)
                        n->orphan = 0, norphans--;
                }
                if (old) {
                    Entry *o = &entries[old - 1];
                    /* only if it is still the texture this source counted */
                    if (o->live && o->hash == old_hash && o->refs && !--o->refs && !o->orphan)
                        o->orphan = 1, norphans++;
                }
            }
        }
        s->gen = gen;
        if (!s->entry)
            return 0;
    }
    Entry *e = &entries[s->entry - 1];
    e->last_used = frame;
    return binding_for(s->entry - 1, sampler_index(d, e->levels),
                       sampler_index(d, e->paint_source ? e->paint_levels : e->levels));
}

void port_gfx_textures_invalidate(void) { gen++, stat_invalidates++; }

int gfx_tex_opaque(unsigned id)
{
    return id && id<=nbindings && entries[bindings[id-1].entry].opaque;
}

Uint64 gfx_tex_source_hash(unsigned id)
{
    if (!id || id > nbindings || gfx_tex_is_copy(id))
        return 0;
    const Entry *e = &entries[bindings[id-1].entry];
    return e->live ? e->hash : 0;
}

GfxTextureSamplerBinding gfx_tex_binding(unsigned id)
{
    GfxTextureSamplerBinding b = {white, white_sampler};
    if (id && id <= nbindings) {
        const Binding *x = &bindings[id - 1];
        if (entries[x->entry].live && entries[x->entry].tex) {
            b.texture = entries[x->entry].tex;
            b.sampler = samplers[x->sampler].s;
        }
    }
    return b;
}

GfxTexture *port_gfx_texture_handle(const PortGfxTexDesc *desc)
{
    unsigned id = port_gfx_texture(desc);
    return id ? gfx_tex_binding(id).texture : NULL;
}

void gfx_tex_upload(GfxCmd *cmd)
{
    if (!nuploads)
        return;
    if (staging_size > transfer_size) {
        if (transfer)
            gfx_gpu_release_transfer(gpu, transfer);
        transfer_size = 1u << 22;
        while (transfer_size < staging_size)
            transfer_size *= 2;
        GfxTransferInfo tci = {SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD, transfer_size};
        transfer = gfx_gpu_create_transfer(gpu, &tci);
        if (!transfer)
            port_fatal("gfx: texture transfer buffer (%u bytes): %s", transfer_size, SDL_GetError());
    }
    /* cycle: the previous frame's copy may still be reading the buffer */
    void *map = gfx_gpu_map_transfer(gpu, transfer, true);
    memcpy(map, staging, staging_size);
    gfx_gpu_unmap_transfer(gpu, transfer);
    GfxPass *cp = gfx_gpu_begin_copy(cmd);
    for (unsigned i = 0; i < nuploads; i++) {
        const Upload *u = &uploads[i];
        GfxTextureUpload src = {transfer, (uint32_t)u->offset, u->w, u->h};
        gfx_gpu_upload_texture(cp, &src, u->tex, u->level);
    }
    gfx_gpu_end_copy(cp);
    nuploads = 0;
    staging_size = 0;
}

void gfx_tex_end_frame(void)
{
    frame++;
    tex_world = 0;
    nbindings = 0;
    memset(bind_index, 0, sizeof bind_index);
    /* Once, deep enough into the run to be past the menus: the biased variants must not
       grow the sampler table (a biased bias is a new sampler, so this checks the cache). */
    if (!bias_count_logged && bias_applied && frame >= 2400) {
        port_log("gfx: samplers: %u cached (upscaler world LOD bias %.4f on mipmapped world draws)\n",
                 nsamplers, bias_shown);
        bias_count_logged = 1;
    }
    port_paint_update();
    unsigned pg = port_paint_generation();
    if (pg != paint_gen) {
        paint_gen = pg;
        pack_invalidate_cache();
    }
    if (port_mod_generation() != pack_mod_gen) {
        pack_reload(0);
        pack_invalidate_cache();
        return;
    }
    int full = frame % 60 == 0;
    if (!full && !norphans)
        return;
    int released = 0;
    for (unsigned i = 0; i < nentries; i++) {
        Entry *e = &entries[i];
        if (!e->live)
            continue;
        long idle = frame - e->last_used;
        if (e->orphan ? idle > ORPHAN_KEEP_FRAMES : full && idle > TEX_KEEP_FRAMES) {
            gfx_retire_texture(e->tex);
            if (e->paint_source && e->paint_source != e->tex)
                gfx_retire_texture(e->paint_source);
            e->paint_source = NULL;
            e->tex = NULL;
            e->live = 0;
            if (e->orphan)
                e->orphan = 0, norphans--;
            released = 1;
        }
    }
    if (released) {
        /* released slots get reused: every remembered source checks its data again */
        content_rebuild(content_cap);
        gen++;
    }
}

void gfx_tex_stats(unsigned *textures, unsigned long long *bytes, unsigned *decoded, unsigned *hd)
{
    unsigned n = 0, mipmapped = 0, single = 0;
    unsigned long long b = 0;
    for (unsigned i = 0; i < nentries; i++)
        if (entries[i].live) {
            n++, b += entries[i].bytes;
            if (entries[i].levels > 1)
                mipmapped++;
            else
                single++;
        }
    *textures = n;
    *bytes = b;
    *decoded = stat_decoded;
    *hd = stat_hd;
    port_log("gfx: textures: mipmapped=%u single=%u; %llu invalidations, %llu MB hashed, EFB copies sampled %llu times (%llu overwritten) so far\n",
             mipmapped, single, stat_invalidates, stat_hashed >> 20, stat_copy_hits, stat_copy_stale);
}

int gfx_tex_init(GfxDevice *device)
{
    gpu = device;
    portrait_bc7_supported = PORT_IS_VS3 && gfx_gpu_supports_format(gpu,
        SDL_GPU_TEXTUREFORMAT_BC7_RGBA_UNORM, SDL_GPU_TEXTUREUSAGE_SAMPLER);
    if (portrait_bc7_supported)
        port_portrait_bc7_start(port_config_base_dir());
    if (!gpu) return 0;
    white = create_texture(1, 1, 1);
    GfxSamplerInfo ci = {0};
    ci.address_u = ci.address_v = ci.address_w = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
    white_sampler = gfx_gpu_create_sampler(gpu, &ci);
    if (!white || !white_sampler) {
        port_log("gfx: texture setup failed: %s\n", SDL_GetError());
        return 0;
    }
    memset(queue_level(white, 0, 1, 1), 255, 4);
    dump_dir = getenv("ZOIDS_TEX_DUMP");
    dump_after = getenv("ZOIDS_TEX_DUMP_AFTER") ? atol(getenv("ZOIDS_TEX_DUMP_AFTER")) : 0;
    if (dump_dir && !SDL_CreateDirectory(dump_dir)) {
        port_log("gfx: cannot create %s: %s\n", dump_dir, SDL_GetError());
        dump_dir = NULL;
    }
    pack_dir = getenv("ZOIDS_TEXTURES");
    if (!pack_dir || !*pack_dir)
        pack_dir = port_config_texture_pack();
    pack_reload(1);
    paint_gen = port_paint_generation();
    return 1;
}
