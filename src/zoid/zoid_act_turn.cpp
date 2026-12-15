extern "C" {
#pragma readonly_strings on
#pragma bool off
#include "zoid_act_internal.h"
extern ZoidState Zoid[];
extern u32 vsyncN;
extern f64 sin(f64 x);
extern void ZoidSetAnim(ZoidState *zoid, s32 anim);
extern void setAnimRate(HSD_JObj *joint, f32 rate);

extern void flyZoid(ZoidState *zoid);
extern void dmgZoid(ZoidState *zoid);
extern f32 sLenPoint3dR(f32 *point);
extern void ZoidToFly(ZoidState *zoid);
extern void ZoidSiseiFace(ZoidState *zoid);
extern f32 zdColPosY(f32 *point, u16 *selector);
extern void zdChgNormal(ZoidState *zoid);
extern void zdLinierTm(ZoidState *zoid, s32 frames);
extern void ZoidWalk(ZoidState *zoid);
extern void ZoidSuberi(ZoidState *zoid);
extern void zdZuri(ZoidState *zoid);
extern void ZoidJump(ZoidState *zoid);
extern void zdModeGene(ZoidState *zoid);
extern void ZoidTurnR(ZoidState *zoid, s32 mode);
extern void ZoidTurnL(ZoidState *zoid, s32 mode);
extern void ZoidStop1(ZoidState *zoid);
extern void ZoidDash1(ZoidState *zoid);
extern void ZoidActAtack(ZoidState *zoid);
extern void ZoidActStep(ZoidState *zoid);
extern void ZoidActDmg2(ZoidState *zoid);
extern void ZoidActDmg3(ZoidState *zoid);
extern void ZoidActDeadly(ZoidState *zoid);
extern void ZoidActDead(ZoidState *zoid);
extern void ZoidActDeath(ZoidState *zoid);
extern void ZoidActMotion(ZoidState *zoid);
extern void ZoidActWin(ZoidState *zoid);
extern void angLimit(f32 *angle);
extern f32 sinf(f32 x);
extern f32 cosf(f32 x);
extern f32 atan2f(f32 y, f32 x);

extern void ZoidInertia(ZoidState *zoid);
void ZoidMove(ZoidState *zoid);
extern void getWarn(f32 *position, f32 *out);
extern void zdLimitHigh(ZoidState *zoid);
extern f32 sColPt(Vec3 *start, Vec3 *end, GroundMask *mask);
extern f32 sColPtN(Vec3 *start, Vec3 *end, GroundMask *mask, u16 *selector);
extern f32 sLenXZ(f32 x, f32 z);
extern f32 zdGetBasePoly(ZoidState *zoid, f32 *point);
extern s32 chkSusumu(void *joint, f32 *point);
extern void antiV3(ZoidState *zoid);
extern void dummyFunc(const char *);
extern void ZoidWalkSusumu3(ZoidState *zoid);
extern void ZoidWalkJ3(ZoidState *zoid);
extern void ZoidSusumuStepVF(ZoidState *zoid);
extern void ZoidActStepF(ZoidState *zoid);

extern void HSD_JObjAnimAll(HSD_JObj *joint);


void ZoidTurnR(ZoidState *zoid, s32 mode)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { ZoidTurnR_vs3(zoid, mode); return; }
#endif
    u8 *control;
    f32 turn;
    f32 speed;
    f32 diff;

    control = (u8 *)zoid->field_2090;
    if (control == 0) {
        turn = 90.0f;
    } else {
        turn = (f32) * (s32 *)(control + 0x154);
    }
    if (turn <= 0.0f) {
        zoid->action = 0;
        return;
    }
    speed = absf(zoid->field_1C54);
    switch (zoid->action_phase) {
    case 0:
        ZoidSetAnim(zoid, 12);
        zoid->action_phase = 1;
        break;
    case 1:
        if (mode == 0 && speed < 0.04) {
            zoid->animation_stopped = 1;
        }
        if (mode == 0 && zoid->target_pending != 0 && zoid->ai_active == 0) {
            diff = zoid->step_heading - zoid->heading;
            angLimit(&diff);
            if (diff >= 0.0f) {
                zoid->animation_stopped = 1;
            }
        }
        if (zoid->ai_active == 0 && zoid->target_pending == 0 && zoid->field_1C74 < 0.0f) {
            zoid->animation_stopped = 1;
        }
        if (mode == 2 && zoid->target_pending != 0 && zoid->target_slot < 16 &&
            absf(zoid->target_angles[zoid->target_slot]) < DEG(5)) {
            zoid->animation_stopped = 1;
        }
        if (mode == 3) {
            diff = zoid->field_1C58 - zoid->heading;
            angLimit(&diff);
            if (diff >= 0.0f) {
                zdChgNormal(zoid);
                zoid->requested_action = 7;
                break;
            }
        }
        if (zoid->animation_stopped != 0 || zoid->animation_looped != 0) {
            zoid->action = 0;
            ((JointPose *)zoid->pose)->child->rotation[1] = 0.0f; /* port64: was pose + 4, + 0x10 */
            ZoidSetAnim(zoid, 1);
            HSD_JObjAnimAll(zoid->joint);
        } else {
            zoid->heading -= DEG(turn / 20.0f);
        }
        if (mode == 3) {
            diff = zoid->field_1C58 - zoid->heading;
            angLimit(&diff);
            if (diff >= 0.0f) {
                zoid->heading = zoid->field_1C58;
                zdChgNormal(zoid);
            }
        }
        break;
    }
}
extern void HSD_JObjAnimAll(HSD_JObj *joint);


