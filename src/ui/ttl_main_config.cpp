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

#pragma force_active on
static const char lit_3731[5] = "%03d";
#pragma force_active off

#pragma force_active on
static const char lit_7371[27] = "menu/yokoku/yokoku%02d.dat";
#pragma force_active off

#pragma force_active on
s32 VolSeTBL[11] = {
    0, 12, 24, 36, 48, 60, 72, 84, 
    96, 108, 120, 
};
s32 VolBgmTBL[11] = {
    0, 12, 24, 36, 48, 60, 72, 84, 
    96, 108, 120, 
};
s32 VolVoiceTBL[11] = {
    0, 12, 24, 36, 48, 60, 72, 84, 
    96, 108, 120, 
};
SampleVoice samplevoiceno[100] = {
    0, 0, 1, 0, 0, 20, 1, 0, 
    1, 1, 0, 34, 2, 0, 1, 2, 
    0, 9, 3, 0, 2, 3, 0, 11, 
    4, 0, 10, 4, 0, 25, 5, 0, 
    25, 5, 0, 10, 6, 0, 10, 6, 
    0, 27, 7, 0, 1, 7, 0, 49, 
    8, 0, 2, 8, 0, 6, 9, 0, 
    1, 9, 0, 8, 0xA, 0, 1, 0xA, 
    0, 7, 0xB, 0, 1, 0xB, 0, 54, 
    0xC, 0, 1, 0xC, 0, 7, 0xD, 0, 
    2, 0xD, 0, 7, 0xE, 0, 1, 0xE, 
    0, 7, 0x39, 0, 1, 0x39, 0, 10, 
    0x10, 0, 1, 0x10, 0, 10, 0x11, 0, 
    1, 0x11, 0, 7, 0x12, 0, 1, 0x12, 
    0, 7, 0x13, 0, 9, 0x13, 0, 14, 
    0x14, 0, 1, 0x14, 0, 10, 0x15, 0, 
    1, 0x15, 0, 7, 0x16, 0, 1, 0x16, 
    0, 7, 0x17, 0, 9, 0x17, 0, 25, 
    0x18, 0, 1, 0x18, 0, 7, 0x19, 0, 
    1, 0x19, 0, 7, 0x1A, 0, 1, 0x1A, 
    0, 49, 0x1B, 0, 2, 0x1B, 0, 9, 
    0x1C, 0, 1, 0x1C, 0, 10, 0x1D, 0, 
    1, 0x1D, 0, 9, 0x1E, 0, 1, 0x1E, 
    0, 9, 0x1F, 0, 1, 0x1F, 0, 27, 
    0x20, 0, 2, 0x20, 0, 56, 0x21, 0, 
    1, 0x21, 0, 28, 0x22, 0, 1, 0x22, 
    0, 58, 0x23, 0, 6, 0x23, 0, 10, 
    0x24, 0, 9, 0x24, 0, 6, 0x25, 0, 
    1, 0x25, 0, 9, 0x26, 0, 1, 0x26, 
    0, 26, 0x27, 0, 8, 0x27, 0, 9, 
    0x28, 0, 1, 0x28, 0, 28, 0x3B, 0, 
    1, 0x3B, 0, 8, 0x3C, 0, 1, 0x3C, 
    0, 7, 0x3D, 0, 1, 0x3D, 0, 6, 
    0x3E, 0, 89, 0x3E, 0, 23, 0x3F, 0, 
    10, 0x3F, 0, 89, 0x40, 0, 8, 0x40, 
    0, 90, 0x41, 0, 8, 0x41, 0, 89, 
    0x42, 0, 1, 0x42, 0, 92, 0x43, 0, 
    2, 0x43, 0, 10, 
};
#pragma force_active off

#pragma force_active on
u32 VsTimeTBL[5] = {
    1, 3, 5, 0xA, 0xFFFFFFFF, 
};
s32 menuMax[7] = {
    2, 2, 1, 1, 1, 1, 0, 
};
s32 voiceSn[5][20] = {
    4, 54, 41, 77, 7, 0, -1, -1, 
    -1, -1, -1, -1, -1, -1, -1, -1, 
    -1, -1, -1, -1, 5, 23, 6, 18, 
    1, 21, -1, -1, -1, -1, -1, -1, 
    -1, -1, -1, -1, -1, -1, -1, -1, 
    6, 34, 66, 19, 44, 4, -1, -1, 
    -1, -1, -1, -1, -1, -1, -1, -1, 
    -1, -1, -1, -1, 0, 0, 0, 0, 
    0, 0, 0, 0, 0, 0, 0, 0, 
    0, 0, 0, 0, 0, 0, 0, 0, 
    0, 0, 0, 0, 0, 0, 0, 0, 
    0, 0, 0, 0, 0, 0, 0, 0, 
    0, 0, 0, 0, 
};
#pragma force_active off

