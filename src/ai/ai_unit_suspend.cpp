extern "C" {
#include "ai_unit_internal.h"
void aiActSuspend_zoid(s16 index)
{
    s32 result = 0;

    if (aiDat[index].f14 == 1) {
        aiDat[index].fAC = aiDat[index].fAA;
    }
    aiDat[index].f28 = 0;
    aiDat[index].f84 = Tea_aidat[index].f5E;
}
s32 aiActSuspend_FarWepStep(s16 index)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) return aiActSuspend_FarWepStep_vs3(index);
#endif
    s32 range = 0;
    s32 result = 0;

    range = Tea_aidat[index].f44;
    if (range < 40) {
        range = 50;
    }
    if (aiDat[index].f32 == -1 || aiDat[index].f32 == 9999) {
        return 0;
    }
    if (aiDat[index].f32 > range) {
        return 0;
    }
    if (aiDontMove(index)) {
        return 0;
    }
    if (Tea_aidat[index].f19) {
        if (aiDat[index].fB6 >= 9999 || aiDat[index].fB6 == -1) {
            aiZoidStep(index, (Tea_aidat[index].f4A + aiDat[index].f36) % 360);
        } else if (aiDat[index].fB6 > (s32)(1.2 * (f64)aiDat[index].f3E)) {
            aiZoidStep(index, (Tea_aidat[index].f4A + aiDat[index].f36) % 360);
        } else {
            f64 diff = (f64)aiDat[index].f42;
            if (__fabs(diff) < 30.0) {
                if (aiDat[index].f3A < 0) {
                    aiZoidStep(index, aiDat[index].f3A % 360 + 360);
                } else {
                    aiZoidStep(index, aiDat[index].f3A % 360);
                }
            } else {
                aiZoidStep(index, (Tea_aidat[index].f4A + aiDat[index].f36) % 360);
            }
        }
        result = 1;
    }
    return result;
}
s32 aiActSuspend_FarWep(s16 index)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) return aiActSuspend_FarWep_vs3(index);
#endif
    s32 range = 50;
    s32 result = 0;

    range = Tea_aidat[index].f44;
    if (range < 40) {
        range = 50;
    }
    if (aiDat[index].f32 == -1 || aiDat[index].f32 == 9999) {
        return 0;
    }
    if (aiDat[index].f32 > range) {
        return 0;
    }
    if ((s32)Tea_aidat[index].f18 == 1) {
        if (aiDat[index].fD2 == 5) {
            aiOpt1Use(index);
        }
        if (aiDat[index].fC0 == 0) {
            DEV_EXPRINT("\x83~\x83T\x83" "C\x83\x8b\x8a\xb4\x92m\x81@\x94\xbd\x8c\x82\n", index);
            aiActSuspend_zoid(index);
            zdAI_RunAng(index, aiDat[index].f36);
            aiWepAtck(index);
            result = 1;
            if ((OSGetTime() * 8) / ((__OSBusClock / 4) / 125000) % 100 == 0) {
                return result;
            }
        }
        aiWepAtck(index);
    }
    if (aiDontMove(index)) {
        return 0;
    }
    if ((s32)Tea_aidat[index].f15 == 1 && aiDat[index].f88 <= 0) {
        aiActSuspend_zoid(index);
        if (aiDat[index].fC0 != 0) {
            aiZoidRunMode(index, -1, 2, -1);
            aiDat[index].f30 = 180;
            aiDat[index].f82 = Tea_aidat[index].f50;
            result = 1;
        } else {
            zdAI_StopAngRun(index, aiDat[index].f36);
            aiDat[index].f30 = 180;
            aiDat[index].f82 = Tea_aidat[index].f50;
        }
    }
    if ((s32)Tea_aidat[index].f16 == 1) {
        aiActSuspend_zoid(index);
        if (aiDat[index].fC0 != 0) {
            aiZoidRunMode(index, -1, 0, -1);
            aiDat[index].f30 = 180;
            aiDat[index].f82 = 180;
            result = 1;
        } else {
            zdAI_StopAngRun(index, aiDat[index].f36);
            aiDat[index].f30 = 180;
            aiDat[index].f82 = 180;
        }
        if (aiDat[index].fD2 < 4) {
            aiOpt1Use(index);
        }
    }
    if ((s32)Tea_aidat[index].f17 == 1) {
        if (aiDat[index].f88 <= 0) {
            aiActSuspend_zoid(index);
            aiZoidRunMode(index, -1, 1, -1);
            aiDat[index].f30 = 180;
            aiDat[index].f82 = Tea_aidat[index].f50;
            result = 1;
        }
        aiOpt1Use(index);
    }
    return result;
}
#undef lit_1571
#define lit_1571 "\x83~\x83T\x83" "C\x83\x8b\x8a\xb4\x92m\x81@\x94\xbd\x8c\x82\n"


