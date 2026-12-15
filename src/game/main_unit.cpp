extern "C" {
#pragma readonly_strings on
#pragma dont_inline on
#pragma bool off
#include "main_unit_internal.h"
s32 offShadow;
#pragma force_active on
s32 aram_block[16];
GameMode3 GameMode;
s32 bp[12];
#pragma force_active off
void batFlag(void)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { batFlag_vs3(); return; }
#endif
    s32 n;
    s32 idx;
    s32 bit;
    if (GameMode.game_type == 1 && winF == 1) {
        n = GameMode.f24 + GameMode.map * 3;
        idx = n / 8 + 10;
        bit = n % 8;
        (IveSaveFlag + idx)[__builtin_offsetof(GameSaveRecord, system_flags)] |= bitTBL[bit];
        OSReport("clear battle %d=====================flag[%d]=%02X \n", n, idx, (s8)(IveSaveFlag + idx)[__builtin_offsetof(GameSaveRecord, system_flags)]);
    }
    (void)n; (void)n; (void)n; (void)idx; (void)idx;
}
#undef lit_1352
#define lit_1352 "clear battle %d=====================flag[%d]=%02X \n"
namespace { extern const f32 lit_1354[1]; }
void mainLoop(void)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { mainLoop_vs3(); return; }
#endif
    ModelArchive *arc;
    ModelArchive *arc2;
    s32 k;
    F1 b;
    F1 a = *(const F1 *)lit_1354;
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
    jobjFilter[0] = (HSD_JObj *) CopyJoint2(dspFilter, 0);
    jobjFilter[1] = (HSD_JObj *) CopyJoint2(dspFilter, 0);
    jobjFilter[2] = (HSD_JObj *) CopyJoint2(dspFilter, 0);
    ZoidPrologue();
    GameZoidInit();
    sCamNN = 1;
    sCamNN2 = 2;
    sWeaponPrologue();
    zDispCursorPrologue();
    sZoidHG = 1;
    HSD_SetZSortMode(0, 0);
    HSD_StateInvalidate(-1);
    sZoidHG = 1;
    lastGame = 0;
    OSReport("GameMode.gametime=%d\n", GameMode.f30);
    debugFileUnPurgeList();
    if (fogG != 0) {
        HSD_FogSet(0);
    }
    sPadRep = 1;
    ttlMain();
    if (GameMode.game_type == 9) {
        GameMode.f44 = 1;
    } else {
        GameMode.f44 = 0;
    }
    sPadRep = 0;
    debugFileUnPurgeList();
    TeaBgm(-1);
    debugFileUnPurgeList();
    HSD_VISetBlack(0);
    OSReport("type=%d , stg=%d \n", GameMode.game_type, GameMode.map);
    if (GameMode.game_type == 1) {
        loadMapInfo();
    }
    if (GameMode.game_type == 9) {
        for (k = 0; rdMapInfo(2, HSD_Randi(100)) == (void *)0; k++) {
        }
    }
    GameMode.f34 = 0;
    HSD_SetZSortMode(1, 1);
    zDispCursorEpilogue();
    TeaBgm(-1);
    HSD_StateInvalidate(-1);
    sZoidHG = 0;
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
        OSReport("the end of the mission \n");
    } else {
        TeaBgm(mgI.f3092);
        dspLoadF = 1;
        game0();
        batFlag();
    }
    if (GameMode.game_type == 1 && GameMode.map == 11 && winF == 1) {
        Epilogue();
        GameMode.win = 2;
    }
    if (GameMode.game_type == 2 || GameMode.game_type == 3) {
        dspLoadF = 1;
    }
    waitV(3);
    GameMode.f38 = 0;
    if (GameMode.game_type == 9) {
#ifdef ZOIDS_PORT64
        GameMode.f38 = 1;
#else
        resetSkipOp();
#endif
    }
    if (GameMode.game_type == 9 && GameMode.f44 == 2) {
        GameMode.f38 = 1;
    }
    GameMode.f44 = 0;
    TeaBgm(-1);
    waitV(3);
    sWeaponEpilogue();
    ZoidEpilogue();
    jobjUnrefAll(jobjFilter[2]);
    jobjFilter[2] = 0;
    jobjUnrefAll(jobjFilter[1]);
    jobjFilter[1] = 0;
    jobjUnrefAll(jobjFilter[0]);
    jobjFilter[0] = 0;
    PurgeArc2(dspFilter);
    dspFilter = 0;
    ascEpilogue();
    HSD_VISetBlack(0);
    sReadPre();
