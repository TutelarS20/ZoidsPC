#ifdef ZOIDS_PORT64
#include "../../port/src/port_menu_scope.h"
extern "C" {
#pragma readonly_strings on
#pragma dont_inline on
#pragma bool off
#include "types.h"
#include "../game/battle_control.h"
#ifndef MODELARCHIVE_MODELS_OFS /* port64: include/port64/static_desc.h */
#define MODELARCHIVE_MODELS_OFS 0x3C
#endif

#define NULL ((void *)0)

#include "game_save.h"
#include "ttl_internal.h"
#include "../../port/src/port_vanilla_config.h"
#include "joint.h"
#include "dvd_file.h"
#define TTL_JOBJ_FLAGS(j) ((j)->flags)
#define TTL_JOBJ_ROT_Y(j) ((j)->rotation[1])
#define TTL_JOBJ_SCALE_X(j) ((j)->scale.x)
#define TTL_JOBJ_TRANS_X(j) ((j)->translation.x)
#define TTL_JOBJ_TRANS_Y(j) ((j)->translation.y)
#include "../../port/src/port_ui_game.h"
#include "../../port/src/port_game.h"
#include "../../port/src/port_main_menu.h"
#include "../../port/src/port_debug.h"
#include "../zoid/zoid_vs3.h"
#include "ttl_main_vs3_internal.h"
#include "../../include/port64/zoidstate_offsets.h"

extern void TeaBgm(s16 track);
extern ZoidState Zoid[16];
extern void PurgeArc2(void *archive);
extern GameModeState GameMode;
extern void *LoadArc2(char *path);
extern int sprintf(char *buffer, const char *format, ...);
extern HSD_JObj *GetChild(HSD_JObj *joint, s32 a, s32 b, s32 c, s32 d, s32 e);
extern s32 menudispyesnoflag;
extern s32 menudispyesnopoint;
extern u8 menuZoidBattleModeSingleTeam;
extern s32 dspLoadF;
extern void HSD_VISetBlack(s32 black);
extern void *memcpy(void *dst, const void *src, u32 size);
extern void menuSetTitle(s16 title);
extern void menuSetTitleButton(s16 button);
extern void sPadAll(void);
extern void SeRet(void);
extern s32 vsyncN;
extern void HSD_StartRender(s32 pass);
extern void HSD_EndRender(void);
extern void HSD_SetZSortMode(s32 a, s32 b);
extern s32 HSD_CObjSetCurrent(HSD_CObj *cobj);
extern void HSD_CObjEndCurrent(void);
extern void HSD_LObjSetCurrentAll(HSD_LObj *lobj);
extern void HSD_LObjSetupInit(HSD_CObj *cobj);
extern void GXSetCullMode(s32 mode);
extern void menu_sDispYesNoMenu(void);
extern s32 menuCursor;
extern s32 menuParticles;
extern s32 menuretno;
extern void SetAnimArc2(MenuArchive *archive, s32 anim, s32 loop);
extern s32 jobjAnim(HSD_JObj *joint);
extern void jobjDisp(HSD_JObj *joint);
extern void SeSelectB(void);
extern void jobjDispAll(HSD_JObj *joint);
extern void jobjCopyPos(HSD_JObj *src, HSD_JObj *dst);
extern f32 putAscJobj(HSD_JObj *joint, s32 font, char *text);
extern s32 sSetAnim1(void *archive, s32 model, HSD_JObj *joint, s32 animation);
extern s32 jobjAnim1(HSD_JObj *joint);
extern s32 menuSE_FLAG_ON;
extern s32 menuSE_FLAG_U;
extern s32 menuSE_FLAG_D;
extern s32 menuSE_FLAG_L;
extern s32 menuSE_FLAG_R;
extern f32 putAscJobjLR(HSD_JObj *joint, s32 font, char *text, s32 right_align);
extern void TEA_VoiceOn(u8 character, s32 voice);
extern MenuArchive * menuvs4;
extern MenuArchive * menuvs4a;
extern MenuArchive * menuvs4b;
extern MenuArchive * menuvs4c;
extern MenuArchive * menuvs4d;
extern MenuArchive * menuvs4e;
extern PadState sPad[4];
extern void SeCancel(void);
extern void ttl_GameZoidSetZoidDefParts(s16 player, s16 zoid);
extern void menu_sDispBattleFarmTitle(void);
extern void menu_sDispBattleFarmTitleSubButton(void);
extern void menu_sDispVsFarmEntryButton(void);
extern void menu_sDispVsFarmStageButton(void);
extern void menu_sDispVsFarmBattleButton(void);
extern void menu_sDispVsFarmMapInfo(void);
extern GameSaveRecord IveSave[9];
extern GameSaveRecord IveSaveFlag;
extern s16 flag_VsFarmEntryButton[2];
extern s16 TEA_menufnc4p(s32 pad, s16 *a, s16 *b, s16 c, s16 d, s32 e, s32 f);
extern void menu_sDispVs4pPersonPic(s32 index);
extern void menu_sDispVs4pSubMenu(s32 player);
extern void zdCalcZoid(ZoidState *zoid, s32 id, s32 flag);
extern void menu_VsFarmMapLoad(s16 map);
extern void menuseon_right(void);
extern void menuseon_left(void);
extern void menuseon_down(void);
extern void menuseon_up(void);
extern s32 menuYesNoMask(s32 point, char *msg1, char *msg2, s32 pad1, s32 pad2, s32 pad3, s32 pad4);
extern s32 nextStage(void);
extern s32 backStage(void);
extern u8 menumodeanm[20];
extern u8 menufarmanm[20];
extern u8 menufarmanmold[20];
extern s16 menufarmcl[20];
extern s16 menufarmsl[20];
extern s16 menufarmst[20];
extern s16 menufarmmh[20];
extern s16 menufarmmn[20];
extern ButtonAnim menubackanm[20];
extern s8 menufarmmode;
extern s32 flag_VsFarmEntryStageBattleExit;
extern u8 menucuranm[2];
extern s16 flag_VsFarmStageButton[2];
extern s16 flag_VsFarmBattleButton[2];
extern s16 flag_VsFarmExitButton[2];
extern s16 flag_VsFarmPlayer1Icon;
extern s16 flag_VsFarmPlayer2Icon;
extern void * menu1p_map;
extern void TEA_setvsync(void);
extern s32 HSD_Randi(s32 max);
extern void vs4_MenuTop(s32 pad);
extern void vs4_MenuHuman(s32 pad);
void TeaMenuBGM(s16 setno);
void ttlMenuAllPurge(void);
void ttlMenuLoadParts(s32 kind);
void ttlMenuLoadBack(s32 kind);
void ttlMenuLoadDetail(void);
void ttlMenuLoadPersonBanner(void);
void ttlMenuLoadZoidBanner(void);
void debugmenudraw(void);
void addZoidsCustm(s32 save, s32 zoid);
void clearFlagThink4P(s32 save);
char *GetMenuMsgAdr(s16 msg);
void menuvs4dispanm_team(s32 player);
void menuvs4setanm_team(s32 player, s32 anim, s32 start, s32 end);
void menuvs4dispanm_cpu(s32 player);
void menuvs4setanm_cpu(s32 player, s32 anim, s32 start, s32 end);
void menuvs4dispanm_SelectFrame(void);
void menuvs4setanm_SelectFrame(s32 on);
void menu_sDispVs4pFarm(void);
void menu_sDispVs4CopyVs4(s32 player);
void menu_sDispVs4pButtonTeam(s32 player);
void menu_sDispVs4pButtonCpu(s32 player);
void menu_sDispVs4StatusKind(s32 kind, s32 row, s32 value);
void vs4_MenuSub(s32 pad);
void vs4_MenuZoid(s32 pad);
void vs4_MenuComplete(s32 pad);
void vs4_MenuSubCursolSet(s32 idx);
void menu_sDispVsFarmPlayerIcon(s32 player);
void menu_sDispVs4Complete(s32 player);
void vs4PersonDispSmall(s16 person, HSD_JObj *dst);
void vs4ZoidDispSmall(s16 zoid, HSD_JObj *src);
void vs4SelectFrame(HSD_JObj *dst);
void vs4DispSmallListFrame(s32 person);
void vs4DispSmallListFrameZoid(s32 pad);
void menuZoidvs4GoPartsOptSet_GameZoid(s16 player, s16 slot, s16 zoid);
void configBak(void);
void configBakRet(void);
extern GameZoidEntry GameZoid[16];
extern void * menu_back1p;
extern void * menu_personp[120];
extern void * menu_zoidp[300];
extern void * menu1p;
extern s32 stage00;
extern PersonDataEntry Tea_persondat[121];
extern ZoidDataEntry Tea_zoiddat[300];
extern s32 vsMapMax;
extern const s32 vs3_addStgFlagZ[41][20]; /* VS III VS-mode unlock tables (port/game/vs3_vsdata.c) */
extern const s32 vs3_addStgFlagM[41][16];
#define ZF(z, T, off) (*(T *)((u8 *)(z) + (off)))

#ifdef ZOIDS_PORT64
typedef struct Vs4Anim {
    s32 state;
    s32 anim;
    s32 start;
    s32 end;
} Vs4Anim;
#endif

#ifdef ZOIDS_PORT64
static s16 initvs4pzoid[51] = {
    271, 262, 275, 274, 272, 265, 269, 261, 267, 268, 276, 264,
    279, 278, 263, 273, 270, 266, 277, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1
};
static s16 initvs4phuman[60] = {
    95, 101, 0, 1, 2, 3, 47, 17, 59, 60,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1
};
#endif

#ifdef ZOIDS_PORT64
// VS3 4P menu state
// Sizes match port-work/vs3/cfg-vs3/symbols.txt.
static Vs4Anim menuvs4anm_team[4];
static Vs4Anim menuvs4anm_cpu[4];
static s32 menuvs4mode[4];
static s32 menuvs4team[4];
static s32 menuvs4cpu[4];
static s32 menumode1keypos[4];
static s32 vs4ende_battlego;
static s32 vs4ende_ret_main;
#endif

#ifdef ZOIDS_PORT64
void menuvs4setanm_SelectFrame(s32 on)
{
    menucuranm[0] = (on == 1) ? 1 : 0;
}

void menuvs4setanm_cpu(s32 player, s32 anim, s32 start, s32 end)
{
    HSD_JObj *joint = GetChild(menuvs4->joints[0], 0, 2, -1, -1, -1);
    menuvs4anm_cpu[player].anim = anim;
    menuvs4anm_cpu[player].start = start;
    sSetAnim1(menuvs4, 0, joint, menuvs4anm_cpu[player].anim);
    menuvs4anm_cpu[player].state = 1;
    menuvs4anm_cpu[player].end = end;
}

void menuvs4setanm_team(s32 player, s32 anim, s32 start, s32 end)
{
    HSD_JObj *joint = GetChild(menuvs4->joints[0], 0, 1, -1, -1, -1);
    menuvs4anm_team[player].anim = anim;
    menuvs4anm_team[player].start = start;
    sSetAnim1(menuvs4, 0, joint, menuvs4anm_team[player].anim);
    menuvs4anm_team[player].state = 1;
    menuvs4anm_team[player].end = end;
}

void menuvs4dispanm_SelectFrame(void)
{
    HSD_JObj *joint = ((MenuArchive *)menu1p)->joints[7];
    if (menucuranm[0] == 1) {
        SetAnimArc2((MenuArchive *)menu1p, 7, 0);
        menucuranm[0] = 2;
    }
    if (menucuranm[0] == 2) {
        if (jobjAnim(joint) != 0)
            menucuranm[0] = 3;
    } else if (menucuranm[0] == 3) {
        SetAnimArc2((MenuArchive *)menu1p, 7, 0);
        jobjAnim(joint);
        menucuranm[0] = 2;
    }
}

void menuvs4dispanm_cpu(s32 player)
{
    Vs4Anim *anim = &menuvs4anm_cpu[player];
    HSD_JObj *joint = GetChild(menuvs4->joints[0], 0, 2, -1, -1, -1);
    if (anim->state == 0)
        return;
    if (anim->state == 1) {
        sSetAnim1(menuvs4, 0, joint, anim->anim);
        anim->state = 2;
    }
    if (anim->state == 2 && jobjAnim1(joint) != 0) {
        anim->state = 3;
        if (anim->start == 999) {
            anim->anim = 999;
        } else {
            if (anim->end == 1)
                sSetAnim1(menuvs4, 0, joint, anim->start);
            if (anim->anim == anim->start) {
                jobjAnim1(joint);
                anim->state = 2;
            } else {
                anim->anim = anim->start;
                if (anim->end == 1) {
                    jobjAnim1(joint);
                    anim->state = 2;
                } else {
                    anim->start = 999;
                }
            }
        }
        if (anim->anim == 999)
            anim->state = 0;
    }
}

void menuvs4dispanm_team(s32 player)
{
    Vs4Anim *anim = &menuvs4anm_team[player];
    HSD_JObj *joint = GetChild(menuvs4->joints[0], 0, 1, -1, -1, -1);
    if (anim->state == 0)
        return;
    if (anim->state == 1) {
        sSetAnim1(menuvs4, 0, joint, anim->anim);
        anim->state = 2;
    }
    if (anim->state == 2 && jobjAnim1(joint) != 0) {
        anim->state = 3;
        if (anim->start == 999) {
            anim->anim = 999;
        } else {
            if (anim->end == 1)
                sSetAnim1(menuvs4, 0, joint, anim->start);
            if (anim->anim == anim->start) {
                jobjAnim1(joint);
                anim->state = 2;
            } else {
                anim->anim = anim->start;
                if (anim->end == 1) {
                    jobjAnim1(joint);
                    anim->state = 2;
                } else {
                    anim->start = 999;
                }
            }
        }
        if (anim->anim == 999)
            anim->state = 0;
    }
}

void menu_sDispVs4CopyVs4(s32 player)
{
    if (player == 0) menuvs4 = menuvs4a;
    if (player == 1) menuvs4 = menuvs4b;
    if (player == 2) menuvs4 = menuvs4c;
    if (player == 3) menuvs4 = menuvs4d;
}

void menu_sDispVs4pButtonTeam(s32 player)
{
    HSD_JObj *root = menuvs4->joints[0];
    menuvs4dispanm_team(player);
    jobjDisp(GetChild(root, 0, 1, -1, -1, -1));
    jobjDispAll(GetChild(root, 0, 1, menuvs4team[player], -1, -1));
}

void menu_sDispVs4pButtonCpu(s32 player)
{
    HSD_JObj *root = menuvs4->joints[0];
    menuvs4dispanm_cpu(player);
    jobjDisp(GetChild(root, 0, 2, -1, -1, -1));
    jobjDispAll(GetChild(root, 0, 2, menuvs4cpu[player], -1, -1));
}

void menu_sDispVs4StatusKind(s32 kind, s32 row, s32 value)
{
    char text[8];
    HSD_JObj *root = menuvs4->joints[0];
    (void)kind;
    jobjDispAll(GetChild(root, 0, row + 5, -1, -1, -1));
    sprintf(text, "%04d", value);
    putAscJobjLR(GetChild(root, 0, row + 5, 0, -1, -1), 2, text, 0);
}

void menu_sDispVs4Complete(s32 player)
{
    if (menuvs4mode[player] == -1) {
        HSD_JObj *dst = GetChild(menuvs4->joints[0], 0, -1, -1, -1, -1);
        HSD_JObj *src = GetChild(((MenuArchive *)menu1p)->joints[5], 0, 2, -1, -1, -1);
        jobjCopyPos(dst, src);
        jobjDispAll(src);
    }
}

void menu_sDispVs4pSubMenu(s32 player)
{
    HSD_JObj *joint;
    menu_sDispVs4pButtonTeam(player);
    menu_sDispVs4pButtonCpu(player);
    joint = GetChild(menuvs4->joints[0], 0, 3, -1, -1, -1);
    vs4PersonDispSmall(IveSave[player].field_1600, joint);
    joint = GetChild(menuvs4->joints[0], 0, 4, -1, -1, -1);
    vs4ZoidDispSmall(IveSave[player].field_15F4, joint);
    if (menufarmcl[player + 4] == 2)
        vs4PersonDispSmall(IveSave[player].field_1600, GetChild(menuvs4->joints[0], 0, 3, -1, -1, -1));
    if (menufarmcl[player + 4] == 3)
        vs4ZoidDispSmall(IveSave[player].field_15F4, joint);
    s16 zoid = IveSave[player].field_15F4;
    if (zoid >= 0) {
        ZoidStateV2 *state = &((ZoidStateV2 *)Zoid)[player];
        zdCalcZoid((ZoidState *)state, zoid, -1);
        menu_sDispVs4StatusKind(0, 0, *(s16 *)((u8 *)&Tea_zoiddat[zoid] + 0x66));
        menu_sDispVs4StatusKind(0, 1, ZF(state, s32, ZS_1DE4));
        menu_sDispVs4StatusKind(0, 2, ZF(state, s32, ZS_1DE8));
    }
}

void menu_sDispVs4pPersonPic(s32 player)
{
    menu_sDispVs4CopyVs4(player);
    jobjDispAll(GetChild(menuvs4->joints[0], 0, 0, -1, -1, -1));
    if (menuvs4mode[player] == 0) {
        jobjAnim(GetChild(menuvs4e->joints[0], 0, player, -1, -1, -1));
        menu_sDispVsFarmPlayerIcon(player);
    }
    if (menuvs4mode[player] < 2) menu_sDispVs4pSubMenu(player);
    if (menuvs4mode[player] == 1 && (menufarmcl[player + 4] == 2 || menufarmcl[player + 4] == 3))
        vs4SelectFrame(GetChild(menuvs4->joints[0], 0, menufarmcl[player + 4] + 1, -1, -1, -1));
    if (menuvs4mode[player] == 2) {
        vs4DispSmallListFrame(player);
        vs4SelectFrame(GetChild(menuvs4->joints[1], 0, 1, menufarmsl[player + 8], -1, -1));
    }
    if (menuvs4mode[player] == 3) {
        vs4DispSmallListFrameZoid(player);
        vs4SelectFrame(GetChild(menuvs4->joints[1], 0, 1, menufarmsl[player + 12], -1, -1));
    }
    if (menuvs4mode[player] == -1) menu_sDispVs4Complete(player);
}

void menu_sDispVs4pFarm(void)
{
    HSD_StartRender(0);
    HSD_SetZSortMode(1, 1);
    if (menu_back1p && HSD_CObjSetCurrent(((MenuArchive *)menu_back1p)->cobj)) {
        HSD_LObjSetCurrentAll(((MenuArchive *)menu_back1p)->lobj);
        HSD_LObjSetupInit(((MenuArchive *)menu_back1p)->cobj);
        GXSetCullMode(2);
        jobjAnim(((MenuArchive *)menu_back1p)->joints[0]);
        jobjDispAll(((MenuArchive *)menu_back1p)->joints[0]);
        HSD_CObjEndCurrent();
        GXSetCullMode(2);
    }
    HSD_SetZSortMode(0, 0);
    if (menu1p && HSD_CObjSetCurrent(((MenuArchive *)menu1p)->cobj)) {
        HSD_LObjSetCurrentAll(((MenuArchive *)menu1p)->lobj);
        HSD_LObjSetupInit(((MenuArchive *)menu1p)->cobj);
        GXSetCullMode(0);
        port_menu_header(PORT_TITLE_ENTRY);
        menu_sDispVsFarmEntryButton();
        menu_sDispVsFarmStageButton();
        menu_sDispVsFarmBattleButton();
        menu_sDispVsFarmMapInfo();
        jobjAnim(((MenuArchive *)menu1p)->joints[5]);
        menuvs4dispanm_SelectFrame();
        for (s32 i = 0; i < 4; ++i) menu_sDispVs4pPersonPic(i);
        menu_sDispYesNoMenu();
        HSD_CObjEndCurrent();
        GXSetCullMode(2);
    }
    HSD_EndRender();
    debugmenudraw();
    ++vsyncN;
}

/* VS III-only 4P menu input. PadState's named fields map the original 0x88-byte pad records. */
s16 TEA_menufnc4p(s32 pad, s16 *cur, s16 *scroll, s16 count, s16 page, s32 wrap, s32 horizontal)
{
    s16 prev;
    s32 result;
    PadState *input = &sPad[pad];

    if (count == 0) {
        *scroll = 0;
        *cur = 0;
    }
    if (*scroll == -1) {
        prev = *cur;
        *scroll = *cur;
        *cur = 0;
        if (count - page < *cur + *scroll) {
            *cur = *scroll;
            *scroll = count - page;
        } else {
            *cur = prev;
            *scroll = 0;
        }
        if (page < *cur + 1) {
            if (*cur + page < count) {
                *scroll = prev;
                *cur = 0;
            } else {
                *scroll = count - page;
                *cur = prev - *scroll;
            }
        } else {
            *scroll = 0;
        }
    }
    if (*scroll < 0) *scroll = 0;
    if (*cur < 0) *cur = 0;
    if (count - page <= *scroll) *scroll = count - page;
    if (page - 1 <= *cur) *cur = page - 1;
    if (input->field_57 == 0) {
        if (input->field_58 == 0) {
            if (input->field_5A != 0) {
                if (horizontal == 0) menuseon_right();
                else if (count - page < page + *scroll) {
                    if (*scroll != count - page) { SeSelectB(); *scroll = count - page; }
                } else {
                    if (page < count) SeSelectB();
                    *scroll += page;
                }
            }
            if (input->field_59 != 0) {
                if (horizontal == 0) menuseon_left();
                else if (*scroll - page < 0) {
                    if (*scroll != 0) { SeSelectB(); *scroll = 0; }
                } else {
                    if (page < count) SeSelectB();
                    *scroll -= page;
                }
            }
            menuSE_FLAG_ON = menuSE_FLAG_U = menuSE_FLAG_D = menuSE_FLAG_L = menuSE_FLAG_R = 1;
            result = *scroll + *cur;
        } else if (*cur == 0 && page == 0) {
            result = *scroll + *cur;
        } else if (*cur == page - 1) {
            if (*cur + *scroll < count - 1) {
                menuseon_down();
                ++*scroll;
                menuSE_FLAG_ON = 1;
                result = *scroll + *cur;
            } else {
                menuSE_FLAG_ON = 1;
                menuSE_FLAG_D = 1;
                if (wrap) {
                    *scroll = *cur = 0;
                    if (count > 1) SeSelectB();
                }
                result = *scroll + *cur;
            }
        } else {
            ++*cur;
            menuseon_down();
            menuSE_FLAG_ON = 1;
            result = *scroll + *cur;
        }
    } else if (*cur == 0) {
        if (*scroll < 1) {
            menuSE_FLAG_ON = 1;
            menuSE_FLAG_U = 1;
            if (wrap) {
                *scroll = count - page;
                *cur = page - 1;
                if (count > 1) SeSelectB();
                return *scroll + *cur;
            }
        } else {
            --*scroll;
            menuseon_up();
        }
        menuSE_FLAG_ON = 1;
        result = *scroll;
    } else {
        --*cur;
        menuseon_up();
        menuSE_FLAG_ON = 1;
        result = *scroll + *cur;
    }
    return (s16)result;
}

void vs4_MenuSubCursolSet(s32 player)
{
    s16 cursor;
    menu_sDispVs4CopyVs4(player);
    if (menuvs4mode[player] == 1) {
        if (menufarmcl[player + 4] != menumode1keypos[player]) {
            cursor = menufarmcl[player + 4];
            if (cursor == 0) {
                menuvs4setanm_team(player, 1, 2, 1);
                menuvs4setanm_cpu(player, 1, 1, 0);
            } else if (cursor == 1) {
                menuvs4setanm_team(player, 1, 1, 0);
                menuvs4setanm_cpu(player, 1, 2, 1);
            } else {
                menuvs4setanm_team(player, 1, 1, 0);
                menuvs4setanm_cpu(player, 1, 1, 0);
            }
            menumode1keypos[player] = cursor;
        }
    } else {
        menuvs4setanm_team(player, 1, 1, 0);
        menuvs4setanm_cpu(player, 1, 1, 0);
    }
}

void vs4_MenuTop(s32 player)
{
    menuSE_FLAG_R = menuSE_FLAG_L = (menufarmcl[player] == 1);
    menufarmcl[player] = TEA_menufnc4p(player, &menufarmsl[player], &menufarmst[player],
                                       menufarmmn[player], menufarmmh[player], 0, 0);
    if (sPad[player].pressed_a) {
        if (menufarmcl[player] == 0) {
            SeRet(); menuvs4mode[player] = 1; menumode1keypos[player] = -1;
        } else if (menufarmcl[player] == 2) {
            SeRet(); menuvs4mode[player] = -1;
            s32 same = 0, ready = 0;
            for (s32 i = 0; i < 4; ++i) {
                if (menuvs4team[0] == menuvs4team[i]) ++same;
                if (menuvs4mode[i] == -1) ++ready;
            }
            if (same == 4 && ready == 4) {
                menuvs4mode[player] = 0;
                menudispyesnoflag = menudispyesnopoint = 1;
                do {
                    sPadAll();
                    menudispyesnopoint = menuYesNoMask(menudispyesnopoint, GetMenuMsgAdr(0x14), "A", 0, 0, 0, 0);
                    menu_sDispVs4pFarm();
                } while (!sPad[player].pressed_a);
                menudispyesnoflag = 0; SeRet();
            }
        }
    } else if (sPad[player].field_5E) {
        menudispyesnoflag = menudispyesnopoint = 1;
        do {
            sPadAll();
            for (s32 i = 0; i < 4; ++i) if (i != player) sPad[i].pressed_a = 0;
            menudispyesnopoint = menuYesNoMask(menudispyesnopoint, "", GetMenuMsgAdr(100),
                                               player == 0, player == 1, player == 2, player == 3);
            menu_sDispVs4pFarm();
        } while (!sPad[player].pressed_a);
        menudispyesnoflag = 0; SeRet();
        if (menudispyesnopoint) vs4ende_ret_main = 1;
    } else if (sPad[player].field_57 || sPad[player].field_58) {
        menumode1keypos[player] = -1;
    } else if (sPad[player].field_5A && menufarmcl[player] == 1) {
        nextStage(); GameMode.field_28 = stage00; menu_VsFarmMapLoad((s16)stage00);
    } else if (sPad[player].field_59 && menufarmcl[player] == 1) {
        backStage(); GameMode.field_28 = stage00; menu_VsFarmMapLoad((s16)stage00);
    }
}

void vs4_MenuSub(s32 player)
{
    s32 index = player + 4;
    menuSE_FLAG_R = menuSE_FLAG_L = menufarmcl[index] == 0 || menufarmcl[index] == 1;
    menufarmcl[index] = TEA_menufnc4p(player, &menufarmsl[index], &menufarmst[index],
                                       menufarmmn[index], menufarmmh[index], 0, 0);
    if (sPad[player].pressed_a) {
        if (menufarmcl[index] == 2 || menufarmcl[index] == 3) {
            SeRet(); menuvs4mode[player] = menufarmcl[index];
        } else if (menufarmcl[index] == 0 || menufarmcl[index] == 1) {
            SeRet(); menumode1keypos[player] = -1; menuvs4mode[player] = 0;
        }
    } else if (sPad[player].field_5E) {
        SeCancel(); menumode1keypos[player] = -1; menuvs4mode[player] = 0;
    } else if (sPad[player].field_59) {
        if (menufarmcl[index] == 0) menuvs4team[player] = menuvs4team[player] == 0 ? 3 : menuvs4team[player] - 1;
        if (menufarmcl[index] == 1) menuvs4cpu[player] = menuvs4cpu[player] == 0 ? 1 : menuvs4cpu[player] - 1;
    } else if (sPad[player].field_5A) {
        if (menufarmcl[index] == 0) menuvs4team[player] = menuvs4team[player] < 3 ? menuvs4team[player] + 1 : 0;
        if (menufarmcl[index] == 1) menuvs4cpu[player] = menuvs4cpu[player] < 1 ? menuvs4cpu[player] + 1 : 0;
    }
}

void vs4_MenuHuman(s32 player)
{
    s32 index = player + 8;
    menufarmcl[index] = TEA_menufnc4p(player, &menufarmsl[index], &menufarmst[index],
                                       menufarmmn[index], menufarmmh[index], 1, 1);
    if (sPad[player].pressed_a) {
        SeRet();
        menuvs4mode[player] = 1;
        IveSave[player].field_1600 = IveSave[player].persons[menufarmcl[index]];
        TEA_VoiceOn(IveSave[player].field_1600 & 0xff, 1);
    }
    if (sPad[player].field_5E) { SeCancel(); menuvs4mode[player] = 1; }
}

void vs4_MenuZoid(s32 player)
{
    s32 index = player + 12;
    menufarmcl[index] = TEA_menufnc4p(player, &menufarmsl[index], &menufarmst[index],
                                       menufarmmn[index], menufarmmh[index], 1, 1);
    if (sPad[player].pressed_a) {
        SeRet();
        menuvs4mode[player] = 1;
        IveSave[player].zoid_slot = menufarmcl[index];
        IveSave[player].field_15F4 = IveSave[player].zoid_list[IveSave[player].zoid_slot];
    }
    if (sPad[player].field_5E) { SeCancel(); menuvs4mode[player] = 1; }
}

void vs4_MenuComplete(s32 player)
{
    if (sPad[player].field_5E) { SeCancel(); menuvs4mode[player] = 0; }
    if (menuvs4mode[0] == -1 && menuvs4mode[1] == -1 &&
        menuvs4mode[2] == -1 && menuvs4mode[3] == -1)
        vs4ende_battlego = 1;
}

void clearFlagThink4P(s32 save)
{
    // Four-player selection reads zoid_list, not the 30 owned garage slots.
    auto &r = IveSave[save];
    r.zoid_list_count = 0;
    r.field_1A0F = 0;
    for (int id : initvs4pzoid) if (id >= 0) addZoids_vs3_mode(save, id, 3);
    if (IveSaveFlag.system_flags[6]) {
        addZoids_vs3_mode(save, 184, 3);
        addZoids_vs3_mode(save, 185, 3);
        addZoids_vs3_mode(save, 186, 3);
    }
    if (port_cheat_all() || IveSaveFlag.system_flags[48] > 4) addZoids_vs3_mode(save, 137, 3);
    if (port_cheat_all() || IveSaveFlag.system_flags[48] > 3) addZoids_vs3_mode(save, 194, 3);
    if (port_cheat_all() || IveSaveFlag.system_flags[48] > 2) addZoids_vs3_mode(save, 196, 3);
    clearFlagThinkVS0(save, vs3_addStgFlagZ, vs3_addStgFlagM, true);
}

void menuZoidvs4GoPartsOptSet_GameZoid(s16 player, s16 slot, s16 zoid)
{
    GameZoid[player].type = zoid;
    GameZoid[player].field_58 = IveSave[slot].field_1600;
    for (s16 i = 0; i < 0x1c; ++i) GameZoid[player].mounts[i] = -1;
    ttl_GameZoidSetZoidDefParts(player, zoid);
}

void vs4SelectFrame(HSD_JObj *dst)
{
    HSD_JObj *src = GetChild(((MenuArchive *)menu1p)->joints[7], 0, 1, -1, -1, -1);
    jobjCopyPos(dst, src);
    jobjDispAll(src);
}

void vs4DispSmallListFrame(s32 player)
{
    s16 row;
    HSD_JObj *root = menuvs4->joints[1];
    jobjDisp(GetChild(root, 0, -1, -1, -1, -1));
    jobjDisp(GetChild(root, 0, 0, -1, -1, -1));
    jobjDisp(GetChild(root, 0, 2, -1, -1, -1));
    for (row = 0; row < 4; ++row) {
        HSD_JObj *dst = GetChild(root, 0, 1, row, -1, -1);
        s16 person = IveSave[player].persons[row + menufarmst[player + 8]];
        vs4PersonDispSmall(person, dst);
    }
}

void vs4DispSmallListFrameZoid(s32 player)
{
    s16 row;
    HSD_JObj *root = menuvs4->joints[1];
    jobjDisp(GetChild(root, 0, -1, -1, -1, -1));
    jobjDisp(GetChild(root, 0, 0, -1, -1, -1));
    jobjDisp(GetChild(root, 0, 2, -1, -1, -1));
    for (row = 0; row < 4; ++row) {
        s16 slot = (s16)(row + menufarmst[player + 12]);
        if (slot != -1) {
            HSD_JObj *dst = GetChild(root, 0, 1, row, -1, -1);
            vs4ZoidDispSmall(IveSave[player].zoid_list[slot], dst);
        }
    }
}

void vs4PersonDispSmall(s16 person, HSD_JObj *dst)
{
    HSD_JObj *src = 0;
    char text[80];
    if (person == -1)
        return;
    if (menu_personp[person] != 0)
        src = GetChild(((MenuArchive *)menu_personp[person])->joints[0], 0, 1, -1, -1, -1);
    jobjCopyPos(dst, src);
    jobjDispAll(src);
    sprintf(text, " %s", Tea_persondat[person].name);
    putAscJobj(dst, 0, text);
}

void vs4ZoidDispSmall(s16 zoid, HSD_JObj *dst)
{
    HSD_JObj *src = 0;
    char text[80];
    if (zoid == -1)
        return;
    if (menu_zoidp[zoid] != 0)
        src = GetChild(((MenuArchive *)menu_zoidp[zoid])->joints[0], 0, 1, -1, -1, -1);
    jobjCopyPos(dst, src);
    jobjDispAll(src);
    sprintf(text, " %s", Tea_zoiddat[zoid].name);
    putAscJobj(dst, 0, text);
}

void menu_sDispVsFarmPlayerIcon(s32 player)
{
    if (menufarmcl[player] != -1) {
        HSD_JObj *dst = GetChild(((MenuArchive *)menu1p)->joints[3], 0, menufarmcl[player], player + 1, -1, -1);
        HSD_JObj *src = GetChild(menuvs4e->joints[0], 0, player, -1, -1, -1);
        jobjCopyPos(dst, src);
        jobjDispAll(src);
    }
}
s32 menufncZoidVs4pLoadFile_vs3(void)
{
    ttlMenuLoadPersonBanner();
    ttlMenuLoadZoidBanner();
    ttlMenuLoadBack(3);
    ttlMenuLoadParts(7);
    ttlMenuLoadDetail();
    menuvs4a = (MenuArchive *)LoadArc2("menu/vs_menu/vs_set01p.dat");
    menuvs4b = (MenuArchive *)LoadArc2("menu/vs_menu/vs_set02p.dat");
    menuvs4c = (MenuArchive *)LoadArc2("menu/vs_menu/vs_set03p.dat");
    menuvs4d = (MenuArchive *)LoadArc2("menu/vs_menu/vs_set04p.dat");
    menuvs4e = (MenuArchive *)LoadArc2("menu/vs_menu/vs_set4.dat");
    return 0x2c0;
}

s32 menufncZoidVs4pMenu_vs3(void)
{
    s32 i, pad, joined;
    configBak();
    menuCursor = 0;
    menuParticles = 0;
    vsMapMax = 99;
    for (i = 0; i < 20; ++i) {
        menumodeanm[i] = 0;
        menufarmanm[i] = 2;
        menufarmanmold[i] = 2;
    }
    vsyncN = 0;
    flag_VsFarmPlayer1Icon = 0;
    flag_VsFarmPlayer2Icon = 2;
    TeaMenuBGM(4);
    menuSetTitle(1);
    menuSetTitleButton(11);
    TEA_setvsync();
    menufarmmode = 0;
    for (i = 0; i < 16; ++i) {
        menufarmcl[i] = menufarmsl[i] = menufarmst[i] = 0;
        menufarmmh[i] = menufarmmn[i] = (i < 4) ? 3 : 4;
    }
    for (i = 0; i < 4; ++i) {
        menuvs4mode[i] = 1;
        menumode1keypos[i] = -1;
        menuvs4team[i] = i;
        menuvs4cpu[i] = 0;
        menufarmmn[i + 8] = 0;
    }
    for (i = 0; i < 4; ++i) {
        ++IveSave[i].field_1688;
        ++IveSave[i].field_1689;
        for (s32 j = 0; j < 120; ++j) IveSave[i].person_got[j] = 0;
        IveSave[i].person_count = 0;
    }
    for (i = 0; i < 60; ++i)
        if (initvs4phuman[i] != -1) ttl_HaveAddHuman_vs3(0, initvs4phuman[i], 3);
    if (port_cheat_all() || IveSaveFlag.system_flags[1] || IveSaveFlag.system_flags[2]) {
        const s16 extra[] = {72, 74, 76, 77, 96, 97, 98, 99, 100};
        for (i = 0; i < 9; ++i) ttl_HaveAddHuman_vs3(0, extra[i], 3);
    }
    if (IveSaveFlag.system_flags[4]) {
        ttl_HaveAddHuman_vs3(0, 111, 3); ttl_HaveAddHuman_vs3(0, 112, 3); ttl_HaveAddHuman_vs3(0, 116, 3);
    }
    if (IveSaveFlag.system_flags[5]) {
        ttl_HaveAddHuman_vs3(0, 113, 3); ttl_HaveAddHuman_vs3(0, 114, 3); ttl_HaveAddHuman_vs3(0, 115, 3);
    }
    if (IveSaveFlag.system_flags[6]) ttl_HaveAddHuman_vs3(0, 118, 3);
    clearFlagThink4P(0);
    ttl_HaveSortHuman_vs3(0);
    for (i = 0; i < 4; ++i) {
        if (i != 0) {
            IveSave[i].person_count = IveSave[0].person_count;
            for (s32 j = 0; j < IveSave[0].person_count; ++j) IveSave[i].persons[j] = IveSave[0].persons[j];
            IveSave[i].zoid_list_count = IveSave[0].zoid_list_count;
            for (s32 j = 0; j < (u8)IveSave[0].zoid_list_count; ++j)
                IveSave[i].zoid_list[j] = IveSave[0].zoid_list[j];
        }
        menufarmmn[i + 8] = IveSave[i].person_count;
        menufarmmn[i + 12] = (u8)IveSave[i].zoid_list_count;
    }
    joined = 0;
    for (pad = 0; pad < 4; ++pad) {
        if (sPad[pad].field_00[0] == 1) {
            ++joined;
            if (GameMode.win != 0) {
                for (i = 0; i < (u8)IveSave[pad].zoid_list_count; ++i)
                    if (IveSave[pad + 4].field_15F4 == IveSave[pad].zoid_list[i]) {
                        menufarmcl[pad + 12] = menufarmsl[pad + 12] = i; menufarmst[pad + 12] = -1;
                    }
                for (i = 0; i < IveSave[pad].person_count; ++i)
                    if (IveSave[pad + 4].field_1600 == IveSave[pad].persons[i]) {
                        menufarmcl[pad + 8] = menufarmsl[pad + 8] = i; menufarmst[pad + 8] = -1;
                    }
            }
        } else {
            menuvs4mode[pad] = -1; menuvs4cpu[pad] = 1;
            s32 choice = HSD_Randi((u8)IveSave[pad].zoid_list_count);
            for (i = 0; i < pad; ++i) {
                for (s32 j = 0; j < (u8)IveSave[pad].zoid_list_count; ++j) {
                    choice = HSD_Randi((u8)IveSave[pad].zoid_list_count);
                    if (IveSave[pad].zoid_list[choice] != IveSave[i].zoid_list[menufarmcl[i + 12]]) break;
                }
            }
            menufarmcl[pad + 12] = menufarmsl[pad + 12] = choice; menufarmst[pad + 12] = -1;
            HSD_Randi(100); choice = HSD_Randi(IveSave[pad].person_count);
            for (i = 0; i < pad; ++i) {
                for (s32 j = 0; j < IveSave[pad].person_count; ++j) {
                    HSD_Randi(100); choice = HSD_Randi(IveSave[pad].person_count);
                    if (IveSave[pad].persons[choice] != IveSave[i].persons[menufarmcl[i + 8]]) break;
                }
            }
            menufarmcl[pad + 8] = menufarmsl[pad + 8] = choice; menufarmst[pad + 8] = -1;
        }
    }
    if (!joined) menuvs4mode[0] = 0;
    for (i = 0; i < 4; ++i) {
        IveSave[i].field_15F4 = IveSave[i].zoid_list[menufarmcl[i + 12]];
        IveSave[i].field_1600 = IveSave[i].persons[menufarmcl[i + 8]];
    }
    menubackanm[0].state = menubackanm[1].state = 1;
    menubackanm[2].state = 0;
    stage00 = -1;
    nextStage();
    menu_VsFarmMapLoad(stage00);
    flag_VsFarmEntryButton[1] = flag_VsFarmStageButton[1] = 0;
    flag_VsFarmBattleButton[1] = flag_VsFarmExitButton[1] = 0;
    flag_VsFarmEntryButton[0] = flag_VsFarmStageButton[0] = 1;
    flag_VsFarmBattleButton[0] = flag_VsFarmExitButton[0] = 1;
    flag_VsFarmEntryStageBattleExit = 1;
    for (i = 1; i < 10; ++i) menufarmanm[i] = 0;
    for (i = 0; i < 8; ++i) menumodeanm[i] = 1;
    menucuranm[0] = 1;
    for (i = 0; i < 4; ++i) {
        menu_sDispVs4CopyVs4(i);
        menuvs4setanm_team(i, 0, 1, 0);
        menuvs4setanm_cpu(i, 0, 1, 0);
    }
    menuvs4setanm_SelectFrame(1);
    sSetAnim1(menuvs4e, 0, GetChild(menuvs4e->joints[0], 0, -1, -1, -1, -1), 1);
    for (i = 0; i < 4; ++i)
        sSetAnim1(menuvs4e, 0, GetChild(menuvs4e->joints[0], 0, i, -1, -1, -1), 1);
    dspLoadF = 0;
    vs4ende_battlego = vs4ende_ret_main = 0;
    do {
        sPadAll();
        for (pad = 0; pad < 4; ++pad) {
                if (menuvs4mode[pad] == 0) vs4_MenuTop(pad);
                else if (menuvs4mode[pad] == 1) vs4_MenuSub(pad);
                else if (menuvs4mode[pad] == 2) vs4_MenuHuman(pad);
                else if (menuvs4mode[pad] == 3) vs4_MenuZoid(pad);
                else if (menuvs4mode[pad] == -1) vs4_MenuComplete(pad);
                vs4_MenuSubCursolSet(pad);
        }
        menu_sDispVs4pFarm();
    } while (vs4ende_battlego != 1 && vs4ende_ret_main != 1);
    SeRet();
    IveSave[0].single_team = menuZoidBattleModeSingleTeam;
    for (i = 0; i < 4; ++i) {
        GameZoid[i].field_5A = (s16)menuvs4team[i];
        battle_set_cpu_seat(i, menuvs4cpu[i]);
        menuZoidvs4GoPartsOptSet_GameZoid(i, i, IveSave[i].field_15F4);
    }
    HSD_VISetBlack(1);
    menu_sDispVs4pFarm();
    if (menu1p_map) { PurgeArc2(menu1p_map); menu1p_map = 0; }
    PurgeArc2(menuvs4a); PurgeArc2(menuvs4b); PurgeArc2(menuvs4c);
    PurgeArc2(menuvs4d); PurgeArc2(menuvs4e);
    GameMode.field_28 = stage00;
    GameMode.map = stage00;
    for (i = 0; i < 4; ++i) memcpy(&IveSave[i + 4], &IveSave[i], sizeof(GameSaveRecord));
    GameMode.win = 1;
    TeaBgm(-1);
    ttlMenuAllPurge();
    configBakRet();
    menuretno = 9999;
    if (vs4ende_ret_main) {
        GameMode.field_38 = 1;
        dspLoadF = 1;
        return 8;
    }
    return 0xd2;
}
#endif
}
#endif
