#include "../../port/src/port_menu_scope.h"
extern "C" {
#pragma readonly_strings on
#pragma dont_inline on
#pragma bool off
#include "types.h"
#ifndef MODELARCHIVE_MODELS_OFS /* port64: include/port64/static_desc.h */
#define MODELARCHIVE_MODELS_OFS 0x3C
#endif

#define NULL ((void *)0)

#include "../../src/ui/ttl_main_vs3_internal.h"

#include "game_save.h"
#include "../../src/ui/ttl_internal.h"
#include "../../port/src/port_vanilla_config.h"

typedef struct HSD_JObj HSD_JObj;
/* the inline JObj accessors below used GameCube word offsets (flags at word 5, rotation at
   7, scale at 11, translation at 14); the 64-bit HSD_JObj is laid out differently */
#ifdef ZOIDS_PORT64
#include "joint.h"
#include "dvd_file.h"
#define TTL_JOBJ_FLAGS(j) ((j)->flags)
#define TTL_JOBJ_ROT_Y(j) ((j)->rotation[1])
#define TTL_JOBJ_SCALE_X(j) ((j)->scale.x)
#define TTL_JOBJ_TRANS_X(j) ((j)->translation.x)
#define TTL_JOBJ_TRANS_Y(j) ((j)->translation.y)
#else
#define TTL_JOBJ_FLAGS(j) (((u32 *)(j))[5])
#define TTL_JOBJ_ROT_Y(j) (((f32 *)(j))[8])
#define TTL_JOBJ_SCALE_X(j) (((f32 *)(j))[11])
#define TTL_JOBJ_TRANS_X(j) (((f32 *)(j))[14])
#define TTL_JOBJ_TRANS_Y(j) (((f32 *)(j))[15])
#endif
#ifdef ZOIDS_PORT64
#include "../../port/src/port_ui_game.h"
#include "../../port/src/port_game.h"
#include "../../port/src/port_main_menu.h"
#include "../../port/src/port_debug.h"
#include "../../src/zoid/zoid_vs3.h"
#endif
#include "../../src/ui/ttl_main_internal.h"

#ifdef ZOIDS_PORT64
u32 PSMTXInverse(f32 src[3][4], f32 dst[3][4]);
#endif
#define ZOIDS_TTL_MAIN_GARAGE_MAP_IMPLEMENTATION
#include "ttl_main_garage_map_internal.h"
#include "ttl_main_garage_world_internal.h"
#ifdef ZOIDS_PORT64
extern void HSD_JObjSetupMatrix(HSD_JObj *joint); /* include/robj.h */
extern void HSD_CObjGetViewingMtx(HSD_CObj *cobj, f32 view[3][4]); /* the view_mtx copy */
extern f32 HSD_CObjGetTop(HSD_CObj *cobj);
extern f32 HSD_CObjGetBottom(HSD_CObj *cobj);
extern f32 HSD_CObjGetLeft(HSD_CObj *cobj);
extern f32 HSD_CObjGetRight(HSD_CObj *cobj);
extern f32 tanf(f32 x);
extern f32 sqrtf(f32 x);
#endif
#pragma push
#pragma dont_inline off

#ifdef ZOIDS_PORT64
/* Keep joint publication in the original 4:3 space. Only the GX draw sees
   the offset: invert port_joint_screen at this root's animated eye depth,
   then express the camera-right displacement in its parent's local basis. */
void port_map_draw(HSD_JObj *j, f32 dp, bool children = true, bool hide_surface = false)
{
    if (!j) return;
    if (port_menu_capture_on()) dp=0; /* captured chrome gets the editor transform once */
    Vec3 saved = j->translation;
    void *surface = j->display_object;
    if (dp != 0) {
        HSD_CObj *cam = ((MenuArchive *)menu1p)->cobj;
        Mtx view, inv;
        HSD_JObjSetupMatrix(j);
        HSD_CObjGetViewingMtx(cam, view);
        f32 width = HSD_CObjGetRight(cam) - HSD_CObjGetLeft(cam);
        if (HSD_CObjGetProjectionType(cam) == PORT_PROJ_PERSPECTIVE) {
            f32 ez = view[2][3];
            for (int i=0; i<3; ++i) ez += view[2][i]*j->matrix[i][3];
            width *= -ez*tanf(HSD_CObjGetFov(cam)*0.00872664626f)/HSD_CObjGetTop(cam);
        }
        f32 d = dp*width/1440.f;
        Vec3 right = {view[0][0], view[0][1], view[0][2]};
        if (j->parent) {
            if (PSMTXInverse(j->parent->matrix, inv)) {
                right.x = right.y = right.z = 0;
                for (int i=0; i<3; ++i) {
                    right.x += inv[0][i]*view[0][i];
                    right.y += inv[1][i]*view[0][i];
                    right.z += inv[2][i]*view[0][i];
                }
            } else d = 0;
        }
        j->translation.x += d*right.x;
        j->translation.y += d*right.y;
        j->translation.z += d*right.z;
        HSD_JObjSetMtxDirty(j);
        sMakeMatrix(j);
    }
    if (hide_surface) j->display_object = 0;
    if (children) jobjDispAll(j); else jobjDisp(j);
    if (hide_surface) j->display_object = surface;
    if (dp != 0) {
        j->translation = saved;
        HSD_JObjSetMtxDirty(j);
        sMakeMatrix(j);
    }
}

#include "../src/localization.h"
bool port_map_description(PortMapInfo &map, const char *source)
{
    if (const char *line = port_campaign_text(source)) {
        unsigned i = 0;
        while (i+1 < sizeof map.description && line[i]) { map.description[i] = line[i]; ++i; }
        map.description[i] = 0;
    } else {
        port_disc_text(map.description, sizeof map.description, source, 0x122);
    }
    return map.description[0] != 0;
}
#endif

#pragma pop
}
