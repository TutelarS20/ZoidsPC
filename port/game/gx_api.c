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
#include "zoid_dump.h"
#include "gx_geom_state.h"
extern int net_zoids_arena_active(void);

/* ---- API: vertex format ------------------------------------------------------------------ */
void GXClearVtxDesc(void)
{
    flush();
    for (u32 i = 0; i < 26; i++)
        vcd[i] = GX_NONE;
}

void GXSetVtxDesc(GXAttr attr, GXAttrType type)
{
    flush();
    if (attr == GX_VA_NBT) /* normals, binormals and tangents */
        attr = GX_VA_NRM;
    if ((u32)attr < 26)
        vcd[attr] = (u8)type;
}

void GXSetVtxAttrFmt(u32 format, GXAttr attr, GXCompCnt count, GXCompType type, u8 fraction)
{
    flush();
    if (attr == GX_VA_NBT) /* count is GX_NRM_NBT or GX_NRM_NBT3 */
        attr = GX_VA_NRM;
    if (format < 8 && (u32)attr < 26) {
        vat[format][attr].cnt = (u8)count;
        vat[format][attr].type = (u8)type;
        vat[format][attr].frac = fraction;
    }
}

void GXSetArray(GXAttr attr, const void *base, u8 stride)
{
    flush();
    if (attr == GX_VA_NBT)
        attr = GX_VA_NRM;
    if ((u32)attr < 26) {
        arrays[attr] = base;
        strides[attr] = stride;
    }
}

/* ---- API: primitives --------------------------------------------------------------------- */
static void record_owner(int list)
{
    HSD_JObj *j = shadow_cascade < 0 && proj_type == GX_ORTHOGRAPHIC ? HSD_JObjGetCurrent() : 0;
    while (j && j->parent) j=j->parent;
    pstate.owner_root=j;
    pstate.display_list=list;
}

void GXBegin(GXPrimitive primitive, GXVtxFmt format, u16 count)
{
    flush();
    record_owner(0);
    u32 n = vertex_cells((u32)format & 7) * count;
    if (cell_pos + n > PORT_GX_CELLS)
        cell_pos = 0;
    pending.active = count != 0;
    pending.prim = (u8)primitive;
    pending.fmt = (u8)format & 7;
    pending.count = count;
    pending.start = cell_pos;
    pending.end = cell_pos + n;
}

static float shadow_min_extent_ndc;

/* Unlike a stage joint's pivot, these bounds cover the whole cached mesh.
   They are only usable for rigid lists with a single position matrix. */
static int dl_has_rigid_bounds(const DlEntry *e)
{
    if (!e->uses_current_mtx)
        return 0;
    for (u32 j = 0; j < 3; ++j)
        if (!__builtin_isfinite(e->mins[j]) || !__builtin_isfinite(e->maxs[j]) ||
            e->mins[j] > e->maxs[j])
            return 0;
    return 1;
}

static int dl_outside_perspective(const DlEntry *e, const f32 (*m)[4],
                                  f32 widen, f32 shift, f32 margin)
{
    for (u32 axis = 0; axis < 2; ++axis) {
        for (int sign = -1; sign <= 1; sign += 2) {
            const f32 scale = axis == 0 ? 1.0f / widen : 1.0f;
            const f32 offset = axis == 0 ? shift : 0.0f;
            const f32 side = sign * scale * proj[axis][axis];
            const f32 forward = (margin + sign * offset) * proj[3][2] +
                                sign * scale * proj[axis][2];
            f32 hi = side * m[axis][3] + forward * m[2][3] + sign * scale * proj[axis][3];
            for (u32 j = 0; j < 3; ++j) {
                const f32 a = side * m[axis][j] + forward * m[2][j];
                hi += a * (a < 0.0f ? e->mins[j] : e->maxs[j]);
            }
            if (hi < -0.01f)
                return 1;
        }
    }
    return 0;
}

