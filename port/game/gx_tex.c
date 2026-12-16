/* GX texture unit on the port: texture objects, palettes (TLUTs) and what each texture map has
   loaded.

   The texture data stays where the game keeps it, in GameCube byte order; a loaded texture is
   handed to the host renderer (port_gfx_texture, port/src/gfx_tex.c) as a PortGfxTexDesc,
   which decodes, caches and uploads it. Texture coordinates are generated in gx_geom.c; which
   stage samples which map is the TEV order (gx_tev.c). */
#include "types.h"
#include "gx_texture.h"
#include "gx_tev_api.h"
#include "gx_internal.h"

/* the SDK's GXTexObj / GXTlutObj are opaque 32 / 12 bytes; the port keeps its own fields */
typedef struct PortTexObj {
    const void *image;
    u16 width, height;
    u8 fmt, wrap_s, wrap_t, mipmap;
    u8 min_filter, mag_filter, ci, pad;
    u32 tlut_name;
    u8 min_lod16, max_lod16; /* LOD in 1/16 */
    s16 bias32;              /* LOD bias in 1/32 */
} PortTexObj;

/* 12 bytes like GXTlutObj (u32[3]): packed, as the game's objects are only 4-aligned */
typedef struct __attribute__((packed, aligned(4))) PortTlutObj {
    const void *lut;
    u16 n_entries;
    u8 fmt, pad;
} PortTlutObj;

_Static_assert(sizeof(PortTexObj) <= sizeof(GXTexObj), "GXTexObj too small for PortTexObj");
_Static_assert(sizeof(PortTlutObj) <= sizeof(GXTlutObj), "GXTlutObj too small for PortTlutObj");

#define TLUT_NAMES 20 /* GX_TLUT0..15, GX_BIGTLUT0..3 */

static PortTlutObj tluts[TLUT_NAMES];           /* GXLoadTlut: the palette each name holds */
static struct {
    s32 valid;
    PortGfxTexDesc desc;
} maps[8];                                      /* GXLoadTexObj: what each texture map holds */

static u8 lod16(f32 v) { return (u8)(v <= 0 ? 0 : v >= 15.9375f ? 255 : (u32)(v * 16.0f + 0.5f)); }

static u32 log2_floor(u32 v)
{
    u32 n = 0;
    while (v > 1)
        v >>= 1, n++;
    return n;
}

/* ---- texture objects --------------------------------------------------------------------- */
void GXInitTexObj(GXTexObj *obj, void *image_ptr, u16 width, u16 height, GXTexFmt format, GXTexWrapMode wrap_s,
                  GXTexWrapMode wrap_t, u8 mipmap)
{
    PortTexObj *t = (PortTexObj *)obj;
    t->image = image_ptr;
    t->width = width;
    t->height = height;
    t->fmt = (u8)format;
    t->wrap_s = (u8)wrap_s;
    t->wrap_t = (u8)wrap_t;
    t->mipmap = mipmap != 0;
    t->ci = 0;
    t->pad = 0;
    t->tlut_name = 0;
    /* the SDK's defaults: trilinear and the whole chain for a mipmapped texture */
    t->min_filter = mipmap ? GX_LIN_MIP_LIN : GX_LINEAR;
    t->mag_filter = GX_LINEAR;
    t->min_lod16 = 0;
    t->max_lod16 = mipmap ? lod16((f32)log2_floor(width > height ? width : height)) : 0;
    t->bias32 = 0;
}

void GXInitTexObjCI(GXTexObj *obj, void *image_ptr, u16 width, u16 height, GXCITexFmt format, GXTexWrapMode wrap_s,
                    GXTexWrapMode wrap_t, u8 mipmap, u32 tlut_name)
{
    PortTexObj *t = (PortTexObj *)obj;
    GXInitTexObj(obj, image_ptr, width, height, (GXTexFmt)format, wrap_s, wrap_t, mipmap);
    t->ci = 1;
    t->tlut_name = tlut_name;
}

void GXInitTexObjLOD(GXTexObj *obj, GXTexFilter min_filt, GXTexFilter mag_filt, f32 min_lod, f32 max_lod, f32 lod_bias,
                     u8 bias_clamp, u8 do_edge_lod, GXAnisotropy max_aniso)
{
    PortTexObj *t = (PortTexObj *)obj;
    (void)bias_clamp, (void)do_edge_lod, (void)max_aniso;
    t->min_filter = (u8)min_filt;
    t->mag_filter = (u8)mag_filt;
    t->min_lod16 = lod16(min_lod);
    t->max_lod16 = lod16(max_lod);
    /* the hardware holds the bias in 1/32 between -4 and +3.97 */
    if (lod_bias < -4.0f)
        lod_bias = -4.0f;
    if (lod_bias > 3.99f)
        lod_bias = 3.99f;
    t->bias32 = (s16)(lod_bias * 32.0f);
}

