extern "C" {
#include "ai_unit_internal.h"
s32 aiEnemyRaderSight(s16 index, s16 dist, s16 ang)
{
    s32 result = 0;
    s32 front = 0;
    s32 wide = 0;

    if (ang > -30 && ang < 30) {
        front = 1;
    }
    if (ang > -120 && ang < 120) {
        wide = 1;
    }
    if ((s32)Tea_aidat[index].f21 == 1) {
        if (dist > 0 && dist < 9999) {
            result = 1;
        }
    }
    if ((s32)Tea_aidat[index].f23 == 1) {
        if (wide == 1) {
            if (dist <= Tea_aidat[index].f60) {
                result = 1;
            }
        } else {
            if (dist <= aiDat[index].f3E) {
                result = 1;
            }
        }
    }
    if ((s32)Tea_aidat[index].f22 == 1 && front == 1) {
        if (dist <= aiDat[index].f3E) {
            result = 1;
        }
    }
    aiDat[index].f54 = front;
    aiDat[index].f5C = wide;
    if (result == 1) {
        aiDat[index].fB6 = dist;
        aiDat[index].f3A = ang;
    }
    result = result;
    return result;
}

s32 aiObjectWall(s16 index, s16 degrees)
{
    s32 angle;

    angle = (s32)zdAI_goY(index, degrees, (f32)Tea_aidat[index].f48);
    if (angle < -Tea_aidat[index].fD0) {
        return 1;
    }
    if (angle > Tea_aidat[index].fD0) {
        return 1;
    }
    if (zdAI_goWall(index, Tea_aidat[index].f48, degrees) == 1) {
        return 1;
    }
    return 0;
}
s16 aiNoWallSetPar(s16 index, s16 step)
{
    s16 first = 0;
    s16 second = 0;
    register s16 angle = 0;
    s32 result = 0;

    for (angle = 0; angle < 190; angle += step) {
        if (aiObjectWall(index, angle) == 0) {
            AI_TRACE("[ai escape choice] z=%d angle=%d\n", index, angle);
            return angle;
        }
        if (aiObjectWall(index, -angle) == 0) {
            AI_TRACE("[ai escape choice] z=%d angle=%d\n", index, -angle);
            return -angle;
        }
    }
    aiDat[index].f70 = 0;
    aiDat[index].f34 = 0;
    return 180;
}

s32 TEA_aitypeload(s16 index, s16 type)
{
    s32 dead = 0;
    char name[0x50];
    void *data;
    s16 t = type;
    s32 length = 0;
#ifdef ZOIDS_PORT64
    const s32 profile_size = PORT_IS_VS3 && !PORT_IS_BL_CAMPAIGN ? 0x160 : 0x148;
#else
    const s32 profile_size = 0x148;
#endif

    if (index < 0 || index >= 16)
        return 0;
    /* Do not keep a profile or relay from a previous occupant. */
    ZeroMemory(&Tea_aidat[index], sizeof(Tea_aidat[index]));
    ZeroMemory(&Tea_relaydat[index], sizeof(Tea_relaydat[index]));
    /* aiPrologue() runs after ZoidInitAll(): empty slots have no joint yet. */
    if (!Zoid[index].joint)
        return 0;

    sReadPre();
    sprintf(name, "etc/ai/ai_%04d.dat", t);
    data = sReadFileLenU(name, 0, &length);
    if (data == 0 || length < profile_size) {
        if (data != 0)
            free(data);
        printf("AI-Open\202\305\202\253\202\310\202\242 %s (size %d < %d)", name, length, profile_size);
#ifdef ZOIDS_PORT64
        if (PORT_IS_VS3 && port_ai_log_enabled())
            port_ai_log("frame=%llu slot=%d event=ai_profile_load_fail type=%d size=%d need=%d\n",
                        ai_log_frame, index, type, length, profile_size);
#endif
        return 0;
    }
    s32 copy_size = profile_size;
#ifdef ZOIDS_PORT64
    /* BL profiles lack the VS III tail, but a fallback VS III profile keeps it. */
    if (PORT_IS_BL_CAMPAIGN && length >= 0x160)
        copy_size = 0x160;
#endif
    memcpy(&Tea_aidat[index], data, copy_size);
    free(data);
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3 && port_dash_log_enabled && t != 0)
        OSReport("dash-ai vs3 zoid=%d profile=%d wall=%d cooldown=%d no_step=%u drop=%d\n",
                 index, t, Tea_aidat[index].f48, Tea_aidat[index].f5C,
                 Tea_aidat[index].fCE, Tea_aidat[index].fD0);
    if (PORT_IS_VS3 && port_ai_log_enabled())
        port_ai_log("frame=%llu slot=%d event=ai_profile_load type=%d f00=%d f07=%d f09=%d f2A=%d relay=%d size=%d\n",
                    ai_log_frame, index, type, Tea_aidat[index].f00,
                    Tea_aidat[index].f07, Tea_aidat[index].f09,
                    Tea_aidat[index].f2A, Tea_aidat[index].f36, copy_size);
#endif
    printf(name);
    puts("----------------------------------AI ReLoad--");
    sReadPre();
    sprintf(name, "etc/ai/relay_%04d.dat", (&Tea_aidat[index])->f36);
    length = 0;
    data = sReadFileLenU(name, 0, &length);
    if (data == 0 || length < 0x194) {
        if (data != 0)
            free(data);
        ZeroMemory(&Tea_relaydat[index], sizeof(Tea_relaydat[index]));
        printf("Relay-Open\202\305\202\253\202\310\202\242 %s (size %d < %d)", name, length, 0x194);
#ifdef ZOIDS_PORT64
        if (PORT_IS_VS3 && port_ai_log_enabled())
            port_ai_log("frame=%llu slot=%d event=ai_relay_load_fail type=%d size=%d need=%d\n",
                        ai_log_frame, index, type, length, 0x194);
#endif
        return 0;
    }
    memcpy(&Tea_relaydat[index], data, 0x194);
    free(data);
    printf(name);
    puts("----------------------------------Relay ReLoad--");
    Tea_relaydat[index].b1 = 1;
    AI_TRACE("[ai load] z=%d type=%d relay=%d nodes=%d first=(%d,%d) route=%d probe=%d\n",
             index, type, Tea_aidat[index].f36, Tea_relaydat[index].b0,
             Tea_relaydat[index].f02[0], Tea_relaydat[index].f2A[0],
             Tea_aidat[index].f34, Tea_aidat[index].f48);
    return 1;
}
#undef lit_615
#define lit_615 "etc/ai/ai_%04d.dat"
#undef lit_616
#define lit_616 "AI-Open\x82\xc5\x82\xab\x82\xc8\x82\xa2 %s"
#undef lit_617
#define lit_617 "----------------------------------AI ReLoad--"
#undef lit_618
#define lit_618 "etc/ai/relay_%04d.dat"
#undef lit_619
#define lit_619 "Relay-Open\x82\xc5\x82\xab\x82\xc8\x82\xa2 %s"
#undef lit_620
#define lit_620 "----------------------------------Relay ReLoad--"
s16 aiEnemySearch_ReturnDistance(s32 index)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) return aiEnemySearch_ReturnDistance_vs3(index);
#endif
    s32 i = 0;
    f32 fl = 0.0f;
    s32 st1 = 0;
    s32 st0 = 0;
    s32 x = 0;
    s32 y = 0;
    s32 tgt = 0;
    s32 z = 0;
    s32 mode = 0;
    s16 rnd = (s16)(((OSGetTime() * 8) / ((__OSBusClock / 4) / 125000)) % 100);

    z = z;
    z = z;
    y = y;
    y = y;
    mode = ((ZoidAIState3 *)Zoid[index].ai)->f90;
    if (mode == 0) {
        mode = 5;
    }
    i = 0;
    if (zdAI_SearchEnemy(index) != -1 && mode >= 3) {
        for (i = 0; i < 16; i++) {
            tgt = ((ZoidAIState3 *)Zoid[index].ai)->nearest[i];
            if (tgt == -1) {
                continue;
            }
            if (Zoid[index].slot != Zoid[tgt].slot && Zoid[tgt].health > 0) {
                if (tgt == Tea_aidat[index].fD6 || (s32)Tea_aidat[index].fD5 != 1 || index == Tea_aidat[index].fD6) {
                    x = Zoid[index].distances[tgt];
                    y = 360.0 * (Zoid[index].target_angles[tgt] / 6.2831852);
                    if (y < 0) {
                        z = y + 360;
                    } else {
                        z = y;
                    }
                    if (zdAI_goWall(index, x, z) == 0) {
                        aiDat[index].fC0 = aiEnemyRaderSight(index, x, y);
                        if (aiDat[index].fC0 != 0) {
                            if (aiEnemySupplement_AfterMove(index) && aiDat[index].f82 <= 0) {
                                zdAI_SetZoid0(index, tgt);
                            }
                            aiDat[index].f42 = zdAI_AngZoidME2(tgt, index);
                            zdAI_TargetSet(index, tgt);
                            return x;
                        }
                    }
                }
            }
        }
        if (mode == 3 || mode == 4) {
            tgt = Zoid[0].target_slot == 0xff ? -1 : Zoid[0].target_slot;
            if (aiDat[index].f82 <= 0) {
                if (tgt == -1) {
                    zdAI_SetZoid0(index, 0);
                } else {
                    zdAI_SetZoid0(index, tgt);
                }
            }
            if (tgt != -1) {
                zdAI_TargetSet(index, tgt);
            }
            if (tgt == -1) {
                aiDat[index].f42 = zdAI_AngZoidME2(0, index);
            } else {
                aiDat[index].f42 = zdAI_AngZoidME2(tgt, index);
            }
            aiDat[index].fC0 = 1;
            if (tgt == -1) {
                tgt = 0;
            }
            x = Zoid[index].distances[tgt];
            y = 360.0 * (Zoid[index].target_angles[tgt] / 6.2831852);
            if (y < 0) {
                (void)0;
            }
            aiEnemyRaderSight(index, x, y);
            aiDat[index].fB6 = x;
            aiDat[index].f3A = y;
            aiDat[index].fC0 = 1;
            return x;
        }
    } else if (mode < 3) {
        tgt = Zoid[0].target_slot == 0xff ? -1 : Zoid[0].target_slot;
        if (mode == 1) {
            if (aiDat[index].f82 <= 0) {
                if (tgt == -1) {
                    zdAI_SetZoid0(index, 0);
                } else {
                    zdAI_SetZoid0(index, tgt);
                }
            }
            if (tgt != -1) {
                zdAI_TargetSet(index, tgt);
            }
            if (tgt == -1) {
                aiDat[index].f42 = zdAI_AngZoidME2(0, index);
            } else {
                aiDat[index].f42 = zdAI_AngZoidME2(tgt, index);
            }
            aiDat[index].fC0 = 1;
        }
        if (mode == 2) {
            if (aiDat[index].f82 <= 0) {
                zdAI_SetZoid0(index, 0);
            }
            if (tgt != -1) {
                zdAI_TargetSet(index, tgt);
            }
        }
        if (tgt == -1) {
            tgt = 0;
        }
        x = Zoid[index].distances[tgt];
        y = 360.0 * (Zoid[index].target_angles[tgt] / 6.2831852);
        if (y < 0) {
            (void)0;
        }
        if (mode == 1) {
            aiEnemyRaderSight(index, x, y);
        }
        if (mode == 2) {
            aiDat[index].fC0 = aiEnemyRaderSight(index, x, y);
        }
        aiDat[index].fB6 = x;
        aiDat[index].f3A = y;
        aiDat[index].fC0 = 1;
        return x;
    }
    aiDat[index].f54 = 0;
    aiDat[index].f5C = 0;
    aiDat[index].fC0 = 0;
    zdAI_TargetSet(index, -1);
    aiDat[index].f52 = 0;
    return 9999;
}

