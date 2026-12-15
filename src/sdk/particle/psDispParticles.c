/* Reference:
 * https://github.com/doldecomp/melee/blob/master/src/sysdolphin/baselib/psdisp.c. */
#include "particle.h"
#include "appsrt.h"
#include "gx_attr.h"
#include "gx_light.h"
#include "gx_geometry.h"
#include "gx_pixel.h"
#include "gx_texture.h"
#include "gx_tev_api.h"
#include "gx_transform.h"
#include "gx_state.h"
#include "lobj.h"
#include "cobj.h"
#include "matrix.h"
#include "util.h"
#include "ps_disp_internal.h"

#define NULL 0

extern void getColorMatAmb(HSD_Particle *pp, GXColor *matCol, GXColor *ambCol);
extern void HSD_FogSet(void *fog);
extern void HSD_StateInvalidate(u32 flags);
extern void PSMTXInverse(Mtx src, Mtx inv);
extern void PSMTXRotAxisRad(Mtx m, Vec3 *axis, f32 rad);
extern void GXGetProjectionv(f32 *p);
extern void GXLoadPosMtxImm(f32 mtx[3][4], u32 id);

#define FLT_EPSILON 1.19209290e-07F

typedef struct {
    Mtx mtx;
} psdisp_Mtx;

typedef struct {
    void *lut;
    s32 fmt;
    s32 tlut_name;
    u16 n_entries;
} HSD_TlutDesc;

static char str_object_h[] = "object.h";
static char str_ref_count[] = "HSD_OBJ(o)->ref_count != HSD_OBJ_NOREF";
static u8 billboard_tex0_u8[] __attribute__((aligned(32))) = {
    0, 1, 0, 0, 1, 0, 1, 1, 1, 1, 1, 0, 0, 0, 0, 1,
    0, 0, 0, 1, 1, 1, 1, 0, 1, 0, 1, 1, 0, 1, 0, 0,
};
u8 psFrameNum = 123;
Mtx vmtx;
static Mtx rvmtx;
f32 prj[7];
static Mtx pvmtx;
static void *particleFog;
s32 prevPointSize;
s32 prevLineWidth;
static f32 rx0;
static f32 rx1;
static f32 ry0;
static f32 ry1;
static f32 rz0;
static f32 rz1;
s32 prevBlendMode;
static s32 prevChanCtrl;
static GXColor prevChanMat;
static GXColor prevChanAmb;
static GXColor prevColorPrim;
static GXColor prevColorEnv;
static GXColor prevColorMat;
volatile s32 currentMtx;

#ifdef ZOIDS_PORT64
extern int port_particle_cull_safe(void);
extern void port_gx_set_particle_tex(u32 bank, u32 tex_group, u32 pose, u32 seed, u32 effect);
extern float port_gfx_widen(void);
extern int port_cpu_prof_on(void);
extern double port_cpu_prof_ns(void);
extern void port_cpu_prof_add_ptcl(double ms);
#endif
#define GX_FALSE 0
#define GX_TRUE 1
#define GX_TEXMTX0 30
#define GX_PTIDENTITY 125
#define GX_TLUT0 0

typedef struct {
    f32 x;
    f32 y;
} Vec2;

static inline void psSetColor(GXColor* color, u8 value)
{
    color->r = value;
    color->g = value;
    color->b = value;
    color->a = value;
}

static inline void psSetupVtxFormat(GXVtxFmt format, int has_color,
                                    int has_texture, GXCompType texture_type)
{
    GXSetVtxAttrFmt(format, GX_VA_POS, GX_TEX_ST, GX_RGBA6, 0U);
    if (has_color) {
        GXSetVtxAttrFmt(format, GX_VA_CLR0, GX_TEX_ST, GX_RGBA8, 0U);
    }
    if (has_texture) {
        GXSetVtxAttrFmt(format, GX_VA_TEX0, GX_TEX_ST, texture_type, 0U);
    }
}

static inline void setupChanCtrl(HSD_Particle* pp)
{
    u32 chan_state = pp->kind & (DispLighting | Trail);

    if (chan_state != (u32) prevChanCtrl) {
        prevChanCtrl = chan_state;
        GXSetNumChans(1);
        switch (prevChanCtrl) {
        case Trail:
            GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_VTX, GX_SRC_VTX, 0,
                          GX_DF_NONE, GX_AF_NONE);
            break;
        case DispLighting:
            GXSetChanCtrl(GX_COLOR0, GX_TRUE, GX_SRC_REG, GX_SRC_REG,
                          HSD_LObjGetLightMaskDiffuse(), GX_DF_NONE,
                          HSD_LObjGetLightMaskAttnFunc() ? GX_AF_SPOT
                                                         : GX_AF_NONE);
            GXSetChanCtrl(GX_ALPHA0, GX_FALSE, GX_SRC_REG, GX_SRC_REG, 0,
                          GX_DF_NONE, GX_AF_NONE);
            break;
        case DispLighting | Trail:
            GXSetChanCtrl(GX_COLOR0, GX_TRUE, GX_SRC_REG, GX_SRC_REG,
                          HSD_LObjGetLightMaskDiffuse(), GX_DF_NONE,
                          HSD_LObjGetLightMaskAttnFunc() ? GX_AF_SPOT
                                                         : GX_AF_NONE);
            GXSetChanCtrl(GX_ALPHA0, GX_FALSE, GX_SRC_VTX, GX_SRC_VTX, 0,
                          GX_DF_NONE, GX_AF_NONE);
            break;
        default:
            GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_REG, 0,
                          GX_DF_NONE, GX_AF_NONE);
            break;
        }
        GXSetChanCtrl(GX_COLOR1A1, GX_FALSE, GX_SRC_REG, GX_SRC_REG, 0,
                      GX_DF_NONE, GX_AF_NONE);
    }
}