void configSet(void)
{
#ifdef ZOIDS_PORT64
    const s16 old_bgm = TEA_BGMVOL, old_voice = TEA_VOICEVOL;
#endif
    TEA_VOICEVOL = (s16)VolVoiceTBL[VolVoice];
    TEA_BGMVOL = (s16)VolBgmTBL[VolBgm];
    TEA_SEVOL = (s16)VolSeTBL[VolSe];
#ifdef ZOIDS_PORT64
    /* Existing starts bake TEA_SEVOL into the per-voice/spatial volume.
       Move that factor to the native FX master so already-playing effects
       change too, without double attenuation (or losing voices at volume 0). */
    extern void sndVolume(u8 volume, u16 time, u8 group);
    extern void AISetStreamVolLeft(u8 volume);
    extern void AISetStreamVolRight(u8 volume);
    sndVolume((u8)TEA_SEVOL, 0, 22); /* MusyX FX master, separate from music */
    TEA_SEVOL = 127;
    if (old_bgm != TEA_BGMVOL)
        TEA_AudioSeqVolume((u8)TEA_BGMVOL, 0, 0);
    /* TEA_VoiceFilePlay ultimately uses the raw 0..255 AI gain. Match it. */
    if (old_voice != TEA_VOICEVOL) {
        AISetStreamVolLeft((u8)TEA_VOICEVOL);
        AISetStreamVolRight((u8)TEA_VOICEVOL);
    }
#endif
    OSReport("config voice  volume %d  bgm%d\n", VolVoice, VolBgm);
}
#undef lit_10131
#define lit_10131 "config voice  volume %d  bgm%d\n"

void configGet(void)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { configGet_vs3(); return; }
#endif
    VolSe = IveSaveFlag.cfg_se;
    VolBgm = IveSaveFlag.cfg_bgm;
    VolVoice = IveSaveFlag.cfg_voice;
    rumble = IveSaveFlag.cfg_rumble;
    VsTime = IveSaveFlag.cfg_vstime;
    VsMode = IveSaveFlag.cfg_vsmode;
    configSet();
}

void configPut(void)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { configPut_vs3(); return; }
#endif
    IveSaveFlag.cfg_se = VolSe;
    IveSaveFlag.cfg_bgm = VolBgm;
    IveSaveFlag.cfg_voice = VolVoice;
    IveSaveFlag.cfg_rumble = rumble;
    IveSaveFlag.cfg_vstime = VsTime;
    IveSaveFlag.cfg_vsmode = VsMode;
}

void configClear(void)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { configClear_vs3(); return; }
#endif
    IveSaveFlag.cfg_se = 8;
    IveSaveFlag.cfg_bgm = 8;
    IveSaveFlag.cfg_voice = 8;
    IveSaveFlag.cfg_rumble = 1;
    IveSaveFlag.cfg_vstime = 1;
    IveSaveFlag.cfg_vsmode = 1;
    configGet();
}

void configBak(void)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { configBak_vs3(); return; }
#endif
    VolSe3 = VolSe;
    VolBgm3 = VolBgm;
    VolVoice3 = VolVoice;
    rumble93 = rumble;
    VsTime3 = VsTime;
    VsMode3 = VsMode;
}

void configBakRet(void)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { configBakRet_vs3(); return; }
#endif
    VolSe = VolSe3;
    VolBgm = VolBgm3;
    VolVoice = VolVoice3;
    rumble = rumble93;
    VsTime = VsTime3;
    VsMode = VsMode3;
    configSet();
}