s32 aiActSuspend_EnemyAtck(s16 index)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) return aiActSuspend_EnemyAtck_vs3(index);
#endif
    s32 result = 0;
    s16 mine = 0;
    s16 ang = aiDat[index].f3A;
    s16 rnd = (s16)(((OSGetTime() * 8) / ((__OSBusClock / 4) / 125000)) % 360);

    if (aiDat[index].f6C == 0) {
        return 0;
    }
    mine = zdAI_IsAtackMineN(index);
    if (mine == -1) {
        return 0;
    }
    if ((s32)Tea_aidat[index].f23 == 1 && aiDat[index].fC0 == 0) {
        return 0;
    }
    if (Tea_aidat[index].f11) {
        aiWepAtck(index);
        if (aiDat[index].fD2 == 5) {
            aiOpt1Use(index);
        }
    }
    if (aiDontMove(index)) {
        return 0;
    }
    if (Tea_aidat[index].f0F && aiDat[index].f72 <= 0) {
        if (aiDat[index].fD2 == 1) {
            aiOpt1Use(index);
        }
        if (aiDat[index].fD2 == 5) {
            aiOpt1Use(index);
        }
        zdAI_Jump(index);
        aiDat[index].f72 = Tea_aidat[index].f5A;
    }
    if (Tea_aidat[index].f10) {
        if (aiDat[index].fD2 == 1) {
            aiOpt1Use(index);
        }
        if (aiDat[index].f7A <= 0) {
            aiZoidStep(index, ang);
        }
    }
    if (Tea_aidat[index].f12) {
        if (aiDat[index].fD4 <= 0) {
            aiActSuspend_zoid(index);
            aiZoidRunMode(index, -1, 1, -1);
            result = 1;
        }
        if (aiDat[index].fD2 != 1) {
            aiOpt1Use(index);
        }
    }
    if (Tea_aidat[index].f13 && aiDat[index].fD6 <= 0) {
        aiDat[index].f86 = Tea_aidat[index].f5E;
    }
    return result;
}

