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
#include "../../port/src/localization.h"
#include "../../port/src/port_main_menu.h"
#include "../../port/src/port_debug.h"
#include "../zoid/zoid_vs3.h"
#endif
#include "ttl_main_internal.h"

extern s32 menufncStoryMode01(void);
extern void menu_sDispBattleFarmWeapon(void);
extern void GXGetCullMode(s32 *mode);
#include "ttl_main_garage_models_internal.h"
#include "../../port/game/ttl_main_garage_hud_internal.h"
#include "../../port/game/ttl_main_garage_world_internal.h"
#ifdef ZOIDS_PORT64
static s32 bl_demo_portraits_loaded = 0;
#endif
s32 menufncStoryMode01(void)
{
    s16 i = 0;

#ifdef ZOIDS_PORT64
    if (PORT_IS_BL_CAMPAIGN)
        menudemo[0] = LoadArc2("menu/demo/demo_bl.dat");
    else
#endif
        menudemo[0] = LoadArc2("menu/demo/demo.dat");
#ifdef ZOIDS_PORT64
    bl_demo_portraits_loaded = 0;
    if (PORT_IS_BL_CAMPAIGN) {
        menudemo[1] = LoadArc2("menu/demo/demosell00_bl.dat");
        if (menudemo[1] != NULL) {
            bl_demo_portraits_loaded = 1;
            menudemo[2] = LoadArc2("menu/demo/demosell01_bl.dat");
            if (menudemo[2] == NULL)
                menudemo[2] = LoadArc2("menu/demo/demosell01.dat");
        } else {
            menudemo[1] = LoadArc2("menu/demo/demosell00.dat");
            menudemo[2] = LoadArc2("menu/demo/demosell01.dat");
        }
        menudemo[3] = LoadArc2("menu/demo/demosell02_bl.dat");
        if (menudemo[3] == NULL)
            menudemo[3] = LoadArc2("menu/demo/demosell02.dat");
    } else
#endif
    {
        menudemo[1] = LoadArc2("menu/demo/demosell00.dat");
        menudemo[2] = LoadArc2("menu/demo/demosell01.dat");
        menudemo[3] = LoadArc2("menu/demo/demosell02.dat");
    }
    GameMode.map = IveSave[0].stage;
    menu_MissionDemo();
    for (i = 0; i < 4; i++) {
        if (menudemo[i] != NULL) {
            PurgeArc2(menudemo[i]);
            menudemo[i] = NULL;
        }
    }
#ifdef ZOIDS_PORT64
    bl_demo_portraits_loaded = 0;
#endif
    return 101;
}
#undef lit_790
#define lit_790 "menu/demo/demo.dat"
#undef lit_791
#define lit_791 "menu/demo/demosell00.dat"
#undef lit_792
#define lit_792 "menu/demo/demosell01.dat"
#undef lit_793
#define lit_793 "menu/demo/demosell02.dat"
#pragma force_active on
static const char lit_795[9] = "\x8b\xa4\x98" "a\x8d\x91\x8cR";
static const char lit_809[16] = "MenuStoryMode2\n";
static const char lit_810[17] = "TEST STORY MODE2";
#pragma force_active off

