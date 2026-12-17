#ifdef ZOIDS_PORT64
#include "battle_simulation.h"
#endif
extern "C" {
#pragma readonly_strings on
#pragma dont_inline on
#pragma bool off
#include "main_unit_internal.h"

s32 bp4pNm[10];
#pragma force_active on
#ifdef ZOIDS_PORT64
__declspec(section ".rodata") extern const char lit_902[21] = "chara =%d , vc =%d \n";
#else
namespace { __declspec(section ".rodata") extern const char lit_902[21] = "chara =%d , vc =%d \n"; }
#endif
#pragma force_active off
s32 sortEndVs4p(void)
{
    // VS3: unsure: the decomp also accumulates fields at +0x20F8 and +0x1E6C, but neither affects its rank result.
    s32 count[10] = {0};
    s32 health[10] = {0};
    s32 bp_score[10] = {0};
    s32 unused_health[10] = {0};
    s32 average[10] = {0};
    s32 leaders = 0;
    s32 team;
    s32 i;
    s32 j;
    s32 pass;

    for (i = 0; i < 10; ++i) bp4pNm[i] = 1;
    for (i = 0; i < 16; ++i) {
        if (Zoid[i].joint != 0) {
            team = Zoid[i].slot;
            ++count[team];
            health[team] += Zoid[i].health;
            bp_score[team] += Zoid[i].kills;
            if (Zoid[i].death_started == 0) ++unused_health[team];
        }
    }
    for (i = 0; i < 10; ++i)
        if (count[i] != 0) average[i] = health[i] / count[i];
    for (pass = 0; pass < 16; ++pass) {
        for (i = 0; i < 10; ++i) {
            if (count[i] == 0) continue;
            for (j = 0; j < 10; ++j) {
                if (count[j] != 0 && i != j && bp4pNm[i] == bp4pNm[j]) {
                    if (average[j] < average[i]) ++bp4pNm[j];
                    else if (average[i] < average[j]) ++bp4pNm[i];
                }
            }
        }
    }
    for (i = 0; i < 10; ++i) {
        if (count[i] == 0) bp4pNm[i] = 0;
        else {
            if (bp4pNm[i] == 1) ++leaders;
            OSReport("grp=%d nm=%d\n", i, bp4pNm[i]);
        }
    }
    OSReport("No.1 grp N =%d\n", leaders);
    return leaders;
}
s32 calcEndBattle(void)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) return calcEndBattle_vs3();
#endif
    ZoidState *first = &Zoid[0];
    s32 player_slot = first->slot;
    s32 i;
    s32 opponent_alive = 0;

    for (i = 0; i < 16; i++) {
        ZoidState *zoid = &Zoid[i];
        if (zoid->joint != 0 && zoid->slot != player_slot) {
            if (zoid->death_started == 0) {
                opponent_alive = 1;
            }
        }
    }
    if (first->death_started == 0) {
        if (opponent_alive != 0) {
            return 0;
        }
        return 1;
    }
    if (opponent_alive != 0) {
        return 3;
    }
    return 2;
}
f32 calcPer(ZoidState *zoid)
{
    f32 max_health = zoid->max_health;
    f32 health = zoid->health;

    if (0.0f == health) {
        return 0.0f;
    }
    if (0.0f == max_health) {
        return 100.0f;
    }
    return (100.0f * health) / max_health;
}

s32 suddenDeath(ZoidState *a, ZoidState *b)
{
    f32 per_a;
    f32 per_b;

    if (gameTime != 0) {
        return 0;
    }
    per_a = calcPer(a);
    per_b = calcPer(b);
    if (per_a == per_b) {
        return 2;
    }
    if (per_a > per_b) {
        return 1;
    }
    return 3;
}

s32 calcEndVsMan(void)
{
    s32 flags = 0;
    ZoidState *z0 = &Zoid[0];
    ZoidState *z1 = &Zoid[1];
    if (GameMode.f3C == -1) {
        if (z0->death_started == 0 && z0->field_1D74 != 0) {
            flags |= 1;
        }
        if (z1->death_started == 0 && z1->field_1D74 != 0) {
            flags |= 2;
        }
        if (flags != 0) {
            if (flags & 1) {
                GameMode.f3C = 0;
            }
            if (flags & 2) {
                GameMode.f3C = 1;
            }
            if (flags == 3) {
                GameMode.f3C = 99;
            }
        }
    }
    if (GameMode.f3C != -1) {
        if (GameMode.f3C == 0) {
            return 1;
        }
        if (GameMode.f3C == 1) {
            return 3;
        }
        return 2;
    }
    if (z0->death_started == 0) {
        if (z1->death_started != 0) {
            return 1;
        }
    } else {
        if (z1->death_started == 0) {
            return 3;
        }
        return 2;
    }
    return suddenDeath(z0, z1);
}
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

