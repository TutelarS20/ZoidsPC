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

extern void OSReport(const char *format, ...);
extern void TeaBgm(s16 track);
extern void PurgeArc2(void *archive);
extern void *LoadArc2(char *path);
extern HSD_JObj *GetChild(HSD_JObj *joint, s32 a, s32 b, s32 c, s32 d, s32 e);
extern PadState * sPad1;
extern s32 dspLoadF;
extern void *memcpy(void *dst, const void *src, u32 size);
extern void menuSetTitleButton(s16 button);
extern void sPadAll(void);
extern void SeRet(void);
extern void debug11(void);
extern void HSD_StartRender(s32 pass);
extern void HSD_EndRender(void);
extern void HSD_SetZSortMode(s32 a, s32 b);
extern s32 HSD_CObjSetCurrent(HSD_CObj *cobj);
extern void HSD_CObjEndCurrent(void);
extern void HSD_LObjSetCurrentAll(HSD_LObj *lobj);
extern void HSD_LObjSetupInit(HSD_CObj *cobj);
extern void GXSetCullMode(s32 mode);
extern void SetAnimArc2(MenuArchive *archive, s32 anim, s32 loop);
extern s32 jobjAnim(HSD_JObj *joint);
extern void sMakeMatrix(HSD_JObj *joint);
extern void SeSelectB(void);
extern void jobjDispAll(HSD_JObj *joint);
extern void jobjCopyPos(HSD_JObj *src, HSD_JObj *dst);
extern s32 sSetAnim1(void *archive, s32 model, HSD_JObj *joint, s32 animation);
extern s32 jobjAnim1(HSD_JObj *joint);
extern s32 VsBpLimit;
extern s32 VolSe;
extern s32 VolBgm;
extern s32 VolVoice;
extern s32 rumble;
extern s32 VsTime;
extern s32 VsMode;
extern s16 TEA_BGMVOL;
extern s16 TEA_BGMMAXNUM;
extern s32 rumbleTm;
extern void TEA_AudioSeqVolume(u8 volume, s32 a, s32 b);
extern void TEA_VoiceOff(void);
extern s32 TestVoice;
extern s32 sbT;
extern s32 sbN;
extern s32 crN;
extern void HiddenParts(HSD_JObj *joint, s32 hidden);
extern void SeCancel(void);
extern void SetMenuMsgAdr(s16 msg, char *dst);
extern void menu_sDispMsgWin(s16 model, s16 part);
extern void menu_sDispBattleFarmTitleSubButton(void);
extern GameSaveRecord IveSave[9];
extern GameSaveRecord IveSaveFlag;
extern void dispBGM(MenuArchive *archive);
extern void dispRumble(MenuArchive *archive);
extern void dispSe(MenuArchive *archive);
extern void dispVoice(MenuArchive *archive);
extern void dispVsTime(MenuArchive *archive);
extern s32 TestBgm;
extern s32 getEndF(HSD_JObj *joint);
extern s32 sbTO;
extern s32 sbTA;
extern s32 csN;
extern s32 csA;
extern s32 csAO;
extern s32 csOld;
extern s32 crO;
void TeaMenuBGM(s16 setno);
void debugmenudraw(void);
s32 ttlMenuSystemMemCardSaveNoMSg(void);
void configSet(void);
void configGet(void);
void configPut(void);
void voiceSn2i(void);
void getSubMenuT(void);
void sub0(void);
void sub1(void);
void sub2(void);
void sub3(void);
void sub4(void);
void sub5(void);
void sub6(void);
void sub7(void);
void subMenu(void);
void dispVsMode(MenuArchive *archive);
s32 menu_sDispConfig(MenuArchive *archive, s32 flags);
extern s32 csO;
extern GameSaveRecord IveSaveFlagBak;
extern void * menu1p;
extern char menudispwinstr[400];
extern s32 menuMax[7];
extern s32 rumble93;
extern s32 VolBgm3;
extern s32 VolBgmTBL[11];
extern s32 VolSe3;
extern s32 VolVoice3;
extern s32 VsMode3;
extern s32 VsTime3;

