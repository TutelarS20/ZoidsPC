#include "joint_internal.h"

typedef void (*DPCtlCallback)(int, int, int, HSD_JObj *);
#define fobj functions
#define obj_type object_type
#define TYPE_JOBJ 12
extern void HSD_RObjRemoveAnimAllByFlags(HSD_RObj *, u32);
extern void HSD_RObjReqAnimAllByFlags(HSD_RObj *, f32, u32);
extern void HSD_RObjAddAnimAll(HSD_RObj *, HSD_RObjAnimJoint *);
extern void HSD_RObjAnimAll(HSD_RObj *);
extern void HSD_AObjInitEndCallBack(void);
extern void HSD_AObjInvokeCallBacks(void);
#define JOBJ_PTCL_BANK_MASK 0x3F
#define JOBJ_PTCL_OFFSET_SHIFT 6
#define JOBJ_PTCL_OFFSET_MASK 0xFFFFFF
#define JOINT_HEADER_ASSERT(line, condition)                                           \
    do {                                                                               \
        if (!(condition))                                                              \
            __assert("jobj.h", line, #condition);                                      \
    } while (0)
typedef void (*ufc_callback)(HSD_JObj *, s32, f32);
extern void splArcLengthPoint(Vec3 *, void *, f32);
#define HSD_A_J_ROTX 1
#define HSD_A_J_ROTY 2
#define HSD_A_J_ROTZ 3
#define HSD_A_J_PATH 4
#define HSD_A_J_TRAX 5
#define HSD_A_J_TRAY 6
#define HSD_A_J_TRAZ 7
#define HSD_A_J_SCAX 8
#define HSD_A_J_SCAY 9
#define HSD_A_J_SCAZ 10
#define HSD_A_J_NODE 11
#define HSD_A_J_BRANCH 12
#define HSD_A_J_SETBYTE0 20
#define HSD_A_J_SETFLOAT0 30
#define HSD_A_J_SETBYTE1 21
#define HSD_A_J_SETFLOAT1 31
#define HSD_A_J_SETBYTE2 22
#define HSD_A_J_SETFLOAT2 32
#define HSD_A_J_SETBYTE3 23
#define HSD_A_J_SETFLOAT3 33
#define HSD_A_J_SETBYTE4 24
#define HSD_A_J_SETFLOAT4 34
#define HSD_A_J_SETBYTE5 25
#define HSD_A_J_SETFLOAT5 35
#define HSD_A_J_SETBYTE6 26
#define HSD_A_J_SETFLOAT6 36
#define HSD_A_J_SETBYTE7 27
#define HSD_A_J_SETFLOAT7 37
#define HSD_A_J_SETBYTE8 28
#define HSD_A_J_SETFLOAT8 38
#define HSD_A_J_SETBYTE9 29
#define HSD_A_J_SETFLOAT9 39

#ifdef ZOIDS_PORT64
extern int zb_sampling_pose(void);
#endif
static void (*dptcl_callback)(int, int, int, HSD_JObj *);
static void (*jsound_callback)(s32);
static void (*ptcltgt_callback)(HSD_JObj *, s32);

void HSD_JObjRemoveAnimByFlags(HSD_JObj *jobj, u32 flags)
{
    if (jobj != NULL) {
        if (flags & 1) {
            HSD_AObjRemove(jobj->aobj);
            jobj->aobj = NULL;
        }
        if (union_type_dobj(jobj)) {
            HSD_DObjRemoveAnimAllByFlags(jobj->display_object, flags);
        }
        HSD_RObjRemoveAnimAllByFlags(jobj->robj, flags);
    }
}

void HSD_JObjRemoveAnimAllByFlags(HSD_JObj *jobj, u32 flags)
{
    if (jobj != NULL) {
        HSD_JObjRemoveAnimByFlags(jobj, flags);
        if (!(jobj->flags & JOBJ_INSTANCE)) {
            HSD_JObj *child = jobj->child;
            while (child != NULL) {
                HSD_JObjRemoveAnimAllByFlags(child, flags);
                child = child->next;
            }
        }
    }
}

void HSD_JObjRemoveAnim(HSD_JObj *jobj)
{
    HSD_JObjRemoveAnimByFlags(jobj, ALL_ANIM);
}

void HSD_JObjRemoveAnimAll(HSD_JObj *jobj)
{
    HSD_JObjRemoveAnimAllByFlags(jobj, ALL_ANIM);
}

void HSD_JObjReqAnimByFlags(HSD_JObj *jobj, u32 flags, f32 frame)
{
    bool has_dobj;
    if (jobj != NULL) {
        if (flags & 1) {
            HSD_AObjReqAnim(jobj->aobj, frame);
        }
        if (jobj->flags & (JOBJ_PTCL | JOBJ_SPLINE)) {
            has_dobj = false;
        } else {
            has_dobj = true;
        }
        if (has_dobj) {
            HSD_DObjReqAnimAllByFlags(jobj->display_object, frame, flags);
        }
        HSD_RObjReqAnimAllByFlags(jobj->robj, frame, flags);
    }
}

void HSD_JObjReqAnimAllByFlags(HSD_JObj *jobj, u32 flags, f32 frame)
{
    if (jobj != NULL) {
        HSD_JObjReqAnimByFlags(jobj, flags, frame);
        if (!(jobj->flags & JOBJ_INSTANCE)) {
            HSD_JObj *child = jobj->child;
            while (child != NULL) {
                HSD_JObjReqAnimAllByFlags(child, flags, frame);
                child = child->next;
            }
        }
    }
}

void HSD_JObjReqAnimAll(HSD_JObj *jobj, f32 frame)
{
    HSD_JObjReqAnimAllByFlags(jobj, ALL_ANIM, frame);
}

void HSD_JObjReqAnim(HSD_JObj *jobj, f32 frame)
{
    HSD_JObjReqAnimByFlags(jobj, ALL_ANIM, frame);
}

#pragma push
#pragma force_active on
static void JObjSortAnim(HSD_AObj *aobj)
{
    HSD_FObj *fobj;
    HSD_FObj **fobj_ptr;

    if (aobj == NULL || aobj->fobj == NULL) {
        return;
    }
    for (fobj_ptr = &aobj->fobj; *fobj_ptr != NULL; fobj_ptr = &fobj->next) {
        fobj = *fobj_ptr;
        if (fobj->obj_type == TYPE_JOBJ) {
            *fobj_ptr = fobj->next;
            fobj->next = aobj->fobj;
            aobj->fobj = fobj;
            break;
        }
    }
}
#pragma pop

void HSD_JObjAddAnim(HSD_JObj *jobj, HSD_AnimJoint *an_joint,
                     HSD_MatAnimJoint *mat_joint, HSD_ShapeAnimJoint *sh_joint)
{
    if (jobj != NULL) {
        if (an_joint != NULL) {
            if (jobj->aobj != NULL) {
                HSD_AObjRemove(jobj->aobj);
            }
            jobj->aobj = HSD_AObjLoadDesc(an_joint->aobjdesc);
            JObjSortAnim(jobj->aobj);
            HSD_RObjAddAnimAll(jobj->robj, an_joint->robj_anim);
            if (an_joint->flags & 1) {
                HSD_JObjSetFlags(jobj, JOBJ_CLASSICAL_SCALE);
            } else {
                HSD_JObjClearFlags(jobj, JOBJ_CLASSICAL_SCALE);
            }
        }
        if (union_type_dobj(jobj)) {
            HSD_DObjAddAnimAll(jobj->display_object,
                               mat_joint != NULL ? mat_joint->matanim : NULL,
                               sh_joint != NULL ? sh_joint->shapeanimdobj : NULL);
        }
    }
}

void HSD_JObjAddAnimAll(HSD_JObj *jobj, HSD_AnimJoint *ajoint, HSD_MatAnimJoint *mjoint,
                        HSD_ShapeAnimJoint *sjoint)
{
    HSD_JObj *jp;
    HSD_AnimJoint *aj;
    HSD_MatAnimJoint *mj;
    HSD_ShapeAnimJoint *sj;

    if (jobj != NULL) {
        HSD_JObjAddAnim(jobj, ajoint, mjoint, sjoint);
        if (!(jobj->flags & JOBJ_INSTANCE)) {
            jp = jobj->child;
            aj = ajoint != NULL ? ajoint->child : NULL;
            mj = mjoint != NULL ? mjoint->child : NULL;
            sj = sjoint != NULL ? sjoint->child : NULL;
            while (jp != NULL) {
                HSD_JObjAddAnimAll(jp, aj, mj, sj);
                jp = jp->next;
                aj = aj != NULL ? aj->next : NULL;
                mj = mj != NULL ? mj->next : NULL;
                sj = sj != NULL ? sj->next : NULL;
            }
        }
    }
}

static inline void HSD_JObjSetRotationX(HSD_JObj *jobj, f32 x)
{
    JOINT_HEADER_ASSERT(676, jobj);
    JOINT_HEADER_ASSERT(677, !(jobj->flags & JOBJ_USE_QUATERNION));
    jobj->rotation[0] = x;
    if (!(jobj->flags & JOBJ_MTX_INDEP_SRT)) {
        HSD_JObjSetMtxDirty(jobj);
    }
}
static inline void HSD_JObjSetRotationY(HSD_JObj *jobj, f32 y)
{
    JOINT_HEADER_ASSERT(696, jobj);
    JOINT_HEADER_ASSERT(697, !(jobj->flags & JOBJ_USE_QUATERNION));
    jobj->rotation[1] = y;
    if (!(jobj->flags & JOBJ_MTX_INDEP_SRT)) {
        HSD_JObjSetMtxDirty(jobj);
    }
}
static inline void HSD_JObjSetRotationZ(HSD_JObj *jobj, f32 z)
{
    JOINT_HEADER_ASSERT(716, jobj);
    JOINT_HEADER_ASSERT(717, !(jobj->flags & JOBJ_USE_QUATERNION));
    jobj->rotation[2] = z;
    if (!(jobj->flags & JOBJ_MTX_INDEP_SRT)) {
        HSD_JObjSetMtxDirty(jobj);
    }
}
static inline void HSD_JObjSetScaleX(HSD_JObj *jobj, f32 x)
{
    JOINT_HEADER_ASSERT(805, jobj);
    jobj->scale.x = x;
    if (!(jobj->flags & JOBJ_MTX_INDEP_SRT)) {
        HSD_JObjSetMtxDirty(jobj);
    }
}
static inline void HSD_JObjSetScaleY(HSD_JObj *jobj, f32 y)
{
    JOINT_HEADER_ASSERT(819, jobj);
    jobj->scale.y = y;
    if (!(jobj->flags & JOBJ_MTX_INDEP_SRT)) {
        HSD_JObjSetMtxDirty(jobj);
    }
}
static inline void HSD_JObjSetScaleZ(HSD_JObj *jobj, f32 z)
{
    JOINT_HEADER_ASSERT(833, jobj);
    jobj->scale.z = z;
    if (!(jobj->flags & JOBJ_MTX_INDEP_SRT)) {
        HSD_JObjSetMtxDirty(jobj);
    }
}
static inline void HSD_JObjSetTranslateX(HSD_JObj *jobj, f32 x)
{
    JOINT_HEADER_ASSERT(952, jobj);
    jobj->translate.x = x;
    if (!(jobj->flags & JOBJ_MTX_INDEP_SRT)) {
        HSD_JObjSetMtxDirty(jobj);
    }
}
static inline void HSD_JObjSetTranslateY(HSD_JObj *jobj, f32 y)
{
    JOINT_HEADER_ASSERT(966, jobj);
    jobj->translate.y = y;
    if (!(jobj->flags & JOBJ_MTX_INDEP_SRT)) {
        HSD_JObjSetMtxDirty(jobj);
    }
}
static inline void HSD_JObjSetTranslateZ(HSD_JObj *jobj, f32 z)
{
    JOINT_HEADER_ASSERT(980, jobj);
    jobj->translate.z = z;
    if (!(jobj->flags & JOBJ_MTX_INDEP_SRT)) {
        HSD_JObjSetMtxDirty(jobj);
    }
}
#pragma push
#pragma force_active on
void JObjUpdateFunc(void *obj, s32 type, AnimationValue *val)
{
    HSD_JObj *jobj = obj;
    Vec3 p;
    HSD_JObj *jp;
    HSD_RObj *robj;
    Mtx mtx;

    if (jobj != NULL) {
        switch (type) {
        case HSD_A_J_PATH:
            if (val->scalar < 0.0L) {
                val->scalar = 0.0F;
            }
            if (1.0L < val->scalar) {
                val->scalar = 1.0F;
            }
            HSD_ASSERT(590, jobj->aobj);
            jp = (HSD_JObj *)jobj->aobj->hsd_obj;
            HSD_ASSERT(592, jp);
            if (!jp->display_object)
                __assert("jobj.c", 593, "jp->u.spline");
            splArcLengthPoint(&p, jp->display_object, val->scalar);
            HSD_JObjSetTranslateX(jobj, p.x);
            HSD_JObjSetTranslateY(jobj, p.y);
            HSD_JObjSetTranslateZ(jobj, p.z);
            break;
        case HSD_A_J_ROTX:
            if (jobj->flags & JOBJ_JOINT1) {
                robj = HSD_RObjGetByType(jobj->robj, REFTYPE_IKHINT, 0);
                if (robj != NULL) {
                    robj->u.ik_hint.rotate_x = val->scalar;
                }
            }
            HSD_JObjSetRotationX(jobj, val->scalar);
            break;
        case HSD_A_J_ROTY:
            HSD_JObjSetRotationY(jobj, val->scalar);
            break;
        case HSD_A_J_ROTZ:
            HSD_JObjSetRotationZ(jobj, val->scalar);
            break;
        case HSD_A_J_TRAX:
            HSD_JObjSetTranslateX(jobj, val->scalar);
            break;
        case HSD_A_J_TRAY:
            HSD_JObjSetTranslateY(jobj, val->scalar);
            break;
        case HSD_A_J_TRAZ:
            HSD_JObjSetTranslateZ(jobj, val->scalar);
            break;
        case HSD_A_J_SCAX:
            HSD_JObjSetScaleX(jobj, val->scalar);
            break;
        case HSD_A_J_SCAY:
            HSD_JObjSetScaleY(jobj, val->scalar);
            break;
        case HSD_A_J_SCAZ:
            HSD_JObjSetScaleZ(jobj, val->scalar);
            break;
        case HSD_A_J_BRANCH:
            if (val->scalar > 0.5) {
                HSD_JObjClearFlagsAll(jobj, JOBJ_HIDDEN);
            } else {
                HSD_JObjSetFlagsAll(jobj, JOBJ_HIDDEN);
            }
            break;
        case HSD_A_J_NODE:
            if (val->scalar > 0.5) {
                HSD_JObjClearFlags(jobj, JOBJ_HIDDEN);
            } else {
                HSD_JObjSetFlags(jobj, JOBJ_HIDDEN);
            }
            break;
        case HSD_A_J_SETBYTE0:
        case HSD_A_J_SETBYTE1:
        case HSD_A_J_SETBYTE2:
        case HSD_A_J_SETBYTE3:
        case HSD_A_J_SETBYTE4:
        case HSD_A_J_SETBYTE5:
        case HSD_A_J_SETBYTE6:
        case HSD_A_J_SETBYTE7:
        case HSD_A_J_SETBYTE8:
        case HSD_A_J_SETBYTE9: {
            HSD_SList *callback_node = ufc_callbacks;
            while (callback_node != NULL) {
                ((ufc_callback)callback_node->data)(jobj, type, (f32)val->integer);
                callback_node = callback_node->next;
            }
            break;
        }
        case HSD_A_J_SETFLOAT0:
        case HSD_A_J_SETFLOAT1:
        case HSD_A_J_SETFLOAT2:
        case HSD_A_J_SETFLOAT3:
        case HSD_A_J_SETFLOAT4:
        case HSD_A_J_SETFLOAT5:
        case HSD_A_J_SETFLOAT6:
        case HSD_A_J_SETFLOAT7:
        case HSD_A_J_SETFLOAT8:
        case HSD_A_J_SETFLOAT9: {
            HSD_SList *callback_node = ufc_callbacks;
            while (callback_node != NULL) {
                ((ufc_callback)callback_node->data)(jobj, type, val->scalar);
                callback_node = callback_node->next;
            }
            break;
        }
        case JOBJ_UPDATE_PTCL: {
#ifdef ZOIDS_PORT64
            if (zb_sampling_pose()) break; // Snapshot seeks must not replay spawn keys.
#endif
            s32 iv = val->integer;
            s32 bank = iv & JOBJ_PTCL_BANK_MASK;
            s32 offset = iv >> JOBJ_PTCL_OFFSET_SHIFT & JOBJ_PTCL_OFFSET_MASK;
            if (dptcl_callback != NULL) {
                dptcl_callback(0, bank, offset, jobj);
            }
        } break;
        case JOBJ_UPDATE_SOUND:
#ifdef ZOIDS_PORT64
            if (zb_sampling_pose()) break;
#endif
            if (jsound_callback != NULL) {
                jsound_callback(val->integer);
            }
            break;
        case JOBJ_UPDATE_PTCL_TARGET:
            if (ptcltgt_callback != NULL) {
                ptcltgt_callback(jobj, val->integer);
            }
            break;
        case JOBJ_UPDATE_MTX_COL0:
            jobj->mtx[0][0] = val->vector.x;
            jobj->mtx[1][0] = val->vector.y;
            jobj->mtx[2][0] = val->vector.z;
            break;
        case JOBJ_UPDATE_MTX_COL1:
            jobj->mtx[0][1] = val->vector.x;
            jobj->mtx[1][1] = val->vector.y;
            jobj->mtx[2][1] = val->vector.z;
            break;
        case JOBJ_UPDATE_MTX_COL2:
            jobj->mtx[0][2] = val->vector.x;
            jobj->mtx[1][2] = val->vector.y;
            jobj->mtx[2][2] = val->vector.z;
            break;
        case JOBJ_UPDATE_MTX_COL3:
            jobj->mtx[0][3] = val->vector.x;
            jobj->mtx[1][3] = val->vector.y;
            jobj->mtx[2][3] = val->vector.z;
            break;
        case JOBJ_UPDATE_MTX_GET_SRT:
        case JOBJ_UPDATE_MTX_GET_ROTATION:
        case JOBJ_UPDATE_MTX_GET_TRANSLATE:
        case JOBJ_UPDATE_MTX_GET_SCALE:
            if (jobj->parent != NULL) {
                HSD_MtxInverseConcat(jobj->parent->mtx, jobj->mtx, mtx);
            } else {
                PSMTXCopy(jobj->mtx, mtx);
            }
            /* The u32 casts keep the original unsigned compares. */
            if ((u32)type == JOBJ_UPDATE_MTX_GET_SRT ||
                (u32)type == JOBJ_UPDATE_MTX_GET_TRANSLATE) {
                HSD_MtxGetTranslate(mtx, &jobj->translate);
            }
            if (type == JOBJ_UPDATE_MTX_GET_SRT || type == JOBJ_UPDATE_MTX_GET_ROTATION) {
                HSD_MtxGetRotation(mtx, (Vec3 *)jobj->rotation);
            }
            if ((u32)type == JOBJ_UPDATE_MTX_GET_SRT ||
                (u32)type == JOBJ_UPDATE_MTX_GET_SCALE) {
                HSD_MtxGetScale(mtx, &jobj->scale);
            }
            break;
        }
    }
}
#pragma pop

void HSD_JObjAnim(HSD_JObj *jobj)
{
    if (jobj != NULL) {
        HSD_JObjCheckDepend(jobj);
        HSD_AObjInterpretAnim(jobj->aobj, jobj, HSD_JOBJ_METHOD(jobj)->update);
        HSD_RObjAnimAll(jobj->robj);
        if (union_type_dobj(jobj)) {
            HSD_DObjAnimAll(jobj->display_object);
        }
    }
}

#pragma push
#pragma force_active on
static void JObjAnimAll(HSD_JObj *jobj)
{
    HSD_JObj *child;
    if (jobj != NULL) {
        HSD_JObjAnim(jobj);
        if (!(jobj->flags & JOBJ_INSTANCE)) {
            child = jobj->child;
            while (child != NULL) {
                JObjAnimAll(child);
                child = child->next;
            }
        }
    }
}
#pragma pop

void HSD_JObjAnimAll(HSD_JObj *jobj)
{
    if (jobj != NULL) {
        HSD_AObjInitEndCallBack();
        JObjAnimAll(jobj);
        HSD_AObjInvokeCallBacks();
    }
}

void HSD_JObjSetDPtclCallback(DPCtlCallback cb)
{
    dptcl_callback = cb;
}

void HSD_JObjSetPtclTargetCallback(void (*callback)(HSD_JObj *, s32))
{
    ptcltgt_callback = callback;
}