void ZoidTurnL(ZoidState *zoid, s32 mode)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { ZoidTurnL_vs3(zoid, mode); return; }
#endif
    u8 *control;
    f32 turn;
    f32 speed;
    f32 diff;

    control = (u8 *)zoid->field_2090;
    if (control == 0) {
        turn = 90.0f;
    } else {
        turn = (f32) * (s32 *)(control + 0x154);
    }
    if (turn <= 0.0f) {
        zoid->action = 0;
        return;
    }
    speed = absf(zoid->field_1C54);
    switch (zoid->action_phase) {
    case 0:
        ZoidSetAnim(zoid, 11);
        zoid->action_phase = 1;
        break;
    case 1:
        if (mode == 0 && speed < 0.04) {
            zoid->animation_stopped = 1;
        }
        if (mode == 0 && zoid->target_pending != 0 && zoid->ai_active == 0) {
            diff = zoid->step_heading - zoid->heading;
            angLimit(&diff);
            if (diff <= 0.0f) {
                zoid->animation_stopped = 1;
            }
        }
        if (zoid->ai_active == 0 && zoid->target_pending == 0 && zoid->field_1C74 > 0.0f) {
            zoid->animation_stopped = 1;
        }
        if (mode == 2 && zoid->target_pending != 0 && zoid->target_slot < 16 &&
            absf(zoid->target_angles[zoid->target_slot]) < DEG(5)) {
            zoid->animation_stopped = 1;
        }
        if (mode == 3) {
            diff = zoid->field_1C58 - zoid->heading;
            angLimit(&diff);
            if (diff <= 0.0f) {
                zdChgNormal(zoid);
                zoid->requested_action = 6;
                break;
            }
        }
        if (zoid->animation_stopped != 0 || zoid->animation_looped != 0) {
            zoid->action = 0;
            ((JointPose *)zoid->pose)->child->rotation[1] = 0.0f; /* port64: was pose + 4, + 0x10 */
            ZoidSetAnim(zoid, 1);
            HSD_JObjAnimAll(zoid->joint);
        } else {
            zoid->heading += DEG(turn / 20.0f);
        }
        if (mode == 3) {
            diff = zoid->field_1C58 - zoid->heading;
            angLimit(&diff);
            if (diff <= 0.0f) {
                zoid->heading = zoid->field_1C58;
                zdChgNormal(zoid);
            }
        }
        break;
    }
}
extern void HSD_JObjAnimAll(HSD_JObj *joint);


