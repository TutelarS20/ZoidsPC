struct ZoidState;
#ifdef ZOIDS_PORT64
void calcHigh_vs3(ZoidState *, void *);
void moveHigh_vs3(ZoidState *, void *);
struct Vec3;
float sLenPoint3dR2_vs3(Vec3 *);
#endif
extern "C" {
#pragma readonly_strings on
#pragma bool off
#include "zoid_ai_internal.h"
void zdExecAI(ZoidState *zoid)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { zdExecAI_vs3(zoid); return; }
#endif
    f32 base;
    f32 d[3];
    f32 angle;
    f32 turn;
    s32 pad0;
    f32 abs0;
    f32 pad1;
    f32 pad2;
    volatile f32 root;
    f32 abs1;
    f32 abs2;
    AI3 *ai;
    ZoidState *target;
    f32 *dest;
    s32 index;
    f32 dist;
    f32 len;
    f32 sum;
    f32 t;
    s32 i;
    f32 measured_distance;
    f32 desired_distance;

    if (zoid == (void *)0)
        return;
    if (zoid->joint == (void *)0)
        return;
    ai = (AI3 *)zoid->ai;
    if (ai == (void *)0)
        return;
    if (zoid->field_1360 != 0) {
        if (zoid->requested_action == 2)
            zoid->requested_action = 0;
        zoid->field_1C54 = 0.0f;
        return;
    }
    index = ai->target_index;
    if (index != -1) {
        (void)0;
    }
    if (index == -1)
        target = 0;
    else
        target = &Zoid[index];
    if (target != (void *)0 && target->joint == (void *)0)
        target = 0;
    desired_distance = ai->target_distance;
    dist = desired_distance;
    switch (ai->mode) {
    case 0:
        return;
    case 1:
        dest = ai->destination;
        base = 0.0f;
        break;
    case 2:
        if (target == (void *)0)
            return;
        base = target->heading;
        dest = target->position;
        break;
    case 3:
        zoid->step_heading = zoid->heading + 2.0 * (3.1415926 * (f32)ai->turn_speed) / 360.0;
        zoid->field_1C54 = 1.0f;
        angLimit(&zoid->step_heading);
        return;
    case 16:
        zoid->step_heading = ai->field_68;
        zoid->field_1C54 = 1.0f;
        zoid->stick_angle = 0.0f;
        return;
    case 4:
        zoid->step_heading = zoid->heading + 2.0 * (3.1415926 * (f32)ai->turn_speed) / 360.0;
        angLimit(&zoid->step_heading);
        ai->field_68 = zoid->step_heading;
        zoid->field_1C54 = 1.0f;
        ai->mode = 16;
        zoid->stick_angle = 0.0f;
        return;
    case 5:
    case 6:
        angLimit(&ai->target_angle);
        base = ai->target_angle - zoid->heading;
        angLimit(&base);
        AI_TRACE("[ai turn output] z=%d mode=%d heading=%.4f target=%.4f delta=%.4f velocity=%.4f action=%d requested=%d\n",
                 (int)(zoid - Zoid), ai->mode, zoid->heading, ai->target_angle, base,
                 zoid->field_1C90[2], zoid->action, zoid->requested_action);
        if (0.0f == base) {
            zdChgNormal(zoid);
            zoid->step_heading = zoid->heading;
            if (ai->mode == 5) {
                ai->mode = 999;
                return;
            }
        }
        abs0 = base;
        if (absf(&abs0) < 2.0 * (3.1415926 * 2) / 360.0 && ai->mode == 6) {
            zoid->step_heading = zoid->heading;
            zoid->field_1C54 = 1.0f;
            ai->mode = 999;
            return;
        }
        if (zoid->field_1C90[2] > 0.01) {
            zoid->field_1C54 = 0.0f;
            return;
        }
        zoid->field_1C58 = ai->target_angle;
        if (base > 0.0f) {
            zoid->requested_action = 7;
            return;
        } else {
            zoid->requested_action = 6;
            return;
        }
    case 999:
    default:
        return;
    }
    if (ai->flags == 0) {
        zoid->field_1C54 = 0.0f;
        return;
    }
    if (ai->flags & 0x100) {
        if (dist < 1.0f)
            dist = 1.0f;
        sum = 0.0f;
        for (i = 0; i < 3; i++) {
            t = dest[i] - ai->field_58[i];
            d[i] = t;
            sum += t * t;
        }
        sum = sqrtf(sum, &root);
        if (0.0f == sum) {
            for (i = 0; i < 3; i++)
                ai->goal[i] = ai->field_58[i];
        } else {
            for (i = 0; i < 3; i++)
                ai->goal[i] = ai->field_58[i] - dist * d[i] / sum;
        }
    } else {
        for (i = 0; i < 3; i++)
            d[i] = zoid->position[i] - dest[i];
        angle = angleY(d[0], d[2]);
        turn = angle;
        len = sLenPoint3dR(d);
        pad0 = 0;
        ai->field_A0 = len;
        measured_distance = ai->field_A0;
        (void)measured_distance;
        switch (ai->flags & 0xF) {
        case 1:
            len = dist;
            break;
        case 2:
            if (len >= dist)
                len = dist - 0.2;
            break;
        case 3:
            if (len <= dist)
                len = 0.2 + dist;
            break;
        }
        switch (ai->flags & 0xF0) {
        case 0x10:
            turn = base + ai->target_angle - angle;
            angLimit(&turn);
            if (turn > 2.0 * (3.1415926 * 30) / 360.0)
                turn = 2.0 * (3.1415926 * 30) / 360.0;
            if (turn < -(2.0 * (3.1415926 * 30) / 360.0))
                turn = -(2.0 * (3.1415926 * 30) / 360.0);
            angle = turn + angle;
            break;
        case 0x20:
            angle += 2.0 * (3.1415926 * (f32)ai->turn_speed) / 360.0;
            break;
        }
        angLimit(&angle);
        if (len < 0.0f)
            len = 0.0f;
        ai->goal[0] = len * wsinf(angle) + dest[0];
        ai->goal[2] = len * wcosf(angle) + dest[2];
        ai->goal[1] = dest[1];
    }
    for (i = 0; i < 3; i++)
        d[i] = ai->goal[i] - zoid->position[i];
    angle = angleY(d[0], d[2]);
    base = angle - zoid->heading;
    angLimit(&base);
    abs1 = base;
    if (absf(&abs1) > 2.0 * (3.1415926 * 80) / 360.0) {
        if (base > 0.0f)
            zoid->requested_action = 7;
        else
            zoid->requested_action = 6;
        zoid->field_1C58 = angle;
        zoid->field_1C54 = 0.0f;
        return;
    }
    if (zoid->action >= 3 && zoid->action <= 11)
        return;
    zoid->step_heading = angle;
    zoid->field_1C54 = 0.2f;
    if (dist > 3.0f)
        zoid->field_1C54 = 1.0f;
    if (dist <= 0.1)
        zoid->field_1C54 = 0.0f;
    dist = sLenPoint3dR(d);
    if (dist <= 3.0f && (abs2 = base, absf(&abs2)) > 2.0 * (3.1415926 * 20) / 360.0) {
        if (base > 0.0f)
            zoid->requested_action = 7;
        else
            zoid->requested_action = 6;
        zoid->field_1C54 = 0.0f;
        zoid->field_1C58 = angle;
        return;
    }
}
void ZoidAI(void)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { ZoidAI_vs3(); return; }
#endif
#ifdef ENABLE_DEBUG_MENU
    if (port_dbg_menu_ai_disabled() != 0) {
        for (s32 i = 0; i < 16; i++) {
            Zoid[i].ai_active = 0;
            if (Zoid[i].joint != 0 && Zoid[i].ai != 0)
                ((AI3 *)Zoid[i].ai)->mode = 0;
        }
        return;
    }
