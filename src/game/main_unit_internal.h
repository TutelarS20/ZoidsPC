#ifndef ZOIDS_MAIN_UNIT_INTERNAL_H
#define ZOIDS_MAIN_UNIT_INTERNAL_H

/* Private declarations for the main_unit.cpp split; include inside C linkage. */
#include "types.h"
extern "C" s32 port_menu_scene_active(void);
#include "game_save.h"

#include "joint.h"
#include "zoid_collision.h"
#include "model_archive.h"
#ifdef ZOIDS_PORT64
#include "../../port/src/port_game.h"
#include "../../port/src/port_main_menu.h"
#include "../../port/src/port_debug.h"
#include "../../port/include/port_host.h"
#include "../zoid/zoid_vs3.h"
#if defined(ENABLE_DEBUG_MENU) || defined(PORT_GAME_API)
#include "../../port/include/port_debug_menu_bridge.h"
#endif
extern void *sReadFileU(const char *path, s32 mode);
extern void free(void *ptr);
extern char *getenv(const char *name);
extern long strtol(const char *text, char **end, int base);
#endif
typedef struct WeaponMount2 {
    s32 active;
    u8 pad[0x34];
} WeaponMount2;
typedef struct ZoidState {
    u8 pad000[0x20];
    s32 type;
    s32 person;
    u8 pad028[0x30];
    void *joint;
    u8 pad044[0x134];
    s32 health;
    s32 max_health;
    u8 pad154[0x1304];
    s32 weapon_mount;
    u8 pad1300[4];
    s32 selected_weapon_mount;
    u8 pad1308[4];
    WeaponMount2 weapon_mounts[0xA];
    u8 pad153C[0x700];
    f32 position[3];
    u8 pad1B74[0x4C];
    f32 heading;
    u8 pad1BC4[0x68];
    u8 us_pad_1C2C[0xC];
    u8 pad1BC4_us[0x84];
    s32 field_1CB0;
    s32 action;
    u8 pad1CB8[0xAC];
    s32 death_started;
    u8 pad1D68[4];
    s32 field_1D6C;
    u8 pad1D70[4];
    s32 field_1D74;
    s32 rumble_timer;
    u8 pad1D7C[1];
    u8 slot;
    u8 pad1D7E[0x52];
    s32 kills;
    s32 field_1DC8;
    s32 field_1DCC;
    u8 pad1DD0[0x168];
    void *anim_data;
    u8 pad1F30[P64SZ(0x1C, 0x20)];
    s32 field_1F58;
    u8 pad1F5C[P64SZ(0x40, 0x3C)];
} ZoidState;
extern ZoidState Zoid[16];
extern void OSReport(const char *fmt, ...);
extern void *OSGetArenaLo(void);
extern void *OSGetArenaHi(void);
extern u32 OSGetPhysicalMemSize(void);
extern s32 OSCreateHeap(void *lo, void *hi);
extern void *OSInitAlloc(void *lo, void *hi, s32 heaps);
extern void OSSetArenaLo(void *lo);
/* GameMode is shared by both games. VS III's GameMode is the superset: its 0xC and 0x14
   have no BL/port equivalent and map to the two extra s32 at port offsets 0x48 / 0x4C
   (named vs3_mode_c / vs3_mode_14 in the GameModeState view in src/ui/ttl_main.cpp; the
   port reserves 0x50 bytes for GameMode). BL only uses the first 0x48 bytes. */