static int dl_outside_capture(const DlEntry *e)
{
    if ((env_face < 0 && (shadow_cascade < 0 || proj_type != GX_ORTHOGRAPHIC)) ||
        !dl_has_rigid_bounds(e))
        return 0;
    const f32 (*m)[4] = &xf_mem[cur_mtx * 3];
    if (env_face >= 0)
        return proj_type == GX_PERSPECTIVE && dl_outside_perspective(e, m, 1.0f, 0.0f, 1.0f);
    int tiny = shadow_cascade >= 2 && shadow_min_extent_ndc > 0.0f;
    for (u32 i = 0; i < 3; ++i) {
        if (i == 2 && (viewport[4] != 0 || viewport[5] != 1))
            continue;
        f32 lo = m[i][3], hi = lo;
        for (u32 j = 0; j < 3; ++j) {
            f32 a = m[i][j] * e->mins[j], b = m[i][j] * e->maxs[j];
            lo += __builtin_fminf(a, b);
            hi += __builtin_fmaxf(a, b);
        }
        /* Test before the GX -1..0 depth remap. Leave room for rounding. */
        f32 a = lo * proj[i][i] + proj[i][3], b = hi * proj[i][i] + proj[i][3];
        if (__builtin_fminf(a, b) > (i == 2 ? 0.0001f : 1.0001f) ||
            __builtin_fmaxf(a, b) < -1.0001f)
            return 1;
        if (i < 2)
            tiny &= __builtin_fabsf((hi - lo) * proj[i][i]) < shadow_min_extent_ndc;
    }
    return tiny;
}

extern int port_config_interpolate(void);

static int dl_outside_stage_view(const DlEntry *e, f32 widen, f32 shift)
{
    // Scene interpolation can reuse the source from a slightly different camera.
    return pstate.kind == PORT_GFX_KIND_STAGE && !capture_view() && !layer_2d &&
        proj_type == GX_PERSPECTIVE && !port_config_interpolate() &&
        dl_has_rigid_bounds(e) &&
        dl_outside_perspective(e, &xf_mem[cur_mtx * 3], widen, shift, 1.08f);
}