void ZoidStop1(ZoidState *zoid)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { ZoidStop1_vs3(zoid); return; }
#endif
    switch (zoid->action_phase) {
    case 0:
        ZoidSetAnim(zoid, 9);
        zoid->action_phase = 1;
        break;
    default:
        if (zoid->animation_stopped != 0 || zoid->animation_looped != 0) {
            zoid->action = 0;
            zoid->requested_action = 0;
            ZoidSetAnim(zoid, 1);
            HSD_JObjAnimAll(zoid->joint);
            zoid->field_1C90[2] = 0.0f;
            zoid->field_1C90[0] = 0.0f;
            zoid->field_1C90[1] = 0.0f;
            zoid->step_heading = zoid->heading;
            break;
        }
        zoid->action_phase++;
        ZoidWalkSusumu(zoid);
        if (zoid->action_phase < 30) {
            zoid->field_1C90[0] *= 0.9;
            zoid->field_1C90[0] -= 0.01;
            if (zoid->field_1C90[0] < 0.0f) {
                zoid->field_1C90[0] = 0.0f;
            }
            zoid->field_1C90[2] *= 0.9;
            zoid->field_1C90[2] -= 0.01;
            if (zoid->field_1C90[2] < 0.0f) {
                zoid->field_1C90[2] = 0.0f;
            }
        } else {
            zoid->field_1C90[0] *= 0.7;
            zoid->field_1C90[0] -= 0.02;
            if (zoid->field_1C90[0] < 0.0f) {
                zoid->field_1C90[0] = 0.0f;
            }
            zoid->field_1C90[2] *= 0.7;
            zoid->field_1C90[2] -= 0.02;
            if (zoid->field_1C90[2] < 0.0f) {
                zoid->field_1C90[2] = 0.0f;
            }
        }
        if (zoid->action_phase > 57) {
            zoid->field_1C90[2] = 0.0f;
            zoid->field_1C90[0] = 0.0f;
            zoid->field_1C90[1] = 0.0f;
        }
    }
}

void ZoidDash1(ZoidState *zoid)
{
    switch (zoid->action_phase) {
    case 0:
        ZoidSetAnim(zoid, 8);
        zoid->action_phase = 1;
        break;
    default:
        if (zoid->animation_stopped != 0 || zoid->animation_looped != 0) {
            zoid->action = 0;
            zoid->requested_action = 0;
            ZoidSetAnim(zoid, 1);
            HSD_JObjAnimAll(zoid->joint);
        } else {
            zoid->action_phase++;
            ZoidWalkSusumu(zoid);
            if (zoid->action_phase < 30) {
                zoid->field_1C90[0] *= 1.1;
                zoid->field_1C90[0] += 0.01;
                zoid->field_1C90[2] *= 1.1;
                zoid->field_1C90[2] += 0.01;
            } else {
                zoid->field_1C90[0] *= 1.7;
                zoid->field_1C90[2] *= 1.7;
            }
        }
        break;
    }
}

void stepMove(ZoidState *zoid)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { stepMove_vs3(zoid); return; }
#endif
    ZoidAIMode *ai;
    union {
        f32 f;
        u32 u;
    } rate;
    union {
        f32 f;
        u32 u;
    } mag;
    f32 limit;
    f32 step;

    ai = (ZoidAIMode *)zoid->ai;
    if (ai != 0 && ai->mode == 0) {
        ai = 0;
    }
    if (ai != 0) {
        return;
    }
    rate.f = zoid->field_1C74;
    rate.u &= 0x7FFFFFFF;
    if (rate.f < 0.6) {
        zoid->field_1DBC &= 0xFFFFFFFE;
    }
    if (zoid->field_1DBC & 1) {
        return;
    }
    if (zoid->action_phase == 0) {
        return;
    }
    step = (f32)(4.0 * -(2.0 * (3.1415926 * zoid->field_1C74) / 360.0));
    limit = (f32)(0.1 * zoid->field_1C84);
    mag.f = step;
    mag.u &= 0x7FFFFFFF;
    if (mag.f > limit) {
        if (step > 0.0f) {
            step = limit;
        } else {
            step = -limit;
        }
    }
    zoid->heading += step;
    angLimit(&zoid->heading);
}
#include "game_mode.h"
extern void ZoidSusumuStepV(ZoidState *zoid);
extern void stepMove(ZoidState *zoid);
extern s32 zdCol(ZoidState *zoid, f32 *vec, f32 distance);
extern void zdVoiceScG(ZoidState *zoid, s32 voice);