s32 aiActSuspend_ObstaclePrecipice(s16 index, s16 param)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) return aiActSuspend_ObstaclePrecipice_vs3(index, param);
#endif
    s32 first = 0;
    s16 rnd = (s16)(((OSGetTime() * 8) / ((__OSBusClock / 4) / 125000)) % 360);
    s16 copy = param;
    s32 a = 0;
    s32 b = 0;
    s32 c = 0;

    if (aiDontMove(index)) {
        return 0;
    }
    if (aiDat[index].f64 == 1) {
        aiDat[index].f82 = 3;
        s32 turning = zdAI_IsTurn(index);
        AI_TRACE("[ai precipice] z=%d height_delta=%d limit=%d turning=%d pos=(%.1f,%.1f) action=%d\n",
                 index, aiDat[index].f38, Tea_aidat[index].fD0, turning,
                 Zoid[index].position[0], Zoid[index].position[2], Zoid[index].action);
        if (turning == 0) {
            aiActSuspend_zoid(index);
            zdAI_stopNow(index);
            zdAI_StopAngRun(index, aiNoWallSetPar(index, 20));
            aiDat[index].f68 = 1;
        } else {
            zdAI_stopNow(index);
        }
        return 1;
    }
    return 0;
}
s32 aiActSuspend_Obstacle(s16 index, s16 param)
{
    AI_TRACE("[ai obstacle] z=%d speed=%d hit=%d other=%d escape=%d timer=%d stuck=%d pos=(%.1f,%.1f) heading=%.3f action=%d requested=%d\n",
             index, param, aiDat[index].f60, aiDat[index].f64, aiDat[index].f68,
             aiDat[index].f30, aiDat[index].fDA, Zoid[index].position[0], Zoid[index].position[2],
             Zoid[index].heading, Zoid[index].action, Zoid[index].requested_action);
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) return aiActSuspend_Obstacle_vs3(index, param);
#endif
    s32 result = 0;
    s16 rnd = (s16)(((OSGetTime() * 8) / ((__OSBusClock / 4) / 125000)) % 360);
    s16 copy = param;
    s32 a = 0;
    s32 b = 0;
    s32 c = 0;

    if (aiDontMove(index)) {
        return 0;
    }
    if (aiDat[index].f68 == 1) {
        if (aiDat[index].f60 == 0) {
            aiDat[index].f68 = 0;
            if (zdAI_IsTurn(index) == 0) {
                aiActSuspend_zoid(index);
                zdAI_Run(index, 0);
                aiDat[index].f30 = 180;
                aiDat[index].f82 = 180;
                result = 0;
                param = param;
                if ((s32)Tea_aidat[index].f34 == 1) {
                    aiDat[index].f82 = 60;
                }
            } else {
                aiActSuspend_zoid(index);
                zdAI_Run(index, 0);
                aiDat[index].f30 = 60;
                aiDat[index].f82 = 30;
                result = 0;
                param = param;
                if ((s32)Tea_aidat[index].f34 == 1) {
                    aiDat[index].f82 = 60;
                }
            }
            return 0;
        }
    } else if (aiDat[index].f60 == 0) {
        aiDat[index].f68 = 0;
    }
    if (aiDat[index].f60 == 1) {
        if (aiDat[index].f64 == 0) {
            if (zdAI_coHead(index)) {
                if (zdAI_IsTurn(index) == 0) {
                    sprintf((char *)DEV_PRT_BUF, "\x8f\xe1\x8aQ\x95\xa8\x82\xa0\x82\xe8" "A \x93\xaa.\x92\xe2\x8e~\x89\xf1\x93]->\x89\xf1\x94\xf0 \x8b\x97\x97\xa3=%d \n", Tea_aidat[index].f48);
                    DEV_EXPRINT((char *)DEV_PRT_BUF, index);
                    aiActSuspend_zoid(index);
                    zdAI_StopAngRun(index, aiNoWallSetPar(index, 30));
                    aiDat[index].f82 = 120;
                    aiDat[index].f30 = 120;
                    return 1;
                }
            } else {
                if (aiDat[index].f30 > 0) {
                    return 0;
                }
                if (param == 0) {
                    if (aiDat[index].fDA > 180) {
                        DEV_EXPRINT("\x8f\xe1\x8aQ\x95\xa8\x82\xa0\x82\xe8" "B1 \x92\xe2\x8e~->\x89\xf1\x94\xf0\n", index);
                        aiActSuspend_zoid(index);
                        aiZoidRunWallEscape(index);
                        aiDat[index].f82 = 120;
                    } else if (zdAI_IsTurn(index) == 0) {
                        DEV_EXPRINT("\x8f\xe1\x8aQ\x95\xa8\x82\xa0\x82\xe8" "B2 \x92\xe2\x8e~\x89\xf1\x93]->\x89\xf1\x94\xf0\n", index);
                        aiActSuspend_zoid(index);
                        zdAI_StopAngRun(index, aiNoWallSetPar(index, 30));
                        aiDat[index].f82 = 120;
                    }
                } else {
                    sprintf((char *)DEV_PRT_BUF, "\x8f\xe1\x8aQ\x95\xa8\x82\xa0\x82\xe8" "C \x91\x96\x8ds->\x89\xf1\x94\xf0 \x8b\x97\x97\xa3=%d\n", Tea_aidat[index].f48);
                    DEV_EXPRINT((char *)DEV_PRT_BUF, index);
                    aiActSuspend_zoid(index);
                    aiActSuspend_zoid(index);
                    zdAI_Run(index, aiNoWallSetPar(index, 30));
                    aiDat[index].f82 = 180;
                }
            }
        } else {
            if (param == 0) {
                if (zdAI_IsTurn(index) == 0) {
                    sprintf((char *)DEV_PRT_BUF, "\x8f\xe1\x8aQ\x95\xa8\x82\xa0\x82\xe8" "E \x92\xe2\x8e~+\x89\xf1\x93] \x8b\x97\x97\xa3=%d\n", Tea_aidat[index].f48);
                    DEV_EXPRINT((char *)DEV_PRT_BUF, index);
                    aiActSuspend_zoid(index);
                    aiActSuspend_zoid(index);
                    zdAI_StopAngRun(index, aiNoWallSetPar(index, 20));
                    aiDat[index].f82 = 60;
                }
                return 1;
            } else {
                aiDat[index].f82 = 60;
                DEV_EXPRINT("\x8f\xe1\x8aQ\x95\xa8\x82\xa0\x82\xe8" "F \x92\xe2\x8e~->\x89\xf1\x94\xf0\n", index);
                if (zdAI_freeAng(index, (f32)Tea_aidat[index].f48)) {
                    zdAI_Run(index, 0);
                    DEV_EXPRINT("\x8f\xe1\x8aQ\x95\xa8\x83N\x83\x8a\x83" "A \x83T\x81[\x83`\n", index);
                    aiDat[index].f82 = 60;
                    aiDat[index].f68 = 0;
                    return 1;
                }
            }
        }
        aiDat[index].f68 = 1;
        return 1;
    }
    return result;
}
#undef lit_1679
#define lit_1679 "\x8f\xe1\x8aQ\x95\xa8\x82\xa0\x82\xe8" "A \x93\xaa.\x92\xe2\x8e~\x89\xf1\x93]->\x89\xf1\x94\xf0 \x8b\x97\x97\xa3=%d \n"
#undef lit_1680
#define lit_1680 "\x8f\xe1\x8aQ\x95\xa8\x82\xa0\x82\xe8" "B1 \x92\xe2\x8e~->\x89\xf1\x94\xf0\n"
#undef lit_1681
#define lit_1681 "\x8f\xe1\x8aQ\x95\xa8\x82\xa0\x82\xe8" "B2 \x92\xe2\x8e~\x89\xf1\x93]->\x89\xf1\x94\xf0\n"
#undef lit_1682
#define lit_1682 "\x8f\xe1\x8aQ\x95\xa8\x82\xa0\x82\xe8" "C \x91\x96\x8ds->\x89\xf1\x94\xf0 \x8b\x97\x97\xa3=%d\n"
#undef lit_1683
#define lit_1683 "\x8f\xe1\x8aQ\x95\xa8\x82\xa0\x82\xe8" "E \x92\xe2\x8e~+\x89\xf1\x93] \x8b\x97\x97\xa3=%d\n"
#undef lit_1684
#define lit_1684 "\x8f\xe1\x8aQ\x95\xa8\x82\xa0\x82\xe8" "F \x92\xe2\x8e~->\x89\xf1\x94\xf0\n"
#undef lit_1685
#define lit_1685 "\x8f\xe1\x8aQ\x95\xa8\x83N\x83\x8a\x83" "A \x83T\x81[\x83`\n"
s32 aiActSuspend_SquarelyPerson(s16 index, s16 param)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) return aiActSuspend_SquarelyPerson_vs3(index, param);
#endif
    s32 result = 0;
    s16 rnd;
    s16 copy;

    rnd = (s16)(((OSGetTime() * 8) / ((__OSBusClock / 4) / 125000)) % 360);
    copy = param;
    if (aiDat[index].fC0 == 0) {
        return 0;
    }
    if (aiDat[index].f54 == 0) {
        return 0;
    }
    if (Tea_aidat[index].f0C) {
        aiWepAtck(index);
    }
    if (aiDontMove(index)) {
        return 0;
    }
    if (Tea_aidat[index].f0A) {
        if (aiDat[index].f7A <= 0) {
            if (Tea_aidat[index].f05 == 0) {
                aiZoidStep(index, aiDat[index].f3A);
            }
            if ((s32)Tea_aidat[index].f05 == 1) {
                aiZoidStep(index, 360 - aiDat[index].f3A);
            }
            if ((s32)Tea_aidat[index].f05 == 2) {
                aiZoidStep(index, rnd);
            }
        }
    }
    return result;
}