void GXCallDisplayList(void *list, u32 nbytes)
{
    static s32 warned;
    static u32 cache_log_calls;
    static int last_gpu_tl = -1;
    flush();
    int gpu_tl = port_config_gpu_tl();
    if (last_gpu_tl != gpu_tl) {
        dl_cache_reset();
        last_gpu_tl = gpu_tl;
    }
    record_owner(1);
    if (++cache_log_calls == 60000) {
        cache_log_calls = 0;
        port_log("gx display-list cache: %u entries, %u hits, %u misses, %u rebuilds\n",
                 dl_cache_entries, dl_cache_hits, dl_cache_misses, dl_cache_rebuilds);
    }
    const u8 *list_bytes = (const u8 *)list;
    u64 key = dl_key_hash();
    u64 list_hash = dl_hash(list, nbytes, 0);
    dl_current_list = list_bytes;
    int caster_log = 0;
#ifdef ENABLE_DEBUG_MENU
    extern int port_csm_caster_log_active(void);
    caster_log = port_csm_caster_log_active();
#endif
    /* The display-list cache replays GPU vertices without passing through
       decode_prim. During the short FARM portrait bounds window we need the
       real decoded positions, so bypass both cache hits and early returns. */
    int portrait_bounds = 0;
#ifdef ENABLE_DEBUG_MENU
    portrait_bounds = port_garage_portrait_bounds_active();
#endif
    if (gpu_tl == 1 && !vn_layout && !edge_fill && !port_zoid_dump_active() && !caster_log && !portrait_bounds) {
        DlEntry *cached = dl_find(list_bytes, nbytes, key);
        if (cached && cached->list_hash == list_hash && dl_arrays_match(cached)) {
            int candidates = (capture_view() || (proj_type == GX_PERSPECTIVE && !layer_2d)) &&
                             pstate.cull != GX_CULL_ALL && !text_probe && !port_menu_capture_possible();
            for (u32 i = 0; candidates && !cached->packed_ready && i < cached->prim_count; i++) {
                u32 prim = dl_prims(cached)[i].prim;
                candidates = prim == GX_TRIANGLES || prim == GX_TRIANGLESTRIP ||
                             prim == GX_TRIANGLEFAN || prim == GX_QUADS;
            }
            if (candidates && cached->prim_count) {
                f32 raw_widen, raw_shift;
                int full;
                dl_raw_widen_rule(&raw_widen, &raw_shift, &full);
                if (dl_outside_capture(cached) || dl_outside_stage_view(cached, raw_widen, raw_shift)) {
                    dl_cache_hits++;
                    dl_current_list = 0;
                    return;
                }
                if (cached->prim_count > 1 && net_zoids_arena_active() &&
                    dl_replay_mesh(cached, raw_widen, raw_shift)) {
                    dl_cache_hits++;
                    dl_current_list = 0;
                    return;
                }
                int replayed = 1;
                for (u32 i = 0; i < cached->prim_count; i++) {
                     DlPrim *cp = &dl_prims(cached)[i];
                     Reader setup = {list_bytes + cp->source_offset, list_bytes + nbytes, 0, 0};
                    if (!prim_setup(&setup, cp->prim)) {
                        replayed = 0;
                        break;
                    }
                    pstate.wide = raw_widen > 1.0f;
                    PortGfxRawVertex *raw = (PortGfxRawVertex *)(dl_arena + cp->offset);
                    if (cached->uses_current_mtx && cp->count &&
                        raw[0].mtx != (int)cur_mtx) {
                        memcpy(dl_raw_scratch, raw, cp->count * sizeof(*raw));
                        for (u32 v = 0; v < cp->count; v++)
                            dl_raw_scratch[v].mtx = (int)cur_mtx;
                        raw = dl_raw_scratch;
                    }
                    prim_gpu_route(cp->prim, raw,
                                   cp->count, raw_widen, raw_shift, full, 1, &cp->range);
                }
                if (replayed) {
                    dl_cache_hits++;
                    dl_current_list = 0;
                    return;
                }
            }
        } else if (cached) {
            cached->valid = 0;
        }
        dl_cache_misses++;
    }
    dl_building = gpu_tl == 1;
    dl_build_valid = 1;
    u32 arena_start = dl_arena_used;
    memset(&dl_build, 0, sizeof dl_build);
    struct { u32 min, max, size; u8 seen; } index_track[26];
    memset(index_track, 0, sizeof index_track);
    dl_index_track = (void *)index_track;
    dl_build.list = list_bytes;
    dl_build.nbytes = nbytes;
    dl_build.key_hash = key;
    dl_build.list_hash = list_hash;
    dl_build.uses_current_mtx = vcd[GX_VA_PNMTXIDX] == GX_NONE;
    for (u32 j = 0; j < 3; ++j) {
        dl_build.mins[j] = __builtin_inff();
        dl_build.maxs[j] = -__builtin_inff();
    }
    Reader r = {list, (const u8 *)list + nbytes, 0, 0};
    while (r.p < r.end && !r.bad) {
        u32 cmd = rd(&r, 1);
        if (cmd == 0x00 || cmd == 0x48) /* NOP, invalidate vertex cache */
            continue;
        if (cmd >= 0x80 && cmd < 0xC0) {
            u32 count = rd(&r, 2);
            if (!decode_prim(&r, cmd & 0xF8, cmd & 7, count))
                break;
            continue;
        }
        if (cmd == 0x08) { r.p += 5; continue; }                     /* CP register */
        if (cmd == 0x61) { r.p += 4; continue; }                     /* BP register */
        if ((cmd & 0xE7) == 0x20) { r.p += 4; continue; }            /* indexed XF loads */
        if (cmd == 0x10) { u32 h = rd(&r, 4); r.p += 4 * ((h >> 16) + 1); continue; } /* XF */
        if (!warned) {
            warned = 1;
            port_log("gx: display list command 0x%02X not handled (list %p, %u bytes)\n", cmd, list, nbytes);
        }
        break;
    }
    if (r.bad && !warned_fmt) {
        warned_fmt = 1;
        port_log("gx: display list %p (%u bytes) ends inside a primitive\n", list, nbytes);
    }
    dl_building = 0;
    dl_current_list = 0;
    dl_index_track = 0;
    for (u32 a = 0; a < 26; a++)
        if (index_track[a].seen && arrays[a]) {
            u32 offset = index_track[a].min * strides[a];
            u32 size = (index_track[a].max - index_track[a].min) * strides[a] + index_track[a].size;
            dl_build.arrays[a].base = arrays[a];
            dl_build.arrays[a].offset = offset;
            dl_build.arrays[a].size = size;
            dl_build.arrays[a].hash = gxt_xxh64(arrays[a] + offset, size, 0);
        }
    dl_build.fmt_hash = dl_format_hash(dl_build.used_fmt);
    if (dl_build_valid && dl_build.prim_count && gpu_tl == 1 && !portrait_bounds) {
        dl_cache_insert(&dl_build);
        dl_cache_rebuilds++;
    } else
        dl_arena_used = arena_start;
}

/* ---- API: transform ---------------------------------------------------------------------- */
void GXLoadPosMtxImm(f32 mtx[3][4], u32 id)
{
    mark_xform_dirty();
    flush();
    if (id >= 30 || id % 3)
        return;
    for (u32 i = 0; i < 3; i++)
        for (u32 j = 0; j < 4; j++)
            xf_mem[id + i][j] = mtx[i][j];
}

