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
extern s32 ZoidSisei(ZoidState *zoid);

void ZoidWalkSpeed(ZoidState *zoid)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { ZoidWalkSpeed_vs3(zoid); return; }
#endif
    s32 anim;
    s32 cur;
    s32 half;
    s32 broken;
    s32 slow;
    s32 sub;
    f32 max;
    f32 limit;
    ZoidAnim3 *control;
    f32 speed;
    f32 steer;
    f32 diff;

    if (zoid == (void *)0)
        return;
    if (zoid->joint == (void *)0)
        return;
#ifdef ZOIDS_PORT64
    /* only set when a leg is broken: the original read whatever its register held (0 in
       practice); garbage here made max hugely negative, so zoids walked backwards with a
       huge animation rate (tiny fast steps) */
    slow = 0;
#endif
    anim = zoid->current_animation;
    half = 0;
    control = (ZoidAnim3 *)zoid->anim_data;
    cur = zoid->current_animation;
    speed = zoid->field_1C90[0];
    steer = zoid->steer;
    if ((anim == 2 || anim == 4 || anim == 5) && control->f0F8 == 0)
        half = 1;
    if (control->f0F4 == 0)
        half = 0;
    if (zoid->feet[2].joint == 0 && zoid->feet[3].joint == 0)
        half = 0;
    if (half != 0 && zoid->feet[2].joint != 0 && zoid->feet[2].no_contact_frames < 90)
        half = 0;
    if (half != 0 && zoid->feet[3].joint != 0 && zoid->feet[3].no_contact_frames < 90)
        half = 0;
    if (half != 0 && zoid->feet[0].joint != 0 && zoid->feet[0].no_contact_frames < 90)
        half = 0;
    if (half != 0 && zoid->feet[1].joint != 0 && zoid->feet[1].no_contact_frames < 90)
        half = 0;
    if (half != 0) {
        zoid->field_1C90[1] *= 0.5f;
        zoid->field_1C90[0] *= 0.5f;
        zoid->field_1C90[2] *= 0.5f;
    }
    broken = 0;
    if (zoid->damages[4].maximum_health != 0 && zoid->damages[4].health == 0)
        broken |= 1;
    if (zoid->damages[5].maximum_health != 0 && zoid->damages[5].health == 0)
        broken |= 2;
    if (zoid->damages[2].maximum_health != 0 && zoid->damages[2].health == 0)
        broken |= 4;
    if (zoid->damages[3].maximum_health != 0 && zoid->damages[3].health == 0)
        broken |= 8;
    if (zoid->damages[0].maximum_health != 0 && zoid->damages[0].health == 0)
        broken |= 16;
    if ((broken & 3) && (anim == 4 || anim == 5) && anim != 4) {
        slow = 0;
        if (broken & 1)
            slow += 5;
        if (broken & 2)
            slow += 5;
    }
    if ((broken & 0x10) && (anim == 4 || anim == 5)) {
        angLimit(&steer);
        if (speed >= 0.5) {
            steer = steer / 2.0;
            steer = DEG(10) * ((1.0 + sin(3.141592 * (vsyncN * 2) / 120.0)) / 2.0) + steer;
            if (steer > DEG(175))
                steer = DEG(175);
            if (steer < -DEG(175))
                steer = -DEG(175);
        }
    }
    if (0.0f < speed && speed < 0.1)
        speed = 0.0f;
    if (speed < -0.3)
        speed = -0.3f;
    if (-0.05 < speed && speed < 0.0f)
        speed = 0.0f;
    if (speed < 0.5) {
        diff = steer;
        if (fabsf(&diff) < 0.02)
            steer = 0.0f;
    }
    sub = 0;
    if (broken & 0xC)
        sub = 10;
    limit = DEG((f32)(control->max_steer + zoid->turn_bonus - sub));
    if (limit < 0.0f)
        limit = 0.0f;
    zoid->field_1C84 = limit;
    if (steer > limit)
        steer = limit;
    if (steer < -limit)
        steer = -limit;
    if (0.0f == speed)
        steer = 0.0f;
    if (0.0f != steer && 0.0f == speed) {
        speed = 0.1f;
        if (zoid->field_1C90[1] < 0.1)
            zoid->field_1C90[1] = 0.1f;
    }
    zoid->field_1C90[0] = speed;
    speed = zoid->field_1C90[1];
    if (0.0f < speed && speed < 0.1)
        speed = 0.0f;
    if (-0.05 < speed && speed < 0.0f)
        speed = 0.0f;
    max = (zoid->field_1F04 - slow) / 100.0;
    if (speed > max && zoid->booster_on == 0)
        speed = max;
    if (speed > zoid->field_1F04 / 100.0)
        anim = 6;
    else if (speed > control->anim5_min_speed / 100.0)
        anim = 5;
    else if (speed >= 0.1)
        anim = 4;
    else if (0.0f == speed)
        anim = 1;
    else if (speed < 0.0f)
        anim = 7;
    if (zoid->booster_on == 0 && anim == 6)
        anim = 5;
    if (anim == 6 || anim == 5 || anim == 4) {
        if (anim != cur) {
            if (cur == 6 || cur == 5 || cur == 4) {
                if (zoid->field_1DF8 < 15) {
                    zoid->field_1DF8++;
                    anim = cur;
                } else {
                    zoid->field_1DF8 = 0;
                }
            } else {
                zoid->field_1DF8 = 120;
            }
        } else {
            zoid->field_1DF8++;
        }
    } else {
        zoid->field_1DF8++;
    }
    if (anim != 1)
        zoid->anim1_frames = 0;
    if (anim == 1 && zoid->anim1_frames > 600) {
        zoid->anim1_frames = 0;
        anim = 2;
    }
    if (zoid->current_animation == 2 && anim == 1)
        anim = 2;
    zoid->anim1_frames++;
    if (zoid->current_animation == 2 && zoid->animation_stopped != 0)
        anim = 1;
    if (anim != zoid->current_animation)
        ZoidSetAnim(zoid, anim);
    if (anim == 7)
        setAnimRate(zoid->joint, (f32)-control->anim7_rate * speed);
    if (anim == 4)
        setAnimRate(zoid->joint, (f32)control->anim4_rate * speed);
    if (anim == 5)
        setAnimRate(zoid->joint, 0.1 * control->anim5_rate * speed);
    if (anim == 6)
        setAnimRate(zoid->joint, 0.1 * control->anim6_rate * speed);
    zoid->steer = steer;
    if (zoid->field_1C90[2] > 0.0f)
        zoid->heading += 0.1 * zoid->steer;
    if (zoid->field_1C90[2] < 0.0f)
        zoid->heading -= 0.1 * zoid->steer;
}