s32 aiTerritoryCheck(s32 index)
{
    f32 dist = 0.0f;
    f32 x = 0.0f;
    f32 z = 0.0f;
    s16 d = 0;

    if (Tea_aidat[index].f3A == 0) {
        return 0;
    }
    if (aiDat[index].fD0 % 10 > 5) {
        return 0;
    }
    x = (f32)Tea_aidat[index].f3C;
    z = (f32)Tea_aidat[index].f3E;
    dist = zdAI_lenPoint(index, x, z);
    d = dist;
    if (Tea_aidat[index].f3A > d) {
        return 0;
    }
    if (aiDat[index].f52 < Tea_aidat[index].f62) {
        return 0;
    }
    (f32)(Tea_aidat[index].f3A / 2);
    aiActSuspend_zoid(index);
    zdAI_goPoint(index, x, z);
    aiDat[index].f82 = 300;
    aiDat[index].f68 = 0;
    dist = dist;
    return 1;
}
s32 aiEnemySupplement_AfterMove(s16 index)
{
    if (Tea_aidat[index].f25) {
        return 1;
    }
    if (Tea_aidat[index].f27) {
        return 1;
    }
    if (Tea_aidat[index].f26) {
        return 1;
    }
    return 0;
}

static bool aiRelayPointValid(s32 count, s32 slot)
{
    return slot >= 0 && slot < count && slot < 20;
}

