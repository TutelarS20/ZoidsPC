#include "zoid3.h"
#include "model_archive.h"
#ifdef ZOIDS_PORT64
#include "../../port/src/port_game.h"
#endif

#pragma auto_inline off
#pragma readonly_strings on

extern ModelArchive *ending;
extern s32 dOn;
extern struct HSD_Fog *fogG;
extern void HSD_FogSet(struct HSD_Fog *fog);
extern void HSD_SetZSortMode(s32 a, s32 b);
extern void jobjDispAll(HSD_JObj *joint);
extern void jobjCopyPosS(HSD_JObj *source, HSD_JObj *target);
extern void HSD_JObjSetMtxDirtySub(HSD_JObj *jobj);
extern void sWeaponAnimAll(void);
extern void sWeaponMoveAll(void);
extern void sWeaponDispAll(void);
extern void __assert(const char *file, u32 line, const char *condition);

static inline s32 HSD_JObjMtxIsDirty(HSD_JObj *jobj)
{
    jobj ? (void)0 : __assert("jobj.h", 605, "jobj");
    return !(jobj->flags & 0x00800000) && (jobj->flags & 0x40);
}

static inline void HSD_JObjSetRotationY(HSD_JObj *jobj, f32 y)
{
    jobj ? (void)0 : __assert("jobj.h", 696, "jobj");
    !(jobj->flags & 0x20000) ? (void)0 : __assert("jobj.h", 697, "!(jobj->flags & JOBJ_USE_QUATERNION)");
    jobj->rotation[1] = y;
    if (!(jobj->flags & 0x02000000)) {
        if (jobj != 0 && !HSD_JObjMtxIsDirty(jobj))
            HSD_JObjSetMtxDirtySub(jobj);
    }
}

extern void jobjCopyPos(HSD_JObj *src, HSD_JObj *dst);

#ifdef ZOIDS_PORT64
#include "cobj.h"
#include "../../port/include/port_host.h"
extern int port_paint_battle_owner(int pilot);
extern void port_paint_set_instance_ex(int, const char *, int, float);
extern void port_paint_clear_instance(void);
extern void port_gx_set_layer(u32 layer);

void closeDisp_vs3(int enhanced_sky)
{
    if (dOn != 0) {
        HSD_SetZSortMode(0, 0);
        if (fogG != 0)
            HSD_FogSet(fogG);
        port_gx_set_kind(PORT_GFX_KIND_STAGE);
        /* ending.dat groups wreckage, distant hills and the sky dome
           under model 5. Keep the animated terrain and the hills. */
        HSD_JObj *scene = ending->models[5];
        HSD_JObj *dome = scene ? scene->child : 0;
        if (dome) dome = dome->next;
        if (dome) dome = dome->next;
        const u32 hidden = 1u << 4; /* JOBJ_HIDDEN */
        int hide = enhanced_sky && dome && !dome->next && !(dome->flags & hidden);
        if (hide) dome->flags |= hidden;
        port_env_draw_credits(ending->camera, ending->lights, fogG, scene, ending->models[2]);
        if (fogG) HSD_FogSet(fogG);
        jobjDispAll(scene);
        if (hide) dome->flags &= ~hidden;
        if (fogG != 0)
            HSD_FogSet(0);
        jobjDispAll(ending->models[2]);
        port_gx_set_kind(PORT_GFX_KIND_DEFAULT);
        jobjCopyPosS(ending->models[4], Zoid[0].joint);
        /* Match the focal plane to the animated placement joint. */
        if (ending->models[4]) {
            const float *z = ending->camera->view_mtx[2];
            float focus = -z[3];
            for (int i = 0; i < 3; ++i)
                focus -= z[i] * ending->models[4]->matrix[i][3];
            port_gfx_set_focus_distance(focus);
        }
        HSD_JObjSetRotationY(Zoid[0].joint, -1.570796251296997f);
        port_gx_set_kind(PORT_GFX_KIND_ZOID);
        port_paint_set_instance_ex(0, Zoid[0].name, port_paint_battle_owner(0), 1.0f);
        jobjDispAll(Zoid[0].joint);
        port_paint_clear_instance();
        port_gx_set_kind(PORT_GFX_KIND_DEFAULT);
        sWeaponAnimAll();
        sWeaponMoveAll();
        sWeaponDispAll();
        /* The scrolling foreground is drawn separately, after the Zoid. */
        port_gx_set_kind(PORT_GFX_KIND_STAGE);
        jobjDispAll(ending->models[1]);
        port_gx_set_kind(PORT_GFX_KIND_DEFAULT);
        /* Composite the letterbox and staff roll after weather and temporal AA. */
        port_gx_set_layer(PORT_GFX_LAYER_2D);
        jobjDispAll(ending->models[3]);
        jobjDispAll(ending->models[0]);
        if (fogG != 0)
            HSD_FogSet(0);
    }
}
#endif

void closeDisp(void)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { closeDisp_vs3(0); return; }
#endif
    if (dOn != 0) {
        if (fogG != 0)
            HSD_FogSet(fogG);
        jobjDispAll(ending->models[0]);
        jobjDispAll(ending->models[1]);
        if (fogG != 0)
            HSD_FogSet(0);
        jobjDispAll(ending->models[2]);
        if (fogG != 0)
            HSD_FogSet(fogG);
        jobjDispAll(ending->models[3]);
        jobjDispAll(ending->models[4]);
        jobjDispAll(ending->models[5]);
        jobjCopyPos(ending->models[4], Zoid[0].joint);
        HSD_JObjSetRotationY(Zoid[0].joint, -1.5707963f);
        if (fogG != 0)
            HSD_FogSet(0);
        jobjDispAll(Zoid[0].joint);
        if (fogG != 0)
            HSD_FogSet(0);
        sWeaponAnimAll();
        sWeaponMoveAll();
        sWeaponDispAll();
        if (fogG != 0)
            HSD_FogSet(0);
    }
}
