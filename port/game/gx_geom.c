/* GX geometry on the port: vertex formats, arrays, matrices, projection, viewport and the
   pixel state that decides how primitives land in the frame. Primitives are decoded here, on
   the CPU, into PortGfxVertex (clip space, Vulkan conventions) and handed to the host
   renderer (port/src/gfx.c) with the current state.

   Two sources of primitives:
   - display lists (GXCallDisplayList): GPU commands in the disc's big-endian byte order;
     vertex attributes inline or indexed into arrays (GXSetArray, also big-endian disc data)
   - the write-gather pipe (GXWGFifo): GXBegin, then the vertices written one component per
     8-byte cell (GXWGFifo.f32 = x, ...). GXEnd does nothing on the GameCube either: the
     primitive ends after the vertex count GXBegin gave, so it is decoded as soon as its last
     cell has been written (on the next cell, or at the next GX call here).

   Texture coordinates are generated as the transform unit does (GXSetTexCoordGen2): a source
   row (position, normal, color or an input coordinate) through a 2x4 or 3x4 matrix of the XF
   matrix memory (shared with the position matrices, or chosen per vertex by TEXnMTXIDX), an
   optional normalization, then the post-transform matrix (dual texture transform, which
   GXInit enables). The coordinates the textured TEV stages use go to the renderer as s, t, q.
   The texture unit (objects, palettes, TEV order) is port/game/gx_tex.c.

   Each primitive is tagged with a layer: an orthographic projection draws 2D (menus, HUD),
   a perspective one the world; the renderer composites the 2D layer over the world.

   Lighting is done here per vertex, as the transform unit does: the two channels go to the
   renderer already lit, and the TEV (gx_tev.c, evaluated by the renderer's fragment shader)
   combines them with the textures.

   Not yet: emboss bump offsets, line width and point size, EFB-to-texture copies. */
#include "types.h"
#include "gx_attr.h"
#include "gx_framebuffer.h"
#include "gx_geometry.h"
#include "gx_texture.h"
#include "gx_light.h"
#include "gx_pixel.h"
#include "gx_state.h"
#include "gx_tev.h"
#include "gx_transform.h"
#include "../include/port_host.h"
#include "gx_internal.h"
#include "jobj.h"
#include "cobj.h"
#include "../src/port_ui_game.h"
#include "../src/port_game.h"
#include "zoid_dump.h"
#include "gx_geom_state.h"

void port_gx_dl_cache_clear(void)
{
    /* Storage is kept for the lifetime of the renderer; purge only invalidates entries. */
    extern void port_gx_dl_cache_reset_internal(void);
    port_gx_dl_cache_reset_internal();
    /* Display-list memory may be reused by the next scene, so drop vertex-cache
       source mappings too. The GPU buffer is reclaimed after in-flight frames retire. */
    port_gfx_vtx_cache_scene_reset();
}

/* the EFB: 640x528 (the displayed frame is its first 480 lines; offscreen passes such as the
   512x512 shadow maps use the rest) */
#define EFB_W 640.0f
#define EFB_H 528.0f

/* ---- state ------------------------------------------------------------------------------ */

u8 vcd[26];                 /* GXAttrType by GXAttr (0..25) */
AttrFmt vat[8][26];         /* by vertex format and attribute */
const u8 *arrays[26];
u8 strides[26];

#define DL_CACHE_SLOTS 8192
#define DL_CACHE_ARENA_SIZE (64u * 1024u * 1024u)
static DlEntry dl_cache[DL_CACHE_SLOTS];
u8 *dl_arena;
u32 dl_arena_used;
u32 dl_cache_entries, dl_cache_hits, dl_cache_misses, dl_cache_rebuilds;
DlEntry dl_build;
DlPrim dl_build_prims[DL_CACHE_MAX_PRIMS];
int dl_building, dl_build_valid;
static u32 comp_size(u32 type);
static u32 color_size(u32 type);
static u32 dl_attr_size(u32 attr, u32 fmt);
u64 dl_hash(const void *data, u32 size, u64 seed);
GxIndexTrack *dl_index_track;
static u32 dl_tracking_fmt;

static void dl_track_index(u32 attr, u32 index)
{
    if (dl_index_track && attr < 26) {
        if (!dl_index_track[attr].seen || index < dl_index_track[attr].min)
            dl_index_track[attr].min = index;
        if (!dl_index_track[attr].seen || index > dl_index_track[attr].max)
            dl_index_track[attr].max = index;
        u32 size = dl_attr_size(attr, dl_tracking_fmt);
        if (size > dl_index_track[attr].size)
            dl_index_track[attr].size = size;
        dl_index_track[attr].seen = 1;
    }
}

static u32 dl_attr_size(u32 attr, u32 fmt)
{
    const AttrFmt *f = &vat[fmt][attr];
    if (attr == GX_VA_POS)
        return (f->cnt ? 3 : 2) * comp_size(f->type);
    if (attr == GX_VA_NRM)
        return (f->cnt == 0 ? 3 : f->cnt == 2 ? 3 : 9) * comp_size(f->type);
    if (attr == GX_VA_CLR0 || attr == GX_VA_CLR1)
        return color_size(f->type);
    return (f->cnt ? 2 : 1) * comp_size(f->type);
}

int dl_arrays_match(const DlEntry *e)
{
    for (u32 a = 0; a < 26; a++)
        if (e->arrays[a].base &&
            (arrays[a] != e->arrays[a].base ||
             (u64)gxt_xxh64(arrays[a] + e->arrays[a].offset, e->arrays[a].size, 0) != e->arrays[a].hash))
            return 0;
    return 1;
}

u64 dl_format_hash(u8 mask)
{
    u64 h = 0;
    for (u32 fmt = 0; fmt < 8; fmt++)
        if (mask & (1u << fmt))
            h = dl_hash(vat[fmt], sizeof vat[fmt], h);
    return h;
}

u64 dl_hash(const void *data, u32 size, u64 seed)
{
    return (u64)gxt_xxh64(data, size, seed);
}

void dl_cache_reset(void)
{
    port_gfx_mesh_reset();
    memset(dl_cache, 0, sizeof dl_cache);
    dl_arena_used = 0;
    dl_cache_entries = dl_cache_hits = dl_cache_misses = dl_cache_rebuilds = 0;
}

void port_gx_dl_cache_reset_internal(void) { dl_cache_reset(); }

u64 dl_key_hash(void)
{
    u64 h = dl_hash(vcd, sizeof vcd, 0);
    for (u32 a = 0; a < 26; a++)
        if (vcd[a] == GX_INDEX8 || vcd[a] == GX_INDEX16) {
            u64 info[2] = {(u64)arrays[a], strides[a]};
            h = dl_hash(info, sizeof info, h);
        }
    return h;
}

DlPrim *dl_prims(const DlEntry *e)
{
    return (DlPrim *)(dl_arena + e->arena_offset);
}

DlEntry *dl_find(const u8 *list, u32 nbytes, u64 key)
{
    u32 slot = (u32)((((u64)list >> 4) ^ nbytes ^ key) % DL_CACHE_SLOTS);
    for (u32 i = 0; i < DL_CACHE_SLOTS; i++) {
        DlEntry *e = &dl_cache[(slot + i) % DL_CACHE_SLOTS];
        /* An invalidated entry keeps its address as a probe-chain tombstone. */
        if (!e->list)
            break;
        if (e->valid && e->list == list && e->nbytes == nbytes &&
            e->key_hash == key && e->fmt_hash == dl_format_hash(e->used_fmt))
            return e;
    }
    return 0;
}

void dl_cache_insert(const DlEntry *entry)
{
    u32 slot = (u32)((((u64)entry->list >> 4) ^ entry->nbytes ^ entry->key_hash) % DL_CACHE_SLOTS);
    for (u32 i = 0; i < DL_CACHE_SLOTS; i++) {
        DlEntry *e = &dl_cache[(slot + i) % DL_CACHE_SLOTS];
        if (!e->valid) {
            u32 metadata_size = entry->prim_count * sizeof(DlPrim);
            if (metadata_size > DL_CACHE_ARENA_SIZE - dl_arena_used) {
                dl_cache_reset();
                return;
            }
            e[0] = *entry;
            e->arena_offset = dl_arena_used;
            memcpy(dl_arena + dl_arena_used, dl_build_prims, metadata_size);
            dl_arena_used += metadata_size;
            e->valid = 1;
            dl_cache_entries++;
            return;
        }
    }
    dl_cache_reset();
}

/* XF matrix memory, by row: position matrices GX_PNMTX0..9 (ids 0..27), texture matrices
   GX_TEXMTX0..9 (ids 30..57), identity at GX_IDENTITY (60); and the post-transform memory
   (GX_PTTEXMTX0..19 = ids 64..121, identity at GX_PTIDENTITY 125) */
f32 xf_mem[64][4] = {[60] = {1, 0, 0, 0}, [61] = {0, 1, 0, 0}, [62] = {0, 0, 1, 0}};
f32 post_mem[64][4] = {[61] = {1, 0, 0, 0}, [62] = {0, 1, 0, 0}, [63] = {0, 0, 1, 0}};
f32 nrm_mtx[10][3][3];

/* texture coordinate generation (the SDK's GXInit defaults: coordinate n from TEXn) */
TexGen texgen[8] = {{1, 4, 60, 0, 125}, {1, 5, 60, 0, 125}, {1, 6, 60, 0, 125}, {1, 7, 60, 0, 125},
                           {1, 8, 60, 0, 125}, {1, 9, 60, 0, 125}, {1, 10, 60, 0, 125}, {1, 11, 60, 0, 125}};
