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

#pragma push
#pragma auto_inline off
void zdZuri(ZoidState *zoid)
{
    if (zoid->field_1C90[2] > 0.1) {
        return;
    }
    if (zoid->field_1C90[2] > -0.1) {
        return;
    }
}
#pragma pop

void zdCalcRot(ZoidState *zoid)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) {
        zdCalcRot_vs3(zoid);
        return;
    }
#endif
    s32 fast = 0;
    s32 back;
    s32 ok;
    s32 turn_right;
    s32 turn_left;
    s32 walk;
    ZoidState *target;
    f32 turn;
    f32 step;
    f32 heading;
    f32 turnAbs;
    f32 diff;
    f32 relative;
    f32 relativeAbs;
    f32 speedAbs;
    f32 dx;
    f32 dz;
    f32 tmp = 0.1f;

    if (zoid != (void *)0 && zoid->joint != (void *)0 && zoid->jump_phase == 0 && zoid->action == 0 && zoid->field_1360 == 0) {
        walk = zoid->current_animation;
        if (walk == 2) {
            walk = 1;
        }
        step = zoid->step_heading;
        back = 0;
        (void)back;
        turn_right = 0;
        turn_left = 0;
        heading = zoid->heading;
        diff = step - heading;
        angLimit(&diff);
        angLimit(&zoid->stick_angle);
        if (diff < -DEG(60)) {
            turn_right = 1;
        }
        if (diff > lit_859[0]) {
            turn_left = 1;
        }
        if (*(s32 *)((u8 *)zoid->ai + 0x40) != 0) {
            ok = 1;
        } else {
            ok = 1;
        }
        turnAbs = absf(zoid->stick_angle);
        turn = zoid->field_1C54;
        speedAbs = absf(turn);
        if (speedAbs > 0.2) {
            fast = 1;
        }
        if (zoid->current_animation == 4 && zoid->field_1C9C - zoid->field_1C90[0] > 0.1 && zoid->field_1C9C > 0.0f) {
            zoid->requested_action = 12;
            zoid->action_phase = 0;
            return;
        }
        if (walk == 1 && zoid->field_1C90[0] - zoid->field_1C9C > 0.005 && zoid->field_1C90[0] > 0.0f) {
            zoid->requested_action = 44;
            zoid->action_phase = 0;
            return;
        }
        if (zoid->target_pending != 0) {
            target = &Zoid[zoid->target_slot];
            if (*(s32 *)((u8 *)zoid->ai + 0x40) == 2) {
                target = &Zoid[*(s32 *)((u8 *)zoid->ai + 0x74)];
            }
            dz = target->position[2] - zoid->position[2];
            dx = target->position[0] - zoid->position[0];
            heading = atan2f(dx, dz);
            zoid->target_heading = heading;
            relative = heading - zoid->heading;
            angLimit(&relative);
            relativeAbs = absf(relative);
        }
        if (zoid->current_animation < 4 && ok != 0 && 0.0f == zoid->field_1C90[0]) {
            if (turn_right != 0) {
                if (fast != 0) {
                    zoid->requested_action = 4;
                    zoid->steer = 0.0f;
                }
                return;
            }
            if (turn_left != 0) {
                if (fast != 0) {
                    zoid->requested_action = 5;
                    zoid->steer = 0.0f;
                }
                return;
            }
        }
        if (zoid->target_pending != 0) {
            if (0.0f == zoid->field_1C90[0] && 0.0f == zoid->field_1C9C && 0.0f == zoid->field_1C90[1]) {
                if (*(s32 *)((u8 *)zoid->ai + 0x40) == 0 && zoid->field_1BA4 != 2) {
                    if (relative > DEG(90)) {
                        zoid->requested_action = 9;
                        return;
                    }
                    if (relative < -DEG(90)) {
                        zoid->requested_action = 8;
                        return;
                    }
                }
                if (back != 0) {
                    (void)0;
                }
            }
            if (zoid->field_1BA4 == 0 && turnAbs > DEG(120) && fast != 0) {
                if (zoid->field_1C90[0] > 0.2) {
                    zoid->requested_action = 12;
                    zoid->action_phase = 0;
                    return;
                }
                if (absf(diff) > DEG(90)) {
                    turn = -turn;
                    diff += 3.1415926;
                    angLimit(&diff);
                    step += 3.1415926;
                    angLimit(&step);
                    zoid->step_heading = step;
                }
            }
        }
        if (ok == 0) {
            turn = 0.0f;
        }
        if (diff < 0.0f) {
            if (diff < -DEG(2)) {
                zoid->steer = diff;
            } else {
                zoid->steer = 0.0f;
            }
        } else if (diff > DEG(2)) {
            zoid->steer = diff;
        } else {
            zoid->steer = 0.0f;
        }
        if (turn < 0.0f) {
            zoid->steer = -zoid->steer;
        }
        zoid->field_1C90[0] = turn;
    }
}

void ZoidInertiaAtk(ZoidState *zoid)
{
    s32 axis;

    if (zoid != (void *)0 && zoid->joint != (void *)0) {
        if (zoid->field_1EB0 != 0 || zoid->field_1EB2 != 0 || zoid->field_1EAE != 0xFFFF) {
            zoid->ground_turn = 0xF;
            for (axis = 0; axis < 3; axis++)
                zoid->displacement[axis] = 0.0f;
        }
        if (zoid->ground_turn != 0) {
            zoid->displacement[0] = 0.0f;
            zoid->displacement[2] = 0.0f;
            if (zoid->displacement[1] > 0.0f)
                zoid->displacement[0] = 0.0f;
        }
        ZoidInertia(zoid);
    }
}

}
