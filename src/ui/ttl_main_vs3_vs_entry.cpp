#ifdef ZOIDS_PORT64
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

#include "game_save.h"
#include "vs3_pilot_roster.h"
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

extern int printf(const char *format, ...);
extern void OSReport(const char *format, ...);
extern GameModeState GameMode;
extern HSD_JObj *GetChild(HSD_JObj *joint, s32 a, s32 b, s32 c, s32 d, s32 e);
extern void HSD_JObjDisp(HSD_JObj *joint, void *mtx, u32 flags, u32 rendermode);
extern s16 menusaveloadslot;
extern u8 menuZoidBattleModeSingleTeam;
extern PadState * sPad1;
extern s32 sCamNN;
extern s32 sCamNN2;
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
extern PadState * sPad3;
extern s32 menuCursor;
extern s32 menuParticles;
extern void SetAnimArc2(MenuArchive *archive, s32 anim, s32 loop);
extern s32 jobjAnim(HSD_JObj *joint);
extern s32 bitTBL[];
extern char *strcpy(char *dst, const char *src);
extern PadState * sPad2;
extern PadState * sPad4;
extern void SeSelectB(void);
extern char menudispyesnostr1[180];
extern char menudispyesnostr2[180];
extern void jobjDispAll(HSD_JObj *joint);
extern void jobjCopyPos(HSD_JObj *src, HSD_JObj *dst);
extern s32 ttlMenuBatSaveLoad1P2P(s32 mode, s32 a, s32 b);
extern void TEA_mcMsg(s32 slot, s32 msg);
extern s32 MemCardStatus[2];
extern s32 menuSE_FLAG_ON;
extern s32 menuSE_FLAG_U;
extern s32 menuSE_FLAG_D;
extern s32 menuSE_FLAG_L;
extern s32 menuSE_FLAG_R;
extern s16 TEA_menufnc2p0(sptr a, sptr b, s16 c, s16 d, s32 e, s32 f);
extern s16 menuDetailMode;
extern void TEA_VoiceOn(u8 character, s32 voice);
extern void HiddenParts(HSD_JObj *joint, s32 hidden);
extern void menu_sDispVsEntry(void);
extern void SeCancel(void);
extern void detPerson(s32 no);
extern void menu_sDispBattleFarmTitle(void);
extern void menu_sDispBattleFarmTitleSubButton(void);
extern void menu_sDispDetailAll(void);
extern void menu_sDispVsEntryPersonPartnerZoidPic(void);
extern void menu_sDispVsEntryPersonZoidStatus(void);
extern GameSaveRecord IveSave[9];
extern GameSaveRecord IveSaveFlag;
extern void menu_sDispVsEntryLoadButton(void);
extern void menu_sDispVsFarmPlayer1IconEnt(void);
extern void menu_sDispVsEntryPilotZoidList(void);
extern void menu_sDispVsEntryPersonPartnerZoidSelectFrame(void);
extern void menuseon_right(void);
extern void menuseon_left(void);
extern void menuseon_down(void);
extern void menuseon_up(void);
extern void selectcursolanm(s16 model);
extern u8 menumodeanm[20];
extern u8 menufarmanm[20];
extern s16 menufarmcl[20];
extern s16 menufarmsl[20];
extern s16 menufarmst[20];
extern s16 menufarmmh[20];
extern s16 menufarmmn[20];
extern s8 menufarmmode;
extern u8 menucuranm[2];
extern s32 flag_menuvsentzoid[2];
extern s32 flag_menuvsenthuman[2];
extern s8 menuvsmode[2];
extern VsEntryLoadFlag flag_VsEntryLoadButton[2];
extern s16 ttl_vs_modeLR;
extern s16 flag_VsFarmPlayer1Icon;
extern s16 flag_VsFarmPlayer2Icon;
extern void TEA_setvsync(void);
extern s32 TEA_mcChkSlotZoid(s32 slot);
extern s32 chkCstmBP(s32 player, s32 slot);
void debugmenudraw(void);
void addZoidsCustm(s32 save, s32 zoid);
s32 Tea_compare(char *a, char *b, s32 length);
s16 TEA_menufnc0(s16 *a, s16 *b, s16 n, s16 m, s32 f1, s32 f2);
void menu_sDispVsFarmPlayer2IconEnt(void);
void bpError(s32 pad);
void menu_TITLE_dispVsEntry(s32 mode);
void ttl_vsent_detailsetparam(s16 side);
void ttl_vsent_setparamdispobjct(void);
void menu_sDispVsFarmExitButton(void);
s32 GetVsBpLimitTBL(void);
void detSaveNoSet(s16 no);
void detCustm(s32 no);
extern void * menu_back1p;
extern void * menu1p;
extern ZoidDataEntry Tea_zoiddat[300];
extern s8 vsman;
extern const s32 vs3_addStgFlagZ[41][20]; /* VS III VS-mode unlock tables (port/game/vs3_vsdata.c) */
extern const s32 vs3_addStgFlagM[41][16];

#ifdef ZOIDS_PORT64
void clearFlagThinkVS0(s32 save, const s32 (*zoid_tbl)[20], const s32 (*man_tbl)[16], bool four_player)
{
    s32 bit_idx;
    s32 byte_idx;
    s32 i;
    s32 entry;
    s32 idx;

    for (idx = 0; idx < 40; idx++) {
        byte_idx = idx / 8;
        bit_idx = idx % 8;
        if (port_cheat_all() || (IveSaveFlag.system_flags[0x1C58 - 0x1C4E + byte_idx] & bitTBL[bit_idx]) != 0) {
            OSReport("add flag c%d battle-%d \n", bit_idx, byte_idx + 10);
            for (i = 0; i < 20; i++) {
                entry = zoid_tbl[idx][i];
                if (entry != -1) {
                    if (four_player) addZoids_vs3_mode(save, entry, 3);
                    else addZoidsCustm(save, entry);
                }
            }
            for (i = 0; i < 16; i++) {
                entry = man_tbl[idx][i];
                if (entry != -1) {
                    ttl_HaveAddHuman_vs3((s16)save, (s16)entry, 3);
                }
            }
        }
    }
}

void clearFlagThinkVS(s32 save)
{
    clearFlagThinkVS0(save, vs3_addStgFlagZ, vs3_addStgFlagM, false);
}