typedef struct GameMode3 {
    s32 f00;
    s32 game_type;
    s32 f08;
    s32 win;
    s32 f14;
    s32 f18;
    s32 map;
    s32 f24;
    s32 f28;
    s32 f2C;
    s32 f30;
    s32 f34;
    s32 f38;
    s32 f3C;
    s32 f40;
    s32 f44;
    s32 f48;
    s32 f4C;
    s32 vs3_mode_c;
    s32 vs3_mode_14;
} GameMode3;
extern u8 IveSaveFlag[SAVE_REC_SIZE];
extern s32 bitTBL[14];
extern s32 gameTime;
extern s32 suddenDeath(ZoidState *a, ZoidState *b);
typedef struct FixData {
    u32 sum;
    s32 size;
    u8 rest[1];
} FixData;
extern u8 IveSave[9 * SAVE_REC_SIZE];
extern void ZeroMemory(void *p, s32 n);
extern void MemCpy(void *d, void *s, s32 n);
extern void camVoiceOn(s32 chara, s32 vc);
extern void zdVoiceSc(ZoidState *z, s32 no);
extern void ZoidSearchNextTarget(ZoidState *z);
extern u8 *sPad1;
typedef struct F1 {
    f32 v;
} F1;
typedef struct VIX {
    u8 pad[0x48];
    F1 f48;
} VIX;
extern VIX HSD_VIData;
typedef struct FogG3 { u8 pad[0x18]; F1 color; } FogG3;
extern void debugFileUnPurgeList(void);
extern void ascPrologue(void);
extern void ascEpilogue(void);
extern void *CopyJoint2(void *p, s32 n);
extern void ZoidPrologue(void);
extern void GameZoidInit(void);
extern void sWeaponPrologue(void);
extern void sWeaponEpilogue(void);
extern void zDispCursorPrologue(void);
extern void zDispCursorEpilogue(void);
extern void HSD_StateInvalidate(s32 n);
extern void HSD_FogSet(void *fog);
extern void HSD_SetZSortMode(s32 a, s32 b);
extern void HSD_VISetBlack(s32 n);
extern void ttlMain(void);
extern void loadMapInfo(void);
extern s32 HSD_Randi(s32 n);
/* HSD random seed state (src/sdk/random/random.c); written by ZOIDS_DEMO_SEED. */
extern "C" u32 *__hsd_rand_seed_hold;
extern unsigned long strtoul(const char *text, char **end, int base);
extern void *rdMapInfo(s32 a, s32 b);
extern void VIWaitForRetrace(void);
extern void Epilogue(void);
extern void allRank(void);
extern void waitV(s32 n);
extern void resetSkipOp(void);
extern void ZoidEpilogue(void);
extern void jobjUnrefAll(void *p);
extern void sReadPre(void);
extern void chkVS(void);
extern void HSD_AudioStreamStop(s32 n);
extern void HSD_AudioSFXKeyOffAll(void);
extern void TEA_SoundSfxPop(void);
extern void game0(void);
extern void batFlag(void);
extern HSD_JObj *jobjFilter[5];
extern ModelArchive *dspFilter;
extern s32 sCamNN;
extern s32 sCamNN2;
extern FogG3 *fogG;
extern s32 sPadRep;
extern s32 sZoidHG;
extern s32 dspLoadF;
extern u8 TeaSoundSfxLoadNum;
typedef struct MgI3 {
    u8 pad0[0x2aa4];
    s32 kind;
    s32 condition;
    u8 pad2AAC[0x2ad4 - 0x2aac];
    s32 f2AD4;
    u8 pad1[0x307c - 0x2ad8];
    s16 id;
    s16 health;
    s16 kills;
    s16 x;
    s16 z;
    s16 radius;
    s16 type;
    s16 f308A;
    s16 hold_x;
    s16 hold_z;
    s16 hold_radius;
    s8 f3092;
    u8 pad3093;
    u8 vs3_required_count;
    u8 pad3[0x321c - 0x3095];
    s8 f321C;
} MgI3;
extern MgI3 mgI;
extern char *getenv(const char *name);
extern MgI3 *mgP;
extern s32 usrHeap;
extern void TeaBgm(s16 no);
extern s32 SeOn(s32 no);
extern s32 calcRank(s32 v);
extern u32 OSGetResetCode(void);
extern void OSSetSaveRegion(sptr lo, sptr hi);
extern void fixSave(void);
extern sptr fixSt;
extern sptr fixEd;
extern void init_alloc(s32 n);
extern void init_2(void);
extern void sFileInit(void);
extern void configClear(void);
extern void configGet(void);
extern s32 fixGet(void);
extern void HSD_Init(void);
extern void sPadInit(void);
extern void sPadAll(void);
extern s32 sFontInit(void);
extern void debug11(void);
extern void HSD_PadInit(s32 n, void *q, s32 a, void *b);
extern void TEA_SoundInit(void);
extern void TEA_SoundDefLoad(void);
extern void TEA_defstatusload(void);
#ifdef ZOIDS_PORT64
extern void port_boot_portrait_precache(void);
#endif
extern void TEA_mcInit(void);
extern u32 OSGetSoundMode(void);
extern void sndOutputMode(s32 n);
extern void sCameraInit(void);
extern void initPtcl(void);
extern void readPtcl(char *name);
extern void forgetPtcl(void);
extern void TEA_AudioSeqStop(void);
extern void TEA_AudioSeqFree(void);
extern void HSD_GetVersion(s32 *a, s32 *b, s32 *c, s32 *d);
extern u8 GXNtsc480IntDf[0x3c];
extern ModelArchive *menu_saveloadiconp;
extern ModelArchive *menu_yesnop;
extern void mainLoop(void);
extern s32 HSD_SetInitParameter(s32 id, ...);
extern void *memcpy(void *d, const void *s, u32 n);
#include "os_time.h"
typedef struct RM3 {
    u8 b[0x3c];
} RM3;
typedef struct Cam3 {
    u8 pad0[8];
    void *lights;
    void *shadow;
    u8 pad1[0x1B8];
    ZoidState *zoid;
    u8 pad2[0x2C];
    f32 v1f0[3];
    u8 pad3[0xC];
    f32 v208[3];
    f32 v214[3];
    u8 pad4[0x24];
    void *cobj;
    u8 pad5[0xB1];
    s8 f2F9;
    s8 f2FA;
    s8 f2FB;
    u8 pad6[0x29C];
} Cam3;
extern Cam3 sCamera[4];
extern Cam3 *camTmp;
extern void dummyFunc(char *s);
extern void sCameraCtrl(Cam3 *c);
extern void ZoidAI(void);
extern void camOnStart(Cam3 *c);
extern void sCameraON(Cam3 *c);
extern void camOnWin(Cam3 *c);
extern void camOnDie(Cam3 *c);
extern void camOnScope(Cam3 *c);
extern void gameStartZoid(void);
extern s32 isMsgHelp(void);
extern void clearMsgHelpPage(void);
extern s32 isMsgHelpPage(s32 p);
extern void purgeMsgHelp(void);
extern void ZoidLen(void);
extern void ZoidAllAnim(void);
extern void port_scene_motion_tick(void);
extern void port_zoid_pose_restore(struct HSD_JObj *root);
extern int port_zoid_pose_tick(struct HSD_JObj *root, int type);
extern void port_zoid_dump_tick(struct HSD_JObj *root, int type);
extern void ZoidAllMat(void);
extern void ZoidAllMove(void);
extern void grdObjAnim(void);
extern void grdObjTest(void);
extern void sMissileMove(void);
extern void psInterpretParticles(s32 n);
extern void psExecGenerator(s32 n);
extern void ZoidSearchTop(void);
extern void ZoidAllPutXZ(void);
extern void sWeaponAnimAll(void);
extern void ZoidWeaponActLoop(void);
extern void sLsrMove(void);
extern void ZoidZdCoObjBodyAll(void);
extern void ZoidCoObjAll(void);
extern void ZoidZdAll(void);
extern void sWeaponMoveAll(void);
extern void sEffectAnimAll(void);
extern void ZoidAllSmoke(void);
extern void sCameraShadowAll(void);
extern void sDispAnim(void);
extern s32 gameEnd(void);

