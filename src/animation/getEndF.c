#include "jobj.h"
#include "aobj.h"
#ifdef ZOIDS_PORT64
#include "../../port/src/port_game.h"

static s32 getEndF2_vs3(HSD_AObj *animation)
{
    u32 flags;
    if (animation == 0) return 0;
    flags = HSD_AObjGetFlags(animation);
    return (flags & (AOBJ_REWINDED | AOBJ_NO_ANIM)) != 0 ||
           (animation->flags & AOBJ_REWINDED) != 0;
}

static s32 getEndF_vs3(HSD_JObj *joint)
{
    if (joint == 0)
        return 1;
    if (joint->animation != 0)
        return getEndF2_vs3(joint->animation);
    for (joint = joint->child; joint != 0; joint = joint->next) {
        if (getEndF_vs3(joint))
            return 1;
    }
    return 0;
}
#endif

#pragma dont_inline on
s32 getEndF(HSD_JObj *joint)
{
    u32 flags;

#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3)
        return getEndF_vs3(joint);
#endif
    if (joint == (void *)0)
        return 1;
    if (joint->animation != 0) {
        flags = HSD_AObjGetFlags(joint->animation);
        if (flags & AOBJ_REWINDED)
            return 1;
        if (flags & AOBJ_NO_ANIM)
            return 1;
        return 0;
    }
    for (joint = joint->child; joint != 0; joint = joint->next) {
        if (getEndF(joint) != 0)
            return 1;
    }
    return 0;
}

s32 getEndFALL(HSD_JObj *joint)
{
    if (joint == 0)
        return 1;
    if (getEndF2_vs3(joint->animation))
        return 1;
    // VS III portrait fades can be driven entirely by a material's alpha
    // track. Its rewind flag is only visible on the frame the fade finishes.
    for (HSD_DObj *d = HSD_JObjGetDObj(joint); d != 0; d = d->next) {
        if (d->mobj && getEndF2_vs3(d->mobj->aobj))
            return 1;
    }
    for (joint = joint->child; joint != 0; joint = joint->next) {
        if (getEndFALL(joint) != 0)
            return 1;
    }
    return 0;
}
