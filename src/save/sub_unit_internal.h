#ifndef ZOIDS_SUB_UNIT_INTERNAL_H
#define ZOIDS_SUB_UNIT_INTERNAL_H

/* Private declarations for the sub_unit.cpp split; include inside C linkage. */
#include "types.h"
#include "game_save.h"
#include "../../port/src/port_main_menu.h"
#include "card_status.h"
#include "shadow.h"
#include "video.h"
#include "lobj.h"
#include "angle.h"

extern s32 sndFXCheck(s32 id);
extern void OSReport(const char *fmt, ...);
extern void TEA_mcMsgNoChkSlot(s32 slot, s32 msg);
#include "os_time.h"
#ifdef ZOIDS_PORT64
/* port64: which game the engine runs picks the voice-file naming scheme (VS3 vs Battle Legends) */
#include "../../port/src/port_game.h"
#include "gx_geometry.h"
#endif
#ifdef ZOIDS_PORT64
#define OS_BUS_CLOCK __OSBusClock
#else
#define OS_BUS_CLOCK (*(u32 *)0x800000F8)
#endif
extern u32 __OSBusClock;
extern s32 CARDFormat(s32 chan);
extern s32 TEA_mcError(s32 slot, s32 err);
#ifdef ZOIDS_PORT64
/* port64: the definition's parameter order (floats and integers use separate registers
   on PowerPC, so this prototype worked there); the macro keeps the calls below as they are */
extern void TEA_SePanVol(s8 *pan, u8 *vol, f32 a, f32 b);
#define TEA_SePanVol(a, b, pan, vol) TEA_SePanVol((s8 *)(pan), vol, a, b)
#else
extern void TEA_SePanVol(f32 a, f32 b, u8 *pan, u8 *vol);
#endif
extern u32 HSD_AudioSFXStart(u16 effect, u8 volume, u8 pan);
typedef struct TeaSfxPush {
    char name[80];
    s16 id;
    s32 flag;
} TeaSfxPush;
extern s32 sReadPre(void);
extern s32 TEA_mcFileStatus(s32 slot, s32 fileNo);
extern int printf(const char *fmt, ...);
extern int puts(const char *s);
extern int sprintf(char *s, const char *fmt, ...);
extern char *strcpy(char *d, const char *s);
extern s32 CARDGetMemSize(s32 chan, s16 *size);
extern s32 fexist(char *name);
extern s32 sFileLenAlloc(char *name);
extern s32 HSD_AudioSFXLoad(char *name, s16 id);
extern s32 HSD_AudioSFXLoadCheck(void);
extern u32 HSD_AudioSeqPlay(u16 a, u16 b, char *name, void *c);
extern s32 HSD_AudioSeqPlayCheck(void);
extern u32 HSD_AudioSeqPlayGetSeqId(void);
extern void TEA_AudioSeqStop(void);
extern void TEA_AudioSeqFree(void);
extern void TEA_AudioSeqVolume(u8 vol, s32 a, s32 b);
extern s16 TEA_BGMVOL;
extern s16 TEA_BGMNO;
typedef struct TeaSoundEnt {
    u16 a;
    u16 b;
    char name[40];
} TeaSoundEnt;
extern s32 TEA_BgmSfxLoad(char *name, u16 id);
extern void TEA_SeqPlay(u16 a, u16 b, char *name);
extern void usbbufRead(void *dst, s32 off, s32 size);
extern void *memcpy(void *d, const void *s, u32 n);
extern s32 TEA_mcChkSlotEx(s32 slot);
typedef struct PadLite {
    u8 pad[0x5d];
    s8 pressed_a;
} PadLite;
extern PadLite *sPad1;
extern s32 menudispyesnopoint;
extern s32 menudispyesnoflag;
extern void clrYesNoMsg(void);
extern char *GetMenuMsgAdr(s32 id);
extern void menuYesNoSetStr(char *a, char *b);
extern s32 menuYesNo(s32 point, char *a, char *b);
extern void sPadAll(void);
extern void menu_sDispStartYesNo(void);
extern s32 TEA_mcChkSlot(s32 slot);
extern s32 TEA_mcFormat(s32 slot);
extern void SeRet(void);
extern s32 TEA_mcChkSlotNoChk(s32 slot);
extern s32 TEA_mcMountNoChk(s32 slot);
extern s32 TEA_mcUnMount(s32 slot);
extern s32 hiocontrol;
extern s32 usbForce;
extern void TEA_usbmccControlChk(u8 code);
extern void TEA_mcResult(s32 err);
extern char menusaveloadcommentname[];
extern char menusaveloadfilename[];
extern char *MC_FILENAME_MSG;
extern s32 TEA_mcFileCreat0(s32 slot, char *name, s32 size);
extern s32 TEA_mcFileMakeSystemIcon(s32 slot);
extern s32 TEA_mcFileWriteGather(s32 slot, void *buf, s32 len, s32 arg);
extern s32 TEA_mcFileClose(void);
extern GameSaveRecord IveSaveFlag;
extern void LoadIconC8(u8 *area, CARDStat *stat);
extern void ZeroMemory(void *p, s32 n);
extern void MemCpy(void *d, void *s, s32 n);
extern void TEA_mcCardEject(s32 chan, s32 result);
extern s32 TEA_mcChkSlotVs(s32 slot);
extern s32 TEA_mcChkSector(s32 slot);
extern void TEA_mcMsg(s32 slot, s32 msg);
extern s32 TEA_mcFileExist(s32 slot, char *name);
extern s32 CARDMount(s32 chan, void *work, void (*cb)(s32, s32));
extern s32 TEA_mcBadEncFormatEnc(s32 slot);
extern s32 TEA_mcSetEnc(s32 slot);
extern s32 CARDDelete(s32 chan, const char *name);
extern GameSaveRecord IveSave[9];
extern s32 menu_SlotOn[];
typedef struct TObjLite {
    u8 pad[P64SZ(0x58, 0x68)];
    void **tex;
    void **tlut;
} TObjLite;
typedef struct IconObj {
    u8 pad[P64SZ(0x3c, 0x58)];
    void *obj;
} IconObj;
extern IconObj *menu_saveloadiconp;
extern TObjLite *searchTObj(void *obj);