#endif
    ZoidState *zoid;
    s32 first = 1;
    s32 index;

    if (sCamNN != 1) {
        first = 2;
    }
    if (GameMode.field_3C != 0) {
        first = 0;
    }
#ifdef ZOIDS_PORT64
    /* debug battle: no zoid runs its AI and all of them get mode 0, like human players */
    if (port_dbg_int("ai_off") != 0) {
        first = 16;
    }
#endif
    Zoid[0].ai_active = 0;
    Zoid[1].ai_active = 0;
    for (index = first; index < 16; index++) {
        zoid = &Zoid[index];
        if (zoid->joint != (void *)0 && zoid->death_started == 0) {
            zoid->ai_active = 1;
            ai(index);
        }
    }
    for (index = 0; index < first; index++) {
        zoid = &Zoid[index];
        if (zoid->joint != 0) {
            ((AI3 *)zoid->ai)->mode = 0;
        }
    }
    for (index = first; index < 16; index++) {
        zoid = &Zoid[index];
        if (zoid->death_started == 0) {
            zdExecAI(zoid);
        }
    }
}
void zdAI_WaitMotion(s32 index, s32 motion)
{
    ZoidState *zoid;
    AI3 *ai;

    if (index < 0) {
        return;
    }
    if (index >= 16) {
        return;
    }
    zoid = &Zoid[index];
    if (zoid->joint == (void *)0) {
        return;
    }
    ai = (AI3 *)zoid->ai;
    if (ai == (void *)0) {
        return;
    }
    ai->mode = 0;
    zdMotion(zoid, motion);
}