void ZoidWalkJ(ZoidState *zoid)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { ZoidWalkJ_vs3(zoid); return; }
#endif
    f32 dx;
    f32 dz;
    Vec3 position;
    f32 height;
    u16 selector;

    if (zoid != (void *)0 && zoid->joint != (void *)0) {
        dx = zoid->displacement[0];
        dz = zoid->displacement[2];
        position.x = zoid->position[0] + dx;
        position.y = zoid->position[1];
        position.z = zoid->position[2] + dz;
        height = zdColPosY((f32 *)&position, &selector);
        zoid->ground_polygon = selector;
        if (selector == 0xFFFF) {
            zoid->heading += 3.0f;
        } else {
            zoid->position[0] += dx;
            zoid->position[2] += dz;
            ZoidSisei(zoid);
        }
    }
}
void ZoidWalkJ3(ZoidState *zoid)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { ZoidWalkJ3_vs3(zoid); return; }
#endif
    f32 point[3];
    f32 y;
    u16 selector;
    f32 cos_high;
    f32 sin_high;
    f32 vx;
    f32 vz;
    f32 len;
    void *anim;
    f32 cosine_high_angle;
    f32 sine_high_angle;

    if (zoid != (void *)0 && zoid->joint != (void *)0) {
        anim = (void *)zoid->anim_data;
        if (anim != 0) {
            cosine_high_angle = zoid->high_angle;
            cos_high = cosf(cosine_high_angle);
            sine_high_angle = zoid->high_angle;
            sin_high = sinf(sine_high_angle);
            vx = zoid->displacement[0];
            vz = zoid->displacement[2];
            len = sLenXZ(vx, vz);
            point[0] = zoid->position[0] + vx * cos_high;
            point[1] = zoid->position[1];
            point[2] = zoid->position[2] + vz * cos_high;
            y = zdColPosY(point, &selector);
            zoid->ground_polygon = selector;
            if (selector == 0xffff) {
                zoid->heading += 3.0f;
            } else {
                zoid->position[0] += vx * cos_high;
                zoid->position[2] += vz * cos_high;
                zoid->position[1] -= len * sin_high;
                ZoidSisei(zoid);
            }
        }
    }
}
extern s32 zdFaceAtk(ZoidState *zoid, f32 distance, f32 offset);
extern u32 zdsMotTBL[];