void aiTargetFinalDestinationMode(s16 index)
{
    s16 copy = index;
    s32 x = 0;
    s16 dead16 = 0;
    s32 z = 0;
    s32 d1 = 0;
    s32 angle = 0;
    s16 slot = 0;
    s32 d2 = 0;
    s32 d3 = 0;

    if ((s32)Tea_aidat[index].f34 == 1 && aiDat[index].fC0 == 0 &&
        (slot = aiDat[index].fAA) != -1 &&
        aiRelayPointValid(Tea_relaydat[index].b0, slot)) {
        x = Tea_relaydat[index].f02[slot];
        z = Tea_relaydat[index].f2A[slot];
        angle = zdAI_angPoint(index, (f32)x, (f32)z);
        if (angle > 180) {
            angle = angle % 180 - 180;
        }
        d1 = (s32)zdAI_lenPoint(index, (f32)x, (f32)z);
        if (aiObjectWall(index, angle) == 0) {
            aiDat[index].f82 = 120;
            aiDat[index].f30 = 120;
            aiDat[index].f68 = 0;
            if (aiZoidRunTargetAttain(index)) {
                aiZoidRun_ResetCommand(index);
            } else {
                aiZoidRun_ResetCommand(index);
            }
            return;
        }
    }
    if (aiDat[index].fC0 == 1) {
        aiDat[index].fDC = 2;
        if (!aiDontMove(index)) {
            angle = aiDat[index].f3A;
            if (aiObjectWall(index, angle) == 1) {
                aiDat[index].fC0 = 0;
                aiDat[index].fB6 = 9999;
            } else if (aiDat[index].f30 <= 0) {
                if (aiDat[index].f82 > 0) {
                    zdAI_SetLockZoid(index);
                }
                aiDat[index].f82 = 0;
                d2 = 1;
                d3 = 1;
            }
        }
    }
    slot = slot;
}
s32 aiDontMove(s32 index)
{
    if ((s32)(u8)Tea_aidat[index].f38 == 1 && Tea_aidat[index].f3A == 0) {
        return 1;
    }
    return 0;
}

void aiActOrbitChk(s32 index)
{
    s32 y = 0;
    s32 x = 0;
    s32 dist = 0;
    s32 dead = 0;

    if (aiDat[index].fC0 != 0 && Tea_aidat[index].f62 != 0 && (s32)aiDat[index].f52 >= (s32)Tea_aidat[index].f62 && Tea_aidat[index].f09 != 0) {
        dist = aiDat[index].fB6;
        if (dist <= (s32)(1.2 * (f64)aiDat[index].f3E)) {
            zdAI_pointAng(index, aiDat[index].f3A, dist, &y, &x);
            dead = 1;
            zdAI_goPoint(index, (f32)y, (f32)x);
            aiDat[index].f52 = 0;
            aiDat[index].f84 = 120;
            aiDat[index].f82 = 120;
            aiDat[index].f30 = 120;
        }
    }
}