u8 num_texgens = 1;
u32 cur_mtx;                /* matrix index 0..9 */
f32 proj[4][4];
u32 proj_type;
u8 layer_2d = 1; /* port_gx_set_layer: the game marks its views of the world */
s8 shadow_cascade = -1;
s8 env_face = -1;
s8 portrait_capture;
int capture_view(void) { return shadow_cascade >= 0 || env_face >= 0; }
u8 frame_has_world; /* this frame marked a view of the world (battles) */
u8 vn_layout;
u8 hud_full_width;
u8 edge_fill; /* perspective menu scenes: edge draws fill to the picture's sides */
u8 vn_backdrop;
s32 anchor; /* port_gx_set_anchor: push 4:3-pixel draws to an edge (-1 left, 0 centre, +1 right) */
/* lines and points: width / size in 1/6 EFB pixels, the texture coordinate offset across
   them (GXTexOffset) and the coordinates it applies to (GXEnableTexOffsets) */
u8 line_width = 6, point_size = 6, line_tex_offset, point_tex_offset;
u8 line_offset_coords, point_offset_coords;
f32 proj_params[6];
f32 viewport[6] = {0, 0, 640, 480, 0, 1};

PortGfxState pstate = {GX_CULL_BACK, 1, GX_LEQUAL, 1, GX_BM_NONE, GX_BL_ONE, GX_BL_ZERO, 1, 0, PORT_GFX_LAYER_WORLD, PORT_GFX_KIND_DEFAULT, 0, {0, 0, 640, 480}, {0}, 0, 0, 0, 0, 0xFFFF, 0, 0, 0};
u8 gx_z_compare = 1, gx_z_update = 1;
struct PortTextRect *text_probe;

/* lighting channels, by GXChannelID: COLOR0, COLOR1, ALPHA0, ALPHA1 (GXInit: disabled,
   ambient from the register, material from the vertex) */
Chan chans[4] = {{0, GX_SRC_REG, GX_SRC_VTX, 0, GX_AF_NONE, 0}, {0, GX_SRC_REG, GX_SRC_VTX, 0, GX_AF_NONE, 0},
                        {0, GX_SRC_REG, GX_SRC_VTX, 0, GX_AF_NONE, 0}, {0, GX_SRC_REG, GX_SRC_VTX, 0, GX_AF_NONE, 0}};
u8 num_chans;
u8 amb_color[2][4] = {{0, 0, 0, 0}, {0, 0, 0, 0}};
u8 mat_color[2][4] = {{255, 255, 255, 255}, {255, 255, 255, 255}};

/* the lights as GXLoadLightObjImm loaded them; positions and directions in view space */
Light lights[8];

/* ---- pipe -------------------------------------------------------------------------------- */
static GXFifo cells[PORT_GX_CELLS];
u32 cell_pos;

GxPending pending;

static void decode_pending(void);

volatile GXFifo *port_gx_wgpipe(void)
{
    if (pending.active && cell_pos >= pending.end)
        decode_pending();
    if (cell_pos >= PORT_GX_CELLS)
        cell_pos = 0;
    return &cells[cell_pos++];
}

/* every GX call that can change how a primitive is decoded or drawn finishes the pending one */
void flush(void)
{
    if (pending.active)
        decode_pending();
}

void port_gx_flush(void) { flush(); }

void port_gx_text_probe(struct PortTextRect *r)
{
    flush();
    text_probe = r;
}
int port_gx_text_probing(void) { return text_probe != 0; }

int port_gx_text_point(const float (*view)[4], float x, float y, float z,
                       float *sx, float *sy)
{
    const float (*m)[4] = view ? view : &xf_mem[cur_mtx * 3];
    float eye[4];
    for (int i=0;i<3;i++) eye[i]=m[i][0]*x+m[i][1]*y+m[i][2]*z+m[i][3];
    eye[3]=1;
    float clip[4]={0};
    for (int i=0;i<4;i++)
        for (int j=0;j<4;j++) clip[i]+=proj[i][j]*eye[j];
    if (!(clip[3]>0.00001f)) return 0;
    *sx=2.25f*(viewport[0]+viewport[2]*(1+clip[0]/clip[3])*.5f);
    *sy=2.25f*(viewport[1]+viewport[3]*(1-clip[1]/clip[3])*.5f);
    return 1;
}

static unsigned text_rgba(const int *c, int hide_alpha)
{
    unsigned packed=0;
    for (int i=0;i<4;i++) packed=(packed<<8)|(c[i]<0?0:c[i]>255?255:c[i]);
    return hide_alpha ? packed&~255u : packed;
}

void port_gx_text_state(struct PortTextRect *r, int os_font)
{
    r->anchor = viewport[0]<=1 && viewport[0]+viewport[2]>=639 ? anchor : 0;
    r->clip[0]=pstate.scissor[0]*2.25f;
    r->clip[1]=pstate.scissor[1]*2.25f;
    r->clip[2]=r->clip[0]+pstate.scissor[2]*2.25f;
    r->clip[3]=r->clip[1]+pstate.scissor[3]*2.25f;
    if (os_font) {
        u32 coords;
        port_gfx_tex_world(0); /* text: 2D at the output resolution */
        const PortGfxTev *tev=port_gx_tev(pstate.tex,&coords,0);
        unsigned args=tev->stage[0][0];
        r->rgba=text_rgba(tev->reg[1],((args>>19)&7)==GX_CA_ZERO);
        r->shadow_rgba=text_rgba(tev->reg[2],((args>>16)&7)==GX_CA_ZERO);
    }
}

/* ---- readers: big-endian bytes (display lists, arrays) or pipe cells --------------------- */

u32 rd(Reader *r, u32 size)
{
    if (!r->p) {
        GXFifo *c = &cells[r->cell++ % PORT_GX_CELLS];
        return size == 1 ? c->u8 : size == 2 ? c->u16 : c->u32;
    }
    if (r->p + size > r->end) {
        r->bad = 1;
        return 0;
    }
    u32 v = 0;
    for (u32 i = 0; i < size; i++)
        v = (v << 8) | *r->p++;
    return v;
}

static u32 be(const u8 *p, u32 size)
{
    u32 v = 0;
    for (u32 i = 0; i < size; i++)
        v = (v << 8) | p[i];
    return v;
}

static f32 as_f32(u32 bits)
{
    union { u32 u; f32 f; } x;
    x.u = bits;
    return x.f;
}

/* one component of a GXCompType (U8 S8 U16 S16 F32) */
static u32 comp_size(u32 type) { return type <= 1 ? 1 : type <= 3 ? 2 : 4; }

static f32 comp_value(u32 bits, u32 type, u32 frac)
{
    f32 scale = 1.0f / (f32)(1u << frac);
    switch (type) {
    case 0: return (f32)(u8)bits * scale;
    case 1: return (f32)(s8)bits * scale;
    case 2: return (f32)(u16)bits * scale;
    case 3: return (f32)(s16)bits * scale;
    default: return as_f32(bits);
    }
}

/* color formats: RGB565 RGB8 RGBX8 RGBA4 RGBA6 RGBA8; bytes, and reads in the pipe */
static u32 color_size(u32 type) { static const u8 s[6] = {2, 3, 4, 2, 3, 4}; return type < 6 ? s[type] : 4; }

static void unpack_color(u32 type, const u8 *b, u8 out[4])
{
    u32 v;
    switch (type) {
    case 0: v = be(b, 2); out[0] = (u8)(((v >> 11) & 31) * 255 / 31); out[1] = (u8)(((v >> 5) & 63) * 255 / 63);
        out[2] = (u8)((v & 31) * 255 / 31); out[3] = 255; break;
    case 1: case 2: out[0] = b[0]; out[1] = b[1]; out[2] = b[2]; out[3] = 255; break;
    case 3: v = be(b, 2); out[0] = (u8)((v >> 12) * 17); out[1] = (u8)(((v >> 8) & 15) * 17);
        out[2] = (u8)(((v >> 4) & 15) * 17); out[3] = (u8)((v & 15) * 17); break;
    case 4: v = be(b, 3); out[0] = (u8)(((v >> 18) & 63) * 255 / 63); out[1] = (u8)(((v >> 12) & 63) * 255 / 63);
        out[2] = (u8)(((v >> 6) & 63) * 255 / 63); out[3] = (u8)((v & 63) * 255 / 63); break;
    default: out[0] = b[0]; out[1] = b[1]; out[2] = b[2]; out[3] = b[3]; break;
    }
}

/* ---- vertex decoding --------------------------------------------------------------------- */
typedef struct Decoded {
    f32 pos[3], nrm[3], uv[8][2];
    u8 color[2][4];     /* CLR0, CLR1 */
    u32 mtx;
    s16 texmtx[8];      /* TEXnMTXIDX: matrix row for coordinate n, -1 = the texgen's */
    s32 has_nrm, has_color[2];
    u32 has_tex;        /* bit n: TEXn present */
} Decoded;

s32 warned_fmt;
static u64 primitive_source;
u32 camera_frame;
static struct CameraHistory {
    HSD_CObj *camera;
    u32 frame;
    f32 view[3][4], projection[2];
    u8 cut;
} camera_history[32];

/* A cut belongs to the camera, not to individual meshes. Per-batch jump rejection left
   buildings and their ground at different camera times, exposing black/white wedges even
   when the two meshes do not have identical boundary vertices. */