/* texture matrices: ids below 64 share the position matrix memory (GX_TEXMTXn, or any row
   the game points a texgen at), 64 and up are post-transform matrices (GX_PTTEXMTXn) */
void GXLoadTexMtxImm(f32 mtx[][4], u32 id, GXTexMtxType type)
{
    mark_xform_dirty();
    flush();
    u32 rows = type == GX_MTX2x4 ? 2 : 3;
    f32(*mem)[4] = id < 64 ? xf_mem : post_mem;
    u32 row = id < 64 ? id : id - 64;
    for (u32 i = 0; i < rows && row + i < 64; i++)
        for (u32 j = 0; j < 4; j++)
            mem[row + i][j] = mtx[i][j];
}

void GXSetTexCoordGen2(GXTexCoordID coord, s32 func, s32 source, u32 matrix, u8 normalize, u32 post_matrix)
{
    mark_xform_dirty();
    flush();
    if ((u32)coord >= 8)
        return;
    texgen[coord].func = (u8)func;
    texgen[coord].src = (u8)source;
    texgen[coord].mtx = (u8)(matrix & 63);
    texgen[coord].normalize = normalize != 0;
    texgen[coord].post = (u8)post_matrix;
}

void GXSetNumTexGens(u8 count)
{
    mark_xform_dirty();
    flush();
    num_texgens = count;
}

void GXLoadNrmMtxImm(f32 mtx[3][4], u32 id)
{
    mark_xform_dirty();
    flush();
    if (id >= 30 || id % 3)
        return;
    for (u32 i = 0; i < 3; i++)
        for (u32 j = 0; j < 3; j++)
            nrm_mtx[id / 3][i][j] = mtx[i][j];
}

void GXSetCurrentMtx(u32 id)
{
    mark_xform_dirty();
    flush();
    cur_mtx = (id / 3) % 10;
}

void GXSetProjection(f32 mtx[4][4], GXProjectionType type)
{
    mark_xform_dirty();
    flush();
    for (u32 i = 0; i < 4; i++)
        for (u32 j = 0; j < 4; j++)
            proj[i][j] = 0;
    proj_type = (u32)type;
    proj[0][0] = mtx[0][0];
    proj[1][1] = mtx[1][1];
    proj[2][2] = mtx[2][2];
    proj[2][3] = mtx[2][3];
    if (type == GX_PERSPECTIVE) {
        proj[0][2] = mtx[0][2];
        proj[1][2] = mtx[1][2];
        proj[3][2] = -1;
        proj_params[0] = mtx[0][0]; proj_params[1] = mtx[0][2];
        proj_params[2] = mtx[1][1]; proj_params[3] = mtx[1][2];
    } else {
        proj[0][3] = mtx[0][3];
        proj[1][3] = mtx[1][3];
        proj[3][3] = 1;
        proj_params[0] = mtx[0][0]; proj_params[1] = mtx[0][3];
        proj_params[2] = mtx[1][1]; proj_params[3] = mtx[1][3];
    }
    proj_params[4] = mtx[2][2];
    proj_params[5] = mtx[2][3];
}

void GXGetProjectionv(f32 *ptr)
{
    ptr[0] = (f32)proj_type;
    for (u32 i = 0; i < 6; i++)
        ptr[i + 1] = proj_params[i];
}

/* world point to screen coordinates with a matrix, GXGetProjectionv and GXGetViewportv values
   (the SDK's computation, src/sdk/gx/transform.c) */
void GXProject(f32 x, f32 y, f32 z, f32 mtx[3][4], f32 *pm, f32 *vp, f32 *sx, f32 *sy, f32 *sz)
{
    f32 ex = mtx[0][3] + ((mtx[0][2] * z) + ((mtx[0][0] * x) + (mtx[0][1] * y)));
    f32 ey = mtx[1][3] + ((mtx[1][2] * z) + ((mtx[1][0] * x) + (mtx[1][1] * y)));
    f32 ez = mtx[2][3] + ((mtx[2][2] * z) + ((mtx[2][0] * x) + (mtx[2][1] * y)));
    f32 xc, yc, zc, wc;
    if (pm[0] == 0.0f) {
        xc = (ex * pm[1]) + (ez * pm[2]);
        yc = (ey * pm[3]) + (ez * pm[4]);
        zc = pm[6] + (ez * pm[5]);
        wc = 1.0f / -ez;
    } else {
        xc = pm[2] + (ex * pm[1]);
        yc = pm[4] + (ey * pm[3]);
        zc = pm[6] + (ez * pm[5]);
        wc = 1.0f;
    }
    *sx = (vp[2] / 2.0f) + (vp[0] + (wc * (xc * vp[2] / 2.0f)));
    *sy = (vp[3] / 2.0f) + (vp[1] + (wc * (-yc * vp[3] / 2.0f)));
    *sz = vp[5] + (wc * (zc * (vp[5] - vp[4])));
}