void ZoidWalkSumuSpd(ZoidState *zoid)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { ZoidWalkSumuSpd_vs3(zoid); return; }
#endif
    u8 *control;
    f32 maximum;
    s32 locked;
    u8 *slider;
    s32 reached;

    if (zoid != (void *)0 && zoid->joint != (void *)0) {
        control = (u8 *)zoid->anim_data;
        if (control == (void *)0) {
            return;
        }
        slider = (u8 *)zoid->slider_info;
        if (slider == 0) {
            return;
        }
        zoid->field_1F04 = *(s32 *)(control + 0xBC) + zoid->speed_bonus;
        maximum = (f64)*(s32 *)(control + 0x9C) / 100.0;
        if (zoid->booster_on == 0) {
            maximum = (f64)zoid->field_1F04 / 100.0;
        }
        if (zoid->field_1C90[0] > maximum) {
            zoid->field_1C90[0] = maximum;
        }
        if (zoid->field_1C90[0] < (f64)-*(s32 *)(control + 0xAC) / 100.0) {
            zoid->field_1C90[0] = (f64)-*(s32 *)(control + 0xAC) / 100.0;
        }
        if (zoid->field_1C90[1] != zoid->field_1C90[0]) {
            if (zoid->field_1C90[1] > zoid->field_1C90[0]) {
                zoid->field_1C90[1] -= (f32)*(s32 *)(control + 0xD8) / 10000.0;
                if (zoid->field_1C90[1] < zoid->field_1C90[0]) {
                    zoid->field_1C90[1] = zoid->field_1C90[0];
                }
            }
            if (zoid->field_1C90[1] < zoid->field_1C90[0]) {
                zoid->field_1C90[1] += (f32)*(s32 *)(control + 0xD4) / 10000.0;
                if (zoid->field_1C90[1] > zoid->field_1C90[0]) {
                    zoid->field_1C90[1] = zoid->field_1C90[0];
                }
            }
        }
        locked = 0;
        if ((zdsMotTBL[zoid->current_animation] & 1) != 0) {
            locked = 1;
        }
        if (locked != 0) {
            if (zoid->animation_stopped != 0) {
                locked = 0;
            }
            if (zoid->current_animation == 0x42) {
                locked = 0;
            }
            if (zoid->current_animation == 0x41) {
                locked = 0;
            }
        }
        reached = 0;
        if (slider[0x70A] < 1) {
            slider[0x70A] = 1;
        }
        if (slider[0x70A] != 0) {
            if (zdFaceAtk(zoid, (f32)(s32)slider[0x70A], 0.0f) != 0) {
                reached = 1;
            }
        }
        if ((slider[0x70B] & 1) != 0 && *(u16 *)((u8 *)zoid + ZS_051C) != 0xFFFF) {
            reached = 1;
        }
        if (reached != 0) {
            zoid->field_1C90[1] *= 0.5;
        }
        if (locked == 0) {
            ZoidWalkSpeed(zoid);
        }
    }
}
#pragma force_active on
extern const f64 lit_859[1] = { 1.0471975333333332 };
#pragma force_active off
extern s32 ZoidSisei(ZoidState *zoid);
extern f64 cos(f64 x);