typedef struct C4 { u8 r, g, b, a; } C4;
typedef struct Ctl3 { u8 pad[0x140]; s32 w[16]; } Ctl3;
typedef struct SkyS { u8 pad[P64SZ(0x30, 0x40)]; void *lights; u8 pad34[P64SZ(0x3c - 0x34, 0x10)]; HSD_JObj *models[1]; } SkyS;
extern SkyS *Sky;
extern s32 VsMode;
extern s32 VsTime;
extern s32 VsTimeTBL[8];
extern s32 sCamNS2;
extern s32 vsyncN;
extern u8 *sPad2;
extern u8 *sPad3;
extern u8 *sPad4;
extern u8 sPad[4][0x88];
extern s16 TEA_SEVOL;
extern void sMissileEpilogue(void);
extern void sEffectEpilogue(void);
extern s32 HSD_Rand(void);
extern s32 sprintf(char *s, const char *fmt, ...);
extern s32 fexistU(char *path, s32 mode);
extern void putErr(char *s);
extern void LoadStageNow(s32 n);
extern void ZoidInitAll(void);
extern void ZoidCalcAll(void);
extern void ZoidVoiceScript(void);
extern void zdSearchPosPoly(ZoidState *z);
extern void zdOnGround(ZoidState *z);
extern void zdCoStartPos(ZoidState *z);
extern void zdWeaponChg(ZoidState *z);
extern void ZoidAmbientSetSkyAll(void);
extern void aiPrologue(s32 n);
extern void aiEpilogue(s32 n);
extern void sCameraPurge(void);
extern void sCameraSetQuat(Cam3 *c, s32 n);
extern s32 ZoidInit(ZoidState *z, s32 id);
extern void sCameraTargetZoid(Cam3 *c, ZoidState *z);
extern void sDispLoadParts(s32 a, s32 b);
extern void sCameraSetHalf2(Cam3 *c, s32 n);
extern void sCameraSetHalf(Cam3 *c, s32 n);
extern void sCameraSetNormal(Cam3 *c);
extern void sCameraSetShadowAll(void);
extern void ZoidSetAnim(ZoidState *z, s32 n);
extern void zdLinierTm(ZoidState *zoid, s32 frames);
extern f32 zdColPosY(f32 *point, u16 *selector);
extern void zdSetXYZ(ZoidState *zoid);
extern void sMakeMatrix(void *joint);
extern void sEffectPrologue(void);
extern void sMissilePrologue(void);
extern void sLsrPrologue(void);
extern void sLsrEpilogue(void);
extern void IntSePrologue(void);
extern void IntSeClear(void);
extern void IntSeClose(void);
extern u32 VIGetRetraceCount(void);
extern void vcStart(void);
extern s32 vcEnd(char *s);
extern s32 gameWin(void);
extern void motWinSet(void);
extern s32 HSD_GetHeap(void);
extern void *OSAllocFromHeap(s32 heap, u32 size);
extern void OSFreeToHeap(s32 heap, void *p);
extern void HSD_Free(void *p);
extern void drawAll(void);
extern void sPutFontAllNn(void);
extern void HSD_VICopyXFB(s32 n);
extern void HSD_VISetXFBDrawDone(void);
extern void sDispPauseProc(void);
extern void setBpTBL(void);
extern s32 putBP(void);
extern void TEA_VoiceOn(s32 a, s32 b);
extern s32 TEA_SeKeyOn(u16 id, u8 vol, u8 a, u32 b);
extern void sMissilePurgeAll(void);
extern void sDispPurgeParts(void);
extern void sWeaponUnMountAll(ZoidState *z);
extern void ZoidPurgeAll(void);
extern void PurgeStageData(void);
extern void psKillAllGenerator(void);
extern void psKillAllParticle(void);
extern s32 gClear(void);