#ifdef ZOIDS_PORT64
static s32 VsBpLimit3;
void configGet_vs3(void)
{
    VolSe = IveSaveFlag.cfg_se; VolBgm = IveSaveFlag.cfg_bgm;
    VolVoice = IveSaveFlag.cfg_voice; rumble = IveSaveFlag.cfg_rumble;
    VsTime = IveSaveFlag.cfg_vstime; VsMode = IveSaveFlag.cfg_vsmode;
    VsBpLimit = IveSaveFlag.cfg_bplimit;
    configSet();
}
void configPut_vs3(void)
{
    IveSaveFlag.cfg_se = VolSe; IveSaveFlag.cfg_bgm = VolBgm;
    IveSaveFlag.cfg_voice = VolVoice; IveSaveFlag.cfg_rumble = rumble;
    IveSaveFlag.cfg_vstime = VsTime; IveSaveFlag.cfg_vsmode = VsMode;
    IveSaveFlag.cfg_bplimit = VsBpLimit;
}
void configClear_vs3(void)
{
    IveSaveFlag.cfg_se = 8; IveSaveFlag.cfg_bgm = 8; IveSaveFlag.cfg_voice = 8;
    IveSaveFlag.cfg_rumble = 1; IveSaveFlag.cfg_vstime = 1;
    IveSaveFlag.cfg_vsmode = 1; IveSaveFlag.cfg_bplimit = 0;
    configGet_vs3();
}
void configBak_vs3(void)
{
    VolSe3 = VolSe; VolBgm3 = VolBgm; VolVoice3 = VolVoice;
    rumble93 = rumble; VsTime3 = VsTime; VsMode3 = VsMode;
    VsBpLimit3 = VsBpLimit;
}
void configBakRet_vs3(void)
{
    VolSe = VolSe3; VolBgm = VolBgm3; VolVoice = VolVoice3;
    rumble = rumble93; VsTime = VsTime3; VsMode = VsMode3;
    VsBpLimit = VsBpLimit3;
    configSet();
}

static const char *const port_vcfg_labels[] = {
    "BGM Volume", "Voice Volume", "SE Volume", "Rumble",
    "VS Time Limit", "VS Mode", "BP Limit"
};
static const char *const port_vcfg_on_off[] = { "Off", "On" };
static const char *const port_vcfg_time[] = { "1 min", "3 min", "5 min", "10 min", "Unlimited" };
static const char *const port_vcfg_vs_mode[] = { "Mode 1", "Mode 2" };
static const char *const port_vcfg_bp_limit[] = { "No Limit", "Limit 1", "Limit 2" };

int port_vcfg_count(void) { return 7; }

const char *port_vcfg_label(int i)
{
    return i >= 0 && i < 7 ? port_vcfg_labels[i] : 0;
}

int port_vcfg_value_count(int i)
{
    switch (i) {
    case 0: case 1: case 2: return 11;
    case 3: case 5: return 2;
    case 4: return 5;
    case 6: return 3;
    default: return 0;
    }
}

const char *port_vcfg_value_label(int i, int v)
{
    static const char *const volume[] = {
        "0", "1", "2", "3", "4", "5", "6", "7", "8", "9", "10"
    };
    if (v < 0 || v >= port_vcfg_value_count(i)) return 0;
    if (i <= 2) return volume[v];
    if (i == 3) return port_vcfg_on_off[v];
    if (i == 4) return port_vcfg_time[v];
    if (i == 5) return port_vcfg_vs_mode[v];
    return port_vcfg_bp_limit[v];
}

int port_vcfg_get(int i)
{
    switch (i) {
    case 0: return VolBgm;
    case 1: return VolVoice;
    case 2: return VolSe;
    case 3: return rumble;
    case 4: return VsTime;
    case 5: return VsMode;
    case 6: return VsBpLimit;
    default: return -1;
    }
}