void ZoidWalkSusumu(ZoidState *zoid)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { ZoidWalkSusumu_vs3(zoid); return; }
#endif
    f32 move;
    f32 dy;
    f32 next[3];
    f32 cur[3];
    f32 delta;
    u16 selector2;
    f32 speed;
    f32 vec[3];
    f32 length;
    f32 slope;
    f32 adjust[3];
    u8 *control;
    f32 target;
    f32 limit;
    f32 angle;
    f32 gap;
    f32 roll;
    f32 dx;
    f32 dz;
    f32 v;
    f32 step;
    s32 anim;
    u16 normal;
    s32 index;
    s32 blocked;
    s32 i;
    s32 j;

    if (zoid != (void *)0 && zoid->joint != (void *)0) {
        control = (u8 *)zoid->anim_data;
        target = zoid->steer;
        if (zoid->f_base_joint != 0) {
            if (absf(zoid->f_base_ry - target) < DEG(5)) {
                zoid->f_base_ry = target;
            }
            if (zoid->f_base_ry < target) {
                zoid->f_base_ry += DEG(3);
                if (zoid->f_base_ry > target) {
                    zoid->f_base_ry = target;
                }
            }
            if (zoid->f_base_ry > target) {
                zoid->f_base_ry -= DEG(3);
                if (zoid->f_base_ry < target) {
                    zoid->f_base_ry = target;
                }
            }
            if (zoid->f_base_ry > DEG((f32) * (s32 *)(control + 0xC8))) {
                zoid->f_base_ry = DEG((f32) * (s32 *)(control + 0xC8));
            }
            if (zoid->f_base_ry < -DEG((f32) * (s32 *)(control + 0xC8))) {
                zoid->f_base_ry = DEG((f32) - *(s32 *)(control + 0xC8));
            }
        }
        if (zoid->field_1ACC != 0) {
            angle = zoid->senter_roll;
            if (zoid->current_animation == 5 || zoid->current_animation == 4) {
                limit = 10.0f * (zoid->steer * zoid->field_1C90[2]);
            } else {
                limit = 0.0f;
            }
            if (limit < DEG((f32) - *(s32 *)(control + 0x98))) {
                limit = DEG((f32) - *(s32 *)(control + 0x98));
            }
            if (limit > DEG((f32) * (s32 *)(control + 0x98))) {
                limit = DEG((f32) * (s32 *)(control + 0x98));
            }
            if (angle > limit) {
                angle -= DEG(1);
                if (angle < limit) {
                    angle = limit;
                }
            }
            if (angle < limit) {
                angle += DEG(1);
                if (angle > limit) {
                    angle = limit;
                }
            }
            zoid->senter_roll = angle;
        }
        ZoidSisei(zoid);
        if (zoid->b_base_joint != 0) {
            roll = zoid->ground_rz + zoid->senter_roll;
            zoid->field_1CE8 = roll;
            (void)-roll;
            speed = absf(roll) - DEG(45);
            if (speed > 0.0f) {
                zoid->slide_speed = roll > 0.0f ? speed : -speed;
            } else {
                zoid->slide_speed = 0.0f;
            }
        }
        if (zoid->field_1CF8 != 0) {
            zoid->field_1CF8--;
            zoid->field_1C90[0] *= 0.9;
            zoid->field_1C90[2] *= 0.9;
            zoid->field_1C90[1] *= 0.9;
        }
        for (i = 0; i < 3; i++) {
            cur[i] = zoid->position[i];
        }
        cur[1] = zdColPosY(cur, 0);
        next[0] = zoid->field_1C90[2] * wsinf(zoid->heading) + cur[0];
        next[1] = cur[1];
        next[2] = zoid->field_1C90[2] * wcosf(zoid->heading) + cur[2];
        next[1] = zdColPosY(next, &selector2);
        if (selector2 == GROUND_POLYGON_NONE) {
            zoid->heading += 3.0f;
            for (i = 0; i < 3; i++) {
                zoid->position[i] = zoid->field_1C24[i];
            }
            return;
        }
        for (i = 0; i < 3; i++) {
            vec[i] = next[i] - cur[i];
        }
        normal = zoid->ground_polygon;
        length = square_root(vec[0] * vec[0] + vec[2] * vec[2]);
        slope = vec[1];
        if (length != 0.0f) {
            blocked = 0;
            if (normal != GROUND_POLYGON_NONE) {
                index = grdcPolygon[normal].normal_index;
                if (slope > 0.0f && grdcNormal[index].y <= cos(lit_859[0])) {
                    blocked = 1;
                }
            }
            if (slope / length > 1.6) {
                blocked = 1;
            }
            if (blocked != 0) {
                zoid->field_1C90[2] = 0.0f;
                zoid->field_1C90[1] = 0.0f;
                for (i = 0; i < 3; i++) {
                    zoid->position[i] = zoid->field_1C24[i];
                }
                return;
            }
        }
        dx = next[0] - zoid->position[0];
        dy = next[1] - zoid->ground_height;
        (void)-dy;
        dz = next[2] - zoid->position[2];
        target = dx * dx + dy * dy + dz * dz;
        delta = zoid->field_1C90[1] * zoid->field_1C90[1];
        gap = delta - target;
        if (zoid->field_1C90[1] >= 0.0f && zoid->field_1C90[2] >= 0.0f) {
            if (gap > 0.0f) {
                zoid->field_1C90[2] += 0.05;
                if (zoid->field_1C90[2] > zoid->field_1C90[1]) {
                    zoid->field_1C90[2] = zoid->field_1C90[1];
                }
            }
            if (gap < 0.0f) {
                zoid->field_1C90[2] -= 0.05;
                if (zoid->field_1C90[2] < 0.0f) {
                    zoid->field_1C90[2] = 0.0f;
                }
                if (zoid->field_1C90[2] < zoid->field_1C90[1]) {
                    zoid->field_1C90[2] = zoid->field_1C90[1];
                }
            }
        } else if (zoid->field_1C90[1] >= 0.0f && zoid->field_1C90[2] < 0.0f) {
            zoid->field_1C90[2] += 0.05;
        } else if (zoid->field_1C90[1] < 0.0f && zoid->field_1C90[2] >= 0.0f) {
            zoid->field_1C90[2] -= 0.05;
        } else if (zoid->field_1C90[1] < 0.0f && zoid->field_1C90[2] < 0.0f) {
            if (gap > 0.0f) {
                zoid->field_1C90[2] -= 0.05;
                if (zoid->field_1C90[2] < zoid->field_1C90[1]) {
                    zoid->field_1C90[2] = zoid->field_1C90[1];
                }
            }
            if (gap < 0.0f) {
                zoid->field_1C90[2] += 0.05;
                if (zoid->field_1C90[2] > 0.0f) {
                    zoid->field_1C90[2] = 0.0f;
                }
                if (zoid->field_1C90[2] > zoid->field_1C90[1]) {
                    zoid->field_1C90[2] = zoid->field_1C90[1];
                }
            }
        }
        anim = zoid->current_animation;
        move = zoid->field_1C90[2];
        if (anim == 2 || anim == 1) {
            move = 0.0f;
        }
        dx = move * wsinf(zoid->heading);
        dz = move * wcosf(zoid->heading);
        if (zoid->ground_normal_count != 0) {
            step = 0.3f;
            for (j = 0; j < 3; j++) {
                v = zoid->ground_normal_sum[j] /= (f32)zoid->ground_normal_count;
                if (v > 0.0f) {
                    v -= step;
                    if (v < 0.0f) {
                        v = 0.0f;
                    }
                }
                if (v < 0.0f) {
                    v += step;
                    if (v > 0.0f) {
                        v = 0.0f;
                    }
                }
                adjust[j] = 0.1 * v;
            }
            dx += adjust[0];
            dz += adjust[2];
        }
        zoid->position[0] += dx;
        zoid->position[2] += dz;
    }
}