void zdAI_WeaponChg(s32 index)
{
    if (index >= 0 && index < 16) {
        zdWeaponChg(&Zoid[index]);
    }
}

void zdAI_WeaponChgSlot(s32 index, s32 slot)
{
    /* zdWeaponChg0()/zdWeaponChgSlot() only select the ten normal mounts (0..9). */
    if (index >= 0 && index < 16 && slot >= 0 && slot <= 9) {
        zdWeaponChgSlot(&Zoid[index], slot);
    }
}

void zdAI_WeaponFire1(s32 index)
{
    if (index >= 0 && index < 16) {
        zdWeaponFire1(&Zoid[index]);
    }
}

void zdAI_WeaponFireON(s32 index)
{
    if (index >= 0 && index < 16) {
        zdWeaponFireON(&Zoid[index]);
    }
}

void zdAI_WeaponFireOFF(s32 index)
{
    if (index >= 0 && index < 16) {
        zdWeaponFireOFF(&Zoid[index]);
    }
}


void zdAI_Atack1(s32 index)
{
    if (index >= 0 && index < 16) {
#ifdef ZOIDS_PORT64
        s32 old_request = Zoid[index].requested_action;
#endif
        zdAtack1(&Zoid[index]);
#ifdef ZOIDS_PORT64
        if (PORT_IS_VS3 && port_ai_log_enabled())
            port_ai_log("frame=%llu slot=%d decision=zdAI_Atack1 joint=%d action=%d request_before=%d request_after=%d result=%s\n",
                        ai_log_frame, index, Zoid[index].joint != 0, Zoid[index].action,
                        old_request, Zoid[index].requested_action,
                        Zoid[index].joint ? "requested" : "no_joint");
#endif
    }
}

