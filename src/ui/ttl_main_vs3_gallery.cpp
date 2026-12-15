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
#include "../../port/src/port_main_menu.h"
#include "../../port/src/port_debug.h"
#include "../zoid/zoid_vs3.h"
#endif
#include "ttl_main_internal.h"

extern s32 menuSE_FLAG_U;
extern s32 menuSE_FLAG_D;
extern void setAnimRate(HSD_JObj *joint, f32 rate);
extern void HSD_JObjReqAnimAll(HSD_JObj *joint, f32 frame);
extern s32 aNumTBL, aNumTBL2;
extern void flPictureDispParts(s32 part);
extern f32 sinf(f32 x);
extern f32 cosf(f32 x);
extern void HSD_CObjSetFov(HSD_CObj *cobj, f32 fov);
extern void angLimit(f32 *value);
extern void eyeCamSet(void);
extern void ZoidToFly(ZoidState *zoid);
extern void VISetBlack(s32 black);
void ttlMenuPurgeParts(void);
void ttlMenuPurgeBack(void);
void ttlMenuPurgeDetail(void);
void menuZoidGallery_InitData(void);
void GalleryKey(void);
void menu_sDispBattleGalleryExitAndListBt(void);
void menu_sDispBattleGalleryZoidList(void);
void menu_sDispGallery(void);
void zdSetGameZoidMount(s16 player, ZoidState *zoid);
extern void zdLoadSuperAtackWp(ZoidState *zoid);
extern void zdLoadOption(ZoidState *zoid, s32 part);
extern void *menu_bg1p;
#ifdef ZOIDS_PORT64
f32 zoid_rt_body_radius(void *zoid);
s32 *zoid_rt_current_animation(void *zoid);
#endif
#include "ttl_main_garage_models_internal.h"
#include "../../port/game/ttl_main_garage_hud_internal.h"
#include "../../port/game/ttl_main_garage_portraits_internal.h"
void stZoidA(ZoidState *zoid)
{
    // VS3: unsure: the original tests a pointer at 0x2094; this port keeps that
    // storage as four bytes, so use its first byte rather than a 32-bit ZoidState offset.
    if (!zoid || !zoid->joint || zoid->anim_data[0] == 0)
        return;
    ZoidSetAnim(zoid, 0x40);
    setAnimRate(zoid->joint, 1.0f);
    HSD_JObjReqAnimAll(zoid->joint, 0.0f);
    jobjAnim(zoid->joint);
    sMakeMatrix(zoid->joint);
    aNumTBL = 0;
    aNumTBL2 = 0;
}
#ifdef ZOIDS_PORT64
/* ---- Zoids VS III (port_game == VS3) ---- */
/* These three screens exist only in VS III (no port implementation yet). Each returns the
   state that sends ttlMain back to the title / main menu: state 8 is menufncPushStart
   (the title "press start" screen, which then shows the main menu). */
static f32 camAngY = 0.1f, camAngZ = 0.261799395f, camScoF = 45.0f, camLenX = 20.0f;
void GalleryKey(void)
{
    if (sPad1 && 0.1f < (sPad1->field_6C < 0.0f ? -sPad1->field_6C : sPad1->field_6C)) {
        camAngY += 0.1f * -sPad1->field_6C;
        angLimit(&camAngY);
    }
    if (sPad1 && 0.1f < (sPad1->field_70 < 0.0f ? -sPad1->field_70 : sPad1->field_70)) {
        camAngZ += 0.1f * -sPad1->field_70;
        angLimit(&camAngZ);
    }
    if (sPad1 && sPad1->field_40)
        camScoF += 0.3f;
    if (sPad1 && sPad1->field_41)
        camScoF -= 0.3f;
    if (Zoid[0].joint) {
        camLenX = 2.0f * zoid_rt_body_radius(&Zoid[0]);
        if (camLenX < 1.0f) camLenX = 1.0f;
    }
    eyeCamSet();
}

