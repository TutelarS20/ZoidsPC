#include "../../port/src/port_menu_scope.h"
extern "C" {
#pragma readonly_strings on
#pragma dont_inline on
#pragma bool off
#include "types.h"
#ifdef ZOIDS_PORT64
#include "../../port/src/localization.h"
#endif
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
#include "../../port/src/net_zoids_campaign.h"
#include "../zoid/zoid_vs3.h"
#endif
#include "ttl_main_internal.h"

extern void *binB2(void *pack, s32 index, s32 *size);
extern void *LoadArc2B(void *data, s32 size, char *name);
extern CameraState sCamera;
extern CameraState *menucam;
extern s32 TXT_Menu_size;
extern void sReadPre(void);
extern s32 VolSe, VolBgm, VolVoice, rumble, VsTime, VsMode, VsBpLimit;
extern s32 aNumTBL, aNumTBL2;
extern void HSD_CObjSetFov(HSD_CObj *cobj, f32 fov);
void ttlMenuPurgeParts(void);
void ttlMenuPurgeBack(void);
void ttlMenuPurgeDetail(void);
s32 TEA_defstatusload(void);
s32 GetVsBpLimitTBL(void);
extern s32 dtMain[16];
extern s16 flag_AllHavePartsListold;
extern void *flPicture;
extern char flPictureF[200];
extern s32 flPictureT;
extern f32 lookCam[3];
extern void *menu_bg1p;
extern void *menu_saveloadiconp; /* port64: a pointer (sub_unit.cpp) */
extern s32 menusaveloadSlotButtonanm[3];
extern f32 shininess;
extern s32 Tea_bulletdat[2489];
extern s16 Tea_effectdat[1781];
#ifdef ZOIDS_PORT64
extern const u32 TXT_Menu_vs3[1178];   /* VS III's TXT_Menu offsets (port/game/vs3_data.c) */
#endif
#include "../../port/game/ttl_main_port_boot_internal.h"
#include "../../port/game/ttl_main_garage_world_internal.h"
#include "../../port/game/ttl_main_garage_portraits_internal.h"
s32 menuSE_FLAG_L = 0; /* VS III: cleared by the title menu, read by its SE code */
s32 menuSE_FLAG_R = 0;
s32 VsBpLimit = 0; /* VS III: VS battle BP limit setting (0..2), read by GetVsBpLimitTBL */
#pragma force_active on
s32 dtMain[16];
s32 aNumTBL = 0;
s32 aNumTBL2 = 0;
void *menu_bg1p = 0;
#ifdef ZOIDS_PORT64
void *menu_zoidp[300];
void *menu_personp[120];
static void *vs3_packIconP;
static void *vs3_packIconZ;
#else
void *menu_zoidp[150];
void *menu_personp[71];
#endif
GameZoidEntry GameZoid[16];
GameSaveRecord IveSave[9];
GameSaveRecord IveSaveFlag;
GameSaveRecord IveSaveFlagBak;
ZoidDataEntry Tea_zoiddat[300]; /* sized for VS III; BL's files fill less */
PartDataEntry Tea_partsdat[451];
s32 Tea_bulletdat[2489];
PersonDataEntry Tea_persondat[121];
s16 Tea_effectdat[1781];
u8 TXT_Menu_dat[16560]; /* sized for VS III (its TXT_Menu.BIN is 16559 bytes) */
void *menudemo[4];
u8 menuZoidMountPointDsip[28];
s16 menuwepdispmount[28];
char menudispyesnostr1[180];
char menudispyesnostr2[180];
SaveLoadWindow menudispslwindow[3];
char menusaveloadfilename[30];
char menudispwinstr[400];
s16 menutitleguide[8];
TitleAnim menutitleanm[20];
s16 menuSLPos[5];
s32 menu_SlotDataOn[5];
s32 menusaveloadSlotButtonanm[3];
char menusaveloadcommentname[68];
u8 menufarmanm[20];
u8 menumodeanm[20];
u8 menufarmanmold[20];
ButtonAnim menubackanm[20];
s16 menufarmmh[20];
s16 menufarmmn[20];
s16 menufarmst[20];
s16 menufarmsl[20];
s16 menufarmcl[20];
s16 menusetst[20];
s16 menusetsl[20];
s16 menusetmh[20];
ButtonAnim menusetbtanm[12];
s16 menusetcl[20];
s16 menusetmn[20];
f32 lookCam[3];
u8 menufarmjfl[20];
f32 menu_zoideyecam[3];
char flPictureF[200];
char menuyesnoshopmsg[80];
char menudemoselstr1[80];
char menudemoselstr2[80];
u8 Tea_demomsg[4400];
s16 menudemocha[6];
s16 Tea_demomenu[11];
s32 voiceSn2[20];
u32 TXT_Menu[1178] = {
    0x00000000, 0x00000015, 0x00000032, 0x0000004A, 0x00000067, 0x000000EF, 0x00000177, 0x00000189, 
    0x000001A5, 0x000001BD, 0x000001D4, 0x00000202, 0x00000206, 0x0000028E, 0x00000316, 0x0000031A, 
    0x0000031E, 0x00000322, 0x00000326, 0x0000032A, 0x0000032E, 0x00000332, 0x00000336, 0x0000033A, 
    0x0000033E, 0x00000342, 0x0000036C, 0x00000396, 0x000003C0, 0x000003EA, 0x00000414, 0x0000043E, 
    0x00000442, 0x0000046C, 0x00000470, 0x00000474, 0x00000478, 0x0000047C, 0x00000480, 0x00000484, 
    0x00000488, 0x0000048C, 0x00000514, 0x00000518, 0x0000051C, 0x00000520, 0x00000524, 0x00000528, 
    0x0000052C, 0x00000530, 0x000005D8, 0x00000680, 0x00000728, 0x000007D0, 0x00000878, 0x00000920, 
    0x000009C8, 0x000009CC, 0x00000A4A, 0x00000AC8, 0x00000B46, 0x00000BC4, 0x00000C42, 0x00000CC0, 
    0x00000D3E, 0x00000DBC, 0x00000E3A, 0x00000EB8, 0x00000EBC, 0x00000F3A, 0x00000FB8, 0x00001036, 
    0x0000103A, 0x000010C2, 0x0000114A, 0x000011D2, 0x0000125A, 0x000012E2, 0x0000136A, 0x000013F2, 
    0x0000147A, 0x00001502, 0x00001506, 0x0000150A, 0x0000150E, 0x00001596, 0x0000161E, 0x000016A6, 
    0x0000172E, 0x000017AC, 0x000017B0, 0x000017B4, 0x000017B8, 0x000017BC, 0x000017C0, 0x000017C4, 
    0x000017C8, 0x000017CC, 0x000017D0, 0x000017D4, 0x000017D8, 0x00001860, 0x000018E8, 0x00001970, 
    0x000019F8, 0x00001A80, 0x00001B08, 0x00001B90, 0x00001C18, 0x00001CA0, 0x00001D28, 0x00001DA6, 
    0x00001E24, 0x00001EA2, 0x00001F2A, 0x00001F3F, 0x00001F54, 0x00001F6F, 0x00001F74, 0x00001F79, 
    0x00001F7E, 0x00001F83, 0x00001F88, 0x00001F8D, 0x00001F92, 0x00001F97, 0x00001F9C, 0x00001FA1, 
    0x00001FA6, 0x00001FAB, 0x00001FB0, 0x00001FB5, 0x00001FBA, 0x00001FBF, 0x00001FC4, 0x00001FC9, 
    0x00001FCE, 0x00001FD3, 0x00001FD8, 0x00001FDD, 0x00001FE2, 0x00001FE7, 0x00001FEC, 0x00001FF1, 
    0x00001FF6, 0x00001FFB, 0x00002000, 0x00002005, 0x0000200A, 0x0000200F, 0x00002014, 0x00002019, 
    0x0000201E, 0x00002023, 0x00002028, 0x0000202D, 0x00002032, 0x00002037, 0x0000203C, 0x00002041, 
    0x00002046, 0x0000204B, 0x00002050, 0x00002055, 0x0000205A, 0x0000205F, 0x00002064, 0x00002069, 
    0x0000206E, 0x00002073, 0x00002078, 0x0000207D, 0x00002082, 0x00002087, 0x0000208C, 0x00002091, 
    0x00002096, 0x0000209B, 0x000020A0, 0x000020A5, 0x000020AA, 0x000020AF, 0x000020B4, 0x000020B9, 
    0x000020BE, 0x000020C3, 0x000020C8, 0x000020CD, 0x000020D2, 0x000020D7, 0x000020DC, 0x000020E1, 
    0x000020E6, 0x000020EB, 0x000020F0, 0x000020F5, 0x000020FA, 0x000020FF, 0x00002104, 0x00002109, 
    0x0000210E, 0x00002113, 0x00002118, 0x0000211D, 0x00002122, 0x00002127, 0x0000212C, 0x00002131, 
    0x00002136, 0x0000213B, 0x00002140, 0x00002145, 0x0000214A, 0x0000214F, 0x00002154, 0x00002159, 
    0x0000215E, 0x00002163, 0x00002168, 0x0000216D, 0x00002172, 0x00002177, 0x0000217C, 0x00002181, 
    0x00002186, 0x0000218B, 0x00002190, 0x00002195, 0x0000219A, 0x0000219F, 0x000021A4, 0x000021A9, 
    0x000021AE, 0x000021B3, 0x000021B8, 0x000021BD, 0x000021C2, 0x000021C7, 0x000021CC, 0x000021D1, 
    0x000021D6, 0x000021DB, 0x000021E0, 0x000021E5, 0x000021EA, 0x000021EF, 0x000021F4, 0x000021F9, 
    0x000021FE, 0x00002203, 0x00002208, 0x0000220D, 0x00002212, 0x00002217, 0x0000221C, 0x00002221, 
    0x00002226, 0x0000222B, 0x00002230, 0x00002235, 0x0000223A, 0x0000223F, 0x00002244, 0x00002249, 
    0x0000224E, 0x00002253, 0x00002258, 0x0000225D, 0x00002262, 0x00002267, 0x0000226C, 0x00002271, 
    0x00002276, 0x0000227B, 0x00002280, 0x00002285, 0x0000228A, 0x0000228F, 0x00002294, 0x00002299, 
    0x0000229E, 0x000022A3, 0x000022A8, 0x000022AD, 0x000022B2, 0x000022B7, 0x000022BC, 0x000022C1, 
    0x000022C6, 0x000022CB, 0x000022D0, 0x000022D5, 0x000022DA, 0x000022DF, 0x000022E4, 0x000022E9, 
    0x000022EE, 0x000022F3, 0x000022F8, 0x000022FD, 0x00002302, 0x00002307, 0x0000230C, 0x00002311, 
    0x00002316, 0x0000231B, 0x00002320, 0x00002325, 0x0000232A, 0x0000232F, 0x00002334, 0x00002339, 
    0x0000233E, 0x00002343, 0x00002348, 0x0000234D, 0x00002352, 0x00002357, 0x0000235C, 0x00002361, 
    0x00002366, 0x0000236B, 0x00002370, 0x00002375, 0x0000237A, 0x0000237F, 0x00002384, 0x00002389, 
    0x0000238E, 0x00002393, 0x00002398, 0x0000239D, 0x000023A2, 0x000023A7, 0x000023AC, 0x000023B1, 
    0x000023B6, 0x000023BB, 0x000023C0, 0x000023C5, 0x000023CA, 0x000023CF, 0x000023D4, 0x000023D9, 
    0x000023DE, 0x000023E3, 0x000023E8, 0x000023ED, 0x000023F2, 0x000023F7, 0x000023FC, 0x00002401, 
    0x00002406, 0x0000240B, 0x00002410, 0x00002415, 0x0000241A, 0x0000241F, 0x00002424, 0x00002429, 
    0x0000242E, 0x00002433, 0x00002438, 0x0000243D, 0x00002442, 0x00002447, 0x0000244C, 0x00002451, 
    0x00002456, 0x0000245B, 0x00002460, 0x00002465, 0x0000246A, 0x0000246F, 0x00002474, 0x00002479, 
    0x0000247E, 0x00002483, 0x00002488, 0x0000248D, 0x00002492, 0x00002497, 0x0000249C, 0x000024A1, 
    0x000024A6, 0x000024AB, 0x000024B0, 0x000024B5, 0x000024BA, 0x000024BF, 0x000024C4, 0x000024C9, 
    0x000024CE, 0x000024D3, 0x000024D8, 0x000024DD, 0x000024E2, 0x000024E7, 0x000024EC, 0x000024F1, 
    0x000024F6, 0x000024FB, 0x00002500, 0x00002505, 0x0000250A, 0x0000250F, 0x00002514, 0x00002519, 
    0x0000251E, 0x00002523, 0x00002528, 0x0000252D, 0x00002532, 0x00002537, 0x0000253C, 0x00002541, 
    0x00002546, 0x0000254B, 0x00002550, 0x00002555, 0x0000255A, 0x0000255F, 0x00002564, 0x00002569, 
    0x0000256E, 0x00002573, 0x00002578, 0x0000257D, 0x00002582, 0x00002587, 0x0000258C, 0x00002591, 
    0x00002596, 0x0000259B, 0x000025A0, 0x000025A5, 0x000025AA, 0x000025AF, 0x000025B4, 0x000025B9, 
    0x000025BE, 0x000025C3, 0x000025C8, 0x000025CD, 0x000025D2, 0x000025D7, 0x000025DC, 0x000025E1, 
    0x000025E6, 0x000025EB, 0x000025F0, 0x000025F5, 0x000025FA, 0x000025FF, 0x00002604, 0x00002609, 
    0x0000260E, 0x00002613, 0x00002618, 0x0000261D, 0x00002622, 0x00002627, 0x0000262C, 0x00002631, 
    0x00002636, 0x0000263B, 0x00002640, 0x00002645, 0x0000264A, 0x0000264F, 0x00002654, 0x00002659, 
    0x0000265E, 0x00002663, 0x00002668, 0x0000266D, 0x00002672, 0x00002677, 0x0000267C, 0x00002681, 
    0x00002686, 0x0000268B, 0x00002690, 0x00002695, 0x0000269A, 0x0000269F, 0x000026A4, 0x000026A9, 
    0x000026AE, 0x000026B3, 0x000026B8, 0x000026BD, 0x000026C2, 0x000026C7, 0x000026CC, 0x000026D1, 
    0x000026D6, 0x000026DB, 0x000026E0, 0x000026E5, 0x000026EA, 0x000026EF, 0x000026F4, 0x000026F9, 
    0x000026FE, 0x00002703, 0x00002708, 0x0000270D, 0x00002712, 0x00002717, 0x0000271C, 0x00002721, 
    0x00002726, 0x0000272B, 0x00002730, 0x00002735, 0x0000273A, 0x0000273F, 0x00002744, 0x00002749, 
    0x0000274E, 0x00002753, 0x00002758, 0x0000275D, 0x00002762, 0x00002767, 0x0000276C, 0x00002771, 
    0x00002776, 0x0000277B, 0x00002780, 0x00002785, 0x0000278A, 0x0000278F, 0x00002794, 0x00002799, 
    0x0000279E, 0x000027A3, 0x000027A8, 0x000027AD, 0x000027B2, 0x000027B7, 0x000027BC, 0x000027C1, 
    0x000027C6, 0x000027CB, 0x000027D0, 0x000027D5, 0x000027DA, 0x000027DF, 0x000027E4, 0x000027E9, 
    0x000027EE, 0x000027F3, 0x000027F8, 0x000027FD, 0x00002802, 0x00002807, 0x0000280C, 0x00002811, 
    0x00002816, 0x0000281B, 0x00002820, 0x00002825, 0x0000282A, 0x0000282F, 0x00002834, 0x00002839, 
    0x0000283E, 0x00002843, 0x00002848, 0x0000284D, 0x00002852, 0x00002857, 0x0000285C, 0x00002861, 
    0x00002866, 0x0000286B, 0x00002870, 0x00002875, 0x0000287A, 0x0000287F, 0x00002884, 0x00002889, 
    0x0000288E, 0x00002893, 0x00002898, 0x0000289D, 0x000028A2, 0x000028A7, 0x000028AC, 0x000028B1, 
    0x000028B6, 0x000028BB, 0x000028C0, 0x000028C5, 0x000028CA, 0x000028CF, 0x000028D4, 0x000028D9, 
    0x000028DE, 0x000028E3, 0x000028E8, 0x000028ED, 0x000028F2, 0x000028F7, 0x000028FC, 0x00002901, 
    0x00002906, 0x0000290B, 0x00002910, 0x00002915, 0x0000291A, 0x0000291F, 0x00002924, 0x00002929, 
    0x0000292E, 0x00002933, 0x00002938, 0x0000293D, 0x00002942, 0x00002947, 0x0000294C, 0x00002951, 
    0x00002956, 0x0000295B, 0x00002960, 0x00002965, 0x0000296A, 0x0000296F, 0x00002974, 0x00002979, 
    0x0000297E, 0x00002983, 0x00002988, 0x0000298D, 0x00002992, 0x00002997, 0x0000299C, 0x000029A1, 
    0x000029A6, 0x000029AB, 0x000029B0, 0x000029B5, 0x000029BA, 0x000029BF, 0x000029C4, 0x000029C9, 
    0x000029CE, 0x000029D3, 0x000029D8, 0x000029DD, 0x000029E2, 0x000029E7, 0x000029EC, 0x000029F1, 
    0x000029F6, 0x000029FB, 0x00002A00, 0x00002A05, 0x00002A0A, 0x00002A0F, 0x00002A14, 0x00002A19, 
    0x00002A1E, 0x00002A23, 0x00002A28, 0x00002A2D, 0x00002A32, 0x00002A37, 0x00002A3C, 0x00002A41, 
    0x00002A46, 0x00002A4B, 0x00002A50, 0x00002A55, 0x00002A5A, 0x00002A5F, 0x00002A64, 0x00002A69, 
    0x00002A6E, 0x00002A73, 0x00002A78, 0x00002A7D, 0x00002A82, 0x00002A87, 0x00002A8C, 0x00002A91, 
    0x00002A96, 0x00002A9B, 0x00002AA0, 0x00002AA5, 0x00002AAA, 0x00002AAF, 0x00002AB4, 0x00002AB9, 
    0x00002ABE, 0x00002AC3, 0x00002AC8, 0x00002ACD, 0x00002AD2, 0x00002AD7, 0x00002ADC, 0x00002AE1, 
    0x00002AE6, 0x00002AEB, 0x00002AF0, 0x00002AF5, 0x00002AFA, 0x00002AFF, 0x00002B04, 0x00002B09, 
    0x00002B0E, 0x00002B13, 0x00002B18, 0x00002B1D, 0x00002B22, 0x00002B27, 0x00002B2C, 0x00002B31, 
    0x00002B36, 0x00002B3B, 0x00002B40, 0x00002B45, 0x00002B4A, 0x00002B4F, 0x00002B54, 0x00002B59, 
    0x00002B5E, 0x00002B63, 0x00002B68, 0x00002B6D, 0x00002B72, 0x00002B77, 0x00002B7C, 0x00002B81, 
    0x00002B86, 0x00002B8B, 0x00002B90, 0x00002B95, 0x00002B9A, 0x00002B9F, 0x00002BA4, 0x00002BA9, 
    0x00002BAE, 0x00002BB3, 0x00002BB8, 0x00002BBD, 0x00002BC2, 0x00002BC7, 0x00002BCC, 0x00002BD1, 
    0x00002BD6, 0x00002BDB, 0x00002BE0, 0x00002BE5, 0x00002BEA, 0x00002BEF, 0x00002BF4, 0x00002BF9, 
    0x00002BFE, 0x00002C03, 0x00002C08, 0x00002C0D, 0x00002C12, 0x00002C17, 0x00002C1C, 0x00002C21, 
    0x00002C26, 0x00002C2B, 0x00002C30, 0x00002C35, 0x00002C3A, 0x00002C3F, 0x00002C44, 0x00002C49, 
    0x00002C4E, 0x00002C53, 0x00002C58, 0x00002C5D, 0x00002C62, 0x00002C67, 0x00002C6C, 0x00002C71, 
    0x00002C76, 0x00002C7B, 0x00002C80, 0x00002C85, 0x00002C8A, 0x00002C8F, 0x00002C94, 0x00002C99, 
    0x00002C9E, 0x00002CA3, 0x00002CA8, 0x00002CAD, 0x00002CB2, 0x00002CB7, 0x00002CBC, 0x00002CC1, 
    0x00002CC6, 0x00002CCB, 0x00002CD0, 0x00002CD5, 0x00002CDA, 0x00002CDF, 0x00002CE4, 0x00002CE9, 
    0x00002CEE, 0x00002CF3, 0x00002CF8, 0x00002CFD, 0x00002D02, 0x00002D07, 0x00002D0C, 0x00002D11, 
    0x00002D16, 0x00002D1B, 0x00002D20, 0x00002D25, 0x00002D2A, 0x00002D2F, 0x00002D34, 0x00002D39, 
    0x00002D3E, 0x00002D43, 0x00002D48, 0x00002D4D, 0x00002D52, 0x00002D57, 0x00002D5C, 0x00002D61, 
    0x00002D66, 0x00002D6B, 0x00002D70, 0x00002D75, 0x00002D7A, 0x00002D7F, 0x00002D84, 0x00002D89, 
    0x00002D8E, 0x00002D93, 0x00002D98, 0x00002D9D, 0x00002DA2, 0x00002DA7, 0x00002DAC, 0x00002DB1, 
    0x00002DB6, 0x00002DBB, 0x00002DC0, 0x00002DC5, 0x00002DCA, 0x00002DCF, 0x00002DD4, 0x00002DD9, 
    0x00002DDE, 0x00002DE3, 0x00002DE8, 0x00002DED, 0x00002DF2, 0x00002DF7, 0x00002DFC, 0x00002E01, 
    0x00002E06, 0x00002E0B, 0x00002E10, 0x00002E15, 0x00002E1A, 0x00002E1F, 0x00002E24, 0x00002E29, 
    0x00002E2E, 0x00002E33, 0x00002E38, 0x00002E3D, 0x00002E42, 0x00002E47, 0x00002E4C, 0x00002E51, 
    0x00002E56, 0x00002E5B, 0x00002E60, 0x00002E65, 0x00002E6A, 0x00002E6F, 0x00002E74, 0x00002E79, 
    0x00002E7E, 0x00002E83, 0x00002E88, 0x00002E8D, 0x00002E92, 0x00002E97, 0x00002E9C, 0x00002EA1, 
    0x00002EA6, 0x00002EAB, 0x00002EB0, 0x00002EB5, 0x00002EBA, 0x00002EBF, 0x00002EC4, 0x00002EC9, 
    0x00002ECE, 0x00002ED3, 0x00002ED8, 0x00002EDD, 0x00002EE2, 0x00002EE7, 0x00002EEC, 0x00002EF1, 
    0x00002EF6, 0x00002EFB, 0x00002F00, 0x00002F05, 0x00002F0A, 0x00002F0F, 0x00002F14, 0x00002F19, 
    0x00002F1E, 0x00002F23, 0x00002F28, 0x00002F2D, 0x00002F32, 0x00002F37, 0x00002F3C, 0x00002F41, 
    0x00002F46, 0x00002F4B, 0x00002F50, 0x00002F55, 0x00002F5A, 0x00002F5F, 0x00002F64, 0x00002F69, 
    0x00002F6E, 0x00002F73, 0x00002F78, 0x00002F7D, 0x00002F82, 0x00002F87, 0x00002F8C, 0x00002F91, 
    0x00002F96, 0x00002F9B, 0x00002FA0, 0x00002FA5, 0x00002FAA, 0x00002FAF, 0x00002FB4, 0x00002FB9, 
    0x00002FBE, 0x00002FC3, 0x00002FC8, 0x00002FCD, 0x00002FD2, 0x00002FD7, 0x00002FDC, 0x00002FE1, 
    0x00002FE6, 0x00002FEB, 0x00002FF0, 0x00002FF5, 0x00002FFA, 0x00002FFF, 0x00003004, 0x00003009, 
    0x0000300E, 0x00003013, 0x00003018, 0x0000301D, 0x00003022, 0x00003027, 0x0000302C, 0x00003031, 
    0x00003036, 0x0000303B, 0x00003040, 0x00003045, 0x0000304A, 0x0000304F, 0x00003054, 0x00003059, 
    0x0000305E, 0x00003063, 0x00003068, 0x0000306D, 0x00003072, 0x00003077, 0x0000307C, 0x00003081, 
    0x00003086, 0x0000308B, 0x00003090, 0x00003095, 0x0000309A, 0x0000309F, 0x000030A4, 0x000030A9, 
    0x000030AE, 0x000030B4, 0x000030BA, 0x000030C0, 0x000030C6, 0x000030CC, 0x000030D2, 0x000030D8, 
    0x000030DE, 0x000030E4, 0x000030EA, 0x000030F0, 0x000030F6, 0x000030FC, 0x00003102, 0x00003108, 
    0x0000310E, 0x00003114, 0x0000311A, 0x00003120, 0x00003126, 0x0000312C, 0x00003132, 0x00003138, 
    0x0000313E, 0x00003144, 0x0000314A, 0x00003150, 0x00003156, 0x0000315C, 0x00003162, 0x00003168, 
    0x0000316E, 0x00003174, 0x0000317A, 0x00003180, 0x00003186, 0x0000318C, 0x00003192, 0x00003198, 
    0x0000319E, 0x000031A4, 0x000031AA, 0x000031B0, 0x000031B6, 0x000031BC, 0x000031C2, 0x000031C8, 
    0x000031CE, 0x000031D4, 0x000031DA, 0x000031E0, 0x000031E6, 0x000031EC, 0x000031F2, 0x000031F8, 
    0x000031FE, 0x00003204, 0x0000320A, 0x00003210, 0x00003216, 0x0000321C, 0x00003222, 0x00003228, 
    0x0000322E, 0x00003234, 0x0000323A, 0x00003240, 0x00003246, 0x0000324C, 0x00003252, 0x00003258, 
    0x0000325E, 0x00003264, 0x0000326A, 0x00003270, 0x00003276, 0x0000327C, 0x00003282, 0x0000330A, 
    0x00003392, 0x0000341A, 0x00003420, 0x00003426, 0x0000342C, 0x00003432, 0x00003438, 0x0000343E, 
    0x00003444, 0x0000344A, 0x00003450, 0x00003456, 0x0000345C, 0x00003462, 0x00003468, 0x0000346E, 
    0x00003474, 0x0000347A, 0x00003480, 0x00003486, 0x0000348C, 0x00003492, 0x00003498, 0x0000349E, 
    0x000034A4, 0x000034AA, 0x000034B0, 0x000034B6, 0x000034BC, 0x000034C2, 0x000034C8, 0x000034CE, 
    0x000034D4, 0x000034DA, 0x000034E0, 0x000034E6, 0x000034EC, 0x000034F2, 0x000034F8, 0x000034FE, 
    0x00003504, 0x0000350A, 0x00003510, 0x00003516, 0x0000351C, 0x00003522, 0x00003528, 0x0000352E, 
    0x00003534, 0x0000353A, 0x00003540, 0x00003546, 0x0000354C, 0x00003552, 0x000035DA, 0x00003662, 
    0x000036EA, 0x000036F0, 0x00003778, 0x00003800, 0x00003806, 0x0000380C, 0x00003812, 0x0000389A, 
    0x00003922, 0x000039AA, 0x000039B0, 0x000039B6, 0x00003A3E, 0x00003AC6, 0x00003B4E, 0x00003B54, 
    0x00003BDC, 0x00003C64, 0x00003C6A, 0x00003C70, 0x00003C76, 0x00003C7C, 0x00003C82, 0x00003C88, 
    0x00003C8E, 0x00003C94, 0x00003C9A, 0x00003CA0, 0x00003CA6, 0x00003CAC, 0x00003CB2, 0x00003CB8, 
    0x00003CBE, 0x00003CC4, 0x00003CCA, 0x00003CD0, 0x00003CD6, 0x00003CDC, 0x00003CE2, 0x00003CE8, 
    0x00003CEE, 0x00003CEE, 
};
BatMapEntry menu_BatMapData[37] = {
    65, 1670, 1, 8, 22, 28, 11, 28, 
    82, 1670, 1, 8, 22, 28, 11, 28, 
    72, 1670, 1, 8, 22, 28, 11, 28, 
    83, 1667, 2, 1, 9, 14, 10, 14, 
    0, 1667, 2, 1, 9, 14, 10, 14, 
    75, 1667, 2, 1, 9, 14, 10, 14, 
    84, 1675, 3, 12, 1, 25, 7, 25, 
    85, 1675, 3, 12, 1, 25, 7, 25, 
    10, 1675, 3, 12, 1, 25, 7, 25, 
    2, 1683, 4, 2, 16, 8, 17, 1, 
    18, 1683, 4, 2, 16, 8, 17, 1, 
    6, 1683, 4, 2, 16, 8, 17, 1, 
    86, 1679, 5, 9, 21, 20, 19, 18, 
    87, 1679, 5, 9, 21, 20, 19, 18, 
    88, 1679, 5, 9, 21, 20, 19, 18, 
    89, 1665, 6, 10, 0, 10, 2, 9, 
    1, 1665, 6, 10, 0, 10, 2, 9, 
    76, 1665, 6, 10, 0, 10, 2, 9, 
    66, 1669, 7, 5, 40, 22, -1, -1, 
    17, 1669, 7, 5, 40, 22, -1, -1, 
    54, 1669, 7, 5, 40, 22, -1, -1, 
    78, 1666, 8, 12, 3, 31, 8, 24, 
    22, 1666, 8, 12, 3, 31, 8, 24, 
    11, 1666, 8, 12, 3, 31, 8, 24, 
    90, 1678, 9, 17, 27, 13, 28, 32, 
    91, 1678, 9, 17, 27, 13, 28, 32, 
    92, 1678, 9, 17, 27, 13, 28, 32, 
    53, 1674, 10, 3, 4, 5, 14, 19, 
    93, 1674, 10, 3, 4, 5, 14, 19, 
    23, 1674, 10, 3, 4, 5, 14, 19, 
    73, 1688, 11, 4, 31, 7, 33, 17, 
    94, 1688, 11, 4, 31, 7, 33, 17, 
    95, 1688, 11, 4, 31, 7, 33, 17, 
    96, 1684, 12, 11, 26, 21, -1, -1, 
    97, 1684, 12, 11, 26, 21, -1, -1, 
    98, 1684, 12, 11, 26, 21, -1, -1, 
    99, 1669, 12, 2, 40, 22, -1, -1, 
};
BatMapEntry menu_MisMapData[60] = {
    65, 1683, 1, 19, 16, 28, 17, 1, 
    83, 1670, 2, 11, 19, 28, 11, 28, 
    84, 1675, 3, 3, 24, 33, 25, 4, 
    2, 1665, 4, 6, 0, 10, 2, 1, 
    86, 1676, 5, 7, 22, 28, -1, -1, 
    89, 1666, 6, 7, 3, 0, 5, 14, 
    66, 1683, 7, 8, 16, 8, 23, 2, 
    78, 1692, 8, 8, 22, 33, 18, 15, 
    90, 1667, 9, 9, 5, 14, 17, 14, 
    53, 1691, 10, 9, 37, 32, 38, 15, 
    65, 1683, 11, 2, 16, 28, 17, 1, 
    83, 1670, 12, 17, 19, 28, 11, 28, 
    84, 1675, 13, 10, 24, 33, 25, 4, 
    2, 1665, 14, 14, 0, 10, 2, 1, 
    86, 1676, 15, 15, 22, 28, -1, -1, 
    89, 1666, 16, 8, 3, 0, 5, 14, 
    66, 1683, 17, 9, 16, 8, 23, 2, 
    78, 1692, 18, 9, 22, 33, 18, 15, 
    90, 1667, 19, 9, 5, 14, 17, 14, 
    53, 1691, 20, 14, 37, 32, 38, 15, 
    65, 1683, 21, 12, 16, 28, 17, 1, 
    83, 1670, 22, 2, 19, 28, 11, 28, 
    84, 1675, 23, 4, 24, 33, 25, 4, 
    2, 1665, 24, 9, 0, 10, 2, 1, 
    86, 1676, 25, 5, 22, 28, -1, -1, 
    89, 1666, 26, 14, 3, 0, 5, 14, 
    66, 1683, 27, 18, 16, 8, 23, 2, 
    78, 1692, 28, 13, 22, 33, 18, 15, 
    90, 1667, 29, 13, 5, 14, 17, 14, 
    53, 1691, 30, 5, 37, 32, 38, 15, 
    65, 1683, 31, 14, 16, 28, 17, 1, 
    83, 1670, 32, 14, 19, 28, 11, 28, 
    84, 1675, 33, 15, 24, 33, 25, 4, 
    2, 1665, 34, 1, 0, 10, 2, 1, 
    86, 1676, 35, 6, 22, 28, -1, -1, 
    89, 1666, 36, 9, 3, 0, 5, 14, 
    99, 1669, 37, 9, 40, 22, -1, -1, 
    89, 1666, 38, 0, 3, 0, 5, 14, 
    89, 1666, 39, 0, 3, 0, 5, 14, 
    89, 1666, 40, 9, 3, 0, 5, 14, 
    89, 1666, 41, 0, 3, 0, 5, 14, 
    89, 1666, 42, 0, 3, 0, 5, 14, 
    89, 1666, 43, 9, 3, 0, 5, 14, 
    89, 1666, 44, 7, 3, 0, 5, 14, 
    89, 1666, 45, 7, 3, 0, 5, 14, 
    89, 1666, 46, 7, 3, 0, 5, 14, 
    89, 1666, 47, 7, 3, 0, 5, 14, 
    89, 1666, 48, 8, 3, 0, 5, 14, 
    89, 1666, 49, 9, 3, 0, 5, 14, 
    89, 1666, 50, 0, 3, 0, 5, 14, 
    89, 1666, 51, 9, 3, 0, 5, 14, 
    89, 1666, 52, 0, 3, 0, 5, 14, 
    89, 1666, 53, 0, 3, 0, 5, 14, 
    89, 1666, 54, 0, 3, 0, 5, 14, 
    89, 1666, 55, 0, 3, 0, 5, 14, 
    89, 1666, 56, 0, 3, 0, 5, 14, 
    89, 1666, 57, 0, 3, 0, 5, 14, 
    89, 1666, 58, 0, 3, 0, 5, 14, 
    89, 1666, 59, 0, 3, 0, 5, 14, 
    99, 1669, 60, 0, 40, 22, -1, -1, 
};
u8 menufarmjno[12] = {
    0, 2, 2, 2, 2, 2, 2, 2, 
    8, 8, 0xFF, 0xFF, 
};
u8 menufarmano[12] = {
    0, 0, 1, 2, 3, 4, 5, 6, 
    0, 1, 0xFF, 0xFF, 
};
f32 menubackcampos[3] = {
    0.0f, 0.0f, 0.0f, 
};
f32 menubackcambak[3] = {
    0.0f, 0.0f, 0.0f, 
};
f32 menubackintpos[3] = {
    0.0f, 0.0f, 0.0f, 
};
f32 menubackintbak[3] = {
    0.0f, 0.0f, 0.0f, 
};
s16 custmVs[32] = {
    0, 2, 9, 12, 18, 23, 34, 44, 
    52, 59, 63, 65, 68, 74, 77, 86, 
    94, 102, 125, 128, -1, -1, -1, -1, 
    -1, -1, -1, -1, -1, -1, -1, -1, 
};
s16 humanVs[60] = {
    0, 1, 2, 16, 17, 23, 60, 61, 
    -1, -1, -1, -1, -1, -1, -1, -1, 
    -1, -1, -1, -1, -1, -1, -1, -1, 
    -1, -1, -1, -1, -1, -1, -1, -1, 
    -1, -1, -1, -1, -1, -1, -1, -1, 
    -1, -1, -1, -1, -1, -1, -1, -1, 
    -1, -1, -1, -1, -1, -1, -1, -1, 
    -1, -1, -1, -1, 
};
s16 custmFist[32] = {
    0, 2, 9, 12, 18, 23, 34, 44, 
    52, 59, 63, 65, 68, 74, 77, 86, 
    94, 102, 125, 128, -1, -1, -1, -1, 
    -1, -1, -1, -1, -1, -1, -1, -1, 
};
s16 humanFist[60] = {
    0, 1, 2, 16, 17, 23, 60, 61, 
    -1, -1, -1, -1, -1, -1, -1, -1, 
    -1, -1, -1, -1, -1, -1, -1, -1, 
    -1, -1, -1, -1, -1, -1, -1, -1, 
    -1, -1, -1, -1, -1, -1, -1, -1, 
    -1, -1, -1, -1, -1, -1, -1, -1, 
    -1, -1, -1, -1, -1, -1, -1, -1, 
    -1, -1, -1, -1, 
};
#ifdef ZOIDS_PORT64
/* port64: the GameCube addresses of the stage-number strings, resolved via zoidR.elf */
const char *stagename_mis[73] = {
    "01", "02", "03", "000", "04A", "000", "05", "06", "07", "08",
    "09", "10", "11", "000", "04B", "000", "000", "000", "000", "01",
    "02", "03", "000", "16B", "000", "000", "000", "000", "000", "000",
    "12A", "13A", "14A", "15A", "000", "16A", "000", "000", "000", "000",
    "12B", "13B", "14B", "15B", "000", "05", "06", "07", "08", "09",
    "10", "11", "000", "000", "04A", "000", "12A", "13A", "14A", "15A",
    "000", "16A", "000", "000", "04B", "000", "12B", "13B", "14B", "15B",
    "000", "16B", "",
};
#else
u32 stagename_mis[73] = {
    0x802F3654, 0x802F3658, 0x802F365C, 0x802F3660, 0x802F3664, 0x802F3660, 0x802F3668, 0x802F366C, 
    0x802F3670, 0x802F3674, 0x802F3678, 0x802F367C, 0x802F3680, 0x802F3660, 0x802F3684, 0x802F3660, 
    0x802F3660, 0x802F3660, 0x802F3660, 0x802F3654, 0x802F3658, 0x802F365C, 0x802F3660, 0x802F3688, 
    0x802F3660, 0x802F3660, 0x802F3660, 0x802F3660, 0x802F3660, 0x802F3660, 0x802F368C, 0x802F3690, 
    0x802F3694, 0x802F3698, 0x802F3660, 0x802F369C, 0x802F3660, 0x802F3660, 0x802F3660, 0x802F3660, 
    0x802F36A0, 0x802F36A4, 0x802F36A8, 0x802F36AC, 0x802F3660, 0x802F3668, 0x802F366C, 0x802F3670, 
    0x802F3674, 0x802F3678, 0x802F367C, 0x802F3680, 0x802F3660, 0x802F3660, 0x802F3664, 0x802F3660, 
    0x802F368C, 0x802F3690, 0x802F3694, 0x802F3698, 0x802F3660, 0x802F369C, 0x802F3660, 0x802F3660, 
    0x802F3684, 0x802F3660, 0x802F36A0, 0x802F36A4, 0x802F36A8, 0x802F36AC, 0x802F3660, 0x802F3688, 
    0x802F35C8,
};
#endif
#pragma force_active off
void TeaMenuBGM(s16 setno)
{
    s16 readsize = 0;
    s16 bgm = 0;

    if (setno == -1) {
        bgm = -1;
    } else {
        readsize = sReadLenPtr("menu/bgm.dat", &bgm, setno * 2, 2);
        if (bgm < 0)
            bgm = -1;
        if (bgm > 100)
            bgm = -1;
    }
    printf("TEA Menu BGM PLAY %d setno=%d readsize=%d\n", bgm, setno, readsize);
    TeaBgm(bgm);
}
#undef lit_379
#define lit_379 "menu/bgm.dat"
#undef lit_380
#define lit_380 "TEA Menu BGM PLAY %d setno=%d readsize=%d\n"
#ifdef ZOIDS_PORT64
static const struct ZoidBannerOverride {
    s32 slot, fallback;
    const char *path;
} vs3_banner_overrides[] = {
    {197, 47, "menu/picture/sz048_bl.dat"},
    {198, 68, "menu/picture/sz069_bl.dat"},
};

static const ZoidBannerOverride *bannerOverride(s32 slot)
{
    for (const auto &icon : vs3_banner_overrides)
        if (icon.slot == slot)
            return &icon;
    return nullptr;
}
#endif

#ifdef ZOIDS_PORT64
#include "../../port/src/mod/mod_api.h"
// Alias only missing icons. The archive and its relocated pointers have one owner.
static bool variant_banner[300];
static void bind_variant_banners()
{
    for (int i = 0; port_vs_variant_id(i) >= 0; ++i) {
        const int slot = port_vs_variant_id(i);
        const int base = port_vs_base_id(slot);
        if (!menu_zoidp[slot] && menu_zoidp[base]) {
            menu_zoidp[slot] = menu_zoidp[base];
            variant_banner[slot] = true;
        }
    }
}
#endif

static void purgeZoidBanners(void)
{
    s16 i;
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) {
        for (int slot = 0; slot < 300; ++slot) {
            if (variant_banner[slot]) menu_zoidp[slot] = NULL;
            variant_banner[slot] = false;
        }
        // Borrowed banners belong to their original VS III slots.
        for (const auto &icon : vs3_banner_overrides)
            if (menu_zoidp[icon.slot] == menu_zoidp[icon.fallback])
                menu_zoidp[icon.slot] = NULL;
    }
#endif
    for (i = 0; i <
#ifdef ZOIDS_PORT64
         (PORT_IS_VS3 ? 300 : 150)
#else
         150
#endif
         ; i++) {
        if (menu_zoidp[i] != NULL) {
            PurgeArc2(menu_zoidp[i]);
            menu_zoidp[i] = NULL;
        }
    }
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) {
        free(vs3_packIconZ);
        vs3_packIconZ = NULL;
    }