void aiZoidRun(s16 index)
{
    s16 rnd1 = (s16)(((OSGetTime() * 8) / ((__OSBusClock / 4) / 125000)) % 20 + 90);
    s16 zero = 0;
    s16 copy = index;
    s16 motion = 0;
    s16 count = 0;
    s32 p1 = 0;
    s32 p2 = 0;
    s16 rnd2 = (s16)(((OSGetTime() * 8) / ((__OSBusClock / 4) / 125000)) % 110);
    s16 unused = 0; (void)unused;
    f32 scale = (f32)((((OSGetTime() * 8) / ((__OSBusClock / 4) / 125000)) % 40 + 80) / 100);
    s16 rx = (s16)(((OSGetTime() * 8) / ((__OSBusClock / 4) / 125000)) % 3000 - 1500);
    s16 rz = (s16)(((OSGetTime() * 8) / ((__OSBusClock / 4) / 125000)) % 6251 / 2 - 1500);
    s16 len = 0;
    s16 slot = 0;
    s16 ang = 0;
    s16 dir = 0;

    if (aiDat[index].fB8 > 0) {
        return;
    }
    if (aiDat[index].fBC == 0 && (s32)(s8)Tea_aidat[index].f34 == 1) {
        return;
    }
    if (aiDat[index].f84 > 0) {
        return;
    }
    if ((s32)(s8)Tea_aidat[index].f2B == 1) {
        if (aiDat[index].fC0 == 1) {
            return;
        }
        aiDat[index].f14 = 0;
        p1 = rnd1 * Tea_aidat[index].f30;
        ang = p1 / 100;
        p2 = rnd1 * Tea_aidat[index].f2E;
        len = p2 / 100;
        switch (aiDat[index].fC8) {
        case 0:
            aiDat[index].fC8 = 1;
            aiDat[index].fB8 = scale * Tea_aidat[index].f32;
            break;
        case 1:
            zdAI_RunAng(index, ang);
            if (rnd2 < 100 - (Tea_aidat[index].f2A + 10)) {
                aiDat[index].fC8 = 2;
            }
            aiDat[index].fB8 = len;
            break;
        case 2:
            aiDat[index].fC8 = 3;
            aiDat[index].fB8 = scale * Tea_aidat[index].f32;
            break;
        case 3:
            zdAI_RunAng(index, -ang);
            if (rnd2 < 100 - (Tea_aidat[index].f2A + 10)) {
                aiDat[index].fC8 = 0;
            }
            aiDat[index].fB8 = len;
            break;
        case 4:
            aiDat[index].fC8 = 0;
            zdAI_goPoint(index, rx, rz);
            aiDat[index].fB8 = len;
        default:
            aiDat[index].fC8 = 0;
            aiDat[index].fB8 = 0;
            break;
        }
    } else {
        if ((s32)(s8)Tea_aidat[index].f34 == 1) {
            aiDat[index].f14 = 1;
            len = Tea_relaydat[index].b1;
            count = Tea_relaydat[index].b0;
            if (aiDat[index].fAA == -1) {
                aiDat[index].fAA = slot = 0;
                if (Tea_relaydat[index].b0 > 1) {
                    aiDat[index].fAC = 1;
                } else {
                    aiDat[index].fAC = -1;
                    if ((s32)(s8)Tea_relaydat[index].b1 == 1) {
                        aiDat[index].fAC = 0;
                    }
                }
                if (aiRelayPointValid(count, slot))
                    zdAI_goPoint(index, Tea_relaydat[index].f02[slot], Tea_relaydat[index].f2A[slot]);
                aiDat[index].fBC = 0;
            } else {
                slot = aiDat[index].fAC;
                if (aiRelayPointValid(count, slot)) {
                    aiDat[index].fAA = slot;
                    zdAI_goPoint(index, Tea_relaydat[index].f02[slot], Tea_relaydat[index].f2A[slot]);
                }
                slot = aiDat[index].fAC;
                if (!aiRelayPointValid(count, slot)) {
                    if ((s32)(s8)Tea_relaydat[index].b1 == 1) {
                        aiDat[index].fAC = 0;
                    } else {
                        aiDat[index].fAC = -1;
                    }
                }
                aiDat[index].fBC = 0;
            }
        }
        if (Tea_aidat[index].f38 == 1 && aiDat[index].f14 != 2) {
            aiDat[index].f14 = 2;
            if (Tea_aidat[index].f05 == 0) {
                dir = 20;
            } else {
                dir = -20;
            }
            if (Tea_aidat[index].f3A == 0) {
                if (!aiZoidRunTargetAttain(index)) {
                    zdAI_goPoint(index, Tea_aidat[index].f3C, Tea_aidat[index].f3E);
                }
            } else {
                zdAI_rotPoint(index, Tea_aidat[index].f3C, Tea_aidat[index].f3E, Tea_aidat[index].f3A, dir);
            }
        }
        if ((s32)(s8)Tea_aidat[index].f40 == 1 && aiDat[index].f14 != 3) {
            aiDat[index].f14 = 3;
            motion = Tea_aidat[index].f42;
            if (!aiZoidRunTargetAttain(index)) {
                zdAI_goPoint(index, Tea_aidat[index].f3C, Tea_aidat[index].f3E);
            } else {
                zdAI_WaitMotion(index, motion);
            }
        }
    }
}

