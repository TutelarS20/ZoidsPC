extern "C" {
#pragma readonly_strings on
#pragma dont_inline on
#pragma bool off
#include "zoid_internal.h"
#include "ground_collision.h"
#define lit_485 "jobj.h"
#define lit_486 "jobj"

extern void HSD_JObjSetFlags(HSD_JObj *joint, u32 flags);
extern void HSD_JObjClearFlags(HSD_JObj *joint, u32 flags);
extern void HSD_ShadowAddObject(HSD_Shadow *shadow, HSD_JObj *joint);

#define co ((CoObj *)object)
s32 zdShadowLo(void *shadow, u8 *object)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) return zdShadowLo_vs3(shadow, object);
#endif
    s32 visible;
    u16 polygon_index;
    GroundPolygon *polygon;
    Vec3 *normal;

    if (co == (void *)0) {
        return 1;
    }
    if (co->joint == (void *)0) {
        return 1;
    }
    visible = 1;
    polygon_index = co->ground_polygon_index;
    if (polygon_index != 0xFFFF) {
        polygon = &grdcPolygon[polygon_index];
        normal = &grdcNormal[polygon->normal_index];
        if (normal->y < 0.5) {
            visible = 0;
        }
    }
    if (visible == 0) {
        HSD_JObjSetFlags(co->joint, 0x10);
        return 0;
    }
    HSD_JObjClearFlags(co->joint, 0x10);
    HSD_ShadowAddObject((HSD_Shadow *)shadow, co->joint);
    return 1;
}
#undef co
extern void HSD_JObjSetFlags(HSD_JObj *joint, u32 flags);
extern void HSD_JObjClearFlags(HSD_JObj *joint, u32 flags);
extern void HSD_ShadowAddObject(HSD_Shadow *shadow, HSD_JObj *joint);

#define co ((CoObj *)object)
void zdShadowLoChk(void *shadow, u8 *object)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { zdShadowLoChk_vs3(shadow, object); return; }
#endif
    u16 polygon;
    f32 position[3];
    GroundMask filter;
    GroundPolygon *poly;
    Vec3 *normal;
    s32 index;
    s32 ok;
    f32 ground;

    if (co != 0 && co->joint != 0) {
        for (index = 0; index < 3; index++) {
            position[index] = co->joint->matrix[index][3];
        }
        filter = (GroundMask){{0x1B, 0, 0, 0}};
        ground = sColPosAndY((Vec3 *)position, &polygon, &filter);
        ok = 1;
        if (ground > position[1]) {
            ok = 0;
        }
        if (polygon != 0xFFFF) {
            poly = &grdcPolygon[polygon];
            normal = &grdcNormal[poly->normal_index];
            if (normal->y < 0.5) {
                ok = 0;
            }
        }
        if (ok == 0) {
            HSD_JObjSetFlags(co->joint, 0x10);
        } else {
            HSD_JObjClearFlags(co->joint, 0x10);
            HSD_ShadowAddObject((HSD_Shadow *)shadow, co->joint);
        }
    }
}
#undef co
extern s32 zdShadowLo(void *shadow, u8 *object);
extern void zdShadowLoChk(void *shadow, u8 *object);

#define Zoid ((ZoidState *)Zoid)


void ZoidShadowLo(void *shadow, ZoidState *zoid)
{
    s32 i;
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { ZoidShadowLo_vs3(shadow, zoid); return; }
#endif

    if (zoid->joint != (void *)0) {
        if (zdShadowLo(shadow, zoid->bust_coobj) != 0) {
            if (zdShadowLo(shadow, zoid->neck_coobj) != 0) {
                zdShadowLo(shadow, zoid->head_coobj);
            }
        }
        zdShadowLo(shadow, zoid->hip_coobj);
        for (i = 0; i < 8; i++) {
            zdShadowLo(shadow, zoid->tail_coobjs[i]);
        }
        zdShadowLo(shadow, zoid->l_arm1_coobj);
        zdShadowLo(shadow, zoid->l_arm2_coobj);
        zdShadowLo(shadow, zoid->r_arm1_coobj);
        zdShadowLo(shadow, zoid->r_arm2_coobj);
        zdShadowLo(shadow, zoid->l_leg1_coobj);
        zdShadowLo(shadow, zoid->l_leg2_coobj);
        zdShadowLo(shadow, zoid->r_leg1_coobj);
        zdShadowLo(shadow, zoid->r_leg2_coobj);
        zdShadowLoChk(shadow, zoid->l_foot_coobj);
        zdShadowLoChk(shadow, zoid->r_foot_coobj);
    }
}

extern f64 __frsqrte(f64);
extern void PSMTXRotTrig(f32 m[3][4], s32 axis, f32 sin, f32 cos);
extern void PSMTXCopy(f32 src[3][4], f32 dst[3][4]);
extern void HSD_JObjDispAll(HSD_JObj *joint, void *a, s32 b, s32 c);

#pragma push
#pragma dont_inline off
static inline f32 sdSqrtf(f32 x)
{
    volatile f32 y;

    if (x > 0.0f) {
        f64 guess = __frsqrte((f64)x);
        guess = 0.5 * guess * (3.0 - guess * guess * x);
        guess = 0.5 * guess * (3.0 - guess * guess * x);
        guess = 0.5 * guess * (3.0 - guess * guess * x);
        guess = 0.5 * guess * (3.0 - guess * guess * x);
        y = (f32)(x * guess);
        return y;
    }
    return x;
}