void menu_sDispMissionEntry(void)
{
    s32 unused0 = 0;
    s32 unused1 = 0;
    s32 unused2 = 0;
    s32 unused3 = 0;
    s32 unused4 = 0;

    HSD_StartRender(0);
    HSD_SetZSortMode(1, 1);
    if (HSD_CObjSetCurrent(((MenuArchive *)menu_back1p)->cobj) != 0) {
        HSD_LObjSetCurrentAll(((MenuArchive *)menu_back1p)->lobj);
        HSD_LObjSetupInit(((MenuArchive *)menu_back1p)->cobj);
        GXSetCullMode(2);
#ifdef ZOIDS_PORT64
        garage_draw_menu_world(true);
#else
        menu_sDispBattleFarmBack();
        menu_sDispBattleFarmZoid();
        menu_sDispBattleFarmWeapon();
        HSD_CObjEndCurrent();
#endif
        GXSetCullMode(2);
    }
    HSD_SetZSortMode(0, 0);
    if (HSD_CObjSetCurrent(((MenuArchive *)menu1p)->cobj) != 0) {
        BL_MENU_CAMERA("mission_entry");
        HSD_LObjSetCurrentAll(((MenuArchive *)menu1p)->lobj);
        HSD_LObjSetupInit(((MenuArchive *)menu1p)->cobj);
        GXSetCullMode(0);
#ifdef ZOIDS_PORT64
        if (menumode != -1) port_menu_header(PORT_TITLE_ENTRY);
        else menu_sDispBattleFarmTitle();
#else
        menu_sDispBattleFarmTitle();
        if (menumode != -1) menu_sDispBattleFarmTitleSubButton();
#endif
        if (menumode != -1) {
            menu_sDispMisEntryPersonPartner();
            {
                BL_MENU_CAMERA("entry.roster");
                menu_sDispMisEntryPersonPartnerZoidPic();
                menu_sDispBattleEntryPersonZoidStatus();
                menu_sDispMissionEntryPilotZoidList();
                menu_sDispBattleEntryPersonPartnerZoidSelectFrame();
            }
            menu_sDispDetailAll();
        }
        HSD_CObjEndCurrent();
        GXSetCullMode(2);
    }
    HSD_EndRender();
    debugmenudraw();
    vsyncN++;
}

#pragma push
#pragma dont_inline off

#ifndef ZOIDS_PORT64
static inline void HSD_JObjSetScaleX(HSD_JObj *jobj, f32 x)
{
    jobj ? (void)0 : __assert(lit_3732, 0x325, lit_3733);
    TTL_JOBJ_SCALE_X(jobj) = x;
    if (!(TTL_JOBJ_FLAGS(jobj) & 0x2000000)) {
        HSD_JObjSetMtxDirty(jobj);
    }
}
#endif

static inline void HSD_JObjSetScaleXP(HSD_JObj *jobj, const f32 *x)
{
    jobj ? (void)0 : __assert(lit_3732, 0x325, lit_3733);
    TTL_JOBJ_SCALE_X(jobj) = *x;
    if (!(TTL_JOBJ_FLAGS(jobj) & 0x2000000)) {
        HSD_JObjSetMtxDirty(jobj);
    }
}