void eyeCamSet(void)
{
    if (camAngZ > 1.3962634f)
        camAngZ = 1.3962634f;
    if (camAngZ < -1.3962634f)
        camAngZ = -1.3962634f;
    if (camLenX < 2.0f)
        camLenX = 2.0f;
    if (camLenX > 50.0f)
        camLenX = 50.0f;
    if (camScoF < 20.0f)
        camScoF = 20.0f;
    if (camScoF > 100.0f)
        camScoF = 100.0f;
    f32 sin_z = sinf(camAngZ);
    f32 cos_z = cosf(camAngZ);
    f32 sin_y = sinf(camAngY);
    f32 cos_y = cosf(camAngY);
    eyeCam[0] = camLenX * cos_z * sin_y;
    eyeCam[1] = camLenX * sin_z + lookCamY;
    eyeCam[2] = camLenX * cos_z * cos_y;
    HSD_CObjSetFov(((MenuArchive *)menu_back1p)->cobj, camScoF);
}

void menu_sDispBattleGalleryExitAndListBt(void)
{
    HSD_JObj *first;
    HSD_JObj *second;
    if (menumode != 5 || !menu1p)
        return;
    first = GetChild(((MenuArchive *)menu1p)->joints[5], 0, menusetcl[5] == 0 ? 3 : 2, -1, -1, -1);
    second = GetChild(((MenuArchive *)menu1p)->joints[5], 0, menusetcl[5] == 0 ? 2 : 3, -1, -1, -1);
    if (menucuranm[0] == 1) {
        menucuranm[0] = 3;
        sSetAnim1(menu1p, 5, first, 2);
        jobjAnim(first);
    }
    sSetAnim1(menu1p, 5, second, 1);
    jobjAnim(second);
    if (menucuranm[0] == 2) {
        if (jobjAnim(first))
            menucuranm[0] = 3;
    } else if (menucuranm[0] == 3) {
        SetAnimArc2((MenuArchive *)menu1p, 5, 2);
        jobjAnim(first);
        menucuranm[0] = 2;
    }
    jobjDispAll(GetChild(((MenuArchive *)menu1p)->joints[5], 0, 2, -1, -1, -1));
    jobjDispAll(GetChild(((MenuArchive *)menu1p)->joints[5], 0, 3, -1, -1, -1));
}

void menu_sDispBattleGalleryZoidList(void)
{
    if (menumode != 3 || !menu1p)
        return;
    HSD_JObj *root = ((MenuArchive *)menu1p)->joints[6];
    jobjDisp(GetChild(root, 0, 2, -1, -1, -1));
    jobjDisp(GetChild(root, 0, 2, 0, -1, -1));
    jobjDisp(GetChild(root, 0, 2, 2, -1, -1));
    for (s16 i = 0; i < menusetmh[3]; ++i) {
        HSD_JObj *entry = GetChild(root, 0, 2, 4, i, -1);
        s16 zoid = IveSave[0].zoid_list[menusetst[3] + i];
        if (zoid < 0 || zoid >= 300 || !menu_zoidp[zoid] ||
            !((MenuArchive *)menu_zoidp[zoid])->joints[0]) {
            OSReport("who=err\n", menusetst[3] + i);
            continue;
        }
        HSD_JObj *model = GetChild(((MenuArchive *)menu_zoidp[zoid])->joints[0], 0, 1, -1, -1, -1);
        jobjCopyPos(entry, model);
        HSD_JObjDispAll(model, 0, 7, 0);
        char text[56];
        sprintf(text, " %.52s", Tea_zoiddat[zoid].name);
        putAscJobj(entry, 0, text);
        if (i == menusetsl[3]) {
            menuyesnoshopmsg[0x20] = 0;
            if (menucuranm[0] == 1) {
                SetAnimArc2((MenuArchive *)menu1p, 7, 0);
                menucuranm[0] = 2;
            }
            if (menucuranm[0] == 2) {
                if (jobjAnim(((MenuArchive *)menu1p)->joints[7]))
                    menucuranm[0] = 3;
            } else if (menucuranm[0] == 3) {
                SetAnimArc2((MenuArchive *)menu1p, 7, 0);
                jobjAnim(((MenuArchive *)menu1p)->joints[7]);
                menucuranm[0] = 2;
            }
            entry = GetChild(root, 0, 2, 4, i, -1);
            model = GetChild(((MenuArchive *)menu1p)->joints[7], 0, 1, -1, -1, -1);
            jobjCopyPos(entry, model);
            HSD_JObjDispAll(model, 0, 7, 0);
        }
    }
}