void ZoidWalkSusumu3(ZoidState *zoid)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { ZoidWalkSusumu3_vs3(zoid); return; }
#endif
    f32 next[3];
    f32 cur[3];
    u16 selector2;
    u8 *control;
    f32 target;
    f32 limit;
    f32 angle;
    f32 ground_y;
    f32 gap;
    f32 dx;
    f32 dz;
    f32 delta;
    f32 move;
    s32 anim;
    s32 i;

    if (zoid != (void *)0 && zoid->joint != (void *)0) {
        control = (u8 *)zoid->anim_data;
        target = zoid->steer;
        if (zoid->f_base_joint != 0) {
            if (absf(zoid->f_base_ry - target) < DEG(5)) {
                zoid->f_base_ry = target;
            }
            if (zoid->f_base_ry < target) {
                zoid->f_base_ry += DEG(3);
                if (zoid->f_base_ry > target) {
                    zoid->f_base_ry = target;
                }
            }
            if (zoid->f_base_ry > target) {
                zoid->f_base_ry -= DEG(3);
                if (zoid->f_base_ry < target) {
                    zoid->f_base_ry = target;
                }
            }
            if (zoid->f_base_ry > DEG((f32) * (s32 *)(control + 0xC8))) {
                zoid->f_base_ry = DEG((f32) * (s32 *)(control + 0xC8));
            }
            if (zoid->f_base_ry < -DEG((f32) * (s32 *)(control + 0xC8))) {
                zoid->f_base_ry = DEG((f32) - *(s32 *)(control + 0xC8));
            }
        }
        if (zoid->field_1ACC != 0) {
            angle = zoid->senter_roll;
            if (zoid->current_animation == 5 || zoid->current_animation == 4) {
                limit = 10.0f * (zoid->steer * zoid->field_1C90[2]);
            } else {
                limit = 0.0f;
            }
            if (limit < DEG((f32) - *(s32 *)(control + 0x98))) {
                limit = DEG((f32) - *(s32 *)(control + 0x98));
            }
            if (limit > DEG((f32) * (s32 *)(control + 0x98))) {
                limit = DEG((f32) * (s32 *)(control + 0x98));
            }
            if (angle > limit) {
                angle -= DEG(1);
                if (angle < limit) {
                    angle = limit;
                }
            }
            if (angle < limit) {
                angle += DEG(1);
                if (angle > limit) {
                    angle = limit;
                }
            }
            zoid->senter_roll = angle;
        }
        ZoidSisei(zoid);
        for (i = 0; i < 3; i++) {
            cur[i] = zoid->position[i];
        }
        next[0] = zoid->field_1C90[2] * wsinf(zoid->heading) * wcosf(zoid->high_angle) + cur[0];
        next[1] = zoid->field_1C90[2] * wsinf(-zoid->high_angle) + cur[1];
        next[2] = zoid->field_1C90[2] * wcosf(zoid->heading) * wcosf(zoid->high_angle) + cur[2];
        ground_y = zdColPosY(next, &selector2);
        if (selector2 == GROUND_POLYGON_NONE) {
            zoid->heading += 3.0f;
            for (i = 0; i < 3; i++) {
                zoid->position[i] = zoid->field_1C24[i];
            }
            return;
        }
        if (next[1] < ground_y) {
            next[1] = ground_y;
        }
        dx = next[0] - zoid->position[0];
        ground_y = next[1] - zoid->position[1];
        dz = next[2] - zoid->position[2];
        target = dx * dx + ground_y * ground_y + dz * dz;
        delta = zoid->field_1C90[1] * zoid->field_1C90[1];
        gap = delta - target;
        if (zoid->field_1C90[1] >= 0.0f && zoid->field_1C90[2] >= 0.0f) {
            if (gap > 0.0f) {
                zoid->field_1C90[2] += 0.05;
                if (zoid->field_1C90[2] > zoid->field_1C90[1]) {
                    zoid->field_1C90[2] = zoid->field_1C90[1];
                }
            }
            if (gap < 0.0f) {
                zoid->field_1C90[2] -= 0.05;
                if (zoid->field_1C90[2] < 0.0f) {
                    zoid->field_1C90[2] = 0.0f;
                }
                if (zoid->field_1C90[2] < zoid->field_1C90[1]) {
                    zoid->field_1C90[2] = zoid->field_1C90[1];
                }
            }
        } else if (zoid->field_1C90[1] >= 0.0f && zoid->field_1C90[2] < 0.0f) {
            zoid->field_1C90[2] += 0.05;
        } else if (zoid->field_1C90[1] < 0.0f && zoid->field_1C90[2] >= 0.0f) {
            zoid->field_1C90[2] -= 0.05;
        } else if (zoid->field_1C90[1] < 0.0f && zoid->field_1C90[2] < 0.0f) {
            if (gap > 0.0f) {
                zoid->field_1C90[2] -= 0.05;
                if (zoid->field_1C90[2] < zoid->field_1C90[1]) {
                    zoid->field_1C90[2] = zoid->field_1C90[1];
                }
            }
            if (gap < 0.0f) {
                zoid->field_1C90[2] += 0.05;
                if (zoid->field_1C90[2] > 0.0f) {
                    zoid->field_1C90[2] = 0.0f;
                }
                if (zoid->field_1C90[2] > zoid->field_1C90[1]) {
                    zoid->field_1C90[2] = zoid->field_1C90[1];
                }
            }
        }
        anim = zoid->current_animation;
        move = zoid->field_1C90[2];
        if (anim == 2 || anim == 1) {
            move = 0.0f;
        }
        zoid->position[0] += dx;
        zoid->position[1] += ground_y;
        zoid->position[2] += dz;
    }
}