void GXSetViewport(f32 left, f32 top, f32 wd, f32 ht, f32 nearz, f32 farz)
{
    mark_xform_dirty();
    flush();
    viewport[0] = left;
    viewport[1] = top;
    viewport[2] = wd;
    viewport[3] = ht;
    viewport[4] = nearz;
    viewport[5] = farz;
}

void GXSetViewportJitter(f32 left, f32 top, f32 wd, f32 ht, f32 nearz, f32 farz, u32 field)
{
    mark_xform_dirty();
    (void)field;
    GXSetViewport(left, top, wd, ht, nearz, farz);
}

void GXGetViewportv(f32 *vp)
{
    for (u32 i = 0; i < 6; i++)
        vp[i] = viewport[i];
}

void GXSetScissor(u32 left, u32 top, u32 wd, u32 ht)
{
    flush();
    pstate.scissor[0] = (u16)left;
    pstate.scissor[1] = (u16)top;
    pstate.scissor[2] = (u16)wd;
    pstate.scissor[3] = (u16)ht;
}

void GXGetScissor(u32 *left, u32 *top, u32 *wd, u32 *ht)
{
    *left = pstate.scissor[0];
    *top = pstate.scissor[1];
    *wd = pstate.scissor[2];
    *ht = pstate.scissor[3];
}

/* ---- API: pixel state -------------------------------------------------------------------- */
void GXSetCullMode(GXCullMode mode)
{
    flush();
    pstate.cull = (u8)mode;
}

void GXGetCullMode(s32 *mode) { *mode = pstate.cull; }

void GXSetZMode(u8 compare, GXCompare function, u8 update)
{
    flush();
    gx_z_compare = compare;
    pstate.z_func = (u8)function;
    gx_z_update = update;
}

void GXSetBlendMode(GXBlendMode mode, GXBlendFactor source, GXBlendFactor destination, GXLogicOp operation)
{
    (void)operation;
    flush();
    pstate.blend_mode = (u8)mode;
    pstate.blend_src = (u8)source;
    pstate.blend_dst = (u8)destination;
}

void GXSetColorUpdate(u8 enable)
{
    flush();
    pstate.color_update = enable;
}

/* The EFB starts as RGB8_Z24, which has no alpha: alpha writes are dropped and the clear
   color's alpha is 1, so destination alpha (blending, alpha copies) reads 1 as it did. */
u8 port_gx_efb_alpha;
static u8 alpha_update_req = 1;

void GXSetAlphaUpdate(u8 enable)
{
    flush();
    alpha_update_req = enable;
    pstate.alpha_update = enable && port_gx_efb_alpha;
}

/* RGB565_Z16 (antialiased modes) and RGBA6_Z24 also lower the color precision; the port keeps
   8 bits a channel */
void GXSetPixelFmt(GXPixelFmt pixel_format, GXZFmt16 depth_format)
{
    (void)depth_format;
    flush();
    port_gx_efb_alpha = pixel_format == GX_PF_RGBA6_Z24;
    pstate.alpha_update = alpha_update_req && port_gx_efb_alpha;
    port_gx_clear_update();
}

/* ---- API: lighting channels and lights ------------------------------------------------- */
void GXSetNumChans(u8 count)
{
    mark_xform_dirty();
    flush();
    num_chans = count > 2 ? 2 : count;
}

void GXSetChanCtrl(GXChannelID channel, u8 enable, s32 ambient_source, s32 material_source, u32 light_mask,
                   s32 diffuse_function, s32 attenuation_function)
{
    mark_xform_dirty();
    flush();
    /* GX_COLOR0A0 / GX_COLOR1A1 set the color and the alpha channel */
    u32 first = channel == GX_COLOR0A0 ? 0 : channel == GX_COLOR1A1 ? 1 : (u32)channel;
    if (first >= 4)
        return;
    for (u32 c = first; c < 4; c += 2) {
        Chan *ch = &chans[c];
        ch->enable = enable != 0;
        ch->amb_src = (u8)ambient_source;
        ch->mat_src = (u8)material_source;
        ch->light_mask = (u8)light_mask;
        /* the SDK: no diffuse term with specular attenuation */
        ch->diff_fn = attenuation_function == GX_AF_SPEC ? GX_DF_NONE : (u8)diffuse_function;
        ch->attn_fn = (u8)attenuation_function;
        if (channel != GX_COLOR0A0 && channel != GX_COLOR1A1)
            break;
    }
}