void menu_sDispMissionDemoPerson(s16 no)
{
#ifdef ZOIDS_PORT64
    port_story_nameplate(no, nullptr);
    if (PORT_IS_VS3 && !(PORT_IS_BL_CAMPAIGN && bl_demo_portraits_loaded)) {
        menu_sDispMissionDemoPerson_vs3(no);
        return;
    }
#endif
    s32 unused = 0;
    s32 cull;
    s16 dead = 0;
    HSD_JObj *name = 0;
    HSD_JObj *obj = 0;
    HSD_JObj *root = 0;
    HSD_JObj *jobj = 0;
    s32 idx = 0;
    s32 done = 0;
    s32 anim;
    s32 y;
    s32 x;
    s32 pic;
    s32 end;

    if (no == 0) {
        idx = *(s16 *)(Tea_demomsg + menudemoC * 0x16 + 2);
    } else {
        idx = *(s16 *)(Tea_demomsg + menudemoC * 0x16 + 6);
    }
    if (idx == -1) {
        menudemoanmend[no] = 1;
        return;
    }
    root = GetChild(((MenuArchive *)menudemo[2])->joints[no], 0, -1, -1, -1, -1);
    jobj = ((MenuArchive *)menudemo[1])->joints[0];
    obj = GetChild(jobj, 0, idx, -1, -1, -1);
    if (((s16 (*)[3])menudemocha)[no][1] == ((s16 (*)[3])menudemocha)[no][2]) {
        (void)0;
    }
    if (((s16 (*)[3])menudemocha)[no][0] == 1) {
        s32 tbl[6] = {3, 2, 0, 1, 1, 2};

        y = ((s16 (*)[3])menudemocha)[no][1];
        x = ((s16 (*)[3])menudemocha)[no][1];
        switch (((s16 (*)[3])menudemocha)[no][1]) {
        case 0:
            break;
        case 1:
            x = 2;
            break;
        case 2:
            break;
        case 3:
            x = 2;
            break;
        case 4:
            y = 2;
            break;
        case 5:
            y = 2;
            break;
        }
        SetAnimArc2((MenuArchive *)menudemo[2], no, y);
        SetAnimArc2((MenuArchive *)menudemo[1], 0, tbl[x]);
        ((s16 (*)[3])menudemocha)[no][0] = 2;
    }
    if (((s16 (*)[3])menudemocha)[no][0] == 2) {
        anim = jobjAnim(((MenuArchive *)menudemo[2])->joints[no]);
        end = jobjAnim(jobj);
        switch (((s16 (*)[3])menudemocha)[no][1]) {
        case 0:
            done = anim;
            break;
        case 1:
            done = anim;
            break;
        case 2:
            done = anim;
            break;
        case 3:
            done = anim;
            break;
        case 4:
            done = end;
            break;
        case 5:
            done = end;
            break;
        }
        if (done != 0) {
            menudemoanmend[no] = 1;
            ((s16 (*)[3])menudemocha)[no][0] = 3;
            switch (((s16 (*)[3])menudemocha)[no][1]) {
            case 0:
                return;
            case 1:
                ((s16 (*)[3])menudemocha)[no][1] = 2;
                ((s16 (*)[3])menudemocha)[no][0] = 2;
                break;
            case 3:
                ((s16 (*)[3])menudemocha)[no][1] = 0;
                ((s16 (*)[3])menudemocha)[no][0] = 2;
                break;
            case 4:
                ((s16 (*)[3])menudemocha)[no][1] = 0;
                ((s16 (*)[3])menudemocha)[no][0] = 2;
                break;
            case 5:
                ((s16 (*)[3])menudemocha)[no][1] = 2;
                ((s16 (*)[3])menudemocha)[no][0] = 2;
                break;
            default:
                ((s16 (*)[3])menudemocha)[no][0] = 2;
                break;
            }
            if (((s16 (*)[3])menudemocha)[no][1] == 0) {
                SetAnimArc2((MenuArchive *)menudemo[2], no, 0);
            } else {
                SetAnimArc2((MenuArchive *)menudemo[2], no, 2);
                SetAnimArc2((MenuArchive *)menudemo[1], 0, 0);
            }
            jobjAnim(jobj);
            jobjAnim(((MenuArchive *)menudemo[2])->joints[no]);
        }
    }
    sMakeMatrix(root);
    jobjDisp(root);
    jobjCopyPos(root, jobj);
    sMakeMatrix(jobj);
    if (obj != 0) {
        if (no == 1) {
            HSD_JObjSetScaleX(obj, -1.0f);
            GXGetCullMode(&cull);
            GXSetCullMode(0);
        }
        jobjDispAll(obj);
        if (no == 1) {
            HSD_JObjSetScaleXP(obj, lit_7328);
            GXSetCullMode(cull);
        }
    }
#ifdef ZOIDS_PORT64
    // A finished exit pose puts the nameplate outside the original canvas.
    if (menudemocha[3 * no] == 3 && menudemocha[3 * no + 1] == 0)
        return;
#endif
    jobjDisp(GetChild(root, 0, 0, -1, -1, -1));
    pic = demoPicMan[idx];
    name = GetChild(root, 0, 0, 0, -1, -1);
    if (pic >= 0) {
        putAscJobj(name, 0, (char *)&Tea_persondat[pic]);
#ifdef ZOIDS_PORT64
        if (name) port_story_nameplate(no, (char *)&Tea_persondat[pic]);
#endif
    }
    (void)name;
    (void)name;
}
#pragma pop
}