void port_vcfg_set(int i, int v)
{
    if (v < 0 || v >= port_vcfg_value_count(i)) return;
    switch (i) {
    case 0: VolBgm = v; break;
    case 1: VolVoice = v; break;
    case 2: VolSe = v; break;
    case 3: rumble = v; break;
    case 4: VsTime = v; break;
    case 5: VsMode = v; break;
    case 6: VsBpLimit = v; break;
    default: return;
    }
    configSet();
}

void port_vcfg_save(void)
{
    configPut();
    memcpy(&IveSaveFlagBak, &IveSaveFlag, sizeof(GameSaveRecord));
    memcpy(&IveSave[3], &IveSaveFlag, sizeof(GameSaveRecord));
    memcpy(&IveSaveFlagBak, &IveSaveFlag, sizeof(GameSaveRecord));
    memcpy(&IveSaveFlag, &IveSave[3], sizeof(GameSaveRecord));
    ttlMenuSystemMemCardSaveNoMSg();
    memcpy(&IveSaveFlag, &IveSaveFlagBak, sizeof(GameSaveRecord));
}
#endif

#ifdef ZOIDS_PORT64
void getSubMenuT_vs3(void)
{
    static const s32 base[8] = { 0, 2, 4, 5, 6, 7, 8, -1 };
    static const s32 max_vs3[8] = { 2, 2, 1, 1, 1, 1, 1, 0 };
    if (crN == -1) { sbT = -1; return; }
    if (sbN < 0) sbN = 0;
    if (sbN >= max_vs3[crN]) sbN = max_vs3[crN];
    sbT = sbN + base[crN];
}
#endif

#ifdef ZOIDS_PORT64
static s32 bgm2bgm_vs3(void)
{
    static const s32 sndList[22] = {
        48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58,
        59, 60, 61, 62, 63, 64, 65, 66, 67, 68, -1
    };
    s32 track;
    do {
        if (TestBgm < 0) TestBgm = 0;
        if (TestBgm > 20) TestBgm = 21;
        track = sndList[TestBgm];
        if (track < 0) --TestBgm;
        if (track >= TEA_BGMMAXNUM) track = 0;
    } while (track < 0);
    return track;
}

void sub0_vs3(void)
{
    if (sPad1->field_59) --VolBgm;
    if (sPad1->field_5A) ++VolBgm;
    if (VolBgm < 0) VolBgm = 0;
    if (VolBgm > 10) VolBgm = 10;
    TEA_BGMVOL = (s16)VolBgmTBL[VolBgm];
    if (sPad1->pressed_a) {
        TeaBgm(-1);
        TeaBgm(bgm2bgm_vs3());
    }
    TEA_AudioSeqVolume(TEA_BGMVOL, 10, 0);
}
#endif

#ifdef ZOIDS_PORT64
void sub1_vs3(void)
{
    if (sPad1->field_59) --TestBgm;
    if (sPad1->field_5A) ++TestBgm;
    if (TestBgm < 1) TestBgm = 1;
    if (TestBgm > 20) TestBgm = 21;
    s32 track = bgm2bgm_vs3();
    if (sPad1->pressed_a) {
        TeaBgm(-1);
        track = bgm2bgm_vs3();
        TeaBgm(track);
    }
}
#endif

#ifdef ZOIDS_PORT64
void sub7_vs3(void)
{
    if (sPad1->field_59) --VsBpLimit;
    if (sPad1->field_5A) ++VsBpLimit;
    if (VsBpLimit < 0) VsBpLimit = 0;
    if (VsBpLimit > 2) VsBpLimit = 2;
}
#endif