void aiZoidRun_ResetCommand(s16 index)
{
    s16 rnd1 = (s16)(((OSGetTime() * 8) / ((__OSBusClock / 4) / 125000)) % 20 + 90);
    s16 zero = 0;
    s16 copy = index;
    s16 motion = 0;
    s32 p1 = 0;
    s32 p2 = 0;
    s16 len = 0;
    s16 rnd2 = (s16)(((OSGetTime() * 8) / ((__OSBusClock / 4) / 125000)) % 110);
    s16 unused = 0; (void)unused;
    f32 scale = (f32)((((OSGetTime() * 8) / ((__OSBusClock / 4) / 125000)) % 40 + 80) / 100);
    s16 rx = (s16)(((OSGetTime() * 8) / ((__OSBusClock / 4) / 125000)) % 3000 - 1500);
    s16 rz = (s16)(((OSGetTime() * 8) / ((__OSBusClock / 4) / 125000)) % 6251 / 2 - 1500);
    s16 slot = 0;
    s16 count = 0;
    s16 ang = 0;
    s16 dir = 0;

    if ((s32)(s8)Tea_aidat[index].f2B == 1) {
        aiDat[index].f14 = 0;
        p1 = rnd1 * Tea_aidat[index].f30;
        ang = p1 / 100;
        p2 = rnd1 * Tea_aidat[index].f2E;
        len = p2 / 100;
        switch (aiDat[index].fC8) {
        case 0:
            zdAI_Run(index, 0);
            aiDat[index].fC8 = 1;
            aiDat[index].fB8 = scale * Tea_aidat[index].f32;
            break;
        case 1:
            zdAI_RunAng(index, ang);
            if (rnd2 < 100 - (Tea_aidat[index].f2A + 10)) {
                aiDat[index].fC8 = 2;
            }
            aiDat[index].fB8 = len;
            break;
        case 2:
            zdAI_Run(index, 0);
            aiDat[index].fC8 = 3;
            aiDat[index].fB8 = scale * Tea_aidat[index].f32;
            break;
        case 3:
            zdAI_RunAng(index, -ang);
            if (rnd2 < 100 - (Tea_aidat[index].f2A + 10)) {
                aiDat[index].fC8 = 0;
            }
            aiDat[index].fB8 = len;
            break;
        case 4:
            aiDat[index].fC8 = 0;
            zdAI_goPoint(index, rx, rz);
            aiDat[index].fB8 = len;
        default:
            aiDat[index].fC8 = 0;
            aiDat[index].fB8 = 0;
            break;
        }
    } else {
        if ((s32)(s8)Tea_aidat[index].f34 == 1) {
            if (aiDat[index].fC0 == 1) {
                return;
            }
            aiDat[index].f14 = 1;
            len = Tea_relaydat[index].b1;
            count = Tea_relaydat[index].b0;
            if (aiDat[index].fAA == -1) {
                aiDat[index].fAA = slot = 0;
                if (Tea_relaydat[index].b0 > 1) {
                    aiDat[index].fAC = 1;
                } else {
                    aiDat[index].fAC = -1;
                    if ((s32)(s8)Tea_relaydat[index].b1 == 1) {
                        aiDat[index].fAC = 0;
                    }
                }
                if (aiRelayPointValid(count, slot))
                    zdAI_goPoint(index, Tea_relaydat[index].f02[slot], Tea_relaydat[index].f2A[slot]);
                aiDat[index].fBC = 0;
            } else {
                if (aiDat[index].fAA == aiDat[index].fAC || aiDat[index].fAC == -1) {
                    if (aiDat[index].fAC == -1) {
                        if ((s32)(s8)Tea_relaydat[index].b1 == 1) {
                            aiDat[index].fAC = 0;
                        }
                    } else {
                        aiDat[index].fAC++;
                        if (!aiRelayPointValid(count, aiDat[index].fAC)) {
                            if ((s32)(s8)Tea_relaydat[index].b1 == 1) {
                                aiDat[index].fAC = 0;
                            } else {
                                aiDat[index].fAC = -1;
                            }
                        }
                    }
                }
                if (aiDat[index].fBC == 1) {
                    slot = aiDat[index].fAC;
                    if (aiRelayPointValid(count, slot)) {
                        aiDat[index].fAA = slot;
                        zdAI_goPoint(index, Tea_relaydat[index].f02[slot], Tea_relaydat[index].f2A[slot]);
                        aiDat[index].fAA = aiDat[index].fAC;
                        aiDat[index].fAC++;
                        slot = aiDat[index].fAC;
                        if (!aiRelayPointValid(count, slot)) {
                            if ((s32)(s8)Tea_relaydat[index].b1 == 1) {
                                aiDat[index].fAC = 0;
                            } else {
                                aiDat[index].fAC = -1;
                            }
                        }
                        aiDat[index].fBC = 0;
                    } else {
                        if ((s32)(s8)Tea_relaydat[index].b1 == 1) {
                            aiDat[index].fAC = 0;
                        }
                    }
                } else {
                    slot = aiDat[index].fAA;
                    if (aiRelayPointValid(count, slot))
                        zdAI_goPoint(index, Tea_relaydat[index].f02[slot], Tea_relaydat[index].f2A[slot]);
                }
            }
        }
        if ((s32)(s8)Tea_aidat[index].f38 == 1) {
            aiDat[index].f14 = 2;
            if (Tea_aidat[index].f05 == 0) {
                dir = 20;
            } else {
                dir = -20;
            }
            if (Tea_aidat[index].f3A == 0) {
                if (!aiZoidRunTargetAttain(index)) {
                    zdAI_goPoint(index, Tea_aidat[index].f3C, Tea_aidat[index].f3E);
                }
            } else {
                zdAI_rotPoint(index, Tea_aidat[index].f3C, Tea_aidat[index].f3E, Tea_aidat[index].f3A, dir);
            }
        }
        if ((s32)(s8)Tea_aidat[index].f40 == 1) {
            aiDat[index].f14 = 3;
            motion = Tea_aidat[index].f42;
            if (!aiZoidRunTargetAttain(index)) {
                zdAI_goPoint(index, Tea_aidat[index].f3C, Tea_aidat[index].f3E);
            } else {
                zdAI_WaitMotion(index, motion);
            }
        }
    }
}
s32 aiZoidRunTargetAttain(s16 index)
{
    f32 dist = 0.0f;
    f32 x = 0.0f;
    f32 z = 0.0f;
    s16 d = 0;
    s16 slot = 0;

    if ((s32)Tea_aidat[index].f34 != 1) {
        return 0;
    }
    slot = aiDat[index].fAA;
    if (!aiRelayPointValid(Tea_relaydat[index].b0, slot)) {
        return 0;
    }
    x = (f32)Tea_relaydat[index].f02[slot];
    z = (f32)Tea_relaydat[index].f2A[slot];
    dist = zdAI_lenPoint(index, x, z);
    d = dist;
    aiDat[index].fCA = d;
    AI_TRACE("[ai relay] z=%d current=%d next=%d point=(%.1f,%.1f) distance=%.1f attained=%d\n",
             index, slot, aiDat[index].fAC, x, z, dist, aiDat[index].fBC);
    if (aiDat[index].fCA <= 20) {
        if (aiDat[index].fBC == 0 &&
            ((void)((s64)(sptr)Tea_relaydat),
             (void)((s64)(sptr)Tea_relaydat),
             (void)((s64)(sptr)Tea_relaydat),
             (void)((s64)(sptr)Tea_relaydat),
             (void)((s64)(sptr)Tea_relaydat),
             (void)((s64)(sptr)Tea_relaydat),
             (void)((s64)(sptr)Tea_relaydat),
             Tea_relaydat[(s32)index].f52[slot]) != 0) {
            DEV_EXPRINT("\x91\xd2\x8b@\x83\x82\x81[\x83V\x83\x87\x83\x93\n", index);
            zdAI_WaitMotion(index, Tea_relaydat[index].f7A[slot]);
            aiDat[index].f84 = Tea_relaydat[index].fA2[slot];
        }
        aiDat[index].fBC = 1;
        return 1;
    }
    return 0;
}
#undef lit_939
#define lit_939 "\x91\xd2\x8b@\x83\x82\x81[\x83V\x83\x87\x83\x93\n"