static inline void setupChanReg(HSD_Particle* pp)
{
    GXColor prim_color;
    GXColor amb_color;
    GXColor mat_color;
    HSD_LObj* lobj;

    if (pp->kind & DispLighting) {
        getColorMatAmb(pp, &mat_color, &amb_color);
        if (pp->kind & PrimEnv) {
            prim_color.r = prim_color.g = prim_color.b = 0xFF;
        } else {
            getColorPrimEnv(pp, &prim_color, &mat_color);
            amb_color.r = (u8) ((amb_color.r * prim_color.r) >> 8);
            amb_color.g = (u8) ((amb_color.g * prim_color.g) >> 8);
            amb_color.b = (u8) ((amb_color.b * prim_color.b) >> 8);
        }
        if (prim_color.r != prevChanMat.r || prim_color.g != prevChanMat.g ||
            prim_color.b != prevChanMat.b)
        {
            prevChanMat = prim_color;
            GXSetChanMatColor(GX_COLOR0, prevChanMat);
        }
        lobj = HSD_LObjGetActiveByID(GX_MAX_LIGHT);
        if (lobj != NULL) {
            HSD_MulColor(&amb_color, &lobj->color, &amb_color);
        } else {
            amb_color.r = amb_color.g = amb_color.b = 0;
        }
        if (amb_color.r != prevChanAmb.r || amb_color.g != prevChanAmb.g ||
            amb_color.b != prevChanAmb.b)
        {
            prevChanAmb = amb_color;
            GXSetChanAmbColor(GX_COLOR0, prevChanAmb);
        }
    }
}

static inline void setupTevReg(HSD_Particle* pp)
{
    GXColor prim_color;
    GXColor env_color;
    GXColor mat_color;
    GXColor amb_color;

    getColorPrimEnv(pp, &prim_color, &env_color);
    if ((pp->kind & PrimEnv) ||
        (!(pp->kind & DispLighting) && !(pp->kind & Trail)))
    {
        if (prevColorPrim.r != prim_color.r ||
            prevColorPrim.g != prim_color.g ||
            prevColorPrim.b != prim_color.b || prevColorPrim.a != prim_color.a)
        {
            prevColorPrim = prim_color;
            GXSetTevColor(GX_TEVREG0, prevColorPrim);
        }
        if (pp->kind & PrimEnv) {
            if (prevColorEnv.r != env_color.r ||
                prevColorEnv.g != env_color.g ||
                prevColorEnv.b != env_color.b || prevColorEnv.a != env_color.a)
            {
                prevColorEnv = env_color;
                GXSetTevColor(GX_TEVREG1, prevColorEnv);
            }
        } else if (prevColorEnv.r != 0 || prevColorEnv.g != 0 ||
                   prevColorEnv.b != 0 || prevColorEnv.a != 0)
        {
            prevColorEnv.r = prevColorEnv.g = prevColorEnv.b = prevColorEnv.a =
                0;
            GXSetTevColor(GX_TEVREG1, prevColorEnv);
        }
    }
    if (pp->kind & DispLighting) {
        getColorMatAmb(pp, &mat_color, &amb_color);
        if (pp->kind & PrimEnv) {
            if (prevColorMat.r != mat_color.r ||
                prevColorMat.g != mat_color.g ||
                prevColorMat.b != mat_color.b || prevColorMat.a != mat_color.a)
            {
                prevColorMat = mat_color;
                GXSetTevColor(GX_TEVREG2, prevColorMat);
            }
        } else {
            mat_color.a = (u8) ((mat_color.a * prim_color.a) >> 8);
            if (prevColorMat.r != mat_color.r ||
                prevColorMat.g != mat_color.g ||
                prevColorMat.b != mat_color.b || prevColorMat.a != mat_color.a)
            {
                prevColorMat = mat_color;
                GXSetTevColor(GX_TEVREG2, prevColorMat);
            }
        }
    }
}

static inline void setBlendMode(int blend_mode)
{
    if (prevBlendMode != blend_mode) {
        prevBlendMode = blend_mode;
        switch (blend_mode) {
        case 0:
            GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA,
                           GX_LO_CLEAR);
            break;
        case 1:
            GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_ONE,
                           GX_LO_CLEAR);
            break;
        default:
            OSReport("Particle:setBlendMode:Unknown mode\n");
            break;
        }
    }
}

static inline void psDispSubPoint(HSD_Particle* pp)
{
    u8 w;

    psSetCurrentMtx(GX_PNMTX0);
    w = (pp->size > 42.5) ? 255.0f : 6.0f * pp->size;
    if (prevPointSize != (s32) w) {
        prevPointSize = w;
        GXSetPointSize(w, GX_TO_ONE);
    }
    if (pp->kind & DispTexture) {
        setVtxDesc(0);
        GXBegin(GX_POINTS, GX_VTXFMT0, 1);
    } else {
        setVtxDesc(1);
        GXBegin(GX_POINTS, GX_VTXFMT1, 1);
    }
    GXPosition3f32(pp->pos.x, pp->pos.y, pp->pos.z);
    if (pp->kind & DispTexture) {
        GXTexCoord1x8(1);
    }
}