void ZoidSusumuV(ZoidState *zoid)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { ZoidSusumuV_vs3(zoid); return; }
#endif
    s32 i;
    f32 length;
    f32 ground_y;
    f32 depth;
    u16 selector;
    void *control;
    f32 scaled[3];

    if (zoid != (void *)0 && zoid->joint != (void *)0) {
        control = zoid->anim_data;
        ZoidSisei(zoid);
        length = sLenPoint3dR(zoid->launch_velocity);
        if (length > 2.8) {
            for (i = 0; i < 3; i++) {
                scaled[i] = 2.8 * zoid->launch_velocity[i] / length;
            }
        } else {
            for (i = 0; i < 3; i++) {
                scaled[i] = zoid->launch_velocity[i];
            }
        }
        for (i = 0; i < 3; i++) {
            zoid->position[i] += scaled[i];
        }
        zoid->launch_velocity[1] -= 0.04;
        length = sLenPoint3dR(zoid->launch_velocity);
        if (length > 2.8) {
            for (i = 0; i < 3; i++) {
                zoid->launch_velocity[i] = 2.8 * zoid->launch_velocity[i] / length;
            }
        }
        ground_y = zdColPosY(zoid->position, &selector);
        depth = ground_y - zoid->position[1];
        if (depth > 0.0f) {
            zoid->height_offset_speed = 0.0f;
            zoid->height_offset -= depth;
            zoid->position[1] += depth;
        }
        zoid->ground_polygon = selector;
    }
}