#endif
}

void ttlMenuAllPurge(void)
{
    s16 i = 0;
    s16 j = 0;

    ZoidPurge((ZoidState *)&((ZoidStateV2 *)Zoid)[1]);
    ZoidPurge(&Zoid[0]);
    purgeZoidBanners();
    for (i = 0; i <
#ifdef ZOIDS_PORT64
         (PORT_IS_VS3 ? 120 : 71)
#else
         71
#endif
         ; i++) {
        if (menu_personp[i] != NULL) {
            PurgeArc2(menu_personp[i]);
            menu_personp[i] = NULL;
        }
    }
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) {
        free(vs3_packIconP);
        vs3_packIconP = NULL;
    }
#endif
    if (menu_detail1p != NULL) {
        PurgeArc2(menu_detail1p);
        menu_detail1p = NULL;
    }
    if (menu_back1p != NULL) {
        PurgeArc2(menu_back1p);
        menu_back1p = NULL;
    }
    if (menu1p != NULL) {
        PurgeArc2(menu1p);
        menu1p = NULL;
    }
    HSD_VIWaitXFBFlush();
    HSD_VIWaitXFBFlush();
    HSD_VIWaitXFBFlush();
}
void ttlMenuAllPurgeMission(void)
{
    s16 i = 0;
    s16 j = 0;

    ZoidPurge((ZoidState *)&((ZoidStateV2 *)Zoid)[1]);
    ZoidPurge(&Zoid[0]);
    purgeZoidBanners();
    for (i = 0; i <
#ifdef ZOIDS_PORT64
         (PORT_IS_VS3 ? 120 : 71)
#else
         71
#endif
         ; i++) {
        if (menu_personp[i] != NULL) {
            PurgeArc2(menu_personp[i]);
            menu_personp[i] = NULL;
        }
    }
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) {
        free(vs3_packIconP);
        vs3_packIconP = NULL;
    }