void ttl_SortZoidKind(s16 save, s16 kind)
{
    s16 z0;
    s16 z1;
    s16 tmp;
    s32 swap;
    s32 cmp;
    s16 i;
    s16 j;
    u8 count;

    count = (u8)IveSave[save].zoid_list_count;
    if (count > 3) {
        printf("ZOID SORT  MAX=%d HAVE=%d \n", 300, (u32)count);
        for (i = 0; i < (s16)count; i++) {
            for (j = 0; j < (s16)count - 1; j++) {
                if (IveSave[save].zoid_got[j] != 0 && IveSave[save].zoid_got[j + 1] != 0) {
                    z0 = IveSave[save].zoid_list[j];
                    z1 = IveSave[save].zoid_list[j + 1];
                    swap = 0;
                    switch (kind) {
                    case 0:
                        if (z1 < z0) {
                            swap = 1;
                        }
                        break;
                    case 1:
                        if (Tea_zoiddat[z1].field_50 < Tea_zoiddat[z0].field_50) {
                            swap = 1;
                        }
                        break;
                    case 2:
                        if (Tea_zoiddat[z1].field_66 < Tea_zoiddat[z0].field_66) {
                            swap = 1;
                        }
                        break;
                    case 3:
                        if (Tea_zoiddat[z1].sort_key < Tea_zoiddat[z0].sort_key) {
                            swap = 1;
                        }
                        break;
                    case 4:
                        if (Tea_zoiddat[z1].field_58 < Tea_zoiddat[z0].field_58) {
                            swap = 1;
                        }
                        break;
                    case 5:
                        if (Tea_zoiddat[z1].field_5C < Tea_zoiddat[z0].field_5C) {
                            swap = 1;
                        }
                        break;
                    case 6:
                        cmp = Tea_compare(Tea_zoiddat[z0].name, Tea_zoiddat[z1].name, 0x1F);
                        if (cmp > 0) {
                            swap = 1;
                        }
                        break;
                    }
                    if (swap) {
                        tmp = IveSave[save].zoid_list[j];
                        IveSave[save].zoid_list[j] = IveSave[save].zoid_list[j + 1];
                        IveSave[save].zoid_list[j + 1] = tmp;
                    }
                }
            }
        }
        printf("ZOID SORT  MAX=%d HAVE=%d \n", 300, (u32)count);
    }
}

s32 menuYesNoMask(s32 point, char *msg1, char *msg2, s32 pad1, s32 pad2, s32 pad3, s32 pad4)
{
    strcpy(menudispyesnostr1, msg1);
    strcpy(menudispyesnostr2, msg2);
    if (pad1 == 0) {
        sPad1->field_5A = 0;
        sPad1->field_59 = 0;
    }
    if (pad2 == 0) {
        sPad2->field_5A = 0;
        sPad2->field_59 = 0;
    }
    if (pad3 == 0) {
        sPad3->field_5A = 0;
        sPad3->field_59 = 0;
    }
    if (pad4 == 0) {
        sPad4->field_5A = 0;
        sPad4->field_59 = 0;
    }
    if (sPad1->field_59 != 0 || sPad2->field_59 != 0 || sPad3->field_59 != 0 || sPad4->field_59 != 0) {
        if (point == 0) {
            SeSelectB();
        }
        return 1;
    }
    if (sPad1->field_5A == 0 && sPad2->field_5A == 0 && sPad3->field_5A == 0 && sPad4->field_5A == 0) {
        return point;
    }
    if (point == 1) {
        SeSelectB();
    }
    return 0;
}

s16 TEA_menufnc0(s16 *a, s16 *b, s16 n, s16 m, s32 f1, s32 f2)
{
    s16 prev_b;
    s32 result;

    if (n == 0) {
        *b = 0;
        *a = 0;
    }
    if (*b == -1) {
        prev_b = *a;
        *b = *a;
        *a = 0;
        if (n - m < *a + *b) {
            *a = *b;
            *b = n - m;
        } else {
            *a = prev_b;
            *b = 0;
        }
        if (m < *a + 1) {
            if (*a + m < n) {
                *b = prev_b;
                *a = 0;
            } else {
                *b = n - m;
                *a = prev_b - *b;
            }
        } else {
            *b = 0;
        }
    }
    if (sPad1->field_57 == 0) {
        if (sPad1->field_58 == 0) {
            if (sPad1->field_5A != 0) {
                if (f2 == 0) {
                    menuseon_right();
                } else if (n - m < m + *b) {
                    if (*b != n - m) {
                        SeSelectB();
                        *b = n - m;
                    }
                } else {
                    if (m < n) {
                        SeSelectB();
                    }
                    *b = *b + m;
                }
            }
            if (sPad1->field_59 != 0) {
                if (f2 == 0) {
                    menuseon_left();
                } else if (*b - m < 0) {
                    if (*b != 0) {
                        SeSelectB();
                        *b = 0;
                    }
                } else {
                    if (m < n) {
                        SeSelectB();
                    }
                    *b = *b - m;
                }
            }
            menuSE_FLAG_ON = 1;
            menuSE_FLAG_U = 1;
            menuSE_FLAG_D = 1;
            menuSE_FLAG_L = 1;
            menuSE_FLAG_R = 1;
            result = *b + *a;
        } else if (*a == 0 && m == 0) {
            result = *b + *a;
        } else if (*a == m - 1) {
            if (*a + *b < n - 1) {
                menuseon_down();
                *b = *b + 1;
                menuSE_FLAG_ON = 1;
                result = *b + *a;
            } else {
                menuSE_FLAG_ON = 1;
                menuSE_FLAG_D = 1;
                if (f1 != 0) {
                    *b = 0;
                    *a = 0;
                    if (1 < n) {
                        SeSelectB();
                    }
                }
                result = *b + *a;
            }
        } else {
            *a = *a + 1;
            menuseon_down();
            menuSE_FLAG_ON = 1;
            result = *b + *a;
        }
    } else if (*a == 0) {
        if (*b < 1) {
            menuSE_FLAG_ON = 1;
            menuSE_FLAG_U = 1;
            if (f1 != 0) {
                *b = n - m;
                *a = m - 1;
                if (1 < n) {
                    SeSelectB();
                }
                return (s16)(*b + *a);
            }
        } else {
            *b = *b - 1;
            menuseon_up();
        }
        menuSE_FLAG_ON = 1;
        result = *b;
    } else {
        *a = *a - 1;
        menuseon_up();
        menuSE_FLAG_ON = 1;
        result = *b + *a;
    }
    return (s16)result;
}