#define sdSetMtxDirty(jobj) \
    do { \
        if ((jobj) != 0 && !HSD_JObjMtxIsDirty(jobj)) \
            HSD_JObjSetMtxDirtySub(jobj); \
    } while (0)

static inline void sdJObjCopyMtx(HSD_JObj *jobj, f32 mtx[3][4])
{
    jobj ? (void)0 : __assert(lit_485, 1173, lit_486);
    mtx ? (void)0 : __assert(lit_485, 1174, "mtx");
    PSMTXCopy(mtx, jobj->matrix);
    jobj->flags |= 0x03800000;
    sdSetMtxDirty(jobj);
}

static inline void sdJObjClearUserMtx(HSD_JObj *jobj)
{
    jobj ? (void)0 : __assert(lit_485, 1199, lit_486);
    jobj->flags &= ~0x03800000;
    sdSetMtxDirty(jobj);
}

void sdDisp1(HSD_JObj *joint)
{
    Vec3 *normal;
    f32 m[3][4];
    f32 x;
    f32 rot[3][4];
    f32 z;
    s32 j;
    f32 pos[3];
    u16 selector;
    f32 len;
    GroundPolygon *poly;
    f32 y;
    s32 i;

    if (joint == (void *)0)
        return;
    for (i = 0; i < 3; i++) {
        for (j = 0; j < 4; j++)
            m[i][j] = joint->matrix[i][j];
        pos[i] = m[i][3];
    }
    for (j = 0; j < 3; j++) {
        m[1][j] *= 0.1;
        m[0][j] *= 2.0f;
        m[2][j] *= 2.0f;
    }
    m[1][3] = zdColPosY(pos, &selector);
    poly = 0;
    if (selector != GROUND_POLYGON_NONE)
        poly = &grdcPolygon[selector];
    if (poly != 0) {
        normal = &grdcNormal[poly->normal_index];
        x = normal->x;
        y = normal->y;
        len = sdSqrtf(x * x + y * y);
        if (len > 0.0f) {
            x /= len;
            y /= len;
            PSMTXRotTrig(rot, 'Z', -x, -y);
            PSMTXConcat(m, rot, m);
        }
        y = normal->y;
        z = normal->z;
        len = sdSqrtf(z * z + y * y);
        if (len > 0.0f) {
            z /= len;
            y /= len;
            PSMTXRotTrig(rot, 'X', -z, -y);
            PSMTXConcat(m, rot, m);
        }
        y = normal->y;
        x = normal->x;
        z = normal->z;
        len = sdSqrtf(x * x + y * y + z * z);
        if (len) {
            y /= len;
            for (j = 0; j < 3; j++) {
                m[0][j] /= y;
                m[2][j] /= y;
            }
        }
    }
    sdJObjCopyMtx(sdTest->models[0], m);
    HSD_JObjDispAll(sdTest->models[0], 0, 7, 0);
    sdJObjClearUserMtx(sdTest->models[0]);
}
#undef sdSetMtxDirty
#pragma pop

void sdZoidParts(ZoidState *zoid)
{
    s32 i;

    if (zoid != (void *)0 && zoid->joint != (void *)0) {
        sdDisp1(*(HSD_JObj **)zoid->head_coobj);
        sdDisp1(*(HSD_JObj **)zoid->neck_coobj);
        sdDisp1(*(HSD_JObj **)zoid->bust_coobj);
        sdDisp1(*(HSD_JObj **)zoid->hip_coobj);
        for (i = 0; i < 8; i++) {
            sdDisp1(*(HSD_JObj **)zoid->tail_coobjs[i]);
        }
        sdDisp1(*(HSD_JObj **)zoid->l_arm1_coobj);
        sdDisp1(*(HSD_JObj **)zoid->l_arm2_coobj);
        sdDisp1(*(HSD_JObj **)zoid->r_arm1_coobj);
        sdDisp1(*(HSD_JObj **)zoid->r_arm2_coobj);
        sdDisp1(*(HSD_JObj **)zoid->l_leg1_coobj);
        sdDisp1(*(HSD_JObj **)zoid->l_leg2_coobj);
        sdDisp1(*(HSD_JObj **)zoid->r_leg1_coobj);
        sdDisp1(*(HSD_JObj **)zoid->r_leg2_coobj);
    }
}
typedef struct SdPEV2 {
    u8 pad_00[8];
    u8 z_comp;
} SdPEV2;
typedef struct SdMObjV2 {
    u8 pad_00[P64SZ(0x10, 0x20)];
    SdPEV2 *pe;
} SdMObjV2;
typedef struct SdDObjV2 {
    u8 pad_00[P64SZ(8, 0x10)];
    SdMObjV2 *mobj;
} SdDObjV2;
extern s32 nowShadow;
extern void sdZoidParts(ZoidState *zoid);

#define Zoid ((ZoidState *)Zoid)
void sdZoidAll(void)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { sdZoidAll_vs3(); return; }
#endif
    s32 i;

    if (nowShadow == 1) {
        ((SdDObjV2 *)sdTest->models[0]->display_object)->mobj->pe->z_comp = 1;
        for (i = 0; i < 16; i++) {
            sdZoidParts(&Zoid[i]);
        }
    }
}
#undef Zoid

}