void ZoidSusumuStepV(ZoidState *zoid)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { ZoidSusumuStepV_vs3(zoid); return; }
#endif
    s32 i;
    f32 length;
    f32 ground_y;
    f32 depth;
    u16 selector;
    void *control;
    f32 scaled[3];

    if (zoid != (void *)0 && zoid->joint != (void *)0) {
        control = zoid->anim_data;
        ZoidSisei(zoid);
        length = sLenPoint3dR(zoid->launch_velocity);
        if (length > 1.8) {
            for (i = 0; i < 3; i++) {
                scaled[i] = 1.8 * zoid->launch_velocity[i] / length;
            }
        } else {
            for (i = 0; i < 3; i++) {
                scaled[i] = zoid->launch_velocity[i];
            }
        }
        for (i = 0; i < 3; i++) {
            zoid->position[i] += scaled[i];
        }
        zoid->launch_velocity[1] -= 0.04;
        length = sLenPoint3dR(zoid->launch_velocity);
        if (length > 1.8) {
            for (i = 0; i < 3; i++) {
                zoid->launch_velocity[i] = 1.8 * zoid->launch_velocity[i] / length;
            }
        }
        ground_y = zdColPosY(zoid->position, &selector);
        depth = ground_y - zoid->position[1];
        if (depth > 0.0f) {
            zoid->height_offset_speed = 0.0f;
            zoid->height_offset -= depth;
            zoid->position[1] += depth;
        }
        zoid->ground_polygon = selector;
    }
}
typedef struct ZoidStepLaunch {
    u8 reserved_0000[0x1EA4];
    f32 step_launch[3];
} ZoidStepLaunch;