#ifdef ZOIDS_PORT64
void subMenu_vs3(void)
{
    if (sbT == 8) {
        // VS3 sub8: the original BL sub7 is the VS mode toggle.
        if (sPad1->field_59) VsMode = 0;
        if (sPad1->field_5A) VsMode = 1;
        return;
    }
    // The shared cases dispatch to their own VS3 implementations.
    if (sbT == -1) { voiceSn2i(); return; }
    switch (sbT) {
    case 0: sub0(); break;
    case 1: sub1(); break;
    case 2: sub2(); break;
    case 3: sub3(); break;
    case 4: sub4(); break;
    case 5: sub5(); break;
    case 6: sub6(); break;
    case 7: sub7(); break;
    }
}
#endif

#ifdef ZOIDS_PORT64
void dispVsMode_vs3(MenuArchive *archive)
{
    static s32 previous = -1;
    if (crN != 6) { previous = -1; return; }
    for (s32 i = 0; i < 2; ++i)
        HiddenParts(GetChild(archive->joints[15], 0, i, 0, -1, -1), i != VsMode);
    jobjDispAll(archive->joints[15]);
    if (previous != VsMode) {
        SetAnimArc2(archive, 0x10, 0);
        previous = VsMode;
    }
    if (jobjAnim(archive->joints[16]) != 0) SetAnimArc2(archive, 0x10, 1);
    jobjDispAll(GetChild(archive->joints[16], 0, VsMode, -1, -1, -1));
}
#endif

#ifdef ZOIDS_PORT64
static void dispVsBpLimit_vs3(MenuArchive *archive)
{
    if (crN == 5) {
        for (s32 i = 0; i < 3; i++)
            HiddenParts(GetChild(archive->joints[22], 0, i, 0, -1, -1), VsBpLimit != i);
        jobjDispAll(archive->joints[22]);
    }
}
s32 menu_sDispConfig_vs3(MenuArchive *archive, s32 flags)
{
    s32 ret = 0;
    HSD_JObj *jobj;
    HSD_JObj *j28;
    HSD_JObj *j27;
    s32 help;
    s32 end;
    s32 i;

    HSD_StartRender(0);
    HSD_SetZSortMode(1, 1);
    if (HSD_CObjSetCurrent(archive->cobj) != 0) {
        HSD_LObjSetCurrentAll(archive->lobj);
        HSD_LObjSetupInit(archive->cobj);
        GXSetCullMode(2);
        jobjDispAll(archive->joints[2]);
        HSD_CObjEndCurrent();
        GXSetCullMode(2);
    }
    HSD_SetZSortMode(0, 0);
    if (HSD_CObjSetCurrent(archive->cobj) != 0) {
        s32 a1[8] = { 0, 1, 4, 7, 10, 13, 16, 0 };
        s32 a2[8] = { 0, 2, 5, 8, 11, 14, 17, 0 };
        s32 a3[8] = { 0, 3, 6, 9, 12, 15, 18, 0 };
        HSD_LObjSetCurrentAll(archive->lobj);
        HSD_LObjSetupInit(archive->cobj);
        GXSetCullMode(0);
        menu_sDispBattleFarmTitleSubButton();
        jobj = archive->joints[0];
        if ((flags & 3) == 1)
            SetAnimArc2(archive, 0, 2);
        if (jobjAnim(jobj) != 0) {
            if ((flags & 3) == 3)
                ret = 1;
            else
                SetAnimArc2(archive, 0, 1);
        }
        jobjDispAll(jobj);
        if (sbTO != sbT) {
            if (sbTO == -1) {
                SetAnimArc2(archive, 4, 0);
                jobjAnim(archive->joints[4]);
                sbTA = 0;
                sbTO = sbT;
            }
            jobjAnim(archive->joints[4]);
            if (sbTA != 2) {
                SetAnimArc2(archive, 4, 2);
                sbTA = 2;
                jobjAnim(archive->joints[4]);
            } else {
                sbTO = sbT;
                if (sbT != -1) {
                    SetAnimArc2(archive, 4, 0);
                    sbTA = 0;
                    jobjAnim(archive->joints[4]);
                }
            }
        } else if (sbT != -1) {
            if (jobjAnim(archive->joints[4]) != 0) {
                SetAnimArc2(archive, 4, 1);
                sbTA = 1;
            }
            jobjAnim(archive->joints[4]);
        }
        if (sbTO != -1) {
            jobjCopyPos(GetChild(archive->joints[18], 0, sbTO, -1, -1, -1), archive->joints[4]);
            jobjDispAll(archive->joints[4]);
        }
        dispBGM(archive);
        dispVoice(archive);
        dispSe(archive);
        dispRumble(archive);
        dispVsTime(archive);
        dispVsBpLimit_vs3(archive);
        dispVsMode(archive);
        { static const s32 helpTBL_vs3[15] = { 119, 120, 121, 122, 123, 124, 125, -1, -1, -1, -1, -1, -1, -1, -1 };
          help = (csN >= 0 && csN < 15) ? helpTBL_vs3[csN] : -1;
          if (help != -1) { if (csOld != help) { SetMenuMsgAdr((s16)help, menudispwinstr); csOld = help; } menu_sDispMsgWin(3, 0); } }
        j28 = archive->joints[17];
        j27 = archive->joints[5];
        jobjAnim(j28);
        end = getEndF(j28);
        if (crO != crN) {
            csA = a3[crO + 1];
            if (csAO == csA && end != 0) {
                crO = crN;
                csA = a2[crO + 1];
                csAO = -1;
            }
        } else if (csA == a1[crN + 1]) {
            if (end != 0)
                csA = a2[crN + 1];
        } else {
            csA = a2[crN + 1];
        }
        if (csAO != csA) {
            csAO = csA;
            SetAnimArc2(archive, 0x11, csA);
            jobjAnim(j28);
        }
        sMakeMatrix(j28);
        for (i = 0; i < 8; i++) {
            jobj = GetChild(j27, 0, i, -1, -1, -1);
            jobjCopyPos(GetChild(j28, 0, i, -1, -1, -1), jobj);
            if (jobjAnim1(jobj) != 0)
                sSetAnim1(archive, 5, jobj, i == csN ? 2 : 1);
            jobjDispAll(jobj);
        }
        HSD_CObjEndCurrent();
        GXSetCullMode(2);
    }
    HSD_EndRender();
    debugmenudraw();
    return ret;
}

