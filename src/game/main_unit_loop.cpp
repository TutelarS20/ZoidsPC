extern "C" {
#pragma readonly_strings on
#pragma dont_inline on
#pragma bool off
#include "main_unit_internal.h"

#pragma force_active on
extern "C++" { namespace main_unit_loop_detail {
u64 str_1070[32];
u64 str0_1087[32];
u64 str1_1088[32];
u64 strS_1089[32];
u64 strF0_1090[32];
u64 strF1_1091[32];
u16 str_1121[25];
extern const u32 lit_1047[7] = {
    0x000001E0, 0x000001E0, 0x00000384, 0x00000384, 0x00000384, 0x000001E0, 0x000001E0, 
};
extern const char lit_1308[20] = "#\x83Q\x81[\x83\x80\x83X\x83^\x81[\x83g!! \n";
extern const char lit_1309[17] = "stage/st%02d.dat";
extern const char lit_1310[21] = "stage/skymap%02d.dat";
extern const char lit_1311[20] = "stage not found %d ";
extern const char lit_1314[59] = "wp act no set     ---------------------------------------\n";
extern const char lit_1315[52] = "game0 ---- start voice----------------------------\n";
extern const char lit_1316[62] = "game0 ---- start voice end----------------------------------\n";
extern const char lit_1317[51] = "game0 ---- init----------------------------------\n";
extern const char lit_1318[60] = "main loop start   ----------------------------------------\n";
extern const char lit_1319[13] = "gameEndF=%d\n";
extern const char lit_1321[10] = "C %8f d%d";
extern const char lit_1322[10] = "D %8f v%d";
extern const char lit_1323[34] = "mem Sd%2dM%4dK,Us%2dM%4dK byte(s)";
extern const char lit_1324[25] = "gameEndF=9 tm=%d pA=%s \n";
} }
#pragma force_active off
using namespace main_unit_loop_detail;
#pragma dont_inline off
void game0(void)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { game0_vs3(); return; }
#endif
    u32 frameCnt;
    s32 drawCnt;
    s32 skip;
    s32 drawn;
    u32 last;
    s32 waitCnt;
    u32 tick0;
    u32 prev;
    u32 tick;
    s32 drawFps;
    s32 waitFps;
    s32 stage;
    s32 bpcnt;
    s32 skip0;
    s32 prevbp;
    s32 cnt5;
    char path[80];
    s32 ok;
    s32 k;
    s32 t;
    Ctl3 *ctrl ; struct ZoidState *zoid;
    s32 f;
    s32 cnt;
    Ctl3 *ctrl2;
    s32 vt;
    s32 d84;
    s32 d80;
    s32 i;
    s32 j ; struct ZoidState *z;
    Cam3 *cam;
    ZoidState *cz;
    s32 idx;
    s32 i2;
    static s32 bak[1] = {-1};

    skip0 = 0;
    skip = 0;
    drawn = 0;
    gameEndTm = 0;
    gameEndF = 0;
    sMissileEpilogue();
    sEffectEpilogue();
    OSReport(lit_1308);
    vOn44 = 0;
    stage = HSD_Rand() % 17 + 1;
    if (GameMode.game_type == 1) {
        stage = mgI.f2AD4;
        GameMode.f28 = stage;
    }
    if (GameMode.game_type == 4) {
        stage = mgI.f2AD4;
        GameMode.f28 = stage;
    }
    stage = mgI.f2AD4;
    GameMode.f28 = stage;
    stage = GameMode.f28;
    ok = 1;
    sprintf(path, lit_1309, stage);
    if (fexistU(path, 0) == 0) {
        ok = 0;
    }
    sprintf(path, lit_1310, stage);
    if (fexistU(path, 0) == 0) {
        ok = 0;
    }
    if (ok == 0) {
        sprintf(path, lit_1311, stage);
        putErr(path);
        OSReport("%s \n", path);
        stage = 3;
    }
    LoadStageNow(stage);
    if (fogG != 0) {
        setClear(fogG->color);
    }
    ZoidInitAll();
#ifdef PORT_GAME_API
    port_game_api_battle_setup();
#endif
    ZoidCalcAll();
#ifdef PORT_GAME_API
    port_game_api_battle_stats();
#endif
    ZoidVoiceScript();
    for (i = 1; i < 16; i++) {
        Zoid[i].slot = i & 1;
    }
    for (i = 0; i < 16; i++) {
        j = 0;
        z = &Zoid[i];
        if (z->joint != (void *)0) {
            ctrl = (Ctl3 *)z->anim_data;
            zdSearchPosPoly(z);
            if (0.0f == z->heading) {
                z->heading = 0.0349065848f;
            }
            zdOnGround(z);
            zdCoStartPos(z);
            zdCoStartPos(z);
            for (k = 0; k < 9; k++) {
                zdWeaponChg(z);
                if (z->selected_weapon_mount == -1) {
                    break;
                }
                t = ctrl->w[z->selected_weapon_mount];
                if (t == 2 || t == 2) {
                } else {
                    break;
                }
            }
        }
    }
#ifdef ZOIDS_PORT64
    battle_frame_debug_enemies(i, k, z);
#endif
    ZoidAmbientSetSkyAll();
    for (i = 0; i < 16; i++) {
        aiPrologue(i);
    }
    sCameraPurge();
    if (GameMode.game_type == 2) {
        sCamNN = 2;
    } else {
        sCamNN = 1;
    }
    if (sCamNN == 2) {
        sCamNS2 = VsMode == 0;
        if (sCamNS2 != 0) {
            sCameraSetHalf2(&sCamera[0], 1);
            sCameraSetHalf2(&sCamera[1], 0);
        } else {
            sCameraSetHalf(&sCamera[0], 1);
            sCameraSetHalf(&sCamera[1], 0);
        }
        sCamera[0].lights = Sky->lights;
        sCamera[1].lights = Sky->lights;
        sCameraTargetZoid(&sCamera[0], &Zoid[0]);
        sCameraTargetZoid(&sCamera[1], &Zoid[1]);
        sDispLoadParts(2, 0);
    } else {
        sCameraSetNormal(&sCamera[0]);
        sCamera[0].lights = Sky->lights;
        sCameraTargetZoid(&sCamera[0], &Zoid[0]);
        sDispLoadParts(1, 0);
    }
    for (i = 0; i < 4; i++) {
        cam = &sCamera[i];
        if (cam->cobj != (void *)0 && (cz = cam->zoid) != (void *)0) {
            for (j = 0; j < 3; j++) {
                cam->v1f0[j] = 100.0f + cz->position[j];
                cam->v208[j] = 100.0f + cz->position[j];
                cam->v214[j] = 100.0f + cz->position[j];
            }
        }
    }
    gameStartF = 1;
    if (GameMode.game_type == 9) {
        gameStartF = 0;
    }
    gameStartTm = 0;
    sCameraSetShadowAll();
    HSD_VISetBlack(0);
    ZoidSetAnim(&Zoid[0], 1);
    ZoidSetAnim(&Zoid[1], 1);
    ZoidSetAnim(&Zoid[2], 1);
    ZoidSetAnim(&Zoid[3], 1);
    ZoidSetAnim(&Zoid[4], 1);
    ZoidSetAnim(&Zoid[5], 1);
    ZoidSetAnim(&Zoid[6], 1);
    ZoidSetAnim(&Zoid[7], 1);
    sEffectPrologue();
    sMissilePrologue();
    sLsrPrologue();
    for (i = 0; i < 16; i++) {
        zoid = &Zoid[i];
        if (zoid->joint != 0) {
            ctrl2 = (Ctl3 *)zoid->anim_data;
            zoid->weapon_mount = -1;
            idx = 9;
            for (cnt = 0; cnt < 10; cnt++, idx--) {
                if (idx < 0) {
                    idx = 9;
                }
                if (zoid->weapon_mounts[idx].active != 0) {
                    if (ctrl2 == 0) {
                        break;
                    }
                    f = ctrl2->w[idx];
                    if (f != 2) {
                        break;
                    }
                }
            }
            zoid->selected_weapon_mount = idx;
        }
    }
    OSReport(lit_1314);
    tick0 = VIGetRetraceCount();
    prev = tick0;
    tick = tick0;
    winF = 0;
    GameMode.f3C = -1;
    frameCnt = 0;
    drawCnt = 0;
#ifdef ZOIDS_PORT64
    /* never set before the frame loop: 'last' decides whether the first frame is drawn and the
       others only feed the debug fps display */
    last = VIGetRetraceCount();
    waitCnt = 0;
    drawFps = 0;
    waitFps = 0;
#endif
    OSReport(lit_1315);
    camVoiceOn(Zoid[0].person, 2);
    OSReport(lit_1316);
    gameTime = 36180;
    if (GameMode.game_type == 2 || GameMode.game_type == 3) {
        vt = VsTimeTBL[VsTime];
        if (vt == -1) {
            gameTime = -1;
        } else {
            gameTime = vt * 60 * 60 + 59;
        }
    }
    if (GameMode.game_type == 4 || GameMode.game_type == 1) {
        gameTime = mgI.f308A * 60;
        if (gameTime == 0) {
            gameTime = 36180;
        } else {
            gameTime = gameTime + 59;
        }
    }
    if (GameMode.game_type == 9) {
        gameTime = -1;
    }
#ifdef ZOIDS_PORT64
    battle_frame_debug_timer();
#endif
    OSReport(lit_1317);
    GameMode.win = 0;
    gameEndF = 0;
    GameMode.f30 = 0;
    gametime = 0;
    bpTm.a = 0;
    bpTm.b = 0;
    AreaIn = 0;
    AreaIn2 = 0;
    skip0 = 0;
    bpcnt = 0;
    cnt5 = 0;
    prevbp = 0;
    gameContinueTm = 660;
    IntSePrologue();
    dspLoadF = 0;
    OSReport(lit_1318);
    while (1) {
        if (GameMode.f44 == 2) {
            break;
        }
        if (GameMode.f44 == 1 && (gametime > 3600 || gameEndF != 0)) {
            break;
        }
        HSD_PerfInitStat();
        HSD_PerfSetStartTime();
        vsyncN++;
        sPadAll();
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
        port_dbg_menu_battle_begin_frame();
#endif
        camTmp = sCamera;
        game1();
        if (bak[0] != gameEndF) {
            OSReport(lit_1319, gameEndF);
        }
        bak[0] = gameEndF;
        if (gameEndF == 0 && gameStartF == 0) {
            gametime++;
        } else {
            Zoid[0].rumble_timer = 0;
            Zoid[1].rumble_timer = 0;
            *(u8 *)(sPad1 + 0x84) = 0;
            *(u8 *)(sPad2 + 0x84) = 0;
        }
        j = ~ ~ bak[8];
        i2 = ~ ~ j;
        j = ~gameEndF;
        i = j + i2;
        if (gameEndF == 5) {
            Tbl7 tbl = *(const Tbl7 *)lit_1047;
            cnt5++;
            if (cnt5 > tbl.v[GameMode.game_type]) {
                gameEndF = 6;
            }
            if (GameMode.game_type == 2 || GameMode.game_type == 3 || GameMode.game_type == 4) {
                if (cnt5 > 120) {
                    j = 0;
                    if (*(s8 *)(sPad1 + 0x5d) != 0) {
                        gameEndF = 6;
                    }
                    if (GameMode.game_type == 2) {
                        if (*(s8 *)(sPad2 + 0x5d) != 0) {
                            gameEndF = 6;
                        }
                    }
                }
            }
        }
        if (gameEndF == 4) {
            winF = gameWin();
            gameEndF = 5;
            voiceSet(winF);
            if (winF == 1) {
                Zoid[0].field_1CB0 = 50;
                sCamera[0].f2F9 = 1;
            }
            if (winF == 3 && GameMode.game_type == 2) {
                Zoid[1].field_1CB0 = 50;
                sCamera[1].f2F9 = 1;
            }
        }
        HSD_PerfSetCPUTime();
        camTmp = sCamera;
        prev = tick;
        tick = VIGetRetraceCount();
        if (normLineDEBUG != 0) {
            s32 d;
            s32 e;
            C4 c1 = {0, 255, 0, 255};
            C4 c2 = {100, 255, 100, 200};
            C4 c3 = {255, 100, 100, 255};
            d = tick - prev;
            if (d < 0) {
                d = 0;
            }
            if (d > 10) {
                d = 10;
            }
            e = d * 4;
            if (e > 20) {
                e = 20;
            }
            for (i = 0; i < e; i++) {
                ((char *)str_1070)[i] = ' ';
            }
            ((char *)str_1070)[e] = 0;
        }
        if (normLineDEBUG != 0) {
            s32 n;
            s32 m;
            s32 nm;
            s32 a0 = 0;
            s32 a1 = -220;
            s32 a2 = -600;
            C4 e1 = {0, 255, 0, 255};
            C4 e2 = {200, 255, 100, 100};
            C4 e3 = {255, 200, 100, 100};
            C4 e4 = {255, 0, 0, 100};
            C4 e5 = {0, 0, 0, 0};
            C4 e6 = {0, 0, 0, 255};
            f32 y;
            f32 x;
            f32 scale;
            scale = 20.0f;
            y = HSD_PerfLastStat.draw_time;
            x = HSD_PerfLastStat.cpu_time;
            n = x * scale;
            m = y * scale;
            if (n > 20) {
                n = 20;
            }
            if (m > 20) {
                m = 20;
            }
            nm = n + m;
            if (nm > 20) {
                nm = 20;
            }
            for (i2 = 0; i2 < n; i2++) {
                ((char *)str0_1087)[i2] = ' ';
            }
            ((char *)str0_1087)[i2] = 0;
            for (i2 = 0; i2 < m; i2++) {
                ((char *)str1_1088)[i2] = ' ';
            }
            ((char *)str1_1088)[i2] = 0;
            for (i2 = 0; i2 < (s32)scale; i2++) {
                ((char *)strS_1089)[i2] = ' ';
            }
            ((char *)strS_1089)[i2] = 0;
            sprintf((char *)strF0_1090, lit_1321, x, drawFps);
            sprintf((char *)strF1_1091, lit_1322, y, waitFps);
        }
        {
            void *ptrs[1024];
            C4 c1 = {200, 255, 200, 255};
            C4 c2 = {0, 0, 0, 50};
            C4 c3 = {0, 0, 255, 255};
            C4 c4 = {255, 0, 0, 100};
            s32 m1;
            s32 m2;
            s32 flag;
            s32 lim;
            s32 p;
            flag = 0;
            lim = 1024;
#ifdef ZOIDS_PORT64
            /* the free-memory meter fills each heap with 64 KB blocks every frame: on the port
               heaps are host memory and never run out, so it would take 2 x 64 MB per frame to
               measure the result it always gets (all 1024 blocks) */
            m1 = (lim << 6) - 0x6000;
            m2 = (lim << 6) - 0x6000;
            (void)ptrs;
            if (0)
#endif
            {
            for (p = 0; p < lim; p++) {
                ptrs[p] = 0;
            }
            for (p = 0; p < lim; p++) {
                ptrs[p] = OSAllocFromHeap(HSD_GetHeap(), 0x10000);
                if (ptrs[p] == (void *)0) {
                    break;
                }
            }
            m1 = p << 6;
            for (p = 0; p < lim; p++) {
                if (ptrs[p] != 0) {
                    HSD_Free(ptrs[p]);
                }
            }
            if (m1 >= 0x6000) {
                m1 -= 0x6000;
            }
            if (m1 <= 0x400) {
                flag = 1;
            }
            for (p = 0; p < lim; p++) {
                ptrs[p] = 0;
            }
            for (p = 0; p < lim; p++) {
                ptrs[p] = OSAllocFromHeap(usrHeap, 0x10000);
                if (ptrs[p] == (void *)0) {
                    break;
                }
            }
            m2 = p << 6;
            for (p = 0; p < lim; p++) {
                if (ptrs[p] != 0) {
                    OSFreeToHeap(usrHeap, ptrs[p]);
                }
            }
            if (m2 >= 0x6000) {
                m2 -= 0x6000;
            }
            }
            if (m2 <= 0x2000) {
                flag = 1;
            }
            sprintf((char *)str_1121, lit_1323, m1 / 1024, m1 & 0x3ff, m2 / 1024, m2 & 0x3ff);
        }
        pause = 0;
        for (;;) {
            s32 draw;
            u32 now;
            frameCnt++;
            if (frameCnt >= 60) {
                drawFps = drawCnt;
                frameCnt = 0;
                drawCnt = 0;
                waitFps = waitCnt;
                waitCnt = 0;
            }
            now = VIGetRetraceCount();
            if (skip > 100) {
                skip--;
            }
            draw = 0;
            if (drawn > 2) {
                draw = 1;
            }
            if (now - last < 2 || draw != 0) {
                for (i = 0; i < 4; i++) {
                    camTmp = &sCamera[i];
                    draw1(i == 0);
                }
                sPutFontAllNn();
                HSD_VICopyXFB(0);
                HSD_VISetXFBDrawDone();
                drawn = 0;
                drawCnt++;
            } else {
                skip = 200;
                drawn++;
            }
            if (VIGetRetraceCount() - last < 2) {
                waitCnt++;
                VIWaitForRetrace();
            }
            IntSeClear();
            last = now;
            HSD_PerfSetDrawTime();
            HSD_PerfSetTotalTime();
            if (gameEndF < 1 && gameStartF == 0) {
                s32 oldpause;
                oldpause = pause;
                if (*(s8 *)(sPad1 + 0x63) != 0) {
                    if (pause == 0) {
                        pause = 1;
                    } else if (pause == 1) {
                        pause = 0;
                    }
                }
                if (GameMode.game_type == 2 && *(s8 *)(sPad2 + 0x63) != 0) {
                    if (pause == 0) {
                        pause = 2;
                    } else if (pause == 2) {
                        pause = 0;
                    }
                }
                if (oldpause != pause) {
                    SeOn(0x6c);
                }
            }
            if (pause != 0) {
                HSD_AudioSFXKeyOffAll();
                sDispPauseProc();
                HSD_PerfInitStat();
                HSD_PerfSetStartTime();
                vsyncN++;
                Zoid[0].rumble_timer = 0;
                Zoid[1].rumble_timer = 0;
                *(u8 *)(sPad1 + 0x84) = 0;
                *(u8 *)(sPad2 + 0x84) = 0;
                *(u8 *)(sPad3 + 0x84) = 0;
                *(u8 *)(sPad4 + 0x84) = 0;
                Zoid[0].rumble_timer = 0;
                Zoid[1].rumble_timer = 0;
                sPadAll();
                HSD_PerfSetCPUTime();
                continue;
            }
#ifdef ENABLE_DEBUG_MENU
            if (port_dbg_menu_battle_hold_pause(gameEndF < 8 && GameMode.f44 != 2)) continue;
#endif
            break;
        }
        (void)(tick + 1);
        i = gameEndF + (j = 0);
        if (gameEndF == 12) {
            break;
        }
        if (gameEndF == 8) {
            HSD_AudioSFXKeyOffAll();
            IntSeClose();
            switch (GameMode.game_type) {
            case 1:
                if (winF == 2 || winF == 3) {
                    *(u8 *)(sPad1 + 0x5d) = 0;
                    gameContinueTm = 660;
                    gameEndF = 9;
                    GameMode.win = 3;
                    sPadAll();
                } else {
                    gameEndF = 11;
                    GameMode.win = 2;
                    d84 = 0;
                    d80 = 0;
                    for (i = 0; i < 6; i++) {
                        bp[i] = 0;
                        (bp + 6)[i] = 0;
                    }
                    if (gameTime > 0) {
                        bp[0] = gameTime / 60 * 10;
                    }
                    if (bp[0] > 9999) {
                        bp[0] = 9999;
                    }
                    bp[1] = Zoid[0].health;
                    if (Zoid[2].joint != 0) {
                        bp[2] = Zoid[2].health;
                    } else {
                        bp[2] = Zoid[0].max_health;
                    }
                    bp[3] = Zoid[0].field_1DC8;
                    bp[4] = Zoid[0].field_1DCC;
                    bp[5] = 0;
                }
                break;
            case 4:
                gameEndF = 12;
                GameMode.win = winF == 1 ? 2 : 3;
                break;
            default:
                gameEndF = 12;
                GameMode.win = winF == 1 ? 2 : 3;
                break;
            }
        }
        if (gameEndF == 9) {
            OSReport(lit_1324, gameContinueTm, *(s8 *)(sPad1 + 0x5d) ? "On" : "Of");
            gameContinueTm--;
            if (gameContinueTm <= 0) {
                gameContinueTm = 0;
                gameEndF = 12;
            }
            if (gameContinueTm % 60 == 0 && gameContinueTm != 0) {
                SeOn(gameContinueTm <= 240 ? 0x91 : 0x90);
            }
            if (*(s8 *)(sPad1 + 0x59) != 0 || *(s8 *)(sPad1 + 0x5a) != 0) {
                s32 old = GameMode.win;
                if (*(s8 *)(sPad1 + 0x59) != 0) {
                    GameMode.win = 3;
                } else {
                    GameMode.win = 0;
                }
                if (old != GameMode.win) {
                    SeOn(0x6f);
                }
            }
            if (*(s8 *)(sPad1 + 0x5d) != 0) {
                gameContinueTm = 0;
                gameEndF = 10;
                SeOn(0x10);
            }
        }
        if (gameEndF == 11) {
            if (GameMode.game_type == 1) {
                if (GameMode.win == 2) {
                    if (putBP()) {
                        if (GameMode.map != 11) {
                            TEA_VoiceOn(15, 97);
                        }
                        gameEndF = 13;
                    } else {
                        bpcnt++;
                        if (bpcnt > 15 && prevbp != bp[11]) {
                            bpcnt = 0;
                            TEA_SeKeyOn(0x21f, (u8)TEA_SEVOL, 64, 64);
                            OSReport("b");
                            prevbp = bp[11];
                        }
                    }
                    GameMode.f34 = bp[11];
                } else {
                    gameEndF = 12;
                }
            } else {
                gameEndF = 12;
            }
        }
        if (gameEndF == 13) {
            bpTm.b++;
            if (bpTm.b > 720) {
                gameEndF = 12;
            }
        }
    }
#ifdef ZOIDS_PORT64
    port_env_battle_end();
#endif
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
    port_dbg_menu_battle_end();
#endif
    HSD_FogSet(0);
    clearBlack();
    IntSeClose();
    VIWaitForRetrace();
    IntSeClear();
    IntSeClose();
    VIWaitForRetrace();
    IntSeClear();
    VIWaitForRetrace();
    VIWaitForRetrace();
    VIWaitForRetrace();
    GameMode.f30 = gametime / 60;
    *(u8 *)(sPad1 + 0x84) = 0;
    *(u8 *)(sPad2 + 0x84) = 0;
    *(u8 *)(sPad3 + 0x84) = 0;
    *(u8 *)(sPad4 + 0x84) = 0;
    for (i = 0; i < 16; i++) {
        aiEpilogue(i);
    }
    sEffectEpilogue();
    sLsrEpilogue();
    sMissilePurgeAll();
    sMissileEpilogue();
    sDispPurgeParts();
    sCameraPurge();
    for (i = 0; i < 16; i++) {
        ZoidState *z2;
        z2 = &Zoid[i];
        if (z2->joint != (void *)0) {
            sWeaponUnMountAll(z2);
        }
    }
    ZoidPurgeAll();
    PurgeStageData();
    HSD_AudioSFXKeyOffAll();
    psKillAllGenerator();
    psKillAllParticle();
    clearBlack();
    fogG = 0;
    HSD_FogSet(0);
    (void)(d84 + 1);
    TeaBgm(-1);
    gClear();
}
#undef lit_1312
#define lit_1312 "%s \n"
#undef lit_1325
#define lit_1325 "On"
#undef lit_1326
#define lit_1326 "Of"
#undef lit_1327
#define lit_1327 "b"
#pragma readonly_strings off
}