s16 TEA_menufnc2p0(sptr a, sptr b, s16 c, s16 d, s32 e, s32 f)
{
    s16 *cur = (s16 *)(sptr)a;
    s16 *scroll = (s16 *)(sptr)b;
    s16 prev_scroll;
    s32 result;

    if (c == 0) {
        *scroll = 0;
        *cur = 0;
    }
    if (*scroll == -1) {
        prev_scroll = *cur;
        *scroll = *cur;
        *cur = 0;
        if (c - d < *cur + *scroll) {
            *cur = *scroll;
            *scroll = c - d;
        } else {
            *cur = prev_scroll;
            *scroll = 0;
        }
        if (d < *cur + 1) {
            if (*cur + d < c) {
                *scroll = prev_scroll;
                *cur = 0;
            } else {
                *scroll = c - d;
                *cur = prev_scroll - *scroll;
            }
        } else {
            *scroll = 0;
        }
    }
    if (sPad2->field_57 == 0) {
        if (sPad2->field_58 == 0) {
            if (sPad2->field_5A != 0) {
                if (f == 0) {
                    menuseon_right();
                } else if (c - d < d + *scroll) {
                    if (*scroll != c - d) {
                        SeSelectB();
                        *scroll = c - d;
                    }
                } else {
                    if (d < c) {
                        SeSelectB();
                    }
                    *scroll = *scroll + d;
                }
            }
            if (sPad2->field_59 != 0) {
                if (f == 0) {
                    menuseon_left();
                } else if (*scroll - d < 0) {
                    if (*scroll != 0) {
                        SeSelectB();
                        *scroll = 0;
                    }
                } else {
                    if (d < c) {
                        SeSelectB();
                    }
                    *scroll = *scroll - d;
                }
            }
            menuSE_FLAG_ON = 1;
            menuSE_FLAG_U = 1;
            menuSE_FLAG_D = 1;
            menuSE_FLAG_L = 1;
            menuSE_FLAG_R = 1;
            result = *scroll + *cur;
        } else if (*cur == 0 && d == 0) {
            result = *scroll + *cur;
        } else if (*cur == d - 1) {
            if (*cur + *scroll < c - 1) {
                menuseon_down();
                *scroll = *scroll + 1;
                menuSE_FLAG_ON = 1;
                result = *scroll + *cur;
            } else {
                menuSE_FLAG_ON = 1;
                menuSE_FLAG_D = 1;
                if (e != 0) {
                    *scroll = 0;
                    *cur = 0;
                    if (1 < c) {
                        SeSelectB();
                    }
                }
                result = *scroll + *cur;
            }
        } else {
            *cur = *cur + 1;
            menuseon_down();
            menuSE_FLAG_ON = 1;
            result = *scroll + *cur;
        }
    } else if (*cur == 0) {
        if (*scroll < 1) {
            menuSE_FLAG_ON = 1;
            menuSE_FLAG_U = 1;
            if (e != 0) {
                *scroll = c - d;
                *cur = d - 1;
                if (1 < c) {
                    SeSelectB();
                }
                return (s16)(*scroll + *cur);
            }
        } else {
            *scroll = *scroll - 1;
            menuseon_up();
        }
        menuSE_FLAG_ON = 1;
        result = *scroll;
    } else {
        *cur = *cur - 1;
        menuseon_up();
        menuSE_FLAG_ON = 1;
        result = *scroll + *cur;
    }
    return (s16)result;
}

// VS III's non-wrapping one-player menu uses the same cursor arithmetic as
// the BL helper, but gates directional sounds through the menu sound flags.
static s16 TEA_menufnc_vs3(s16 *a, s16 *b, s16 n, s16 m)
{
    if (*b == -1) {
        s16 initial = *a;
        *b = *a;
        *a = 0;
        if (n - m < *a + *b) {
            *a = *b;
            *b = n - m;
        } else {
            *a = initial;
            *b = 0;
        }
        if (m < *a + 1) {
            if (*a + m < n) {
                *b = initial;
                *a = 0;
            } else {
                *b = n - m;
                *a = initial - *b;
            }
        } else {
            *b = 0;
        }
    }
    if (sPad1->field_57) {
        if (*a == 0) {
            if (*b > 0) {
                --*b;
                menuseon_up();
            }
        } else {
            --*a;
            menuseon_up();
        }
    } else if (sPad1->field_58) {
        if (*a == m - 1) {
            if (*a + *b < n - 1) {
                menuseon_down();
                ++*b;
            }
        } else {
            ++*a;
            menuseon_down();
        }
    } else {
        if (sPad1->field_5A)
            menuseon_right();
        if (sPad1->field_59)
            menuseon_left();
    }
    menuSE_FLAG_ON = 1;
    return *b + *a;
}