void goFrom(ZoidState *zoid)
{
    if (zoid == 0) {
        return;
    }
    if (zoid->joint == 0) {
        return;
    }
    if (zoid->death_started != 0) {
        return;
    }
    if (zoid->action == 0) {
        return;
    }
    if (zoid->action != 0) {
        return;
    }
    if (zoid->jump_phase != 0) {
        return;
    }
    if (zoid->action == 0x1B) {
        return;
    }
    if (zoid->action == 0x20) {
        return;
    }
    if (zoid->action == 0x21) {
        return;
    }
    if (zoid->action == 0x1E) {
        return;
    }
    if (zoid->action == 0x1D) {
        return;
    }
    if (zoid->action == 0x1C) {
        return;
    }
    if (zoid->action == 0x1F) {
        return;
    }
    if (zoid->action == 0x22) {
        return;
    }
    if (zoid->action == 0x27) {
        return;
    }
    if (zoid->action == 0x28) {
        return;
    }
    if (zoid->action == 0x25) {
        return;
    }
    if (zoid->action == 0x24) {
        return;
    }
    if (zoid->action == 0x23) {
        return;
    }
    if (zoid->action == 0x26) {
        return;
    }
    if (zoid->action == 0x1A) {
        return;
    }
    if (zoid->action == 0x19) {
        return;
    }
    if (zoid->action == 0x17) {
        return;
    }
    if (zoid->action == 0x18) {
        return;
    }
    if (zoid->action == 0x30) {
        return;
    }
    if (zoid->action == 0x2F) {
        return;
    }
    if (zoid->action == 0x2D) {
        return;
    }
    if (zoid->action == 0x2E) {
        return;
    }
    zoid->action = 0;
}
void zdAI_goPoint(s32 index, f32 x, f32 z)
{
    ZoidState *zoid;
    AI3 *ai;

    if (index >= 0 && index < 16) {
        zoid = &Zoid[index];
        if (zoid->joint != (void *)0) {
            ai = (AI3 *)zoid->ai;
            if (ai != (void *)0) {
                goFrom(zoid);
                ai->mode = 1;
                ai->flags = 2;
                ai->target_distance = 5.0f;
                ai->destination[0] = x;
                ai->destination[2] = z;
                ai->destination[1] = 100.0f;
                ai->destination[1] = zdColPosY(ai->destination, 0);
            }
        }
    }
}
void zdAI_rotPoint(s32 index, f32 x, f32 z, f32 distance, f32 angle)
{
    ZoidState *zoid;
    AI3 *ai;

    if (index < 0) {
        return;
    }
    if (index >= 16) {
        return;
    }
    zoid = &Zoid[index];
    if (zoid->joint == (void *)0) {
        return;
    }
    ai = (AI3 *)zoid->ai;
    if (ai == (void *)0) {
        return;
    }
    goFrom(zoid);
    ai->mode = 1;
    ai->flags = 0x21;
    ai->turn_speed = (s32)(angle / (2.0 * 3.1415926) * 360.0);
    ai->target_distance = distance;
    ai->destination[0] = x;
    ai->destination[2] = z;
    ai->destination[1] = 100.0f;
    ai->destination[1] = 100.0f + zdColPosY(ai->destination, 0);
    ai->destination[1] = zdColPosY(ai->destination, 0);
}
void zdAI_SetZoid0(s32 index, s32 target)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { zdAI_SetZoid0_vs3(index, target); return; }
#endif
    AI3 *ai;
    ZoidState *zoid;
    ZoidState *other;

    if (index < 0) {
        return;
    }
    if (index >= 16) {
        return;
    }
    zoid = &Zoid[index];
    if (zoid->joint == (void *)0) {
        return;
    }
    if (target == -1) {
        return;
    }
    other = &Zoid[target];
    if (other->joint == (void *)0) {
        return;
    }
    ai = (AI3 *)zoid->ai;
    if (ai == (void *)0) {
        return;
    }
    goFrom(zoid);
    ai->target_index = target;
    ai->mode = 2;
    ai->flags = 0;
}

void zdAI_SetLockZoid(s32 index)
{
    ZoidState *zoid;
    s32 slot;

    if (index >= 0 && index < 16) {
        zoid = &Zoid[index];
        if (zoid->joint != (void *)0) {
            slot = zoid->target_slot;
            zdAI_SetZoid0(index, slot);
        }
    }
}
void zdAI_Run(s32 index, s32 degrees)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { zdAI_Run_vs3(index, degrees); return; }
#endif
    ZoidState *zoid;
    AI3 *ai;

    if (index >= 0 && index < 16) {
        zoid = &Zoid[index];
        if (zoid->joint != (void *)0) {
            ai = (AI3 *)zoid->ai;
            goFrom(zoid);
            ai->mode = 3;
            ai->flags = 0;
            ai->turn_speed = degrees;
            ai->target_distance = 0.0f;
        }
    }
}
void zdAI_RunAng(s32 index, s32 degrees)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { zdAI_RunAng_vs3(index, degrees); return; }
#endif
    ZoidState *zoid;
    AI3 *ai;

    if (index < 0) {
        return;
    }
    if (index >= 16) {
        return;
    }
    zoid = &Zoid[index];
    if (zoid->joint == (void *)0) {
        return;
    }
    ai = (AI3 *)zoid->ai;
    goFrom(zoid);
    ai->mode = 4;
    ai->flags = 0;
    ai->turn_speed = degrees;
    ai->target_distance = 0.0f;
}
void zdAI_StopAngRun(s32 index, s32 degrees)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { zdAI_StopAngRun_vs3(index, degrees); return; }
#endif
    ZoidState *zoid;
    AI3 *ai;

    if (index < 0) {
        return;
    }
    if (index >= 16) {
        return;
    }
    zoid = &Zoid[index];
    if (zoid->joint == (void *)0) {
        return;
    }
    ai = (AI3 *)zoid->ai;
    if (ai->mode == 6) {
        return;
    }
    goFrom(zoid);
    ai->mode = 6;
    ai->flags = 0;
    ai->target_angle = zoid->heading + (2.0 * (3.1415926 * (f32)degrees)) / 360.0;
    AI_TRACE("[ai turn input] z=%d heading=%.4f angle=%d target=%.4f\n",
             index, zoid->heading, degrees, ai->target_angle);
}
void zdAI_SetLen1(s32 index, f32 distance, u32 radius_mode)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) {
        zdAI_SetLen1_vs3(index, distance, radius_mode);
        return;
    }