static inline void psDispSubPointTrail(HSD_Particle* pp)
{
    f32 x;
    f32 y;
    f32 z;
    GXColor color;
    u8 w;

    psSetCurrentMtx(GX_PNMTX0);
    w = (pp->size > 42.5) ? 255.0f : 6.0f * pp->size;
    if (prevLineWidth != (s32) w) {
        prevLineWidth = w;
        GXSetLineWidth(w, GX_TO_ONE);
    }
    if (pp->kind & Tornado) {
        calcTornadoLastPos(pp, &x, &y, &z);
    } else {
        x = pp->pos.x - pp->vel.x;
        y = pp->pos.y - pp->vel.y;
        z = pp->pos.z - pp->vel.z;
    }
    getClrTrail(pp, &color);
    if (pp->kind & DispTexture) {
        setVtxDesc(2);
        GXBegin(GX_LINES, GX_VTXFMT2, 2);
    } else {
        setVtxDesc(3);
        GXBegin(GX_LINES, GX_VTXFMT3, 2);
    }
    GXPosition3f32(x, y, z);
    GXColor4u8(color.r, color.g, color.b, (u8) ((f32) color.a * pp->trail));
    if (pp->kind & DispTexture) {
        GXTexCoord1x8(0);
    }
    GXPosition3f32(pp->pos.x, pp->pos.y, pp->pos.z);
    GXColor4u8(color.r, color.g, color.b, color.a);
    if (pp->kind & DispTexture) {
        GXTexCoord1x8(1);
    }
}

static inline int psPolyAbsLtF32(f32 value, f32 limit)
{
    *(s32*) &value &= 0x7FFFFFFF;
    return value < limit;
}

static inline void psDispSubMakePolygon(HSD_Particle* pp, u8* texform, f32 x,
                                        f32 y, f32 z, f32 x0, f32 y0, f32 z0,
                                        f32 x1, f32 y1, f32 z1, GXColor* color,
                                        f32* prev_x, f32* prev_y, f32* prev_z)
{
    Vec2 right;
    f32 right_z;
    Vec2 up;
    f32 up_z;
    u8* it = texform;
    f32 cx;

    right.x = x0;
    right.y = y0;
    right_z = z0;
    up.x = x1;
    up.y = y1;
    up_z = z1;

    psSetCurrentMtx(GX_PNMTX0);
    if (pp->kind & Trail) {
        if (pp->kind & Tornado) {
            calcTornadoLastPos(pp, prev_x, prev_y, prev_z);
        } else {
            *prev_x = x - pp->vel.x;
            *prev_y = y - pp->vel.y;
            *prev_z = z - pp->vel.z;
        }
        getClrTrail(pp, color);
        if (it == NULL) {
            if (pp->kind & DispTexture) {
                setVtxDesc(2);
                GXBegin(GX_QUADS, GX_VTXFMT2, 4);
            } else {
                setVtxDesc(3);
                GXBegin(GX_QUADS, GX_VTXFMT3, 4);
            }
            GXPosition3f32((*prev_x) - right.x, (*prev_y) - right.y,
                           (*prev_z) - right_z);
            {
                u8 a = color->a;
                u8 b = color->b;
                u8 g = color->g;
                u16 r = color->r;
                GXColor4u8(r, g, b, (u8) ((f32) a * pp->trail));
            }
            if (pp->kind & DispTexture) {
                u8 tex_base = (pp->kind >> 16) & 0xC;

                GXWGFifo.u8 = tex_base;
            }
            GXPosition3f32(x - up.x, y - up.y, z - up_z);
            {
                u8 a = color->a;
                u8 b = color->b;
                u8 g = color->g;
                u16 r = color->r;
                GXColor4u8(r, g, b, a);
            }
            if (pp->kind & DispTexture) {
                GXWGFifo.u8 = ((pp->kind >> 16) & 0xC) + 1;
            }
            GXPosition3f32(x + right.x, y + right.y, z + right_z);
            {
                u8 a = color->a;
                u8 b = color->b;
                u8 g = color->g;
                u16 r = color->r;
                GXColor4u8(r, g, b, a);
            }
            if (pp->kind & DispTexture) {
                GXWGFifo.u8 = ((pp->kind >> 16) & 0xC) + 2;
            }
            GXPosition3f32((*prev_x) + up.x, (*prev_y) + up.y,
                           (*prev_z) + up_z);
            {
                u8 a = color->a;
                f32 alpha = (f32) a * pp->trail;
                u8 b = color->b;
                u8 g = color->g;
                u16 r = color->r;
                GXColor4u8(r, g, b, (u8) alpha);
            }
            if (pp->kind & DispTexture) {
                GXWGFifo.u8 = ((pp->kind >> 16) & 0xC) + 3;
            }
        } else {
            f32 trail_alpha = 255.0f * (1.0f - pp->trail);
            f32 up_len = sqrtf(up.x * up.x + up.y * up.y + up_z * up_z);

            if (!psPolyAbsLtF32(up_len, FLT_MIN)) {
                f32 dz = z - (*prev_z);
                f32 dx = x - (*prev_x);
                f32 dy = y - (*prev_y);
                f32 xl = dx * dx;
                f32 yl = dy * dy;
                f32 zl = dz * dz;
                f32 segment_len = sqrtf(zl + (xl + yl));
                f32 ratio = segment_len / up_len;
                u32 primitive_count;

                if (ratio < 1.0f) {
                    ratio = 1.0f;
                }
                primitive_count = *(u32*) it;
                it += sizeof(u32);
                up.x *= ratio;
                up.y *= ratio;
                up_z *= ratio;
                for (; primitive_count != 0; primitive_count--) {
                    GXPrimitive primitive = it[0];
                    u8 count = it[1];
                    s32 i;

                    it += 4;
                    if (pp->kind & DispTexture) {
                        setVtxDesc(5);
                        GXBegin(primitive, GX_VTXFMT5, count);
                    } else {
                        setVtxDesc(3);
                        GXBegin(primitive, GX_VTXFMT3, count);
                    }
                    for (i = count; i > 0; i--) {
                        f32 s = *(f32*) &it[0];
                        f32 sx = 2.0f * (s - 0.5f);
                        f32 t;
                        f32 tx;
                        s32 converted_alpha;
                        s32 alpha;

                        if (pp->kind & TexFlipS) {
                            s = 1.0f - s;
                        }
                        t = *(f32*) &it[4];
                        it += 8;
                        alpha = (s32) (255.0f - t * trail_alpha);
                        converted_alpha = (s32) (255.0f - t * trail_alpha);
                        if (converted_alpha < 0) {
                            alpha = 0;
                        }
                        if (alpha > 0xFF) {
                            alpha = 0xFF;
                        }
                        tx = 2.0f * (t - 0.5f);
                        if (pp->kind & TexFlipT) {
                            t = 1.0f - t;
                        }
                        GXPosition3f32(up.x * tx + (right.x * sx + x),
                                       up.y * tx + (right.y * sx + y),
                                       up_z * tx + (right_z * sx + z));
                        GXColor4u8(color->r, color->g, color->b, alpha);
                        if (pp->kind & DispTexture) {
                            GXWGFifo.f32 = s;
                            GXWGFifo.f32 = t;
                        }
                    }
                }
            }
        }
    } else if (it == NULL) {
        if (pp->kind & DispTexture) {
            setVtxDesc(0);
            GXBegin(GX_QUADS, GX_VTXFMT0, 4);
        } else {
            setVtxDesc(1);
            GXBegin(GX_QUADS, GX_VTXFMT1, 4);
        }
        GXPosition3f32((cx = x - right.x), y - right.y, z - right_z);
        if (pp->kind & DispTexture) {
            GXWGFifo.u8 = (pp->kind >> 16) & 0xC;
        }
        GXPosition3f32((cx = x - up.x), y - up.y, z - up_z);
        if (pp->kind & DispTexture) {
            GXWGFifo.u8 = ((pp->kind >> 16) & 0xC) + 1;
        }
        GXPosition3f32((cx = x + right.x), y + right.y, z + right_z);
        if (pp->kind & DispTexture) {
            GXWGFifo.u8 = ((pp->kind >> 16) & 0xC) + 2;
        }
        GXPosition3f32(x + up.x, y + up.y, z + up_z);
        if (pp->kind & DispTexture) {
            GXWGFifo.u8 = ((pp->kind >> 16) & 0xC) + 3;
        }
    } else {
        u32 primitive_count = *(u32*) it;
        it += sizeof(u32);
        for (; primitive_count != 0; primitive_count--) {
            GXPrimitive primitive = it[0];
            u8 count = it[1];
            s32 i;

            it += 4;
            if (pp->kind & DispTexture) {
                setVtxDesc(4);
                GXBegin(primitive, GX_VTXFMT4, count);
            } else {
                setVtxDesc(1);
                GXBegin(primitive, GX_VTXFMT1, count);
            }
            for (i = count; i > 0; i--) {
                f32 s = *(f32*) &it[0];
                f32 sx = 2.0f * (s - 0.5f);
                f32 t;
                f32 tx;

                if (pp->kind & TexFlipS) {
                    s = 1.0f - s;
                }
                t = *(f32*) &it[4];
                it += 8;
                tx = 2.0f * (t - 0.5f);
                if (pp->kind & TexFlipT) {
                    t = 1.0f - t;
                }
                GXPosition3f32(x + right.x * sx + up.x * tx,
                               y + right.y * sx + up.y * tx,
                               z + right_z * sx + up_z * tx);
                if (pp->kind & DispTexture) {
                    GXWGFifo.f32 = s;
                    GXWGFifo.f32 = t;
                }
            }
        }
    }
    (void) (up.x + up.y + up_z);
}