GXTexFmt GXGetTexObjFmt(const GXTexObj *obj) { return (GXTexFmt)((const PortTexObj *)obj)->fmt; }

void GXLoadTexObj(GXTexObj *obj, GXTexMapID id)
{
    const PortTexObj *t = (const PortTexObj *)obj;
    port_gx_flush();
    if ((u32)id >= 8)
        return;
    PortGfxTexDesc *d = &maps[id].desc;
    d->data = t->image;
    d->fmt = t->fmt;
    d->width = t->width;
    d->height = t->height;
    /* levels the texture unit can reach: up to max LOD, at most the full chain */
    u32 levels = 1;
    if (t->mipmap) {
        u32 chain = log2_floor(t->width > t->height ? t->width : t->height) + 1;
        levels = (u32)(t->max_lod16 / 16) + 1;
        if (levels > chain)
            levels = chain;
    }
    d->levels = levels;
    d->tlut = 0;
    d->tlut_fmt = 0;
    d->n_entries = 0;
    if (t->ci && t->tlut_name < TLUT_NAMES) {
        d->tlut = tluts[t->tlut_name].lut;
        d->tlut_fmt = tluts[t->tlut_name].fmt;
        d->n_entries = tluts[t->tlut_name].n_entries;
    }
    d->wrap_s = t->wrap_s;
    d->wrap_t = t->wrap_t;
    d->min_filter = t->mipmap ? t->min_filter : (t->min_filter == GX_NEAR ? GX_NEAR : GX_LINEAR);
    d->mag_filter = t->mag_filter;
    d->min_lod = t->min_lod16 / 16.0f;
    d->max_lod = t->mipmap ? t->max_lod16 / 16.0f : 0.0f;
    d->lod_bias = t->bias32 / 32.0f;
    maps[id].valid = t->image != 0;
}

void GXLoadTexObjPreLoaded(GXTexObj *obj, GXTexRegion *region, GXTexMapID id)
{
    (void)region;
    GXLoadTexObj(obj, id);
}

/* ---- palettes ---------------------------------------------------------------------------- */
void GXInitTlutObj(GXTlutObj *tlut_obj, void *lut, GXTlutFmt fmt, u16 n_entries)
{
    PortTlutObj *t = (PortTlutObj *)tlut_obj;
    t->lut = lut;
    t->fmt = (u8)fmt;
    t->n_entries = n_entries;
    t->pad = 0;
}

void GXLoadTlut(GXTlutObj *tlut_obj, u32 tlut_name)
{
    port_gx_flush();
    if (tlut_name < TLUT_NAMES)
        tluts[tlut_name] = *(const PortTlutObj *)tlut_obj;
}

/* TMEM layout: the port keeps no texture memory, so regions only need to exist */
void GXInitTexCacheRegion(GXTexRegion *region, u8 is_32b_mipmap, u32 tmem_even, GXTexCacheSize size_even, u32 tmem_odd,
                          GXTexCacheSize size_odd)
{
    (void)region, (void)is_32b_mipmap, (void)tmem_even, (void)size_even, (void)tmem_odd, (void)size_odd;
}

void GXInitTlutRegion(GXTlutRegion *region, u32 tmem_addr, GXTlutSize tlut_size)
{
    (void)region, (void)tmem_addr, (void)tlut_size;
}

/* the game rewrites texels in place (SetTex2: zoid and weapon color variants) and then
   invalidates the texture cache: the host re-checks the data it decoded */
void GXInvalidateTexAll(void)
{
    port_gx_flush();
    port_gfx_textures_invalidate();
}

/* ---- for the TEV (gx_tev.c) ------------------------------------------------------------- */
/* the binding of what texture map m holds, 0 when nothing usable is loaded there */
const void *port_vs_picture_tiles;
unsigned port_gx_tex_map(u32 m)
{
    if (m >= 8 || !maps[m].valid)
        return 0;
    if (!m && port_vs_picture_tiles) {
        PortGfxTexDesc d = { .data = port_vs_picture_tiles, .width = 512, .height = 512,
            .fmt = GX_TF_RGBA8, .levels = 1, .min_filter = GX_LINEAR, .mag_filter = GX_LINEAR };
        return port_gfx_texture(&d);
    }
    return port_gfx_texture(&maps[m].desc);
}
