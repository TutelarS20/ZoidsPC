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

#include "ttl_main_vs3_internal.h"

#include "game_save.h"
#include "ttl_internal.h"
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
#include "../../port/src/mod/variant_mesh.h"
#include "../../port/src/port_main_menu.h"
#include "../../port/src/port_debug.h"
#include "../zoid/zoid_vs3.h"
#endif
#include "ttl_main_internal.h"
#ifdef ZOIDS_PORT64
#include "../../port/src/net_zoids_campaign.h"
#include "../../port/src/net_squad_garage.h"
#include "../../port/src/paint_style.h"
#define IveSave (zoids_campaign_native_records())
#endif

extern void sWeaponDispAllExcept(ZoidState *zoid);
extern void HSD_CObjSetEyePosition(HSD_CObj *cobj, f32 *pos);
extern void *fogG;
extern void sWeaponAnimAll(void);
extern void sWeaponMoveAll(void);
extern void sWeaponDispAll(void);
extern void menu_sDispBattleFarmWeapon(void);
extern void angLimit(f32 *value);
extern void sLinear1D(f32 *value, f32 target, f32 rate);
extern void HSD_CObjSetInterest(HSD_CObj *cobj, f32 *interest);
extern void sGlobal2Local(HSD_JObj *joint);
extern void sMakeDirty(HSD_JObj *joint);
extern void zdDispCursor(void);
f32 rPadX(void);
extern f32 lookCam[3];
#ifdef ZOIDS_PORT64
HSD_JObj *zoid_rt_gallery_center(void *zoid);
f32 *zoid_rt_position(void *zoid);
s32 *zoid_rt_current_animation(void *zoid);
const char *zoid_rt_name(s32 index);
s32 zoid_rt_type(s32 index);
#endif
#define ZOIDS_TTL_MAIN_GARAGE_MODELS_IMPLEMENTATION
#include "ttl_main_garage_models_internal.h"
#include "../../port/game/ttl_main_garage_hud_internal.h"
#include "../../port/game/ttl_main_garage_portraits_internal.h"
#include "../../port/game/ttl_main_garage_world_internal.h"
#include "../../port/game/ttl_main_paint_workshop_internal.h"
#ifdef ZOIDS_PORT64
static f32 rPadX_vs3(void)
{
    f32 ry = menuzoidry;
    HSD_JObj *p = GameMode.game_type == 8 ? zoid_rt_gallery_center(&Zoid[0]) : 0;
    if (!p) p = *(HSD_JObj **)((u8 *)Zoid + ZS_0594);
    if (!p) p = *(HSD_JObj **)((u8 *)Zoid + ZS_04F8);
    if (!p) p = Zoid[0].joint;
    f32 target = p ? p->matrix[1][3] : 0.0f;
    f32 y = GameMode.game_type == 8 ? 0.0f : sPad1->field_70;
    if (y > 0.35) lookCamY += 0.1;
    if (y < -0.35) lookCamY -= 0.1;
    if (y > -0.2 && y < 0.2) {
        if (lookCamY > target) {
            lookCamY -= 0.01;
            if (lookCamY < target) lookCamY = target;
        }
        if (lookCamY < target) {
            lookCamY += 0.01;
            if (lookCamY > target) lookCamY = target;
        }
    }
    if (GameMode.game_type == 8) sLinear1D(&lookCamY, target, 0.5f);
    if (lookCamY < 0.0f) lookCamY = 0.0f;
    if (lookCamY > 20.0f) lookCamY = 20.0f;
    if (GameMode.game_type != 8) {
        if (sPad1->field_6C > 0.35) ry += 0.0122173043474961;
        if (sPad1->field_6C < -0.35) ry -= 0.012391837103270758;
        angLimit(&ry);
        if (ry > 2.7925267555555555) ry = 2.79252672f;
        if (ry < -2.7925267555555555) ry = -2.79252672f;
        if (ry == 0.0f) ry = 0.00174532924f;
        menuzoidry = ry;
    }
    return ry;
}
#endif