static inline int psAbsLtF32(f32 value, f32 limit)
{
    *(s32*) &value &= 0x7FFFFFFF;
    return value < limit;
}

static inline int psAbsGtF32(f32 value, f64 limit)
{
    *(s32*) &value &= 0x7FFFFFFF;
    return value > limit;
}

static inline int psDispSubAbsLtF32(f32 value, f32 limit)
{
    return psAbsLtF32(value, limit);
}

static inline int psDispSubAbsGtF32(f32 value, f64 limit)
{
    return psAbsGtF32(value, limit);
}

static inline void psDispSub(HSD_Particle* pp, u8* texform)
{
    f32 right_y;
    f32 right_x;
    f32 right_z;
    f32 up_x;
    f32 up_y;
    f32 up_z;
    f32 angle;
    f32 x;
    f32 y;
    f32 z;

    x = pp->pos.x;
    y = pp->pos.y;
    z = pp->pos.z;
    if (texform != NULL) {
        right_x = rvmtx[0][0] * pp->size;
        up_x = -rvmtx[0][1] * pp->size;
        right_y = rvmtx[1][0] * pp->size;
        up_y = -rvmtx[1][1] * pp->size;
        right_z = rvmtx[2][0] * pp->size;
        up_z = -rvmtx[2][1] * pp->size;
    } else {
        right_x = rx0 * pp->size;
        up_x = rx1 * pp->size;
        right_y = ry0 * pp->size;
        up_y = ry1 * pp->size;
        right_z = rz0 * pp->size;
        up_z = rz1 * pp->size;
    }
    if ((pp->kind & Trail) || (pp->kind & DirVec)) {
        f32 x;
        f32 y;

        if (0.0f == prj[0]) {
            f32 prev_x;
            f32 prev_y;
            f32 prev_z;
            f32 w0inv;
            f32 w1inv;
            f32 pv13;
            f32 pv03;

            if (pp->kind & Tornado) {
                calcTornadoLastPos(pp, &prev_x, &prev_y, &prev_z);
            } else {
                prev_x = pp->pos.x - pp->vel.x;
                prev_y = pp->pos.y - pp->vel.y;
                prev_z = pp->pos.z - pp->vel.z;
            }
            w0inv = -1.0f / (vmtx[2][3] +
                 (vmtx[2][2] * pp->pos.z +
                  (vmtx[2][0] * pp->pos.x + vmtx[2][1] * pp->pos.y)));
            w1inv = -1.0f / (vmtx[2][3] + (vmtx[2][2] * prev_z +
                               (vmtx[2][0] * prev_x + vmtx[2][1] * prev_y)));
            pv03 = pvmtx[0][3];
            pv13 = pvmtx[1][3];
            x = w0inv * (pv03 + (pvmtx[0][2] * pp->pos.z +
                                 (((f32 *)pvmtx)[0] * pp->pos.x +
                                  pvmtx[0][1] * pp->pos.y))) -
                w1inv *
                    (pv03 + (pvmtx[0][2] * prev_z +
                             (pvmtx[0][0] * prev_x + pvmtx[0][1] * prev_y)));
            y = w0inv * (pv13 + (pvmtx[1][2] * pp->pos.z +
                                 (pvmtx[1][0] * pp->pos.x +
                                  pvmtx[1][1] * pp->pos.y))) -
                w1inv *
                    (pv13 + (pvmtx[1][2] * prev_z +
                             (pvmtx[1][0] * prev_x + pvmtx[1][1] * prev_y)));
        } else if (pp->kind & Tornado) {
            f32 prev_x;
            f32 prev_y;
            f32 prev_z;
            f32 dx;
            f32 dy;
            f32 dz;

            calcTornadoLastPos(pp, &prev_x, &prev_y, &prev_z);
            dx = pp->pos.x - prev_x;
            dy = pp->pos.y - prev_y;
            dz = pp->pos.z - prev_z;
            x = pvmtx[0][2] * dz + (pvmtx[0][0] * dx + pvmtx[0][1] * dy);
            y = pvmtx[1][2] * dz + (pvmtx[1][0] * dx + pvmtx[1][1] * dy);
        } else {
            x = pvmtx[0][2] * pp->vel.z +
                (pvmtx[0][0] * pp->vel.x + pvmtx[0][1] * pp->vel.y);
            y = pvmtx[1][2] * pp->vel.z +
                (pvmtx[1][0] * pp->vel.x + pvmtx[1][1] * pp->vel.y);
        }
        if (psDispSubAbsLtF32(y, FLT_MIN)) {
            angle = (x >= 0.0f) ? 1.5707964f : -1.5707964f;
        } else {
            angle = atan2f(x, y);
        }
        if (pp->kind & DirVec) {
            angle += pp->rotate;
        }
    } else {
        angle = pp->rotate;
    }
    if (psDispSubAbsGtF32(angle, 0.01)) {
        Mtx mtx;
        Vec3 axis;

        f32 rx = right_x;
        f32 ry = right_y;
        f32 rz = right_z;
        f32 ux = up_x;
        f32 uz = up_z;
        f32 uy = up_y;
        f32 ax;
        f32 ay;
        f32 az;

        ax = ry * uz - rz * uy;
        {
            f32 axis_y_product = rx * uz;
            ay = rz * ux - axis_y_product;
        }
        az = rx * uy - ry * ux;
        axis.x = ax;
        axis.y = ay;
        axis.z = az;
        PSMTXRotAxisRad(mtx, &axis, angle);
        right_x = mtx[0][2] * rz + (mtx[0][0] * rx + mtx[0][1] * ry);
        right_y = mtx[1][2] * rz + (mtx[1][0] * rx + mtx[1][1] * ry);
        right_z = mtx[2][2] * rz + (mtx[2][0] * rx + mtx[2][1] * ry);
        up_x = mtx[0][2] * uz + (mtx[0][0] * ux + mtx[0][1] * uy);
        up_y = mtx[1][2] * uz + (mtx[1][0] * ux + mtx[1][1] * uy);
        up_z = mtx[2][2] * uz + (mtx[2][0] * ux + mtx[2][1] * uy);
    }
    {
        GXColor color;
        f32 prev_x;
        f32 prev_y;
        f32 prev_z;

        psDispSubMakePolygon(pp, texform, x, y, z, right_x, right_y, right_z,
                             up_x, up_y, up_z, &color, &prev_x, &prev_y,
                             &prev_z);
    }
}