#endif

#ifdef ZOIDS_PORT64
#ifdef ZOIDS_PORT64
/* port64: the OPTION screen drawn by the port's interface (port/ui) instead of the 3D one.
   The game's own logic stays: the same pad handling, sub0..sub7 for the values, music and
   voice tests, rumble test, configPut to the memory card. Only the dimmed logo behind
   (joint 2) is drawn here; the panels, labels and values are drawn by port/ui from the
   state published every frame. One more section, PC (the port's video options, saved to
   zoids_pc.ini), and a CONTROLS one (the port's bindings) sit before EXIT. */
extern "C" {
int port_window_threaded(void);
void port_ui_options(int shown, int cursor, int open, int row, const int *values);
int port_pc_option_rows(void);
int port_pc_menu_option(int row);
int port_pc_option_change(int row, int dir);
void port_config_save(void);
int port_input_listening(void);       /* the CONTROLS section: the action being bound, -1 none */
void port_input_listen(int action);
void port_input_reset_bindings(void);
int port_input_icons(void);
void port_input_set_icons(int style);
void port_mod_reload(void);
int port_mod_count(void);
int port_mod_toggle(int index);
int port_mod_allow_saves(void);
int port_mod_set_allow_saves(int allow);
void port_mod_open_folder(void);
}

static void port_config_publish(s32 shown, s32 cursor, s32 open, s32 row)
{
    int v[9] = { VolBgm, TestBgm, VolVoice, TestVoice, VolSe, rumble, VsTime, VsMode, VsBpLimit };
    port_ui_options(shown, cursor, open, row, v);
}

