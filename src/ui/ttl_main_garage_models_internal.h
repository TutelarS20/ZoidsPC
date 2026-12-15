#ifndef ZOIDS_TTL_MAIN_GARAGE_MODELS_INTERNAL_H
#define ZOIDS_TTL_MAIN_GARAGE_MODELS_INTERNAL_H

#if !defined(ZOIDS_PORT64) || defined(ZOIDS_TTL_MAIN_GARAGE_MODELS_IMPLEMENTATION)
#pragma force_active on
#ifdef ZOIDS_PORT64
extern "C++" {
namespace ttl_vs3 { __declspec(section ".sdata2") extern const char lit_3732[7] = "jobj.h"; }
namespace ttl_vs3 { __declspec(section ".sdata2") extern const char lit_3733[5] = "jobj"; }
}
#else
namespace { __declspec(section ".sdata2") extern const char lit_3732[7] = "jobj.h"; }
namespace { __declspec(section ".sdata2") extern const char lit_3733[5] = "jobj"; }
#endif
#pragma force_active off
#endif

#ifndef ZOIDS_PORT64
namespace { extern const char lit_3732[7]; extern const char lit_3733[5]; }

static inline s32 HSD_JObjMtxIsDirty(HSD_JObj *jobj)
{
    jobj ? (void)0 : __assert(lit_3732, 0x25d, lit_3733);
    return !(TTL_JOBJ_FLAGS(jobj) & 0x800000) && (TTL_JOBJ_FLAGS(jobj) & 0x40);
}

static inline void HSD_JObjSetMtxDirty(HSD_JObj *jobj)
{
    if (jobj != 0 && !HSD_JObjMtxIsDirty(jobj)) {
        HSD_JObjSetMtxDirtySub(jobj);
    }
}
#endif

#ifdef ZOIDS_PORT64
extern "C" {
void menu_sDispBattleFarmZoid_vs3(bool personal);
void menu_sDispBattleFarmWeapon_vs3(void);
}
#endif

#endif