// The menu and the manual voice sequences unlock the same system flags.
// Tagged extension in the unused VS III system byte. Never overwrite story,
// stage, rank or notification flags when granting access to rewards.
enum { CHEAT_TAG = 0x50, CHEAT_SHOP = 1, CHEAT_ALL = 2, CHEAT_WEAPONS = 4 };
static int cheat_options()
{
    int value = IveSaveFlag.system_flags[7];
    return PORT_IS_VS3 && (value & ~7) == CHEAT_TAG ? value & 7 : 0;
}
int port_cheat_count(void) { return PORT_IS_VS3 ? PORT_CHEAT_COUNT : PORT_VOICE_CHEATS; }
int port_cheat_all(void) { return (cheat_options() & CHEAT_ALL) != 0; }
int port_cheat_shop(void) { return (cheat_options() & CHEAT_SHOP) != 0; }
int port_cheat_weapons(void) { return (cheat_options() & CHEAT_WEAPONS) != 0; }

int port_voice_cheat_mask(void)
{
    int mask = 0;
    for (int i = 0; i < PORT_VOICE_CHEATS; ++i)
        if (IveSaveFlag.system_flags[voiceSn[i][0]]) mask |= 1 << i;
    return mask | (cheat_options() << PORT_VOICE_CHEATS);
}

int port_voice_cheat_unlock(int row)
{
    if ((unsigned)row >= port_cheat_count()) return 0;
    if (row >= PORT_VOICE_CHEATS) {
        int bits = cheat_options();
        if (row == PORT_CHEAT_WEAPONS) bits ^= CHEAT_WEAPONS;
        else {
            if (port_voice_cheat_mask() & (1 << row)) return 0;
            bits |= CHEAT_SHOP;
            if (row == PORT_CHEAT_ALL) {
                bits |= CHEAT_ALL;
                for (int i = 0; i < PORT_VOICE_CHEATS; ++i) port_voice_cheat_unlock(i);
            }
        }
        IveSaveFlag.system_flags[7] = bits ? CHEAT_TAG | bits : 0;
        return 1;
    }
    const int flag = voiceSn[row][0];
    if (IveSaveFlag.system_flags[flag]) return 0;
    IveSaveFlag.system_flags[flag] = 1;
    OSReport("Voice Test unlock: system flag %d\n", flag);
    return 1;
}

const char *port_voice_cheat_label(int row)
{
    static const char *const vs3[] = {
        "JEAN / ROGER / MARVIS", "VARETH / FAN / TSURUGI", "ALPHA RICHTER",
        "CYCLOPS / DIABLO TIGER", "UNLOCK ALL", "WEAPONS BY MOUNT"
    };
    static const char *const bl[] = { "MEGASAURER", "ZERO PHOENIX", "ENERGY LIGER" };
    return (unsigned)row < port_cheat_count() ? (PORT_IS_VS3 ? vs3[row] : bl[row]) : "";
}

const char *port_voice_cheat_detail(int row)
{
    static const char *const vs3[] = {
        "Battle and Museum: Command Striker and Energy Liger PS.",
        "Battle and Museum: six Zoids, including Gravity Wolf, Saurer and Saix.",
        "Energy Ray Liger in Battle and three Seismosaurus variants in VS and 4P.",
        "Adds Cyclops I and II and Diablo Tiger Alpha and Beta to the Battle shop.",
        "Unlock all pilot, Zoid and shop rewards without clearing stages.",
        "Local garage: choose any weapon for the same mount, even if you do not own it."
    };
    if ((unsigned)row >= port_cheat_count()) return "";
    if (!PORT_IS_VS3) return row == 0 ? "Unlocks this Zoid in VS Mode." : "Unlocks this Zoid in Zoids Battle.";
    return vs3[row];
}

void voiceSn2i(void)
{
    s32 i;

    for (i = 0; i < 20; i++)
        voiceSn2[i] = -1;
}

void voiceSn2a(s32 voice)
{
    s32 i;
    s32 j;

    for (i = 19; i > 0; i--) {
        if ((j = i - 1) < 0)
            return;
        voiceSn2[i] = voiceSn2[j];
    }
    voiceSn2[0] = voice;
}

s32 voiceSn2c1(s32 kind)
{
    s32 i;
    s32 voice;

    for (i = 0; i < 20; i++) {
        voice = voiceSn[kind][i + 1];
        if (voice == -1)
            break;
        if (voice != voiceSn2[i])
            return -1;
    }
    return voiceSn[kind][0];
}

s32 voiceSn2c(void)
{
    s32 i;
    s32 result;

    for (i = 0; i < PORT_VOICE_CHEATS; i++) {
        result = voiceSn2c1(i);
        if (result != -1)
            return result;
    }
    return -1;
}

