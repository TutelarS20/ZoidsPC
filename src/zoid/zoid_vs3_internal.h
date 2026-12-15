#ifndef ZOIDS_ZOID_VS3_INTERNAL_H
#define ZOIDS_ZOID_VS3_INTERNAL_H

/*
 * Private header for the VS III code split out of src/zoid/zoid.cpp.
 * Only the zoid.cpp split units include it. Keep shared helpers and
 * entry points private to this group.
 */

#include "types.h"
#include "joint.h"

#ifdef __cplusplus
extern "C" {
#endif

#ifdef ZOIDS_PORT64
struct ZoidState;
struct MapUnitV2;
struct ZoidControlData;

/* Globals used by both halves of the split. */
extern s32 sCamNN;

/* Entry points moved to zoid_init_vs3.cpp. */
s32 ZoidInit__vs3(struct ZoidState *zoid, s32 type, s32 usb);
void ZoidInitAll_vs3(void);

/* Entry points moved to zoid_motion_vs3.cpp. */
void ZoidPutXZ_vs3(struct ZoidState *zoid);
void ZoidZdAll_vs3(void);
void ZoidDownBody_vs3(struct ZoidState *zoid);
bool zdWalkingOnFloor_vs3(struct ZoidState *zoid, u16 poly, f32 floor);
bool zdMeleeOnFloor_vs3(struct ZoidState *zoid, bool was_grounded);
bool zdWalkingAcrossSeam_vs3(struct ZoidState *zoid, u16 previous, f32 *floor);

/* Helpers that stay in zoid.cpp but are called by the moved VS III code. */
void ZoidStartPos_vs3(struct ZoidState *zoid, const struct MapUnitV2 *unit);
void ZoidInitControlDefaults_vs3(struct ZoidControlData *control);
s32 demo_env_int(const char *text, s32 fallback);
int scene_env_float(const char *text, float *value, const char **end_out);
void scene_log_effective(float x, float y, float z, float heading);

/* Former file-static helpers now shared with the moved VS III code. */
f32 HSD_JObjGetTranslationY(HSD_JObj *jobj);
f32 HSD_JObjGetTranslationZ(HSD_JObj *jobj);
extern const char lit_586[12];
bool zdWalkingQuadruped_vs3(struct ZoidState *zoid);
bool zdWalkableFloor_vs3(Vec3 point, f32 tolerance, u16 *selector, f32 *floor);
f32 zdGetBasePoly_vs3(struct ZoidState *zoid, f32 *point);
f32 absf(f32 value);
extern const f64 lit_1423[1];
extern const f64 lit_1886[1];
f32 HSD_JObjGetScaleX(HSD_JObj *jobj);
f32 HSD_JObjGetScaleY(HSD_JObj *jobj);
f32 HSD_JObjGetScaleZ(HSD_JObj *jobj);

struct CoObj;
struct CoDamage;
struct FootJoint;
struct GroundPolygon;
struct VoiceEntry;
struct ZoidLimb;

/* Entry points moved to zoid_vs3_a.cpp. */
void setCoDmg2_vs3(CoObj *first, CoObj *second, CoDamage *damage);
void ZoidInitParam_vs3(ZoidState *zoid);
void zdLoadOption2_vs3(ZoidState *zoid, s32 part);
void zdLoadOption_vs3(ZoidState *zoid, s32 part);
void ZoidInit1_vs3(ZoidState *zoid, s32 index, s32 slot);
void zdOptionUseOnOff_vs3(ZoidState *zoid, s32 on);
void zdOptionUseOK_vs3(ZoidState *zoid);

/* Entry points moved to zoid_vs3_b.cpp. */
f32 zdPosY_vs3(ZoidState *zoid, u16 *selector);
void sSetRxRzF_vs3(ZoidState *zoid, FootJoint *front, FootJoint *back, f32 *rx, f32 *rz);
void ZoidPutJumpingXZ_vs3(ZoidState *zoid);
void ZoidAllPutXZ_vs3(void);
void zdSearchPosPoly_vs3(ZoidState *zoid);
void zdCoStartPos_vs3(ZoidState *zoid);
void ZoidInertia_vs3(ZoidState *zoid);
s32 ZoidZdCoObj_vs3(ZoidState *zoid, ZoidState *other);
f32 zdCoCoMinR_vs3(ZoidState *a, ZoidState *b);
void zdGrdCoON_vs3(ZoidState *zoid, CoObj *co, s32 flag);
void ZoidGrdON_vs3(ZoidState *zoid);
void zdStep0f_vs3(ZoidState *zoid, f32 angle);
void zdStep1_vs3(ZoidState *zoid, s32 degrees);
f32 zdGoYA_vs3(ZoidState *zoid, f32 angle, f32 distance);
void zdSetXYZ2_vs3(ZoidState *zoid);
void zdGroundCoPolyClear_vs3(ZoidState *zoid, u8 *co);
s32 zdGrdCoPo00_vs3(CoObj *object, GroundPolygon *polygon);
f32 zdCoGrdRot_vs3(ZoidState *zoid, CoObj *object, Vec3 *direction, s32 count);
s32 zdGroundCoPoly_vs3(ZoidState *zoid, CoObj *object, s16 index, GroundPolygon *polygon,
                               s32 mode, Vec3 *movement, s32 *count, f32 weight);
s32 zdGroundPoly_vs3(ZoidState *zoid, s16 index, GroundPolygon *polygon, Vec3 *movement, s32 *count, s32 mode);
s32 zdGroundTBL_vs3(ZoidState *zoid, u16 *table, Vec3 *movement, s32 *count, s32 mode);
s32 ZoidGround_vs3(ZoidState *zoid);

/* Entry points moved to zoid_vs3_c.cpp. */
void zdEffectMount_vs3(ZoidState *zoid, s32 mount, s32 effect);
void ZoidSearchNextTarget_vs3(ZoidState *zoid);
void zdLen_vs3(s32 a, s32 b);
void zdAtk_vs3(ZoidState *zoid);
s32 hitCalc_vs3(ZoidState *attacker, s32 damage, ZoidState *zoid);
s32 hitCalc2_vs3(ZoidState *attacker, s32 damage, ZoidState *target);
void zdWeaponActLoop_vs3(ZoidState *zoid);
bool zdWeaponMountReady_vs3(const ZoidState *zoid);
void zdWeaponFire1_vs3(ZoidState *zoid);
void zdSmokeRecv_vs3(ZoidState *zoid);
void zdLockOnOff_vs3(ZoidState *zoid);
void ZoidWeaponActLoop_vs3(void);
void zdAtack1_vs3(ZoidState *zoid);

/* Entry points moved to zoid_vs3_d.cpp. */
void ZoidLinerAnimXor_vs3(HSD_JObj *joint, JointPose *pose, f32 fraction, ZoidState *zoid);
void zdVoiceScript_vs3(ZoidState *zoid);
s32 zdVoiceScriptCalc_vs3(VoiceEntry *entry, ZoidState *zoid, s32 a, s32 b);
void zdVoiceSc_vs3(ZoidState *zoid, s32 id);
void ZoidTo_vs3(ZoidState *zoid, ZoidLimb *limb, s32 ground);
void ZoidToFly_vs3(ZoidState *zoid);
void zdSetXYZ_vs3(ZoidState *zoid);
void *getAnimAobj_vs3(HSD_JObj *joint);
void zdAddAnimRy_vs3(ZoidState *zoid);
void zdAnimEffect_vs3(ZoidState *zoid, s32 animation);
void ZoidSetAnim_vs3(ZoidState *zoid, s32 animation);
void zdAtkTransOFF_vs3(ZoidState *zoid);
void ZoidAnim_vs3(ZoidState *zoid);
void ik3d_vs3(ZoidState *zoid, FootJoint *foot);
void ZoidAllDisp3_vs3(void);
void ZoidAllDisp_vs3(void);
void ZoidAllDispXLU_vs3(void);
s32 zdShadowLo_vs3(void *shadow, u8 *object);
void zdShadowLoChk_vs3(void *shadow, u8 *object);
void ZoidShadowLo_vs3(void *shadow, ZoidState *zoid);
void zdChgNormal_vs3(ZoidState *zoid);
void sdZoidAll_vs3(void);

/* File-local helpers shared by the dispatchers and the split units. */
#ifdef ENABLE_DEBUG_MENU
void zoid_rt_scan_native_groups(const ZoidState *zoid, s32 index, s32 type, u8 reserved[10]);
#endif
#ifdef ENABLE_DEBUG_MENU
s32 zoid_rt_pick_weapon_group(ZoidState *zoid, s32 type, s32 part, const u8 reserved[10]);
#endif
void ZoidPutJumpingXZ_core(ZoidState *zoid);
int port_paint_owner(int slot, const ZoidState *zoid);
void zdWeaponActLoop_impl(ZoidState *zoid, bool vs3);
#endif /* ZOIDS_PORT64 */

extern const f64 lit_2740[1];
extern const f32 lit_4347[1];

#ifdef ZOID_VS3_SHARED_HELPERS
#include "aobj.h"

extern void __assert(const char *file, s32 line, const char *expr);
extern void HSD_JObjSetMtxDirtySub(HSD_JObj *joint);
extern f64 __frsqrte(f64);

#pragma push
#pragma dont_inline off
#define lit_485 "jobj.h"
#define lit_486 "jobj"
#pragma auto_inline off
#define lit_1692 "aobj.h"
#define lit_1693 "aobj"
static inline s32 HSD_JObjMtxIsDirty(HSD_JObj *jobj)
{
    jobj ? (void)0 : __assert(lit_485, 605, lit_486);
    return !(jobj->flags & 0x00800000) && (jobj->flags & 0x40);
}

static inline void HSD_JObjSetMtxDirty(HSD_JObj *jobj)
{
    if (jobj != 0 && !HSD_JObjMtxIsDirty(jobj)) {
        HSD_JObjSetMtxDirtySub(jobj);
    }
}

static inline void HSD_JObjSetScaleX(HSD_JObj *jobj, f32 value)
{
    jobj ? (void)0 : __assert(lit_485, 805, lit_486);
    jobj->scale.x = value;
    if (!(jobj->flags & 0x02000000)) {
        HSD_JObjSetMtxDirty(jobj);
    }
}

static inline void HSD_JObjSetScaleY(HSD_JObj *jobj, f32 value)
{
    jobj ? (void)0 : __assert(lit_485, 819, lit_486);
    jobj->scale.y = value;
    if (!(jobj->flags & 0x02000000)) {
        HSD_JObjSetMtxDirty(jobj);
    }
}

static inline void HSD_JObjSetScaleZ(HSD_JObj *jobj, f32 value)
{
    jobj ? (void)0 : __assert(lit_485, 833, lit_486);
    jobj->scale.z = value;
    if (!(jobj->flags & 0x02000000)) {
        HSD_JObjSetMtxDirty(jobj);
    }
}

typedef struct ZoidAnimRyV2 {
    u8 pad_0000[0x1F7C];
    f32 child_matrix[3][4];
    f32 heading_delta;
} ZoidAnimRyV2;

static inline f32 sjSqrtf(f32 x)
{
    static const f64 _half = 0.5;
    static const f64 _three = 3.0;
    volatile f32 y;

    if (x > 0.0f) {
        f64 guess = __frsqrte((f64)x);
        guess = _half * guess * (_three - guess * guess * x);
        guess = _half * guess * (_three - guess * guess * x);
        guess = _half * guess * (_three - guess * guess * x);
        guess = _half * guess * (_three - guess * guess * x);
        y = (f32)(x * guess);
        return y;
    }
    return x;
}

static inline void HSD_JObjSetTranslateX(HSD_JObj *jobj, f32 value)
{
    jobj ? (void)0 : __assert(lit_485, 952, lit_486);
    jobj->translation.x = value;
    if (!(jobj->flags & 0x02000000)) {
        if (jobj != 0 && !HSD_JObjMtxIsDirty(jobj)) {
            HSD_JObjSetMtxDirtySub(jobj);
        }
    }
}

static inline void HSD_JObjSetTranslateY(HSD_JObj *jobj, f32 value)
{
    jobj ? (void)0 : __assert(lit_485, 966, lit_486);
    jobj->translation.y = value;
    if (!(jobj->flags & 0x02000000)) {
        if (jobj != 0 && !HSD_JObjMtxIsDirty(jobj)) {
            HSD_JObjSetMtxDirtySub(jobj);
        }
    }
}

static inline void HSD_JObjSetTranslateZ(HSD_JObj *jobj, f32 value)
{
    jobj ? (void)0 : __assert(lit_485, 980, lit_486);
    jobj->translation.z = value;
    if (!(jobj->flags & 0x02000000)) {
        if (jobj != 0 && !HSD_JObjMtxIsDirty(jobj)) {
            HSD_JObjSetMtxDirtySub(jobj);
        }
    }
}

static inline void HSD_JObjSetRotationX(HSD_JObj *jobj, f32 x)
{
    jobj ? (void)0 : __assert(lit_485, 676, lit_486);
    !(jobj->flags & 0x20000) ? (void)0 : __assert(lit_485, 677, "!(jobj->flags & JOBJ_USE_QUATERNION)");
    jobj->rotation[0] = x;
    if (!(jobj->flags & 0x02000000)) {
        if (jobj != 0 && !HSD_JObjMtxIsDirty(jobj)) {
            HSD_JObjSetMtxDirtySub(jobj);
        }
    }
}

static inline void HSD_JObjSetRotationY(HSD_JObj *jobj, f32 y)
{
    jobj ? (void)0 : __assert(lit_485, 696, lit_486);
    !(jobj->flags & 0x20000) ? (void)0 : __assert(lit_485, 697, "!(jobj->flags & JOBJ_USE_QUATERNION)");
    jobj->rotation[1] = y;
    if (!(jobj->flags & 0x02000000)) {
        if (jobj != 0 && !HSD_JObjMtxIsDirty(jobj)) {
            HSD_JObjSetMtxDirtySub(jobj);
        }
    }
}

static inline void HSD_JObjSetRotationZ(HSD_JObj *jobj, f32 z)
{
    jobj ? (void)0 : __assert(lit_485, 716, lit_486);
    !(jobj->flags & 0x20000) ? (void)0 : __assert(lit_485, 717, "!(jobj->flags & JOBJ_USE_QUATERNION)");
    jobj->rotation[2] = z;
    if (!(jobj->flags & 0x02000000)) {
        if (jobj != 0 && !HSD_JObjMtxIsDirty(jobj)) {
            HSD_JObjSetMtxDirtySub(jobj);
        }
    }
}

static inline f32 HSD_AObjGetEndFrame(HSD_AObj *aobj)
{
    aobj ? (void)0 : __assert("aobj.h", 171, "aobj");
    return aobj->end_frame;
}

static const f64 lit_1883[1] = { 0.001 };

static inline f32 HSD_AObjGetCurrentFrame(HSD_AObj *aobj)
{
    aobj ? (void)0 : __assert(lit_1692, 149, lit_1693);
    return aobj->current_frame;
}

static inline void ik3dSetTranslateX(HSD_JObj *jobj, f32 value)
{
    jobj ? (void)0 : __assert(lit_485, 952, lit_486);
    jobj->translation.x = value;
    if (!(jobj->flags & 0x02000000)) {
        if (jobj != 0 && !HSD_JObjMtxIsDirty(jobj)) {
            HSD_JObjSetMtxDirtySub(jobj);
        }
    }
}

static inline f32 ik3dGetRotationX(HSD_JObj *jobj)
{
    jobj ? (void)0 : __assert(lit_485, 748, lit_486);
    return jobj->rotation[0];
}

static inline f32 ik3dGetRotationY(HSD_JObj *jobj)
{
    jobj ? (void)0 : __assert(lit_485, 762, lit_486);
    return jobj->rotation[1];
}

static inline f32 ik3dGetRotationZ(HSD_JObj *jobj)
{
    jobj ? (void)0 : __assert(lit_485, 776, lit_486);
    return jobj->rotation[2];
}

#undef lit_485
#undef lit_486
#undef lit_1692
#undef lit_1693
#pragma pop
#endif /* ZOID_VS3_SHARED_HELPERS */

#ifdef __cplusplus
}
#endif

#endif /* ZOIDS_ZOID_VS3_INTERNAL_H */