void ZoidSusumuStepVF(ZoidState *zoid)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { ZoidSusumuStepVF_vs3(zoid); return; }
#endif
    u16 sel;
    void *anim;
    f32 length;
    f32 y;
    s32 i;

    if (zoid != (void *)0 && zoid->joint != (void *)0) {
        anim = zoid->anim_data;
        ZoidSisei(zoid);
        ((ZoidStepLaunch *)zoid)->step_launch[1] = 0.0f;
        for (i = 0; i < 3; i++) {
            zoid->position[i] += ((ZoidStepLaunch *)zoid)->step_launch[i];
        }
        zoid->position[0] += 1.0f;
        y = zdColPosY(zoid->position, &sel);
        length = y - zoid->position[1];
        if (length > 0.0f) {
            zoid->height_offset_speed = 0.0f;
            zoid->height_offset -= length;
            zoid->position[1] += length;
        }
        zoid->ground_polygon = sel;
    }
}
#pragma push
#pragma auto_inline off
void ZoidWalk(ZoidState *zoid)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { ZoidWalk_vs3(zoid); return; }
#endif
    u8 *anim = 0;

    if (zoid != 0)
        anim = (u8 *)zoid->anim_data;
    ZoidWalkSumuSpd(zoid);
    if (anim != 0 && *(s32 *)(anim + 0xF8) == 3)
        ZoidWalkSusumu3(zoid);
    else
        ZoidWalkSusumu(zoid);
}
#pragma pop
typedef struct ZoidControlSpan {
    u8 pad[0x98];
    s32 max_senter_roll;
} ZoidControlSpan;

void zdVaSet(ZoidState *zoid)
{
    ZoidControlSpan *control;
    f32 speed;
    f32 target;
    f32 current;
    f32 difference;
    f32 step = 2.0 * 3.1415926 * 2.0 / 360.0;

    if (zoid != (void *)0 && zoid->joint != (void *)0) {
        speed = zoid->field_1C54;
        control = (ZoidControlSpan *)zoid->anim_data;
        if (speed > 1.0f) {
            speed = 1.0f;
        }
        difference = zoid->step_heading - zoid->heading;
        target = speed * sinf(difference);
        angLimit(&target);
        if (target < DEG((f32)-control->max_senter_roll)) {
            target = DEG((f32)-control->max_senter_roll);
        }
        if (target > DEG((f32)control->max_senter_roll)) {
            target = DEG((f32)control->max_senter_roll);
        }
        current = zoid->senter_roll;
        if (target > current) {
            current += step;
            if (target < current) {
                current = target;
            }
        }
        if (target < current) {
            current -= step;
            if (target > current) {
                current = target;
            }
        }
        zoid->senter_roll = current;
    }
}
void zdJumpMove(ZoidState *zoid)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { zdJumpMove_vs3(zoid); return; }
#endif
    f32 length;
    f32 t;
    f32 sine_angle;
    f32 cosine_angle;
    ZoidAIMode *ai;
    s32 i;

    length = sLenPoint3dR(zoid->velocity);
    if (length > 1.7) {
        for (i = 0; i < 3; i++) {
            zoid->velocity[i] *= 1.7 / length;
        }
    }
    length = sLenPoint3dR(zoid->displacement);
    if (length > 1.7) {
        for (i = 0; i < 3; i++) {
            zoid->displacement[i] *= 1.7 / length;
        }
    }
    zoid->velocity[1] -= 0.025;
    zoid->position[0] += zoid->velocity[0];
    zoid->position[1] += zoid->velocity[1];
    zoid->position[2] += zoid->velocity[2];
    ai = (ZoidAIMode *)zoid->ai;
    if (ai != 0 && ai->mode == 0) {
        ai = 0;
    }
    if (ai == 0) {
        t = zoid->field_1C54 / 200.0f;
        if (t > 1.0f) {
            t = 1.0f;
        }
        sine_angle = zoid->step_heading;
        zoid->position[0] += t * sinf(sine_angle);
        cosine_angle = zoid->step_heading;
        zoid->position[2] += t * cosf(cosine_angle);
    }
}
#pragma push
#pragma auto_inline off
void ZoidSuberi(ZoidState *zoid)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) {
        ZoidSuberi_vs3(zoid);
        return;
    }
#endif
    f32 speed;
    f32 a;
    f32 b;
    if (zoid != (void *)0 && zoid->joint != (void *)0) {
        zoid->slide_frames++;
        speed = zoid->slide_speed;
        if (0.0f == speed) {
            zoid->slide_frames = 0;
            return;
        }
        a = -zoid->heading;
        zoid->position[0] -= 1.5 * (zoid->slide_speed * cosf(a));
        b = -zoid->heading;
        zoid->position[2] -= 1.5 * (zoid->slide_speed * sinf(b));
    }
}
#pragma pop

}