static u8 camera_cut(void)
{
    HSD_CObj *camera = HSD_CObjGetCurrent();
    if (!camera)
        return 1;
    struct CameraHistory *h = 0;
    for (u32 i = 0; i < 32; i++) {
        if (camera_history[i].camera == camera) {
            h = &camera_history[i];
            break;
        }
        if (!h || !camera_history[i].camera ||
            camera_history[i].frame < h->frame)
            h = &camera_history[i];
    }
    const f32 (*v)[4] = camera->view_mtx;
    if (h->camera == camera && h->frame == camera_frame) {
        if (memcmp(h->view, v, sizeof h->view))
            h->cut = 1; /* a camera reused for different views within one frame */
        return h->cut;
    }
    u8 cut = h->camera != camera || h->frame + 1 != camera_frame;
    if (!cut) {
        f32 rotation = 0, distance = 0;
        for (u32 k = 0; k < 3; k++) {
            f32 eye = 0, old_eye = 0;
            for (u32 r = 0; r < 3; r++) {
                rotation += v[r][k] * h->view[r][k];
                eye -= v[r][k] * v[r][3];
                old_eye -= h->view[r][k] * h->view[r][3];
            }
            distance += (eye - old_eye) * (eye - old_eye);
        }
        cut = !(rotation >= 2.8f) || !(distance <= 400.0f);
        for (u32 k = 0; k < 2; k++) {
            f32 delta = proj[k][k] - h->projection[k];
            if (!(delta * delta <= 0.04f * h->projection[k] * h->projection[k]))
                cut = 1;
        }
    }
    h->camera = camera;
    h->frame = camera_frame;
    h->cut = cut;
    memcpy(h->view, v, sizeof h->view);
    h->projection[0] = proj[0][0], h->projection[1] = proj[1][1];
    return cut;
}

/* inline data or an array element; data (possibly) in `bytes`, returns 0 when out of data */
static const u8 *attr_source(Reader *r, u32 attr, u32 inline_size, u8 *tmp, u32 reads_inline, u32 read_size)
{
    u32 t = vcd[attr];
    if (t == GX_INDEX8 || t == GX_INDEX16) {
        u32 idx = rd(r, t == GX_INDEX8 ? 1 : 2);
        dl_track_index(attr, idx);
        if (!arrays[attr])
            return 0;
        return arrays[attr] + idx * strides[attr];
    }
    /* direct: gather the bytes in big-endian order */
    u32 n = 0;
    for (u32 i = 0; i < reads_inline; i++) {
        u32 v = rd(r, read_size);
        for (s32 k = (s32)read_size - 1; k >= 0; k--)
            tmp[n++] = (u8)(v >> (k * 8));
    }
    (void)inline_size;
    return tmp;
}

static void read_vertex(Reader *r, u32 fmt, Decoded *d)
{
    dl_tracking_fmt = fmt;
    u8 tmp[64];
    d->mtx = cur_mtx;
    d->has_nrm = d->has_color[0] = d->has_color[1] = 0;
    d->has_tex = 0;
    for (u32 i = 0; i < 8; i++)
        d->color[i >> 2][i & 3] = 255;
    d->pos[0] = d->pos[1] = d->pos[2] = 0;
    for (u32 i = 0; i < 8; i++)
        d->texmtx[i] = -1;
    for (u32 a = GX_VA_PNMTXIDX; a <= GX_VA_TEX7; a++) {
        u32 t = vcd[a];
        if (t == GX_NONE)
            continue;
        const AttrFmt *f = &vat[fmt][a];
        if (a <= GX_VA_TEX7MTXIDX) { /* matrix indices: direct u8 */
            u32 v = rd(r, 1);
            if (a == GX_VA_PNMTXIDX)
                d->mtx = (v / 3) % 10;
            else
                d->texmtx[a - GX_VA_TEX0MTXIDX] = (s16)(v & 63);
            continue;
        }
        if (a == GX_VA_POS) {
            u32 n = f->cnt ? 3 : 2, cs = comp_size(f->type);
            const u8 *s = attr_source(r, a, n * cs, tmp, n, cs);
            if (!s)
                continue;
            for (u32 i = 0; i < n; i++)
                d->pos[i] = comp_value(be(s + i * cs, cs), f->type, f->frac);
        } else if (a == GX_VA_NRM) {
            /* NRM_XYZ, NRM_NBT (9 components, one index), NRM_NBT3 (three indices) */
            u32 cs = comp_size(f->type), frac = f->type == GX_S8 ? 6 : f->type == GX_S16 ? 14 : 0;
            u32 comps = f->cnt == 0 ? 3 : 9;
            if (f->cnt == 2 && t != GX_DIRECT) {
                const u8 *s = attr_source(r, a, 3 * cs, tmp, 3, cs);
                dl_track_index(a, rd(r, t == GX_INDEX8 ? 1 : 2));
                dl_track_index(a, rd(r, t == GX_INDEX8 ? 1 : 2));
                if (!s)
                    continue;
                for (u32 i = 0; i < 3; i++)
                    d->nrm[i] = comp_value(be(s + i * cs, cs), f->type, frac);
            } else {
                const u8 *s = attr_source(r, a, comps * cs, tmp, comps, cs);
                if (!s)
                    continue;
                for (u32 i = 0; i < 3; i++)
                    d->nrm[i] = comp_value(be(s + i * cs, cs), f->type, frac);
            }
            d->has_nrm = 1;
        } else if (a == GX_VA_CLR0 || a == GX_VA_CLR1) {
            u32 size = color_size(f->type);
            /* in the pipe: 16-bit formats are one u16 cell, the others one u8 cell per byte */
            u32 reads = size == 2 ? 1 : size, rs = size == 2 ? 2 : 1;
            const u8 *s = attr_source(r, a, size, tmp, reads, rs);
            if (!s)
                continue;
            unpack_color(f->type, s, d->color[a - GX_VA_CLR0]);
            d->has_color[a - GX_VA_CLR0] = 1;
        } else { /* TEX0..7 */
            u32 n = f->cnt ? 2 : 1, cs = comp_size(f->type);
            const u8 *s = attr_source(r, a, n * cs, tmp, n, cs);
            if (!s)
                continue;
            u32 t = a - GX_VA_TEX0;
            d->uv[t][0] = comp_value(be(s, cs), f->type, f->frac);
            d->uv[t][1] = n > 1 ? comp_value(be(s + cs, cs), f->type, f->frac) : 0;
            d->has_tex |= 1u << t;
        }
    }
}

/* cells one vertex of the current format takes in the pipe */
u32 vertex_cells(u32 fmt)
{
    u32 n = 0;
    for (u32 a = GX_VA_PNMTXIDX; a <= GX_VA_TEX7; a++) {
        u32 t = vcd[a];
        const AttrFmt *f = &vat[fmt][a];
        if (t == GX_NONE)
            continue;
        if (a <= GX_VA_TEX7MTXIDX)
            n += 1;
        else if (t != GX_DIRECT)
            n += (a == GX_VA_NRM && f->cnt == 2) ? 3 : 1;
        else if (a == GX_VA_POS)
            n += f->cnt ? 3 : 2;
        else if (a == GX_VA_NRM)
            n += f->cnt ? 9 : 3;
        else if (a == GX_VA_CLR0 || a == GX_VA_CLR1)
            n += color_size(f->type) == 2 ? 1 : color_size(f->type);
        else
            n += f->cnt ? 2 : 1;
    }
    return n;
}

/* ---- emitting ---------------------------------------------------------------------------- */
#define MAX_PRIM_VERTS 65536
static PortGfxVertex out[MAX_PRIM_VERTS];
static PortGfxRawVertex raw_out[MAX_PRIM_VERTS];
PortGfxRawVertex dl_raw_scratch[MAX_PRIM_VERTS];
static Decoded shade_out[MAX_PRIM_VERTS];
static f32 shade_view[MAX_PRIM_VERTS][3];
static u32 used_coords; /* texture coordinates the TEV stages sample (bit n: GX_TEXCOORDn) */


static void warn_once(u32 *mask, u32 bit, const char *what, u32 value)
{
    if (!(*mask & bit)) {
        *mask |= bit;
        port_log("gx: %s %u not emulated yet\n", what, value);
    }
}