#endif
    if (menu_back1p != NULL) {
        PurgeArc2(menu_back1p);
        menu_back1p = NULL;
    }
    HSD_VIWaitXFBFlush();
    HSD_VIWaitXFBFlush();
    HSD_VIWaitXFBFlush();
}

void ttlMenuLoadYesNo(void) {}
void ttlMenuPurgeParts(void)
{
    if (menu1p != NULL) {
        PurgeArc2(menu1p);
        menu1p = NULL;
    }
    HSD_VIWaitXFBFlush();
    HSD_VIWaitXFBFlush();
    HSD_VIWaitXFBFlush();
}
void ttlMenuLoadParts(s32 kind)
{
    ttlMenuPurgeParts();
    switch (kind) {
    case 0:
        return;
    case 4:
        menu1p = LoadArc2("menu/battle_menu/farm/farm.dat");
        break;
    case 5:
        menu1p = LoadArc2("menu/battle_menu/battle_entry.dat");
        break;
    case 6:
        menu1p = LoadArc2("menu/title/title.dat");
        break;
    case 7:
        menu1p = LoadArc2("menu/vs_menu/vs_menu.dat");
        break;
    }
}
#undef lit_433
#define lit_433 "menu/battle_menu/farm/farm.dat"
#undef lit_434
#define lit_434 "menu/battle_menu/battle_entry.dat"
#undef lit_435
#define lit_435 "menu/title/title.dat"
#undef lit_436
#define lit_436 "menu/vs_menu/vs_menu.dat"
void ttlMenuPurgeBack(void)
{
#ifdef ZOIDS_PORT64
    g_garage_archive = 0;
#endif
    if (menu_back1p != NULL) {
        PurgeArc2(menu_back1p);
        menu_back1p = NULL;
    }
    HSD_VIWaitXFBFlush();
    HSD_VIWaitXFBFlush();
    HSD_VIWaitXFBFlush();
}
void ttlMenuLoadBack(s32 kind)
{
    ttlMenuPurgeBack();
    switch (kind) {
    case 0:
        return;
    case 3:
        menu_back1p = LoadArc2("menu/vs_menu/bglogo.dat");
        break;
    case 4:
        menu_back1p = LoadArc2("menu/garage/ngarage.dat");
        break;
    case 5:
        menu_back1p = LoadArc2("menu/garage00.dat");
        break;
    case 6:
        if (GameMode.field_2C == 0)
            menu_back1p = LoadArc2("menu/garage/ngarage.dat");
        if (GameMode.field_2C == 1)
            menu_back1p = LoadArc2("menu/garage/kgarage.dat");
        if (GameMode.field_2C == 2)
            menu_back1p = LoadArc2("menu/garage/tgarage.dat");
        break;
#ifdef ZOIDS_PORT64
    case 8:
        if (PORT_IS_VS3) menu_back1p = LoadArc2("menu/title/title_bg.dat");
        break;
    case 9:
        if (PORT_IS_VS3) menu_back1p = LoadArc2("menu/battle_menu/farm/gallery_st.dat");
        break;
#endif
    }
#ifdef ZOIDS_PORT64
    if ((kind == 4 || kind == 6) && menu_back1p) {
        HSD_CObj *camera = static_cast<MenuArchive *>(menu_back1p)->cobj;
        if (camera && HSD_CObjGetProjectionType(camera) == PORT_PROJ_PERSPECTIVE)
            HSD_CObjSetFov(camera, HSD_CObjGetFov(camera) + 6.0f);
        if (PORT_IS_VS3) {
            g_garage_archive = menu_back1p;
            if (!++g_garage_asset_epoch)
                ++g_garage_asset_epoch;
        }
    }
#endif
}
#undef lit_456
#define lit_456 "menu/vs_menu/bglogo.dat"
#undef lit_457
#define lit_457 "menu/garage/ngarage.dat"
#undef lit_458
#define lit_458 "menu/garage00.dat"
#undef lit_459
#define lit_459 "menu/garage/kgarage.dat"
#undef lit_460
#define lit_460 "menu/garage/tgarage.dat"
void ttlMenuLoadDetail(void)
{
    ttlMenuPurgeDetail();
    menu_detail1p = LoadArc2("menu/battle_menu/detail.dat");
}
#undef lit_462
#define lit_462 "menu/battle_menu/detail.dat"
void ttlMenuPurgeDetail(void)
{
    if (menu_detail1p != NULL) {
        PurgeArc2(menu_detail1p);
        menu_detail1p = NULL;
    }
}
void ttlMenuLoadZoid(void)
{
    s16 i = 0;
    s16 j = 0;

    for (i = 1; i < 16; i++)
        GameZoid[i].type = -1;
#ifdef ZOIDS_PORT64
    const GameSaveRecord &garage = zoids_campaign_native_records()[0];
#else
    const GameSaveRecord &garage = IveSave[0];
#endif
    GameZoid[0].type = garage.field_15F4;
    GameZoid[1].type = garage.field_15FA;
    GameZoid[0].field_58 = garage.field_1600;
    GameZoid[1].field_58 = garage.field_1602;
    GameZoid[0].color = garage.zoid_color[garage.zoid_slot];
    if (garage.partner_slot != -1)
        GameZoid[1].color = garage.zoid_color[garage.partner_slot];
    ZoidInitC(&Zoid[0], GameZoid[0].type, GameZoid[0].color);
    if (GameMode.game_type == 2)
        ZoidInitC((ZoidState *)&((ZoidStateV2 *)Zoid)[1], GameZoid[1].type, GameZoid[1].color);
}
void ttlMenuLoadPersonBanner(void)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) {
        if (!vs3_packIconP)
            vs3_packIconP = sReadFileU("menu/pack_iconp.b", 0);
        if (vs3_packIconP) {
            for (s32 n = 0; n < 120; n++) {
                s32 size;
                void *data;
                char name[16];
                if (!menu_personp[n] && (data = binB2(vs3_packIconP, n, &size)) != NULL) {
                    sprintf(name, "sp%03d", n);
                    menu_personp[n] = LoadArc2B(data, size, name);
                }
            }
        }
        return;
    }