s32 menufncZoidVsMenuEntry_vs3(void)
{
    s32 u0 = 0;
    s32 u1 = 0;
    s32 u2 = -240;
    s32 u3 = 0;
    s32 u4 = 0;
    u8 u5 = 0;
    s32 i = 0;
    s32 j = 0;
    s32 a = 1;
    s32 b = 1;
    u8 map = 0;
    u8 f28 = 0;
    s16 d0 = 0;
    s32 d1 = 0;
    s16 gt = 0;
    s32 d2 = 0;
    s32 d3 = 0;
    s16 pl = 0;
    s16 side = 0;
    s16 single = 0;

    menuCursor = 0;
    menuParticles = 0;
    menuvsmode[0] = 0;
    menuvsmode[1] = 1;
    ttl_vs_modeLR = 0;
    ttl_HaveSortHuman_vs3(0);
    ttl_HaveSortHuman_vs3(1);
    if (!IveSave[0].person_count || !IveSave[1].person_count) return 8;
    for (i = 0; i < 20; i++) {
        menumodeanm[i] = 0;
    }
    for (i = 0; i < 20; i++) {
        j = vsman;
        menufarmanm[i] = 0;
    }
    OSReport("VS ENTRY\n");
    vsyncN = 0;
    menuSetTitle(1);
    menuSetTitleButton(0x65);
    TEA_setvsync();
    menufarmmode = 1;
    menufarmcl[0] = 0;
    menufarmsl[0] = 0;
    menufarmst[0] = 0;
    menufarmmh[0] = 3;
    menufarmmn[0] = 3;
    menufarmcl[1] = 0;
    menufarmsl[1] = 0;
    menufarmst[1] = 0;
    menufarmmh[1] = 3;
    menufarmmn[1] = 3;
    menufarmcl[2] = 0;
    menufarmsl[2] = 0;
    menufarmst[2] = 0;
    menufarmmh[2] = 4;
    menufarmmn[2] = 4;
    menufarmcl[3] = 0;
    menufarmsl[3] = 0;
    menufarmst[3] = 0;
    menufarmmh[3] = 4;
    menufarmmn[3] = 4;
    menufarmsl[4] = 0;
    menufarmst[4] = -1;
    menufarmsl[5] = 0;
    menufarmst[5] = -1;
    menufarmsl[6] = IveSave[0].zoid_slot;
    menufarmst[6] = -1;
    menufarmmh[6] = 4;
    menufarmsl[7] = IveSave[1].zoid_slot;
    menufarmmn[7] = IveSave[1].owned_zoid_count;
    menufarmst[7] = -1;
    menufarmmh[7] = 4;
    menufarmsl[8] = 0;
    menufarmmn[8] = 1;
    menufarmst[8] = 0;
    menufarmmh[8] = 1;
    menufarmsl[9] = 0;
    menufarmmn[9] = 1;
    menufarmst[9] = 0;
    menufarmmh[9] = 1;
    menufarmmh[4] = IveSave[0].person_count;
    if (menufarmmh[4] >= 4)
        menufarmmh[4] = 4;
    menufarmmn[4] = IveSave[0].person_count;
    menufarmmh[5] = IveSave[1].person_count;
    if (menufarmmh[5] >= 4)
        menufarmmh[5] = 4;
    menufarmmn[5] = IveSave[1].person_count;
    menufarmmn[6] = IveSave[0].owned_zoid_count;
    if (menufarmmn[6] < 4)
        menufarmmh[6] = menufarmmn[6];
    if (IveSave[1].owned_zoid_count < 4)
        menufarmmh[7] = IveSave[1].owned_zoid_count;
    if (menufarmmn[7] < menufarmmh[7])
        menufarmmh[7] = menufarmmn[7];
    flag_menuvsenthuman[0] = 0;
    flag_menuvsenthuman[1] = 0;
    flag_menuvsentzoid[0] = 0;
    flag_menuvsentzoid[1] = 0;
    vsman = 0;
    flag_VsEntryLoadButton[vsman].b = 2;
    flag_VsEntryLoadButton[vsman].a = 1;
    vsman = 1;
    flag_VsEntryLoadButton[vsman].b = 2;
    flag_VsEntryLoadButton[vsman].a = 1;
    menucuranm[0] = 1;
    menuSetTitle(1);
    menuSetTitleButton(0x65);
    OSReport("VS ENTRY ST\n");
    for (;;) {
        sPadAll();
        menuSE_FLAG_L = 0;
        menuSE_FLAG_R = 0;
        if ((u8)menuZoidBattleModeSingleTeam == 0)
            sPad2->field_47 = 0;
        for (vsman = 0; vsman < 2; vsman++) {
            menuSE_FLAG_L = 0;
            menuSE_FLAG_R = 0;
            if ((u8)menuZoidBattleModeSingleTeam == 0) {
                if (vsman >= 1)
                    continue;
                if (menuvsmode[ttl_vs_modeLR] < 2 && menufarmcl[menuvsmode[ttl_vs_modeLR]] == 2) {
                    sPad1->field_47 = 0;
                    sPad1->field_62 = 0;
                    sPad2->field_47 = 0;
                    sPad2->field_62 = 0;
                }
                if (sPad1->field_5A && ttl_vs_modeLR == 0) {
                    if (menuvsmode[0] == 0) {
                        if (menufarmcl[0] < 2) {
                            SeSelectB();
                            menuvsmode[1] = 1;
                            ttl_vs_modeLR = 1;
                            menufarmcl[1] = menufarmcl[0];
                            menufarmsl[1] = menufarmsl[0];
                            menufarmst[1] = menufarmst[0];
                        } else if (menufarmcl[0] == 2) {
                            SeSelectB();
                            menuvsmode[0] = 8;
                            ttl_vs_modeLR = 0;
                        }
                    } else if (menuvsmode[0] == 8) {
                        SeSelectB();
                        menuvsmode[1] = 1;
                        ttl_vs_modeLR = 1;
                        menufarmcl[0] = 2;
                        menufarmcl[1] = 2;
                        menufarmsl[0] = 2;
                        menufarmsl[1] = 2;
                        menufarmst[0] = 0;
                        menufarmst[1] = 0;
                    }
                }
                if (sPad1->field_59) {
                    if (ttl_vs_modeLR == 1) {
                        if (menuvsmode[1] == 1) {
                            if (menufarmcl[1] == 2) {
                                menuvsmode[1] = 9;
                                ttl_vsent_setparamdispobjct();
                                menuvsmode[0] = 8;
                                ttl_vs_modeLR = 0;
                                ttl_vsent_setparamdispobjct();
                            } else {
                                SeSelectB();
                                ttl_vs_modeLR = 0;
                                menuvsmode[0] = 0;
                                menufarmcl[0] = menufarmcl[1];
                                menufarmsl[0] = menufarmsl[1];
                                menufarmst[0] = menufarmst[1];
                            }
                        }
                        if (menuvsmode[1] == 9) {
                            SeSelectB();
                            menuvsmode[0] = 8;
                            ttl_vs_modeLR = 0;
                        }
                    } else if (menuvsmode[0] == 8) {
                        SeSelectB();
                        menuvsmode[0] = 0;
                        ttl_vs_modeLR = 0;
                        menufarmcl[0] = 2;
                        menufarmcl[1] = 2;
                        menufarmsl[0] = 2;
                        menufarmsl[1] = 2;
                        menufarmst[0] = 0;
                        menufarmst[1] = 0;
                    }
                }
            } else {
                ttl_vs_modeLR = vsman;
                if (ttl_vs_modeLR == 0) {
                    if (menuvsmode[0] < 2 && menufarmcl[menuvsmode[0]] == 2) {
                        sPad1->field_47 = 0;
                        sPad1->field_62 = 0;
                    }
                } else if (menuvsmode[ttl_vs_modeLR] < 2 && menufarmcl[menuvsmode[ttl_vs_modeLR]] == 2) {
                    sPad2->field_47 = 0;
                    sPad2->field_62 = 0;
                }
                if (sPad1->field_5A && vsman == 0 && menuvsmode[0] == 0 && menufarmcl[0] == 2) {
                    SeSelectB();
                    menuvsmode[0] = 8;
                    ttl_vsent_setparamdispobjct();
                }
                if (sPad1->field_59 && vsman == 0 && menuvsmode[0] == 8) {
                    SeSelectB();
                    menuvsmode[0] = 0;
                    menufarmcl[0] = 2;
                    menufarmsl[0] = 2;
                    menufarmst[0] = 0;
                    ttl_vsent_setparamdispobjct();
                }
                if (sPad2->field_5A && vsman == 1 && menuvsmode[1] == 9) {
                    SeSelectB();
                    menuvsmode[1] = 1;
                    menufarmcl[1] = 2;
                    menufarmsl[1] = 2;
                    menufarmst[1] = 0;
                    ttl_vsent_setparamdispobjct();
                }
                if (sPad2->field_59 && vsman == 1 && menuvsmode[1] == 1 && menufarmcl[1] == 2) {
                    SeSelectB();
                    menuvsmode[1] = 9;
                    ttl_vsent_setparamdispobjct();
                }
            }
            if (vsman == 0) {
                if (menuvsmode[ttl_vs_modeLR] < 4) {
                    menufarmcl[menuvsmode[ttl_vs_modeLR]] = TEA_menufnc_vs3(&menufarmsl[menuvsmode[ttl_vs_modeLR]], &menufarmst[menuvsmode[ttl_vs_modeLR]], menufarmmn[menuvsmode[ttl_vs_modeLR]], menufarmmh[menuvsmode[ttl_vs_modeLR]]);
                } else {
                    menufarmcl[menuvsmode[ttl_vs_modeLR]] = TEA_menufnc0(&menufarmsl[menuvsmode[ttl_vs_modeLR]], &menufarmst[menuvsmode[ttl_vs_modeLR]], menufarmmn[menuvsmode[ttl_vs_modeLR]], menufarmmh[menuvsmode[ttl_vs_modeLR]], 1, 1);
                }
                if (menuvsmode[ttl_vs_modeLR] == ttl_vs_modeLR) {
                    if (ttl_vs_modeLR == 0) {
                        if (menufarmcl[menuvsmode[ttl_vs_modeLR]] == 1)
                            flag_VsFarmPlayer1Icon = 5;
                        else if (menufarmcl[menuvsmode[ttl_vs_modeLR]] == 3)
                            flag_VsFarmPlayer1Icon = 4;
                        else
                            flag_VsFarmPlayer1Icon = -1;
                    } else {
                        if (menufarmcl[menuvsmode[ttl_vs_modeLR]] == 1)
                            flag_VsFarmPlayer2Icon = 5;
                        else if (menufarmcl[menuvsmode[ttl_vs_modeLR]] == 3)
                            flag_VsFarmPlayer2Icon = 4;
                        else
                            flag_VsFarmPlayer2Icon = -1;
                    }
                } else if (menuvsmode[ttl_vs_modeLR] < 8) {
                    if (ttl_vs_modeLR == 0)
                        flag_VsFarmPlayer1Icon = -1;
                    else
                        flag_VsFarmPlayer2Icon = -1;
                } else {
                    if (menuvsmode[ttl_vs_modeLR] == 8)
                        flag_VsFarmPlayer1Icon = 4;
                    if (menuvsmode[ttl_vs_modeLR] == 9)
                        flag_VsFarmPlayer2Icon = 4;
                }
                if (sPad1->field_47) {
                    if ((u8)menuZoidBattleModeSingleTeam == 0) {
                        detSaveNoSet(ttl_vs_modeLR);
                        ttl_vsent_detailsetparam(ttl_vs_modeLR);
                    } else if (ttl_vs_modeLR == 0) {
                        detSaveNoSet(0);
                        ttl_vsent_detailsetparam(0);
                    }
                }
            }
            if (vsman == 1) {
                if ((u8)menuZoidBattleModeSingleTeam == 0) {
                    if (menuvsmode[ttl_vs_modeLR] < 4) {
                        menufarmcl[menuvsmode[vsman]] = TEA_menufnc_vs3(&menufarmsl[menuvsmode[1]], &menufarmst[menuvsmode[1]], menufarmmn[menuvsmode[1]], menufarmmh[menuvsmode[1]]);
                    } else {
                        menufarmcl[menuvsmode[vsman]] = TEA_menufnc0(&menufarmsl[menuvsmode[1]], &menufarmst[menuvsmode[1]], menufarmmn[menuvsmode[1]], menufarmmh[menuvsmode[1]], 1, 1);
                    }
                }
                if ((u8)menuZoidBattleModeSingleTeam == 1) {
                    if (menuvsmode[ttl_vs_modeLR] < 4) {
                        menufarmcl[menuvsmode[vsman]] = TEA_menufnc2p0((sptr)&menufarmsl[menuvsmode[vsman]], (sptr)&menufarmst[menuvsmode[vsman]], menufarmmn[menuvsmode[vsman]], menufarmmh[menuvsmode[vsman]], 0, 0);
                    } else {
                        menufarmcl[menuvsmode[vsman]] = TEA_menufnc2p0((sptr)&menufarmsl[menuvsmode[vsman]], (sptr)&menufarmst[menuvsmode[vsman]], menufarmmn[menuvsmode[vsman]], menufarmmh[menuvsmode[vsman]], 1, 1);
                    }
                }
                if (menuvsmode[vsman] == 1) {
                    if (menufarmcl[menuvsmode[vsman]] == 2)
                        flag_VsFarmPlayer2Icon = 5;
                    else if (menufarmcl[menuvsmode[vsman]] == 3)
                        flag_VsFarmPlayer2Icon = 4;
                    else
                        flag_VsFarmPlayer2Icon = -1;
                } else {
                    flag_VsFarmPlayer2Icon = -1;
                }
                if (sPad2->field_47) {
                    if ((u8)menuZoidBattleModeSingleTeam == 0) {
                        sPad2->field_47 = 0;
                    } else {
                        detSaveNoSet(1);
                        ttl_vsent_detailsetparam(1);
                    }
                }
            }
            if ((sPad1->field_57 && vsman == 0) || (sPad1->field_58 && vsman == 0))
                ttl_vsent_setparamdispobjct();
            if ((sPad2->field_57 && vsman == 1) || (sPad2->field_58 && vsman == 1))
                ttl_vsent_setparamdispobjct();
            if (sPad1->field_5A && (u8)menuZoidBattleModeSingleTeam == 0)
                ttl_vsent_setparamdispobjct();
            if (sPad1->field_59 && (u8)menuZoidBattleModeSingleTeam == 0)
                ttl_vsent_setparamdispobjct();
            if ((sPad1->field_5E && vsman == 0) || (sPad2->field_5E && vsman == 1)) {
                side = vsman;
                if ((u8)menuZoidBattleModeSingleTeam == 0)
                    side = ttl_vs_modeLR;
                if (menuvsmode[side] == side + 4) {
                    SeCancel();
                    menuvsmode[side] = (s32)side;
                    flag_menuvsenthuman[side] = 0;
                } else if (menuvsmode[side] == side + 6) {
                    SeCancel();
                    menuvsmode[side] = (s32)side;
                    flag_menuvsentzoid[side] = 0;
                } else if (menuvsmode[side] == (s32)side) {
                    SeCancel();
                    if ((u8)menuZoidBattleModeSingleTeam == 0) {
                        menuvsmode[0] = 8;
                        menuvsmode[1] = 9;
                        ttl_vsent_setparamdispobjct();
                        ttl_vs_modeLR = 0;
                    } else {
                        menuvsmode[ttl_vs_modeLR] = ttl_vs_modeLR + 8;
                    }
                    ttl_vsent_setparamdispobjct();
                }
            } else if ((sPad1->pressed_a && vsman == 0) || (sPad2->pressed_a && vsman == 1)) {
                switch (menuvsmode[ttl_vs_modeLR]) {
                case 0:
                case 1:
                    SeRet();
                    pl = ttl_vs_modeLR;
                    if (menufarmcl[menuvsmode[ttl_vs_modeLR]] == 0) {
                        if ((u8)menuZoidBattleModeSingleTeam == 0) {
                            menuvsmode[menuvsmode[ttl_vs_modeLR]] = ttl_vs_modeLR + 4;
                            flag_menuvsenthuman[ttl_vs_modeLR] = 1;
                        } else {
                            menuvsmode[menuvsmode[ttl_vs_modeLR]] = ttl_vs_modeLR + 4;
                            flag_menuvsenthuman[ttl_vs_modeLR] = 1;
                        }
                    } else if (menufarmcl[ttl_vs_modeLR] == 1) {
                        menuvsmode[ttl_vs_modeLR] = ttl_vs_modeLR + 6;
                        flag_menuvsentzoid[ttl_vs_modeLR] = 1;
                    } else if (menufarmcl[ttl_vs_modeLR] == 2) {
                        flag_menuvsentzoid[ttl_vs_modeLR] = 0;
                        flag_menuvsenthuman[ttl_vs_modeLR] = 0;
                        menu_sDispVsEntry();
                        GameMode.field_2C = 0;
                        gt = GameMode.game_type = 2;
                        GameMode.game_type = 1;
                        map = GameMode.map;
                        f28 = GameMode.field_28;
                        if ((u8)menuZoidBattleModeSingleTeam == 0) {
                            a = 1;
                            b = 0;
                        } else if (ttl_vs_modeLR == 0) {
                            a = 1;
                            b = 0;
                        } else {
                            a = 0;
                            b = 1;
                        }
                        if (a)
                            menusaveloadslot = 0;
                        else
                            menusaveloadslot = 1;
                        if (!TEA_mcChkSlotZoid(menusaveloadslot)) {
                            OSReport("SaveLoad none\n");
                            flag_menuvsentzoid[ttl_vs_modeLR] = 0;
                            flag_menuvsenthuman[ttl_vs_modeLR] = 0;
                            vsman = 2;
                            GameMode.game_type = 2;
                            ttl_vsent_setparamdispobjct();
                            break;
                        }
                        if (MemCardStatus[menusaveloadslot] != 0) {
                            OSReport("SaveLoad none2\n");
                            TEA_mcMsg(menusaveloadslot, menusaveloadslot + 0x47c);
                            flag_menuvsentzoid[ttl_vs_modeLR] = 0;
                            flag_menuvsenthuman[ttl_vs_modeLR] = 0;
                            vsman = 2;
                            GameMode.game_type = 2;
                            ttl_vsent_setparamdispobjct();
                            break;
                        }
                        menu_TITLE_dispVsEntry(0);
                        single = (u8)menuZoidBattleModeSingleTeam;
                        const bool loaded = ttlMenuBatSaveLoad1P2P(0, a, b) != 0;
                        if (loaded) vs3_compact_pilots(&IveSave[2]);
                        if (loaded && IveSave[2].person_count > 0) {
                            GameMode.game_type = 2;
                            OSReport("SaveLoadEnd\n");
                            IveSave[pl].owned_zoid_count = IveSave[2].owned_zoid_count;
                            for (j = 0; j < 30; j++) {
                                IveSave[pl].owned_zoids[j] = IveSave[2].owned_zoids[j];
                            }
                            for (i = 0; i < 30; i++) {
                                for (j = 0; j < 28; j++) {
                                    IveSave[pl].zoid_parts[i][j] = IveSave[2].zoid_parts[i][j];
                                    IveSave[pl].part_colors[i][j] = IveSave[2].part_colors[i][j];
                                }
                                for (j = 0; j < 3; j++) {
                                    IveSave[pl].zoid_field_11DA[i][j] = IveSave[2].zoid_field_11DA[i][j];
                                }
                                IveSave[pl].zoid_field_119E[i] = IveSave[2].zoid_field_119E[i];
                                IveSave[pl].zoid_color[i] = IveSave[2].zoid_color[i];
                            }
                            IveSave[pl].field_15F4 = IveSave[2].field_15F4;
                            IveSave[pl].zoid_slot = IveSave[2].zoid_slot;
                            IveSave[pl].field_15F8 = IveSave[2].field_15F8;
                            IveSave[pl].field_15FA = IveSave[2].field_15FA;
                            IveSave[pl].partner_slot = IveSave[2].partner_slot;
                            IveSave[pl].field_15FE = IveSave[2].field_15FE;
                            IveSave[pl].zoid_list_count = IveSave[2].zoid_list_count;
                            IveSave[pl].zoid_list_count = IveSave[2].zoid_list_count;
                            IveSave[pl].zoid_list_count = IveSave[2].zoid_list_count;
                            for (i = 0; i < 300; i++) {
                                IveSave[pl].zoid_list[i] = IveSave[2].zoid_list[i];
                            }
                            for (i = 0; i < 300; i++) {
                                IveSave[pl].zoid_got[i] = IveSave[2].zoid_got[i];
                            }
                            menufarmmh[pl + 6] = 4;
                            menufarmmn[pl + 6] = IveSave[pl].owned_zoid_count;
                            if (IveSave[pl].owned_zoid_count > menufarmmn[pl + 6])
                                menufarmmn[pl + 6] = IveSave[pl].owned_zoid_count;
                            if (IveSave[pl].owned_zoid_count < menufarmmh[pl + 6])
                                menufarmmh[pl + 6] = IveSave[pl].owned_zoid_count;
                            for (j = 0; j < IveSave[2].person_count; j++) {
                                IveSave[pl].persons[j] = IveSave[2].persons[j];
                            }
                            IveSave[pl].person_count = IveSave[2].person_count;
                            menufarmmh[pl + 4] = IveSave[2].person_count;
                            if (menufarmmh[pl + 4] >= 4)
                                menufarmmh[pl + 4] = 4;
                            menufarmmn[pl + 4] = IveSave[2].person_count;
                            menufarmsl[4] = 0;
                            menufarmcl[4] = 0;
                            menufarmst[4] = 0;
                            IveSave[pl].field_1600 = IveSave[pl].persons[0];
                            menufarmsl[5] = 0;
                            menufarmcl[5] = 0;
                            menufarmst[5] = 0;
                            IveSave[pl].field_1600 = IveSave[pl].persons[0];
                            GameMode.map = (u8)map;
                            GameMode.field_28 = (u8)f28;
                            GameMode.game_type = gt;
                            GameMode.win = 0;
                            sCamNN2 = 2;
                            sCamNN = 2;
                            menuSetTitle(1);
                            menuSetTitleButton(0x65);
                            menufarmcl[pl + 6] = 0;
                            menufarmst[pl + 6] = 0;
                            menufarmsl[pl + 6] = 0;
                            IveSave[pl].zoid_slot = menufarmcl[pl + 6];
                            IveSave[pl].field_15F4 = IveSave[pl].owned_zoids[IveSave[pl].zoid_slot];
                            flag_menuvsentzoid[ttl_vs_modeLR] = 0;
                            *(u8 *)&menuZoidBattleModeSingleTeam = single;
                            IveSave[pl].single_team = (u8)single;
                            GameMode.game_type = 2;
                            if (single == 0)
                                GameMode.game_type = 3;
                            if (single == 1)
                                GameMode.game_type = 2;
                            menuSetTitle(1);
                            menuSetTitleButton(0x65);
                        } else {
                            GameMode.game_type = 2;
                            menuSetTitle(1);
                            menuSetTitleButton(0x65);
                            sPad1->pressed_a = 0;
                            sPad2->pressed_a = 0;
                            GameMode.game_type = 2;
                            GameMode.map = (u8)map;
                            GameMode.field_28 = (u8)f28;
                            *(u8 *)&menuZoidBattleModeSingleTeam = single;
                            IveSave[pl].single_team = (u8)single;
                            if (single == 0)
                                GameMode.game_type = 3;
                            if (single == 1)
                                GameMode.game_type = 2;
                            ttl_vsent_setparamdispobjct();
                            break;
                        }
                    } else if (menufarmcl[ttl_vs_modeLR] == 3) {
                        menu_TITLE_dispVsEntry(0);
                        detSaveNoSet(0);
                        return 8;
                    }
                    break;
                case 2:
                    SeRet();
                    break;
                case 4:
                    SeRet();
                    IveSave[ttl_vs_modeLR].field_1600 = IveSave[ttl_vs_modeLR].persons[menufarmcl[4]];
                    flag_menuvsenthuman[ttl_vs_modeLR] = 0;
                    menuvsmode[ttl_vs_modeLR] = 0;
                    TEA_VoiceOn((u8)IveSave[ttl_vs_modeLR].field_1600, 1);
                    break;
                case 5:
                    SeRet();
                    IveSave[ttl_vs_modeLR].field_1600 = IveSave[ttl_vs_modeLR].persons[menufarmcl[5]];
                    flag_menuvsenthuman[ttl_vs_modeLR] = 0;
                    menuvsmode[ttl_vs_modeLR] = 1;
                    TEA_VoiceOn((u8)IveSave[ttl_vs_modeLR].field_1600, 1);
                    break;
                case 6:
                    SeRet();
                    if (chkCstmBP(ttl_vs_modeLR, menufarmcl[6]) == 0) {
                        IveSave[ttl_vs_modeLR].zoid_slot = menufarmcl[6];
                        IveSave[ttl_vs_modeLR].field_15F4 = IveSave[ttl_vs_modeLR].owned_zoids[IveSave[ttl_vs_modeLR].zoid_slot];
                        flag_menuvsentzoid[ttl_vs_modeLR] = 0;
                        menuvsmode[ttl_vs_modeLR] = 0;
                    } else {
                        bpError(ttl_vs_modeLR);
                    }
                    break;
                case 7:
                    SeRet();
                    if (chkCstmBP(ttl_vs_modeLR, menufarmcl[7]) == 0) {
                        IveSave[ttl_vs_modeLR].zoid_slot = menufarmcl[7];
                        IveSave[ttl_vs_modeLR].field_15F4 = IveSave[ttl_vs_modeLR].owned_zoids[IveSave[ttl_vs_modeLR].zoid_slot];
                        flag_menuvsentzoid[ttl_vs_modeLR] = 0;
                        menuvsmode[ttl_vs_modeLR] = 1;
                    } else {
                        if ((u8)menuZoidBattleModeSingleTeam == 0)
                            bpError(0);
                        else
                            bpError(ttl_vs_modeLR);
                    }
                    break;
                case 8:
                case 9:
                    SeRet();
                    menu_TITLE_dispVsEntry(0);
                    detSaveNoSet(0);
                    menuvsmode[1] = 0;
                    menuvsmode[0] = 0;
                    menufarmcl[1] = 0;
                    menufarmcl[0] = 0;
                    menufarmsl[1] = 0;
                    menufarmsl[0] = 0;
                    return 8;
                }
            }
        }
        menu_sDispVsEntry();
        d0 = 0;
        d1 = 0;
        d2 = 0;
        d3 = 0;
    }
}