/* texture coordinate `coord` of a vertex: s, t, q (the rasterizer divides by q) */
static void gen_texcoord(const Decoded *d, const u8 color[4], u32 coord, f32 o[3])
{
    static u32 warned;
    const TexGen *g = &texgen[coord];
    f32 in[4] = {0, 0, 1, 1};
    o[0] = o[1] = 0;
    o[2] = 1;
    if (coord >= num_texgens) {
        warn_once(&warned, 1, "TEV stage sampling a coordinate past GXSetNumTexGens:", coord);
        return;
    }
    switch (g->src) {
    case GX_TG_POS: in[0] = d->pos[0], in[1] = d->pos[1], in[2] = d->pos[2]; break;
    case GX_TG_NRM: if (d->has_nrm) in[0] = d->nrm[0], in[1] = d->nrm[1], in[2] = d->nrm[2]; break;
    case GX_TG_COLOR0: in[0] = color[0] / 255.0f, in[1] = color[1] / 255.0f, in[2] = color[2] / 255.0f; break;
    default:
        if (g->src >= GX_TG_TEX0 && g->src <= GX_TG_TEX7) {
            u32 t = g->src - GX_TG_TEX0;
            in[0] = d->uv[t][0], in[1] = d->uv[t][1];
        } else if (g->src == GX_TG_BINRM || g->src == GX_TG_TANGENT) {
            warn_once(&warned, 2, "texgen source (binormal/tangent)", g->src);
        }
        break;
    }
    f32 c[3];
    if (g->func == GX_TG_MTX2x4 || g->func == GX_TG_MTX3x4) {
        u32 row = d->texmtx[coord] >= 0 ? (u32)d->texmtx[coord] : g->mtx;
        u32 rows = g->func == GX_TG_MTX3x4 ? 3 : 2;
        for (u32 i = 0; i < 3; i++) {
            if (i >= rows || row + i >= 64) {
                c[i] = 1;
                continue;
            }
            const f32 *m = xf_mem[row + i];
            c[i] = m[0] * in[0] + m[1] * in[1] + m[2] * in[2] + m[3] * in[3];
        }
    } else if (g->func == GX_TG_SRTG) { /* color red/green as s/t (toon shading) */
        c[0] = color[0] / 255.0f, c[1] = color[1] / 255.0f, c[2] = 1;
    } else { /* GX_TG_BUMP0..7: the source coordinate; the light offset needs the TEV's bump unit */
        u32 src = g->src >= GX_TG_TEXCOORD0 && g->src <= GX_TG_TEXCOORD6 ? g->src - GX_TG_TEXCOORD0 : 0;
        warn_once(&warned, 4, "emboss bump texgen", g->func);
        if (src < coord)
            gen_texcoord(d, color, src, c);
        else
            c[0] = c[1] = 0, c[2] = 1;
    }
    if (g->normalize) {
        f32 len = c[0] * c[0] + c[1] * c[1] + c[2] * c[2];
        if (len > 0) {
            f32 inv = 1.0f / __builtin_sqrtf(len);
            c[0] *= inv, c[1] *= inv, c[2] *= inv;
        }
    }
    /* dual texture transform: post matrix (3x4) on (s, t, q, 1) */
    u32 pr = g->post >= 64 ? g->post - 64u : 61u;
    for (u32 i = 0; i < 3; i++) {
        const f32 *m = post_mem[pr + i < 64 ? pr + i : 63];
        o[i] = m[0] * c[0] + m[1] * c[1] + m[2] * c[2] + m[3];
    }
}

/* GX lighting, per vertex as the transform unit does it: for each lit channel,
   material x clamp(ambient + sum over its lights of color x attenuation x diffuse);
   unlit, the material color alone. Ambient and material come from the channel registers or
   the vertex color (CLR0 for channel 0, CLR1 for channel 1). */
static void light_sum(const Chan *ch, const f32 p[3], const f32 nrm[3], u32 comp, f32 *out)
{
    f32 len = nrm[0] * nrm[0] + nrm[1] * nrm[1] + nrm[2] * nrm[2];
    f32 inv = len > 0 ? 1.0f / __builtin_sqrtf(len) : 0;
    f32 n[3] = {nrm[0] * inv, nrm[1] * inv, nrm[2] * inv};
    for (u32 i = 0; i < 8; i++) {
        if (!(ch->light_mask & (1u << i)))
            continue;
        const Light *l = &lights[i];
        f32 ld[3] = {l->pos[0] - p[0], l->pos[1] - p[1], l->pos[2] - p[2]};
        f32 d2 = ld[0] * ld[0] + ld[1] * ld[1] + ld[2] * ld[2];
        f32 dist = __builtin_sqrtf(d2);
        if (dist > 0)
            ld[0] /= dist, ld[1] /= dist, ld[2] /= dist;
        f32 ndl = n[0] * ld[0] + n[1] * ld[1] + n[2] * ld[2];
        f32 attn = 1;
        if (ch->attn_fn == GX_AF_SPEC) {
            f32 t = ndl >= 0 ? n[0] * l->dir[0] + n[1] * l->dir[1] + n[2] * l->dir[2] : 0;
            if (t < 0)
                t = 0;
            f32 ca = l->a[0] + l->a[1] * t + l->a[2] * t * t;
            f32 da = l->k[0] + l->k[1] * t + l->k[2] * t * t;
            attn = (ca > 0 ? ca : 0) / (da != 0 ? da : 1e-6f);
        } else if (ch->attn_fn == GX_AF_SPOT) {
            f32 t = ld[0] * l->dir[0] + ld[1] * l->dir[1] + ld[2] * l->dir[2];
            if (t < 0)
                t = 0;
            f32 ca = l->a[0] + l->a[1] * t + l->a[2] * t * t;
            f32 da = l->k[0] + l->k[1] * dist + l->k[2] * d2;
            attn = (ca > 0 ? ca : 0) / (da != 0 ? da : 1e-6f);
        }
        f32 diff = ch->diff_fn == GX_DF_NONE ? 1 : ch->diff_fn == GX_DF_SIGN ? ndl : (ndl > 0 ? ndl : 0);
        for (u32 k = 0; k < comp; k++)
            out[k] += attn * diff * l->color[comp == 1 ? 3 : k];
    }
}

static u8 to_u8(f32 v) { return (u8)(v <= 0 ? 0 : v >= 255 ? 255 : (u32)(v + 0.5f)); }

static void light_channel(const Decoded *d, u32 c, const f32 p[3], const f32 n[3], u8 out[4], const u8 ch0[4])
{
    if (c >= num_chans) {
        /* a channel past GXSetNumChans passes the vertex color through (white without one;
           channel 1 then repeats channel 0), as Dolphin does */
        const u8 *src = d->has_color[c] ? d->color[c] : 0;
        for (u32 k = 0; k < 4; k++)
            out[k] = src ? src[k] : c ? ch0[k] : 255;
        return;
    }
    const u8 *vtx = d->has_color[c] ? d->color[c] : 0;
    for (u32 part = 0; part < 2; part++) { /* 0 color, 1 alpha */
        const Chan *ch = &chans[c + part * 2];
        u32 first = part ? 3 : 0, last = part ? 4 : 3;
        f32 mat[4], amb[4];
        for (u32 k = first; k < last; k++) {
            mat[k] = (ch->mat_src == GX_SRC_VTX && vtx) ? vtx[k] : mat_color[c][k];
            amb[k] = (ch->amb_src == GX_SRC_VTX && vtx) ? vtx[k] : amb_color[c][k];
        }
        if (!ch->enable) {
            for (u32 k = first; k < last; k++)
                out[k] = to_u8(mat[k]);
            continue;
        }
        f32 sum[4] = {0, 0, 0, 0};
        if (ch->light_mask) /* the alpha part sums the lights' alpha into sum[3] */
            light_sum(ch, p, n, part ? 1 : 3, part ? &sum[3] : sum);
        for (u32 k = first; k < last; k++) {
            f32 lit = amb[k] / 255.0f + sum[k];
            lit = lit < 0 ? 0 : lit > 1 ? 1 : lit;
            out[k] = to_u8(mat[k] * lit);
        }
    }
}

static void to_clip_pos(const Decoded *d, PortGfxVertex *v, f32 view[3])
{
    /* Do not identify meshes by their rendered size/state: unrelated display lists often
       have both in common. Keep the source vertex, including its matrix palette slot. */
    unsigned long long h = primitive_source;
    const u8 *bytes = (const u8 *)d->pos;
    for (u32 i = 0; i < sizeof d->pos; i++)
        h = (h ^ bytes[i]) * 1099511628211ull;
    h = (h ^ d->mtx) * 1099511628211ull;
    for (u32 k = 0; k < 8; k++)
        if (d->has_tex & (1u << k)) {
            bytes = (const u8 *)d->uv[k];
            for (u32 i = 0; i < sizeof d->uv[k]; i++)
                h = (h ^ bytes[i]) * 1099511628211ull;
        }
    v->source = primitive_source ? h : 0;
    memcpy(v->paint_coord, d->pos, sizeof v->paint_coord);
    f32(*m)[4] = &xf_mem[d->mtx * 3];
    f32 x = m[0][0] * d->pos[0] + m[0][1] * d->pos[1] + m[0][2] * d->pos[2] + m[0][3];
    f32 y = m[1][0] * d->pos[0] + m[1][1] * d->pos[1] + m[1][2] * d->pos[2] + m[1][3];
    f32 z = m[2][0] * d->pos[0] + m[2][1] * d->pos[1] + m[2][2] * d->pos[2] + m[2][3];
    f32 cx = proj[0][0] * x + proj[0][1] * y + proj[0][2] * z + proj[0][3];
    f32 cy = proj[1][0] * x + proj[1][1] * y + proj[1][2] * z + proj[1][3];
    f32 cz = proj[2][0] * x + proj[2][1] * y + proj[2][2] * z + proj[2][3];
    f32 cw = proj[3][0] * x + proj[3][1] * y + proj[3][2] * z + proj[3][3];
    /* GX viewport inside the 640x480 EFB, kept linear in clip space so clipping still works;
       NDC y points up in GX and in SDL_GPU (its Vulkan backend flips the viewport itself);
       z runs -1 (near) .. 0 (far) in GX and 0 .. 1 in SDL_GPU */
    f32 vx = viewport[0], vy = viewport[1], vw = viewport[2], vh = viewport[3];
    /* Capture replay supplies its own viewport; cube faces also mirror GX X. */
    v->pos[0] = capture_view() ? (env_face >= 0 ? -cx : cx) : cx * (vw / EFB_W) + cw * ((2 * vx + vw) / EFB_W - 1);
    v->pos[1] = capture_view() ? cy : cy * (vh / EFB_H) - cw * ((2 * vy + vh) / EFB_H - 1);
    v->pos[2] = (cz + cw) * (viewport[5] - viewport[4]) + viewport[4] * cw;
    v->pos[3] = cw;
    f32 n[3] = {0, 0, 1};
    if (d->has_nrm) {
        f32(*nm)[3] = nrm_mtx[d->mtx];
        for (u32 i = 0; i < 3; i++)
            n[i] = nm[i][0] * d->nrm[0] + nm[i][1] * d->nrm[1] + nm[i][2] * d->nrm[2];
    }
    for (u32 i = 0; i < 3; i++)
        v->nrm[i] = n[i];
    v->eye_z = -z;
    v->flags = 0;
    view[0] = x, view[1] = y, view[2] = z;
}