static void port_config_draw(MenuArchive *archive)
{
    HSD_StartRender(0);
    HSD_SetZSortMode(1, 1);
    if (HSD_CObjSetCurrent(archive->cobj) != 0) {
        BL_MENU_CAMERA("options");
        HSD_LObjSetCurrentAll(archive->lobj);
        HSD_LObjSetupInit(archive->cobj);
        GXSetCullMode(2);
        jobjDispAll(archive->joints[2]);
        HSD_CObjEndCurrent();
    }
    HSD_SetZSortMode(0, 0);
    HSD_EndRender();
    debugmenudraw();
}

void port_config_menu(MenuArchive *arc)
{
    static const s32 vs3_rows[7] = { 2, 2, 1, 1, 1, 1, 1 };
    const s32 cfg_pc = PORT_IS_VS3 ? 7 : 6;
    const s32 cfg_ctrl = cfg_pc + 1;
    const s32 cfg_mods = cfg_pc + 2;
    const s32 cfg_cheats = cfg_pc + 3;
    const s32 cfg_exit = cfg_cheats + 1;
    s32 cursor = cfg_exit, open = -1, row = 0, saved, rows;

    crN = -1;
    sbN = -1;
    for (;;) {
        /* the game's rows read the pad as left by the last pass, as in the original loop */
        if (open >= 0 && open < cfg_pc) {
            crN = open;
            sbN = row;
            if (!PORT_IS_VS3) getSubMenuT();
        } else {
            crN = -1;
            sbT = -1;
        }
        subMenu();
        if (PORT_IS_VS3 && open >= 0 && open < cfg_pc) getSubMenuT();
        port_config_publish(1, cursor, open, row);
        if (port_ui_panels_off()) {
            csN = cursor < cfg_pc ? cursor : cfg_pc; /* original EXIT row */
            menu_sDispConfig(arc, 0);
        } else port_config_draw(arc);
        sPadAll();
        if (sPad1->pressed_a != 0 || sPad1->field_5E != 0) {
            sPad1->field_58 = 0;
            sPad1->field_57 = 0;
            sPad1->field_59 = 0;
            sPad1->field_5A = 0;
        }
        if (sPad1->pressed_a != 0)
            sPad1->field_5E = 0;
        if (sPad1->field_58 != 0)
            sPad1->field_57 = 0;
        if (sPad1->field_5A != 0) {
            sPad1->field_59 = 0;
            sPad1->field_58 = 0;
        }
        if (rumbleTm != 0) {
            rumbleTm--;
            sPad1->rumble = 1;
        } else {
            sPad1->rumble = 0;
        }
        if (port_input_listening() >= 0) /* a capture is up: the pad gives the menu nothing */
            continue;
        if (sPad1->field_5E != 0) { /* B */
            if (open == -1) {
                if (cursor != cfg_exit)
                    SeCancel();
                cursor = cfg_exit;
            } else {
                SeCancel();
                if (open < cfg_pc)
                    if (PORT_IS_VS3) TeaMenuBGM(9); else TeaBgm(1);
                open = -1;
                row = 0;
            }
            continue;
        }
        if (open == -1) {
            if (sPad1->pressed_a != 0) {
                SeRet();
                if (cursor == cfg_exit)
                    break;
                open = cursor;
                row = 0;
                if (open <= 2)
                    TeaBgm(-1);
                else if (open == cfg_mods)
                    port_mod_reload();
                continue;
            }
            saved = cursor;
            if (cursor == cfg_exit && sPad1->field_59 != 0)
                cursor = 0;
            if (cursor != cfg_exit && sPad1->field_5A != 0)
                cursor = cfg_exit;
            if (sPad1->field_57 != 0)
                cursor--;
            if (sPad1->field_58 != 0)
                cursor++;
            if (cursor < 0)
                cursor = cfg_exit;
            if (cursor > cfg_exit)
                cursor = 0;
            if (cursor != saved)
                SeSelectB();
            continue;
        }
        if (open == cfg_cheats) {
            saved = row;
            if (sPad1->field_57) row = (row + port_cheat_count() - 1) % port_cheat_count();
            if (sPad1->field_58) row = (row + 1) % port_cheat_count();
            if (row != saved) SeSelectB();
            if (sPad1->pressed_a && port_voice_cheat_unlock(row)) SeRet();
            continue;
        }
        if (open == cfg_mods) {
            /* the MODS section: 0..nmods-1 discovered mods, nmods = ALLOW SAVES, nmods+1 = OPEN FOLDER */
            s32 nmods = port_mod_count();
            s32 total = nmods + 2;
            if (row < 0)
                row = 0;
            if (row >= total)
                row = total - 1;
            saved = row;
            if (sPad1->field_57 != 0)
                row--;
            if (sPad1->field_58 != 0)
                row++;
            if (row < 0)
                row = total - 1;
            if (row >= total)
                row = 0;
            if (row != saved)
                SeSelectB();
            s32 dir = sPad1->field_59 != 0 ? -1 : sPad1->field_5A != 0 ? 1 : 0;
            if (row < nmods) {
                if ((sPad1->pressed_a != 0 || dir != 0) && port_mod_toggle(row))
                    SeRet();
            } else if (row == nmods) {
                if (sPad1->pressed_a != 0) {
                    if (port_mod_set_allow_saves(!port_mod_allow_saves()))
                        SeRet();
                } else if (dir != 0) {
                    int want = dir < 0 ? 1 : 0;
                    if (port_mod_allow_saves() != want && port_mod_set_allow_saves(want))
                        SeSelectB();
                }
            } else if (row == nmods + 1 && sPad1->pressed_a != 0) {
                SeRet();
                port_mod_open_folder();
            }
            continue;
        }
        if (open == cfg_ctrl) {
            /* the CONTROLS section: 0 ICONS, 1..8 the actions two per line, 9 RESET */
            s32 dir = sPad1->field_59 != 0 ? -1 : sPad1->field_5A != 0 ? 1 : 0;
            saved = row;
            if (sPad1->field_57 != 0) { /* UP */
                if (row == 0)
                    row = 9;
                else if (row == 9)
                    row = 7;
                else if (row <= 2)
                    row = 0;
                else
                    row -= 2;
            } else if (sPad1->field_58 != 0) { /* DOWN */
                if (row == 0)
                    row = 1;
                else if (row == 9)
                    row = 0;
                else if (row >= 7)
                    row = 9;
                else
                    row += 2;
            } else if (row == 0 && dir != 0) { /* ICONS: the icons' style */
                port_input_set_icons((port_input_icons() + dir + 6) % 6);
                SeSelectB();
            } else if (row > 0 && row < 9 && dir != 0) { /* a binding: the line's other column */
                row += row & 1 ? 1 : -1;
            }
            if (row != saved)
                SeSelectB();
            if (sPad1->pressed_a != 0) {
                if (row >= 1 && row <= 8) {
                    SeRet();
                    port_input_listen(row - 1);
                } else if (row == 9) {
                    SeRet();
                    port_input_reset_bindings();
                }
            }
            continue;
        }
        rows = open == cfg_pc ? port_pc_option_rows() : (PORT_IS_VS3 ? vs3_rows[open] : menuMax[open]);
        saved = row;
        if (sPad1->field_57 != 0)
            row--;
        if (sPad1->field_58 != 0)
            row++;
        if (row < 0)
            row = rows - 1;
        if (row >= rows)
            row = 0;
        if (row != saved)
            SeSelectB();
        if (open == cfg_pc) {
            s32 dir = sPad1->field_59 != 0 ? -1 : sPad1->field_5A != 0 ? 1 : 0;
            if (dir != 0 && port_pc_option_change(port_pc_menu_option(row), dir))
                SeSelectB();
        }
    }
    port_config_publish(0, cursor, -1, 0);
    port_config_save();
}
#endif
#endif