#endif
    s16 i = 0;
    s16 j = 0;
    char name[40];

    for (i = 0; i < 71; i++) {
        sprintf(name, "menu/picture/sp%02d.dat", i);
        if (menu_personp[i] == 0) {
            if (fexist(name) == 1)
                menu_personp[i] = LoadArc2(name);
            else
                menu_personp[i] = NULL;
        }
    }
}
#undef lit_488
#define lit_488 "menu/picture/sp%02d.dat"
void ttlMenuLoadZoidBanner(void)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) {
        if (!vs3_packIconZ)
            vs3_packIconZ = sReadFileU("menu/pack_iconz.b", 0);
        if (vs3_packIconZ) {
            for (s32 n = 0; n < 300; n++) {
                s32 size;
                void *data;
                char name[16];
                if (menu_zoidp[n])
                    continue;
                if (const auto *icon = bannerOverride(n)) {
                    if (fexist((char *)icon->path))
                        menu_zoidp[n] = LoadArc2((char *)icon->path);
                    // LoadArc2B relocates pointers in place. Borrow the earlier slot instead
                    // of parsing the same pack entry twice when BL is absent.
                    if (!menu_zoidp[n])
                        menu_zoidp[n] = menu_zoidp[icon->fallback];
                } else if ((data = binB2(vs3_packIconZ, n, &size)) != NULL) {
                    sprintf(name, "sz%03d", n);
                    menu_zoidp[n] = LoadArc2B(data, size, name);
                }
            }
            bind_variant_banners();
        }
        return;
    }