void getSubMenuT(void)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { getSubMenuT_vs3(); return; }
#endif
    s32 base[7] = { 0, 2, 4, 5, 6, 7, -1 };

    if (crN == -1) {
        sbT = -1;
        return;
    }
    if (sbN < 0)
        sbN = 0;
    if (sbN >= menuMax[crN])
        sbN = menuMax[crN];
    sbT = sbN + base[crN];
}

void sub0(void)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { sub0_vs3(); return; }
#endif
    if (sPad1->field_59)
        VolBgm--;
    if (sPad1->field_5A)
        VolBgm++;
    if (VolBgm < 0)
        VolBgm = 0;
    if (VolBgm >= 10)
        VolBgm = 10;
    TEA_BGMVOL = (s16)VolBgmTBL[VolBgm];
    if (sPad1->pressed_a) {
        TeaBgm(-1);
        TeaBgm(TestBgm);
    }
    TEA_AudioSeqVolume(TEA_BGMVOL, 10, 0);
}

void sub1(void)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { sub1_vs3(); return; }
#endif
    if (sPad1->field_59)
        TestBgm--;
    if (sPad1->field_5A)
        TestBgm++;
    if (TestBgm <= 0)
        TestBgm = 1;
    if (TestBgm >= TEA_BGMMAXNUM - 1)
        TestBgm = TEA_BGMMAXNUM - 1;
    if (sPad1->pressed_a) {
        TeaBgm(-1);
        TeaBgm(TestBgm);
    }
}

void sub2(void)
{
    if (sPad1->field_59)
        VolVoice--;
    if (sPad1->field_5A)
        VolVoice++;
    if (VolVoice < 0)
        VolVoice = 0;
    if (VolVoice >= 10)
        VolVoice = 10;
    TEA_VOICEVOL = (s16)VolVoiceTBL[VolVoice];
    if (sPad1->pressed_a)
        TEA_VoiceOn((PORT_IS_VS3 ? samplevoiceno_vs3 : samplevoiceno)[TestVoice].character,
                    (PORT_IS_VS3 ? samplevoiceno_vs3 : samplevoiceno)[TestVoice].voice);
}

void sub3(void)
{
    s32 flag;

    if (sPad1->field_59)
        TestVoice--;
    if (sPad1->field_5A)
        TestVoice++;
    if (TestVoice < 0)
        TestVoice = 0;
    if ((u32)TestVoice >= 99)
        TestVoice = 99;
    if (sPad1->pressed_a) {
        TEA_VoiceOn((PORT_IS_VS3 ? samplevoiceno_vs3 : samplevoiceno)[TestVoice].character,
                    (PORT_IS_VS3 ? samplevoiceno_vs3 : samplevoiceno)[TestVoice].voice);
        voiceSn2a(TestVoice);
        flag = voiceSn2c();
        if (flag != -1) {
            OSReport("add sys-flag[%d] \n", flag);
            IveSaveFlag.system_flags[flag] = 1;
        }
    }
}
#undef lit_10224
#define lit_10224 "add sys-flag[%d] \n"

void sub4(void)
{
    if (sPad1->field_59)
        VolSe--;
    if (sPad1->field_5A)
        VolSe++;
    if (VolSe < 0)
        VolSe = 0;
    if (VolSe >= 10)
        VolSe = 10;
    TEA_SEVOL = (s16)VolSeTBL[VolSe];
#ifdef ZOIDS_PORT64
    extern void sndVolume(u8 volume, u16 time, u8 group);
    sndVolume((u8)TEA_SEVOL, 0, 22);
    TEA_SEVOL = 127;
#endif
    if (sPad1->pressed_a)
        SeOn(0x1D);
}

void sub5(void)
{
    s32 old = rumble;
    if (sPad1->field_59)
        rumble = 1;
    if (sPad1->field_5A)
        rumble = 0;
    if (old == 0 && rumble != 0)
        rumbleTm = 30;
}

void sub6(void)
{
    if (sPad1->field_59)
        VsTime--;
    if (sPad1->field_5A)
        VsTime++;
    if (VsTime < 0)
        VsTime = 0;
    if (VsTime > 4)
        VsTime = 4;
}

void sub7(void)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { sub7_vs3(); return; }
#endif
    if (sPad1->field_59)
        VsMode = 0;
    if (sPad1->field_5A)
        VsMode = 1;
}