static void menuDispLimitBP_vs3(void)
{
    s32 selection = GetVsBpLimitTBL();
    if (menu1p != NULL && ((MenuArchive *)menu1p)->joints[12] != NULL) {
        HSD_JObj *joint = ((MenuArchive *)menu1p)->joints[12];
        for (s32 i = 0; i < 3; i++)
            HiddenParts(GetChild(joint, 0, 0, i, -1, -1), selection != i);
        jobjDispAll(joint);
    }
}

void menu_sDispVsEntry_vs3(void)
{
    HSD_StartRender(0);
    HSD_SetZSortMode(1, 1);
    if (menu_back1p != 0 && HSD_CObjSetCurrent(((MenuArchive *)menu_back1p)->cobj) != 0) {
        HSD_LObjSetCurrentAll(((MenuArchive *)menu_back1p)->lobj);
        HSD_LObjSetupInit(((MenuArchive *)menu_back1p)->cobj);
        GXSetCullMode(2);
        jobjAnim(((MenuArchive *)menu_back1p)->joints[0]);
        jobjDispAll(((MenuArchive *)menu_back1p)->joints[0]);
        HSD_CObjEndCurrent();
        GXSetCullMode(2);
    }
    HSD_SetZSortMode(0, 0);
    if (menu1p != 0 && HSD_CObjSetCurrent(((MenuArchive *)menu1p)->cobj) != 0) {
        HSD_LObjSetCurrentAll(((MenuArchive *)menu1p)->lobj);
        HSD_LObjSetupInit(((MenuArchive *)menu1p)->cobj);
        GXSetCullMode(0);
        selectcursolanm(7);
        port_menu_header(PORT_TITLE_ENTRY);
        menu_sDispVsEntryPersonPartnerZoidPic();
        menu_sDispVsEntryPersonZoidStatus();
        menu_sDispVsFarmExitButton();
        vsman = 0;
        menu_sDispVsEntryLoadButton();
        vsman = 1;
        menu_sDispVsEntryLoadButton();
        jobjAnim(((MenuArchive *)menu1p)->joints[5]);
        menu_sDispVsFarmPlayer1IconEnt();
        menu_sDispVsFarmPlayer2IconEnt();
        SetAnimArc2((MenuArchive *)menu1p, 9, 1);
        jobjAnim(((MenuArchive *)menu1p)->joints[9]);
        vsman = 0;
        menu_sDispVsEntryPilotZoidList();
        vsman = 1;
        menu_sDispVsEntryPilotZoidList();
        vsman = 0;
        menu_sDispVsEntryPersonPartnerZoidSelectFrame();
        vsman = 1;
        menu_sDispVsEntryPersonPartnerZoidSelectFrame();
        vsman = 0;
        menuDispLimitBP_vs3();
        menu_sDispDetailAll();
        menu_sDispYesNoMenu();
        HSD_CObjEndCurrent();
        GXSetCullMode(2);
    }
    HSD_EndRender();
    debugmenudraw();
    vsyncN++;
}

