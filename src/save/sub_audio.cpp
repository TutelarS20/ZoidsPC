extern "C" {
#pragma readonly_strings on
#pragma dont_inline on
#pragma bool off
#include "sub_unit_internal.h"

extern void TEA_SoundSfxPop(void);
extern s16 TEA_VOICEVOL;
extern void TEA_VoiceFilePlay(char *path, u8 volume, s32 mode);

extern u32 bitTBL[14];
extern u8 ZoidSe[25482];
extern u32 TeaSound[539];
extern char tea_bgmgrp[];
extern char tea_bgmgrp[2];

#pragma force_active on
static s32 aram_block[16];
TeaSfxPush TeaSfxNamePush[10];
s32 TeaVoiceFlag[64];
s32 TeaVoiceId[64];
s32 TeaVoiceFId[64];
s32 ADPthread[196];
s32 ADPThreadStack[1024];
u8 TeaVoiceNum;
u8 TeaSoundSfxLoadNum;
s32 TeaSeqPlayFlag __attribute__((aligned(32))) ;
s32 TeaSeqId;
static const char lit_1887[12] = "audio/se/se";
static const char lit_1900[18] = "SE Restore %d=%s\n";
#ifdef ZOIDS_PORT64
/* VS III DOL TeaSound at 0x801410f0 (70 entries, 0x2c bytes each). */
extern const TeaSoundEnt vs3_TeaSound[] = {
    {10,1,"bgm001"}, {10,1,"bgm001"}, {11,2,"bgm002"}, {12,3,"bgm003"},
    {13,4,"bgm004"}, {14,5,"bgm005"}, {15,6,"bgm006"}, {19,10,"bgm007"},
    {16,7,"bgm008"}, {17,8,"bgm009"}, {18,9,"bgm00a"}, {20,11,"bgm00b"},
    {21,12,"bgm00c"}, {22,13,"bgm00d"}, {23,14,"bgm00e"}, {29,20,"bgm00f"},
    {30,21,"bgm010"}, {27,18,"bgm026"}, {31,22,"bgm012"}, {32,23,"bgm013"},
    {33,24,"bgm014"}, {34,25,"bgm015"}, {35,26,"bgm016"}, {39,30,"bgm017"},
    {40,31,"bgm018"}, {36,27,"bgm019"}, {37,28,"bgm01a"}, {38,29,"bgm01b"},
    {24,15,"bgm01c"}, {25,16,"bgm01d"}, {41,32,"bgm01e"}, {42,33,"bgm01f"},
    {43,34,"bgm020"}, {26,17,"bgm024"}, {45,36,"bgm022"}, {46,37,"bgm023"},
    {47,38,"bgm028"}, {48,39,"bgm029"}, {49,40,"bgm02a"}, {50,41,"bgm02b"},
    {51,42,"bgm02c"}, {52,43,"bgm02d"}, {58,49,"bgm02e"}, {15,6,"bgm02f"},
    {16,7,"bgm030"}, {17,8,"bgm031"}, {18,9,"bgm032"}, {19,10,"bgm033"},
    {59,50,"bgm050"}, {60,51,"bgm051"}, {65,56,"bgm052"}, {66,57,"bgm053"},
    {67,58,"bgm054"}, {68,59,"bgm055"}, {79,70,"bgm056"}, {61,52,"bgm057"},
    {62,53,"bgm058"}, {69,60,"bgm059"}, {70,61,"bgm060"}, {71,62,"bgm061"},
    {63,54,"bgm062"}, {72,63,"bgm063"}, {73,64,"bgm064"}, {74,65,"bgm065"},
    {75,66,"bgm066"}, {76,67,"bgm067"}, {78,69,"bgm068"}, {64,55,"bgm069"},
    {77,68,"bgm070"}, {10,1,"bgm001"}
};
#endif
#pragma force_active off
s32 TEA_BgmSfxLoad(char *name, u16 id)
{
    s16 result = 0;
    s32 loaded = 0;

    loaded = TeaSoundSfxLoadNum;
    if (TeaSeqPlayFlag == 1) {
        TEA_AudioSeqStop();
        TEA_AudioSeqFree();
        TeaSeqPlayFlag = 0;
    }
    if (loaded == 0) {
        sReadPre();
#ifdef ZOIDS_PORT64
        if (PORT_IS_VS3 && !TEA_SoundSfxLoad((char *)lit_1887, 8))
            return 0;
        if (!PORT_IS_VS3)
#endif
        TEA_SoundSfxLoad((char *)lit_1887, 8);
#ifdef ZOIDS_PORT64
        if (PORT_IS_VS3 && TeaSoundSfxLoadNum == 0)
            return 0;
#endif
        loaded++;
    }
    if (loaded == 1) {
        sReadPre();
        return TEA_SoundSfxLoad(name, (u16)id);
    } else if (loaded > 1) {
        sReadPre();
        TEA_SoundSfxPop();
        sReadPre();
        return TEA_SoundSfxLoad(name, (u16)id);
    }
    TeaSoundSfxLoadNum = loaded;
    return 1;
}
s32 TEA_SoundSfxLoad(char *name, s16 id)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) return TEA_SoundSfxLoad_vs3(name, id);
#endif
    char path[80];

    sReadPre();
    sprintf(path, "%s.sam", name);
    OSReport("sound SFX load [%s] \n", path);
    if (fexist(path) == 0) {
        return 0;
    }
    if (sFileLenAlloc(path) == 0) {
        OSReport("sam  out of memory %s\n", path);
        return 0;
    }
    if (HSD_AudioSFXLoad(name, id) == 1) {
        if (HSD_AudioSFXLoadCheck() == 0) {
            sReadPre();
        }
        strcpy(TeaSfxNamePush[TeaSoundSfxLoadNum].name, name);
        TeaSfxNamePush[TeaSoundSfxLoadNum].id = id;
        TeaSfxNamePush[TeaSoundSfxLoadNum].flag = 1;
        TeaSoundSfxLoadNum++;
        TeaSfxNamePush[TeaSoundSfxLoadNum].flag = 0;
        OSReport("SE Load Num=%d fn=%s\n", TeaSoundSfxLoadNum, path);
    }
    return 1;
}
#undef lit_1917
#define lit_1917 "%s.sam"
#undef lit_1918
#define lit_1918 "sound SFX load [%s] \n"
#undef lit_1919
#define lit_1919 "sam  out of memory %s\n"
#undef lit_1920
#define lit_1920 "SE Load Num=%d fn=%s\n"
#pragma force_active on
static const char lit_1924[32] = "SE UnLoaded POP POP POP now=%d ";
static const char lit_1925[10] = " pop OFF\n";
#pragma force_active off
s32 TEA_SeOnF(u16 id, f32 vol_in, f32 pan_in)
{
    s32 i = 0;
    u8 pan;
    u8 vol;
    u32 voice;

    if (id == -1) {
        return -1;
    }
    TEA_SePanVol(vol_in, pan_in, &pan, &vol);
    voice = HSD_AudioSFXStart(id, vol, pan);
    if (voice == 0xFFFFFFFF) {
        TEA_VoiceNumChk();
        return -1;
    }
    TEA_VoiceNumChk();
    for (i = 0; i < 64; i++) {
        if (TeaVoiceFlag[i] == 0) {
            TeaVoiceId[i] = voice;
            TeaVoiceFlag[i] = 1;
            TeaVoiceNum++;
            return voice;
        }
    }
    return -1;
}
u8 TEA_VoiceNumChk(void)
{
    s32 i = 0;
    s32 count = 0;
    s32 id;
    u32 result;

    for (i = 0; i < 64; i++) {
        if (TeaVoiceFlag[i] != 0) {
            id = TeaVoiceId[i];
            result = sndFXCheck(id);
            if (result == 0xFFFFFFFF) {
                TeaVoiceId[i] = id;
                TeaVoiceFlag[i] = 0;
            } else {
                count++;
            }
        }
    }
    TeaVoiceNum = count;
    return count;
}
void TEA_VoiceOn(u8 character, s16 voice)
{
    char path[80];
    sReadPre();
#ifdef ZOIDS_PORT64
    sprintf(path, PORT_IS_VS3 ? "voice/%03d/%03d_%02d.adp" : "voice/%02d/V%02d_%02d.adp", character, character, voice);
#else
    sprintf(path, "voice/%02d/V%02d_%02d.adp", character, character, voice);
#endif
    if (fexist(path))
        TEA_VoiceFilePlay(path, TEA_VOICEVOL, 0);
    OSReport("voice [%s] start \n", path);
}
#undef lit_2160
#define lit_2160 "voice/%02d/V%02d_%02d.adp"
#undef lit_2161
#define lit_2161 "voice [%s] start \n"
#ifdef ZOIDS_PORT64
/* TeaSound is TeaSoundEnt[49] written as big-endian words (the u16 pair, then the name):
   rewrite it in host order once, before the first read */
