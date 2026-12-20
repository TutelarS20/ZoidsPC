#include "battle_simulation.h"
#include "../../port/game/battle_session.h"
extern "C" {
#pragma readonly_strings on
#pragma dont_inline on
#pragma bool off
#include "main_unit_internal.h"
#include "battle_control.h"
#include "../ai/battle_ai.h"
#include "../../port/src/net_zoids.h"
#include "../../port/src/net_squad_garage.h"
#include "../../port/src/port_online_result.h"
#include "../../port/src/net_zoids_rewards.h"
#include "../../port/game/net_zoids_vfx.h"
#include "../../port/game/net_zoids_load.h"
#include "../../port/game/net_zoids_visual.h"
#include "../../port/include/port_host.h"
#include "../../port/src/net_internal.h"
#include "../../port/src/port_debug.h"
int port_net_mission_player_zoid(int role);
void port_net_log_mission_weapons(int zoid, const char *source);
void sDispResultStep_vs3(int previous, int phase, int rate);
u32 battle_sim_tick;

using namespace main_unit_loop_detail;
#pragma dont_inline off
#ifdef ZOIDS_PORT64
static void setBpTBL_vs3(void)
{
    if (GameMode.game_type != 1 && GameMode.game_type != 4) return;
    GameMode.win = 2;
    for (s32 i = 0; i < 12; ++i) bp[i] = 0;
    zoids_bp_rows(bp, gameTime, Zoid[0].health, Zoid[2].joint ? Zoid[2].health : Zoid[0].max_health / 2,
                  Zoid[0].field_1DC8, Zoid[0].field_1DCC);
}

static s32 searchEndVs4p_vs3(void)
{
    s32 count[10] = {0}, health[10] = {0}, average[10] = {0};
    for (s32 i = 0; i < 10; ++i) bp4pNm[i] = 1;
    for (s32 i = 0; i < 16; ++i) {
        if (Zoid[i].joint) {
            s32 team = Zoid[i].slot;
            ++count[team];
            health[team] += Zoid[i].health;
        }
    }
    for (s32 i = 0; i < 10; ++i)
        if (count[i]) average[i] = health[i] / count[i];
    for (s32 pass = 0; pass < 16; ++pass)
        for (s32 i = 0; i < 10; ++i)
            if (count[i])
                for (s32 j = 0; j < 10; ++j)
                    if (count[j] && i != j && bp4pNm[i] == bp4pNm[j]) {
                        if (average[j] < average[i]) ++bp4pNm[j];
                        else if (average[i] < average[j]) ++bp4pNm[i];
                    }
    s32 leaders = 0;
    for (s32 i = 0; i < 10; ++i) {
        if (!count[i]) bp4pNm[i] = 0;
        else if (bp4pNm[i] == 1) ++leaders;
    }
    s32 winner = calcEndVs4p_vs3();
    if (winner != 99 && winner != 0) return winner - 1;
    if (leaders == 1)
        for (s32 i = 0; i < 10; ++i)
            if (bp4pNm[i] == 1) return i;
    return -1;
}

static void motWinSet4p_vs3(void)
{
    s32 winner = searchEndVs4p_vs3();
    GameMode.vs3_mode_14 = winner;
    for (s32 i = 0; i < 4; ++i)
        if (Zoid[i].joint && Zoid[i].slot == winner) {
            Zoid[i].field_1CB0 = 50;
            sCamera[i].f2F9 = 1;
        }
}

static void motWinSetN_vs3(void)
{
    if (winF == 1) {
        Zoid[0].field_1CB0 = 50;
        sCamera[0].f2F9 = 1;
    }
    if (sCamNN == 1 && mgP && winF == 3 && mgP->pad3093)
        sCamera[0].f2FA = 1;
    if (winF == 3 && GameMode.game_type == 2) {
        Zoid[1].field_1CB0 = 50;
        sCamera[1].f2F9 = 1;
    }
    if (winF == 1 && GameMode.game_type == 5)
        for (s32 i = 0; i < 4; ++i)
            if (!Zoid[i].death_started) {
                Zoid[i].field_1CB0 = 50;
                sCamera[i].f2F9 = 1;
            }
}

static void motWinSet_vs3(void)
{
    if (GameMode.game_type == 5) motWinSet4p_vs3();
    else motWinSetN_vs3();
}

void game0_vs3(void)
{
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

    battle_sim_tick = 0;
    gametime = 0;
    battle_ai_seed(*__hsd_rand_seed_hold);
    const bool zoids_battle_attempt = net_zoids_session() &&
                                      GameMode.game_type == 1;
    const bool mission_lan = net_mission() == 21 && net_role() != 0 &&
                             GameMode.game_type == 4 && GameMode.map == 21;
    const bool mission_flow = mission_lan && net_mission_flow_enabled();
    const int battle_local_player = zoids_battle_attempt
        ? zoids_lobby_player() : -1;
    ZoidsNetPrepare battle_attempt;
    const bool battle_attempt_valid = zoids_battle_attempt &&
        zoids_lobby_attempt(&battle_attempt, 0);
    unsigned humans = 0;
    if (battle_attempt_valid) {
        for (unsigned slot = 0; slot < ZOIDS_NET_MAX_SLOTS; ++slot)
            if (zoids_roster_identity_for_slot(slot) >= 0) humans |= 1u << slot;
    }
    battle_set_coop_humans(humans);
    const BattleSession session{zoids_battle_attempt, mission_flow, battle_local_player,
                                battle_attempt_valid ? battle_attempt.attempt_id : 0};
    if (battle_attempt_valid) port_battle_loading_begin();
    if (mission_flow) mission_arena_begin();

    skip0 = 0;
    skip = 0;
    drawn = 0;
    GameMode.vs3_mode_14 = -1;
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
    const bool vs1Stage = stage >= 110 && stage <= 130;
    const s32 sourceStage = vs1Stage ? stage - 110 : stage;
    ok = 1;
    sprintf(path, vs1Stage ? "vs1/stage/st%02d.dat" : lit_1309, sourceStage);
    if (fexistU(path, 0) == 0) {
        ok = 0;
    }
    sprintf(path, vs1Stage ? "vs1/stage/skymap%02d.dat" : lit_1310, sourceStage);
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
    if (GameMode.game_type != 5 && !zoids_battle_attempt) {
        for (i = 1; i < 16; i++)
            Zoid[i].slot = i & 1;
    }
#ifdef ZOIDS_PORT64
    if (net_mission_active()) {
        int valid = 1;
        const int host_zoid = port_net_mission_player_zoid(1);
        const int join_zoid = port_net_mission_player_zoid(2);
        if (host_zoid < 0 || join_zoid < 0 || host_zoid == join_zoid)
            valid = 0;
        if (host_zoid >= 0 && host_zoid < 16) Zoid[host_zoid].slot = 0;
        if (join_zoid >= 0 && join_zoid < 16) Zoid[join_zoid].slot = 0;
        for (i = 0; i < 2; ++i) {
            const int zi = i == 0 ? host_zoid : join_zoid;
            const char *source = i == 0 ? "GameZoid" :
                (net_story_role() ? "GameZoid[1]" : "MapUnit[2]");
            ZoidState *player = zi >= 0 && zi < 16 ? &Zoid[zi] : &Zoid[0];
            if (!player->joint || (net_mission() == 21 && player->type != 63) || player->slot != 0)
                valid = 0;
            OSReport("LAN: post-init role=%s zoid=%d pad=%d team=%d species=%d source=%s\n",
                     i == 0 ? "host" : "join", zi, i, player->slot,
                     player->type, source);
            OSReport("LAN: mission human Zoid[%d] role=%s species=%d team=%d\n",
                     zi, i == 0 ? "host" : "join", player->type, player->slot);
            port_net_log_mission_weapons(zi, source);
        }
        for (i = 3; i < 16; i += 2)
            if (Zoid[i].joint && Zoid[i].slot != 1) valid = 0;
        if (!valid) port_fatal("LAN: mission players/genes not uniquely allied");
    }
#endif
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
    if (GameMode.game_type == 5) {
        sCamNN = 4;
    } else {
        sCamNN = (net_mission_active() || GameMode.game_type == 2) ? 2 : 1;
    }
    if (zoids_battle_attempt) {
        zoids_bind_attempt_cameras();
    } else if (net_mission_active()) {
        sCamNS2 = 0;
        /* Both co-op pilots need an independent, full-screen camera.  The
           camera count is a render layout here, not a human/AI roster. */
        sCameraSetNormal(&sCamera[0]);
        sCameraSetNormal(&sCamera[1]);
        sCamera[0].lights = Sky->lights;
        sCamera[1].lights = Sky->lights;
        sCameraTargetZoid(&sCamera[0], &Zoid[port_net_mission_player_zoid(1)]);
        sCameraTargetZoid(&sCamera[1], &Zoid[port_net_mission_player_zoid(2)]);
        OSReport("LAN: mission camera=0 pad=0 zoid=%d ai_active=%d\n",
                 port_net_mission_player_zoid(1),
                 *(s32 *)((u8 *)&Zoid[port_net_mission_player_zoid(1)] + 0x21D8));
        OSReport("LAN: mission camera=1 pad=1 zoid=%d ai_active=%d\n",
                 port_net_mission_player_zoid(2),
                 *(s32 *)((u8 *)&Zoid[port_net_mission_player_zoid(2)] + 0x21D8));
        sDispLoadParts(2, 0);
    } else if (sCamNN == 4) {
        for (i = 0; i < 4; ++i) {
            sCameraSetQuat(&sCamera[i], i);
            if (i >= 2 && !Zoid[i].joint) ZoidInit(&Zoid[i], 199);
            sCamera[i].lights = Sky->lights;
            sCameraTargetZoid(&sCamera[i], &Zoid[i]);
        }
        sDispLoadParts(2, 0);
    } else if (sCamNN == 2) {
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
    camVoiceOn(Zoid[zb_local_voice_slot()].person, 2);
    OSReport(lit_1316);
    gameTime = 36180;
    if (GameMode.game_type == 2 || GameMode.game_type == 3 || GameMode.game_type == 5) {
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
    bpTm.a = 0;
    bpTm.b = 0;
    AreaIn = 0;
    AreaIn2 = 0;
    skip0 = 0;
    bpcnt = 0;
    cnt5 = 0;
    battle::ResultTransition transition;
    const bool trace_solo = GameMode.game_type == 1 && !zoids_battle_attempt &&
                            net_role() == NET_OFF && port_dbg_int("solo_trace");
    int traced_pause = 0;
    int previous_filter = 0;
    prevbp = 0;
    gameContinueTm = 660;
    IntSePrologue();
    dspLoadF = 0;
    OSReport(lit_1318);
    if (mission_flow) mission_arena_ready();
    bool loading = battle_attempt_valid && zoids_commit_attempt_roster(&battle_attempt);
    // Draw count and viewport count differ per machine. Keep render RNG
    // consumption out of the next authoritative tick.
    u32 world_seed = *__hsd_rand_seed_hold;
    unsigned warmup_frames = 0;
    long long previous_intro_frame = 0;
    if (zoids_battle_attempt && !loading) {
        OSReport("ZOIDS BATTLE: post-load roster rejected\n");
        zoids_lobby_cancel();
    }
    while (1) {
        if (!mission_flow && GameMode.f44 == 2) {
            break;
        }
        if (!mission_flow && GameMode.f44 == 1 && !port_menu_scene_active() &&
            (gametime > 3600 || gameEndF != 0)) {
            break;
        }
        HSD_PerfInitStat();
        HSD_PerfSetStartTime();
        vsyncN++;
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
        if (battle_attempt_valid || mission_flow) {
            // Both peers already agree on the attempt and arena configuration.
            const int seed = battle_attempt_valid
                ? ((battle_attempt.digest[0] << 8 | battle_attempt.digest[1]) ^ battle_attempt.attempt_id) & 4095
                : -1;
            port_battle_visual_begin_frame(seed);
        }
#endif
        const BattleAction action = session.poll(loading);
        if (action == BattleAction::Exit) break;
        const bool standard = session.standard();
        const bool simulate = action == BattleAction::Host || action == BattleAction::Local;
        // Sample once, then commit exactly one tick or present a replica.
        if (standard || simulate) {
            sPadAll();
            if (standard && port_menu_scene_active() && port_menu_scene_input()) break;
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
            if (standard) port_dbg_menu_battle_begin_frame();
#endif
            camTmp = sCamera;
            if (simulate) {
                ++battle_sim_tick;
                if (GameMode.game_type == 2) zb_update_camera_projections();
                const u32 view_seed = *__hsd_rand_seed_hold;
                *__hsd_rand_seed_hold = world_seed;
                game1();
                world_seed = *__hsd_rand_seed_hold;
                *__hsd_rand_seed_hold = view_seed;
                if (battle::playing(gameStartF, gameEndF)) {
                    ++gametime;
                    if (trace_solo && gametime % 60 == 0)
                        OSReport("SOLO: tick=%d timer=%d hp=%d\n", gametime, gameTime, Zoid[0].health);
                }
            } else if (action == BattleAction::Present) {
                port_net_replica_step();
            }
        }
        // Classic VS mirrors the result animation. Only authority owns the clock.
        if (standard && (simulate || (action == BattleAction::Present && !net_mission_active()))) {
            if (bak[0] != gameEndF) {
                OSReport(lit_1319, gameEndF);
            }
            bak[0] = gameEndF;
            if (!battle::playing(gameStartF, gameEndF)) {
                Zoid[0].rumble_timer = 0;
                Zoid[1].rumble_timer = 0;
                *(u8 *)(sPad1 + 0x84) = 0;
                *(u8 *)(sPad2 + 0x84) = 0;
            }
            if (simulate && gameEndF == 5) {
                Tbl7 tbl = *(const Tbl7 *)lit_1047;
                tbl.v[5] = 900;
                cnt5++;
                if (cnt5 > tbl.v[GameMode.game_type]) {
                    gameEndF = 6;
                }
                if (GameMode.game_type == 2 || GameMode.game_type == 3 || GameMode.game_type == 4 || GameMode.game_type == 5) {
                    if (cnt5 > 120) {
                        j = 0;
                        if (GameMode.game_type == 5 && (sPad2[0x5d] || sPad3[0x5d] || sPad4[0x5d])) gameEndF = 6;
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
            if (simulate && gameEndF == 4) {
                winF = gameWin();
                if (trace_solo) OSReport("SOLO: result=%d timer=%d\n", winF, gameTime);
                gameEndF = 5;
                voiceSet(winF);
                motWinSet_vs3();
            }
        }
        if (action == BattleAction::Host) {
            // Classic LAN only draws one camera. Populate every pilot's
            // sight projection for the next tick, even on skipped draws.
            if (standard) zb_update_camera_projections();
            port_net_after_step();
        }
        // Keep the snapshot boundary unchanged. Only authority advances
        // the result clock; replicas animate the phase received from it.
        if (standard && (simulate || action == BattleAction::Present)) {
            if (simulate)
                gameEndF = transition.before_draw(gameEndF, GameMode.game_type);
            sDispResultStep_vs3(previous_filter, gameEndF, transition.rate(GameMode.game_type));
            previous_filter = gameEndF;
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
            const bool paced = zoids_battle_attempt && !loading && !gameStartF && !gameEndF;
            if (now - last < (paced ? 1u : 2u) || draw != 0) {
                // Draw the local camera under the opaque loading overlay during
                // its fade. Only tag frames for reveal once the fade is complete.
                const bool warming = loading && zb_intro_ready(battle_attempt.attempt_id, battle_local_player);
                if (warming && port_battle_fade_ready()) {
                    port_scene_fade_record();
                    loading = false;
                    OSReport("ZOIDS BATTLE: reveal player=%d intro=%d warmup=%u\n",
                             battle_local_player, gameStartTm, warmup_frames);
                }
                if (loading && !warming) {
                    HSD_StartRender(0);
                    HSD_EndRender();
                } else {
                    if (zoids_battle_attempt && gameStartF == 1) {
                        const long long stamp = port_ticks();
                        const long long gap = stamp - previous_intro_frame;
                        if (previous_intro_frame && gap > 25 * 40500LL)
                            OSReport("ZOIDS BATTLE: intro gap_ms=%d tick=%d after_hidden=%d\n",
                                     (int)(gap / 40500), gameStartTm, warming);
                        previous_intro_frame = stamp;
                        if (loading) ++warmup_frames;
                    }
                    for (i = 0; i < 4; i++) {
                        camTmp = &sCamera[i];
#ifdef ZOIDS_PORT64
                        if (port_net_draw_camera(i)) continue;
#endif
                        draw1(i != sCamNN - 1);
                    }
                    sPutFontAllNn();
                }
                HSD_VICopyXFB(0);
                HSD_VISetXFBDrawDone();
                drawn = 0;
                drawCnt++;
            } else {
                skip = 200;
                drawn++;
            }
            if (paced) {
                last = port_vi_finish_step(last, drawn == 0);
            } else {
                if (VIGetRetraceCount() - last < 2) {
                    waitCnt++;
#ifdef __ANDROID__
                    // Offline draws can cross the next retrace on mobile.
                    // Count that interval instead of waiting another 16.7 ms.
                    if (!mission_flow && !zoids_battle_attempt)
                        port_vi_finish_step(now, drawn == 0);
                    else
#endif
                        VIWaitForRetrace();
                }
                last = now;
            }
            IntSeClear();
            HSD_PerfSetDrawTime();
            HSD_PerfSetTotalTime();
            if (mission_flow || zoids_battle_attempt)
                break; /* Online profiles never enter legacy pause handling. */
            if (gameEndF < 1 && gameStartF == 0 && !port_menu_scene_active()) {
                s32 oldpause;
                oldpause = pause;
                u8 *pads[4] = {sPad1, sPad2, sPad3, sPad4};
                s32 players = GameMode.game_type == 5 ? 4 : (GameMode.game_type == 2 ? 2 : 1);
                for (s32 player = 0; player < players; ++player) {
                    if (pads[player][0x63]) {
                        if (pause == player + 1) pause = 0;
                        else if (pause == 0 && (player == 0 || !*(s32 *)((u8 *)&Zoid[player] + 0x21D8))) /* ai_active */
                            pause = player + 1;
                    }
                }
                if (oldpause != pause) {
                    SeOn(0x6c);
                }
            }
            if (trace_solo && traced_pause != pause) {
                traced_pause = pause;
                OSReport("SOLO: pause=%d tick=%d timer=%d hp=%d\n", pause, gametime, gameTime, Zoid[0].health);
            }
            if (pause != 0) {
                HSD_AudioSFXKeyOffAll();
                sDispPauseProc();
                HSD_PerfInitStat();
                HSD_PerfSetStartTime();
                vsyncN++;
                Zoid[0].rumble_timer = 0;
                Zoid[1].rumble_timer = 0;
                Zoid[2].rumble_timer = 0;
                Zoid[3].rumble_timer = 0;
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
        if (mission_flow || zoids_battle_attempt)
            continue; /* Skip legacy end, BP and Continue. */
        if (simulate)
            gameEndF = transition.after_draw(gameEndF, GameMode.game_type);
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
                    d84 = 0;
                    d80 = 0;
                    setBpTBL_vs3();
                }
                break;
            case 4:
                if (net_mission() == 21 && net_role() != 0 &&
                    GameMode.game_type == 4 && GameMode.map == 21) {
                    GameMode.win = 0;
                    gameEndF = 12;
                    break;
                }
                gameEndF = 12;
                GameMode.win = winF == 1 ? 2 : 3;
                if ((!mgP || !mgP->f321C) && GameMode.win != 3) {
                    gameEndF = 11;
                    setBpTBL_vs3();
                    d84 = d80 = 0;
                }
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
            if (net_mission() == 21 && net_role() != 0 &&
                GameMode.game_type == 4 && GameMode.map == 21) {
                gameEndF = 12;
            }
        }
        if (gameEndF == 11) {
            if (GameMode.game_type == 1 || GameMode.game_type == 4) {
                if (GameMode.win == 2) {
                    if (mgP && mgP->f321C) {
                        gameEndF = 12;
                    } else {
                    if (putBP()) {
                        if (GameMode.game_type == 1) {
                            if (GameMode.map != 9) TEA_VoiceOn(15, 1);
                            gameEndF = 13;
                        } else {
                            gameEndF = 12;
                        }
                        IveSave[0x1c7f] = (u8)GameMode.f3C;
                        IveSave[0x1c7e] += IveSave[0x1c7f];
                        IveSave[0x8f3e] += IveSave[0x1c7f];
                        IveSave[0x8f3f] = IveSave[0x1c7f];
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
                    }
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
    if (zoids_battle_attempt) {
        port_battle_fade_end();
        port_zoids_result_clear();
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
    if (zoids_battle_attempt ? battle_local_player > 0 : net_role() == 2) zb_clear_beams();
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
    dspLoadF = 1;
}
#endif
#pragma readonly_strings off
}