s32 calcEndMission(void)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) return calcEndMission_vs3();
#endif
    ZoidState *other;
    s32 i;
    s32 slot;
    s32 alive;
    ZoidState *zoid;
    ZoidState *partner;
    ZoidState *first;
    f32 dx;
    f32 dz;
    f32 dist;

    first = &Zoid[0];
    zoid = first;
    if ((partner = &Zoid[2])->joint == 0)
        partner = 0;
    slot = first->slot;
    if (first->death_started != 0)
        return 3;
    switch (mgI.condition) {
    case 3:
        if (partner != 0 && partner->slot == slot && partner->death_started != 0)
            return 3;
        break;
    case 4:
        for (i = 1; i < 16; i++) {
            other = &Zoid[i];
            if (other->joint != 0 && other->slot == slot && other->type == mgI.type && other->death_started != 0)
                return 3;
        }
    case 5:
        for (i = 1; i < 16; i++) {
            other = &Zoid[i];
            if (other->joint != 0 && other->slot != slot && other->type == mgI.type)
                break;
        }
        if (i == 16)
            break;
        dx = other->position[0] - mgI.hold_x;
        dz = other->position[2] - mgI.hold_z;
        dist = sqrtf(dx * dx + dz * dz);
        if (dist < mgI.hold_radius)
            AreaIn2 = 1;
        if (AreaIn2 != 0)
            return 3;
        break;
    }
    switch (mgI.kind) {
    case 0:
        for (i = 0, alive = 0; i < 16; i++) {
            other = &Zoid[i];
            if (other->joint != 0 && other->slot != slot && other->death_started == 0)
                alive++;
        }
        if (alive == 0)
            return 1;
        break;
    case 1:
        if (grdObjAlive(mgI.id) == 0)
            return 1;
        break;
    case 2:
        for (i = 1, alive = 0; i < 16; i++) {
            other = &Zoid[i];
            if (other->joint != 0 && other->slot != slot && other->type == mgI.id) {
                alive++;
                if (other->health <= mgI.health)
                    return 1;
            }
        }
        break;
    case 7:
        for (i = 1; i < 16; i++) {
            zoid = &Zoid[i];
            if (zoid->joint != 0 && zoid->slot == slot && zoid->type == mgI.id)
                break;
        }
        if (i == 16)
            break;
    case 3:
        dx = zoid->position[0] - mgI.x;
        dz = zoid->position[2] - mgI.z;
        dist = sqrtf(dx * dx + dz * dz);
        if (dist < mgI.radius)
            AreaIn = 1;
        if (AreaIn != 0)
            return 1;
        break;
    case 4:
        if (first->kills >= mgI.kills)
            return 1;
        break;
    case 5:
        if (gameTime == 0)
            return 1;
        break;
    case 6:
        for (i = 1, alive = 0; i < 16; i++) {
            other = &Zoid[i];
            if (other->joint != 0 && other->slot != slot && other->type == mgI.id && other->death_started == 0)
                alive++;
        }
        if (alive == 0)
            return 1;
        break;
    }
    return 0;
}
#pragma dont_inline on
s32 calcEnd(void)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) return calcEnd_vs3();
#endif
    switch (GameMode.game_type) {
    case 1:
        return calcEndBattle();
    case 2:
        return calcEndVsMan();
    case 3:
        return calcEndVsMan();
    case 4:
        return calcEndMission();
    default:
        return calcEndBattle();
    }
}