static void set_chan_color(u8 (*regs)[4], GXChannelID channel, GXColor color)
{
    mark_xform_dirty();
    flush();
    u32 c = channel == GX_COLOR0 || channel == GX_ALPHA0 || channel == GX_COLOR0A0 ? 0 : 1;
    if (channel != GX_ALPHA0 && channel != GX_ALPHA1) {
        regs[c][0] = color.r;
        regs[c][1] = color.g;
        regs[c][2] = color.b;
    }
    if (channel != GX_COLOR0 && channel != GX_COLOR1)
        regs[c][3] = color.a;
}

void GXSetChanMatColor(GXChannelID channel, GXColor color) { set_chan_color(mat_color, channel, color); }
void GXSetChanAmbColor(GXChannelID channel, GXColor color) { set_chan_color(amb_color, channel, color); }

/* GXLightObj is opaque, 64 bytes; the SDK's layout (src/sdk/gx/light.c) */
typedef struct PortLightObj {
    u32 reserved[3];
    u8 color[4];
    f32 a[3], k[3], pos[3], dir[3];
} PortLightObj;
_Static_assert(sizeof(PortLightObj) <= sizeof(GXLightObj), "GXLightObj too small");

void GXInitLightAttn(GXLightObj *obj, f32 a0, f32 a1, f32 a2, f32 k0, f32 k1, f32 k2)
{
    PortLightObj *l = (PortLightObj *)obj;
    l->a[0] = a0, l->a[1] = a1, l->a[2] = a2;
    l->k[0] = k0, l->k[1] = k1, l->k[2] = k2;
}

extern f32 cosf(f32);

/* the SDK's spot and distance attenuation presets */
void GXInitLightSpot(GXLightObj *obj, f32 cutoff, s32 func)
{
    PortLightObj *l = (PortLightObj *)obj;
    f32 a0 = 1, a1 = 0, a2 = 0, d;
    if (cutoff <= 0.0f || cutoff > 90.0f)
        func = GX_SP_OFF;
    f32 cr = cosf((3.1415927f * cutoff) / 180.0f);
    switch (func) {
    case GX_SP_FLAT: a0 = -1000.0f * cr, a1 = 1000.0f, a2 = 0; break;
    case GX_SP_COS: a0 = -cr / (1.0f - cr), a1 = 1.0f / (1.0f - cr), a2 = 0; break;
    case GX_SP_COS2: a0 = 0, a1 = -cr / (1.0f - cr), a2 = 1.0f / (1.0f - cr); break;
    case GX_SP_SHARP:
        d = (1.0f - cr) * (1.0f - cr);
        a0 = (cr * (cr - 2.0f)) / d, a1 = 2.0f / d, a2 = -1.0f / d;
        break;
    case GX_SP_RING1:
        d = (1.0f - cr) * (1.0f - cr);
        a0 = (-4.0f * cr) / d, a1 = (4.0f * (1.0f + cr)) / d, a2 = -4.0f / d;
        break;
    case GX_SP_RING2:
        d = (1.0f - cr) * (1.0f - cr);
        a0 = 1.0f - (2.0f * cr * cr) / d, a1 = (4.0f * cr) / d, a2 = -2.0f / d;
        break;
    default: break;
    }
    l->a[0] = a0, l->a[1] = a1, l->a[2] = a2;
}

void GXInitLightDistAttn(GXLightObj *obj, f32 ref_dist, f32 ref_br, s32 func)
{
    PortLightObj *l = (PortLightObj *)obj;
    f32 k0 = 1, k1 = 0, k2 = 0;
    if (ref_dist < 0.0f || ref_br <= 0.0f || ref_br >= 1.0f)
        func = GX_DA_OFF;
    switch (func) {
    case GX_DA_GENTLE: k1 = (1.0f - ref_br) / (ref_br * ref_dist); break;
    case GX_DA_MEDIUM:
        k1 = (0.5f * (1.0f - ref_br)) / (ref_br * ref_dist);
        k2 = (0.5f * (1.0f - ref_br)) / (ref_br * ref_dist * ref_dist);
        break;
    case GX_DA_STEEP: k2 = (1.0f - ref_br) / (ref_br * ref_dist * ref_dist); break;
    default: break;
    }
    l->k[0] = k0, l->k[1] = k1, l->k[2] = k2;
}