void menu_sDispVsEntryPersonPartnerZoidSelectFrame_vs3(void)
{
    if (menuvsmode[vsman] != vsman ||
        ((u8)menuZoidBattleModeSingleTeam == 0 && ttl_vs_modeLR != vsman))
        return;
    s16 selection = menufarmcl[menuvsmode[vsman]];
    if (selection != 0 && selection != 1)
        return;
    HSD_JObj *src = GetChild(((MenuArchive *)menu1p)->joints[6], 0, vsman, selection + 1, -1, -1);
    HSD_JObj *dst = GetChild(((MenuArchive *)menu1p)->joints[7], 0, 0, -1, -1, -1);
    jobjCopyPos(src, dst);
    HSD_JObjDisp(dst, 0, 7, 0);
}

void ttl_vsent_detailsetparam_vs3(s16 side)
{
    (void)side;
    if ((u8)menuZoidBattleModeSingleTeam == 1 && menuvsmode[1] == 1 && menufarmcl[1] == 2) {
        sPad2->field_47 = 0;
        sPad2->field_62 = 0;
    }
    if (ttl_vs_modeLR == 0 && sPad2->field_47 == 0) {
        if (menuvsmode[0] == 0) {
            if (menufarmcl[0] == 0) detPerson(IveSave[0].field_1600);
            if (menufarmcl[0] == 2) menuDetailMode = 0;
            if (menufarmcl[0] == 1) detCustm(IveSave[0].zoid_slot);
            if (menufarmcl[0] == 3) menuDetailMode = 0;
        }
        if (menuvsmode[0] == 4) detPerson(IveSave[0].persons[menufarmcl[4]]);
        if (menuvsmode[0] == 6) detCustm(menufarmcl[6]);
    }
    if (ttl_vs_modeLR == 1) {
        if (menuvsmode[1] == 1) {
            if (menufarmcl[1] == 0) detPerson(IveSave[1].field_1600);
            if (menufarmcl[1] == 2) menuDetailMode = 0;
            if (menufarmcl[1] == 1) detCustm(IveSave[1].zoid_slot);
            if (menufarmcl[1] == 3) menuDetailMode = 0;
        }
        if (menuvsmode[1] == 5) detPerson(IveSave[1].persons[menufarmcl[5]]);
        if (menuvsmode[1] == 7) detCustm(menufarmcl[7]);
    }
}