s32 gameEnd(void)
{
    s32 result;

    result = calcEnd();
#ifdef ZOIDS_PORT64
    gameTime = battle::remaining(gameTime, gameStartF == 0 && gameTime > 0 && battle_frame_timer_running());
#else
    if (gameStartF == 0 && gameTime > 0) --gameTime;
#endif
    if (gameTime == 0) {
        return 1;
    }
    if (result != 0) {
        return 1;
    }
    return 0;
}
s32 gameWin(void)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) return gameWin_vs3();
#endif
    s32 result = 0;

    result = calcEnd();
    if (result == 0) {
        return 2;
    }
    return result;
}
void game1(void)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { game1_vs3(); return; }
#endif
    s32 i;
    ZoidState *z;
    ZoidState *zoid;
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
        ZoidAI();
    }
    if (gameEndF <= 5) {
        for (i = 0; i < 4; i++) {
            camTmp = &sCamera[i];
            if (gameStartF == 0) {
                if (camTmp->f2F9) {
                    camOnWin(camTmp);
                } else if (camTmp->f2FA) {
                    camOnScope(camTmp);
                } else {
                    sCameraON(camTmp);
                }
            } else {
                camOnStart(camTmp);
            }
        }
    }
    if (gameEndF <= 3) {
        switch (gameStartF) {
        case 0:
            break;
        case 1:
            gameStartTm++;
            if (gameStartTm == 0x3c) {
                zdVoiceSc(Zoid, 2);
            }
            if (gameStartTm > 0x12c) {
                gameStartTm = 0;
                gameStartF = 0;
                for (i = 0; i < 4; i++) {
                    if (sCamera[i].cobj != 0) {
                        zoid = sCamera[i].zoid;
                        if (zoid != 0 && zoid->joint != 0) {
                            zdLinierTm(zoid, 0x78);
                            ZoidSetAnim(zoid, 1);
                            zdLinierTm(zoid, 0x78);
                            zoid->action = 0;
                            zoid->field_1CB0 = 0;
                        }
                    }
                }
            }
            break;
        }
        camTmp = sCamera;
        ZoidLen();
        ZoidAllAnim();
        ZoidAllMat();
        ZoidAllMove();
        grdObjAnim();
        grdObjTest();
        sMissileMove();
        psInterpretParticles(0);
        psExecGenerator(0);
        ZoidSearchTop();
        ZoidAllPutXZ();
        ZoidAllMat();
        sWeaponAnimAll();
        ZoidWeaponActLoop();
        sLsrMove();
        ZoidZdCoObjBodyAll();
        ZoidCoObjAll();
        ZoidZdAll();
        sWeaponMoveAll();
        sEffectAnimAll();
        ZoidAllSmoke();
        sCameraShadowAll();
        sDispAnim();
        if (gameEnd() != 0 && gameEndF == 0) {
            gameEndF = 1;
        }
        if (gameEndF != 0) {
            if ((u32)gameEndTm == 1) {
                if (GameMode.game_type == 1 || GameMode.game_type == 2 || GameMode.game_type == 3) {
                    SeOn(0x74);
                }
            }
            gameEndTm++;
            if ((u32)gameEndTm > 0xb4) {
                if (gameEndF == 1) {
                    gameEndF = 2;
                    TeaBgm(-1);
                }
            } else if (Zoid[0].field_1D6C != 0) {
                gameEndTm = 0x12c;
            }
        } else {
            gameEndTm = 0;
        }
    }
}
s32 putBP(void)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) return putBP_vs3();
#endif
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
    z2 = &Zoid[2];
    if (z2->joint == 0) {
        z2 = 0;
    }
    if (z2 != 0 && z2->max_health == 0) {
        z2 = 0;
    }
    fin = 0;
    if (bpTm.a == 0) {
        return 0;
    }
    if (bpTm.a < 0x3c) {
        bpTm.a = bpTm.a + 1;
        GameMode.f40 = 0;
        bpTm.b = 0;
    } else {
        i = 0;
        cnt = 0;
        for (; i < 5; i++) {
            for (j = 0; j < 5; j++) {
                if ((bp + 6)[i] < bp[i]) {
                    (bp + 6)[i]++;
                    if (*(s8 *)(sPad1 + 0x42) != 0) {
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
                s2 = 100;
            }
            calcRank_v = (s32)((s1 + s2) / 2.0);
            rank = 5;
            if (calcRank_v >= 40) {
                rank = 4;
            }
            if (calcRank_v >= 60) {
                rank = 3;
            }
            if (calcRank_v >= 80) {
                rank = 2;
            }
            if (calcRank_v >= 90) {
                rank = 1;
            }
            GameMode.f40 = rank;
        }
        if (bpTm.b > 0x12c) {
            return 1;
        }
    }
    return 0;
}
#ifndef ZOIDS_PORT64
namespace { extern const char lit_902[21]; }
#endif
void voiceSet(s32 who)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { voiceSet_vs3(who); return; }
#endif
    s32 vc;
    s32 i;
    ZoidState *z;
    if (vOn44 == 0) {
        if (GameMode.game_type == 4) {
            TeaBgm(who == 1 ? 9 : 10);
            if ((s32)IveSave[__builtin_offsetof(GameSaveRecord, country)] == 1) {
                i = 42;
            } else {
                i = 41;
            }
            if (who <= 1) {
                vc = 83;
            } else {
                vc = 84;
            }
            camVoiceOn(i, vc);
            OSReport(lit_902, i, vc);
        }
        if (GameMode.game_type == 1 || GameMode.game_type == 3) {
            TeaBgm(who == 1 ? 9 : 10);
            if (who == 1) {
                zdVoiceSc(&Zoid[0], 7);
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
        }
        vOn44 = 1;
    }
}
#pragma readonly_strings off
}