static void shade_vertex(const Decoded *d, PortGfxVertex *v, const f32 view[3])
{
    f32 n[3] = {v->nrm[0], v->nrm[1], v->nrm[2]};
    for (u32 c = 0; c < 2; c++)
        light_channel(d, c, view, n, v->color[c], v->color[0]);
    for (u32 k = 0; k < PORT_GFX_TEX_COORDS; k++) {
        if (used_coords & (1u << k)) {
            gen_texcoord(d, v->color[0], k, v->tc[k]);
        } else {
            v->tc[k][0] = v->tc[k][1] = 0;
            v->tc[k][2] = 1;
        }
    }
}

static void fill_clip(float clip[4][4])
{
    /* clip represents to_clip's projection followed by GX viewport/depth mapping. */
    for (u32 j = 0; j < 4; j++) {
        f32 cx = proj[0][j], cy = proj[1][j], cz = proj[2][j], cw = proj[3][j];
        clip[0][j] = capture_view() ? (env_face >= 0 ? -cx : cx) : cx * (viewport[2] / EFB_W) +
                        cw * ((2 * viewport[0] + viewport[2]) / EFB_W - 1);
        clip[1][j] = capture_view() ? cy : cy * (viewport[3] / EFB_H) -
                        cw * ((2 * viewport[1] + viewport[3]) / EFB_H - 1);
        clip[2][j] = (cz + cw) * (viewport[5] - viewport[4]) + viewport[4] * cw;
        clip[3][j] = cw;
    }
}

#include "../src/mod/variant_mesh.h"
#include "dobj.h"
#include "joint.h"

extern void HSD_JObjDispAll(HSD_JObj *, float (*)[4], u32, u32);

static HSD_JObj *mesh_joint(HSD_JObj *joint, const unsigned char *path, unsigned depth)
{
    for (unsigned i = 0; joint && i < depth; i++) {
        joint = joint->child;
        for (unsigned n = 0; joint && n < path[i]; n++) joint = joint->next;
    }
    return joint;
}

void port_vs_display(int id, HSD_JObj *root, float view[3][4])
{
    enum { JOBJ_HIDDEN = 1 << 4 };
    if (!view && HSD_CObjGetCurrent()) view = HSD_CObjGetViewingMtxPtr(HSD_CObjGetCurrent());
    HSD_JObj *hidden[32];
    HSD_DObj *objects[32];
    int count = 0, parts = 0;
    for (const VsMesh *m = port_vs_mesh(id); m; m = m->next) {
        if (!m->replace) continue;
        HSD_JObj *j = mesh_joint(root, m->path, m->depth);
        if (!j) continue;
        if (m->replace == 2) {
            HSD_JObj *target = mesh_joint(root, m->target, m->target_depth);
            if (!target || (target->flags & (0x20 | 0x4000))) continue; /* particle or spline */
            HSD_DObj *obj = target->display_object;
            for (unsigned k = 0; obj && k < m->object; ++k) obj = obj->next;
            if (obj && !(obj->flags & 1) && parts < 32) {
                objects[parts++] = obj;
                obj->flags |= 1;
            }
            continue;
        }
        if (j && !(j->flags & JOBJ_HIDDEN) && count < 32) {
            hidden[count++] = j;
            j->flags |= JOBJ_HIDDEN;
        }
    }
    HSD_JObjDispAll(root, 0, 7, 0);
    while (parts) objects[--parts]->flags &= ~1u;
    while (count) hidden[--count]->flags &= ~JOBJ_HIDDEN;
    if (view) port_vs_draw_mesh(id, root, view);
}

static void draw_attachment(const VsMesh *mesh, HSD_JObj *root, float view[3][4],
                            const VsMaterial *mat, unsigned begin)
{
    HSD_JObj *joint = mesh_joint(root, mesh->path, mesh->depth);
    if (!joint) return;
    port_gx_flush();
    /* Single opaque vertex-color stage, independent of the previous model's TEV. */
    static const PortGfxTev solid = {
        .stage = {{0xfff | GX_CC_RASC << 12 | 0x1ffu << 16 | GX_CA_RASA << 25,
                   1 << 5 | 1 << 13, 0xff}},
        .swap = {{0, 1, 2, 3}}, .misc = {1, 7 | 7 << 3}, .fog = {0, 1}
    };
    const float widen = (portrait_capture || capture_view()) ? 1.f : port_gfx_widen();
    PortGfxState state = {
        .portrait = portrait_capture,
        .z_compare = 1, .z_func = 3, .z_update = 1, .color_update = 1, .alpha_update = 1,
        .kind = PORT_GFX_KIND_ZOID, .wide = widen > 1.f, .tev = &solid,
        .owner_root = root, .perspective = 1, .shadow_cascade = shadow_cascade + 1,
        .env_face = env_face + 1, .particle_bank = 0xffff
    };
    static const PortGfxTev textured = {
        .stage = {{GX_CC_ZERO | GX_CC_TEXC << 4 | GX_CC_RASC << 8 | GX_CC_ZERO << 12 |
                   0x1ffu << 16 | GX_CA_RASA << 25, 1 << 5 | 1 << 13, 0}},
        .swap = {{0, 1, 2, 3}}, .misc = {1, 7 | 7 << 3}, .fog = {0, 1}
    };
    if (mat->texture && shadow_cascade < 0) {
        const VsTexture *t = mat->texture;
        PortGfxTexDesc desc = {
            .data = t->tiles, .fmt = t->cmpr ? GX_TF_CMPR : GX_TF_RGBA8, .width = t->width, .height = t->height,
            .levels = 1, .wrap_s = GX_REPEAT, .wrap_t = GX_REPEAT,
            .min_filter = GX_LINEAR, .mag_filter = GX_LINEAR
        };
        state.tex[0] = port_gfx_texture(&desc);
        if (state.tex[0]) state.tev = &textured;
    }
    memcpy(state.scissor, pstate.scissor, sizeof state.scissor);
    float clip[4][4], model[3][4], animated[3][4];
    float (*pose)[4] = joint->matrix;
    if (mesh->has_pitch && mesh->salvo_part) {
        port_vs_pitch_matrix(joint, animated);
        pose = animated;
    }
    fill_clip(clip);
    for (int r = 0; r < 3; r++)
        for (int c = 0; c < 4; c++)
            model[r][c] = view[r][0]*pose[0][c] + view[r][1]*pose[1][c] +
                          view[r][2]*pose[2][c] + (c == 3 ? view[r][3] : 0);
    PortGfxVertex batch[192] = {0};
    unsigned used = 0;
    for (unsigned i = begin; i < mat->end; i += 3) {
        float eye[3][3];
        for (int n = 0; n < 3; n++) {
            const float *p = mesh->xyz[i+n];
            for (int r = 0; r < 3; r++)
                eye[n][r] = model[r][0]*p[0]+model[r][1]*p[1]+model[r][2]*p[2]+model[r][3];
        }
        float a[3], b[3], normal[3], sq = 0;
        for (int k = 0; k < 3; k++) {
            a[k] = eye[1][k]-eye[0][k];
            b[k] = eye[2][k]-eye[0][k];
        }
        for (int k = 0; k < 3; k++) {
            int x = (k+1)%3, y = (k+2)%3;
            normal[k] = a[x]*b[y]-a[y]*b[x];
            sq += normal[k]*normal[k];
        }
        if (!(sq > 1e-16f)) continue;
        float len = __builtin_sqrtf(sq);
        for (int k = 0; k < 3; k++) normal[k] /= len;
        /* Approximate the scalar finish with a broad or narrow view-space highlight. */
        const float metal = mat->metallic / 255.f, rough = mat->roughness / 255.f;
        float spec = .9165f*normal[2] + .36f*normal[1] - .174f*normal[0];
        spec = spec > 0 ? spec : 0;
        float broad = spec*spec;
        broad *= broad;
        float sharp = broad*broad;
        sharp *= sharp;
        sharp *= sharp;
        const float light = .67f + .29f*normal[1] + .16f*normal[2] - .10f*normal[0]
            - .12f*metal + (.12f + .5f*metal)*(sharp*(1-rough) + .35f*broad*rough);
        for (int n = 0; n < 3; n++) {
            PortGfxVertex *v = &batch[used++];
            for (int r = 0; r < 4; r++)
                v->pos[r] = clip[r][0]*eye[n][0]+clip[r][1]*eye[n][1]+clip[r][2]*eye[n][2]+clip[r][3];
            v->pos[0] /= widen;
            v->eye_z = -eye[n][2];
            memcpy(v->nrm, normal, sizeof normal);
            v->tc[0][0] = mesh->uv[i+n][0];
            v->tc[0][1] = mesh->uv[i+n][1];
            v->tc[0][2] = 1;
            for (int k = 0; k < 3; k++) {
                float c = mat->rgb[k]*light;
                v->color[0][k] = c > 255 ? 255 : (u8)c;
            }
            v->color[0][3] = 255;
        }
        if (used == 192) {
            port_gfx_draw(GX_TRIANGLES, batch, used, &state);
            used = 0;
        }
    }
    if (used) port_gfx_draw(GX_TRIANGLES, batch, used, &state);
}

