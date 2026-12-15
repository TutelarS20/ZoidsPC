#ifndef ZOIDS_JOINT_INTERNAL_H
#define ZOIDS_JOINT_INTERNAL_H

#include "jobj.h"

#define NULL 0
#define true 1
#define false 0
typedef s32 bool;
#define HSD_ASSERT(line, condition)                                                    \
    do {                                                                               \
        if (!(condition))                                                              \
            __assert("jobj.c", line, #condition);                                      \
    } while (0)
#define HSD_JOBJ_METHOD(o) ((HSD_JObjInfo *)((o)->class_info))
#define aobj animation
#define robj render_object
#define HSD_JObjSetMtxDirty(jobj)                                                      \
    do {                                                                               \
        if ((jobj) != NULL && !matrix_is_dirty(jobj))                                  \
            HSD_JObjSetMtxDirtySub(jobj);                                              \
    } while (0)
#define JOBJ_CLASSICAL_SCALE (1 << 3)
#define JOBJ_HIDDEN (1 << 4)
#define JOBJ_PTCL (1 << 5)
#define JOBJ_INSTANCE (1 << 12)
#define JOBJ_SPLINE (1 << 14)
#define JOBJ_USE_QUATERNION (1 << 17)
#define JOBJ_JOINT1 (1 << 21)
#define JOBJ_MTX_INDEP_SRT (1 << 25)
#define union_type_dobj(o) ((o)->flags & (JOBJ_PTCL | JOBJ_SPLINE) ? false : true)
#define mtx matrix
#define translate translation
#define hsd_obj joint
extern HSD_RObj *HSD_RObjGetByType(HSD_RObj *, u32, s32);

extern HSD_SList *ufc_callbacks;
void JObjUpdateFunc(void *obj, s32 type, AnimationValue *val);

#ifdef ZOIDS_PORT64
s32 port_jobj_suppressed(HSD_JObj *j);
#endif

#endif