s32 calcEndVsMan(void);
extern s32 bp4pNm[10];
void game1(void);
s32 putBP(void);
void voiceSet(s32 who);
void setBpTBL(void);
void game0(void);
extern s32 aram_block[16];
extern GameMode3 GameMode;
extern s32 vNowTBL[80];
extern s32 bp[12];
extern ModelArchive *dspLoad;
extern s32 normLineDEBUG;
extern s32 ctrlZoid;
extern s32 AreaIn;
extern s32 AreaIn2;
extern s32 sPage;
extern s32 vNow;
extern s32 vNowO;
extern s32 drawTime;
extern s32 drawTimeG;
extern s32 vOn44;
extern FixData *fix;
extern s32 lastGame;
extern uptr usrLO;
extern s32 gametime;
typedef struct BpTm2 { s32 a; s32 b; } BpTm2;
extern BpTm2 bpTm;
extern s32 pause;
extern s32 gameContinueTm;
extern s32 gameEndTm;
extern s32 gameEndF;
extern s32 gameStartTm;
extern s32 gameStartF;
extern s32 winF;
extern s32 grdcH2TBL;
extern s32 grdcD2TBL;
extern s32 grdcPolygon;
extern s32 grdcMat;
extern s32 grdcNormal;
extern s32 grdcVtx;
extern s32 grdcEndZ;
extern s32 grdcEndX;
extern s32 grdcDiffZ;
extern s32 grdcDiffX;
extern s32 grdcStartZ;
extern s32 grdcStartX;
extern s32 grdcDivZ;
extern s32 grdcDivX;
extern s32 grdcNn;
extern s32 grdcMn;
extern s32 grdcVn;
extern s32 grdcPn;
extern s32 grdcCol;
extern void HSD_PerfInitStat(void);
extern void HSD_PerfSetStartTime(void);
extern void HSD_PerfSetCPUTime(void);
extern void HSD_PerfSetDrawTime(void);
extern void HSD_PerfSetTotalTime(void);
#include "perf.h"
extern void draw1(s32 first);
#ifdef ZOIDS_PORT64
/* named debug ints from the port (port/src/debug_server.c), like in s_disp.cpp */
extern "C" int port_dbg_int(const char *name);
extern f32 sinf(f32 x);
extern f32 cosf(f32 x);
#endif
#ifdef ZOIDS_PORT64
extern void port_gx_set_layer(u32 layer); /* port/game/gx_geom.c */
extern void port_gx_set_kind(u32 kind);
#define PORT_GX_KIND(kind) port_gx_set_kind(kind)
#else
#define PORT_GX_KIND(kind) ((void)0)
#endif
extern s32 grdObjAlive(s32 index);
extern f64 __frsqrte(f64);
extern s32 nowShadow;
extern void sCameraLenZoid(Cam3 *c);
extern void sCameraMatrix(Cam3 *c);
extern void sDisp(Cam3 *c);
extern void HSD_ShadowSetActive(void *shadow, s32 on);
extern void HSD_StartRender(s32 pass);
extern void HSD_EndRender(void);
extern s32 HSD_CObjSetCurrent(void *cobj);
extern void HSD_CObjEndCurrent(void);
extern void HSD_LObjSetCurrentAll(void *lobj);
extern void HSD_LObjDeleteCurrentAll(void *lobj);
extern void HSD_LObjSetupInit(void *cobj);
extern void HSD_JObjDispAll(HSD_JObj *jobj, void *mtx, s32 trsp_mask, s32 rendermode);
extern void HSD_JObjSetMtxDirtySub(HSD_JObj *jobj);
extern void __assert(const char *file, s32 line, const char *expr);
extern void sMissileLight(void);
extern void grdDisp(void);
extern void grdDispXLU(void);
#ifdef ZOIDS_PORT64
extern void grdObjDispOpa(void);
extern void grdObjDispXLU(void);
#endif
extern void sdZoidAll(void);
extern void ZoidTransMode(void);
extern void ZoidAllDisp3(void);
extern void ZoidAllDisp(void);
extern void ZoidAllDispXLU(void);
extern void ZoidAllDBG(void);
extern void psDispParticles(s32 mask, s32 pass);
extern void sLsrDisp(void);
extern void sWeaponDispAll(void);
extern void sMissileDisp(void);
extern void sEffectDispAll(void);
extern void GXSetZMode(u8 compare, s32 func, u8 update);
extern void putErrInt(void);
extern void sPutFontAllN(void);
void main(void);
#include "main_unit_vs3_internal.h"
typedef struct Tbl7 { s32 v[7]; } Tbl7;
#pragma dont_inline off
static inline void setClear(F1 color)
{
    HSD_VIData.f48 = color;
}
#define clearBlack() setClear((F1){0.0f})
#pragma dont_inline on