void port_vs_draw_mesh(int id, HSD_JObj *root, float view[3][4])
{
    for (const VsMesh *mesh = port_vs_mesh(id); mesh; mesh = mesh->next)
        for (unsigned i = 0; i < mesh->groups; ++i)
            draw_attachment(mesh, root, view, &mesh->materials[i], i ? mesh->materials[i-1].end : 0);
}

static void fill_xform(PortGfxXform *x)
{
    memset(x, 0, sizeof *x);
    /* xf_mem is read by to_clip and gen_texcoord. */
    memcpy(x->xf_mem, xf_mem, sizeof xf_mem);
    /* nrm_mtx is read by to_clip. */
    memset(x->nrm_mtx, 0, sizeof x->nrm_mtx);
    for (u32 m = 0; m < 10; m++)
        for (u32 r = 0; r < 3; r++)
            for (u32 c = 0; c < 3; c++)
                x->nrm_mtx[m][r][c] = nrm_mtx[m][r][c];
    /* post_mem is read by gen_texcoord. */
    memcpy(x->post_mem, post_mem, sizeof post_mem);

    /* light color/a/k/pos/dir are read by light_sum. */
    for (u32 i = 0; i < 8; i++) {
        memcpy(x->light[i][0], lights[i].color, sizeof lights[i].color);
        memcpy(x->light[i][1], lights[i].a, sizeof lights[i].a);
        memcpy(x->light[i][2], lights[i].k, sizeof lights[i].k);
        memcpy(x->light[i][3], lights[i].pos, sizeof lights[i].pos);
        memcpy(x->light[i][4], lights[i].dir, sizeof lights[i].dir);
    }
    /* channel enable/amb_src/mat_src/diff_fn/attn_fn/light_mask are read by light_channel and light_sum. */
    for (u32 i = 0; i < 4; i++) {
        x->channel[i][0] = chans[i].enable;
        x->channel[i][1] = chans[i].amb_src;
        x->channel[i][2] = chans[i].mat_src;
        x->channel[i][3] = chans[i].diff_fn | ((int)chans[i].attn_fn << 8) |
                           ((int)chans[i].light_mask << 16);
    }
    /* chan_count is read by light_channel. */
    memset(x->chan_count, 0, sizeof x->chan_count);
    x->chan_count[0] = num_chans;
    /* mat_color and amb_color are read by light_channel. */
    for (u32 c = 0; c < 2; c++)
        for (u32 k = 0; k < 4; k++) {
            x->mat_color[c][k] = mat_color[c][k];
            x->amb_color[c][k] = amb_color[c][k];
        }
    /* texgen func/src/mtx/normalize/post are read by gen_texcoord. */
    for (u32 i = 0; i < 8; i++) {
        x->texgen[i][0] = texgen[i].func | ((int)texgen[i].src << 8);
        x->texgen[i][1] = texgen[i].mtx;
        x->texgen[i][2] = texgen[i].normalize;
        x->texgen[i][3] = texgen[i].post >= 64 ? texgen[i].post - 64 : 61;
    }
    /* used_coords is read by to_clip. */
    memset(x->used_coords, 0, sizeof x->used_coords);
    x->used_coords[0] = used_coords;
    x->used_coords[1] = num_texgens;

    fill_clip(x->clip);
}

static PortGfxXform cur_xform;
static u32 xform_gen = 1;
int xform_dirty = 1;

void mark_xform_dirty(void) { xform_dirty = 1; }

static void to_clip(const Decoded *d, PortGfxVertex *v, int depth_only)
{
    f32 view[3];
    to_clip_pos(d, v, view);
    if (!depth_only)
        shade_vertex(d, v, view);
    else {
        memset(v->color, 0, sizeof v->color);
        memset(v->tc, 0, sizeof v->tc);
    }
}

static void raw_from_decoded(const Decoded *d, PortGfxRawVertex *r)
{
    /* pos/nrm are read by the raw transform and lighting reference. */
    r->pos[0] = d->pos[0]; r->pos[1] = d->pos[1]; r->pos[2] = d->pos[2]; r->pos[3] = 1;
    r->nrm[0] = d->nrm[0]; r->nrm[1] = d->nrm[1]; r->nrm[2] = d->nrm[2]; r->nrm[3] = 0;
    /* color is the packed CLR0/CLR1 read by raw lighting and texgen. */
    for (u32 c = 0; c < 2; c++)
        r->color[c] = (u32)d->color[c][0] << 24 | (u32)d->color[c][1] << 16 |
                      (u32)d->color[c][2] << 8 | d->color[c][3];
    /* uv is read by gen_texcoord. */
    for (u32 i = 0; i < 8; i++) {
        r->uv[i][0] = d->uv[i][0]; r->uv[i][1] = d->uv[i][1];
        r->uv[i][2] = 0; r->uv[i][3] = 0;
    }
    /* mtx and texmtx are read by to_clip and gen_texcoord. */
    r->mtx = (int)d->mtx;
    for (u32 i = 0; i < 8; i++)
        r->texmtx[i] = d->texmtx[i];
    /* flags carry has_nrm, has_color[0], has_color[1], and has_tex for raw decoding. */
    r->flags[0] = (unsigned)d->has_nrm;
    r->flags[1] = (unsigned)d->has_color[0];
    r->flags[2] = (unsigned)d->has_color[1];
    r->flags[3] = d->has_tex;
}

/* Lines and points are quads on the hardware: a line widens across its minor axis on screen
   (horizontally when it runs more up than across, vertically otherwise), a point is a square
   around its vertex; both have line_width / point_size sixths of an EFB pixel. With texture
   offsets enabled, the coordinate grows by the offset across the quad: on the widened side of
   a line, rightwards and downwards on a point. They are never culled. */
static const f32 tex_offset_value[8] = {0, 1 / 16.0f, 1 / 8.0f, 1 / 4.0f, 1 / 2.0f, 1, 1, 1};
static PortGfxVertex quads[1024];

static void offset_vertex(PortGfxVertex *v, f32 dx, f32 dy, u32 coords, f32 ds, f32 dt)
{
    v->pos[0] += dx * v->pos[3];
    v->pos[1] += dy * v->pos[3];
    for (u32 k = 0; k < PORT_GFX_TEX_COORDS; k++)
        if (coords & (1u << k)) {
            v->tc[k][0] += ds * v->tc[k][2];
            v->tc[k][1] += dt * v->tc[k][2];
        }
}

static void draw_lines_points(u32 prim, u32 count)
{
    u8 cull = pstate.cull;
    u32 n = 0;
    pstate.cull = GX_CULL_NONE;
    if (prim == GX_POINTS) {
        f32 hx = point_size / 6.0f / EFB_W, hy = point_size / 6.0f / EFB_H;
        f32 off = tex_offset_value[point_tex_offset & 7];
        u32 coords = point_offset_coords;
        for (u32 i = 0; i < count; i++) {
            PortGfxVertex *q = &quads[n];
            q[0] = q[1] = q[2] = q[3] = out[i];
            offset_vertex(&q[0], -hx, hy, coords, 0, 0);
            offset_vertex(&q[1], hx, hy, coords, off, 0);
            offset_vertex(&q[2], hx, -hy, coords, off, off);
            offset_vertex(&q[3], -hx, -hy, coords, 0, off);
            if ((n += 4) == sizeof(quads) / sizeof(quads[0]))
                port_gfx_draw(GX_QUADS, quads, (int)n, &pstate), n = 0;
        }
    } else {
        f32 off = tex_offset_value[line_tex_offset & 7];
        u32 coords = line_offset_coords;
        u32 step = prim == GX_LINES ? 2 : 1;
        for (u32 i = 0; i + 1 < count; i += step) {
            const PortGfxVertex *a = &out[i], *b = &out[i + 1];
            if (a->pos[3] == 0 || b->pos[3] == 0)
                continue;
            f32 dx = (b->pos[0] / b->pos[3] - a->pos[0] / a->pos[3]) * EFB_W;
            f32 dy = (b->pos[1] / b->pos[3] - a->pos[1] / a->pos[3]) * EFB_H;
            f32 ox = 0, oy = 0;
            if ((dy < 0 ? -dy : dy) > (dx < 0 ? -dx : dx))
                ox = line_width / 6.0f / EFB_W;
            else
                oy = line_width / 6.0f / EFB_H;
            PortGfxVertex *q = &quads[n];
            q[0] = q[1] = *a;
            q[2] = q[3] = *b;
            offset_vertex(&q[0], -ox, -oy, coords, 0, 0);
            offset_vertex(&q[1], ox, oy, coords, off, 0);
            offset_vertex(&q[2], ox, oy, coords, off, 0);
            offset_vertex(&q[3], -ox, -oy, coords, 0, 0);
            if ((n += 4) == sizeof(quads) / sizeof(quads[0]))
                port_gfx_draw(GX_QUADS, quads, (int)n, &pstate), n = 0;
        }
    }
    if (n)
        port_gfx_draw(GX_QUADS, quads, (int)n, &pstate);
    pstate.cull = cull;
}