static inline void psUpdateBillboardAxes(const Mtx inv_view)
{
    f32 right_x;
    f32 up_x;
    f32 right_y;
    f32 up_y;
    f32 right_z;
    f32 up_z;

    right_x = inv_view[0][0];
    up_x = inv_view[0][1];
    rx0 = right_x + up_x;
    rx1 = right_x - up_x;
    right_y = inv_view[1][0];
    up_y = inv_view[1][1];
    ry0 = right_y + up_y;
    ry1 = right_y - up_y;
    right_z = inv_view[2][0];
    up_z = inv_view[2][1];
    rz0 = right_z + up_z;
    rz1 = right_z - up_z;
}

#if 1
#pragma push
#pragma inline_depth(3)
#endif
static void psDispParticlesBody(u32 target_link, u32 sw)
{
    s32 linkNo;
    u8* prevTex;
    u32 prevTexEdge;
    u32 prevMirror;
    u8 prevACmpParam1;
    u8 prevACmpParam2;
    s32 needs_setup;
    u16* prevLut;
    HSD_TlutDesc tlutdesc;
    void *lut;
    GXTexObj texObj;
    HSD_Particle* sorted_particles;
    HSD_Particle* non_edge_particles;
    s32 alpha_compare_mode;
    s32 prev_tex_interp_near;
    u32 prev_kind;
    HSD_Particle* pp;
#ifdef ZOIDS_PORT64
    int cull_on;
    f32 cull_limit;
    int particle_mark;
#endif

    alpha_compare_mode = 0;
    prev_tex_interp_near = 0;
    prevACmpParam1 = 0;
    prevACmpParam2 = 0xFF;
    needs_setup = 1;
    if (sw == 0) {
#ifdef ZOIDS_PORT64
        psStatsFrame();
#endif
        if (psFrameNum < 0xFF) {
            psFrameNum += 1;
            return;
        }
        psFrameNum = 1;
        return;
    }
#ifdef ZOIDS_PORT64
    /* The renderer decides whether dropping batches is pixel-exact (no
       interpolation, no upscaler and no half-resolution particle runs). */
    particle_mark = 0;
    cull_on = psCullActive() && port_particle_cull_safe();
    cull_limit = port_gfx_widen();
    if (!(cull_limit >= 1.0f))
        cull_limit = 1.0f;
    cull_limit += 0.01f;
#endif
    for (linkNo = 0; linkNo < 16; linkNo++) {
        if (target_link & (1 << linkNo)) {
            particleSort(linkNo, &sorted_particles, &non_edge_particles);
            switch (sw) {
            case 1:
                pp = sorted_particles;
                break;
            case 2:
                pp = non_edge_particles;
                break;
            default:
                continue;
            }
            while (pp != NULL) {
                HSD_PSTexGroup* tex_group = NULL;
                HSD_PSFormGroup* form_group = NULL;
                u8* form = NULL;
                void* image;
                u32 blend_mode;
                u8 alpha0;
                u8 alpha1;
                GXTexWrapMode wrap_s;
                f32 scale_s;
                f32 scale_t;
                GXTexFmt fmt;
                u8** tex_table;
                u32 width;
                u32 height;
                GXTexWrapMode wrap_t;

                if ((sw == 1) && !(pp->kind & TexEdge)) {
                    break;
                }
#ifdef ZOIDS_PORT64
                /* Preserve the simulation and its random sequence. Skip the
                   native sprite before GX setup, including for child emitters. */
                if (pp->effect_source == PS_REPLACED_BLAST) {
                    pp = pp->next;
                    continue;
                }
#endif
                if (!(pp->size < FLT_EPSILON)) {
                    if (needs_setup != 0) {
                        prevLut = NULL;
                        prevPointSize = -1;
                        prevTex = NULL;
                        prevLineWidth = -1;
                        prevChanCtrl = -1;
                        psSetupTevInvalidState();
                        prevMirror = (u32) -1;
                        prev_kind &= ~DispFog;
                        prevTexEdge = (u32) -1;
                        HSD_FogSet(NULL);
                        prevChanMat.r = prevChanMat.g = prevChanMat.b = 0xFF;
                        prevChanAmb.r = prevChanAmb.g = prevChanAmb.b = 0xFF;
                        prevChanMat.a = prevChanAmb.a = 0xFF;
                        GXSetChanMatColor(GX_COLOR0A0, prevChanMat);
                        GXSetChanAmbColor(GX_COLOR0A0, prevChanAmb);
                        psSetupTevInvalidState();
                        psSetupTevCommon();
                        psSetColor(&prevColorPrim, 0xFF);
                        psSetColor(&prevColorEnv, 0);
                        psSetColor(&prevColorMat, 0xFF);
                        GXSetTevColor(GX_TEVREG0, prevColorPrim);
                        GXSetTevColor(GX_TEVREG1, prevColorEnv);
                        GXSetTevColor(GX_TEVREG2, prevColorMat);
                        prevBlendMode = -1;
                        GXSetZCompLoc(GX_FALSE);
                        HSD_CObjGetViewingMtx(HSD_CObjGetCurrent(), vmtx);
                        PSMTXInverse(vmtx, rvmtx);
GXGetProjectionv(prj);
if (0.0f == prj[0]) {
pvmtx[0][0] = prj[1] * vmtx[0][0] + prj[2] * vmtx[2][0];
pvmtx[0][1] = prj[1] * vmtx[0][1] + prj[2] * vmtx[2][1];
pvmtx[0][2] = prj[1] * vmtx[0][2] + prj[2] * vmtx[2][2];
pvmtx[0][3] = prj[1] * vmtx[0][3] + prj[2] * vmtx[2][3];
pvmtx[1][0] = prj[3] * vmtx[1][0] + prj[4] * vmtx[2][0];
pvmtx[1][1] = prj[3] * vmtx[1][1] + prj[4] * vmtx[2][1];
pvmtx[1][2] = prj[3] * vmtx[1][2] + prj[4] * vmtx[2][2];
pvmtx[1][3] = prj[3] * vmtx[1][3] + prj[4] * vmtx[2][3];
} else {
pvmtx[0][0] = prj[1] * vmtx[0][0] + prj[2];
pvmtx[0][1] = prj[1] * vmtx[0][1] + prj[2];
pvmtx[0][2] = prj[1] * vmtx[0][2] + prj[2];
pvmtx[0][3] = prj[1] * vmtx[0][3] + prj[2];
pvmtx[1][0] = prj[3] * vmtx[1][0] + prj[4];
pvmtx[1][1] = prj[3] * vmtx[1][1] + prj[4];
pvmtx[1][2] = prj[3] * vmtx[1][2] + prj[4];
pvmtx[1][3] = prj[3] * vmtx[1][3] + prj[4];
}
psUpdateBillboardAxes(*(const Mtx*) rvmtx);
                        GXLoadPosMtxImm(vmtx, GX_PNMTX0);
                        {
                            psdisp_Mtx billboard_mtx = {{{1.0F, 0.0F, 0.0F, 0.0F}, {0.0F, 1.0F, 0.0F, 0.0F}, {0.0F, 0.0F, 1.0F, 0.0F}}};
                            f32 pad;
                            GXLoadPosMtxImm(billboard_mtx.mtx, GX_PNMTX1);
                        }
                        currentMtx = GX_PNMTX1;
                        psSetCurrentMtx(GX_PNMTX0);
                        GXEnableTexOffsets(GX_TEXCOORD0, GX_TRUE, GX_TRUE);
                        GXSetCullMode(GX_CULL_BACK);
                        GXSetArray(GX_VA_TEX0, billboard_tex0_u8, 2);
                        psSetupVtxFormat(GX_VTXFMT0, 0, 1, GX_RGB565);
                        psSetupVtxFormat(GX_VTXFMT1, 0, 0, GX_RGB565);
                        psSetupVtxFormat(GX_VTXFMT2, 1, 1, GX_RGB565);
                        psSetupVtxFormat(GX_VTXFMT3, 1, 0, GX_RGB565);
                        psSetupVtxFormat(GX_VTXFMT4, 0, 1, GX_RGBA6);
                        psSetupVtxFormat(GX_VTXFMT5, 1, 1, GX_RGBA6);
                        needs_setup = 0;
                    }

#ifdef ZOIDS_PORT64
                    /* Pixel-exact culling: after the one-time setup so the
                       matrices are current, before any per-particle state.
                       Flush first so the ghost is recorded after the previous
                       particle's batch, then report its half-resolution
                       eligibility. */
                    if (cull_on && prj[0] == 0.0f && !psParticleHasForm(pp) &&
                        psCullParticle(pp, cull_limit)) {
                        psCullGhost(pp);
                        pp = pp->next;
                        continue;
                    }
#endif

                    blend_mode = (pp->kind >> 0x16U) & 3;
                    setBlendMode(blend_mode);

                    if (pp->aCmpCount != 0) {
                        s32 scale = (65536 * pp->aCmpRemain) / pp->aCmpCount;
                        alpha0 = ((pp->aCmpParam1Target << 16) +
                                  scale * (pp->aCmpParam1 -
                                           pp->aCmpParam1Target)) >>
                                 16;
                        alpha1 = ((pp->aCmpParam2Target << 16) +
                                  scale * (pp->aCmpParam2 -
                                           pp->aCmpParam2Target)) >>
                                 16;
                    } else {
                        alpha0 = pp->aCmpParam1;
                        alpha1 = pp->aCmpParam2;
                    }
                    if ((alpha_compare_mode != pp->aCmpMode) ||
                        (prevACmpParam1 != alpha0) ||
                        (prevACmpParam2 != alpha1))
                    {
                        prevACmpParam1 = alpha0;
                        alpha_compare_mode = pp->aCmpMode;
                        prevACmpParam2 = alpha1;
                        GXSetAlphaCompare(
                            (alpha_compare_mode >> 3) & 7, prevACmpParam1,
                            (alpha_compare_mode >> 6) & 3,
                            alpha_compare_mode & 7, prevACmpParam2);
                    }

                    psSetupTev(pp);
                    setupChanCtrl(pp);
                    setupChanReg(pp);
                    setupTevReg(pp);
                    if ((pp->kind & TexEdge) != prevTexEdge) {
                        prevTexEdge = pp->kind & TexEdge;
                        if ((s32) prevTexEdge != 0) {
                            GXSetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
                        } else {
                            GXSetZMode(GX_TRUE, GX_LEQUAL, GX_FALSE);
                        }
                    }
                    if (((pp->kind ^ prev_kind) & DispFog) != 0) {
                        if (pp->kind & DispFog) {
                            HSD_FogSet(particleFog);
                        } else {
                            HSD_FogSet(NULL);
                        }
                    }

                    if (psFormGroupArray[pp->bank] != NULL &&
                        (form_group = psFormGroupArray[pp->bank][pp->texGroup]) !=
                            NULL
#if 1
                        && form_group->formTable != NULL
#endif
                    )
                    {
                        form = form_group->formTable[pp->poseNum];
                    } else {
                        form = NULL;
                    }

                    if (pp->kind & DispTexture) {
                        GXTlutObj gx_tlut_obj;
                        f32 pad1[2];
                        if (pp->kind & MirrorS) {
                            scale_s = 2.0f;
                            wrap_s = GX_MIRROR;
                        } else {
                            scale_s = 1.0f;
                            wrap_s = GX_CLAMP;
                        }
                        if (pp->kind & MirrorT) {
                            scale_t = 2.0f;
                            wrap_t = GX_MIRROR;
                        } else {
                            scale_t = 1.0f;
                            wrap_t = GX_CLAMP;
                        }
                        if ((pp->kind & (MirrorS | MirrorT)) != prevMirror) {
                            Mtx temp_mtx;

                            prevMirror = pp->kind & (MirrorS | MirrorT);
                            prevTex = NULL;
                            PSMTXScale(temp_mtx, scale_s, scale_t, 1.0f);
                            if (pp->kind & MirrorT) {
                                temp_mtx[1][3] = 1.0f;
                            }
                            GXLoadTexMtxImm(temp_mtx, GX_TEXMTX0, GX_MTX2x4);
                            GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4,
                                              GX_TG_TEX0, GX_TEXMTX0, GX_FALSE,
                                              GX_PTIDENTITY);
                        }
                        tex_group = psTexGroupArray[pp->bank][pp->texGroup];
                        if (tex_group != NULL) {
                            fmt = tex_group->fmt;
                            tex_table = tex_group->texTable;
                            width = tex_group->width;
                            height = tex_group->height;
                        } else {
                            fmt = 0;
                            height = 0;
                            width = 0;
                            tex_table = NULL;
                        }
                        if (tex_table != NULL) {
                            image = tex_table[pp->poseNum];
                        } else {
                            image = NULL;
                        }
                        if ((fmt == GX_TF_C4) || (fmt == GX_TF_C8)) {
                            if (tex_table != NULL) {
                                void** palettes =
                                    (void**) &tex_table[tex_group->num];
                                if (palettes != NULL) {
                                    if (pp->palNum != 0xFF) {
                                        lut = palettes[pp->palNum];
                                    } else if (!(pp->kind & ComTLUT)) {
                                        lut = palettes[pp->poseNum];
                                    } else {
                                        lut = palettes[0];
                                    }
                                    if (lut != prevLut) {
                                        tlutdesc.fmt = tex_group->tlutfmt;
                                        tlutdesc.tlut_name = GX_TLUT0;
                                        tlutdesc.n_entries =
                                            (fmt == GX_TF_C4) ? 16 : 256;
                                        GXInitTlutObj(
                                            &gx_tlut_obj, lut,
                                            tlutdesc.fmt, tlutdesc.n_entries);
                                        GXLoadTlut(&gx_tlut_obj,
                                                   tlutdesc.tlut_name);
                                        (void) &tlutdesc;
                                    }
                                    prevTex = NULL;
                                }
                            }
                        }
                        if ((prevTex != image) && (image != NULL)) {
                            prevTex = image;
                            switch (fmt) {
                            case GX_TF_C4:
                            case GX_TF_C8:
                                GXInitTexObjCI(&texObj, image, width, height,
                                               fmt, wrap_s, wrap_t, GX_FALSE,
                                               GX_TLUT0);
                                break;
                            case GX_TF_I4:
                            case GX_TF_I8:
                            case GX_TF_IA4:
                            case GX_TF_IA8:
                            case GX_TF_RGB565:
                            case GX_TF_RGB5A3:
                            case GX_TF_RGBA8:
                            case GX_TF_CMPR:
                                GXInitTexObj(&texObj, image, width, height,
                                             fmt, wrap_s, wrap_t, GX_FALSE);
                                break;
                            default:
                                __assert("psdisp.c", 1986, "0");
                                break;
                            }
                            prev_tex_interp_near = pp->kind & TexInterpNear;
                            GXInitTexObjLOD(
                                &texObj,
                                (prev_tex_interp_near != 0) ? GX_NEAR
                                                            : GX_LINEAR,
                                (pp->kind & TexInterpNear) ? GX_NEAR
                                                           : GX_LINEAR,
                                0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE,
                                GX_ANISO_1);
                            GXLoadTexObj(&texObj, GX_TEXMAP0);
                        }
                        if ((u32) prev_tex_interp_near !=
                            (pp->kind & TexInterpNear))
                        {
                            prev_tex_interp_near = pp->kind & TexInterpNear;
                            GXInitTexObjLOD(
                                &texObj,
                                (prev_tex_interp_near != 0) ? GX_NEAR
                                                            : GX_LINEAR,
                                (s32) (pp->kind & TexInterpNear) != 0
                                    ? GX_NEAR
                                    : GX_LINEAR,
                                0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE,
                                GX_ANISO_1);
                            GXLoadTexObj(&texObj, GX_TEXMAP0);
                        }
                    }

#ifdef ZOIDS_PORT64
                    /* Texture identity of this particle for the renderer's
                       procedural-smoke classification. The seed mixes the
                       particle's address with the emitter id so it stays
                       constant over its life and differs between particles of
                       the same emitter. Set for every drawn particle so a
                       preceding smoke mark never leaks into an AppSRT/point
                       draw; psDispParticles clears it when the loop ends. */
                    {
                        u32 addr = (u32)(unsigned long long)pp;
                        u32 hash = addr * 0x9E3779B1u ^ (u32)pp->idnum * 0x85EBCA77u;
                        hash ^= hash >> 16;
                        hash *= 0x7FEB352Du;
                        hash ^= hash >> 15;
                        if ((hash & 0xFFFFu) == 0)
                            hash |= 1u;
                        port_gx_set_particle_tex(pp->bank, pp->texGroup,
                                                 pp->poseNum, hash & 0xFFFFu, pp->effect_source);
                        particle_mark = 1;
                    }
#endif
                    if (pp->kind & DispPoint) {
                        if (pp->appsrt != NULL) {
                            psDispParticleAppSRTPoint(pp);
                        } else {
                            if (pp->kind & Trail) {
                                psDispSubPointTrail(pp);
                            } else {
                                psDispSubPoint(pp);
                            }
                        }
                    } else if (pp->appsrt != NULL) {
                        psDispParticleAppSRT(pp, form);
                    } else {
                        psDispSub(pp, form);
                    }
#ifdef ZOIDS_PORT64
                    psStatsRecord(pp, form);
#endif
                }

                prev_kind = pp->kind;
                pp = pp->next;
            }
        }
    }
#ifdef ZOIDS_PORT64
    /* Nothing drawn after the particle system may inherit the particle texture
       mark (this also flushes the last particle still pending in the FIFO).
       Skip it when this call drew nothing, to avoid closing an unrelated
       primitive early. */
    if (particle_mark)
        port_gx_set_particle_tex(0xFFFFu, 0, 0, 0, 0);
#endif
    if (needs_setup == 0) {
        HSD_StateInvalidate(-1);
    }
}
#if 1
#pragma pop
#endif

#ifdef ZOIDS_PORT64
/* ZOIDS_CPU_PROF=1: the whole body of each call (the cull tests included; several calls
   make one game frame) goes into the renderer's CPU profiler accumulator. Disabled, this
   is one cached flag test. */
void psDispParticles(u32 target_link, u32 sw)
{
    if (!port_cpu_prof_on()) {
        psDispParticlesBody(target_link, sw);
        return;
    }
    const double t0 = port_cpu_prof_ns();
    psDispParticlesBody(target_link, sw);
    port_cpu_prof_add_ptcl((port_cpu_prof_ns() - t0) * 1e-6);
}
#else
void psDispParticles(u32 target_link, u32 sw)
{
    psDispParticlesBody(target_link, sw);
}
#endif