void ZoidActStep(ZoidState *zoid)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { ZoidActStep_vs3(zoid); return; }
#endif
    s32 busy;
    u8 *slider;
    s32 voice;
    s32 below;
    s32 tblA[4] = { 25, 29, 33, 37 };
    s32 tblB[4] = { 26, 30, 34, 38 };
    s32 tblC[4] = { 27, 31, 35, 39 };
    s32 tblD[4] = { 28, 32, 36, 40 };
    StepControlData *control;

    busy = 0;
    slider = (u8 *)zoid->slider_info;
    control = (StepControlData *)zoid->anim_data;
    if (slider != 0) {
        if (zoid->requested_action == 0x17)
            busy = 1;
        if (zoid->requested_action == 0x18)
            busy = 1;
        if (zoid->requested_action == 0x19)
            busy = 1;
        if (zoid->requested_action == 0x1a)
            busy = 1;
        if (zoid->requested_action == 0x2d)
            busy = 1;
        if (zoid->requested_action == 0x2e)
            busy = 1;
        if (zoid->requested_action == 0x2f)
            busy = 1;
        if (zoid->requested_action == 0x30)
            busy = 1;
        if (busy != 0)
            zoid->requested_action = 0;
        if (zoid->action_phase >= 0x10 && zoid->action_phase < 0x30)
            ZoidSusumuStepV(zoid);
        switch (zoid->action_phase) {
        case 0:
            busy = 0;
            zoid->field_1DBC |= 1;
            zoid->field_1CF0 = ((HSD_JObj *)zoid->camera_joint)->matrix[1][3];
            if (slider[0x70c] == 0) {
                if (control->field_00F8 == 1) {
                    if (zdCol(zoid, zoid->launch_velocity, 10.0f) != 0)
                        busy = 1;
                }
            } else {
                if (zdCol(zoid, zoid->launch_velocity, (f32)slider[0x70c]) != 0)
                    busy = 1;
            }
            if (busy != 0) {
                zoid->action_phase = 0x99;
                break;
            }
            ZoidSetAnim(zoid, tblA[zoid->action - 0x17]);
            zoid->action_phase = 1;
            voice = 1;
            if (GameMode.game_type == 1 || GameMode.game_type == 4) {
                if (zoid->slot != Zoid[0].slot)
                    voice = 0;
                if (zoid == &Zoid[2])
                    voice = 0;
            }
            if (voice != 0)
                zdVoiceScG(zoid, 0x1c);
            break;
        case 1:
            if (zoid->animation_stopped == 0 && zoid->animation_looped == 0)
                break;
        case 0x10:
            ZoidSetAnim(zoid, tblB[zoid->action - 0x17]);
            zoid->action_phase = 0x11;
            break;
        case 0x11:
            stepMove(zoid);
            if (*(u32 *)(zoid->bust_coobj + CO_OFF(0x18)) != 0)
                zoid->launch_velocity[1] = 0.0f;
            if (*(u32 *)(zoid->hip_coobj + CO_OFF(0x18)) != 0)
                zoid->launch_velocity[1] = 0.0f;
            if (*(u32 *)(zoid->neck_coobj + CO_OFF(0x18)) != 0)
                zoid->launch_velocity[1] = 0.0f;
            if (zoid->launch_velocity[1] > 0.0f)
                break;
        case 0x20:
            ZoidSetAnim(zoid, tblC[zoid->action - 0x17]);
            zoid->action_phase = 0x21;
            break;
        case 0x21:
            if (zoid->action == 0x18) {
                zoid->field_1C90[2] = 0.0f;
                zoid->field_1C90[1] = 0.0f;
                zoid->field_1C90[0] = 0.0f;
            }
            stepMove(zoid);
            if (control->field_00F8 == 1) {
                below = 0;
                if (zoid->field_1CF0 >= ((HSD_JObj *)zoid->camera_joint)->matrix[1][3])
                    below = 1;
                if (zoid->position[1] <= zdColPosY(zoid->position, 0))
                    below = 1;
                if (below != 0)
                    zoid->action_phase = 0x30;
                break;
            }
            if (zoid->ground_normal_count == 0 && zoid->grounded == 0)
                break;
            zoid->grounded_frames = 0;
            zoid->action_phase = 0x30;
        case 0x22:
            zoid->grounded_frames = zoid->grounded_frames + 1;
            if (zoid->grounded_frames < 6)
                break;
        case 0x30:
            ZoidSetAnim(zoid, tblD[zoid->action - 0x17]);
            zoid->action_phase = 0x31;
            break;
        case 0x31:
            if (zoid->animation_stopped == 0 && zoid->animation_looped == 0)
                break;
        default:
            zdChgNormal(zoid);
            break;
        }
        zoid->field_1C74 = 0.0f;
    }
}
void ZoidActStepF(ZoidState *zoid)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { ZoidActStepF_vs3(zoid); return; }
#endif
    s32 busy;
    u8 *slider;
    s32 voice;
    s32 tblA[4] = { 25, 29, 33, 37 };
    s32 tblB[4] = { 26, 30, 34, 38 };
    s32 tblC[4] = { 27, 31, 35, 39 };
    s32 tblD[4] = { 28, 32, 36, 40 };
    StepControlData *control;

    busy = 0;
    slider = (u8 *)zoid->slider_info;
    control = (StepControlData *)zoid->anim_data;
    if (slider != 0) {
        if (zoid->requested_action == 0x17)
            busy = 1;
        if (zoid->requested_action == 0x18)
            busy = 1;
        if (zoid->requested_action == 0x19)
            busy = 1;
        if (zoid->requested_action == 0x1a)
            busy = 1;
        if (zoid->requested_action == 0x2d)
            busy = 1;
        if (zoid->requested_action == 0x2e)
            busy = 1;
        if (zoid->requested_action == 0x2f)
            busy = 1;
        if (zoid->requested_action == 0x30)
            busy = 1;
        if (busy != 0)
            zoid->requested_action = 0;
        if (zoid->action_phase >= 0x10 && zoid->action_phase < 0x30)
            ZoidSusumuStepVF(zoid);
        zoid->position[0] += zoid->field_1C90[2] * wsinf(zoid->heading);
        zoid->position[2] += zoid->field_1C90[2] * wcosf(zoid->heading);
        switch (zoid->action_phase) {
        case 0:
            zoid->field_1DBC |= 1;
            ZoidSetAnim(zoid, tblA[zoid->action - 0x17]);
            zoid->action_phase = 0x10;
            voice = 1;
            if (GameMode.game_type == 1 || GameMode.game_type == 4) {
                if (zoid->slot != Zoid[0].slot)
                    voice = 0;
                if (zoid == &Zoid[2])
                    voice = 0;
            }
            if (voice != 0)
                zdVoiceScG(zoid, 0x1c);
            break;
        case 0x10:
            if (zoid->animation_stopped == 0 && zoid->animation_looped == 0)
                break;
            ZoidSetAnim(zoid, tblB[zoid->action - 0x17]);
            zoid->action_phase = 0x30;
            break;
        case 0x30:
            if (zoid->animation_stopped == 0 && zoid->animation_looped == 0)
                break;
        default:
            zdChgNormal(zoid);
            break;
        }
        zoid->field_1C74 = 0.0f;
    }
}

}
