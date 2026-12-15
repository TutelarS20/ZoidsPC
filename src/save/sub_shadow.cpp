extern "C" {
#pragma readonly_strings on
#pragma dont_inline on
#pragma bool off
#include "sub_unit_internal.h"
#ifdef ENABLE_DEBUG_MENU
#include "../../port/include/port_debug_menu_bridge.h"
#endif


typedef struct ZoidState {
    char name[0x58];
    void *joint;
    u8 pad044[0x1E44];
    u8 us_pad_1C2C[0xC];
    u8 pad044_us[0x1C0];
    f32 distances[0x10];
    u8 pad1e20[0x180];
} ZoidState;

extern ZoidState Zoid[16];
extern void ZoidShadowLo(void *shadow, ZoidState *zoid);
static inline f32 wsinf(f32 angle)
{
    return sinf(angle);
}

static inline f32 wcosf(f32 angle)
{
    return cosf(angle);
}

#pragma force_active on
extern "C++" { namespace sub_shadow_detail {
extern const char lit_380[9] = "shadow.h";
} }
static const char lit_391[20] = "shadow alloc error\n";
extern "C++" { namespace sub_shadow_detail {
extern const char lit_381[7] = "shadow";
} }
static const char lit_392[6] = "Sub.c";
static const char lit_393[2] = "0";
static const f32 lit_394[1] = { 0.1f };
static const f32 lit_395[1] = { 1000.0f };
#pragma force_active off
#ifdef ZOIDS_PORT64
extern void shadowSetZoidObjects_vs3(void *shadow, s32 index);
static void shadowSetZoid_vs3(void *shadow, s32 index)
{
    if (shadow == 0) return;
    HSD_ShadowDeleteObject((HSD_Shadow *)shadow, 0);
    shadowSetZoidObjects_vs3(shadow, index);
}
#endif
#ifndef ZOIDS_PORT64
static
#endif
void shadowSetZoid(void *shadow, s32 index)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { shadowSetZoid_vs3(shadow, index); return; }
#endif
    s32 i;

    HSD_ShadowDeleteObject((HSD_Shadow *)shadow, 0);
    ZoidShadowLo(shadow, &Zoid[index]);
    for (i = 0; i < 16; i++) {
        if (i != index && Zoid[index].joint != (void *)0 && !(Zoid[index].distances[i] > 100.0f)) {
            ZoidShadowLo(shadow, &Zoid[i]);
        }
    }
}
#pragma dont_inline off

void shadowRendering(HSD_Shadow *shadow, s32 index)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { shadowRendering_vs3(shadow, index); return; }
#endif
    HSD_LObj *light;
    Vec3 interest;
    HSD_ViewingRect rect;
    Vec3 eye;
    Vec3 up;
    Vec3 position;
    f32 size = 10.0f;
    f32 radius = 80.0f;
    f32 radians = (f32)DEG2RAD_D(45.0);

    if (shadow == 0) {
        OSReport("error!! shadow is NULL  zdNum=%d \n", index);
        return;
    }
#ifdef ENABLE_DEBUG_MENU
    {
        int smode = port_dbg_menu_get_shadow_mode();
        if (smode == PORT_DBG_SHADOW_OFF || smode == PORT_DBG_SHADOW_CSM) {
            HSD_ShadowSetActive(shadow, 0);
            return;
        }
        if (smode == PORT_DBG_SHADOW_HD_SUN) {
            shadowRendering_hd_dbg(shadow, index);
            return;
        }
        HSD_ShadowSetSize(shadow, 512, 512);
    }
#endif
    if (camTmp == 0) {
        OSReport("camTmp is NULL \n");
        return;
    }
    light = (HSD_LObj *)HSD_ShadowGetUserData(shadow);
    if (light == 0) {
        OSReport("lobj NULL\n");
        return;
    }
    if (light->flags & LOBJ_HIDDEN)
        return;
    shadowSetZoid(shadow, index);
    interest.x = camTmp->eye.x;
    interest.y = camTmp->eye.y;
    interest.z = camTmp->eye.z;
    position.x = camTmp->eye.x;
    position.y = 800.0f + camTmp->eye.y;
    position.z = camTmp->eye.z;
    if (shadow->camera == 0) {
        OSReport("shadow->camera is NULL \n");
        return;
    }
    HSD_CObjSetInterest(shadow->camera, &interest);
    HSD_CObjSetEyePosition(shadow->camera, &position);
    HSD_CObjGetEyePosition(shadow->camera, &eye);
    HSD_CObjGetUpVector(shadow->camera, &up);
    HSD_ViewingRectInit(&rect, &eye, &interest, &up,
                       (light->flags & (u32)LOBJ_TYPE_MASK) == (u32)LOBJ_INFINITE ? 0 : 1);
    HSD_ViewingRectAddRect(&rect, &interest, size, -size, -size, size);
    eye.x = interest.x + radius * wsinf(camTmp->yaw);
    eye.y = interest.y;
    eye.z = interest.z + radius * wcosf(camTmp->yaw);
    HSD_ViewingRectAddRect(&rect, &eye, size, -size, -size, size);
    eye.x = interest.x + radius * wsinf(camTmp->yaw + radians);
    eye.y = interest.y;
    eye.z = interest.z + radius * wcosf(camTmp->yaw + radians);
    HSD_ViewingRectAddRect(&rect, &eye, size, -size, -size, size);
    eye.x = interest.x + radius * wsinf(camTmp->yaw - radians);
    eye.y = interest.y;
    eye.z = interest.z + radius * wcosf(camTmp->yaw - radians);
    HSD_ViewingRectAddRect(&rect, &eye, size, -size, -size, size);
    if (HSD_ViewingRectCheck(&rect) != 0)
        HSD_ShadowSetViewingRect(shadow, rect.top, rect.bottom, rect.left, rect.right);
    else
        HSD_ShadowSetViewingRect(shadow, size, -size, -size, size);
    HSD_ShadowSetIntensity(shadow, 128);
    HSD_StartRender(HSD_RP_OFFSCREEN);
    HSD_ShadowInit(shadow);
    HSD_ShadowStartRender(shadow);
    HSD_ShadowEndRender(shadow);
    HSD_EndRender();
}
#pragma dont_inline on
#undef lit_433
#define lit_433 "error!! shadow is NULL  zdNum=%d \n"
#undef lit_434
#define lit_434 "camTmp is NULL \n"
#undef lit_435
#define lit_435 "lobj NULL\n"
#undef lit_437
#define lit_437 "shadow->camera is NULL \n"
#pragma readonly_strings off
}