void menu_sDispGallery(void)
{
    static const s32 animations[6][8] = {
        {64, -1, -1, -1, -1, -1, -1, -1},
        {1, -1, -1, -1, -1, -1, -1, -1},
        {2, 1, -1, -1, -1, -1, -1, -1},
        {4, -1, -1, -1, -1, -1, -1, -1},
        {5, -1, -1, -1, -1, -1, -1, -1},
        {3, -1, -1, -1, -1, -1, -1, -1}
    };
    if (!menu_bg1p || !menu_back1p || !menu1p)
        return;
    HSD_StartRender(0);
    port_text_frame_begin();
    HSD_SetZSortMode(1, 1);
    GalleryKey();
    if (HSD_CObjSetCurrent(((MenuArchive *)menu_bg1p)->cobj)) {
        HSD_LObjSetCurrentAll(((MenuArchive *)menu_bg1p)->lobj);
        HSD_LObjSetupInit(((MenuArchive *)menu_bg1p)->cobj);
        GXSetCullMode(0);
        HSD_JObj *bg = GetChild(((MenuArchive *)menu_bg1p)->joints[0], 0, -1, -1, -1, -1);
        jobjDispAll(bg);
        jobjAnim(bg);
        HSD_CObjEndCurrent();
        GXSetCullMode(2);
    }
    if (HSD_CObjSetCurrent(((MenuArchive *)menu_back1p)->cobj)) {
        HSD_LObjSetCurrentAll(((MenuArchive *)menu_back1p)->lobj);
        HSD_LObjSetupInit(((MenuArchive *)menu_back1p)->cobj);
        GXSetCullMode(0);
        menu_sDispBattleFarmBack();
        if (sPad1 && sPad1->field_45 && sPad1->field_61) {
            aNumTBL2 = 0;
            ++aNumTBL;
        }
        if (aNumTBL > 5) aNumTBL = 0;
        if (Zoid[0].joint) {
            if (zoid_vs3(&Zoid[0])->anim_selected_1de4 == animations[aNumTBL][aNumTBL2] &&
                ++aNumTBL2 > 7)
                aNumTBL2 = 7;
            if (animations[aNumTBL][aNumTBL2] != -1)
                *zoid_rt_current_animation(&Zoid[0]) = animations[aNumTBL][aNumTBL2];
            ZoidToFly(&Zoid[0]);
        }
        menu_sDispBattleFarmZoid_vs3(false);
        menu_sDispBattleFarmWeapon_vs3();
        HSD_CObjEndCurrent();
        GXSetCullMode(2);
    }
    HSD_SetZSortMode(0, 0);
    if (HSD_CObjSetCurrent(((MenuArchive *)menu1p)->cobj)) {
        HSD_LObjSetCurrentAll(((MenuArchive *)menu1p)->lobj);
        HSD_LObjSetupInit(((MenuArchive *)menu1p)->cobj);
        GXSetCullMode(0);
        port_menu_header(PORT_TITLE_GALLERY);
        menu_sDispBattleGalleryExitAndListBt();
        menu_sDispBattleGalleryZoidList();
        flPictureDispParts(detPartsn);
        menu_sDispDetailAll();
        menu_sDispYesNoMenu();
        HSD_CObjEndCurrent();
        GXSetCullMode(2);
    }
    port_text_frame_end();
    HSD_EndRender();
    debugmenudraw();
    vsyncN++;
}