void dl_raw_widen_rule(f32 *widen_out, f32 *shift_out, int *full_out)
{
    if (capture_view()) {
        *widen_out = 1.0f;
        *shift_out = 0.0f;
        *full_out = 0;
        return;
    }
    f32 widen = port_gfx_widen();
    int full = viewport[0] <= 1.0f && viewport[0] + viewport[2] >= 639.0f;
    int perspective_world = proj_type == GX_PERSPECTIVE &&
                           (!layer_2d || !frame_has_world);
    *full_out = full;
    *widen_out = widen > 1.001f && full && perspective_world ? widen : 1.0f;
    *shift_out = *widen_out > 1.0f && anchor && !frame_has_world ?
                 (f32)anchor * (1.0f - 1.0f / *widen_out) : 0.0f;
}

float port_gx_garage_widen(void)
{
    f32 widen_out;
    f32 shift_out;
    int full_out;
    dl_raw_widen_rule(&widen_out, &shift_out, &full_out);
    return shift_out == 0.0f ? widen_out : 0.0f;
}

static int prim_gpu_path;
const u8 *dl_current_list;

extern int port_garage_scene_active(void);
extern int port_garage_joint_is_cursor(const HSD_JObj *j);

int prim_setup(Reader *r, u32 prim)
{
    pstate.perspective = proj_type == GX_PERSPECTIVE;
    pstate.shadow_cascade = shadow_cascade + 1;
    pstate.env_face = env_face + 1;
    pstate.portrait = portrait_capture;
    /* The game often disables EFB alpha writes for its FARM passes. Portraits
       need opaque pixels to carry coverage over their transparent clear. */
    if (portrait_capture)
        pstate.alpha_update = 1;
    pstate.layer = capture_view() ? PORT_GFX_LAYER_WORLD :
                   proj_type == GX_ORTHOGRAPHIC || layer_2d ? PORT_GFX_LAYER_2D : PORT_GFX_LAYER_WORLD;
    const int garage_cursor = !capture_view() && port_garage_scene_active() &&
                              port_garage_joint_is_cursor(HSD_JObjGetCurrent());
    if (garage_cursor)
        pstate.layer = PORT_GFX_LAYER_2D;
    /* The upscaler's world LOD bias applies only to mipmapped textures of 3D world draws at
       the internal resolution. Shadow and environment captures, the garage/texture portraits
       (render targets with their own size), text probes and the 2D/HUD/menu layer keep the
       game's bias: they are not reconstructed from the low-resolution world image. */
    port_gfx_tex_world(!capture_view() && !portrait_capture && proj_type == GX_PERSPECTIVE &&
                       pstate.layer == PORT_GFX_LAYER_WORLD && !text_probe && !vn_layout);
    pstate.tev = port_gx_tev(pstate.tex, &used_coords, shadow_cascade >= 0);
    /* The mount cursor tests against the Zoid, but its native fallback draws
       into the same EFB as the garage. Leave the world's depth intact for AO
       and shadows. Compute this per primitive so it cannot leak to the next draw. */
    /* Story illustrations fill the color backdrop. Keep the camera's
       depth state for portraits and dialog drawn after the illustration. */
    const int backdrop = vn_backdrop && !capture_view();
    pstate.z_compare = backdrop ? 0 : gx_z_compare;
    pstate.z_update = backdrop || garage_cursor ? 0 : gx_z_update;
    pstate.interp_cut = !capture_view() && pstate.layer == PORT_GFX_LAYER_WORLD ? camera_cut() : 0;
    int gpu_candidate = port_config_gpu_tl() == 1 && !vn_layout && !edge_fill &&
                        pstate.layer == PORT_GFX_LAYER_WORLD &&
                        (proj_type == GX_PERSPECTIVE || shadow_cascade >= 0) &&
                        (prim == GX_TRIANGLES || prim == GX_TRIANGLESTRIP ||
                         prim == GX_TRIANGLEFAN || prim == GX_QUADS) &&
                        !text_probe && pstate.cull != GX_CULL_ALL &&
                        !port_menu_capture_possible();
    /* HSD's current joint distinguishes instances of the same mesh. The display-list
       address distinguishes primitive streams within it. Immediate draws without an
       owner (particles, transient effects) have no reliable temporal identity. */
    primitive_source = 0;
    if (!capture_view()) {
        primitive_source = (u64)HSD_JObjGetCurrent();
        if (primitive_source || r->p) {
            primitive_source = (primitive_source ^ (u64)r->p) * 1099511628211ull;
            primitive_source = (primitive_source ^ (u64)arrays[GX_VA_POS]) * 1099511628211ull;
            primitive_source |= 1;
        }
    }
    return gpu_candidate;
}

static void prepare_xform(f32 raw_widen, f32 raw_shift)
{
    if (xform_dirty || cur_xform.used_coords[0] != (int)used_coords ||
        cur_xform.wide[0] != raw_widen || cur_xform.wide[1] != raw_shift) {
        fill_xform(&cur_xform);
        cur_xform.wide[0] = raw_widen;
        cur_xform.wide[1] = raw_shift;
        ++xform_gen;
        xform_dirty = 0;
    }
}

// A validated display list shares one material and transform. Keep its
// triangles in source order and fall back when the matrix binding changes.
static int dl_prepare_mesh(DlEntry *entry)
{
    const DlPrim *parts = dl_prims(entry);
    if (!entry->packed_count) {
        u32 count = 0;
        for (u32 i = 0; i < entry->prim_count; ++i)
            count += port_gfx_triangle_vertices(parts[i].prim, parts[i].count);
        if (port_gfx_mesh_reserve(count, &entry->packed_offset))
            entry->packed_count = count;
        return 0;
    }
    PortGfxGpuVertex *out = port_gfx_mesh_vertices(entry->packed_offset, entry->packed_count);
    if (!out) return 0;
    PortGfxGpuVertex *vertices = out;
    for (u32 i = 0; i < entry->prim_count; ++i) {
        const DlPrim *part = &parts[i];
        const PortGfxRawVertex *raw = (const PortGfxRawVertex *)(dl_arena + part->offset);
        port_gfx_pack_triangles(part->prim, raw, part->count, out);
        out += port_gfx_triangle_vertices(part->prim, part->count);
    }
    entry->packed_matrix = cur_mtx;
    if (entry->uses_current_mtx)
        for (u32 i = 0; i < entry->packed_count; ++i) vertices[i].pos[3] = (float)cur_mtx;
    entry->packed_ready = 1;
    return 1;
}

int dl_replay_mesh(DlEntry *entry, f32 widen, f32 shift)
{
    if (!entry->packed_ready && !dl_prepare_mesh(entry)) return 0;
    if (entry->uses_current_mtx && entry->packed_matrix != (int)cur_mtx) return 0;
    const DlPrim *first = dl_prims(entry);
    Reader setup = {entry->list + first->source_offset, entry->list + entry->nbytes, 0, 0};
    if (!prim_setup(&setup, first->prim)) return 0;
    pstate.wide = widen > 1.0f;
    prepare_xform(widen, shift);
    return port_gfx_draw_mesh(entry->packed_offset, entry->packed_count, &pstate, &cur_xform,
                              capture_view() ? 0 : primitive_source, xform_gen);
}

int prim_gpu_route(u32 prim, PortGfxRawVertex *raw, u32 count,
                          f32 raw_widen, f32 raw_shift, int raw_full, int preflight, PortGfxRawRange *range)
{
    int gpu_tl = preflight || (port_config_gpu_tl() == 1 && !vn_layout && !edge_fill && pstate.layer == PORT_GFX_LAYER_WORLD &&
                 (proj_type == GX_PERSPECTIVE || shadow_cascade >= 0) && prim < GX_LINES && !text_probe &&
                 (prim == GX_TRIANGLES || prim == GX_TRIANGLESTRIP ||
                  prim == GX_TRIANGLEFAN || prim == GX_QUADS) &&
                 pstate.cull != GX_CULL_ALL &&
                 (capture_view() || port_gfx_widen() <= 1.001f || !raw_full || raw_widen > 1.0f));
    if (!gpu_tl)
        return 0;
    prepare_xform(raw_widen, raw_shift);
    port_gfx_draw_raw((int)prim, raw, (int)count, &pstate, &cur_xform,
                      capture_view() ? 0 : primitive_source, xform_gen, range);
    return 1;
}