#ifdef ZOIDS_PORT64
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
#undef lit_1399
#define lit_1399 "game loop start ================================\n================================\n===========================\n=====================================\n"
#undef lit_1400
#define lit_1400 "debug/c_.dat"
#undef lit_1401
#define lit_1401 "filter/filter.dat"
#undef lit_1402
#define lit_1402 "GameMode.gametime=%d\n"
#undef lit_1403
#define lit_1403 "type=%d , stg=%d \n"
#undef lit_1404
#define lit_1404 "epilogue?---------------\n"
#undef lit_1405
#define lit_1405 "GameStartMain\n"
#undef lit_1406
#define lit_1406 "the end of the mission \n"
#undef lit_1407
#define lit_1407 "stream off \n"
#undef lit_1408
#define lit_1408 "audio off \n"
#undef lit_1409
#define lit_1409 "key off\n"
#undef lit_1410
#define lit_1410 "--------- main loop end ---------\n"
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

void draw1(s32 first_camera)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { draw1_vs3(first_camera); return; }
#endif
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
    if (nowShadow == 0) {
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
        HSD_ShadowSetActive(camTmp->shadow, shadow_mode != PORT_DBG_SHADOW_OFF && shadow_mode != PORT_DBG_SHADOW_CSM);
#else
        HSD_ShadowSetActive(camTmp->shadow, 1);
#endif
    }
    HSD_StartRender(first_camera ? 3 : 0);
#ifdef ENABLE_DEBUG_MENU
    port_dbg_menu_apply_freecam(camTmp);
#endif
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
    battle_frame_camera_lighting();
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
        battle_frame_post_camera();
#endif
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
        port_dbg_menu_sky_begin_camera(camTmp, sCamNN == 1 ? 1 : 0);
        if (sCamNN != 1 || !port_dbg_menu_sky_enabled()) {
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
            sMissileLight();
            HSD_LObjSetupInit(camTmp->cobj);
        }
        grdDisp();
#ifdef ENABLE_DEBUG_MENU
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
        sLsrDisp();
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
        if (fogG) {
            HSD_FogSet(0);
        }
        if (fogG) {
            HSD_FogSet(0);
        }
        if (normLineDEBUG) {
            ZoidAllDBG();
        }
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
        sMissileDisp();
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
#if defined(ZOIDS_PORT64) && (defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY))
    battle_frame_csm(shadow_mode);
#endif
#ifdef ZOIDS_PORT64
    port_env_draw(camTmp->cobj, Sky ? Sky->models[0] : 0, camTmp->lights, fogG,
                  sCamNN == 1 && camTmp == sCamera);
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
    sDisp(camTmp);
    HSD_StateInvalidate(-1);
    if (fogG) {
        HSD_FogSet(0);
    }
    putErrInt();
    sPutFontAllN();
    HSD_StateInvalidate(-1);
    HSD_EndRender();
    HSD_ShadowSetActive(camTmp->shadow, 0);
}
#pragma dont_inline on
#undef lit_819
#define lit_819 "jobj.h"
#undef lit_820
#define lit_820 "jobj"
void zdOnGround(ZoidState *zoid)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) {
        zdOnGround_vs3(zoid);
        return;
    }
#endif
    s32 i;
    f32 v[3];
    if (zoid->joint != 0) {
        zoid->position[1] = 100.0f + zdColPosY(zoid->position, 0);
        zoid->position[1] = 1.0f + zdColPosY(zoid->position, 0);
        for (i = 0; i < 3; i++) {
            v[i] = zoid->position[i];
        }
        zoid->position[1] = 100.0f;
        v[1] = v[1] - 100.0f;
        zoid->position[1] = 0.1 + zdColPosY(zoid->position, 0);
        zdSetXYZ(zoid);
        sMakeMatrix(zoid->joint);
    }
}
#pragma force_active on
ModelArchive *dspLoad;
s32 normLineDEBUG;
s32 ctrlZoid;
s32 AreaIn;
s32 AreaIn2;
s32 vOn44;
FixData *fix;
s32 lastGame;
namespace { __declspec(section ".sdata2") extern const f32 lit_1354[1] = { 0.0f }; }
#pragma force_active off
#pragma readonly_strings off
}