f32 rPadX(void)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) return rPadX_vs3();
#endif
    f32 ry = menuzoidry;
    f32 absf;
    void *p;
    f32 f31 = 0.0f;
    f32 f30;
    f32 f29;

    p = *(void **)((u8 *)Zoid + ZS_0594);
    if (p == 0) {
        p = *(void **)((u8 *)Zoid + ZS_04F8);
    }
    if (p == 0) {
        p = *(void **)((u8 *)Zoid + ZS_0040);
    }
    if (p != 0) {
        f31 = *(f32 *)((u8 *)p + 0x60);
    }
    f30 = sPad1->field_70;
    if (f30 > 0.35) {
        lookCamY += 0.1;
    }
    if (f30 < -0.35) {
        lookCamY = lookCamY - 0.1;
    }
    absf = f30;
    *(u32 *)&absf &= 0x7fffffff;
    if (absf < 0.2) {
        if (lookCamY > f31) {
            lookCamY = lookCamY - 0.01;
            if (lookCamY < f31) {
                lookCamY = f31;
            }
        }
        if (lookCamY < f31) {
            lookCamY += 0.01;
            if (lookCamY > f31) {
                lookCamY = f31;
            }
        }
    }
    if (lookCamY < 0.0f) {
        lookCamY = 0.0f;
    }
    if (lookCamY > 20.0f) {
        lookCamY = 20.0f;
    }
    f29 = sPad1->field_6C;
    if (f29 > 0.35) {
        ry += 0.0122173043474961;
    }
    if (f29 < -0.35) {
        ry = ry - 0.012391837103270758;
    }
    angLimit(&ry);
    if (ry > 2.7925267555555555) {
        ry = 2.79252672f;
    }
    if (ry < -2.7925267555555555) {
        ry = -2.79252672f;
    }
    if (ry == 0.0f) {
        ry = 0.00174532924f;
    }
    menuzoidry = ry;
    return ry;
}
#pragma push
#pragma dont_inline off
void sMakeDirty(HSD_JObj *joint)
{
    if (!joint) return;
    if ((TTL_JOBJ_FLAGS(joint) & 0x800000) ||
        !(TTL_JOBJ_FLAGS(joint) & 0x40))
        HSD_JObjSetMtxDirtySub(joint);
    for (HSD_JObj *child = joint->child; child; child = child->next)
        sMakeDirty(child);
}

static inline void HSD_JObjSetRotationY(HSD_JObj *jobj, f32 y)
{
    jobj ? (void)0 : __assert(lit_3732, 0x2b8, lit_3733);
    !(TTL_JOBJ_FLAGS(jobj) & 0x20000) ? (void)0 : __assert(lit_3732, 0x2b9, "!(jobj->flags & JOBJ_USE_QUATERNION)");
    TTL_JOBJ_ROT_Y(jobj) = y;
    if (!(TTL_JOBJ_FLAGS(jobj) & 0x2000000)) {
        HSD_JObjSetMtxDirty(jobj);
    }
}


void menu_sDispBattleFarmBack(void)
{
    f32 fdead;
    s32 dead;
    s32 anim = 0;
    f32 pad;
    HSD_JObj *obj;

#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3 && farm_back_pad_cached_valid) {
        pad = farm_back_pad_cached;
        farm_back_pad_cached_valid = 0;
    } else