void TeaSoundToHost(void)
{
    static s32 done;
    u32 i, k;
    if (done)
        return;
    done = 1;
    for (i = 0; i + 11 <= sizeof(TeaSound) / sizeof(TeaSound[0]); i += 11) {
        u32 w = TeaSound[i];
        ((u16 *)&TeaSound[i])[0] = (u16)(w >> 16);
        ((u16 *)&TeaSound[i])[1] = (u16)w;
        for (k = 1; k < 11; k++)
            TeaSound[i + k] = __builtin_bswap32(TeaSound[i + k]);
    }
}
#define TEA_BGM_BL_COUNT ((int)(sizeof(TeaSound) / sizeof(TeaSound[0]) / 11))
#define TEA_BGM_VS3_COUNT ((int)(sizeof(vs3_TeaSound) / sizeof(vs3_TeaSound[0])))
/* The BL campaign owns the tracks its table covers, but the VS III shell keeps asking
   for VS III tracks above that, and those still name VS III files. */
const TeaSoundEnt *tea_bgm_table_for(int no, const char **label)
{
    if (PORT_IS_BL_CAMPAIGN) {
        if (no >= 0 && no < TEA_BGM_BL_COUNT) {
            if (label)
                *label = "BL";
            return (const TeaSoundEnt *)TeaSound;
        }
        if (label)
            *label = "VS III";
        if (no >= 0 && no < TEA_BGM_VS3_COUNT)
            return vs3_TeaSound;
        return (const TeaSoundEnt *)0;
    }
    if (PORT_IS_VS3) {
        if (label)
            *label = "VS III";
        if (no >= 0 && no < TEA_BGM_VS3_COUNT)
            return vs3_TeaSound;
        return (const TeaSoundEnt *)0;
    }
    if (label)
        *label = "BL";
    return (const TeaSoundEnt *)TeaSound;
}
/* Table and campaign that produced TEA_BGMNO; changing either must reload the file. */
static const TeaSoundEnt *tea_bgm_current_table;
static int tea_bgm_current_bl;
#endif
void TeaBgm(s16 no)
{
    char path[80];
    s32 flag = 1;
    TeaSoundEnt *sound = (TeaSoundEnt *)TeaSound;
#ifdef ZOIDS_PORT64
    TeaSoundToHost();
    if (no != -1) {
        const char *label = "BL";
        sound = (TeaSoundEnt *)tea_bgm_table_for(no, &label);
        if (!sound) {
            OSReport("invalid %s BGM %d\n", label, no);
            return;
        }
    }
#endif

    if (no == -1) {
        TEA_AudioSeqStop();
        TEA_AudioSeqFree();
        TEA_BGMNO = -1;
        TeaSeqPlayFlag = 0;
        return;
    }
    if (TEA_BGMNO == no) {
#ifdef ZOIDS_PORT64
        if (tea_bgm_current_table == sound && tea_bgm_current_bl == PORT_IS_BL_CAMPAIGN &&
            TeaSeqPlayFlag == 1)
#endif
            return;
#ifdef ZOIDS_PORT64
        if (tea_bgm_current_table == sound && tea_bgm_current_bl == PORT_IS_BL_CAMPAIGN &&
            TeaSeqPlayFlag != 1)
            OSReport("SEQ Restart stale BGM %d: sequence stopped\n", no);
#endif
    }
    if (TEA_BGMNO != -1) {
        TEA_AudioSeqStop();
        OSReport("SEQ StopSeq \n");
        TEA_AudioSeqFree();
        OSReport("SEQ Free \n");
        TeaSeqPlayFlag = 0;
    }
    TEA_BGMNO = no;
#ifdef ZOIDS_PORT64
    tea_bgm_current_table = sound;
    tea_bgm_current_bl = PORT_IS_BL_CAMPAIGN;
#endif
    sprintf(path, "audio/bgm/%s.son", sound[no].name);
    OSReport("SEQ Play FileChk %s \n", path);
    sReadPre();
    if (fexist(path) == 0) {
        TEA_AudioSeqStop();
        TEA_AudioSeqFree();
        TEA_BGMNO = -1;
        TeaSeqPlayFlag = 0;
        return;
    }
    sReadPre();
    sprintf(path, "audio/bgm/%s", sound[no].name);
    if (TEA_BgmSfxLoad(path, sound[no].a) == 0) {
        OSReport("%s error \n", path);
        return;
    }
    OSReport("SEQ LoadSfxOk \n");
    sReadPre();
    sprintf(path, "audio/bgm/%s.son", sound[no].name);
    TEA_SeqPlay(sound[no].a, sound[no].b, path);
    OSReport("SEQ PlayOk %s \n", path);
    no = no;
    flag = 0;
}
#undef lit_2181
#define lit_2181 "SEQ StopSeq \n"
#undef lit_2182
#define lit_2182 "SEQ Free \n"
#undef lit_2183
#define lit_2183 "audio/bgm/%s.son"
#undef lit_2184
#define lit_2184 "SEQ Play FileChk %s \n"
#undef lit_2185
#define lit_2185 "audio/bgm/%s"
#undef lit_2186
#define lit_2186 "%s error \n"
#undef lit_2187
#define lit_2187 "SEQ LoadSfxOk \n"
#undef lit_2188
#define lit_2188 "SEQ PlayOk %s \n"
void TEA_SeqPlay(u16 a, u16 b, char *name)
{
    u16 c = 300;
    u32 seq;

    if (TeaSeqPlayFlag == 1) {
        OSReport("SEQ STOP %s\n", name);
        TEA_AudioSeqStop();
        TEA_AudioSeqFree();
        TeaSeqPlayFlag = 0;
    }
    if (name == (char *)0) {
        TEA_BGMNO = -1;
        return;
    }
    if (*name == 0) {
        TEA_BGMNO = -1;
        return;
    }
    sReadPre();
    seq = HSD_AudioSeqPlay(a, b, name, 0);
    OSReport("SEQ PLAY OK VOLSET(%d)  %d\n", TEA_BGMVOL, seq);
    if (seq == 0xFFFFFFFF) {
        TEA_BGMNO = -1;
        TeaSeqPlayFlag = 0;
        return;
    }
    while (HSD_AudioSeqPlayCheck() == 1) {
        sReadPre();
    }
    seq = HSD_AudioSeqPlayGetSeqId();
    OSReport("AUDIO -----%d \n", seq);
    TeaSeqPlayFlag = 1;
    TeaSeqId = seq;
    /* seqStartPlay initializes scene BGM to silence under the audio lock. */
#ifdef ZOIDS_PORT64
    TEA_AudioSeqVolume(TEA_BGMVOL, port_menu_scene_active() ? 2000 : 0, 0);
#else
    TEA_AudioSeqVolume(TEA_BGMVOL, 0, 0);
#endif
    OSReport("SEQ PLAY %s\n", name);
}
#undef lit_2202
#define lit_2202 "SEQ STOP %s\n"
#undef lit_2203
#define lit_2203 "SEQ PLAY OK VOLSET(%d)  %d\n"
#undef lit_2204
#define lit_2204 "AUDIO -----%d \n"
#undef lit_2205
#define lit_2205 "SEQ PLAY %s\n"
#pragma force_active on
static const char lit_2222[33] = " DVD NoSeek Start %s=%d len=%d \n";
static const char lit_2234[14] = " DVD NOW =%d\n";
static const char lit_2235[14] = " DVD END =%d\n";
static const char lit_2239[22] = "ADP:\x83X\x83\x8c\x83" "b\x83h\x8d\xec\x90\xac\x95s\x89\xc2\n";
static const char lit_2264[16] = " DVD CANCEL %d\n";
static const char lit_2265[10] = "voice %d ";
static const f64 lit_2019[1] = { 4503601774854144.0 };
static const f32 lit_2042[1] = { 0.0f };
static const f64 lit_2043[1] = { 0.5 };
static const f64 lit_2044[1] = { 3.0 };
static const f32 lit_2045[1] = { 500.0f };
static const f32 lit_2046[1] = { 1.0f };
static const f32 lit_2047[1] = { 64.0f };
static const f32 lit_2048[1] = { 5.0f };
static const char lit_2049[4] = "C\xf7\x80";
static const f32 lit_2050[1] = { 127.0f };
#pragma force_active off
#pragma readonly_strings off
}