#endif
    s16 i = 0;
    s16 j = 0;
    char name[40];

    for (i = 0; i < 150; i++) {
        sprintf(name, "menu/picture/sz%03d.dat", i);
        if (menu_zoidp[i] == 0) {
            if (fexist(name) == 1) {
                menu_zoidp[i] = LoadArc2(name);
            } else {
                menu_zoidp[i] = NULL;
                menu_zoidp[i] = LoadArc2("menu/picture/sz000.dat");
            }
        }
    }
}
#undef lit_500
#define lit_500 "menu/picture/sz%03d.dat"
#undef lit_501
#define lit_501 "menu/picture/sz000.dat"
#pragma force_active on
static const char lit_529[9] = "GX_CULL\n";
static const char lit_530[10] = "SetZmode\n";
static const char lit_533[11] = "CurCam On\n";
static const char lit_534[12] = "CurCam Off\n";
static const char lit_535[12] = "CurCam End\n";
static const char lit_536[11] = "EndRender\n";
static const char lit_537[27] = "ResetCam.................\n";
#pragma force_active off
void ttlMenuDispParts(HSD_JObj *joint, s32 a, s32 b, s32 c, s32 d)
{
    HSD_JObj *child;

    if (joint != NULL) {
        child = GetChild(joint, a, b, c, d, -1);
        if (child != NULL)
            HSD_JObjDisp(child, 0, 7, 0);
    }
}