s32 sortEndVs4p(void);

extern "C++" { namespace main_unit_loop_detail {
extern u64 str_1070[32];
extern u64 str0_1087[32];
extern u64 str1_1088[32];
extern u64 strS_1089[32];
extern u64 strF0_1090[32];
extern u64 strF1_1091[32];
extern u16 str_1121[25];
extern const u32 lit_1047[7];
extern const char lit_1308[20];
extern const char lit_1309[17];
extern const char lit_1310[21];
extern const char lit_1311[20];
extern const char lit_1314[59];
extern const char lit_1315[52];
extern const char lit_1316[62];
extern const char lit_1317[51];
extern const char lit_1318[60];
extern const char lit_1319[13];
extern const char lit_1321[10];
extern const char lit_1322[10];
extern const char lit_1323[34];
extern const char lit_1324[25];
} }

#ifdef ZOIDS_PORT64
void game0_vs3(void);
#endif

#ifdef ZOIDS_PORT64
void battle_frame_debug_enemies(s32 &i, s32 &k, ZoidState *&z);
#endif
#ifdef ZOIDS_PORT64
void battle_frame_debug_timer(void);
#endif
#ifdef ZOIDS_PORT64
bool battle_frame_timer_running(void);
#endif
#ifdef ZOIDS_PORT64
void battle_frame_post_camera(void);
#endif
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
void battle_frame_camera_lighting(void);
#endif
#if defined(ZOIDS_PORT64) && (defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY))
void battle_frame_csm(int shadow_mode);
#endif

#endif
