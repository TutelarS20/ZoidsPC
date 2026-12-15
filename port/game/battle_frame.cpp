extern "C" {
#pragma readonly_strings on
#pragma dont_inline on
#pragma bool off
#include "../../src/game/main_unit_internal.h"

#ifdef ZOIDS_PORT64
void battle_frame_debug_enemies(s32 &i, s32 &k, ZoidState *&z)
{
    /* debug battle: move the enemies right in front of the player, facing it
       (enemy_near = distance in game units; the start loop above already placed them) */
    {
        s32 d = port_dbg_int("enemy_near");
        if (d > 0 && Zoid[0].joint != (void *)0) {
            f32 h = Zoid[0].heading;
            f32 fx = sinf(h), fz = cosf(h);       /* forward */
            f32 rx = cosf(h), rz = -sinf(h);      /* right */
            s32 n = 0;
            for (i = 1; i < 16; i++) {
                if (Zoid[i].joint != (void *)0 && Zoid[i].slot != Zoid[0].slot) {
                    n++;
                }
            }
            k = 0;
            for (i = 1; i < 16; i++) {
                z = &Zoid[i];
                if (z->joint == (void *)0 || z->slot == Zoid[0].slot) {
                    continue;
                }
                z->position[0] = Zoid[0].position[0] + fx * d + rx * ((k - (n - 1) / 2.0f) * d * 0.6f);
                z->position[2] = Zoid[0].position[2] + fz * d + rz * ((k - (n - 1) / 2.0f) * d * 0.6f);
                z->position[1] = Zoid[0].position[1];
                z->heading = h + 3.14159265f; /* facing the player */
                zdOnGround(z);
                zdCoStartPos(z);
                zdCoStartPos(z);
                k++;
            }
        }
    }
    /* debug battle: give every enemy the same health
       (enemy_hp = health value; 0 keeps the stage's own values) */
    {
        s32 hp = port_dbg_int("enemy_hp");
        if (hp > 0) {
            for (i = 1; i < 16; i++) {
                if (Zoid[i].joint != (void *)0 && Zoid[i].slot != Zoid[0].slot) {
                    Zoid[i].health = hp;
                }
            }
        }
    }
}
#endif

#ifdef ZOIDS_PORT64
void battle_frame_debug_timer(void)
{
    /* debug battle: override the battle time (seconds -> frames; 0 keeps the
       mode's own time; only applies when the battle actually has a timer) */
    {
        s32 bt = port_dbg_int("battle_time");
        if (bt > 0 && gameTime > 0) {
            gameTime = bt * 60;
        }
    }
}
#endif

#ifdef ZOIDS_PORT64
bool battle_frame_timer_running(void)
{
            /* debug battle: the battle timer stays where it is */
            if (port_dbg_int("time_freeze") == 0
#ifdef ENABLE_DEBUG_MENU
                && !port_dbg_menu_time_frozen()
#endif
            )
                return true;
    return false;
}
#endif

#ifdef ZOIDS_PORT64
void battle_frame_post_camera(void)
{
        port_gfx_mark_battle();
        if (sCamNN == 1) {
            float view[3][4], projection[7], viewport[6];
            camera_rt_read_gx_projection(camTmp, projection, viewport);
            if (camera_rt_read_view(camTmp, view)) {
                port_gfx_set_post_camera_view(view, projection, viewport, port_battle_stage_id());
            } else
                port_gfx_set_post_camera(projection, viewport);
        }
}
#endif

#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
void battle_frame_camera_lighting(void)
{
    if (port_menu_scene_active()) camera_rt_menu_scene_camera(camTmp);
    port_dbg_menu_apply_sky_lighting(camTmp->lights);
}
#endif

#if defined(ZOIDS_PORT64) && (defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY))
void battle_frame_csm(int shadow_mode)
{
    if (shadow_mode == PORT_DBG_SHADOW_CSM)
        port_csm_draw(camTmp, camTmp->cobj, port_battle_primary_camera());
}
#endif

#pragma readonly_strings off
}
