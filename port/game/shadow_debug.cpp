extern "C" {
#pragma readonly_strings on
#pragma dont_inline on
#pragma bool off
#include "../../src/save/sub_unit_internal.h"
#pragma dont_inline off

#ifdef ENABLE_DEBUG_MENU
#include "../../port/include/port_debug_menu_bridge.h"

void shadowRendering_hd_dbg(HSD_Shadow *shadow, s32 index)
{
    float sun_dir[3] = {0.4f, 0.78f, 0.48f};
    float radius = 46.0f;
    int intensity = 128;
    int include_weapons = 1;
    float zpos[3] = {0.0f, 0.0f, 0.0f};
    Vec3 interest;
    Vec3 position;

    if (!shadow || !shadow->camera)
        return;
    port_dbg_menu_get_hd_shadow_params(sun_dir, &radius, &intensity, &include_weapons);
    zoid_rt_get_position_by_index((int)index, zpos);

    interest.x = zpos[0];
    interest.y = zpos[1];
    interest.z = zpos[2];
    if (interest.x == 0.0f && interest.y == 0.0f && interest.z == 0.0f && camTmp != 0) {
        interest = camTmp->eye;
    }

    /* Correct sign: sun_dir points toward the light. This legacy silhouette
       projector has no receiver depth and cannot reject sunward terrain.
       Synced Vanilla uses CSM instead; do not "fix" this by reversing the sun
       or lifting its elevation (both disagree with the visible solar disc). */
    position.x = interest.x + sun_dir[0] * 450.0f;
    position.y = interest.y + sun_dir[1] * 450.0f;
    position.z = interest.z + sun_dir[2] * 450.0f;

    HSD_CObjSetProjectionType(shadow->camera, PROJ_ORTHO);
    HSD_CObjSetNear(shadow->camera, 1.0f);
    HSD_CObjSetFar(shadow->camera, 1200.0f);
    HSD_ShadowSetSize(shadow, 480, 480);

    HSD_CObjSetInterest(shadow->camera, &interest);
    HSD_CObjSetEyePosition(shadow->camera, &position);

    HSD_ShadowDeleteObject(shadow, 0);
    zoid_rt_add_hd_shadow_objects((void *)shadow, (int)index, radius * 1.65f, include_weapons);

    HSD_ShadowSetViewingRect(shadow, radius, -radius, -radius, radius);
    HSD_ShadowSetIntensity(shadow, (u8)intensity);

    HSD_StartRender(HSD_RP_OFFSCREEN);
    HSD_ShadowInit(shadow);
    HSD_ShadowStartRender(shadow);
    HSD_ShadowEndRender(shadow);
    HSD_EndRender();
}
#endif
#pragma readonly_strings off
}