s32 TEA_mcChkSlotZoid(s32 slot);
s32 TEA_mcMount(s32 slot);
s32 TEA_mcMountNoFormat(s32 slot);
s32 TEA_mcMountNoChk(s32 slot);
s32 TEA_mcMountNoChkError(s32 slot);
s32 TEA_mcBadEncFormatEnc(s32 slot);
s32 TEA_mcError(s32 slot, s32 err);
s32 TEA_mcFormat(s32 slot);
s32 TEA_mcFileStatus(s32 slot, s32 fileNo);
s32 TEA_mcFileWrite(s32 slot, void *buf, s32 len);
s32 TEA_mcFileOpen(s32 slot, char *name);
s32 TEA_mcFileMake(s32 slot, s32 arg2, void *src, s32 size);
s32 TEA_mcFileMakeSystemIcon(s32 slot);
s32 TEA_mcFileWriteGather(s32 slot, void *buf, s32 len, s32 cnt);
s32 TEA_mcFileReadGather(s32 slot, s32 cnt, void *dst);
s32 TEA_mcSaveFile0(s32 slot, s32 fno, s32 idx);
s32 TEA_mcFileCreat0(s32 slot, char *name, s32 size);
s32 TEA_mcFileOldFileChk(s32 slot, s32 fileNo);
void TEA_usbmccControlChk(u8 code);
s32 TEA_SoundSfxLoad(char *name, s16 id);
s32 TEA_SeOnF(u16 id, f32 vol_in, f32 pan_in);
u8 TEA_VoiceNumChk(void);
void TeaBgm(s16 no);
void TEA_SeqPlay(u16 a, u16 b, char *name);
typedef struct ShadowCamera {
    u8 reserved_000[P64SZ(0x214, 0x228)]; /* CameraState2.eye */
    Vec3 eye;
    u8 reserved_220[P64SZ(0x260 - 0x220, 0x278 - 0x234)]; /* CameraState2.yaw */
    f32 yaw;
} ShadowCamera;

typedef struct StageShadow {
    s16 x;
    s16 y;
    s16 z;
    u8 reserved_06[0x11 - 0x06];
    s8 absolute;
} StageShadow;

extern ShadowCamera *camTmp;
extern StageShadow Stg;
extern f32 sinf(f32 angle);
extern f32 cosf(f32 angle);
extern "C++" { namespace sub_shadow_detail {
extern const char lit_380[9];
extern const char lit_381[7];
} }
using sub_shadow_detail::lit_380;
using sub_shadow_detail::lit_381;
#pragma dont_inline off
static inline void *HSD_ShadowGetUserData(HSD_Shadow *shadow)
{
    shadow ? (void)0 : __assert(lit_380, 128, lit_381);
    return shadow->user_data;
}

static inline void HSD_ShadowSetIntensity(HSD_Shadow *shadow, u8 intensity)
{
    shadow ? (void)0 : __assert(lit_380, 102, lit_381);
    shadow->intensity = intensity;
}

#pragma dont_inline on


#ifdef ENABLE_DEBUG_MENU
void shadowRendering_hd_dbg(HSD_Shadow *shadow, s32 index);
#endif

#ifdef ZOIDS_PORT64
void shadowRendering_vs3(HSD_Shadow *shadow, s32 index);
void shadowSetZoid(void *shadow, s32 index);
#endif

extern s32 CardWorkArea[10240];
extern s32 CardWorkArea2[10240];
extern CARDStat MemCardStatInfo;
extern s32 MemcardNowSlot;
extern s32 MemCardError;
extern s32 MemCardOn[2];
extern s32 MemCardFreeDir;
extern s32 MemCardFreeSize;
extern s32 MemCardLength;
extern u32 MemCardSectorSize;
extern s32 MemCardStatus[2];
extern const char lit_856[1];

extern u8 MemCardAdr[24582];
extern CARDFileInfo MemCardFileInfo;
extern u8 MemCardSaveArea0[90112];
extern s32 ZoidFileBroken;
extern s32 MemCardFileFnNo;

#ifdef ZOIDS_PORT64
void LoadIconC8_vs3(u8 *area, CARDStat *stat);
s32 TEA_mcFileMake_vs3(s32 slot, s32 arg2, void *src, s32 size);
s32 TEA_mcFileMakeSystemIcon_vs3(s32 slot);
s32 TEA_mcFileReadGather_vs3(s32 slot, s32 cnt, void *dst);
s32 TEA_mcLoadFile0_vs3(s32 slot, s32 sector, s32 record);
s32 TEA_mcFileOldFileChk_vs3(s32 slot, s32 fileNo);
#endif
extern "C++" { namespace sub_card_detail { extern const char lit_975[18]; } }
using sub_card_detail::lit_975;

#ifdef PORT_GAME_API
int port_save_should_skip(void);
#endif

#ifdef ZOIDS_PORT64
extern TeaSfxPush TeaSfxNamePush[10];
extern u8 TeaSoundSfxLoadNum;
s32 TEA_SoundSfxLoad_vs3(char *name, s16 id);
#endif

#endif