#endif
        pad = rPadX();
    fdead = 0.0f;
    dead = 0;
    if (menubackanm[0].cur != menubackanm[0].old) {
        menubackanm[0].state = 1;
        menubackanm[0].old = menubackanm[0].cur;
    }
    if (menubackanm[0].state == 1) {
        menubackanm[0].state = 2;
        SetAnimArc2((MenuArchive *)menu_back1p, 1, menubackanm[0].cur);
        menu_StageUpDownFlag = 0;
    }
    if (menubackanm[0].state == 2) {
        anim = jobjAnim(((MenuArchive *)menu_back1p)->joints[1]);
        if (anim != 0) {
            menubackanm[0].state = 3;
            menuanmend = 1;
            menu_StageUpDownFlag = 1;
            if (menubackanm[0].cur == 2 || menubackanm[0].cur == 3) {
                if (menubackanm[0].cur == 2) {
                    menubackanm[0].cur = 0;
                }
                if (menubackanm[0].cur == 3) {
                    menubackanm[0].cur = 1;
                }
                SetAnimArc2((MenuArchive *)menu_back1p, 1, menubackanm[0].cur);
                jobjAnim(((MenuArchive *)menu_back1p)->joints[1]);
            }
        }
    }
    obj = GetChild(((MenuArchive *)menu_back1p)->joints[1], 0, 2, -1, -1, -1);
    obj = GetChild(((MenuArchive *)menu_back1p)->joints[0], 0, -1, -1, -1, -1);
    HSD_JObjSetRotationY(obj, pad);
    sMakeMatrix(obj);
    obj = GetChild(((MenuArchive *)menu_back1p)->joints[1], 0, -1, -1, -1, -1);
    HSD_JObjSetRotationY(obj, pad);
    sMakeMatrix(obj);
    jobjDispAll(((MenuArchive *)menu_back1p)->joints[0]);
    jobjDispAll(((MenuArchive *)menu_back1p)->joints[1]);
}
#pragma pop
#undef lit_5105
#define lit_5105 "!(jobj->flags & JOBJ_USE_QUATERNION)"
#ifdef ZOIDS_PORT64
static void eyeCamPos_vs3(void)
{
    if (GameMode.game_type != 8) {
        eyeCam[0] = 0.0f;
        eyeCam[1] = port_shop_zoid_preview() ? 4.0f : 3.0f;
        eyeCam[2] = 19.5f;
    }
    HSD_CObjSetEyePosition(((MenuArchive *)menu_back1p)->cobj, eyeCam);
}
#endif
void eyeCamPos(void)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { eyeCamPos_vs3(); return; }
#endif
    eyeCam[0] = 0.0f;
    eyeCam[1] = 3.0f;
    eyeCam[2] = 19.5f;
    HSD_CObjSetEyePosition(((MenuArchive *)menu_back1p)->cobj, eyeCam);
}
typedef struct FarmVec {
    f32 x;
    f32 y;
    f32 z;
} FarmVec;

#ifdef ZOIDS_PORT64
static void garage_pose_model(ZoidState *model)
{
    HSD_JObj *obj = GetChild(((MenuArchive *)menu_back1p)->joints[1], 0, 2, -1, -1, -1);
    HSD_JObj *joint = model->joint;
    if (jobjAnim(joint))
        ZoidSetAnim(model, *zoid_rt_current_animation(model));
    sMakeMatrix(joint);
    jobjCopyPos(obj, joint);
    if (obj) {
        for (s32 i = 0; i < 3; i++)
            zoid_rt_position(model)[i] = obj->matrix[i][3];
        joint->translation.x = obj->matrix[0][3];
        joint->translation.y = obj->matrix[1][3];
        joint->translation.z = obj->matrix[2][3];
        sMakeDirty(joint);
    }
    if (joint->child)
        sMakeDirty(joint->child);
    sMakeMatrix(joint);
    if (obj)
        for (s32 i = 0; i < 3; i++)
            for (s32 j = 0; j < 4; j++)
                joint->matrix[i][j] = obj->matrix[i][j];
    sGlobal2Local(joint);
    if (joint->rotation[1] == 0.0f)
        joint->rotation[1] = (f32)(2.0 * 3.1415926 * (GameMode.game_type == 8 ? -30.0 : 1.0) / 360.0);
    sMakeDirty(joint);
    sMakeMatrix(joint);
}