void GXInitLightPos(GXLightObj *obj, f32 x, f32 y, f32 z)
{
    PortLightObj *l = (PortLightObj *)obj;
    l->pos[0] = x, l->pos[1] = y, l->pos[2] = z;
}

/* stored negated, as the SDK does (the hardware takes the direction towards the light) */
void GXInitLightDir(GXLightObj *obj, f32 nx, f32 ny, f32 nz)
{
    PortLightObj *l = (PortLightObj *)obj;
    l->dir[0] = -nx, l->dir[1] = -ny, l->dir[2] = -nz;
}

void GXInitLightColor(GXLightObj *obj, GXColor color)
{
    PortLightObj *l = (PortLightObj *)obj;
    l->color[0] = color.r, l->color[1] = color.g, l->color[2] = color.b, l->color[3] = color.a;
}

void GXLoadLightObjImm(GXLightObj *obj, GXLightID id)
{
    mark_xform_dirty();
    const PortLightObj *l = (const PortLightObj *)obj;
    u32 i = 0;
    flush();
    while (i < 7 && !(id & (1 << i)))
        i++;
    Light *t = &lights[i];
    for (u32 k = 0; k < 4; k++)
        t->color[k] = l->color[k] / 255.0f;
    for (u32 k = 0; k < 3; k++) {
        t->a[k] = l->a[k], t->k[k] = l->k[k];
        t->pos[k] = l->pos[k], t->dir[k] = l->dir[k];
    }
}

/* ---- API: copies ------------------------------------------------------------------------- */
void GXCopyDisp(void *destination, u8 clear)
{
    (void)destination;
    flush();
    port_zoid_dump_finish();
#ifdef __ANDROID__
    extern void port_android_frame_clock(void);
    port_android_frame_clock();
#endif
    port_gfx_copy_disp(clear);
    camera_frame++;
    layer_2d = 1;
    frame_has_world = 0;
    anchor = 0;
    vn_layout = PORT_GX_VN_OFF;
    hud_full_width = 0;
    edge_fill = 0;
    vn_backdrop = 0;
}

/* ---- API: lines and points -------------------------------------------------------------- */
void GXSetLineWidth(u8 width, GXTexOffset offset)
{
    flush();
    line_width = width;
    line_tex_offset = (u8)offset;
}

void GXSetPointSize(u8 size, GXTexOffset offset)
{
    flush();
    point_size = size;
    point_tex_offset = (u8)offset;
}

void GXEnableTexOffsets(GXTexCoordID coord, u8 line, u8 point)
{
    flush();
    if (coord >= PORT_GFX_TEX_COORDS)
        return;
    line_offset_coords = (u8)((line_offset_coords & ~(1u << coord)) | (line ? 1u << coord : 0));
    point_offset_coords = (u8)((point_offset_coords & ~(1u << coord)) | (point ? 1u << coord : 0));
}

/* The game code marks the draws of its particle system and of its effect models, so the
   renderer can tell them apart (PortGfxState.kind); the mark lasts until changed. */
void port_gx_set_kind(u32 kind)
{
    flush();
    pstate.kind = (u8)kind;
}

/* The game marks the particle being drawn with its texture identity (bank,
   texture group, pose and a per-particle seed). Flushing first closes the
   previous particle at the same point GXBegin would; the renderer keeps the
   values in the batch and classifies procedural smoke from them. */
void port_gx_set_particle_tex(u32 bank, u32 tex_group, u32 pose, u32 seed, u32 effect)
{
    flush();
    pstate.particle_bank = (unsigned short)bank;
    pstate.particle_group = (unsigned char)tex_group;
    pstate.particle_pose = (unsigned char)pose;
    pstate.particle_seed = (unsigned short)seed;
    pstate.particle_effect = (unsigned char)effect;
}

int port_gx_zoid_dump_view(void)
{
    return !capture_view() && proj_type == GX_PERSPECTIVE && !layer_2d && !text_probe;
}
void port_gx_shadow_begin(int cascade, float min_extent_ndc)
{
    flush();
    shadow_cascade = (s8)(cascade < 0 ? 0 : cascade > 3 ? 3 : cascade);
    shadow_min_extent_ndc = min_extent_ndc;
    mark_xform_dirty();
    port_gfx_shadow_set(shadow_cascade);
}
void port_gx_shadow_end(void)
{
    flush();
    shadow_cascade = -1;
    mark_xform_dirty();
    port_gfx_shadow_set(-1);
}
int port_gx_shadow_recording(void) { return shadow_cascade >= 0; }