s32 aiActSuspend_ZoidStoped(s16 index)
{
    s32 result = 0;
    s32 rnd = (s32)(((OSGetTime() * 8) / ((__OSBusClock / 4) / 125000)) % 120 + 120);
    s32 a = 0;
    s32 b = 0;
    s32 c = 0;

    if (Tea_aidat[index].f38 == 1) {
        return 0;
    }
    if (aiDat[index].fDA > 300) {
        aiZoidJump(index);
    } else if (aiDat[index].fDA > 240) {
        aiZoidStep(index, 0);
    }
    if (aiDat[index].fDA > 300) {
        if (aiDat[index].f64 != 1) {
            zdAI_Run(index, 0);
        }
        aiDat[index].f82 = Tea_aidat[index].f5E;
        result = 1;
    }
    return result;
}

s32 aiActSuspend_EscTurn(s16 index)
{
    register s32 dead = 0;

    if (aiDontMove(index)) {
        return 0;
    }
    aiActSuspend_zoid(index);
    aiZoidRunMode(index, -1, 0, -1);
    return 1;
}
s32 aiActSuspend_Partner(s16 index, s16 partner)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) return aiActSuspend_Partner_vs3(index, partner);
#endif
    s32 result = 0;
    s16 actor = 2;
    s16 current_partner = partner;

    return 0;
}