void menu_sDispBattleFarmZoid_vs3(bool personal)
{
    const int paint_type = IveSave[0].field_15F4;
    if (paint_type < 0 || paint_type >= 300 || !Tea_zoiddat[paint_type].file[0] || !Zoid[0].joint)
        return;
    eyeCamPos();
    lookCam[0] = menubackintpos[0];
    lookCam[1] = menubackintpos[1] + lookCamY;
    lookCam[2] = menubackintpos[2];
    eyeCamPos();
    HSD_CObjSetInterest(((MenuArchive *)menu_back1p)->cobj, lookCam);
    garage_pose_model(&Zoid[0]);
    HSD_JObj *joint = Zoid[0].joint;
    /* Start before submitting the Zoid itself; JObjDispAll may decode/flush
       its primitives immediately rather than leaving them queued for the
       later HSD_CObjEndCurrent call in the FARM dispatcher. */
    port_garage_portrait_bounds_begin(joint, 1);
    /* This menu path draws the player Zoid directly rather than via
       ZoidAllDisp_vs3. Register the same player-1 identity around this draw
       so its paint.ini owner/model rule is evaluated by the normal batch path. */
    /* Farm selection can change Zoid[0] without updating GameZoid[0], which
       is populated for battle setup and may still name the previous model.
       Zoid[0].name is the archive stem actually loaded for the drawn model
       (the workshop preview uses the same archive identity). */
    if (personal) {
        const int owner = squad_campaign_active() ? PAINT_OWNER_REMOTE + zoids_lobby_player() :
            port_paint_hangar_owner(&IveSave[0], IveSave[0].zoid_slot);
        port_paint_set_instance_ex(0, zoid_rt_name(0), owner, 1.0f);
    }
    port_vs_display(zoid_rt_type(0), joint, nullptr);
    if (personal) port_paint_clear_instance();
    port_farm_cursor();
}
#endif

void menu_sDispBattleFarmZoid(void)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) {
        menu_sDispBattleFarmZoid_vs3(port_shop_lift != ShopLift::Stock);
        return;
    }
#endif
    HSD_JObj *obj = 0;
    HSD_JObj *joint = 0;
    s16 z = IveSave[0].field_15F4;
    s32 dead = 0;
    f32 rx = rPadX();
    f32 ry = 0.2 * sPad1->field_70;
    FarmVec v0 = { 0.0f, 0.0f, 0.0f };
    FarmVec v1 = { 0.0f, 0.0f, 0.0f };
    f32 f;
    s32 k;
    s32 j;

    if (z != -1 && Zoid[0].joint != 0) {
        dead = IveSave[0].field_15F4;
        f = 0.0f;
        eyeCamPos();
        v1.x = menubackintpos[0];
        v1.y = menubackintpos[1] + f;
        v1.z = menubackintpos[2];
        lookCam[0] = v1.x;
        lookCam[1] = v1.y + lookCamY;
        lookCam[2] = v1.z;
        eyeCamPos();
        HSD_CObjSetInterest(((MenuArchive *)menu_back1p)->cobj, lookCam);
        obj = GetChild(((MenuArchive *)menu_back1p)->joints[1], 0, 2, -1, -1, -1);
        joint = Zoid[0].joint;
        jobjAnim(joint);
        jobjCopyPos(obj, joint);
        for (k = 0; k < 3; k++)
            for (j = 0; j < 4; j++)
#ifdef ZOIDS_PORT64
                ((HSD_JObj *)joint)->matrix[k][j] = ((HSD_JObj *)obj)->matrix[k][j]; /* 0x44: 32-bit offset */
#else
                *(f32 *)((u8 *)joint + k * 16 + j * 4 + 0x44) = *(f32 *)((u8 *)obj + k * 16 + j * 4 + 0x44);
#endif
        HSD_JObjDispAll(joint, 0, 7, 0);
#ifdef ZOIDS_PORT64
        port_farm_cursor();
#else
        zdDispCursor();
#endif
    }
}

#ifdef ZOIDS_PORT64
void menu_sDispBattleFarmWeapon_vs3(void)
{
    fogG = 0;
    sWeaponAnimAll();
    sWeaponMoveAll();
    const int owner = port_shop_lift == ShopLift::Stock ? -1 :
        squad_campaign_active() ? PAINT_OWNER_REMOTE + zoids_lobby_player() :
        port_paint_hangar_owner(&IveSave[0], IveSave[0].zoid_slot);
    port_paint_set_instance_ex(0, zoid_rt_name(0), owner, 1.f);
    sWeaponDispAllExcept(zoid_rt_at(15));
    port_paint_clear_instance();
}
#endif

void menu_sDispBattleFarmWeapon(void)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { menu_sDispBattleFarmWeapon_vs3(); return; }
#endif
    sWeaponAnimAll();
    sWeaponMoveAll();
    sWeaponDispAll();
}

}