void port_gx_portrait_begin(void)
{
    flush();
    portrait_capture = 1;
    mark_xform_dirty();
    port_gfx_portrait_set(1);
}
void port_gx_portrait_precache_begin(void)
{
    flush();
    portrait_capture = 2;
    mark_xform_dirty();
    port_gfx_portrait_set(2);
}
void port_gx_portrait_precache_end(void)
{
    flush();
    portrait_capture = 0;
    mark_xform_dirty();
    port_gfx_portrait_set(0);
}
void port_gx_portrait_end(void)
{
    flush();
    portrait_capture = 0;
    mark_xform_dirty();
    port_gfx_portrait_set(0);
}

void port_gx_env_set(int face)
{
    flush();
    env_face = (s8)face;
    xform_dirty = 1;
    port_gfx_env_set(face);
}
u32 port_gx_get_kind(void)
{
    return pstate.kind;
}

u32 port_gx_exchange_kind(u32 kind)
{
    u32 previous = pstate.kind;
    port_gx_set_kind(kind);
    return previous;
}

/* GX has no notion of 2D: the battle HUD is 3D models seen by their own perspective cameras,
   and the menus are 3D scenes made of panels. So a frame's drawing is 2D (the interface, at
   the display's resolution) unless the game code marks it as a view of the world: draw1
   marks the battle cameras' views, then the HUD and text after them as 2D again.
   Orthographic projections are 2D anyway. Each frame starts as 2D. */
void port_gx_set_layer(u32 layer)
{
    flush();
    layer_2d = layer == PORT_GFX_LAYER_2D;
    if (!layer_2d)
        frame_has_world = 1;
}

void port_gx_set_garage_world(int on)
{
    flush();
    layer_2d = !on;
}

/* HUD anchoring: push the following draws that keep 4:3 pixels in the middle toward an edge of
   the wide picture (-1 left, 0 centre, +1 right). decode_prim shifts them by the extra width
   on that side; GXCopyDisp resets the anchor to 0. */
void port_gx_set_anchor(int a)
{
    flush();
    anchor = a < -1 ? -1 : a > 1 ? 1 : a;
}

void port_gx_set_vn_layout(int layout)
{
    flush();
    vn_backdrop = layout == PORT_GX_VN_BACKGROUND;
    vn_layout = port_gfx_widen() > 1.001f ? (u8)layout : PORT_GX_VN_OFF;
}

void port_gx_set_hud_full_width(int enabled)
{
    flush();
    hud_full_width = enabled != 0;
}

/* Edge fill (VS III's next-battle preview): in a perspective menu scene a draw spanning the whole
   4:3 width is stretched over the wide picture, and a draw touching a 4:3 side is anchored to that
   side of the picture. Draws not touching an edge stay centred with their proportions. */
void port_gx_set_edge_fill(int enabled)
{
    flush();
    edge_fill = port_gfx_widen() > 1.001f && enabled != 0;
}

int port_gx_exchange_anchor(int a)
{
    int previous=anchor;
    port_gx_set_anchor(a);
    return previous;
}

static u16 copy_tex_src[4], copy_tex_w, copy_tex_h;
static u32 copy_tex_fmt;
static u8 copy_tex_mip;

void GXSetTexCopySrc(u16 left, u16 top, u16 width, u16 height)
{
    copy_tex_src[0] = left, copy_tex_src[1] = top;
    copy_tex_src[2] = width, copy_tex_src[3] = height;
}

void GXSetTexCopyDst(u16 width, u16 height, s32 format, u8 mipmap)
{
    copy_tex_w = width, copy_tex_h = height;
    copy_tex_fmt = (u32)format, copy_tex_mip = mipmap;
}

/* The copy is made on the GPU (port/src/gfx.c) and stays there: textures loaded from the
   destination sample it. The destination's bytes get full intensity (white, opaque), what
   the game's user (the HSD shadow pass, src/sdk/shadow/shadow.c) draws around the
   silhouettes; they mark the memory as the copy's until something else writes it. */
void GXCopyTex(void *destination, u8 clear)
{
    PortGfxCopy c = {destination, 0, {0}, copy_tex_fmt, copy_tex_mip != 0, clear != 0};
    flush();
    memcpy(c.src, copy_tex_src, sizeof c.src);
    if (destination && copy_tex_w && copy_tex_h) {
        c.size = GXGetTexBufferSize(copy_tex_w, copy_tex_h, copy_tex_fmt, 0, 1);
        memset(destination, 0xFF, c.size);
    }
    port_gfx_copy_tex(&c);
}