#endif
    ZoidState *zoid;
    AI3 *ai;

    (void)0;
    (void)0;
    (void)0;
    (void)0;
    (void)0;
    if (index < 0) {
        return;
    }
    if (index >= 16) {
        return;
    }
    zoid = &Zoid[index];
    if (zoid->joint == (void *)0) {
        return;
    }
    ai = (AI3 *)zoid->ai;
    ai->target_distance = distance;
    ai->flags = (ai->flags & ~0xF) | radius_mode;
}
void zdAI_SetLenIn(s32 index, f32 distance)
{
    zdAI_SetLen1(index, distance, 2);
}
void zdAI_SetLenOut(s32 index, f32 distance)
{
    zdAI_SetLen1(index, distance, 3);
}
void zdAI_SetLen(s32 index, f32 distance)
{
    zdAI_SetLen1(index, distance, 1);
}
void zdAI_SetAngle(s32 index, s32 angle_mode, s32 degrees, s32 speed)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) {
        zdAI_SetAngle_vs3(index, angle_mode, degrees, speed);
        return;
    }
#endif
    ZoidState *zoid;
    AI3 *ai;

    (void)0;
    (void)0;
    (void)0;
    (void)0;
    (void)0;
    if (index >= 0 && index < 16) {
        zoid = &Zoid[index];
        if (zoid->joint != (void *)0) {
            ai = (AI3 *)zoid->ai;
            goFrom(zoid);
            ai->mode = 2;
            ai->flags = (ai->flags & ~0xF0) | (angle_mode << 4);
            ai->target_angle = 2.0 * (3.1415926 * (f32)degrees) / 360.0;
            ai->turn_speed = speed;
        }
    }
}
void zdAI_SetAngleON(s32 index, s32 degrees)
{
    zdAI_SetAngle(index, 1, degrees, 0);
}
void zdAI_SetAngleSpd(s32 index, s32 speed)
{
    zdAI_SetAngle(index, 2, 0, speed);
}

void zdAI_TargetSet(s32 index, s32 target)
{
    ZoidState *zoid;

    if (index < 16) {
        zoid = &Zoid[index];
        if (zoid->joint != (void *)0) {
            if (index < 0) {
                zoid->target_pending = 0;
            } else {
                ZoidTargetSet(zoid, target);
            }
        }
    }
}

void zdAI_Jump(s32 index)
{
    ZoidState *zoid;

    if (index >= 0 && index < 16) {
        zoid = &Zoid[index];
        if (zoid->joint != (void *)0) {
            zoid->requested_action = 2;
        }
    }
}