void subMenu(void)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { subMenu_vs3(); return; }
#endif
    if (sbT == -1) {
        voiceSn2i();
        return;
    }
    switch (sbT) {
    case 0:
        sub0();
        break;
    case 1:
        sub1();
        break;
    case 2:
        sub2();
        break;
    case 3:
        sub3();
        break;
    case 4:
        sub4();
        break;
    case 5:
        sub5();
        break;
    case 6:
        sub6();
        break;
    case 7:
        sub7();
        break;
    }
}

void dispBGM(MenuArchive *archive)
{
    s32 i;
    char buf[12];

    if (crN == 0) {
        jobjDispAll(archive->joints[6]);
        jobjDispAll(archive->joints[7]);
        for (i = 0; i < 10; i++) {
            HiddenParts(GetChild(archive->joints[10], 0, i, 0, -1, -1), i >= VolBgm);
        }
        jobjDispAll(archive->joints[10]);
        jobjDispAll(archive->joints[11]);
        sprintf(buf, "%02d", TestBgm);
        putAscJobj(GetChild(archive->joints[11], 0, 1, -1, -1, -1), 3, buf);
    }
}

void dispVoice(MenuArchive *archive)
{
    s32 i;
    char buf[12];

    if (crN == 1) {
        jobjDispAll(archive->joints[8]);
        jobjDispAll(archive->joints[9]);
        for (i = 0; i < 10; i++) {
            HiddenParts(GetChild(archive->joints[12], 0, i, 0, -1, -1), i >= VolVoice);
        }
        jobjDispAll(archive->joints[12]);
        jobjDispAll(archive->joints[13]);
        sprintf(buf, lit_3731, TestVoice);
        putAscJobj(GetChild(archive->joints[13], 0, 1, -1, -1, -1), 3, buf);
    }
}

void dispSe(MenuArchive *archive)
{
    s32 i;

    if (crN == 2) {
        jobjDispAll(archive->joints[19]);
        for (i = 0; i < 10; i++) {
            HiddenParts(GetChild(archive->joints[20], 0, i, 0, -1, -1), i >= VolSe);
        }
        jobjDispAll(archive->joints[20]);
    }
}

void dispRumble(MenuArchive *archive)
{
    s32 i;

    if (crN == 3) {
        for (i = 0; i < 2; i++) {
            HiddenParts(GetChild(archive->joints[14], 0, i, 0, -1, -1), i == rumble);
        }
        jobjDispAll(archive->joints[14]);
    }
}

void dispVsTime(MenuArchive *archive)
{
    s32 i;

    if (crN == 4) {
        for (i = 0; i < 5; i++) {
            HiddenParts(GetChild(archive->joints[21], 0, i, 0, -1, -1), i != VsTime);
        }
        jobjDispAll(archive->joints[21]);
    }
}
#pragma force_active on
char *tst999 = (char *)lit_7371;
s16 menudemomsg = -1;
s16 menudemobg = -1;
s16 menudemobgm = -1;
s16 menudemovno = -1;
s16 menudemojmp = -1;
s16 menudemoselect = -1;
s32 anmN = 1;
s32 VolSe = 8;
s32 VolBgm = 8;
s32 VolVoice = 8;
s32 rumble = 1;
s32 VsTime = 1;
s32 VsMode = 1;
s32 TestBgm = 1;
#pragma force_active off

void dispVsMode(MenuArchive *archive)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { dispVsMode_vs3(archive); return; }
#endif
    static s32 jk[1] = {-1};
    s32 i;

    if (crN != 5) {
        jk[0] = -1;
        return;
    }
    for (i = 0; i < 2; i++) {
        HiddenParts(GetChild(archive->joints[15], 0, i, 0, -1, -1), i != VsMode);
    }
    jobjDispAll(archive->joints[15]);
    if (jk[0] != VsMode) {
        SetAnimArc2(archive, 0x10, 0);
        jk[0] = VsMode;
    }
    if (jobjAnim(archive->joints[16]) != 0) {
        SetAnimArc2(archive, 0x10, 1);
    }
    for (i = 0; i < 2; i++)
        ;
    jobjDispAll(GetChild(archive->joints[16], 0, VsMode, -1, -1, -1));
}

