extern "C" {
#pragma readonly_strings on
#pragma dont_inline on
#pragma bool off
#include "sub_unit_internal.h"
#ifdef ENABLE_DEBUG_MENU
#include "../../port/include/port_debug_menu_bridge.h"
#endif

#pragma dont_inline off
#ifdef ZOIDS_PORT64
void shadowRendering_vs3(HSD_Shadow *shadow, s32 index)
{
    if (shadow == 0) return;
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
    HSD_LObj *light = (HSD_LObj *)HSD_ShadowGetUserData(shadow);
    if (light == 0) {
        OSReport("lobj NULL\n");
        return;
    }
    if (light->flags & LOBJ_HIDDEN) return;

    Vec3 interest = camTmp->eye;
    Vec3 position = camTmp->eye;
    if (Stg.absolute == 0) {
        position.y += 800.0f;
        if (Stg.y >= 0) {
            position.x = interest.x + Stg.x;
            position.y = interest.y + Stg.y;
            position.z = interest.z + Stg.z;
        }
    } else {
        position.x = Stg.x;
        position.y = Stg.y;
        position.z = Stg.z;
    }
    if (shadow->camera == 0) {
        OSReport("shadow->camera is NULL \n");
        return;
    }
    HSD_CObjSetInterest(shadow->camera, &interest);
    if (position.y <= interest.y) position.y = interest.y + 100.0f;
    HSD_CObjSetEyePosition(shadow->camera, &position);
    shadowSetZoid(shadow, index);

    Vec3 eye, up;
    HSD_ViewingRect rect;
    HSD_CObjGetEyePosition(shadow->camera, &eye);
    HSD_CObjGetUpVector(shadow->camera, &up);
    HSD_ViewingRectInit(&rect, &eye, &interest, &up,
        (light->flags & (u32)LOBJ_TYPE_MASK) != (u32)LOBJ_INFINITE);
    const f32 size = 10.0f;
    const f32 radius = 80.0f;
    const f32 radians = 0.7853981256484985f;
    HSD_ViewingRectAddRect(&rect, &interest, size, -size, -size, size);
    eye.x = interest.x + radius * sinf(camTmp->yaw);
    eye.y = interest.y;
    eye.z = interest.z + radius * cosf(camTmp->yaw);
    HSD_ViewingRectAddRect(&rect, &eye, size, -size, -size, size);
    eye.x = interest.x + radius * sinf(camTmp->yaw + radians);
    eye.z = interest.z + radius * cosf(camTmp->yaw + radians);
    HSD_ViewingRectAddRect(&rect, &eye, size, -size, -size, size);
    eye.x = interest.x + radius * sinf(camTmp->yaw - radians);
    eye.z = interest.z + radius * cosf(camTmp->yaw - radians);
    HSD_ViewingRectAddRect(&rect, &eye, size, -size, -size, size);
    f32 distance = HSD_CObjGetEyeDistance(shadow->camera);
    if (distance <= 1000000.0f && distance > 0.0f) {
        if (distance == 1000000.0f) {
            OSReport(" -- NaN --");
            return;
        }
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
}
#endif
#pragma readonly_strings off
}