void zdAI_Step(s32 index, s32 degrees)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { zdAI_Step_vs3(index, degrees); return; }
#endif
    ZoidState *zoid;

    if (index >= 0 && index < 16) {
        zoid = &Zoid[index];
        if (zoid->joint != (void *)0) {
            zdStep1(zoid, degrees);
        }
    }
}
s32 zdAI_Look(s32 index)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) return zdAI_Look_vs3(index);
#endif
    ZoidState *zoid;
    ZoidState *target;
    s32 slot;
    f32 angle;

    if (index < 0) {
        return 0;
    }
    if (index >= 16) {
        return 0;
    }
    zoid = &Zoid[index];
    if (zoid->joint == (void *)0) {
        return 0;
    }
    if (zoid->target_pending == 0) {
        return 0;
    }
    slot = zoid->target_slot;
    if (slot < 0) {
        return 0;
    }
    if (slot >= 16) {
        return 0;
    }
    target = &Zoid[slot];
    if (target->joint == (void *)0) {
        return 0;
    }
    if (zoid == target) {
        return 0;
    }
    if (zoid->field_1C54 > 1.0f) {
        zoid->field_1C54 = 0.0f;
        return 0;
    }
    if (zoid->field_1C90[0] > 1.0f) {
        zoid->field_1C90[0] -= 0.1;
        if (zoid->field_1C90[0] < 0.0f) {
            zoid->field_1C90[0] = 0.0f;
        }
        return 0;
    }
    angle = zoid->target_angles[slot];
    if (absv(angle) < 2.0 * (3.1415926 * 5) / 180.0) {
        zdChgNormal(zoid);
        return 1;
    }
    if (angle > 0.0f) {
        zoid->requested_action = 0xB;
    } else {
        zoid->requested_action = 0xA;
    }
    zoid->field_1C54 = 1.0f;
    return 0;
}







#undef lit_1132
#define lit_1132 "E5@"
void zdAI_UseOption(s32 index)
{
    ZoidState *zoid;
    AI3 *ai;

    if (index < 0) {
        return;
    }
    if (index >= 16) {
        return;
    }
    zoid = &Zoid[index];
    if (zoid->joint == (void *)0) {
        return;
    }
    ai = (AI3 *)zoid->ai;
    if (ai != 0) {
        ai->field_94 = 1;
    }
}



void zdAI_stopNow(s32 index)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { zdAI_stopNow_vs3(index); return; }
#endif
    ZoidState *zoid;
    AI3 *ai;

    if (index < 0) {
        return;
    }
    if (index >= 16) {
        return;
    }
    zoid = &Zoid[index];
    if (zoid->joint == (void *)0) {
        return;
    }
    ai = (AI3 *)zoid->ai;
    if (ai != 0) {
        zoid->field_1C90[0] = 0.0f;
        zoid->field_1C90[2] = 0.0f;
        zoid->field_1C90[1] = 0.0f;
        zoid->field_1C54 = 0.0f;
        ai->mode = 999;
    }
}



s32 zdAI_freeAng(s32 index, s32 angle)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) {
        return zdAI_freeAng_vs3(index, angle);
    }
#endif
    ZoidState *zoid;
    AI3 *ai;
    f32 base;
    f32 turn;
    s32 action;

    if (index < 0) {
        return 1;
    }
    if (index >= 16) {
        return 1;
    }
    zoid = &Zoid[index];
    if (zoid->joint == 0) {
        return 1;
    }
    if (zoid->field_1360 != 0) {
        return 0;
    }
    ai = (AI3 *)zoid->ai;
    ai->mode = 999;
    action = zoid->action;
    if (zoid->field_2060 == -1) {
        base = zoid->field_205C;
        turn = base - zoid->heading;
        angLimit(&turn);
        if (action >= 3 && action <= 11) {
            zoid->field_1C54 = 1.0f;
            if (absv(turn) < 2.0 * (3.1415926 * 5) / 180.0) {
                zoid->field_1C54 = 0.0f;
                zoid->heading = zoid->field_205C;
                zdChgNormal(zoid);
                return 1;
            }
            return 0;
        }
        if (turn == 0.0f) {
            return 1;
        }
        if (absv(turn) < 2.0 * (3.1415926 * 5) / 180.0) {
            zoid->field_1C54 = 0.0f;
            zoid->heading = base;
            zdChgNormal(zoid);
            return 1;
        }
        if (turn > 0.0f) {
            zoid->requested_action = 5;
        } else {
            zoid->requested_action = 4;
        }
        if (action == 0) {
            zoid->action = zoid->requested_action;
            zoid->action_phase = 0;
        }
        zoid->field_1C54 = 1.0f;
        return 0;
    }
    zoid->field_1C90[0] = 0.0f;
    zdFreeAng(zoid, (f32)angle);
    return 0;
}
}