void menuZoidGallery_InitData(void)
{
    static const s16 gallery_seed[32] = {
        0, -1, -1, -1, -1, -1, -1, -1,
        -1, -1, -1, -1, -1, -1, -1, -1,
        -1, -1, -1, -1, -1, -1, -1, -1,
        -1, -1, -1, -1, -1, -1, -1, -1
    };
    // VS III DOL 0x80137ae0: gallery-excluded Zoid IDs, terminated by -1.
    static const s16 excluded[] = {
        17,25,26,38,39,41,42,46,49,51,58,62,67,69,72,76,82,85,89,93,
        96,97,105,106,107,108,111,112,115,116,117,118,119,121,122,123,
        124,127,129,131,132,133,134,135,136,137,138,139,145,146,152,153,
        154,155,156,157,158,159,161,162,163,164,165,166,167,168,169,171,
        172,173,174,176,177,178,179,181,182,183,184,185,186,187,188,189,
        191,192,193,194,195,196,211,212,213,214,215,216,217,218,219,221,
        222,223,224,225,226,227,228,229,230,231,232,233,234,235,236,237,
        238,239,241,242,243,244,251,252,253,254,261,262,263,264,265,266,
        267,268,269,270,271,272,273,274,275,276,277,278,279,-1
    };
    GameSaveRecord *r = &IveSave[0];
    char text[80];
    iveClear(0);
    r->money = 30000;
    r->has_data = 0;
    r->zoid_list_count = 0;
    r->field_1A0F = 0;
    r->zoid_list_count = 0;
    r->field_1A0F = 0;
    for (s32 i = 0; i < 300; ++i) {
        r->zoid_list[i] = -1;
        r->zoid_got[i] = 0;
    }
    for (s32 i = 0; i < 300; ++i) {
        s32 j = 0;
        while (excluded[j] != -1 && excluded[j] != i)
            ++j;
        if (excluded[j] == -1 && Tea_zoiddat[i].field_50) {
            r->zoid_list[r->zoid_list_count] = i;
            r->zoid_got[r->zoid_list_count++] = 1;
            r->field_1A0F++;
        }
    }
    if (IveSaveFlag.system_flags[1] || IveSaveFlag.system_flags[2]) {
        const s16 ids[] = {0x5d, 0xab, 0xac, 0x7f};
        for (s32 i = 0; i < 4; ++i) addZoids_vs3_mode(0, ids[i], 3);
    }
    if (IveSaveFlag.system_flags[4]) {
        addZoids_vs3_mode(0, 0xae, 3); addZoids_vs3_mode(0, 0x8b, 3);
    }
    if (IveSaveFlag.system_flags[5]) {
        const s16 ids[] = {0x9b, 0x9c, 0x9d, 0xa7, 0xb6, 0xb7};
        for (s32 i = 0; i < 6; ++i) addZoids_vs3_mode(0, ids[i], 3);
    }
    if (IveSaveFlag.system_flags[6]) {
        const s16 ids[] = {0xb8, 0xb9, 0xba, 0xbc};
        for (s32 i = 0; i < 4; ++i) addZoids_vs3_mode(0, ids[i], 3);
    }
    if (IveSaveFlag.system_flags[49]) addZoids_vs3_mode(0, 0xa9, 3);
    if (IveSaveFlag.system_flags[48] > 4) {
        addZoids_vs3_mode(0, 0x89, 3); addZoids_vs3_mode(0, 0xa6, 3);
    }
    if (IveSaveFlag.system_flags[48] > 3) {
        addZoids_vs3_mode(0, 0xb3, 3); addZoids_vs3_mode(0, 0xc2, 3);
    }
    if (IveSaveFlag.system_flags[48] > 2) {
        const s16 ids[] = {0xc1, 0xc4, 0xc0, 0xc3};
        for (s32 i = 0; i < 4; ++i) addZoids_vs3_mode(0, ids[i], 3);
    }
    clearFlagThinkG(0);
    r->owned_zoid_count = 0;
    for (s32 i = 0; i < 30; ++i) {
        r->owned_zoids[i] = gallery_seed[i];
        r->zoid_field_0AD2[i] = 0;
    }
    for (s32 i = 0; i < 120; ++i) {
        r->persons[i] = -1;
        r->person_got[i] = 0;
    }
    r->person_count = r->field_1688 = r->field_1689 = 0;
    r->field_15F4 = r->owned_zoids[0];
    r->zoid_slot = 0;
    r->field_1600 = 0;
    r->field_1602 = -1;
    for (s32 i = 0; i < 450; ++i) {
        r->owned_parts[i] = -1;
        r->shop_flag[i] = 1;
    }
    r->owned_part_count = 0;
    r->shop_count = 450;
    for (s32 i = 0; i < 30; ++i) {
        r->zoid_color[i] = 0;
        for (s32 j = 0; j < 28; ++j) {
            r->zoid_parts[i][j] = -1;
            r->part_colors[i][j] = 0;
        }
    }
    (void)text;
}

void zdSetGameZoidMount(s16 player, ZoidState *zoid)
{
    s16 type;

    if (!zoid || player < 0 || player >= 16)
        return;
    type = GameZoid[player].type;
    if (type < 0 || type >= 300)
        return;
    // VS3: unsure: the source gates mounts on active model weapon slots; the port slot
    // representation differs, so valid GameZoid mount entries are used as the gate.
    for (s32 i = 0; i < 28; ++i) {
        s16 part = GameZoid[player].mounts[i];
        s32 mount = 0;
        if (part < 0)
            continue;
        while (mount < 10 && part != Tea_zoiddat[type].default_parts[mount + 10])
            ++mount;
        if (mount == 10)
            mount = 9;
        sWeaponMount(part, zoid, i, mount);
        zdWeaponColor(zoid, i, GameZoid[player].mount_colors[i]);
    }
    zdLoadSuperAtackWp(zoid);
    zdLoadOption(zoid, GameZoid[player].field_5E);
}