#ifdef ZOIDS_PORT64
void menufncZoid_ConfigMenu_vs3(void)
{
    s32 ret;
    u32 cur;
    MenuArchive *arc;
    void *old;
    s32 saveCs;
    s32 saveSb;

    dspLoadF = 0;
    TeaMenuBGM(9);
    arc = (MenuArchive *)LoadArc2("menu/config.dat");
    old = menu1p;
    menu1p = arc;
    OSReport("config    \n");
    if (arc == NULL) {
        menu1p = old;
        return;
    }
    if (port_window_threaded() && !port_ui_panels_off()) {
        configGet();
        configSet();
        menuSetTitleButton(11);
        sbN = -1;
        sbT = -1;
        sbTA = -1;
        TEA_VoiceOff();
        debug11();
        port_config_menu(arc);
        sPad1->rumble = 0;
        PurgeArc2(arc);
        menu1p = old;
        configPut();
        return;
    }
    configGet();
    configSet();
    menuSetTitleButton(11);
    csO = 1;
    csN = 7;
    csA = 0;
    csAO = 0;
    crO = -1;
    cur = 0;
    crN = -1;
    sbN = -1;
    sbT = -1;
    sbTA = -1;
    TEA_VoiceOff();
    OSReport("vsTime%d , vsMode%d \n", VsTime, VsMode);
    debug11();
    csOld = -1;
    do {
        subMenu();
        getSubMenuT();
        ret = menu_sDispConfig_vs3(arc, cur);
        sPadAll();
        if (sPad1->pressed_a != 0 || sPad1->field_5E != 0) {
            sPad1->field_58 = 0;
            sPad1->field_57 = 0;
            sPad1->field_59 = 0;
            sPad1->field_5A = 0;
        }
        if (sPad1->pressed_a != 0)
            sPad1->field_5E = 0;
        if (sPad1->field_58 != 0)
            sPad1->field_57 = 0;
        if (sPad1->field_5A != 0) {
            sPad1->field_59 = 0;
            sPad1->field_58 = 0;
        }
        cur = (cur & 1) + (cur << 1);
        if (sPad1->field_5E == 0) {
            if (sPad1->pressed_a == 0 || csN != 7) {
                if (rumbleTm == 0)
                    sPad1->rumble = 0;
                else {
                    rumbleTm--;
                    sPad1->rumble = 1;
                }
                if (cur & 1)
                    sPad1->rumble = 0;
                if (crN == -1) {
                    saveCs = csN;
                    if (csN == 7 && sPad1->field_59 != 0)
                        csN = 0;
                    if (csN != 7 && sPad1->field_5A != 0)
                        csN = 7;
                    if (sPad1->field_57 != 0)
                        csN--;
                    if (sPad1->field_58 != 0)
                        csN++;
                    if (csN < 0)
                        csN = 7;
                    if (csN > 7)
                        csN = 0;
                    if (csN != saveCs) {
                        SeSelectB();
                        continue;
                    }
                } else if (csN != 7) {
                    saveSb = sbN;
                    if (sPad1->field_57 != 0)
                        sbN--;
                    if (sPad1->field_58 != 0)
                        sbN++;
                    if (sbN < 0)
                        sbN = menuMax[csN] - 1;
                    if (sbN >= menuMax[csN])
                        sbN = 0;
                    if (saveSb != sbN)
                        SeSelectB();
                    getSubMenuT();
                }
                if (csN < 0)
                    csN = 7;
                if (csN > 7)
                    csN = 0;
                if (sPad1->pressed_a != 0 && crN == -1) {
                    sbN = 0;
                    crN = csN;
                    SeRet();
                    if (csN < 3)
                        TeaBgm(-1);
                }
            } else {
                cur |= 1;
                SeRet();
            }
        } else if (crN == -1) {
            if (csN != 7)
                SeCancel();
            csN = 7;
        } else {
            SeCancel();
            crN = -1;
            sbN = -1;
            TeaMenuBGM(9);
        }
    } while (ret == 0);
    sPad1->rumble = 0;
    PurgeArc2(arc);
    menu1p = old;
    configPut();
}
#endif
}
#endif