void ttl_vsent_setparamdispobjct_vs3(void)
{
    if ((u8)menuZoidBattleModeSingleTeam == 0) {
        if (menuvsmode[ttl_vs_modeLR] == 0) {
            flag_VsEntryLoadButton[ttl_vs_modeLR].b = menufarmcl[ttl_vs_modeLR] == 2 ? 3 : 2;
            flag_VsEntryLoadButton[ttl_vs_modeLR].a = 1;
            flag_VsEntryLoadButton[1].b = 2;
            flag_VsEntryLoadButton[1].a = 1;
        }
        if (menuvsmode[ttl_vs_modeLR] == 1) {
            flag_VsEntryLoadButton[ttl_vs_modeLR].b = menufarmcl[ttl_vs_modeLR] == 2 ? 3 : 2;
            flag_VsEntryLoadButton[ttl_vs_modeLR].a = 1;
            flag_VsEntryLoadButton[0].b = 2;
            flag_VsEntryLoadButton[0].a = 1;
        }
        printf("SingleMode=%d LR=%d vsmode=%d cl=%d \n", (u8)menuZoidBattleModeSingleTeam,
               ttl_vs_modeLR, menuvsmode[ttl_vs_modeLR], menufarmcl[ttl_vs_modeLR]);
    } else if (menuvsmode[ttl_vs_modeLR] == ttl_vs_modeLR) {
        flag_VsEntryLoadButton[ttl_vs_modeLR].b = menufarmcl[ttl_vs_modeLR] == 2 ? 3 : 2;
        flag_VsEntryLoadButton[ttl_vs_modeLR].a = 1;
    }
    if (menuvsmode[ttl_vs_modeLR] > 7) {
        flag_VsEntryLoadButton[ttl_vs_modeLR == 0 ? 0 : 1].b = 2;
        flag_VsEntryLoadButton[ttl_vs_modeLR == 0 ? 0 : 1].a = 1;
    }
}

#endif
}
#endif