s32 menufncZoidGalleryMenu_vs3(void)
{
    s32 i;
    s32 blackTm;

    GameMode.game_type = 8;
    IveSave[0].field_15F4 = 0;
    IveSave[0].field_15FA = 1;
    IveSave[0].field_1600 = 0;
    IveSave[0].field_1602 = 1;
    IveSave[0].zoid_slot = 0;
    IveSave[0].partner_slot = -1;
    ttlMenuPurgeDetail();
    ttlMenuPurgeBack();
    ttlMenuPurgeParts();
    HSD_VIWaitXFBFlush();
    HSD_VIWaitXFBFlush();
    HSD_VIWaitXFBFlush();
    dspLoadF = 1;
    TeaMenuBGM(10);
    ttlMenuLoadParts(4);
    ttlMenuLoadBack(9);
    menu_bg1p = LoadArc2("menu/battle_menu/farm/gallery_bg.dat");
    ttlMenuLoadDetail();
    ttlMenuLoadZoidBanner();
    ttlMenuLoadPersonBanner();
    ttlMenuLoadYesNo();
    menuZoidGallery_InitData();
    menumode = 3;
    dlgpersonno = 0;
    dlgzoidno = 0;
    TEA_SetTimerInit();
    ttl_SortZoidKind(0, 5);
    menudispyesnoflag = 0;
    menusetbtanm[7].old = 1;
    menusetbtanm[7].state = 0;
    menusetbtanm[8].old = 0;
    menusetbtanm[8].state = 0;
    menusetbtanm[8].cur = 0;
    for (i = 9; i < 11; ++i) {
        menusetbtanm[i].state = 0;
        menusetbtanm[i].cur = 0;
        menusetbtanm[i].old = 0;
    }
    for (i = 0; i < 20; ++i) {
        menusetcl[i] = 0;
        menusetsl[i] = 0;
        menusetst[i] = 0;
        menusetmh[i] = 0;
        menusetmn[i] = 0;
    }
    menusetcl[1] = menusetsl[1] = 0;
    menusetmh[1] = menusetmn[1] = 1;
    menusetcl[2] = menusetsl[2] = 0;
    menusetmh[2] = menusetmn[2] = 4;
    menusetcl[3] = menusetsl[3] = 0;
    menusetmh[3] = 8;
    menusetmn[3] = IveSave[0].zoid_list_count;
    if (menusetmn[3] < 4)
        menusetmh[3] = menusetmn[3];
    menusetcl[4] = menusetsl[4] = 0;
    menusetmh[4] = 8;
    menusetmn[4] = 10;
    menusetcl[5] = menusetsl[5] = 0;
    menusetmh[5] = menusetmn[5] = 2;
    menusetbtanm[7].cur = 0;
    SetAnimArc2((MenuArchive *)menu_bg1p, 0, 0);
    menucuranm[0] = 1;
    menuZoidBattleShopmenubuttonset();
    dlgzoidno = IveSave[0].zoid_list[menusetcl[3]];
    ttl_GameZoidSetZoidDefParts(0, dlgzoidno);
    if (dlgzoidno != -1)
        ZoidInit(&Zoid[0], dlgzoidno);
    if (dlgzoidno != -1 && !Zoid[0].joint)
        OSReport("VS3 gallery: Zoid %d has no model joint\n", dlgzoidno);
    if (ZoidColor(&Zoid[0], GameZoid[0].color, 0) == 0)
        ZoidColor(&Zoid[0], 0, 0);
    ttl_GameZoidSetZoidDefParts(0, dlgzoidno);
    zdSetGameZoidMount(0, &Zoid[0]);
    stZoidA(&Zoid[0]);
    detZoid(dlgzoidno);
    menudispshophavezoidlist = 0;
    menuzoidhavepartslist = 0;
    SetMenuMsgAdr(0x4F, menudispwinstr);
    menuSetTitle(7);
    menuSetTitleButton(0x67);
    menuDetailMode = 2;
    detZoid(dlgzoidno);
    flPicturePrologue();
    dspLoadF = 0;
    VISetBlack(1);
    blackTm = 0;

gallery_menu_loop:
    for (;;) {
        ++blackTm;
        if (blackTm > 5)
            VISetBlack(0);
        sPadAll();
        sPad2->field_62 = 0;
        sPad2->field_47 = 0;
        menuSE_FLAG_U = menuSE_FLAG_D = menuSE_FLAG_L = menuSE_FLAG_R = 1;
        menuSE_FLAG_ON = menumode != 0;
        if (menumode == 5)
            menusetcl[menumode] = TEA_menufnc0(&menusetsl[5], &menusetst[5],
                                                menusetmn[5], menusetmh[5], 0, 1);
        else
            menusetcl[menumode] = TEA_menufnc0(&menusetsl[menumode],
                                                &menusetst[menumode],
                                                menusetmn[menumode],
                                                menusetmh[menumode], 1, 1);
        if (menumode == 3)
            detZoid(IveSave[0].zoid_list[menusetcl[3]]);
        else
            detZoid(dlgzoidno);
        if (!sPad1->pressed_a) {
            if (sPad1->field_5E) {
                if (menumode == 0) {
                    SeCancel();
                    menumode = 3;
                    goto gallery_menu_loop;
                }
                if (menumode == 3) {
                    SeCancel();
                    menumode = 5;
                    menucuranm[0] = 1;
                    menusetcl[5] = menusetsl[5] = 1;
                    menusetst[5] = 0;
                    goto gallery_menu_loop;
                }
                if (menumode == 5 && menusetcl[5] == 0) {
                    SeCancel();
                    menucuranm[0] = 1;
                    menusetcl[menumode] = menusetsl[menumode] = 1;
                    menusetst[menumode] = 0;
                    goto gallery_menu_loop;
                }
            }
            menu_sDispGallery();
            continue;
        }
        if (menumode == 3) {
            ZoidWeaponPurge(&Zoid[0]);
            ZoidPurge(&Zoid[0]);
            dlgzoidno = IveSave[0].zoid_list[menusetcl[3]];
            ttl_GameZoidSetZoidDefParts(0, dlgzoidno);
            if (dlgzoidno != -1)
                ZoidInit(&Zoid[0], dlgzoidno);
            if (dlgzoidno != -1 && !Zoid[0].joint)
                OSReport("VS3 gallery: Zoid %d has no model joint\n", dlgzoidno);
            if (ZoidColor(&Zoid[0], GameZoid[0].color, 0) == 0)
                ZoidColor(&Zoid[0], 0, 0);
            ttl_GameZoidSetZoidDefParts(0, dlgzoidno);
            zdSetGameZoidMount(0, &Zoid[0]);
            stZoidA(&Zoid[0]);
            detZoid(dlgzoidno);
            SeRet();
            menumode = 0;
        } else if (menumode == 0) {
            SeRet();
            menumode = 3;
        } else {
            if (menumode != 5)
                break;
            SeRet();
            if (menusetcl[menumode] == 0) {
                menumode = 3;
            } else {
                menumode = 6;
                menudispyesnoflag = 1;
                menudispyesnopoint = 1;
                do {
                    sPadAll();
                    menudispyesnopoint = menuYesNo(menudispyesnopoint, "",
                                                    GetMenuMsgAdr(100));
                    menu_sDispGallery();
                } while (!sPad1->pressed_a);
                menudispyesnoflag = 0;
                SeRet();
                menumode = 5;
                if (menudispyesnopoint != 0) {
                    flPictureEpilogue();
                    VISetBlack(0);
                    menusetbtanm[4].cur = 4;
                    menusetbtanm[4].state = 1;
                    menuHiddenTitle();
                    menumode = 0;
                    menu_sDispGallery();
                    for (i = 0; i < 3; ++i) {
                        menubackcampos[i] = menubackcambak[i];
                        menubackintpos[i] = menubackintbak[i];
                    }
                    menu_sDispGallery();
                    ZoidWeaponPurge(&Zoid[0]);
                    ttl_WeaponAllUnMount(IveSave[0].zoid_slot);
                    ZoidPurge(&Zoid[0]);
                    ttlMenuPurgeDetail();
                    PurgeArc2(menu_bg1p);
                    menu_bg1p = 0;
                    ttlMenuPurgeBack();
                    ttlMenuPurgeParts();
                    ttlMenuAllPurge();
                    GameMode.vs3_field_56 = 1;
                    dspLoadF = 1;
                    return 8;
                }
            }
        }
    }
}

#endif
#pragma force_active off
}
