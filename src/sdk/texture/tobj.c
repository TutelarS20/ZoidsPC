/* Based on
 * https://github.com/doldecomp/melee/blob/master/src/sysdolphin/baselib/tobj.c. */
#include "tobj.h"
#include "tobj_internal.h"
#define NULL 0
#define GX_IDENTITY 60
#define GX_MIRROR 2
#define GX_PTIDENTITY 125
#define GX_TEV_ADD 0
#define GX_TB_ZERO 0
#define GX_CS_SCALE_1 0
#define GX_MTX3x4 0
#define GX_MTX2x4 1
#define GX_TG_MTX3x4 0
#define GX_TG_MTX2x4 1
#define GX_TG_SRTG 10
#define GX_TG_POS 0
#define GX_TG_NRM 1
#define GX_PNMTX0 0
#define GX_TLUT0 0
#define GX_BIGTLUT0 16
#define GX_LIN_MIP_LIN 5
#define GX_LIN_MIP_NEAR 3
#define GX_ANISO_1 0
#define LOBJ_INFINITE 1
#define FLT_EPSILON 1.00000001335e-10F
#define MTXTrans PSMTXTrans
#define MTXScale PSMTXScale
#define MTXConcat PSMTXConcat
#define MTXMultVecSR PSMTXMultVecSR
#define VECNormalize PSVECNormalize
#define HSD_CLASS_METHOD(o) ((o)->class_info)
#define HSD_CLASS_INFO(o) ((HSD_ClassInfo *)(o))
#define HSD_TOBJ(o) ((HSD_TObj *)(o))
#define HSD_TOBJ_INFO(o) ((HSD_TObjInfo *)(o))
#define HSD_TOBJ_METHOD(o) ((HSD_TObjInfo *)((o)->class_info))
#define HSD_PARENT_INFO(o) ((o)->parent.head.parent)
#define HSD_ASSERT(line, condition)                                                    \
    do {                                                                               \
        if ((condition) == 0)                                                          \
            __assert("tobj.c", line, #condition);                                      \
    } while (0)
typedef struct HSD_CObj {
    u8 reserved_00[0x54];
    Mtx viewing;
} HSD_CObj;
typedef struct HSD_LObj HSD_LObj;
typedef f32 (*MtxPtr)[4];
typedef s32 GXTexGenType;
static HSD_TObjInfo *default_class; /* port64: local to the TObj module in the original */
extern HSD_TObj *tobj_head;
extern f32 __fabsf(f32);
extern void HSD_AObjRemove(HSD_AObj *);
extern HSD_AObj *HSD_AObjLoadDesc(HSD_AObjDesc *);
extern void HSD_AObjReqAnim(HSD_AObj *, f32);
extern void HSD_AObjInterpretAnim(HSD_AObj *, void *, AnimationUpdate);
extern void HSD_Free(void *);
extern void *memcpy(void *, const void *, u32);
extern void _HSD_NeedCacheInvalidate(u32);
extern void *hsdAllocMemPiece(s32);
extern void hsdFreeMemPiece(void *, s32);
extern void HSD_Panic(const char *, u32, const char *);
extern void OSReport(const char *, ...);
extern void GXLoadTexMtxImm(Mtx, u32, u32);
extern HSD_CObj *HSD_CObjGetCurrent(void);
extern HSD_LObj *HSD_LObjGetCurrentByType(u32);
#define HSD_CObjGetViewingMtxPtrDirect(c) ((c)->viewing)
extern MtxPtr HSD_CObjGetInvViewingMtxPtrDirect(HSD_CObj *);
extern void HSD_LObjGetLightVector(HSD_LObj *, Vec3 *);
extern u32 HSD_LObjGetLightMaskDiffuse(void);
extern void PSMTXMultVecSR(Mtx, Vec3 *, Vec3 *);
extern void GXSetTexCoordGen2(GXTexCoordID, GXTexGenType, GXTexGenSrc, u32, u8, u32);
static inline void GXSetTexCoordGen(GXTexCoordID coord, GXTexGenType type,
                                    GXTexGenSrc src, u32 mtx)
{
    GXSetTexCoordGen2(coord, type, src, mtx, 0, GX_PTIDENTITY);
}
extern void HSD_StateRegisterTexGen(GXTexCoordID);
extern void GXInitTlutObj(GXTlutObj *, void *, GXTlutFmt, u16);
extern void GXLoadTlut(GXTlutObj *, u32);
extern void GXInitTexObjCI(GXTexObj *, void *, u16, u16, GXTexFmt, GXTexWrapMode,
                           GXTexWrapMode, s32, u32);
extern void GXInitTexObj(GXTexObj *, void *, u16, u16, GXTexFmt, GXTexWrapMode,
                         GXTexWrapMode, s32);
extern void GXInitTexObjLOD(GXTexObj *, GXTexFilter, GXTexFilter, f32, f32, f32, u8, u8,
                            GXAnisotropy);
extern void GXLoadTexObj(GXTexObj *, GXTexMapID);
extern GXTexCoordID HSD_Index2TexCoord(u32);
extern GXTexMapID HSD_Index2TexMap(u32);
static void TObjInfoInit(void);
HSD_TObjInfo hsdTObj = {{{TObjInfoInit}}};
#define GX_PTTEXMTX0 64
#define GX_TG_TEX0 4
#define GX_TG_TEXCOORD0 12
#define GX_TG_BUMP0 2
#define GX_PTTEXMTX1 67
#define GX_TG_TEX1 5
#define GX_TG_TEXCOORD1 13
#define GX_TG_BUMP1 3
#define GX_PTTEXMTX2 70
#define GX_TG_TEX2 6
#define GX_TG_TEXCOORD2 14
#define GX_TG_BUMP2 4
#define GX_PTTEXMTX3 73
#define GX_TG_TEX3 7
#define GX_TG_TEXCOORD3 15
#define GX_TG_BUMP3 5
#define GX_PTTEXMTX4 76
#define GX_TG_TEX4 8
#define GX_TG_TEXCOORD4 16
#define GX_TG_BUMP4 6
#define GX_PTTEXMTX5 79
#define GX_TG_TEX5 9
#define GX_TG_TEXCOORD5 17
#define GX_TG_BUMP5 7
#define GX_PTTEXMTX6 82
#define GX_TG_TEX6 10
#define GX_TG_TEXCOORD6 18
#define GX_TG_BUMP6 8
#define GX_PTTEXMTX7 85
#define GX_TG_TEX7 11
#define GX_TG_BUMP7 9
#define GX_TEXMTX0 30
#define GX_TEXMTX1 33
#define GX_TEXMTX2 36
#define GX_TEXMTX3 39
#define GX_TEXMTX4 42
#define GX_TEXMTX5 45
#define GX_TEXMTX6 48
#define GX_TEXMTX7 51
#define GX_TEXMTX8 54
#define GX_TEXMTX9 57
#define GX_TF_I4 0
#define GX_TF_I8 1
#define GX_TF_IA4 2
#define GX_TF_IA8 3
#define GX_TF_RGB565 4
#define GX_TF_RGB5A3 5
#define GX_TF_RGBA8 6
#define GX_TF_C4 8
#define GX_TF_C8 9
#define GX_TF_C14X2 10
#define GX_TF_CMPR 14
static inline void hsdDelete(HSD_TObj *object)
{
    if (object != NULL) {
        object->class_info->release((HSD_Class *)object);
        object->class_info->destroy((HSD_Class *)object);
    }
}
static inline void HSD_TObjRemoveAnim(HSD_TObj *tobj)
{
    if (tobj == NULL) {
        return;
    }

    HSD_AObjRemove(tobj->aobj);
    tobj->aobj = NULL;
}

void HSD_TObjRemoveAnimAll(HSD_TObj *tobj)
{
    HSD_TObj *tp;

    if (tobj != NULL) {
        for (tp = tobj; tp != NULL; tp = tp->next) {
            HSD_TObjRemoveAnim(tp);
        }
    }
}

static inline HSD_TexAnim *lookupTextureAnim(s32 id, HSD_TexAnim *texanim)
{
    HSD_TexAnim *ta;
    for (ta = texanim; ta; ta = ta->next) {
        if (ta->id == (GXTexMapID)id) {
            return ta;
        }
    }
    return NULL;
}

void HSD_TObjAddAnim(HSD_TObj *tobj, HSD_TexAnim *texanim)
{
    s32 i;
    HSD_TexAnim *ta;

    if (tobj != NULL) {
        if ((ta = lookupTextureAnim(tobj->original_id, texanim)) != NULL) {
            if (tobj->aobj != NULL) {
                HSD_AObjRemove(tobj->aobj);
            }
            tobj->aobj = HSD_AObjLoadDesc(ta->aobjdesc);
            tobj->imagetbl = ta->imagetbl;

            if (tobj->tluttbl != NULL) {
                for (i = 0; tobj->tluttbl[i]; i++) {
                    HSD_TlutRemove(tobj->tluttbl[i]);
                }
                HSD_Free(tobj->tluttbl);
            }

            if (ta->n_tluttbl) {
                tobj->tluttbl =
                    HSD_Alloc((s32)sizeof(HSD_Tlut *) * (ta->n_tluttbl + 1));
                for (i = 0; i < ta->n_tluttbl; i++) {
                    tobj->tluttbl[i] = HSD_TlutLoadDesc(ta->tluttbl[i]);
                }
                tobj->tluttbl[i] = NULL;
            } else {
                tobj->tluttbl = NULL;
            }
            tobj->tlut_no = -1;
        }
    }
}

void HSD_TObjAddAnimAll(HSD_TObj *tobj, HSD_TexAnim *texanim)
{
    HSD_TObj *tp;

    if (tobj != NULL) {
        for (tp = tobj; tp; tp = tp->next) {
            HSD_TObjAddAnim(tp, texanim);
        }
    }
}

static inline void HSD_TObjReqAnimByFlags(HSD_TObj *tobj, f32 startframe, u32 flags)
{
    if (tobj != NULL) {
        if (flags & TOBJ_ANIM) {
            HSD_AObjReqAnim(tobj->aobj, startframe);
        }
    }
}

void HSD_TObjReqAnimAllByFlags(HSD_TObj *tobj, f32 startframe, u32 flags)
{
    HSD_TObj *tp;

    if (tobj != NULL) {
        for (tp = tobj; tp != NULL; tp = tp->next) {
            HSD_TObjReqAnimByFlags(tp, startframe, flags);
        }
    }
}

static void TObjUpdateFunc(void *obj, s32 type, AnimationValue *val)
{
    HSD_TObj *tobj = obj;

    if (tobj == NULL) {
        return;
    }

    switch (type) {
    case HSD_A_T_TIMG: {
        int n;
        HSD_ASSERT(277, tobj->imagetbl);
        n = (int)val->scalar;
        if (tobj->imagetbl[n]) {
            tobj->imagedesc = tobj->imagetbl[n];
        }
    } break;
    case HSD_A_T_TCLT: {
        if (tobj->tluttbl) {
            tobj->tlut_no = (u8)val->scalar;
        }
    } break;
    case HSD_A_T_BLEND:
        tobj->blending = val->scalar;
        break;
    case HSD_A_T_ROTX:
        tobj->rotate.x = val->scalar;
        goto mtxdirty;
    case HSD_A_T_ROTY:
        tobj->rotate.y = val->scalar;
        goto mtxdirty;
    case HSD_A_T_ROTZ:
        tobj->rotate.z = val->scalar;
        goto mtxdirty;
    case HSD_A_T_TRAU:
        tobj->translate.x = val->scalar;
        goto mtxdirty;
    case HSD_A_T_TRAV:
        tobj->translate.y = val->scalar;
        goto mtxdirty;
    case HSD_A_T_SCAU:
        tobj->scale.x = val->scalar;
        goto mtxdirty;
    case HSD_A_T_SCAV:
        tobj->scale.y = val->scalar;
        goto mtxdirty;
    mtxdirty:
        tobj->flags |= TEX_MTX_DIRTY;
        break;
    case HSD_A_T_LOD_BIAS:
        if (tobj->lod != NULL) {
            tobj->lod->LODBias = val->scalar;
        }
        break;
    case HSD_A_T_KONST_R:
        if (tobj->tev != NULL) {
            tobj->tev->konst.r = (u8)(255.0F * val->scalar);
        }
        break;
    case HSD_A_T_KONST_G:
        if (tobj->tev != NULL) {
            tobj->tev->konst.g = (u8)(255.0F * val->scalar);
        }
        break;
    case HSD_A_T_KONST_B:
        if (tobj->tev != NULL) {
            tobj->tev->konst.b = (u8)(255.0F * val->scalar);
        }
        break;
    case HSD_A_T_KONST_A:
        if (tobj->tev != NULL) {
            tobj->tev->konst.a = (u8)(255.0F * val->scalar);
        }
        break;
    case HSD_A_T_TEV0_R:
        if (tobj->tev != NULL) {
            tobj->tev->tev0.r = (u8)(255.0F * val->scalar);
        }
        break;
    case HSD_A_T_TEV0_G:
        if (tobj->tev != NULL) {
            tobj->tev->tev0.g = (u8)(255.0F * val->scalar);
        }
        break;
    case HSD_A_T_TEV0_B:
        if (tobj->tev != NULL) {
            tobj->tev->tev0.b = (u8)(255.0F * val->scalar);
        }
        break;
    case HSD_A_T_TEV0_A:
        if (tobj->tev != NULL) {
            tobj->tev->tev0.a = (u8)(255.0F * val->scalar);
        }
        break;
    case HSD_A_T_TEV1_R:
        if (tobj->tev != NULL) {
            tobj->tev->tev1.r = (u8)(255.0F * val->scalar);
        }
        break;
    case HSD_A_T_TEV1_G:
        if (tobj->tev != NULL) {
            tobj->tev->tev1.g = (u8)(255.0F * val->scalar);
        }
        break;
    case HSD_A_T_TEV1_B:
        if (tobj->tev != NULL) {
            tobj->tev->tev1.b = (u8)(255.0F * val->scalar);
        }
        break;
    case HSD_A_T_TEV1_A:
        if (tobj->tev != NULL) {
            tobj->tev->tev1.a = (u8)(255.0F * val->scalar);
        }
        break;
    case HSD_A_T_TS_BLEND:
        tobj->blending = val->scalar;
        break;
    }
}

static inline void HSD_TObjAnim(HSD_TObj *tobj)
{
    if (tobj == NULL) {
        return;
    }

    HSD_AObjInterpretAnim(tobj->aobj, tobj, HSD_TOBJ_METHOD(tobj)->update);
}

void HSD_TObjAnimAll(HSD_TObj *tobj)
{
    HSD_TObj *i;

    if (tobj == NULL) {
        return;
    }

    for (i = tobj; i != NULL; i = i->next) {
        HSD_TObjAnim(i);
    }
}

static int TObjLoad(HSD_TObj *tobj, HSD_TObjDesc *td)
{
    tobj->next = HSD_TObjLoadDesc(td->next);
    tobj->original_id = td->id;
    tobj->src = td->src;
    tobj->mtxid = GX_IDENTITY;
    tobj->rotate.x = td->rotate.x;
    tobj->rotate.y = td->rotate.y;
    tobj->rotate.z = td->rotate.z;
    tobj->scale = td->scale;
    tobj->translate = td->translate;
    tobj->wrap_s = td->wrap_s;
    tobj->wrap_t = td->wrap_t;
    tobj->repeat_s = td->repeat_s;
    tobj->repeat_t = td->repeat_t;
    tobj->flags = td->blend_flags;
    tobj->blending = td->blending;
    tobj->magFilt = td->magFilt;
    tobj->imagedesc = td->imagedesc;
    tobj->tlut = HSD_TlutLoadDesc(td->tlutdesc);
    tobj->lod = td->lod;
    tobj->aobj = NULL;
    tobj->flags |= TEX_MTX_DIRTY;
    tobj->tlut_no = (u8)-1;
    tobj->tev = HSD_TObjTevLoadDesc(td->tev);

    _HSD_NeedCacheInvalidate(2);
    return 0;
}

HSD_TObj *HSD_TObjLoadDesc(HSD_TObjDesc *td)
{
    if (td != NULL) {
        HSD_TObj *tobj;
        HSD_ClassInfo *info;

        if (!td->class_name || !(info = hsdSearchClassInfo(td->class_name))) {
            tobj = HSD_TObjAlloc();
        } else {
            tobj = hsdNew(info);
            HSD_ASSERT(478, tobj);
        }
        HSD_TOBJ_METHOD(tobj)->load(tobj, td);
        return tobj;
    } else {
        return NULL;
    }
}

HSD_Tlut *HSD_TlutLoadDesc(HSD_TlutDesc *tlutdesc)
{
    if (tlutdesc != NULL) {
        HSD_Tlut *tlut = HSD_TlutAlloc();
        memcpy(tlut, tlutdesc, sizeof(HSD_Tlut));
        return tlut;
    }
    return NULL;
}

HSD_TObjTev *HSD_TObjTevLoadDesc(HSD_TObjTevDesc *tevdesc)
{
    if (tevdesc != NULL) {
        HSD_TObjTev *new = HSD_TObjTevAlloc();
        memcpy(new, tevdesc, sizeof(HSD_TObjTev));
        return new;
    }
    return NULL;
}

HSD_TObj *_HSD_TObjGetCurrentByType(HSD_TObj *from, u32 mapping)
{
    HSD_TObj *tp;

    if (from == NULL) {
        tp = tobj_head;
    } else {
        tp = from->next;
    }

    for (; tp != NULL; tp = tp->next) {
        if (tobj_coord(tp) == mapping) {
            return tp;
        }
    }
    return NULL;
}

static u32 HSD_TexMapID2PTTexMtx(GXTexMapID id)
{
    switch (id) {
    case GX_TEXMAP0:
        return GX_PTTEXMTX0;
    case GX_TEXMAP1:
        return GX_PTTEXMTX1;
    case GX_TEXMAP2:
        return GX_PTTEXMTX2;
    case GX_TEXMAP3:
        return GX_PTTEXMTX3;
    case GX_TEXMAP4:
        return GX_PTTEXMTX4;
    case GX_TEXMAP5:
        return GX_PTTEXMTX5;
    case GX_TEXMAP6:
        return GX_PTTEXMTX6;
    case GX_TEXMAP7:
        return GX_PTTEXMTX7;
    default:
        HSD_Panic("tobj.c", 585, "unexpected texmap id.\n");
    }
    return 0;
}

static void MakeTextureMtx(HSD_TObj *tobj)
{
    Vec3 scale;
    Mtx m;
    Vec3 trans;
    Quaternion rot;

    s32 repeats_valid;
    s32 wrap_t;
    repeats_valid = tobj->repeat_s && tobj->repeat_t;
    if (!repeats_valid)
        __assert("tobj.c", 600, "tobj->repeat_s && tobj->repeat_t");

    scale.x = __fabsf(tobj->scale.x) < FLT_EPSILON
                  ? 0.0F
                  : (f32)tobj->repeat_s / tobj->scale.x;
    scale.y = __fabsf(tobj->scale.y) < FLT_EPSILON
                  ? 0.0F
                  : (f32)tobj->repeat_t / tobj->scale.y;
    scale.z = tobj->scale.z;
    rot.x = tobj->rotate.x;
    rot.y = tobj->rotate.y;
    rot.z = -tobj->rotate.z;
    trans.x = -tobj->translate.x;
    wrap_t = tobj->wrap_t;
    trans.y =
        -(tobj->translate.y +
          (wrap_t == GX_MIRROR ? 1.0F / (tobj->repeat_t / tobj->scale.y) : 0.0F));
    trans.z = tobj->translate.z;

    MTXTrans(tobj->mtx, trans.x, trans.y, trans.z);
    HSD_MkRotationMtx(m, (Vec3 *)&rot);
    MTXConcat(m, tobj->mtx, tobj->mtx);
    MTXScale(m, scale.x, scale.y, scale.z);
    MTXConcat(m, tobj->mtx, tobj->mtx);
}

static void TObjSetupMtx(HSD_TObj *tobj)
{
    int i;

    if (tobj_coord(tobj) == TEX_COORD_TOON) {
        return;
    }

    if (tobj->flags & TEX_MTX_DIRTY) {
        HSD_TOBJ_METHOD(tobj)->make_mtx(tobj);
        tobj->flags &= ~TEX_MTX_DIRTY;
    }

    switch (tobj_coord(tobj)) {
    case TEX_COORD_REFLECTION: {
        Mtx mtx;

        for (i = 0; i < 3; i++) {
            mtx[i][0] = 0.5F * tobj->mtx[i][0];
            mtx[i][1] = -0.5F * tobj->mtx[i][1];
            mtx[i][2] = 0.0F;
            mtx[i][3] = 0.5F * tobj->mtx[i][0] + 0.5F * tobj->mtx[i][1] +
                        tobj->mtx[i][2] + tobj->mtx[i][3];
        }
        GXLoadTexMtxImm(mtx, tobj->mtxid, GX_MTX3x4);
    } break;

    case TEX_COORD_HILIGHT: {
        HSD_LObj *lobj;

        if ((lobj = HSD_LObjGetCurrentByType(LOBJ_INFINITE)) != NULL) {
            HSD_CObj *cobj;
            Vec3 ldir, half;
            Mtx mtx;
            MtxPtr vmtx;

            cobj = HSD_CObjGetCurrent();
            HSD_ASSERT(691, cobj);
            vmtx = HSD_CObjGetViewingMtxPtrDirect(cobj);
            HSD_LObjGetLightVector(lobj, &ldir);
            MTXMultVecSR(vmtx, &ldir, &ldir);
            ldir.z += -1.0F;

            VECNormalize(&ldir, &half);

            half.x *= -0.5;
            half.y *= -0.5;
            half.z *= -0.5;

            mtx[0][0] = tobj->mtx[0][0] * half.x;
            mtx[0][1] = tobj->mtx[0][0] * half.y;
            mtx[0][2] = tobj->mtx[0][0] * half.z;
            mtx[0][3] = tobj->mtx[0][0] * 0.5F + tobj->mtx[0][3];
            mtx[1][0] = tobj->mtx[1][0] * half.x;
            mtx[1][1] = tobj->mtx[1][0] * half.y;
            mtx[1][2] = tobj->mtx[1][0] * half.z;
            mtx[1][3] = tobj->mtx[1][0] * 0.5F + tobj->mtx[1][3];
            mtx[2][0] = mtx[2][1] = mtx[2][2] = 0.0F;
            mtx[2][3] = 1.0F;

            GXLoadTexMtxImm(mtx, tobj->mtxid, GX_MTX3x4);
        } else {
            static Mtx zero = {0.0F, 0.0F, 0.0F, 1.0F, 0.0F, 0.0F,
                               0.0F, 1.0F, 0.0F, 0.0F, 0.0F, 0.0F};
            GXLoadTexMtxImm(zero, tobj->mtxid, GX_MTX3x4);
        }
    } break;

    case TEX_COORD_SHADOW: {
        HSD_CObj *cobj = HSD_CObjGetCurrent();
        Mtx mtx;

        MTXConcat(tobj->mtx, HSD_CObjGetInvViewingMtxPtrDirect(cobj), mtx);
        GXLoadTexMtxImm(mtx, tobj->mtxid, GX_MTX3x4);
    } break;

    default: {
        s32 bump = tobj_bump(tobj);
        if (bump) {
            GXLoadTexMtxImm(tobj->mtx, tobj->mtxid, GX_MTX2x4);
        } else {
            GXLoadTexMtxImm(tobj->mtx, tobj->mtxid, GX_MTX3x4);
        }
        break;
    }
    }
}

static inline void setupTextureCoordGen(HSD_TObj *tobj)
{
    u32 mtxid;
    GXTexGenSrc src;

    switch (tobj_coord(tobj)) {
    case TEX_COORD_SHADOW:
        GXSetTexCoordGen2(tobj->coord, GX_TG_MTX3x4, GX_TG_POS, GX_PNMTX0, GX_DISABLE,
                          tobj->mtxid);
        break;
    case TEX_COORD_REFLECTION:
    case TEX_COORD_HILIGHT:
        GXSetTexCoordGen2(tobj->coord, GX_TG_MTX3x4, GX_TG_NRM, GX_TEXMTX0, GX_ENABLE,
                          tobj->mtxid);
        break;
    default:
        if (tobj_bump(tobj)) {
            GXSetTexCoordGen(tobj->coord, GX_TG_MTX2x4, tobj->src, tobj->mtxid);
        } else {
            GXSetTexCoordGen2(tobj->coord, GX_TG_MTX2x4, tobj->src, GX_IDENTITY,
                              GX_DISABLE, tobj->mtxid);
        }
    }
}

static inline void setupTextureCoordGenBump(HSD_TObj *bump)
{
    u32 mask;
    int i;
    static GXTexGenType func[] = {
        GX_TG_BUMP0, GX_TG_BUMP1, GX_TG_BUMP2, GX_TG_BUMP3,
        GX_TG_BUMP4, GX_TG_BUMP5, GX_TG_BUMP6, GX_TG_BUMP7,
    };

    mask = HSD_LObjGetLightMaskDiffuse();

    for (i = 0; i < 8; i++) {
        if (mask & (1 << i)) {
            break;
        }
    }
    if (i >= 8) {
        i = 0;
    }

    GXSetTexCoordGen((GXTexCoordID)(bump->coord + 1), func[i],
                     HSD_TexCoordID2TexGenSrc(bump->coord), GX_IDENTITY);
}

static inline void setupTextureCoordGenToon(HSD_TObj *toon)
{
    GXTexGenSrc src = toon->src;
    GXSetTexCoordGen(toon->coord, GX_TG_SRTG, src, GX_IDENTITY);
}

void HSD_TObjSetupTextureCoordGen(HSD_TObj *tobj)
{
    for (; tobj != NULL; tobj = tobj->next) {
        if (tobj->id == GX_TEXMAP_NULL) {
            continue;
        }
        if (tobj_bump(tobj)) {
            setupTextureCoordGen(tobj);
            setupTextureCoordGenBump(tobj);
        } else if (tobj_coord(tobj) == TEX_COORD_TOON) {
            setupTextureCoordGenToon(tobj);
        } else {
            setupTextureCoordGen(tobj);
        }
    }
}

s32 HSD_TObjAssignResources(HSD_TObj *tobj_top)
{
    HSD_TObj *tobj;
    u32 texmap_no = 0;
    u32 texcoord_no = 0;
    u32 limit = 8;
    HSD_TObj *bump = NULL;
    HSD_TObj *toon = NULL;

    if (tobj_top == NULL) {
        return 0;
    }

    for (tobj = tobj_top; tobj; tobj = tobj->next) {
        if (tobj_coord(tobj) == TEX_COORD_TOON) {
            toon = tobj;
        } else if (tobj_bump(tobj)) {
            bump = tobj;
        }
    }

    if (toon) {
        limit -= 1;
    }
    if (bump) {
        limit -= 2;
    }

    for (tobj = tobj_top; tobj; tobj = tobj->next) {
        if (tobj_coord(tobj) == TEX_COORD_TOON) {
            if (tobj != toon) {
                tobj->id = GX_TEXMAP_NULL;
            }
        } else if (tobj_bump(tobj)) {
            if (tobj != bump) {
                tobj->id = GX_TEXMAP_NULL;
            }
        } else if (texmap_no < limit) {
            tobj->id = HSD_Index2TexMap(texmap_no++);
            tobj->mtxid = HSD_TexMapID2PTTexMtx(tobj->id);
            switch (tobj_coord(tobj)) {
            case TEX_COORD_REFLECTION:
            case TEX_COORD_HILIGHT:
            case TEX_COORD_SHADOW:
                tobj->coord = HSD_Index2TexCoord(texcoord_no++);
                break;
            default:
                break;
            }
        } else {
            tobj->id = GX_TEXMAP_NULL;
        }
    }

    for (tobj = tobj_top; tobj; tobj = tobj->next) {
        if (tobj->id != GX_TEXMAP_NULL && !tobj_bump(tobj)) {
            switch (tobj_coord(tobj)) {
            case TEX_COORD_UV:
                tobj->coord = HSD_Index2TexCoord(texcoord_no++);
                break;
            default:
                break;
            }
        }
    }

    if (bump) {
        bump->id = HSD_Index2TexMap(texmap_no++);
        bump->mtxid = GX_TEXMTX9;
        bump->coord = HSD_Index2TexCoord(texcoord_no);
        texcoord_no += 2;
    }
    if (toon) {
        toon->id = HSD_Index2TexMap(texmap_no++);
        toon->coord = HSD_Index2TexCoord(texcoord_no++);
    }

    return (int)texcoord_no;
}

static inline int DifferentTluts(HSD_Tlut *t0, HSD_Tlut *t1)
{
    /* The original compares entry counts without comparing palette addresses. */
    int different = 1;
    if (t0->n_entries == t1->n_entries)
        different = 0;
    return different;
}

void HSD_TObjSetup(HSD_TObj *tobj)
{
    GXTlutObj tlutobj;
    GXTexObj texobj;
    int num;
    HSD_Tlut *tluts[8];
    int nb_tluts = 0;
    u32 tlut_name = GX_TLUT0;
    u32 big_tlut_name = GX_BIGTLUT0;
    int i;

    tobj_head = tobj;

    if (tobj == NULL) {
        return;
    }

    num = HSD_TObjAssignResources(tobj);
    if (num > 0) {
        HSD_StateRegisterTexGen(HSD_Index2TexCoord(num - 1));
    }

    for (; tobj; tobj = tobj->next) {
        static HSD_TexLODDesc default_lod = {
            GX_LIN_MIP_LIN, 0.0F, GX_FALSE, GX_FALSE, GX_ANISO_1,
        };
        HSD_TexLODDesc *lod;
        HSD_ImageDesc *imagedesc = tobj->imagedesc;
        GXTexFilter min_filter;

        if (tobj->id == GX_TEXMAP_NULL) {
            continue;
        }

        TObjSetupMtx(tobj);
        HSD_ASSERT(1589, imagedesc);
        HSD_ASSERT(1590, imagedesc->image_ptr);

        lod = tobj->lod != NULL ? tobj->lod : &default_lod;
        min_filter = lod->minFilt;

        switch (imagedesc->format) {
        case GX_TF_C4:
        case GX_TF_C8:
        case GX_TF_C14X2: {
            HSD_Tlut *tlut;

            if (tobj->tlut_no != (u8)-1) {
                tlut = tobj->tluttbl[tobj->tlut_no];
            } else {
                tlut = tobj->tlut;
            }

            HSD_ASSERT(1606, tlut);

            for (i = 0; i < nb_tluts; i++) {
                if (!DifferentTluts(tluts[i], tlut)) {
                    break;
                }
            }
            if (i < nb_tluts) {
                tlut->tlut_name = tluts[i]->tlut_name;
            } else if (nb_tluts < 8) {
                if (tlut->n_entries > 256) {
                    tlut->tlut_name = big_tlut_name++;
                } else {
                    tlut->tlut_name = tlut_name++;
                }
                GXInitTlutObj(&tlutobj, tlut->lut, tlut->fmt, tlut->n_entries);
                GXLoadTlut(&tlutobj, tlut->tlut_name);
                tluts[nb_tluts++] = tlut;
            } else {
                tlut->tlut_name = GX_TLUT0;
            }

            GXInitTexObjCI(&texobj, imagedesc->image_ptr, imagedesc->width,
                           imagedesc->height, imagedesc->format, tobj->wrap_s,
                           tobj->wrap_t, imagedesc->mipmap ? GX_TRUE : GX_FALSE,
                           tlut->tlut_name);
            if (min_filter == GX_LIN_MIP_LIN) {
                min_filter = GX_LIN_MIP_NEAR;
            }
        } break;

        case GX_TF_I4:
        case GX_TF_I8:
        case GX_TF_IA4:
        case GX_TF_IA8:
        case GX_TF_RGB565:
        case GX_TF_RGB5A3:
        case GX_TF_RGBA8:
        case GX_TF_CMPR:
            /* The original loads the format again for texture initialization. */
            GXInitTexObj(&texobj, imagedesc->image_ptr, imagedesc->width,
                         imagedesc->height,
                         ((volatile HSD_ImageDesc *)imagedesc)->format, tobj->wrap_s,
                         tobj->wrap_t, imagedesc->mipmap ? GX_TRUE : GX_FALSE);
            break;

        default:
            HSD_ASSERT(1666, 0);
        }

        if (!imagedesc->mipmap) {
            min_filter &= 0x01;
        }
        GXInitTexObjLOD(&texobj, min_filter, tobj->magFilt, imagedesc->minLOD,
                        imagedesc->maxLOD, lod->LODBias, lod->bias_clamp,
                        lod->edgeLODEnable, lod->max_anisotropy);

        GXLoadTexObj(&texobj, tobj->id);
    }
}

#pragma push
#pragma dont_inline on
u32 HSD_TGTex2Index(GXTexGenSrc tgtex)
{
    switch (tgtex) {
    case GX_TG_TEX0:
        return 0;
    case GX_TG_TEX1:
        return 1;
    case GX_TG_TEX2:
        return 2;
    case GX_TG_TEX3:
        return 3;
    case GX_TG_TEX4:
        return 4;
    case GX_TG_TEX5:
        return 5;
    case GX_TG_TEX6:
        return 6;
    case GX_TG_TEX7:
        return 7;
    default:
        HSD_ASSERT(1712, 0);
    }
    return GX_TG_TEX0;
}

#pragma pop
#pragma push
#pragma dont_inline on
GXTexGenSrc HSD_TexCoordID2TexGenSrc(GXTexCoordID coord)
{
    switch (coord) {
    case GX_TEXCOORD0:
        return GX_TG_TEXCOORD0;
    case GX_TEXCOORD1:
        return GX_TG_TEXCOORD1;
    case GX_TEXCOORD2:
        return GX_TG_TEXCOORD2;
    case GX_TEXCOORD3:
        return GX_TG_TEXCOORD3;
    case GX_TEXCOORD4:
        return GX_TG_TEXCOORD4;
    case GX_TEXCOORD5:
        return GX_TG_TEXCOORD5;
    case GX_TEXCOORD6:
        return GX_TG_TEXCOORD6;
    case GX_TEXCOORD7:
    default:
        HSD_ASSERT(1749, 0);
    }
    return GX_TG_TEXCOORD0;
}

#pragma pop
#pragma push
#pragma dont_inline on
u32 HSD_TexCoord2Index(GXTexCoordID coord_id)
{
    switch (coord_id) {
    case GX_TEXCOORD0:
        return 0;
    case GX_TEXCOORD1:
        return 1;
    case GX_TEXCOORD2:
        return 2;
    case GX_TEXCOORD3:
        return 3;
    case GX_TEXCOORD4:
        return 4;
    case GX_TEXCOORD5:
        return 5;
    case GX_TEXCOORD6:
        return 6;
    case GX_TEXCOORD7:
        return 7;
    default:
        HSD_ASSERT(1787, 0);
    }
    return GX_TEXCOORD0;
}

#pragma pop
#pragma push
#pragma dont_inline on
GXTexCoordID HSD_Index2TexCoord(u32 index)
{
    switch (index) {
    case 0:
        return GX_TEXCOORD0;
    case 1:
        return GX_TEXCOORD1;
    case 2:
        return GX_TEXCOORD2;
    case 3:
        return GX_TEXCOORD3;
    case 4:
        return GX_TEXCOORD4;
    case 5:
        return GX_TEXCOORD5;
    case 6:
        return GX_TEXCOORD6;
    case 7:
        return GX_TEXCOORD7;
    default:
        HSD_ASSERT(1811, 0);
    }
    return GX_TEXCOORD0;
}

#pragma pop
#pragma push
#pragma dont_inline on
u32 HSD_TexMtx2Index(GXTexMtx texmtx)
{
    switch (texmtx) {
    case GX_TEXMTX0:
        return 0;
    case GX_TEXMTX1:
        return 1;
    case GX_TEXMTX2:
        return 2;
    case GX_TEXMTX3:
        return 3;
    case GX_TEXMTX4:
        return 4;
    case GX_TEXMTX5:
        return 5;
    case GX_TEXMTX6:
        return 6;
    case GX_TEXMTX7:
        return 7;
    case GX_TEXMTX8:
        return 8;
    case GX_TEXMTX9:
        return 9;
    case GX_IDENTITY:
        return 10;
    default:
        HSD_Panic("tobj.c", 1856, "specified texmtx id desn't exist.\n");
    }
    return (u32)-1;
}

#pragma pop
#pragma push
#pragma dont_inline on
GXTexMtx HSD_Index2TexMtx(u32 index)
{
    switch (index) {
    case 0:
        return GX_TEXMTX0;
    case 1:
        return GX_TEXMTX1;
    case 2:
        return GX_TEXMTX2;
    case 3:
        return GX_TEXMTX3;
    case 4:
        return GX_TEXMTX4;
    case 5:
        return GX_TEXMTX5;
    case 6:
        return GX_TEXMTX6;
    case 7:
        return GX_TEXMTX7;
    case 8:
        return GX_TEXMTX8;
    case 9:
        return GX_TEXMTX9;
    case 10:
        return GX_IDENTITY;
    default:
        OSReport("texmtx index exceed hardware limit (%d).\n", index);
        HSD_Panic("tobj.c", 1888, "");
    }
    return GX_IDENTITY;
}

#pragma pop
#pragma push
#pragma dont_inline on
GXTexMapID HSD_Index2TexMap(u32 index)
{
    switch (index) {
    case 0:
        return GX_TEXMAP0;
    case 1:
        return GX_TEXMAP1;
    case 2:
        return GX_TEXMAP2;
    case 3:
        return GX_TEXMAP3;
    case 4:
        return GX_TEXMAP4;
    case 5:
        return GX_TEXMAP5;
    case 6:
        return GX_TEXMAP6;
    case 7:
        return GX_TEXMAP7;
    default:
        HSD_ASSERT(1926, 0);
    }
    return GX_TEXMAP0;
}

#pragma pop
#pragma push
#pragma dont_inline on
u32 HSD_TexMap2Index(GXTexMapID mapid)
{
    switch (mapid) {
    case GX_TEXMAP0:
        return 0;
    case GX_TEXMAP1:
        return 1;
    case GX_TEXMAP2:
        return 2;
    case GX_TEXMAP3:
        return 3;
    case GX_TEXMAP4:
        return 4;
    case GX_TEXMAP5:
        return 5;
    case GX_TEXMAP6:
        return 6;
    case GX_TEXMAP7:
        return 7;
    default:
        HSD_ASSERT(1950, 0);
    }
    return 0;
}

#pragma pop
static inline void HSD_TObjRemove(HSD_TObj *tobj)
{
    hsdDelete(tobj);
}

void HSD_TObjRemoveAll(HSD_TObj *tobj)
{
    while (tobj) {
        HSD_TObj *next = tobj->next;
        HSD_TObjRemove(tobj);
        tobj = next;
    }
}

static inline HSD_TObjInfo *HSD_TObjGetDefaultClass(void)
{
    return default_class ? default_class : &hsdTObj;
}

#pragma push
#pragma force_active on
/* The release retains this unused class assertion. */
static char default_class_assertion[] = "hsdIsDescendantOf(info, &hsdTObj)";
#pragma pop
HSD_TObj *HSD_TObjAlloc(void)
{
    HSD_TObj *new = hsdNew(&HSD_TObjGetDefaultClass()->parent);
    HSD_ASSERT(2051, new);
    return new;
}

void HSD_TObjFree(HSD_TObj *tobj)
{
    if (tobj) {
        HSD_CLASS_METHOD(tobj)->destroy((HSD_Class *)tobj);
    }
}

HSD_Tlut *HSD_TlutAlloc(void)
{
    HSD_Tlut *tlut = hsdAllocMemPiece(sizeof(HSD_Tlut));
    HSD_ASSERT(2080, tlut);
    memset(tlut, 0, sizeof(HSD_Tlut));
    return tlut;
}

void HSD_TlutRemove(HSD_Tlut *tlut)
{
    if (tlut) {
        hsdFreeMemPiece(tlut, sizeof(HSD_Tlut));
    }
}

HSD_TObjTev *HSD_TObjTevAlloc(void)
{
    HSD_TObjTev *tev = hsdAllocMemPiece(sizeof(HSD_TObjTev));
    HSD_ASSERT(2123, tev);
    memset(tev, 0, sizeof(HSD_TObjTev));
    return tev;
}

HSD_ImageDesc *HSD_ImageDescAlloc(void)
{
    HSD_ImageDesc *idesc = hsdAllocMemPiece(sizeof(HSD_ImageDesc));
    HSD_ASSERT(2166, idesc);
    memset(idesc, 0, sizeof(HSD_ImageDesc));
    return idesc;
}

void HSD_ImageDescFree(HSD_ImageDesc *idesc)
{
    hsdFreeMemPiece(idesc, sizeof(HSD_ImageDesc));
}

static s32 TObjInit(HSD_Class *object)
{
    s32 result;
    result = hsdTObj.parent.head.parent->initialize(object);
    if (result >= 0) {
        ((HSD_TObj *)object)->original_id = 0xFFFF;
        result = 0;
    }
    return result;
}

static inline void HSD_TObjTevFree(HSD_TObjTev *tev)
{
    hsdFreeMemPiece(tev, sizeof(HSD_TObjTev));
}

static inline void HSD_TObjTevRemove(HSD_TObjTev *tev)
{
    if (tev) {
        HSD_TObjTevFree(tev);
    }
}

static void TObjRelease(HSD_Class *o)
{
    HSD_TObj *tobj = HSD_TOBJ(o);

    HSD_AObjRemove(tobj->aobj);
    HSD_TlutRemove(tobj->tlut);
    HSD_TObjTevRemove(tobj->tev);
    if (tobj->tluttbl) {
        int i;
        for (i = 0; tobj->tluttbl[i]; i++) {
            HSD_TlutRemove(tobj->tluttbl[i]);
        }
        HSD_Free(tobj->tluttbl);
    }

    HSD_PARENT_INFO(&hsdTObj)->release(o);
}

static void TObjAmnesia(HSD_ClassInfo *info)
{
    if (info == HSD_CLASS_INFO(default_class)) {
        default_class = NULL;
    }
    if (info == HSD_CLASS_INFO(&hsdTObj)) {
        tobj_head = NULL;
    }
    HSD_PARENT_INFO(&hsdTObj)->forget(info);
}

static void TObjInfoInit(void)
{
    hsdInitClassInfo(HSD_CLASS_INFO(&hsdTObj), HSD_CLASS_INFO(&hsdObj),
                     "sysdolphin_base_library", "hsd_tobj", sizeof(HSD_TObjInfo),
                     sizeof(HSD_TObj));

    HSD_CLASS_INFO(&hsdTObj)->initialize = TObjInit;
    HSD_CLASS_INFO(&hsdTObj)->release = TObjRelease;
    HSD_CLASS_INFO(&hsdTObj)->forget = TObjAmnesia;
    HSD_TOBJ_INFO(&hsdTObj)->load = TObjLoad;
    HSD_TOBJ_INFO(&hsdTObj)->make_texp = TObjMakeTExp;

    hsdTObj.make_mtx = MakeTextureMtx;
    hsdTObj.update = TObjUpdateFunc;
}