void aiZoidRunWallEscape(s16 index)
{
    AI_TRACE("[ai escape] z=%d mode=%d obstacle=%d turning=%d timer=%d\n",
             index, Tea_aidat[index].f05, aiDat[index].f60, aiDat[index].f68, aiDat[index].f30);
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { aiZoidRunWallEscape_vs3(index); return; }
#endif
    s32 d1 = 0;
    s16 copy = index;
    s16 e1 = 0;
    s16 e2 = 0;
    s16 e3 = 0;
    s32 y = 0;
    s32 x = 0;
    s16 angle = 0;
    s16 mode = 0;
    s16 sign = 1;

    if (Tea_aidat[index].f05 == 0) {
        mode = 0;
        sign = 1;
    }
    if ((s32)Tea_aidat[index].f05 == 1) {
        mode = 1;
        sign = -1;
    }
    if ((s32)Tea_aidat[index].f05 == 2) {
        mode = 2;
    }
    if (mode == 0 || mode == 1) {
        aiDat[index].f84 = 15;
        for (angle = 30; angle < 190; angle += 10) {
            if (aiObjectWall(index, angle * sign) == 0) {
                break;
            }
        }
        zdAI_StopAngRun(index, angle * sign);
        AI_TRACE("[ai escape turn] z=%d angle=%d\n", index, angle * sign);
        aiDat[index].f30 = 20;
        aiDat[index].f84 = 15;
    }
    if (mode == 2) {
        angle = aiNoWallSetPar(index, 12);
        zdAI_pointAng(index, angle, 200, &y, &x);
        zdAI_goPoint(index, (f32)y, (f32)x);
        aiDat[index].f30 = 120;
        aiDat[index].f84 = 15;
        aiDat[index].f82 = 120;
    }
}
void aiZoidRunMode(s16 index, s16 a, s16 b, s16 c)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { aiZoidRunMode_vs3(index, a, b, c); return; }
#endif
    s16 mode = a;
    s16 s1a = 0;
    s16 s18 = 1;
    s32 x14 = 0;
    s32 x10 = 0;
    s32 err = 0;
    s16 wep = 0;
    s16 bul = 0;
    s16 sign = 0;
    s16 sign2 = 0;
    s16 len = c;
    f64 d0;
    f64 d1;
    f64 d2;
    f64 d3;
    f64 d4;
    f64 d5;
    f64 d6;
    f64 d7;

    switch (b) {
    case 0:
        if (aiDat[index].fB6 < 9999 && aiDat[index].fB6 != -1) {
            d0 = (f64)aiDat[index].f42;
            if (__fabs(d0) < 30.0) {
                if (aiDat[index].fB6 > 300) {
                    zdAI_SetLenIn(index, 250.0f);
                    zdAI_SetAngleSpd(index, -40);
                } else if (aiDat[index].fB6 > 250) {
                    zdAI_SetLenIn(index, 200.0f);
                    zdAI_SetAngleSpd(index, 40);
                } else if (aiDat[index].fB6 > 200) {
                    zdAI_SetLenIn(index, 150.0f);
                    zdAI_SetAngleSpd(index, -30);
                } else if (aiDat[index].fB6 > 150) {
                    zdAI_SetLenIn(index, 100.0f);
                    zdAI_SetAngleSpd(index, 40);
                } else if (aiDat[index].fB6 > 100) {
                    zdAI_SetLenIn(index, 80.0f);
                    zdAI_SetAngleSpd(index, -50);
                } else if (aiDat[index].fB6 > 80) {
                    zdAI_SetLenIn(index, 50.0f);
                    zdAI_SetAngleSpd(index, 50);
                } else {
                    zdAI_SetLenIn(index, 1.0f);
                    if (aiDat[index].f42 < 0) {
                        zdAI_SetAngleON(index, -80);
                    } else {
                        zdAI_SetAngleON(index, 80);
                    }
                }
            } else if (aiDat[index].f84 > 0) {
                sign = aiDat[index].fB6;
                if ((s16)aiDat[index].fB6 < aiDat[index].f3E) {
                    zdAI_SetLenIn(index, 1.0f);
                    zdAI_SetAngleON(index, 180);
                } else {
                    zdAI_SetLenIn(index, (f32)aiDat[index].f3E);
                    if (Zoid[index].health < Zoid[index].field_0150) {
                        zdAI_SetAngleSpd(index, -30);
                    } else {
                        zdAI_SetAngleSpd(index, 10);
                    }
                }
                aiDat[index].f84 = Tea_aidat[index].f5E;
                aiDat[index].f84 = 180;
            } else {
                if (aiDat[index].f30 <= 0) {
                    zdAI_SetLenIn(index, (f32)aiDat[index].f3E);
                    zdAI_SetAngleON(index, 90);
                    aiDat[index].f30 = 240;
                } else {
                    zdAI_SetLenIn(index, (f32)aiDat[index].f3E);
                    zdAI_SetAngleON(index, 270);
                }
                aiDat[index].f84 = Tea_aidat[index].f5E;
                aiDat[index].f84 = 180;
            }
        } else {
            err = 1;
        }
        break;
    case 1:
        if (aiDat[index].fB6 < 9999 && aiDat[index].fB6 != -1) {
            if (aiDat[index].f88 <= 0) {
                d1 = (f64)aiDat[index].f42;
                if (__fabs(d1) < 30.0 && aiDat[index].fB6 < 120) {
                    if (aiDat[index].fB6 > 100) {
                        if (aiDat[index].f42 < 0) {
                            zdAI_SetAngleSpd(index, -50);
                        } else {
                            zdAI_SetAngleSpd(index, 50);
                        }
                    } else {
                        if (aiDat[index].f42 < 0) {
                            zdAI_SetAngleON(index, -120);
                        } else {
                            zdAI_SetAngleON(index, 120);
                        }
                    }
                    if (aiDat[index].fB6 < 40) {
                        zdAI_SetLenOut(index, 40.0f);
                    } else if (aiDat[index].fB6 < 60) {
                        zdAI_SetLenOut(index, 60.0f);
                    } else if (aiDat[index].fB6 < 80) {
                        zdAI_SetLenOut(index, 80.0f);
                    } else if (aiDat[index].fB6 < 100) {
                        zdAI_SetLenOut(index, 100.0f);
                    } else {
                        zdAI_SetLenOut(index, 120.0f);
                    }
                } else {
                    zdAI_SetLenOut(index, 100.0f);
                    d2 = (f64)aiDat[index].f42;
                    if (__fabs(d2) > 45.0) {
                        if (aiDat[index].f42 < 0) {
                            zdAI_SetAngleON(index, -120);
                        } else {
                            zdAI_SetAngleON(index, 120);
                        }
                    } else {
                        if (aiDat[index].f42 < 0) {
                            zdAI_SetAngleON(index, -90);
                        } else {
                            zdAI_SetAngleON(index, 90);
                        }
                    }
                }
                if (aiDat[index].f84 <= 0) {
                    aiDat[index].f84 = Tea_aidat[index].f5E;
                }
            }
        } else {
            err = 1;
        }
        break;
    case 2:
        zdAI_SetLockZoid(index);
        if (Tea_aidat[index].f05 == 0) {
            zdAI_SetAngleSpd(index, -10);
        } else {
            zdAI_SetAngleSpd(index, 10);
        }
        sign = sign;
        aiDat[index].f84 = Tea_aidat[index].f5E;
        break;
    case 3:
        if (aiDat[index].f64 != 0 || zdAI_coHead(index) != 0) {
            aiZoidRunWallEscape(index);
        } else {
            aiZoidRunWallEscape(index);
        }
        aiDat[index].f84 = 15;
        break;
    case 4:
        zdAI_SetAngleON(index, 180);
        aiDat[index].f84 = 18;
        break;
    case 5:
        if (aiDat[index].fB6 < 9999 && aiDat[index].fB6 != -1) {
            wep = zdAI_WeaponGetID(index);
            bul = Tea_partsdat[wep].f5C;
            zdAI_SetLenIn(index, (f32)Tea_bulletdat[bul].f0E);
            d3 = (f64)aiDat[index].f42;
            if (!(__fabs(d3) > 45.0)) {
                if (aiDat[index].f42 < 0) {
                    zdAI_SetAngleON(index, -90);
                } else {
                    zdAI_SetAngleON(index, 90);
                }
            }
            aiDat[index].f84 = Tea_aidat[index].f5E;
        } else {
            err = 1;
        }
        break;
    case 6:
        sign = 1;
        if (aiDat[index].fD0 % 30 < 15) {
            sign = -1;
        }
        if (aiDat[index].fB6 < 9999 && aiDat[index].fB6 != -1) {
            d4 = (f64)aiDat[index].f42;
            if (__fabs(d4) < 30.0 && len + 60 < aiDat[index].fB6) {
                if (aiDat[index].fB6 > 300) {
                    zdAI_SetLenIn(index, 250.0f);
                    zdAI_SetAngleSpd(index, -40);
                } else if (aiDat[index].fB6 > 250) {
                    zdAI_SetLenIn(index, 200.0f);
                    zdAI_SetAngleSpd(index, 40);
                } else if (aiDat[index].fB6 > 200) {
                    zdAI_SetLenIn(index, 150.0f);
                    zdAI_SetAngleSpd(index, -40);
                } else if (aiDat[index].fB6 > 150) {
                    zdAI_SetLenIn(index, 100.0f);
                    zdAI_SetAngleSpd(index, 40);
                } else if (aiDat[index].fB6 > 100) {
                    zdAI_SetLenIn(index, 80.0f);
                    zdAI_SetAngleSpd(index, -50);
                } else if (aiDat[index].fB6 > 80) {
                    zdAI_SetLenIn(index, 50.0f);
                    zdAI_SetAngleSpd(index, 50);
                } else {
                    zdAI_SetLenIn(index, 1.0f);
                    if (aiDat[index].f42 < 0) {
                        zdAI_SetAngleON(index, -90);
                    } else {
                        zdAI_SetAngleON(index, 90);
                    }
                }
            } else if (aiDat[index].f84 <= 60) {
                zdAI_Look(index);
                zdAI_SetLenIn(index, 1.0f);
            } else {
                zdAI_SetLen(index, (f32)len);
                zdAI_SetAngleSpd(index, sign * 10);
            }
            if (aiDat[index].f84 <= 0) {
                aiDat[index].f84 = Tea_aidat[index].f5E;
            }
            err = 0;
        } else {
            err = 1;
        }
        break;
    case 7:
        if (aiDat[index].fB6 < 9999 && aiDat[index].fB6 != -1) {
            if (aiDat[index].f30 <= 0) {
                DEV_EXPRINT("\x8ai\x93\xac\x94\xcd\x88\xcd\x82\xd6\x88\xda\x93\xae : ", index);
                sign = aiDat[index].fB6;
                if ((s16)aiDat[index].fB6 <= aiDat[index].f3E) {
                    zdAI_Look(index);
                    aiDat[index].f30 = 240;
                } else {
                    zdAI_SetLenIn(index, (f32)aiDat[index].f3E);
                    d5 = (f64)aiDat[index].f42;
                    if (!(__fabs(d5) > 45.0)) {
                        if (aiDat[index].f42 < 0) {
                            zdAI_SetAngleON(index, 80);
                        } else {
                            zdAI_SetAngleON(index, -80);
                        }
                    }
                }
                aiDat[index].f84 = Tea_aidat[index].f5E;
            }
        } else {
            err = 1;
        }
        break;
    case 8:
        sign2 = 1;
        if (aiDat[index].fD0 % 30 < 15) {
            sign2 = -1;
        }
        if (aiDat[index].fB6 < 9999 && aiDat[index].fB6 != -1) {
            if (len - 40 > aiDat[index].fB6) {
                sprintf((char *)DEV_PRT_BUF, "\x8b\x97\x97\xa3\x88\xdb\x8e\x9d[B].a \x93G\x8ap %d \x90\xdd\x92\xe8=%d \x8b\x97\x97\xa3=%d\n", aiDat[index].f42, len, aiDat[index].fB6);
                DEV_EXPRINT((char *)DEV_PRT_BUF, index);
                if (aiDat[index].fB6 < 100) {
                    d6 = (f64)aiDat[index].f42;
                    if (__fabs(d6) < 30.0) {
                        if (aiDat[index].f42 < 0) {
                            zdAI_SetAngleON(index, -120);
                        } else {
                            zdAI_SetAngleON(index, 120);
                        }
                    } else {
                        if (aiDat[index].f42 < 0) {
                            zdAI_SetAngleSpd(index, -50);
                        } else {
                            zdAI_SetAngleSpd(index, 50);
                        }
                        zdAI_SetLen(index, (f32)len);
                        if (aiDat[index].f84 <= 0) {
                            aiDat[index].f84 = Tea_aidat[index].f5E;
                        }
                        break;
                    }
                } else {
                    if (aiDat[index].f42 < 0) {
                        zdAI_SetAngleON(index, -120);
                    } else {
                        zdAI_SetAngleON(index, 120);
                    }
                }
                if (aiDat[index].fB6 < 40) {
                    zdAI_SetLenOut(index, 40.0f);
                } else if (aiDat[index].fB6 < 60) {
                    zdAI_SetLenOut(index, 60.0f);
                } else if (aiDat[index].fB6 < 80) {
                    zdAI_SetLenOut(index, 80.0f);
                } else if (aiDat[index].fB6 < 100) {
                    zdAI_SetLenOut(index, 100.0f);
                } else {
                    zdAI_SetLenOut(index, 120.0f);
                }
            } else if (len + 40 < aiDat[index].fB6) {
                sprintf((char *)DEV_PRT_BUF, "\x8b\x97\x97\xa3\x88\xdb\x8e\x9d[B].b \x93G\x8ap %d \x90\xdd\x92\xe8=%d \x8b\x97\x97\xa3=%d\n", aiDat[index].f42, len, aiDat[index].fB6);
                DEV_EXPRINT((char *)DEV_PRT_BUF, index);
                if (aiDat[index].fB6 > 300) {
                    zdAI_SetLenIn(index, 300.0f);
                    zdAI_SetAngleSpd(index, -50);
                } else if (aiDat[index].fB6 > 250) {
                    zdAI_SetLenIn(index, 250.0f);
                    zdAI_SetAngleSpd(index, 50);
                } else if (aiDat[index].fB6 > 200) {
                    zdAI_SetLenIn(index, 200.0f);
                    zdAI_SetAngleSpd(index, -40);
                } else if (aiDat[index].fB6 > 150) {
                    zdAI_SetLenIn(index, 150.0f);
                    zdAI_SetAngleSpd(index, 40);
                } else if (aiDat[index].fB6 > 120) {
                    zdAI_SetLenIn(index, 120.0f);
                    zdAI_SetAngleSpd(index, -50);
                } else if (aiDat[index].fB6 > 100) {
                    zdAI_SetLenIn(index, 100.0f);
                    zdAI_SetAngleSpd(index, 50);
                } else if (aiDat[index].fB6 > 80) {
                    zdAI_SetLenIn(index, 80.0f);
                    zdAI_SetAngleSpd(index, -50);
                } else if (aiDat[index].fB6 > 60) {
                    zdAI_SetLenIn(index, 60.0f);
                    zdAI_SetAngleSpd(index, 50);
                } else if (aiDat[index].fB6 > 40) {
                    zdAI_SetLenIn(index, 40.0f);
                    zdAI_SetAngleSpd(index, -50);
                } else {
                    zdAI_SetLenIn(index, 1.0f);
                    if (aiDat[index].f42 < 0) {
                        zdAI_SetAngleON(index, -120);
                    } else {
                        zdAI_SetAngleON(index, 120);
                    }
                }
            } else {
                sprintf((char *)DEV_PRT_BUF, "\x8b\x97\x97\xa3\x88\xdb\x8e\x9d[B].c \x93G\x8ap %d \x90\xdd\x92\xe8=%d \x8b\x97\x97\xa3=%d\n", aiDat[index].f42, len, aiDat[index].fB6);
                DEV_EXPRINT((char *)DEV_PRT_BUF, index);
                zdAI_SetLen(index, (f32)len);
                d7 = (f64)aiDat[index].f42;
                if (__fabs(d7) < 30.0) {
                    if (aiDat[index].f42 < 0) {
                        zdAI_SetAngleON(index, -120);
                    } else {
                        zdAI_SetAngleON(index, 120);
                    }
                } else {
                    if (aiDat[index].f42 < 0) {
                        zdAI_SetAngleSpd(index, -50);
                    } else {
                        zdAI_SetAngleSpd(index, 50);
                    }
                }
            }
            if (aiDat[index].f84 <= 0) {
                aiDat[index].f84 = Tea_aidat[index].f5E;
            }
            err = 0;
        } else {
            err = 1;
        }
        break;
    default:
        DEV_EXPRINT("AIMODE \x83R\x83}\x83\x93\x83hERR\n", index);
        break;
    }
    if (err == 1) {
        aiDat[index].fD8 = 0;
        aiDat[index].fB8 = 0;
        aiZoidRun_ResetCommand(index);
    }
}
#undef lit_1475
#define lit_1475 "\x8ai\x93\xac\x94\xcd\x88\xcd\x82\xd6\x88\xda\x93\xae : "
#undef lit_1476
#define lit_1476 "\x8b\x97\x97\xa3\x88\xdb\x8e\x9d[B].a \x93G\x8ap %d \x90\xdd\x92\xe8=%d \x8b\x97\x97\xa3=%d\n"
#undef lit_1477
#define lit_1477 "\x8b\x97\x97\xa3\x88\xdb\x8e\x9d[B].b \x93G\x8ap %d \x90\xdd\x92\xe8=%d \x8b\x97\x97\xa3=%d\n"
#undef lit_1479
#define lit_1479 "\x8b\x97\x97\xa3\x88\xdb\x8e\x9d[B].c \x93G\x8ap %d \x90\xdd\x92\xe8=%d \x8b\x97\x97\xa3=%d\n"
#undef lit_1480
#define lit_1480 "AIMODE \x83R\x83}\x83\x93\x83hERR\n"