void debugmenudraw(void)
{
    HSD_VICopyXFB(0);
    HSD_VISetXFBDrawDone();
    VIWaitForRetrace();
}
s32 TEA_defstatusload(void)
{
    s32 unused = 0;
    void *data;

#ifdef ZOIDS_PORT64
    sReadTable("etc/n_Zoid.dat", Tea_zoiddat, sizeof(Tea_zoiddat));
    vs3_prepare_zoid_catalog();
    const s32 part_bytes = sReadTable("etc/n_Parts.dat", Tea_partsdat, sizeof(Tea_partsdat));
    // GC's zdCalcWeaponS loads an s32 at 0x58. The existing extractor leaves its
    // high half big-endian and swaps only its low half at 0x5A in both BL and
    // VS III data (VS III data verified 00 00 01 00). Normalize once so all
    // consumers in both games read a host-endian s32.
    for (s32 i = 0; i < part_bytes / (s32)sizeof(Tea_partsdat[0]); ++i) {
        u8 *weight = Tea_partsdat[i].field_58;
        const u8 high_msb = weight[0], high_lsb = weight[1];
        weight[0] = weight[2];
        weight[1] = weight[3];
        weight[2] = high_lsb;
        weight[3] = high_msb;
    }
    sReadTable("etc/n_Bullet.dat", Tea_bulletdat, sizeof(Tea_bulletdat));
    const s32 person_bytes = sReadTable("etc/n_Person.dat", Tea_persondat, sizeof(Tea_persondat));
    // n_Person.dat +0x2E (s16 arena selector read by
    // menuZoidBattleSetStage_PersonSelect) is left big-endian by the
    // extractor (person_fields doesn't cover it). Swap it once here.
    for (s32 i = 0; i < person_bytes / (s32)sizeof(Tea_persondat[0]); ++i) {
        u8 *sel = (u8 *)&Tea_persondat[i] + 0x2E;
        const u8 t = sel[0];
        sel[0] = sel[1];
        sel[1] = t;
    }
    sReadTable("etc/n_Effect.dat", Tea_effectdat, sizeof(Tea_effectdat));
    if (PORT_IS_VS3)
        memcpy(TXT_Menu, TXT_Menu_vs3, sizeof(TXT_Menu)); /* VS III's message offsets */
    TXT_Menu_size = sReadTable("etc/TXT_Menu.BIN", TXT_Menu_dat, sizeof(TXT_Menu_dat));
    if (PORT_IS_VS3) port_locale_menu(TXT_Menu, 1178, TXT_Menu_dat, TXT_Menu_size);
#else
    sReadPre();
    data = sReadFileU("etc/n_Zoid.dat", 0);
    memcpy(Tea_zoiddat, data, sizeof(Tea_zoiddat));
    free(data);
    sReadPre();
    data = sReadFileU("etc/n_Parts.dat", 0);
    memcpy(Tea_partsdat, data, sizeof(Tea_partsdat));
    free(data);
    sReadPre();
    data = sReadFileU("etc/n_Bullet.dat", 0);
    memcpy(Tea_bulletdat, data, sizeof(Tea_bulletdat));
    free(data);
    sReadPre();
    data = sReadFileU("etc/n_Person.dat", 0);
    memcpy(Tea_persondat, data, sizeof(Tea_persondat));
    free(data);
    sReadPre();
    data = sReadFileU("etc/n_Effect.dat", 0);
    memcpy(Tea_effectdat, data, sizeof(Tea_effectdat));
    free(data);
    sReadPre();
    data = sReadFileU("etc/TXT_Menu.BIN", 0);
    memcpy(TXT_Menu_dat, data, TXT_Menu_size);
    free(data);
#endif
    return 1;
}
#undef lit_756
#define lit_756 "etc/n_Zoid.dat"
#undef lit_757
#define lit_757 "etc/n_Parts.dat"
#undef lit_758
#define lit_758 "etc/n_Bullet.dat"
#undef lit_759
#define lit_759 "etc/n_Person.dat"
#undef lit_760
#define lit_760 "etc/n_Effect.dat"
#undef lit_761
#define lit_761 "etc/TXT_Menu.BIN"
#pragma force_active on
s32 detZoidCstm = -1;
s32 detZoidPerson = -2;
s32 detPartsn = -1;
s32 detPersonn = -1;
f32 shininess = 16.0f;
CameraState *menucam = (CameraState *)&sCamera;
s32 menuCursor = 1;
s32 menuParticles = 1;
s8 menuZoidBattleStage = -1;
s32 menudispyesnopoint = 1;
s16 flag_VsFarmPlayer1Icon = -1;
s16 flag_VsFarmPlayer2Icon = -1;
#pragma force_active off
#pragma force_active on
s32 detSaveNo;
s32 detZoidn;
void *menu_detail1p;
void *menu_back1p;
void *menu1p;
MenuArchive *menu_yesnop;
HSD_LObj *ttlLight;
u8 menuZoidBattleModeSingleTeam;
s16 menuDetailMode;
void *menu_saveloadp;
void *menu_saveloadbgp;
void *menu_saveloadiconp; /* port64: a pointer (sub_unit.cpp) */
s16 menusaveloadslot;
s32 menusaveloadDataSelect;
s32 menudispyesnoflag;
s32 flag_VsFarmEntryStageBattleExit;
s16 flag_AllHavePartsList;
s16 flag_AllHavePartsListold;
s32 flag_saveok;
s16 menumode;
s32 menuanmend;
s8 menufarmmode;
s32 menuretno;
s8 vsman;
f32 menuzoidry;
s32 menu_StageUpDownFlag;
s32 menuzoidequippartslist;
s8 menuzoidhavepartslist;
s8 menumodeShop;
s16 menuwepdispnum;
s16 menusaveloadmode;
f32 lookCamY;
void *flPicture;
s32 flPictureT;
s16 menudispshophavezoidlist;
void *yokoSeTBL;
s16 menudemop;
s16 menudemoC;
s16 menudemokeywait;
s16 menudemocur;
s32 menudemocharain;
s32 menudemoend;
s32 MenuDemoSkipFlag;
s16 ttl_vs_modeLR;
void *menu1p_map;
s32 stage00;
s32 vsMapMax;
s32 rumbleTm;
s32 VolSe3;
s32 VolBgm3;
s32 VolVoice3;
s32 rumble93;
s32 VsTime3;
s32 VsMode3;
s32 TestVoice;
s32 sbN;
s32 sbT;
s32 sbTO;
s32 sbTA;
s32 crN;
s32 crO;
s32 csO;
s32 csN;
s32 csA;
s32 csAO;
s32 csOld;
}