s32 aiActSuspend_EnemySupplement(s16 index)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) return aiActSuspend_EnemySupplement_vs3(index);
#endif
    s32 result = 0;
    s32 mode = 0;
    s16 rnd = (s16)(((OSGetTime() * 8) / ((__OSBusClock / 4) / 125000)) % 360);

    result = result;
    result = result;
    result = result;
    result = result;
    mode = ((ZoidAIState3 *)Zoid[index].ai)->f90;
    if (mode == 0) {
        mode = 5;
    }
    if (aiDat[index].fC0 == 0) {
        return 0;
    }
    if (aiDontMove(index)) {
        return 0;
    }
    if (mode != 5) {
        aiActSuspend_zoid(index);
        switch (mode) {
        case 1:
            aiZoidRunMode(index, -1, 0, -1);
            aiWepAtck(index);
            break;
        case 2:
            aiZoidRunMode(index, -1, 0, -1);
            break;
        case 3:
            aiWepAtck(index);
            aiZoidRunMode(index, -1, 8, 80);
            aiWepAtck(index);
            break;
        case 4:
            if (aiDat[index].fD0 % 30 < 15) {
                aiZoidRunMode(index, -1, 0, -1);
            } else {
                aiZoidRunMode(index, -1, 7, -1);
            }
            break;
        }
        return 1;
    }
    if (Tea_aidat[index].f25) {
        aiActSuspend_zoid(index);
        aiZoidRunMode(index, -1, 0, -1);
        return 1;
    } else if (Tea_aidat[index].f27) {
        aiActSuspend_zoid(index);
        aiZoidRunMode(index, -1, 6, Tea_aidat[index].f28);
        return 1;
    } else if (Tea_aidat[index].f26) {
        aiActSuspend_zoid(index);
        aiZoidRunMode(index, -1, 5, -1);
        result = 1;
    }
    return result;
}
}