void aiZoidStep(s16 index, s16 deg)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { aiZoidStep_vs3(index, deg); return; }
#endif
    s16 five = 5;
    s16 rnd = (s16)(((OSGetTime() * 8) / ((__OSBusClock / 4) / 125000)) % 20 + 90);
    (((OSGetTime() * 8) / ((__OSBusClock / 4) / 125000)) % 360);
    s16 a1;
    s16 ang;
    s32 dist;

    if (aiDat[index].f7A <= 0) {
        if ((s32)Tea_aidat[index].fCE == 1) {
            aiDat[index].f7A = Tea_aidat[index].f5C;
            aiDat[index].fD8++;
        } else {
            dist = zdAI_lenStep(index);
            if (deg >= 0) {
                ang = deg;
            } else {
                ang = deg + 360;
            }
            a1 = zdAI_goY(index, ang, (f32)dist);
            if (zdAI_goWall(index, Tea_aidat[index].f48, ang) == 1) {
                return;
            }
            if (a1 < -Tea_aidat[index].fD0) {
                return;
            }
            zdAI_Step(index, deg);
            aiDat[index].f7A = Tea_aidat[index].f5C;
            aiDat[index].fD8++;
        }
    }
}
void aiZoidJump(s16 index)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { aiZoidJump_vs3(index); return; }
#endif
    if ((s32)Tea_aidat[index].fCE != 1) {
        if (aiDat[index].f72 <= 0) {
            aiDat[index].f72 = Tea_aidat[index].f5A;
        }
    }
}

}