s32 menu_sDispConfig(MenuArchive *archive, s32 flags)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) return menu_sDispConfig_vs3(archive, flags);
#endif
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
        BL_MENU_CAMERA("options");
        HSD_LObjSetCurrentAll(archive->lobj);
        HSD_LObjSetupInit(archive->cobj);
        GXSetCullMode(2);
        jobjDispAll(archive->joints[2]);
        HSD_CObjEndCurrent();
        GXSetCullMode(2);
    }
    HSD_SetZSortMode(0, 0);
    if (HSD_CObjSetCurrent(archive->cobj) != 0) {
        BL_MENU_CAMERA("options");
        s32 a1[7] = { 0, 1, 4, 7, 10, 13, 0 };
        s32 a2[7] = { 0, 2, 5, 8, 11, 14, 0 };
        s32 a3[7] = { 0, 3, 6, 9, 12, 15, 0 };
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
        dispVsMode(archive);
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
        for (i = 0; i < 7; i++) {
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

void menufncZoid_ConfigMenu(void)
{
    s32 ret;
    u32 cur;
    MenuArchive *arc;
    void *old;
    s32 saveCs;
    s32 saveSb;
    s32 exitRow = 6;

#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { menufncZoid_ConfigMenu_vs3(); return; }
#endif
    TeaBgm(1);
#ifdef ZOIDS_PORT64
    if (port_window_threaded() && !port_ui_panels_off()) {
        arc = (MenuArchive *)LoadArc2("menu/config.dat");
        old = menu1p;
        menu1p = arc;
        if (arc != NULL) {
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
        }
        return;
    }
#endif
    arc = (MenuArchive *)LoadArc2("menu/config.dat");
    old = menu1p;
    menu1p = arc;
    OSReport("config    \n");
    if (arc != NULL) {
        configGet();
        configSet();
        menuSetTitleButton(11);
        csO = 1;
        csN = exitRow;
        csA = 0;
        csAO = 0;
        cur = 0;
        crO = -1;
        crN = -1;
        sbN = -1;
        sbT = -1;
        sbTA = -1;
        TEA_VoiceOff();
        OSReport("vsTime%d , vsMode%d \n", VsTime, VsMode);
        debug11();
        do {
#ifdef ZOIDS_PORT64
            if (PORT_IS_VS3) { subMenu(); getSubMenuT(); }
            else
#endif
            { getSubMenuT(); subMenu(); }
            ret = menu_sDispConfig(arc, cur);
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
            if (sPad1->field_5E != 0) {
                if (crN == -1) {
                    if (csN != exitRow)
                        SeCancel();
                    csN = exitRow;
                } else {
                    SeCancel();
                    crN = -1;
                    sbN = -1;
#ifdef ZOIDS_PORT64
                    if (PORT_IS_VS3) TeaMenuBGM(9); else
#endif
                    TeaBgm(1);
                }
                continue;
            }
            if (sPad1->pressed_a != 0 && csN == exitRow) {
                cur |= 1;
                SeRet();
                continue;
            }
            if (rumbleTm != 0) {
                rumbleTm--;
                sPad1->rumble = 1;
            } else {
                sPad1->rumble = 0;
            }
            if (cur & 1)
                sPad1->rumble = 0;
            if (crN == -1) {
                saveCs = csN;
                if (csN == exitRow && sPad1->field_59 != 0)
                    csN = 0;
                if (csN != exitRow && sPad1->field_5A != 0)
                    csN = exitRow;
                if (sPad1->field_57 != 0)
                    csN--;
                if (sPad1->field_58 != 0)
                    csN++;
#ifdef ZOIDS_PORT64
                if (PORT_IS_VS3) {
                    if (csN < 0) csN = exitRow;
                    if (csN > exitRow) csN = 0;
                }
#endif
                if (csN != saveCs) {
                    SeSelectB();
                    continue;
                }
            } else {
                if (csN != exitRow) {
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
            }
            if (csN < 0)
                csN = exitRow;
            if (csN > exitRow)
                csN = 0;
            if (sPad1->pressed_a != 0 && crN == -1) {
                crN = csN;
                sbN = 0;
                SeRet();
                switch (csN) {
                case 0:
                case 1:
                case 2:
                    TeaBgm(-1);
                    break;
                }
            }
        } while (ret == 0);
        sPad1->rumble = 0;
        PurgeArc2(arc);
        menu1p = old;
        configPut();
    }
}
#undef lit_10451
#define lit_10451 "menu/config.dat"
#undef lit_10452
#define lit_10452 "config    \n"
#undef lit_10453
#define lit_10453 "vsTime%d , vsMode%d \n"

}