s32 decode_prim(Reader *r, u32 prim, u32 fmt, u32 count)
{
    Decoded d;
    int caster_log = 0;
    extern int port_garage_portrait_bounds_active(void);
#ifdef ENABLE_DEBUG_MENU
    extern int port_csm_caster_log_active(void);
    extern void port_csm_caster_vertex(const float *);
    extern void port_garage_portrait_bounds_vertex(void *, const float *);
    caster_log = port_csm_caster_log_active();
    if (caster_log) port_log("CSM primitive %u count=%u\n", prim, count);
#endif
    const int dumping = port_zoid_dump_active();
    if (dumping) port_zoid_dump_primitive(prim);
    u32 source_offset = dl_current_list && r->p >= dl_current_list ?
                        (u32)(r->p - dl_current_list) : 0;
    prim_gpu_path = 0;
    if (count > MAX_PRIM_VERTS)
        count = MAX_PRIM_VERTS;
    int gpu_candidate = prim_setup(r, prim);
#ifdef ENABLE_DEBUG_MENU
    /* The usual GPU-TL shortcut skips decoded vertices. Force the small FARM
       Zoid/weapon pass through the decoder so the fitted portrait camera has
       real mesh bounds, while retaining the original draw and materials. */
    const int measure_portrait = port_garage_portrait_bounds_active();
    if (measure_portrait)
        gpu_candidate = 0;
#endif
    /* Capture triangles don't need CPU clip positions for anchoring or matching. */
    if (capture_view() && gpu_candidate && !caster_log) {
        for (u32 i = 0; i < count; i++) {
            read_vertex(r, fmt, &d);
            if (r->bad)
                return 0;
            raw_from_decoded(&d, &raw_out[i]);
            raw_out[i].source = 0;
        }
        pstate.wide = 0;
        prim_gpu_path = prim_gpu_route(prim, raw_out, count, 1.0f, 0.0f, 0, 1, 0);
        goto cache_prim;
    }
    const int build_raw = port_config_gpu_tl() == 1;
    const int depth_only = shadow_cascade >= 0 && port_tev_alpha_always_passes(pstate.tev->misc[1]);
    for (u32 i = 0; i < count; i++) {
        read_vertex(r, fmt, &d);
        if (r->bad)
            return 0;
#ifdef ENABLE_DEBUG_MENU
        if (caster_log) {
            float view_pos[3];
            const float (*m)[4] = &xf_mem[d.mtx * 3];
            for (int a = 0; a < 3; ++a)
                view_pos[a] = m[a][0]*d.pos[0] + m[a][1]*d.pos[1] +
                              m[a][2]*d.pos[2] + m[a][3];
            port_csm_caster_vertex(view_pos);
        }
        if (!caster_log && measure_portrait) {
            float view_pos[3];
            const float (*m)[4] = &xf_mem[d.mtx * 3];
            for (int a = 0; a < 3; ++a)
                view_pos[a] = m[a][0]*d.pos[0] + m[a][1]*d.pos[1] +
                              m[a][2]*d.pos[2] + m[a][3];
            port_garage_portrait_bounds_vertex(HSD_JObjGetCurrent(), view_pos);
        }
#endif
        if (dumping) {
            const f32 default_normal[3] = {0, 1, 0}, default_uv[2] = {0, 0};
            port_zoid_dump_vertex(d.pos, d.has_nrm ? d.nrm : default_normal,
                                  (d.has_tex & 1) ? d.uv[0] : default_uv, d.mtx);
        }
        if (gpu_candidate) {
            to_clip_pos(&d, &out[i], shade_view[i]);
            shade_out[i] = d;
        } else {
            to_clip(&d, &out[i], depth_only);
        }
        if (build_raw) {
            raw_from_decoded(&d, &raw_out[i]);
            raw_out[i].source = out[i].source;
        }
    }
    /* Measure the model font using the fixed reference glyph, before menu capture
       or widescreen anchoring. No reference glyph is submitted to the GPU. */
    if (text_probe) {
        for (u32 i=0;i<count;i++) if (out[i].pos[3]>0.00001f) {
            float x=720.f*(1+out[i].pos[0]/out[i].pos[3]);
            float y=594.f*(1-out[i].pos[1]/out[i].pos[3]);
            if (x<text_probe->x0) text_probe->x0=x;
            if (x>text_probe->x1) text_probe->x1=x;
            if (y<text_probe->y0) text_probe->y0=y;
            if (y>text_probe->y1) text_probe->y1=y;
        }
        return 1;
    }
    /* Capture native menu coordinates before either widening or the legacy HUD anchor. */
    pstate.wide = 0;
    if (!capture_view() && (prim >= GX_LINES || pstate.cull != GX_CULL_ALL) &&
        port_menu_capture_primitive(prim,out,count,&pstate))
        return 1;
    /* Widescreen. A perspective view over the whole viewport sees more at the sides (x squeezed
       by the wider target, so shapes keep their proportions; anything inside the 4:3 view lands
       on the same pixels as before, which keeps the points the game projects itself, such as
       lock-on marks, over what they mark). That is the world, and the 3D scenes of the menus and
       the garage (frames with no view marked as the world). Draws that cover the whole 4:3 width
       (backgrounds, fades, flashes) are stretched over the whole picture instead. The rest (HUD,
       text, shadow maps, partial viewports) keeps its 4:3 pixels in the middle. */
    f32 raw_widen = 1.0f, raw_shift = 0.0f;
    int raw_full = 0;
    dl_raw_widen_rule(&raw_widen, &raw_shift, &raw_full);
    {
        f32 widen = port_gfx_widen();
        int full = viewport[0] <= 1.0f && viewport[0] + viewport[2] >= 639.0f;
        pstate.wide = 0;
        if (!capture_view() && widen > 1.001f && full &&
            (hud_full_width || vn_layout == PORT_GX_VN_BACKGROUND || vn_layout == PORT_GX_VN_DIALOG_FRAME)) {
            pstate.wide = 1;
            // The illustration covers the display without changing proportions.
            if (vn_layout == PORT_GX_VN_BACKGROUND)
                for (u32 i = 0; i < count; ++i)
                    out[i].pos[1] *= widen;
        } else if (!capture_view() && widen > 1.001f && full && !vn_layout) {
            f32 lo = 1e30f, hi = -1e30f;
            for (u32 i = 0; i < count; i++)
                if (out[i].pos[3] > 1e-6f) {
                    f32 x = out[i].pos[0] / out[i].pos[3];
                    lo = x < lo ? x : lo;
                    hi = x > hi ? x : hi;
                }
            int persp = proj_type == GX_PERSPECTIVE;
            if (persp && (pstate.layer == PORT_GFX_LAYER_WORLD || !frame_has_world)) {
                if (edge_fill && !frame_has_world && lo <= -0.98f && hi >= 0.98f) {
                    /* Edge fill: a draw spanning the whole 4:3 width is stretched over the whole
                       picture instead of being squeezed with the rest of the scene. */
                    pstate.wide = 1;
                } else {
                    pstate.wide = 1;
                    raw_widen = widen;
                    for (u32 i = 0; i < count; i++)
                        out[i].pos[0] /= widen;
                    /* HUD anchoring. A perspective 3D menu scene (a frame with no view marked as the
                       world) is squeezed by the division above to fill the wide picture. Moving it E
                       picture pixels to its edge is (1 - 1/widen) in clip space, since the wide
                       viewport is widen times the 4:3 one. The world itself (layer WORLD in a frame
                       with a world view) keeps its squeeze and is not moved. Edge fill instead sends
                       a draw touching a 4:3 side to that side of the picture and centres the rest. */
                    int side = edge_fill && !frame_has_world ?
                               (lo <= -0.98f ? -1 : (hi >= 0.98f ? 1 : 0)) : anchor;
                    if (side && !frame_has_world) {
                        f32 shift = (f32)side * (1.0f - 1.0f / widen);
                        raw_shift = shift;
                        for (u32 i = 0; i < count; i++)
                            out[i].pos[0] += shift * out[i].pos[3];
                    }
                }
            } else if (lo <= -0.98f && hi >= 0.98f && pstate.kind != PORT_GFX_KIND_MOVIE)
                pstate.wide = 1; /* stretched */
            else if (anchor) {
                /* HUD anchoring. A draw that keeps its 4:3 pixels in the middle (the 2D HUD, text)
                   is moved E picture pixels to its edge, which is (widen - 1) in the 4:3 region's
                   clip space; it is then drawn with the wide viewport (x divided by widen, wide =
                   1) so the shifted part is not clipped at the 4:3 region's edge. */
                f32 shift = (f32)anchor * (widen - 1.0f);
                for (u32 i = 0; i < count; i++)
                    out[i].pos[0] = (out[i].pos[0] + shift * out[i].pos[3]) / widen;
                pstate.wide = 1;
            }
        }
    }
    if (prim >= GX_LINES)
        draw_lines_points(prim, count);
    else if (pstate.cull != GX_CULL_ALL) {
        prim_gpu_path = build_raw && prim_gpu_route(prim, raw_out, count, raw_widen, raw_shift, raw_full, 0, 0);
        if (gpu_candidate && !prim_gpu_path)
            for (u32 i = 0; i < count; i++)
                shade_vertex(&shade_out[i], &out[i], shade_view[i]);
        if (!prim_gpu_path)
            port_gfx_draw((int)prim, out, (int)count, &pstate);
    }
cache_prim:
    if (dl_building) {
        if (!prim_gpu_path || dl_build.prim_count == DL_CACHE_MAX_PRIMS ||
            count > (DL_CACHE_ARENA_SIZE - dl_arena_used) / sizeof(PortGfxRawVertex)) {
            dl_build_valid = 0;
        } else {
            if (!dl_arena)
                dl_arena = (u8 *)port_alloc(DL_CACHE_ARENA_SIZE);
            if (!dl_arena) {
                dl_build_valid = 0;
            } else {
                DlPrim *cp = &dl_build_prims[dl_build.prim_count++];
                cp->range = (PortGfxRawRange){0};
                dl_build.used_fmt |= (u8)(1u << fmt);
                cp->offset = dl_arena_used;
                cp->count = count;
                cp->prim = prim;
                cp->fmt = fmt;
                cp->source_offset = source_offset;
                if (dl_build.uses_current_mtx)
                    for (u32 v = 0; v < count; ++v)
                        for (u32 j = 0; j < 3; ++j) {
                            f32 p = raw_out[v].pos[j];
                            dl_build.mins[j] = __builtin_fminf(dl_build.mins[j], p);
                            dl_build.maxs[j] = __builtin_fmaxf(dl_build.maxs[j], p);
                        }
                memcpy(dl_arena + dl_arena_used, raw_out, count * sizeof(PortGfxRawVertex));
                dl_arena_used += count * sizeof(PortGfxRawVertex);
            }
        }
    }
    return 1;
}

static void decode_pending(void)
{
    Reader r = {0, 0, pending.start, 0};
    pending.active = 0;
    decode_prim(&r, pending.prim, pending.fmt, pending.count);
}

