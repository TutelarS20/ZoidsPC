#ifdef ZOIDS_PORT64
#include "battle_simulation.h"
extern "C" {
#pragma readonly_strings on
#pragma dont_inline on
#pragma bool off
#include "types.h"
extern "C" s32 port_menu_scene_active(void);
extern "C" void mission_latch_end(u8 result, u8 reason);
bool battle_frame_timer_running(void);
#include "game_save.h"
#include "battle_control.h"

#include "joint.h"
#include "zoid_collision.h"
#include "model_archive.h"
#ifdef ZOIDS_PORT64
#include "../../port/src/port_game.h"
#include "../../port/src/port_main_menu.h"
#include "../../port/src/port_debug.h"
#include "../../port/src/net_internal.h"
#include "../../port/src/net_zoids.h"
#include "../../port/src/zoids_battle_spec.h"
#include "../../port/src/port_online_result.h"
#include "../../port/src/net_zoids_rewards.h"
#include "../../port/game/net_zoids_load.h"
#include "../../port/game/net_zoids_visual.h"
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
/* Keep this legacy view's pre-08a indexing stride.  It deliberately ends at
   the real port64 ZoidState size; fields beyond this view must not be appended. */
typedef char ZoidStateMissionViewSizeCheck[sizeof(ZoidState) == 0x2230 ? 1 : -1];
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
typedef struct FixData {
    u32 sum;
    s32 size;
    u8 rest[1];
} FixData;
typedef struct F1 {
    f32 v;
} F1;
typedef struct VIX {
    u8 pad[0x48];
    F1 f48;
} VIX;
extern VIX HSD_VIData;
typedef struct FogG3 { u8 pad[0x18]; F1 color; } FogG3;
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
typedef struct SkyS { u8 pad[P64SZ(0x30, 0x40)]; void *lights; u8 pad34[P64SZ(0x3c - 0x34, 0x10)]; HSD_JObj *models[1]; } SkyS;
typedef struct BpTm2 { s32 a; s32 b; } BpTm2;

#include "os_time.h"
#include "perf.h"
#include "main_unit_vs3_internal.h"

extern ZoidState Zoid[16];
extern void OSReport(const char *fmt, ...);
extern u32 OSGetPhysicalMemSize(void);
extern u8 IveSaveFlag[SAVE_REC_SIZE];
extern s32 bitTBL[14];
extern s32 gameTime;
extern u8 IveSave[9 * SAVE_REC_SIZE];
extern void ZeroMemory(void *p, s32 n);
extern void MemCpy(void *d, void *s, s32 n);
extern void camVoiceOn(s32 chara, s32 vc);
extern void zdVoiceSc(ZoidState *z, s32 no);
extern void ZoidSearchNextTarget(ZoidState *z);
extern u8 *sPad1;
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
extern "C" u32 battle_sim_tick;
extern "C" u32 *__hsd_rand_seed_hold;
extern unsigned long strtoul(const char *text, char **end, int base);
extern void *rdMapInfo(s32 a, s32 b);
extern void VIWaitForRetrace(void);
extern void Epilogue(void);
extern void allRank(void);
extern void waitV(s32 n);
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
extern s32 dspLoadF;
extern u8 TeaSoundSfxLoadNum;
extern MgI3 mgI;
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
extern void port_boot_portrait_precache(void);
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
extern Cam3 sCamera[4];
extern Cam3 *camTmp;
extern void sCameraCtrl(Cam3 *c);
extern void ZoidAI(void);
extern void camOnStart(Cam3 *c);
extern void sCameraON(Cam3 *c);
extern void camOnWin(Cam3 *c);
extern void camOnScope(Cam3 *c);
extern void ZoidLen(void);
extern void ZoidAllAnim(void);
extern void port_scene_motion_tick(void);
extern void port_zoid_pose_restore(struct HSD_JObj *root);
extern int port_zoid_pose_tick(struct HSD_JObj *root, int type);
extern void port_zoid_dump_tick(struct HSD_JObj *root, int type);
extern void ZoidAllMat(void);
extern void angLimit(f32 *angle);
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
extern SkyS *Sky;
extern s32 vsyncN;
extern void ZoidSetAnim(ZoidState *z, s32 n);
extern void zdLinierTm(ZoidState *zoid, s32 frames);
extern void zdSetXYZ(ZoidState *zoid);
extern void sMakeMatrix(void *joint);
extern GameMode3 GameMode;
extern s32 bp[12];
extern ModelArchive *dspLoad;
extern s32 normLineDEBUG;
extern s32 AreaIn;
extern s32 AreaIn2;
extern s32 vOn44;
extern FixData *fix;
extern s32 lastGame;
extern s32 gametime;
extern BpTm2 bpTm;
extern s32 gameEndTm;
extern s32 gameEndF;
extern s32 gameStartTm;
extern s32 gameStartF;
extern s32 winF;
extern void port_gx_set_layer(u32 layer); /* port/game/gx_geom.c */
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
extern void grdObjDispOpa(void);
extern void grdObjDispXLU(void);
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
s32 calcEndVsMan(void);
s32 calcEndBattle(void);
s32 calcEndMission(void);
s32 calcEnd(void);
extern s32 offShadow;
extern void putUSA(void);
#define PORT_GX_KIND(kind) port_gx_set_kind(kind)

static s32 demo_env_int(const char *text, s32 fallback)
{
    s32 value = 0;
    s32 sign = 1;
    if (text == 0 || *text == '\0') return fallback;
    if (*text == '-') { sign = -1; ++text; }
    if (*text == '\0') return fallback;
    while (*text >= '0' && *text <= '9') {
        value = value * 10 + (*text++ - '0');
    }
    return *text == '\0' ? value * sign : fallback;
}

#ifdef ZOIDS_PORT64
void batFlag_vs3(void)
{
    if (GameMode.game_type == 1 && winF == 1) {
        s32 n = GameMode.f24 + GameMode.map * 4;
        s32 idx = n / 8 + 10;
        s32 bit = n % 8;
        (IveSaveFlag + idx)[__builtin_offsetof(GameSaveRecord, system_flags)] |= bitTBL[bit];
        OSReport("clear battle %d=====================flag[%d]=%02X \n", n, idx,
                 (s8)(IveSaveFlag + idx)[__builtin_offsetof(GameSaveRecord, system_flags)]);
    }
}
#endif

#ifdef ZOIDS_PORT64
extern "C" int zoids_take_prepare(ZoidsNetPrepare *prepare);
extern "C" int net_zoids_session(void);
void mainLoop_vs3(void)
{
    ModelArchive *arc;
    ModelArchive *arc2;
    s32 k;
    const char *demoEnv;
    F1 b;
    F1 a = { 0.0f };
    b = a;
    HSD_VIData.f48 = b;
    OSReport("game loop start ================================\n================================\n===========================\n=====================================\n");
    arc = LoadArc2("debug/c_.dat");
    if (arc != 0) {
        PurgeArc2(arc);
    }
    debugFileUnPurgeList();
    TeaBgm(-1);
    ascPrologue();
    dspFilter = LoadArc2("filter/filter.dat");
    for (k = 0; k < 5; ++k) jobjFilter[k] = (HSD_JObj *) CopyJoint2(dspFilter, 0);
    ZoidPrologue();
    GameZoidInit();
    sCamNN = 1;
    sCamNN2 = 2;
    sWeaponPrologue();
    zDispCursorPrologue();
    HSD_StateInvalidate(-1);
    lastGame = 0;
    OSReport("GameMode.gametime=%d\n", GameMode.f30);
    debugFileUnPurgeList();
    if (fogG != 0) {
        HSD_FogSet(0);
    }
    sPadRep = 1;
    HSD_SetZSortMode(0, 0);
    if (!port_net_prepare_vs()) {
        if (zoids_battle_debug_active()) return;
        ttlMain();
        net_story_begin();
        /* The real campaign reaches Prepare inside ttlMain (the native
           garage), unlike the CLI fixture which is already online on entry. */
        if (zoids_lobby_state() == ZOIDS_STATE_PREPARING && !port_net_prepare_vs()) {
            GameMode.game_type = 9;
            GameMode.win = 0;
        }
    }
    if (GameMode.game_type == 9) {
        GameMode.f44 = 1;
        if (port_menu_scene_active()) {
            port_main_menu_reset();
            port_scene_fade_begin();
        }
    } else {
        GameMode.f44 = 0;
    }
    sPadRep = 0;
    debugFileUnPurgeList();
    TeaBgm(-1);
    debugFileUnPurgeList();
    HSD_VISetBlack(0);
    OSReport("type=%d , stg=%d \n", GameMode.game_type, GameMode.map);
    const int zoids_battle_session = zoids_lobby_state() == ZOIDS_STATE_PREPARING;
    if (GameMode.game_type == 1 && !zoids_battle_session) {
        loadMapInfo();
    }
    if (GameMode.game_type == 9) {
        {
            const char *seedEnv = getenv("ZOIDS_DEMO_SEED");
            if (seedEnv != 0 && seedEnv[0] != '\0') {
                u32 seed = (u32)strtoul(seedEnv, 0, 0);
                *__hsd_rand_seed_hold = seed;
                OSReport("ZOIDS_DEMO_SEED %lu\n", (unsigned long)seed);
            }
        }
        demoEnv = getenv("ZOIDS_DEMO_STAGE");
        if ((demoEnv != 0 && demoEnv[0] != '\0') || port_menu_scene_active()) {
            s32 wantedStage = demo_env_int(demoEnv, port_menu_scene_active() ? 26 : -1);
            if (wantedStage >= 0 && wantedStage <= 99) {
                for (k = 0; k < 1001; ++k) {
                    if (rdMapInfo(2, HSD_Randi(100)) != 0) break;
                }
                if (k < 1001) {
                    /* Keep the random demo metadata/roster; override only the loaded stage. */
                    mgI.f2AD4 = wantedStage;
                } else {
                    OSReport("ZOIDS_DEMO_STAGE: no demo map-info record found\n");
                }
            } else {
                OSReport("ZOIDS_DEMO_STAGE %d invalid; using random demo stage\n", wantedStage);
                for (k = 0; k < 1001; ++k) {
                    if (rdMapInfo(2, HSD_Randi(100)) != 0) break;
                }
            }
        } else {
            for (k = 0; k < 1001; ++k) {
                if (rdMapInfo(2, HSD_Randi(100)) != 0) break;
            }
        }
        if (k == 1001) return;
    }
    {
        const char *forced = getenv("ZOIDS_FORCE_STAGE");
        if (forced && *forced && !net_zoids_session()) {
            char *end = 0;
            long stage = strtol(forced, &end, 10);
            if (end != forced && !*end && stage >= 0 && (stage <= 100 || (stage >= 110 && stage <= 130))) {
                mgI.f2AD4 = (s32)stage;
                OSReport("ZOIDS_FORCE_STAGE: overriding loaded stage to %ld\n", stage);
            } else {
                OSReport("ZOIDS_FORCE_STAGE: ignoring invalid stage '%s' (expected 0..100 or 110..130 for Vs. I)\n", forced);
            }
        }
    }
    GameMode.f34 = 0;
    HSD_SetZSortMode(1, 1);
    zDispCursorEpilogue();
    TeaBgm(-1);
    HSD_StateInvalidate(-1);
    if (GameMode.game_type == 4) {
        if (GameMode.map == 100) {
            lastGame = 1;
        }
        OSReport("epilogue?---------------\n");
    }
    OSReport("GameStartMain\n");
    arc2 = LoadArc2("debug/c_.dat");
    if (arc2 != 0) {
        PurgeArc2(arc2);
    }
    debugFileUnPurgeList();
    VIWaitForRetrace();
    VIWaitForRetrace();
    VIWaitForRetrace();
    if (lastGame != 0) {
        Epilogue();
        allRank();
        OSReport("the end of the mission \n");
    } else {
        TeaBgm(mgI.f3092);
        dspLoadF = 1;
        GameMode.vs3_mode_c = -1; /* VS3 GameMode +0x0c */
        GameMode.f40 = 0; /* VS3 GameMode +0x40 */
        const int mission_lan = net_mission() == 21 && net_role() != NET_OFF &&
                                GameMode.game_type == 4 && GameMode.map == 21;
        if (!zoids_battle_session || zoids_lobby_state() == ZOIDS_STATE_PREPARING)
            game0();
        if (zoids_battle_session) {
            /* The online result is authoritative and already latched by the
               host's final simulation tick. Never enter campaign rewards. */
            GameMode.win = 0;
        } else if (mission_lan || net_story_role() == NET_JOIN)
            GameMode.win = 0;
        else
            batFlag();
        net_story_finish();
    }
    if (!zoids_battle_session && GameMode.game_type == 1 &&
        GameMode.map == 9 && winF == 1) {
        Epilogue();
        allRank();
        GameMode.win = 2;
    }
    if (zoids_battle_session) {
        if (zoids_squad_active() && !squad_campaign_active() && !zoids_lobby_retry_pending()) zoids_lobby_stop();
    }
    if (GameMode.game_type == 2 || GameMode.game_type == 3 || GameMode.game_type == 5) {
        dspLoadF = 1;
    }
    waitV(3);
    GameMode.f38 = 0;
    if (GameMode.game_type == 9 && (!port_menu_scene_active() || GameMode.f44 == 2)) {
        GameMode.f38 = 1;
    }
    GameMode.f44 = 0;
    TeaBgm(-1);
    waitV(3);
    sWeaponEpilogue();
    ZoidEpilogue();
    for (k = 0; k < 5; ++k) {
        jobjUnrefAll(jobjFilter[k]);
        jobjFilter[k] = 0;
    }
    PurgeArc2(dspFilter);
    dspFilter = 0;
    ascEpilogue();
    HSD_VISetBlack(0);
    sReadPre();
#ifdef ZOIDS_PORT64
    /* VS III chkVS only reads ZoidsVs and frees it; use its filename, not BL's. */
    if (PORT_IS_VS3)
        free(sReadFileU("ZOIDS.VS3", 0));
    else
#endif
        chkVS();
    HSD_AudioStreamStop(0);
    OSReport("stream off \n");
    sReadPre();
    TeaBgm(-1);
    OSReport("audio off \n");
    sReadPre();
    HSD_AudioSFXKeyOffAll();
    OSReport("key off\n");
    waitV(3);
    if (TeaSoundSfxLoadNum > 1) {
        TEA_SoundSfxPop();
    }
    OSReport("--------- main loop end ---------\n");
}
#endif

#ifdef ZOIDS_PORT64
void main_vs3(void)
{
    s32 d9c = 0;
    s32 d98 = 0;
    s32 d94 = 0;
    s32 d90 = 0;
    s32 d8c = 0;
    f32 d88 = 0.0f;
    s32 d84 = 3;
    RM3 rm;
    OSCalendarTime ct;
    s32 ver0, ver1, ver2, ver3;
    F1 b;
    u32 n;
    s32 buffers_result;
    s32 mode_result;
    s32 heap_result;
    static s32 queue[130];
    if (OSGetResetCode() == 0x80000000) {
        OSSetSaveRegion(fixSt, fixEd);
        fixSave();
    }
    init_alloc(2);
    sPadRep = 0;
    memcpy(&rm, GXNtsc480IntDf, 0x3c);
    buffers_result = HSD_SetInitParameter(1, 2);
    (void)buffers_result;
    mode_result = HSD_SetInitParameter(4, &rm);
    (void)mode_result;
    heap_result = HSD_SetInitParameter(5, 0x8c0000);
    (void)heap_result;
    HSD_Init();
    init_2();
    sFileInit();
    configClear();
    if ((u16)OSGetResetCode() == 0x8800) {
        GameMode.f38 = 1;
    }
    if (OSGetResetCode() == 0x80000000) {
        GameMode.f38 = 1;
    }
    if (GameMode.f38 == 1) {
        if (fixGet() == 0) {
            OSReport("fixGet error\n");
        } else {
            OSReport("fixGet OK \n");
            configGet();
        }
        GameMode.f38 = 1;
        GameMode.game_type = 0;
    }
    OSReport("resetcode=%X \n", OSGetResetCode());
    GameMode.f48 = (u32)GameMode.f48 + (u32)OSGetTime() + 1;
    n = GameMode.f48;
    n &= 0xffff;
    goto c1;
b1:
    n -= 100000;
c1:
    if (n > 100000) goto b1;
    goto c2;
b2:
    n--;
    HSD_Randi(10);
c2:
    if (n != 0) goto b2;
    F1 a = { 0.0f };
    b = a;
    HSD_VIData.f48 = b;
    fogG = 0;
    HSD_FogSet(0);
    if (OSGetPhysicalMemSize() == 0x3000000) {
        OSReport("dev mem alloc \n");
    }
    HSD_GetVersion(&ver0, &ver1, &ver2, &ver3);
    OSReport("ver %d %d %d %d \n", ver0, ver1, ver2, ver3);
    OSTicksToCalendarTime(OSGetTime(), &ct);
    OSReport("NowTime %d/%d/%d %02d:%02d:%02d \n", ct.year, ct.mon, ct.mday, ct.hour, ct.min, ct.sec);
    debug11();
    HSD_PadInit(10, queue, 0, 0);
    sPadInit();
    VIWaitForRetrace();
    sPadAll();
    VIWaitForRetrace();
    sPadAll();
    HSD_VISetBlack(0);
    VIWaitForRetrace();
    sPadAll();
    VIWaitForRetrace();
    sPadAll();
    sFontInit();
    OSReport("--------------test-----------ok--------\n");
    debug11();
    debug11();
    debug11();
    dspLoad = LoadArc2("menu/loading/loading.dat");
    debug11();
    debug11();
    debug11();
    dspLoadF = 1;
    port_boot_prepare_paint();
    OSReport("load ok=================\n");
    sReadPre();
    debug11();
    TEA_SoundInit();
    OSReport("\n sound init \n");
    debug11();
    sReadPre();
    TEA_SoundDefLoad();
    port_boot_progress(PORT_BOOT_DATA, 1, 1);
    debug11();
    OSReport("\n end sound def load  \n");
    debug11();
    configGet();
    sReadPre();
    TEA_defstatusload();
    // Direct Battle tests already have a live lobby and bypass the garage.
    // A cold portrait cache can otherwise consume the connection timeout.
    if (!zoids_battle_debug_active()) port_boot_portrait_precache();
    TEA_mcInit();
    if (OSGetSoundMode() == 0) {
        OSReport("mono !!--------------------------\n");
        sndOutputMode(0);
    }
    n = 0;
    if (n != 0) {
        sFontInit();
        dspLoad = LoadArc2("menu/loading/loading.dat");
        TEA_SoundDefLoad();
    }
    sCameraInit();
    menu_saveloadiconp = LoadArc2("menu/saveload/mc/icon.dat");
    OSReport("icon ok\n");
    menu_yesnop = LoadArc2("menu/caution/caution.dat");
    port_boot_progress(PORT_BOOT_NONE, 0, 0);
    dspLoadF = 0;
    while (1) {
        initPtcl();
        readPtcl("ptcl/Zoid_eff");
        mainLoop();
        const int mission_lan = net_mission() == 21 && net_role() != NET_OFF &&
                                GameMode.game_type == 4 && GameMode.map == 21;
        waitV(3);
        forgetPtcl();
        OSReport("forget partcle \n");
        HSD_AudioSFXKeyOffAll();
        TeaBgm(-1);
        waitV(3);
        TEA_AudioSeqStop();
        TEA_AudioSeqFree();
        if (TeaSoundSfxLoadNum > 1) {
            TEA_SoundSfxPop();
        }
        if (zoids_battle_debug_active() && !zoids_lobby_retry_pending()) return;
        if (mission_lan && !mission_take_retry()) return;
        if (GameMode.game_type == 1 && GameMode.win == 0) {
            GameMode.f38 = 2;
        }
    }
}
#endif

#ifdef ZOIDS_PORT64
s32 calcEndBattle_vs3(void)
{
    ZoidState *first = &Zoid[ZOIDS_LEADER_SLOT];
    unsigned alive = 0;
    s32 opponent_alive = 0;
    for (s32 i = 0; i < ZOIDS_NET_MAX_SLOTS; ++i) {
        ZoidState *zoid = &Zoid[i];
        if (zoid->joint && !zoid->death_started) alive |= 1u << i;
        if (zoids_battle_native_opponent(zoid->joint != 0, zoid->slot, first->slot,
                                        zoid->death_started, zoid->field_1F58))
            opponent_alive = 1;
    }
    // Both profiles use the native team and death-protection rules. Only
    // the set of allies allowed to keep the battle going differs.
    if (net_zoids_arena_active()) return port_zoids_online_end(alive, opponent_alive);
    return zoids_battle_native_end(first->death_started, opponent_alive);
}
#endif

#pragma dont_inline off
static inline f32 sqrtf(f32 x)
{
    volatile f32 y;

    if (x > 0.0f) {
        f64 guess = __frsqrte((f64)x);
        guess = 0.5 * guess * (3.0 - guess * guess * x);
        guess = 0.5 * guess * (3.0 - guess * guess * x);
        guess = 0.5 * guess * (3.0 - guess * guess * x);
        guess = 0.5 * guess * (3.0 - guess * guess * x);
        y = (f32)(x * guess);
        return y;
    }
    return x;
}

#ifdef ZOIDS_PORT64
extern "C++" s32 grdObjDead_vs3(s32 id);
static void logMissionKind6(void)
{
    struct Sample {
        s32 type, team, death_started, field_20BC, field_20B8, present;
    };
    static Sample previous[16];
    static s32 previous_kind = -1, previous_condition = -1, previous_id = -1;
    static s32 initialized;
    Sample current[16];
    s32 alive = 0, pending = 0, changed = !initialized;
    s32 i;

    for (i = 0; i < 16; ++i) {
        ZoidState *z = &Zoid[i];
        const u8 *raw = (const u8 *)z;
        current[i].type = z->type;
        current[i].team = z->slot;
        current[i].death_started = z->death_started;
        current[i].field_20BC = *(const s32 *)(raw + 0x20BC);
        current[i].field_20B8 = *(const s32 *)(raw + 0x20B8);
        current[i].present = z->joint != 0;
        if (current[i].present && z->slot != Zoid[0].slot && z->type == mgI.id) {
            if (!z->death_started) ++alive;
            else if (current[i].field_20BC > 0) ++pending;
        }
        if (!initialized || current[i].type != previous[i].type ||
            current[i].team != previous[i].team ||
            current[i].death_started != previous[i].death_started ||
            current[i].field_20BC != previous[i].field_20BC ||
            current[i].field_20B8 != previous[i].field_20B8 ||
            current[i].present != previous[i].present)
            changed = 1;
    }
    if (previous_kind != mgI.kind || previous_condition != mgI.condition ||
        previous_id != mgI.id) changed = 1;
    if (changed) {
        OSReport("M021 kind6 kind=%d condition=%d id=%d local_slot=%d target_type=%d alive=%d dead_pending=%d\n",
                 mgI.kind, mgI.condition, mgI.id, Zoid[0].slot, mgI.id, alive, pending);
        for (i = 0; i < 16; ++i) {
            if (current[i].present && current[i].type == mgI.id &&
                current[i].team != Zoid[0].slot &&
                (current[i].death_started == 0 || current[i].field_20BC > 0)) {
                OSReport("M021 kind6 candidate slot=%d type=%d team=%d death_started=%d field_20BC=%d field_20B8=%d\n",
                         i, current[i].type, current[i].team, current[i].death_started,
                         current[i].field_20BC, current[i].field_20B8);
            }
        }
    }
    for (i = 0; i < 16; ++i) previous[i] = current[i];
    previous_kind = mgI.kind;
    previous_condition = mgI.condition;
    previous_id = mgI.id;
    initialized = 1;
}
s32 calcEndMission_vs3(void)
{
    ZoidState *first = &Zoid[0];
    ZoidState *partner = Zoid[2].joint != 0 ? &Zoid[2] : 0;
    ZoidState *zoid = first;
    s32 slot = first->slot;
    s32 i, alive;
    f32 dx, dz;

    if (port_net_mission_defeat()) return 3;
    const int kills = first->kills + (net_story_role() && partner ? partner->kills : 0);
    if (first->death_started != 0) return 3;
    switch (mgI.condition) {
    case 3:
        if (partner && partner->slot == slot && partner->death_started != 0) return 3;
        break;
    case 4:
        for (i = 1; i < 16; ++i) {
            zoid = &Zoid[i];
            if (zoid->joint && (!PORT_IS_BL_CAMPAIGN || zoid->slot == slot) &&
                zoid->type == mgI.type && zoid->death_started != 0)
                return 3;
        }
        /* fall through */
    case 5:
        for (i = 1; i < 16; ++i) {
            zoid = &Zoid[i];
            if (zoid->joint && zoid->slot != slot && zoid->type == mgI.type) break;
        }
        if (i != 16) {
            dx = zoid->position[0] - mgI.hold_x;
            dz = zoid->position[2] - mgI.hold_z;
            if (sqrtf(dx * dx + dz * dz) < mgI.hold_radius) AreaIn2 = 1;
            if (AreaIn2) return 3;
        }
        break;
    case 6:
        if (gameTime == 0 && kills < mgI.vs3_required_count) return 3;
        break;
    case 7:
        if (gameTime == 0 && grdObjDead_vs3(mgI.type) < mgI.vs3_required_count) return 3;
        break;
    }
    zoid = first;
    switch (mgI.kind) {
    case 0:
        for (i = 0, alive = 0; i < 16; ++i) {
            ZoidState *other = &Zoid[i];
            if (other->joint && other->slot != slot &&
                (other->death_started == 0 || other->field_1F58 != 0)) ++alive;
        }
        if (!alive) return 1;
        break;
    case 1:
        if (grdObjAlive(mgI.id) == 0) return 1;
        break;
    case 2:
        for (i = 1; i < 16; ++i) {
            ZoidState *other = &Zoid[i];
            if (other->joint && other->slot != slot && other->type == mgI.id &&
                other->health <= mgI.health) return 1;
        }
        break;
    case 7:
        for (i = 1; i < 16; ++i) {
            zoid = &Zoid[i];
            if (zoid->joint && zoid->slot == slot && zoid->type == mgI.id) break;
        }
        if (i == 16) return 0;
        /* fall through */
    case 3:
        dx = zoid->position[0] - mgI.x;
        dz = zoid->position[2] - mgI.z;
        {
            const f32 distance = sqrtf(dx * dx + dz * dz);
            if (distance < mgI.radius) AreaIn = 1;
            if (port_dash_log_enabled && GameMode.map == 71)
                OSReport("tutorial vs3 M071 frame=%u start=%d end=%d time=%d "
                         "pos=%.3f/%.3f/%.3f goal=%d/%d radius=%d distance=%.3f "
                         "inside=%d area=%d action=%02x heading=%.5f model=%d\n",
                         vsyncN, gameStartF, gameEndF, gameTime,
                         zoid->position[0], zoid->position[1], zoid->position[2],
                         mgI.x, mgI.z, mgI.radius, distance,
                         distance < mgI.radius, AreaIn, zoid->action, zoid->heading, zoid->type);
        }
        if (AreaIn) return 1;
        break;
    case 4:
        if (kills >= mgI.kills) return 1;
        break;
    case 5:
        if (gameTime == 0) return 1;
        break;
    case 6:
        if (net_mission() == 21 && net_role() == NET_HOST &&
            GameMode.game_type == 4 && GameMode.map == 21)
            logMissionKind6();
        for (i = 1, alive = 0; i < 16; ++i) {
            ZoidState *other = &Zoid[i];
            if (other->joint && other->slot != slot && other->type == mgI.id &&
                other->death_started == 0) ++alive;
        }
        if (!alive) return 1;
        break;
    }
    return 0;
}
#endif

#pragma dont_inline on
#ifdef ZOIDS_PORT64
s32 calcEndVs4p_vs3(void)
{
    s32 teams[10] = {0};
    s32 dead = 0;
    s32 count = 0;
    s32 winner = 99;
    for (s32 i = 0; i < 4; ++i) {
        ZoidState *zoid = &Zoid[i];
        if (zoid->joint != 0) {
            if (zoid->death_started == 0)
                ++teams[zoid->slot];
            else
                ++dead;
        }
    }
    if (dead == 4)
        return 99;
    for (s32 i = 0; i < 10; ++i) {
        if (teams[i] != 0) {
            ++count;
            winner = i;
        }
    }
    if (count == 0)
        return 99;
    if (count == 1)
        return winner + 1;
    return gameTime == 0 ? 99 : 0;
}

s32 calcEnd_vs3(void)
{
    switch (GameMode.game_type) {
    case 1: return calcEndBattle();
    case 2:
    case 3: return calcEndVsMan();
    case 4: return calcEndMission();
    case 5: return calcEndVs4p_vs3();
    default: return calcEndBattle();
    }
}
#endif

#ifdef ZOIDS_PORT64
s32 gameWin_vs3(void)
{
    s32 result = calcEnd();
    if (GameMode.game_type == 5)
        return result == 0 ? 2 : 1;
    return result == 0 ? 2 : result;
}
#endif

#ifdef ZOIDS_PORT64
extern "C++" void camOnDie_vs3(Cam3 *);
extern "C++" s32 isMsgHelp_vs3(void);
extern "C++" s32 isMsgHelpPage_vs3(s32);
extern "C++" void clearMsgHelpPage_vs3(void);
extern "C++" void purgeMsgHelp_vs3(void);
static s32 sPage_vs3;
extern "C" s32 port_menu_scene_active(void)
{
    static s32 checked;
    static s32 enabled;
    if (!checked) {
        const char *env = getenv("ZOIDS_MENU_SCENE");
        enabled = env != 0 ? env[0] == '1' : port_config_menu_scene();
        checked = 1;
    }
    extern int port_menu_scene_battle_override(void);
    return PORT_IS_VS3 && GameMode.game_type == 9 &&
        (enabled || port_menu_scene_battle_override());
}
static void gameStartZoid_vs3(void)
{
    gameStartTm = 0;
    gameStartF = 0;
    for (s32 i = 0; i < 4; ++i) {
        ZoidState *z = sCamera[i].zoid;
        if (sCamera[i].cobj && z && z->joint) {
            zdLinierTm(z, 120);
            ZoidSetAnim(z, 1);
            zdLinierTm(z, 120);
            z->action = 0;
            z->field_1CB0 = 0;
            ZoidSearchNextTarget(z);
        }
    }
}
static s32 mission_eval_map(void)
{
    return calcEndMission_vs3();
}
static void mission_check_host_end(void)
{
    if (net_mission() != 21 || net_role() != NET_HOST ||
        GameMode.game_type != 4 || GameMode.map != 21 ||
        gameStartF != 0 || gameEndF != 0)
        return;
    const s32 map_result = mission_eval_map();
    gameTime = battle::remaining(gameTime, gameTime > 0 && battle_frame_timer_running());
    if (map_result != 0) {
        /* Reason 1 is provisional "map" until sub-step 08. */
        mission_latch_end((u8)map_result, 1);
    } else if (gameTime == 0) {
        mission_latch_end(2, 2);
    }
}

namespace {
struct NativeWorld {
    void distances() { ZoidLen(); }
    void animate() { ZoidAllAnim(); }
    void matrices() { ZoidAllMat(); }
    void move() { ZoidAllMove(); }
    void terrain() { grdObjAnim(); grdObjTest(); }
    void missiles() { sMissileMove(); }
    void targets() { ZoidSearchTop(); }
    void place() { ZoidAllPutXZ(); }
    void weapons() { sWeaponAnimAll(); ZoidWeaponActLoop(); sLsrMove(); }
    void contacts() { ZoidZdCoObjBodyAll(); ZoidCoObjAll(); ZoidZdAll(); }
    void projectiles() { sWeaponMoveAll(); }
};

struct BattleView {
    void before_animation() {
        if (port_menu_scene_active()) port_zoid_pose_restore((struct HSD_JObj *)Zoid[0].joint);
    }
    void after_animation() {
        if (port_menu_scene_active()) port_scene_motion_tick();
    }
    void after_move() {
        if (port_menu_scene_active()) port_zoid_dump_tick((struct HSD_JObj *)Zoid[0].joint, Zoid[0].type);
    }
    void particles() {
        // Camera-dependent emitters consume a variable number of random
        // samples. Never let them change the next missile or AI decision.
        const u32 saved = *__hsd_rand_seed_hold;
        *__hsd_rand_seed_hold = saved ^ (battle_sim_tick * 0x9e3779b9u);
        psInterpretParticles(0);
        psExecGenerator(0);
        *__hsd_rand_seed_hold = saved;
    }
    void finish() {
        sEffectAnimAll();
        ZoidAllSmoke();
        sCameraShadowAll();
        sDispAnim();
        // Apply the menu overlay after ground IK writes local channels.
        if (port_menu_scene_active() && port_zoid_pose_tick((struct HSD_JObj *)Zoid[0].joint, Zoid[0].type))
            ZoidAllMat();
    }
};
}

void game1_vs3(void)
{
    s32 i;
    ZoidState *z;
    camTmp = sCamera;
    if (gameEndF >= 4) {
        for (i = 0; i < 16; i++) {
            z = &Zoid[i];
            if (z->joint != (void *)0) {
                z->rumble_timer = 0;
            }
        }
    }
    if (gameEndF <= 3 && gameStartF == 0) {
        for (i = 0; i < 4; i++) {
            sCameraCtrl(&sCamera[i]);
        }
        if (!port_menu_scene_active()) ZoidAI();
    }
    if (gameEndF <= 5) {
        for (i = 0; i < 4; i++) {
            camTmp = &sCamera[i];
            if (gameStartF == 0) {
                if (camTmp->f2F9) {
                    camOnWin(camTmp);
                } else if (camTmp->f2FA) {
                    camOnDie_vs3(camTmp);
                } else if (camTmp->f2FB) {
                    camOnScope(camTmp);
                } else {
                    sCameraON(camTmp);
                }
            } else if (gameStartF == 1) {
                camOnStart(camTmp);
            } else if (gameStartF == 2) {
                sCameraON(camTmp);
            }
        }
        // Native sight selection needs every cooperative pilot's projection.
        if (battle_has_coop_roster()) zb_update_camera_projections();
        if (net_zoids_arena_active()) zoids_update_dead_camera();
    }
    if (gameEndF <= 3) {
        switch (gameStartF) {
        case 0:
            break;
        case 1:
            gameStartTm++;
            if (gameStartTm == 0x3c) {
                zdVoiceSc(&Zoid[zb_local_voice_slot()], 2);
            }
            if (gameStartTm > 0x12c) {
                gameStartZoid_vs3();
                if (isMsgHelp_vs3()) {
                    gameStartF = 2;
                    sPage_vs3 = 0;
                    clearMsgHelpPage_vs3();
                }
            }
            break;
        case 2:
            if (!isMsgHelpPage_vs3(sPage_vs3)) {
                if (!sPad1[0x42]) { purgeMsgHelp_vs3(); gameStartZoid_vs3(); }
            } else {
                if (sPad1[0x5d]) ++sPage_vs3;
                if (sPad1[0x5e] && sPage_vs3) --sPage_vs3;
                sPad1[0x5d] = 0;
            }
            break;
        }
        zoids_battle_debug_kill_enemies();
        if (offShadow != 0) --offShadow;
        camTmp = sCamera;
        NativeWorld world;
        BattleView view;
        battle::step_world(world, view, gameStartF);
        // Normalize even when every viewport clips this unit.
        for (int slot = 0; slot < 16; ++slot)
            if (Zoid[slot].joint) angLimit(&Zoid[slot].heading);
        if (net_zoids_arena_active() && zoids_lobby_player() == 0) {
            port_zoids_check_host_end();
        } else if (!port_menu_scene_active() &&
            net_mission() == 21 && net_role() == NET_HOST &&
            GameMode.game_type == 4 && GameMode.map == 21 &&
            net_mission_flow_enabled()) {
            mission_check_host_end();
        } else if (!port_menu_scene_active() && !net_zoids_arena_active() &&
                   gameEnd() != 0 && gameEndF == 0) {
            gameEndF = 1;
        }
        if (gameEndF != 0) {
            if ((u32)gameEndTm == 1) {
                if (GameMode.game_type == 1 || GameMode.game_type == 2 || GameMode.game_type == 3 || GameMode.game_type == 5) {
                    SeOn(0x74);
                }
            }
            gameEndTm++;
            const bool battle_win = GameMode.game_type == 1 && gameEndF == 1 &&
                                    calcEndBattle_vs3() == ZOIDS_NATIVE_VICTORY;
            const unsigned delay = battle_win ? ZOIDS_VICTORY_DELAY_SECONDS * ZOIDS_RESULT_TICKS_PER_SECOND : ZOIDS_DEFEAT_DELAY_FRAMES;
            if ((u32)gameEndTm >= delay) {
                if (gameEndF == 1) {
                    gameEndF = 2;
                    TeaBgm(-1);
                }
            } else if (!battle_win && Zoid[0].field_1D6C != 0) {
                gameEndTm = 0x12c;
            }
        } else {
            gameEndTm = 0;
        }
    }
}
#endif

#define JOBJ_MTX_INDEP_SRT 0x02000000
#define JOBJ_USER_DEF_MTX 0x800000
#define JOBJ_MTX_DIRTY 0x40
#pragma dont_inline off
static inline s32 HSD_JObjMtxIsDirty(HSD_JObj *jobj)
{
    jobj ? (void)0 : __assert("jobj.h", 605, "jobj");
    return !(jobj->flags & JOBJ_USER_DEF_MTX) && (jobj->flags & JOBJ_MTX_DIRTY);
}

static inline void HSD_JObjSetMtxDirty(HSD_JObj *jobj)
{
    if (jobj != 0 && !HSD_JObjMtxIsDirty(jobj))
        HSD_JObjSetMtxDirtySub(jobj);
}

static inline void HSD_JObjSetTranslateX(HSD_JObj *jobj, f32 value)
{
    jobj ? (void)0 : __assert("jobj.h", 952, "jobj");
    jobj->translation.x = value;
    if (!(jobj->flags & JOBJ_MTX_INDEP_SRT))
        HSD_JObjSetMtxDirty(jobj);
}

static inline void HSD_JObjSetTranslateY(HSD_JObj *jobj, f32 value)
{
    jobj ? (void)0 : __assert("jobj.h", 966, "jobj");
    jobj->translation.y = value;
    if (!(jobj->flags & JOBJ_MTX_INDEP_SRT))
        HSD_JObjSetMtxDirty(jobj);
}

static inline void HSD_JObjSetTranslateZ(HSD_JObj *jobj, f32 value)
{
    jobj ? (void)0 : __assert("jobj.h", 980, "jobj");
    jobj->translation.z = value;
    if (!(jobj->flags & JOBJ_MTX_INDEP_SRT))
        HSD_JObjSetMtxDirty(jobj);
}

#ifdef ZOIDS_PORT64
// VS3: effect-light storage is absent from the BL Effect structure.
// The effect owner must provide this helper when that storage is ported.
extern "C++" void sEffectLight_vs3(void);
void draw1_vs3(s32 first_camera)
{
    s32 flag;
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
    const int shadow_mode = port_dbg_menu_get_shadow_mode();
#endif

#ifdef ZOIDS_PORT64
    port_gx_set_layer(0); /* PORT_GFX_LAYER_WORLD: this camera's view of the world */
#endif
    if (camTmp->cobj == (void *)0) {
        return;
    }
    sCameraLenZoid(camTmp);
    HSD_SetZSortMode(1, 1);
    if (nowShadow == 0 && camTmp->shadow != 0) {
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
        HSD_ShadowSetActive(camTmp->shadow, shadow_mode != PORT_DBG_SHADOW_OFF && shadow_mode != PORT_DBG_SHADOW_CSM);
#else
        HSD_ShadowSetActive(camTmp->shadow, 1);
#endif
    }
    if (fogG) {
        HSD_FogSet(fogG);
        HSD_VIData.f48 = fogG->color;
    }
    HSD_StartRender(first_camera ? 3 : 0);
    // The final simulation snapshot still holds projectiles in flight.
    const bool orbit = port_zoids_result_orbit();
#ifdef ENABLE_DEBUG_MENU
    port_dbg_menu_apply_freecam(camTmp);
#endif
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
    if (port_menu_scene_active()) camera_rt_menu_scene_camera(camTmp);
    port_dbg_menu_apply_sky_lighting(camTmp->lights);
#endif
    if (HSD_CObjSetCurrent(camTmp->cobj)) {
        flag = 1;
        HSD_LObjSetCurrentAll(camTmp->lights);
        HSD_LObjSetupInit(camTmp->cobj);
        sCameraMatrix(camTmp);
#ifdef ENABLE_DEBUG_MENU
        port_dbg_menu_project_overlay(camTmp);
#endif
        HSD_FogSet(0);
#if defined(ZOIDS_PORT64)
        port_gfx_mark_battle();
        if (sCamNN == 1) {
            float view[3][4], projection[7], viewport[6];
            camera_rt_read_gx_projection(camTmp, projection, viewport);
            if (camera_rt_read_view(camTmp, view)) {
                port_gfx_set_post_camera_view(view, projection, viewport, port_battle_stage_id());
            } else
                port_gfx_set_post_camera(projection, viewport);
        }
#endif
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
        if (!port_dbg_menu_sky_begin_camera(camTmp, sCamNN == 1)) {
            HSD_JObjSetTranslateX(Sky->models[0], camTmp->v1f0[0]);
            HSD_JObjSetTranslateY(Sky->models[0], camTmp->v1f0[1]);
            HSD_JObjSetTranslateZ(Sky->models[0], camTmp->v1f0[2]);
            HSD_JObjDispAll(Sky->models[0], 0, HSD_TRSP_ALL, 0);
        }
#else
        HSD_JObjSetTranslateX(Sky->models[0], camTmp->v1f0[0]);
        HSD_JObjSetTranslateY(Sky->models[0], camTmp->v1f0[1]);
        HSD_JObjSetTranslateZ(Sky->models[0], camTmp->v1f0[2]);
        HSD_JObjDispAll(Sky->models[0], 0, HSD_TRSP_ALL, 0);
#endif
        if (fogG) {
            HSD_FogSet(fogG);
        }
        if (flag != 0 && GameMode.f08 == 0) {
            HSD_LObjDeleteCurrentAll(camTmp->lights);
            HSD_LObjSetCurrentAll(camTmp->lights);
            if (!orbit) sMissileLight();
            sEffectLight_vs3();
            HSD_LObjSetupInit(camTmp->cobj);
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
            port_rain_capture_lights();
#endif
        }
        grdDisp();
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
        if (shadow_mode == PORT_DBG_SHADOW_VANILLA)
            sdZoidAll();
#else
        sdZoidAll();
#endif
        ZoidTransMode();
        if (fogG) {
            HSD_FogSet(0);
        }
        ZoidAllDisp3();
        if (fogG) {
            HSD_FogSet(fogG);
        }
        ZoidAllDisp();
        grdObjDispOpa();
        PORT_GX_KIND(1); /* PORT_GFX_KIND_PARTICLE */
        psDispParticles(0xFFFF, 0);
        PORT_GX_KIND(0);
        if (fogG) {
            HSD_FogSet(0);
        }
        if (fogG) {
            HSD_FogSet(fogG);
        }
        PORT_GX_KIND(PORT_GFX_KIND_PROJECTILE);
        if (!orbit) sLsrDisp();
        PORT_GX_KIND(0);
        if (fogG) {
            HSD_FogSet(0);
        }
        if (fogG) {
            HSD_FogSet(fogG);
        }
        if (fogG) {
            HSD_FogSet(fogG);
        }
        grdDispXLU();
        ZoidAllDispXLU();
        grdObjDispXLU();
        if (fogG) {
            HSD_FogSet(0);
        }
        if (fogG) {
            HSD_FogSet(0);
        }
        if (normLineDEBUG) {
            ZoidAllDBG();
        }
        port_game_restore_projectile_lights();
        if (fogG) {
            HSD_FogSet(fogG);
        }
        HSD_CObjEndCurrent();
        if (fogG) {
            HSD_FogSet(0);
        }
        HSD_LObjDeleteCurrentAll(camTmp->lights);
        if (fogG) {
            HSD_FogSet(0);
        }
    }
    HSD_SetZSortMode(0, 0);
    if (fogG) {
        HSD_FogSet(0);
    }
    if (HSD_CObjSetCurrent(camTmp->cobj)) {
        HSD_LObjSetCurrentAll(camTmp->lights);
        HSD_LObjSetupInit(camTmp->cobj);
        if (fogG) {
            HSD_FogSet(fogG);
        }
        sWeaponDispAll();
        if (fogG) {
            HSD_FogSet(0);
        }
        HSD_CObjEndCurrent();
        HSD_LObjDeleteCurrentAll(camTmp->lights);
    }
    HSD_SetZSortMode(1, 1);
    if (fogG) {
        HSD_FogSet(0);
    }
    if (HSD_CObjSetCurrent(camTmp->cobj)) {
        HSD_LObjSetCurrentAll(camTmp->lights);
        HSD_LObjSetupInit(camTmp->cobj);
        if (fogG) {
            HSD_FogSet(0);
        }
        PORT_GX_KIND(PORT_GFX_KIND_PROJECTILE);
        if (!orbit) sMissileDisp();
        PORT_GX_KIND(PORT_GFX_KIND_EFFECT);
        sEffectDispAll();
        PORT_GX_KIND(1);
        psDispParticles(0xFFFF, 1);
        psDispParticles(0xFFFF, 2);
        PORT_GX_KIND(0);
        HSD_CObjEndCurrent();
    }
    if (fogG) {
        HSD_FogSet(0);
    }
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
    if (shadow_mode == PORT_DBG_SHADOW_CSM)
        port_csm_draw(camTmp, camTmp->cobj, port_battle_primary_camera());
#endif
#ifdef ZOIDS_PORT64
    port_env_draw(camTmp->cobj, Sky ? Sky->models[0] : 0, camTmp->lights, fogG,
                  port_battle_primary_camera());
    if (port_menu_scene_active()) port_scene_fade_record();
#endif
    HSD_EndRender();
    HSD_StateInvalidate(-1);
    HSD_StartRender(first_camera ? 3 : 0);
    if (fogG) {
        HSD_FogSet(0);
    }
#ifdef ZOIDS_PORT64
    port_gx_set_layer(1); /* PORT_GFX_LAYER_2D: the HUD and text, over the world */
#endif
    GXSetZMode(1, 7, 0);
    if (!port_zoids_result_active()) sDisp(camTmp);
    HSD_StateInvalidate(-1);
    if (fogG) {
        HSD_FogSet(0);
    }
    putErrInt();
    sPutFontAllN();
    HSD_StateInvalidate(-1);
    HSD_EndRender();
    if (nowShadow == 0 && camTmp->shadow != 0)
        HSD_ShadowSetActive(camTmp->shadow, 0);
}
#endif

#pragma dont_inline on
#ifdef ZOIDS_PORT64
s32 putBP_vs3(void)
{
    s32 calcRank_v;

    ZoidState *z2;
    s32 fin;
    s32 cnt;
    s32 i;
    s32 j;
    s32 s1;
    ZoidState *z0;
    s32 s2;
    s32 rank;
    z0 = Zoid;
    z2 = &Zoid[zoids_bp_partner_slot()];
    if (z2->joint == 0) {
        z2 = 0;
    }
    if (z2 != 0 && z2->max_health == 0) {
        z2 = 0;
    }
    fin = GameMode.game_type == 4;
    if (bpTm.a == 0) {
        return 0;
    }
    if (bpTm.a < ZOIDS_BP_REVEAL) {
        bpTm.a = bpTm.a + 1;
        GameMode.f40 = 0;
        bpTm.b = 0;
    } else {
        const bool skip_count = fin || (GameMode.game_type == 1 && sPad1 && sPad1[0x5d]);
        i = 0;
        cnt = 0;
        for (; i < 5; i++) {
            for (j = 0; j < 5; j++) {
                if ((bp + 6)[i] < bp[i]) {
                    (bp + 6)[i]++;
                    if (skip_count) {
                        (bp + 6)[i] = bp[i];
                    }
                    cnt++;
                }
            }
        }
        if (cnt == 0) {
            fin = 1;
        }
    }
    if (fin != 0) {
        bpTm.b++;
        if (bpTm.b > 0x3c && GameMode.f40 == 0) {
            if (z0->max_health <= 0) {
                s1 = 100;
            } else {
                s1 = z0->health * 100 / z0->max_health;
            }
            if (z2 != 0) {
                s2 = z2->health * 100 / z2->max_health;
            } else {
                s2 = s1;
            }
            calcRank_v = (s32)((s1 + s2) / 2.0);
            GameMode.f40 = calcRank(calcRank_v);
            if (GameMode.f40 != 0) SeOn(0x57);
        }
        if (bpTm.b > ZOIDS_BP_FINISH) {
            return 1;
        }
    }
    return 0;
}
#endif

#ifdef ZOIDS_PORT64
void voiceSet_vs3(s32 who)
{
    s32 vc;
    s32 i;
    ZoidState *z;
    if (vOn44 == 0) {
        if (GameMode.game_type == 4) {
            TeaBgm(who == 1 ? 9 : 10);
            i = 75;
            vc = who < 2 ? 1 : 2;
            camVoiceOn(i, vc);
            OSReport(lit_902, i, vc);
        }
        if (GameMode.game_type == 1 || GameMode.game_type == 3) {
            TeaBgm(who == 1 ? 9 : 10);
            if (who == 1) {
                zdVoiceSc(&Zoid[zb_local_voice_slot()], 7);
            } else {
                for (i = 1; i < 16; i++) {
                    z = &Zoid[i];
                    if (z->joint == 0 || (u8)z->slot == Zoid[0].slot) {
                        continue;
                    }
                    break;
                }
                if (i != 16) {
                    zdVoiceSc(&Zoid[i], 7);
                }
            }
        }
        if (GameMode.game_type == 2) {
            TeaBgm(9);
            zdVoiceSc(&Zoid[who != 1], 7);
        }
        if (GameMode.game_type == 5) TeaBgm(9);
        vOn44 = 1;
    }
}
#endif

#ifdef ZOIDS_PORT64
void zdOnGround_vs3(ZoidState *zoid)
{
    if (zoid->joint != 0) {
        zdSetXYZ(zoid);
        sMakeMatrix(zoid->joint);
    }
}
#endif

#ifdef ZOIDS_PORT64
s32 fixGet_vs3(void)
{
    s32 sum = 0;
    fix = (FixData *)fixt;
    u8 *p = (u8 *)fix + 4;
    for (s32 i = 0; i < fix->size; ++i)
        sum += p[i];
    ZeroMemory(&GameMode, 0x50);
    ZeroMemory(IveSaveFlag, SAVE_REC_SIZE);
    for (s32 i = 0; i < 5; ++i)
        ZeroMemory(IveSave + i * SAVE_REC_SIZE, SAVE_REC_SIZE);
    if (fix->sum != sum)
        return 0;
    // VS3: unsure: fixPut still writes the BL GameMode-sized layout.
    MemCpy((u8 *)fix + 8, &GameMode, 0x50);
    MemCpy((u8 *)fix + 0x58, IveSaveFlag, SAVE_REC_SIZE);
    MemCpy((u8 *)fix + 0x58 + SAVE_REC_SIZE, IveSave, SAVE_REC_SIZE);
    MemCpy((u8 *)fix + 0x58 + 2 * SAVE_REC_SIZE, IveSave + SAVE_REC_SIZE, SAVE_REC_SIZE);
    MemCpy((u8 *)fix + 0x58 + 3 * SAVE_REC_SIZE, IveSave + 4 * SAVE_REC_SIZE, SAVE_REC_SIZE);
    return 1;
}
#endif
}
#endif
