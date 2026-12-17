#ifdef ZOIDS_PORT64
extern "C" {
#pragma readonly_strings on
#pragma dont_inline on
#pragma bool off
#include "zoid_act_vs3_internal.h"
#include "../../port/include/port_drift.h"

extern ZoidState Zoid[];
extern u32 battle_sim_tick;
extern f64 sin(f64 x);
extern void ZoidSetAnim(ZoidState *zoid, s32 anim);
extern void setAnimRate(HSD_JObj *joint, f32 rate);
extern f32 sLenPoint3dR(f32 *point);
extern void ZoidSiseiFace(ZoidState *zoid);
extern f32 zdColPosY(f32 *point, u16 *selector);
extern void zdLinierTm(ZoidState *zoid, s32 frames);
extern void ZoidWalk(ZoidState *zoid);
extern void angLimit(f32 *angle);
extern f32 sinf(f32 x);
extern f32 cosf(f32 x);
extern f32 atan2f(f32 y, f32 x);
extern void getWarn(f32 *position, f32 *out);
extern f32 sColPt(Vec3 *start, Vec3 *end, GroundMask *mask);
extern f32 sLenXZ(f32 x, f32 z);
extern f32 zdGetBasePoly(ZoidState *zoid, f32 *point);
extern void antiV3(ZoidState *zoid);
extern void ZoidWalkSusumu3(ZoidState *zoid);
extern void ZoidWalkJ3(ZoidState *zoid);
extern void ZoidWalkSpeed(ZoidState *zoid);
extern f32 ZoidCalcAngle(ZoidState *zoid, Vec3 *point);
extern s32 ZoidSisei(ZoidState *zoid);
extern void ZoidWalkJ(ZoidState *zoid);
extern s32 zdFaceAtk(ZoidState *zoid, f32 distance, f32 offset);
extern u32 zdsMotTBL[];
extern void ZoidWalkSumuSpd(ZoidState *zoid);
extern f64 cos(f64 x);
extern void ZoidWalkSusumu(ZoidState *zoid);
extern void zdVaSet(ZoidState *zoid);
extern void zdJumpMove(ZoidState *zoid);
extern void zdAtackSetEffect(ZoidState *zoid, s32 attack);
extern void zdVoiceScG(ZoidState *zoid, s32 voice);
extern void sEffectSet(s32 type, s32 mode, f32 *position, HSD_JObj *source, ZoidState *zoid);
extern void HSD_JObjAnimAll(HSD_JObj *joint);

#ifdef ZOIDS_PORT64
void ZoidWalkSpeed_vs3(ZoidState *zoid)
{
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
    s32 rate_anim;
    f32 rate = 1.0f;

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
    if ((anim == 2 || anim == 4 || anim == 5) && control->f0F8 == 0 && zoid_vs3(zoid)->flight_mode_170 == 0)
        half = 1;
    if (control->f0F4 == 0 || (!zoid->feet[2].joint && !zoid->feet[3].joint))
        half = 0;
    /* ZoidGrdON_vs3 also resolves the body against walkable ground. Idle
       poses can hold all four animated feet above that floor through the
       countdown. Do not treat those frames as a fall when walking starts. */
    if (control->f0F4 == 4 && zoid->action == 0 && zoid->jump_phase == 0 &&
        zoid->grounded && zoid->ground_polygon != GROUND_POLYGON_NONE)
        half = 0;
    for (int i = 0; half && i < 4; ++i)
        if (zoid->feet[i].joint && zoid->feet[i].no_contact_frames < 90)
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
            steer = DEG(10) * ((1.0 + sin(3.141592 * (battle_sim_tick * 2) / 120.0)) / 2.0) + steer;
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
    if (speed > max && zoid->booster_on == 0 && zoid_vs3(zoid)->option6_16c == 0)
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
                    zoid->field_1DF8 = 120;
                }
            } else {
                zoid->field_1DF8 = 0;
            }
        } else {
            zoid->field_1DF8 = 0;
        }
    } else {
        zoid->field_1DF8 = 0;
    }
    if (anim != 1)
        zoid->anim1_frames = 0;
    if (anim == 1 && zoid->anim1_frames > 600 && zoid->animation_looped != 0) {
        zoid->anim1_frames = 0;
        anim = 2;
    }
    if (zoid->current_animation == 2 && anim == 1)
        anim = 2;
    if (zoid_vs3(zoid)->option6_16c != 0 && anim != 3) {
        if (anim > 1 && anim < 3) anim = 1;
        else if (anim > 3 && anim < 7) anim = 6;
    }
    zoid->anim1_frames++;
    rate_anim = anim;
    if (zoid_vs3(zoid)->option6_16c == 0 && rate_anim == 6) rate_anim = 5;
    if (zoid->current_animation == 2 && zoid->animation_stopped != 0)
        rate_anim = 1;
    if (rate_anim != zoid->current_animation)
        ZoidSetAnim(zoid, rate_anim);
    if (rate_anim == 7)
        rate = (f32)-control->anim7_rate * speed;
    if (rate_anim == 4)
        rate = (f32)control->anim4_rate * speed;
    if (anim == 5)
        rate = 0.1 * control->anim5_rate * speed;
    if (anim == 6)
        rate = 0.1 * control->anim6_rate * speed;
    zoid_vs3(zoid)->anim_rate_1de8 = rate;
    setAnimRate(zoid->joint, rate);
    zoid->steer = steer;
    if (zoid->field_1C90[2] > 0.0f)
        zoid->heading += 0.1 * zoid->steer;
    if (zoid->field_1C90[2] < 0.0f)
        zoid->heading -= 0.1 * zoid->steer;
}

#endif

#ifdef ZOIDS_PORT64
void zdFace_vs3(ZoidState *zoid)
{
    f32 yaw;
    f32 pitch;
    f32 pos[3];
    f32 tpos[3];
    f32 angle;
    f32 dy;
    f32 dx;
    f32 dz;
    f32 dist;
    ZoidState *target;
    f32 limit;
    f32 yaw_step = 7.0f * (3.14159265f / 180.0f);
    f32 pitch_limit = 60.0f * (3.14159265f / 180.0f);
    f32 pitch_step = 0.2f * (3.14159265f / 180.0f);
    u8 *data;
    HSD_JObj *joint;
    s32 i;

    if (zoid == (void *)0)
        return;
    if (zoid->joint == (void *)0)
        return;
    if ((battle_sim_tick & 1) == (zoid->index & 1))
        return;
    data = (u8 *)zoid->anim_data;
    limit = 2.0 * (3.1415926 * (f32)*(s32 *)(data + 0xcc)) / 360.0;
    if (zoid->face_lock != 0 || zoid->action == 12)
        limit = 0.0f;
    if (zoid->target_pending != 0) {
        target = &Zoid[zoid->target_slot];
        if (target->joint == (void *)0) {
            yaw = 0.0f;
            pitch = 0.0f;
        } else {
            GETPOS(zoid, pos)
            GETPOS(target, tpos)
            dz = tpos[2] - pos[2];
            dx = tpos[0] - pos[0];
            dy = tpos[1] - pos[1];
            dist = square_root(dx * dx + dz * dz);
            angle = atan2f(dx, dz);
            yaw = angle - zoid->heading;
            angLimit(&yaw);
            pitch = atan2f(-dy, dist);
            angLimit(&pitch);
        }
    } else {
        yaw = 0.0f;
        pitch = 0.0f;
    }
    if (yaw < 0.0f && yaw < -limit)
        yaw = -limit;
    if (yaw > 0.0f && yaw > limit)
        yaw = limit;
    if (pitch < 0.0f && pitch < -pitch_limit)
        pitch = -pitch_limit;
    if (pitch > 0.0f && pitch > pitch_limit)
        pitch = pitch_limit;
    angLimit(&zoid->face_yaw);
    angLimit(&zoid->face_pitch);
    if (zoid->face_yaw > yaw) {
        zoid->face_yaw -= yaw_step;
        if (zoid->face_yaw < yaw)
            zoid->face_yaw = yaw;
    }
    if (zoid->face_yaw < yaw) {
        zoid->face_yaw += yaw_step;
        if (zoid->face_yaw > yaw)
            zoid->face_yaw = yaw;
    }
    if (zoid->face_pitch > pitch) {
        zoid->face_pitch -= pitch_step;
        if (zoid->face_pitch < pitch)
            zoid->face_pitch = pitch;
    }
    if (zoid->face_pitch < pitch) {
        zoid->face_pitch += pitch_step;
        if (zoid->face_pitch > pitch)
            zoid->face_pitch = pitch;
    }
}

#endif

#ifdef ZOIDS_PORT64
extern f32 beSide(f32 value, f32 target, f32 step);
s32 ZoidSisei_vs3(ZoidState *zoid)
{
    if ((battle_sim_tick & 1) == (zoid->index & 1))
        return 0;
    if (zoid->action == 0xc) {
        zoid->f_base_ry = beSide(zoid->f_base_ry, 0.0f, 0.05f);
        zoid->senter_roll = beSide(zoid->senter_roll, 0.0f, 0.05f);
    }
    if (zoid->field_1ACC != 0) {
        f32 angle = zoid->senter_roll;
        HSD_JObjSetTranslateX(zoid->field_1ACC, zoid->senter_translation_y * sinf(angle));
        HSD_JObjSetTranslateY(zoid->field_1ACC, zoid->senter_translation_y * cosf(angle));
        HSD_JObjSetTranslateZ(zoid->field_1ACC, zoid->senter_translation_z - absf(zoid->senter_translation_y * sinf(angle)));
    }
    if (zoid->f_base_joint != 0)
        HSD_JObjSetRotationY(zoid->f_base_joint, zoid->f_base_ry);
    ZoidSiseiFace(zoid);
    return 0;
}
#endif

#ifdef ZOIDS_PORT64
void ZoidWalkJ_vs3(ZoidState *zoid)
{
    if (zoid != 0 && zoid->joint != 0) {
        f32 dx = zoid->displacement[0], dz = zoid->displacement[2];
        Vec3 position = { zoid->position[0] + dx, zoid->position[1],
                          zoid->position[2] + dz };
        u16 selector;
        zdColPosY((f32 *)&position, &selector);
        zoid->ground_polygon = selector;
        if (selector == 0xffff) {
            getWarn(zoid->position, (f32 *)&position);
            zoid->heading += ZoidCalcAngle(zoid, &position);
        } else {
            zoid->position[0] += dx;
            zoid->position[2] += dz;
            ZoidSisei(zoid);
        }
    }
}
#endif

#ifdef ZOIDS_PORT64
void ZoidWalkJ3_vs3(ZoidState *zoid)
{
    if (zoid != 0 && zoid->joint != 0 && zoid->anim_data != 0) {
        f32 cos_high = cosf(zoid->high_angle);
        f32 sin_high = sinf(zoid->high_angle);
        f32 vx = zoid->field_1C90[1] * sinf(zoid->heading);
        f32 vz = zoid->field_1C90[1] * cosf(zoid->heading);
        f32 len = sLenXZ(vx, vz);
        Vec3 point = { zoid->position[0] + vx * cos_high, zoid->position[1],
                       zoid->position[2] + vz * cos_high };
        u16 selector;
        zdColPosY((f32 *)&point, &selector);
        zoid->ground_polygon = selector;
        if (selector == 0xffff) {
            getWarn(zoid->position, (f32 *)&point);
            zoid->heading += ZoidCalcAngle(zoid, &point);
        } else {
            zoid->position[0] += vx * cos_high;
            zoid->position[2] += vz * cos_high;
            zoid->position[1] -= len * sin_high;
            ZoidSisei(zoid);
        }
    }
}
#endif

#ifdef ZOIDS_PORT64
void ZoidWalkSumuSpd_vs3(ZoidState *zoid)
{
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
        if (zoid->booster_on == 0 && zoid_vs3(zoid)->option6_16c == 0) {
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
#endif

#ifdef ZOIDS_PORT64
static s32 zdClimb_vs3(ZoidState *zoid, const f32 *next);
extern "C++" s32 chkSusumu_vs3(HSD_JObj *joint, f32 *point);
extern "C++" void ftSlide_vs3(ZoidState *zoid);
extern void sLinear1D(f32 *value, f32 target, f32 step);

void ZoidWalkSusumu_vs3(ZoidState *zoid)
{
    if (!zoid || !zoid->joint) return;
    ZoidVs3Ext *ext = zoid_vs3(zoid);
    u8 *control = (u8 *)zoid->anim_data;
    f32 target = zoid->steer;
    if (zoid->f_base_joint) {
        if (absf(zoid->f_base_ry - target) < DEG(5)) zoid->f_base_ry = target;
        if (zoid->f_base_ry < target) {
            zoid->f_base_ry += DEG(3);
            if (zoid->f_base_ry > target) zoid->f_base_ry = target;
        }
        if (zoid->f_base_ry > target) {
            zoid->f_base_ry -= DEG(3);
            if (zoid->f_base_ry < target) zoid->f_base_ry = target;
        }
        f32 limit = DEG((f32)*(s32 *)(control + 0xc8));
        if (zoid->f_base_ry > limit) zoid->f_base_ry = limit;
        if (zoid->f_base_ry < -limit) zoid->f_base_ry = -limit;
    }
    if (zoid->field_1ACC) {
        f32 roll = (zoid->current_animation == 4 || zoid->current_animation == 5)
            ? 10.0f * zoid->steer * zoid->field_1C90[2] : 0.0f;
        f32 limit = DEG((f32)*(s32 *)(control + 0x98));
        if (roll < -limit) roll = -limit;
        if (roll > limit) roll = limit;
        sLinear1D(&zoid->senter_roll, roll, 0.01745329238474369f);
    }
    ZoidSisei(zoid);
    if (zoid->b_base_joint) {
        f64 factor = zoid->field_1C90[2];
        if (factor > 1.0) factor = 1.0;
        if (factor < 0.1) factor = 0.0;
        f32 roll = (zoid->ground_rz + zoid->senter_roll) * factor;
        zoid->field_1CE8 = roll;
        f32 excess = absf(roll) - 0.78539815;
        zoid->slide_speed = excess <= 0.0f ? 0.0f : (roll > 0.0f ? excess : -excess);
    }
    if (zoid->field_1CF8) {
        --zoid->field_1CF8;
        for (s32 i = 0; i < 3; ++i) zoid->field_1C90[i] *= 0.9;
    }
    f32 direction[3] = { zoid->field_1C90[2] * sinf(zoid->heading), 0.0f,
                         zoid->field_1C90[2] * cosf(zoid->heading) };
    f32 from[3], to[3], cur[3], next[3];
    for (s32 i = 0; i < 3; ++i) {
        cur[i] = zoid->position[i];
        from[i] = cur[i] - 2.0f * direction[i];
        to[i] = cur[i] + 10.0f * direction[i];
    }
    from[1] = zoid->field_1A7C->matrix[1][3];
    to[1] = from[1] + absf((zoid->field_1C90[2] < 0.0f ? 10.0f : 15.0f) * zoid->field_1C90[2]);
    s32 blocked = 0;
    GroundMask mask = GXColorZoid_vs3;
    if (zoid->field_1C90[2] != 0.0f && sColPt((Vec3 *)from, (Vec3 *)to, &mask) != 10000.0f)
        blocked = 1;
    if (zoid->field_1C90[2] < 0.0f &&
        *(u16 *)(zoid->hip_coobj + CO_OFF(0x24)) != GROUND_POLYGON_NONE)
        blocked = 1;
    if (zoid->field_1C90[2] > 0.0f && !blocked && *(s32 *)(control + 4))
        blocked = chkSusumu_vs3(*(HSD_JObj **)zoid->neck_coobj, direction);
    if (blocked) {
        ext->walk_block_timer_1cb8 = 30;
        ext->walk_block_heading_1cbc = zoid->heading;
        if (zoid->field_1C90[2] < 0.0f) ext->walk_block_heading_1cbc += 3.1415926;
        angLimit(&ext->walk_block_heading_1cbc);
        for (s32 i = 0; i < 3; ++i) zoid->field_1C90[i] = 0.0f;
    }
    cur[1] = zdColPosY(cur, 0);
    next[0] = cur[0] + zoid->field_1C90[2] * sinf(zoid->heading);
    next[1] = cur[1];
    next[2] = cur[2] + zoid->field_1C90[2] * cosf(zoid->heading);
    u16 selector;
    next[1] = zdColPosY(next, &selector);
    if (selector == GROUND_POLYGON_NONE) {
        for (s32 i = 0; i < 3; ++i) zoid->position[i] = ext->safe_position_1ebc[i];
        Vec3 warning;
        getWarn(zoid->position, (f32 *)&warning);
        zoid->heading += ZoidCalcAngle(zoid, &warning);
        return;
    }
    if (zdClimb_vs3(zoid, next)) {
        for (s32 i = 0; i < 3; ++i) zoid->field_1C90[i] = 0.0f;
        if (!zoid->ground_normal) {
            for (s32 i = 0; i < 3; ++i) zoid->position[i] = ext->safe_position_1ebc[i];
        } else {
            zoid->position[0] += 0.02 * zoid->ground_normal->x;
            zoid->position[2] += 0.02 * zoid->ground_normal->z;
        }
        return;
    }
    f32 dx = next[0] - zoid->position[0];
    f32 dy = next[1] - zoid->ground_height;
    f32 dz = next[2] - zoid->position[2];
    f32 gap = zoid->field_1C90[1] * zoid->field_1C90[1] - (dx*dx + dy*dy + dz*dz);
    f32 &desired = zoid->field_1C90[1];
    f32 &speed = zoid->field_1C90[2];
    if (desired >= 0.0f && speed >= 0.0f) {
        if (gap > 0.0f) { speed += 0.05; if (speed > desired) speed = desired; }
        if (gap < 0.0f) { speed -= 0.05; if (speed < 0.0f) speed = 0.0f; if (speed < desired) speed = desired; }
    } else if (desired >= 0.0f) speed += 0.05;
    else if (speed >= 0.0f) speed -= 0.05;
    else {
        if (gap > 0.0f) { speed -= 0.05; if (speed < desired) speed = desired; }
        if (gap < 0.0f) { speed += 0.05; if (speed > 0.0f) speed = 0.0f; if (speed > desired) speed = desired; }
    }
    f32 move = (zoid->current_animation == 1 || zoid->current_animation == 2) ? 0.0f : speed;
    zoid->position[0] += move * sinf(zoid->heading);
    f32 vertical = -move * sinf(zoid->ground_rx);
    if (vertical > 0.0f) vertical = 0.0f;
    zoid->position[1] += vertical;
    zoid->position[2] += move * cosf(zoid->heading);
    ftSlide_vs3(zoid);
}
#endif

#ifdef ZOIDS_PORT64
extern "C++" f32 sColPtN_vs3(Vec3 *start, Vec3 *end, GroundMask *mask, u16 *polygon);

void ZoidWalkSusumu3_vs3(ZoidState *zoid)
{
    if (!zoid || !zoid->joint) return;
    ZoidVs3Ext *ext = zoid_vs3(zoid);
    s32 *control = (s32 *)zoid->anim_data;
    f32 steer = zoid->f_base_ry;
    // VS3: unsure: the original leaves this target uninitialized when the angles match.
    f32 steer_target = steer < zoid->steer ? 0.1745329201221466f :
                       steer > zoid->steer ? -0.1745329201221466f : 0.0f;
    sLinear1D(&ext->walk_steer_rate_1cac, steer_target, 0.005235987715423107f);
    steer += ext->walk_steer_rate_1cac;
    if ((steer_target > 0.0f && steer > zoid->steer) ||
        (steer_target < 0.0f && steer < zoid->steer)) steer = zoid->steer;
    f32 limit = DEG((f32)control[0x32]);
    if (steer > limit) steer = limit;
    if (steer < -limit) steer = -limit;
    if (zoid->f_base_joint) zoid->f_base_ry = steer;
    if (zoid->f_base_ry == zoid->steer) ext->walk_steer_rate_1cac = 0.0f;
    if (zoid->field_1ACC) {
        f32 desired = (zoid->current_animation == 4 || zoid->current_animation == 5) ? zoid->steer : 0.0f;
        limit = DEG((f32)control[0x26]);
        if (desired > limit) desired = limit;
        if (desired < -limit) desired = -limit;
        f32 rate_target = zoid->senter_roll < desired ? 0.1745329201221466f :
                          zoid->senter_roll > desired ? -0.1745329201221466f : 0.0f;
        sLinear1D(&ext->walk_roll_rate_1af4, rate_target, 0.0008726646192371845f);
        f32 roll = zoid->senter_roll + ext->walk_roll_rate_1af4;
        if ((rate_target > 0.0f && roll > desired) || (rate_target < 0.0f && roll < desired)) roll = desired;
        if (roll > limit) roll = limit;
        if (roll < -limit) roll = -limit;
        if (roll == desired) ext->walk_roll_rate_1af4 = 0.0f;
        zoid->senter_roll = roll;
    }
    antiV3(zoid);
    f32 speed = zoid->field_1C90[2];
    f32 direction[3] = { speed * sinf(zoid->heading) * cosf(zoid->high_angle),
                         speed * sinf(-zoid->high_angle),
                         speed * cosf(zoid->heading) * cosf(zoid->high_angle) };
    f32 from[3], far[3], near[3];
    for (s32 i = 0; i < 3; ++i) {
        from[i] = zoid->position[i] - 2.0f * direction[i];
        far[i] = zoid->position[i] + 20.0f * direction[i];
        near[i] = zoid->position[i] + 10.0f * direction[i];
    }
    from[1] = zoid->field_1A7C->matrix[1][3] - 2.0f * direction[1];
    far[1] = zoid->field_1A7C->matrix[1][3] + 20.0f * direction[1];
    near[1] = zoid->field_1A7C->matrix[1][3] + 10.0f * direction[1];
    GroundMask mask = GXColorZoid_vs3;
    u16 poly;
    s32 collision = 0;
    if (sColPtN_vs3((Vec3 *)from, (Vec3 *)far, &mask, &poly) != 10000.0f) {
        collision = 1;
        if (poly != GROUND_POLYGON_NONE && grdcPolygon[poly].normal_index != GROUND_POLYGON_NONE) {
            f32 ny = grdcNormal[grdcPolygon[poly].normal_index].y;
            if (ny < 0.0f || (from[1] < far[1] && absf(ny) > 0.7)) collision = 2;
        }
    }
    mask = GXColorZoid_vs3;
    s32 blocked = sColPt((Vec3 *)from, (Vec3 *)near, &mask) != 10000.0f;
    if (speed > 0.0f && !blocked && control[0]) blocked = chkSusumu_vs3(*(HSD_JObj **)zoid->head_coobj, direction);
    if (speed > 0.0f && !blocked && control[1]) blocked = chkSusumu_vs3(*(HSD_JObj **)zoid->neck_coobj, direction);
    if (blocked) {
        ext->walk_block_timer_1cb8 = 15;
        ext->walk_block_heading_1cbc = zoid->heading;
        angLimit(&ext->walk_block_heading_1cbc);
        for (s32 i = 0; i < 3; ++i) zoid->field_1C90[i] = 0.0f;
    }
    if (ext->walk_block_timer_1cb8) {
        f32 difference = zoid->heading - ext->walk_block_heading_1cbc;
        angLimit(&difference);
        if (absf(difference) < 0.17453292222222222)
            for (s32 i = 0; i < 3; ++i) zoid->field_1C90[i] = 0.0f;
    }
    ZoidSisei(zoid);
    speed = zoid->field_1C90[2];
    f32 next[3] = { zoid->position[0] + speed * sinf(zoid->heading) * cosf(zoid->high_angle),
                    zoid->position[1] + speed * sinf(-zoid->high_angle),
                    zoid->position[2] + speed * cosf(zoid->heading) * cosf(zoid->high_angle) };
    u16 selector;
    f32 ground = zdColPosY(next, &selector);
    if (selector == GROUND_POLYGON_NONE) {
        // VS3: unsure: 1ebc is represented by the BL saved-position field.
        for (s32 i = 0; i < 3; ++i) zoid->position[i] = zoid->field_1C24[i];
        Vec3 warning;
        getWarn(zoid->position, (f32 *)&warning);
        zoid->heading += ZoidCalcAngle(zoid, &warning);
        return;
    }
    if (zoid->field_1AA8 <= ground && next[1] < ground) ground = next[1];
    if (next[1] < ground && !collision) collision = 1;
    if ((collision & 1) && zoid->high_angle > -1.0471975333333332)
        sLinear1D(&zoid->high_angle, -1.0471975803375244f, 0.0872664600610733f);
    if ((collision & 2) && zoid->high_angle < 1.0471975333333332)
        sLinear1D(&zoid->high_angle, 1.0471975803375244f, 0.1745329201221466f);
    f32 dx = next[0] - zoid->position[0], dy = next[1] - zoid->position[1], dz = next[2] - zoid->position[2];
    f32 desired = zoid->field_1C90[1];
    f32 gap = desired * desired - (dx*dx + dy*dy + dz*dz);
    f32 &actual = zoid->field_1C90[2];
    if (desired >= 0.0f && actual >= 0.0f) {
        if (gap > 0.0f) { actual += 0.05; if (actual > desired) actual = desired; }
        if (gap < 0.0f) { actual -= 0.05; if (actual < 0.0f) actual = 0.0f; if (actual < desired) actual = desired; }
    } else if (desired >= 0.0f) actual += 0.05;
    else if (actual >= 0.0f) actual -= 0.05;
    else {
        if (gap > 0.0f) { actual -= 0.05; if (actual < desired) actual = desired; }
        if (gap < 0.0f) { actual += 0.05; if (actual > 0.0f) actual = 0.0f; if (actual > desired) actual = desired; }
    }
    zoid->position[0] += dx;
    zoid->position[1] += dy;
    zoid->position[2] += dz;
    zoid->ground_height = zdGetBasePoly(zoid, next);
}
#endif

#ifdef ZOIDS_PORT64
extern "C" void zdGetDeadPoly_vs3(void *zoid, f32 *position);
extern "C++" void zdLimitHigh_vs3(ZoidState *zoid);

void ZoidSusumuV_vs3(ZoidState *zoid)
{
    if (!zoid || !zoid->joint) return;
    ZoidVs3Ext *ext = zoid_vs3(zoid);
    ZoidSisei(zoid);
    f32 length = sLenPoint3dR(zoid->launch_velocity);
    for (s32 i = 0; i < 3; ++i)
        zoid->position[i] += length > 2.8 ? 2.8 * zoid->launch_velocity[i] / length : zoid->launch_velocity[i];
    zoid->launch_velocity[1] -= 0.04;
    length = sLenPoint3dR(zoid->launch_velocity);
    if (length > 2.8)
        for (s32 i = 0; i < 3; ++i) zoid->launch_velocity[i] = 2.8 * zoid->launch_velocity[i] / length;
    zdGetDeadPoly_vs3(zoid, zoid->position);
    u16 selector;
    f32 ground = zdColPosY(zoid->position, &selector);
    const u16 original = selector;
    if (selector == GROUND_POLYGON_NONE) {
        for (s32 i = 0; i < 3; ++i) {
            zoid->position[i] = ext->safe_position_1ebc[i];
            if (i != 1) zoid->launch_velocity[i] = -zoid->launch_velocity[i];
        }
    }
    if (zoid->field_1AA8 < ground && ext->flight_mode_170) {
        ground = zoid->position[1];
        selector = GROUND_POLYGON_NONE;
    }
    f32 depth = ground - zoid->position[1];
    if (depth > 0.0f) {
        zoid->height_offset_speed = 0.0f;
        zoid->height_offset -= depth;
        zoid->position[1] += depth;
    }
    zoid->ground_polygon = selector;
    // +0x1eb8 is the raw polygon, not +0x1eba (the last valid base polygon).
    ext->ground_object_1eb8 = (s16)original;
}
#endif

#ifdef ZOIDS_PORT64
void ZoidSusumuStepV_vs3(ZoidState *zoid)
{
    if (!zoid || !zoid->joint) return;
    ZoidSisei(zoid);
    f32 length = sLenPoint3dR(zoid->launch_velocity);
    f32 movement[3], from[3], to[3];
    for (s32 i = 0; i < 3; ++i) {
        movement[i] = length > 1.8 ? 1.8 * zoid->launch_velocity[i] / length : zoid->launch_velocity[i];
        from[i] = zoid->position[i] - 2.0f * movement[i];
        to[i] = zoid->position[i] + 3.0f * movement[i];
    }
    from[1] = to[1] = zoid->field_1A7C->matrix[1][3];
    if (sLenPoint3dR(to) == 0.0f) return;
    GroundMask mask = GXColorZoid_vs3;
    if (sColPt((Vec3 *)from, (Vec3 *)to, &mask) != 10000.0f) {
        movement[0] = movement[2] = 0.0f;
        zoid->launch_velocity[0] = zoid->launch_velocity[2] = 0.0f;
    }
    for (s32 i = 0; i < 3; ++i) zoid->position[i] += movement[i];
    zoid->launch_velocity[1] -= 0.04;
    length = sLenPoint3dR(zoid->launch_velocity);
    if (length > 1.8)
        for (s32 i = 0; i < 3; ++i) zoid->launch_velocity[i] = 1.8 * zoid->launch_velocity[i] / length;
    u16 selector;
    zdColPosY(zoid->position, &selector);
    zoid->ground_polygon = selector;
    if (selector == GROUND_POLYGON_NONE) {
        zoid->launch_velocity[0] = 0.5 * (zoid->field_1C24[0] - zoid->position[0]);
        zoid->launch_velocity[2] = 0.5 * (zoid->field_1C24[2] - zoid->position[2]);
        const f32 *safe = zoid_vs3(zoid)->safe_position_1ebc;
        zoid->position[0] = safe[0];
        zoid->position[2] = safe[2];
    }
}
#endif

#ifdef ZOIDS_PORT64
void ZoidSusumuStepVF_vs3(ZoidState *zoid)
{
    if (!zoid || !zoid->joint) return;
    ZoidSisei(zoid);
    ZoidVs3Ext *ext = zoid_vs3(zoid);
    f32 *step = (f32 *)zoid->us_pad_1C2C;
    f32 factor = zoid->action_phase == 0x30 ? 0.5f : 1.0f;
    zoid->launch_velocity[1] = step[1] = 0.0f;
    f32 movement[3], next[3], from[3], to[3];
    for (s32 i = 0; i < 3; ++i) {
        movement[i] = step[i] * factor + zoid->launch_velocity[i];
        next[i] = zoid->position[i] + movement[i];
    }
    f32 length = sLenPoint3dR(movement);
    if (length == 0.0f) return;
    // The original reads the body collision joint's X scale (GC +0x46c -> +0x2c).
    HSD_JObj *body = *(HSD_JObj **)zoid->body_coobj;
    f32 radius = body ? body->scale.x : 0.0f;
    for (s32 i = 0; i < 3; ++i) {
        from[i] = zoid->position[i] - radius * (movement[i] / length) * 0.25f;
        to[i] = zoid->position[i] + radius * (movement[i] / length) * 0.5f;
    }
    from[1] = zoid->field_1A7C->matrix[1][3] - radius * (movement[1] / length) * 0.25f;
    to[1] = zoid->field_1A7C->matrix[1][3] + radius * (movement[1] / length) * 0.5f;
    GroundMask mask = GXColorZoid_vs3;
    f32 hit = sColPt((Vec3 *)from, (Vec3 *)to, &mask);
    if (ext->ground_flags_1eac & 1) hit = 0.0f;
    if (hit < 0.5) {
        // PPC uses index 3 after the probe loop: these stores hit the next fields.
        zoid->knockback[0] = 0.0f;
        step[0] = 0.0f;
    }
    if (hit != 10000.0f) {
        for (s32 i = 0; i < 3; ++i) {
            step[i] *= 0.5;
            zoid->launch_velocity[i] *= 0.99;
            next[i] = zoid->position[i] + step[i] * factor + zoid->launch_velocity[i];
        }
    }
    for (s32 i = 0; i < 3; ++i) zoid->position[i] = next[i];
    zdLimitHigh_vs3(zoid);
    u16 selector;
    f32 ground = zdColPosY(next, &selector);
    if (selector == GROUND_POLYGON_NONE) {
        for (s32 i = 0; i < 3; ++i) {
            zoid->position[i] = ext->safe_position_1ebc[i];
            zoid->launch_velocity[i] = step[i] = 0.0f;
        }
        zdLimitHigh_vs3(zoid);
        Vec3 warning;
        getWarn(zoid->position, (f32 *)&warning);
        zoid->heading += ZoidCalcAngle(zoid, &warning);
    }
    f32 depth = ground - zoid->position[1];
    if (depth > 0.0f) {
        zoid->height_offset_speed = 0.0f;
        zoid->height_offset -= depth;
        zoid->position[1] += depth;
    }
    zoid->ground_polygon = selector;
}
#endif

#ifdef ZOIDS_PORT64
void ZoidWalk_vs3(ZoidState *zoid)
{
    ZoidWalkSumuSpd(zoid);
    if (zoid_vs3(zoid)->flight_mode_170 == 0)
        ZoidWalkSusumu(zoid);
    else
        ZoidWalkSusumu3(zoid);
}
#endif

#ifdef ZOIDS_PORT64
void zdJumpMove_vs3(ZoidState *zoid)
{
    f32 old_z = zoid->position[2];
    if (zoid->grounded != 0) {
        zoid->displacement[0] *= 0.7;
        zoid->displacement[2] *= 0.7;
    }
    zoid->velocity[1] -= 0.025;
    for (s32 i = 0; i < 3; ++i)
        zoid->position[i] += zoid->velocity[i];
    ZoidAIMode *ai = (ZoidAIMode *)zoid->ai;
    if (ai != 0 && ai->mode == 0)
        ai = 0;
    if (ai == 0) {
        f32 t = zoid->field_1C54 / 200.0f;
        if (t > 1.0f) t = 1.0f;
        zoid->position[0] += t * sinf(zoid->step_heading);
        zoid->position[2] += t * cosf(zoid->step_heading);
    }
    GroundMask mask = {{ 0xff, 0, 0, 0 }};
    u16 polygon;
    sColPosAndY((Vec3 *)zoid->position, &polygon, &mask);
    if (polygon == 0xffff) {
        zoid->velocity[0] *= -0.9;
        zoid->velocity[2] *= -0.9;
        zoid->position[2] = old_z;
    }
}
#endif

#ifdef ZOIDS_PORT64
extern s32 sCamNN;

void ZoidSuberi_vs3(ZoidState *zoid)
{
    if (zoid == 0 || zoid->joint == 0 || sCamNN == 4) {
        return;
    }
    zoid->slide_frames++;
    if (zoid->slide_speed == 0.0f) {
        zoid->slide_frames = 0;
    } else if (zoid->slide_frames > 14) {
        zoid->position[0] -= 1.5 * (zoid->slide_speed * cosf(-zoid->heading));
        zoid->position[2] -= 1.5 * (zoid->slide_speed * sinf(-zoid->heading));
    }
}
#endif

#ifdef ZOIDS_PORT64
extern bool zdCanLandQuadruped_vs3(ZoidState *zoid);

static void jump_dust_vs3(ZoidState *zoid, float strength)
{
    if (contact_dust_active()) {
        float p[3] = {zoid->position[0], zoid->ground_height, zoid->position[2]};
        contact_jump(p, zoid->ground_polygon, strength);
    } else {
        sEffectSet(0x3c, 1, 0, zoid->f_base_joint ? zoid->f_base_joint : zoid->joint, 0);
    }
}

void ZoidJump_vs3(ZoidState *zoid)
{
    f32 vy;
    void *cam;
    f32 power[46] = {
        0.0f, 0.3f, 0.34f, 0.4f, 0.47f, 0.5f, 0.57f, 0.6f, 0.66f, 0.69f, 0.7f, 0.76f, 0.79f, 0.8f,
        0.831f, 0.865f, 0.9f, 0.93f, 0.96f, 0.985f, 1.0f, 1.03f, 1.06f, 1.08f, 1.1f, 1.12f, 1.14f,
        1.16f, 1.18f, 1.2f, 1.22f, 1.24f, 1.26f, 1.28f, 1.3f, 1.32f, 1.34f, 1.36f, 1.38f, 1.4f, 1.5f, 1.5f, 1.6f, 1.6f, 1.7f, 0.0f,
    };
    s32 state;
    JumpControlData *control;
    s32 anim;
    s32 mode;
    f32 turn;
    f32 dx;
    f32 push;
    f32 dz;
    Vec3 *normal;

    cam = zoid->camera;
    zoid->slide_frames = 0;
    zoid->field_1C34 = 0;
    if (zoid->requested_action == 1 || zoid->requested_action == 2) {
        zoid->requested_action = 0;
    }
    state = zoid->jump_phase;
    vy = zoid->velocity[1];
    control = (JumpControlData *)zoid->anim_data;
    turn = zoid->field_1C90[0];
    if (state == 0x11 || (state == 0x21 && zoid->grounded == 0)) {
        if (zoid->requested_action == 0xd && zoid->field_1DB0 < 8) {
            zoid->requested_action = 0;
        }
        if (zoid->jump_attack_phase == 0 && zoid->requested_action == 0xd) {
            ZoidSetAnim(zoid, 0x41);
            zdAtackSetEffect(zoid, 5);
            zdVoiceScG(zoid, 0x12);
            zoid->requested_action = 0;
            zoid->jump_attack_phase = 1;
        }
        zoid->requested_action = 0;
    }
    if (zoid->jump_attack_phase == 1 && (state == 0x21 || state == 0x11) && zoid->animation_stopped != 0) {
        ZoidSetAnim(zoid, 0x42);
        zoid->requested_action = 0;
        zoid->jump_attack_phase = 2;
    }
    if (zoid->jump_attack_phase != 0) {
        zoid->field_1DA0 = 5;
    }
    switch (state) {
    case 1:
    case 2:
        if (zoid->camera_joint != 0)
            zoid->field_1CF0 = ((HSD_JObj *)zoid->camera_joint)->matrix[1][3];
        if (control->field_00F8 != 1) {
            jump_dust_vs3(zoid, 0.85f);
        }
        zoid->jump_attack_phase = 0;
        zoid->velocity[0] = 0.0f;
        zoid->velocity[2] = 0.0f;
        zoid->velocity[1] = power[*(s32 *)((u8 *)control + ((state - 1) << 2) + 0xa0)];
        if (control->field_00F8 != -1 && zoid->ground_polygon != 0xffff) {
            normal = &grdcNormal[grdcPolygon[zoid->ground_polygon].normal_index];
            zoid->velocity[0] = 0.01 * normal->x;
            zoid->velocity[2] = 0.01 * normal->z;
            zoid->velocity[1] *= normal->y;
        }
        if (zoid->field_1ACC != 0) {
            push = 0.02 * zoid->senter_roll;
            dx = push * sin(DEG(90) + zoid->heading);
            dz = push * cos(DEG(90) + zoid->heading);
            zoid->velocity[0] += dx;
            zoid->velocity[2] += dz;
        }
        anim = 13;
        if (turn > 0.0f) {
            anim = 17;
        } else if (turn < 0.0f) {
            anim = 21;
        }
        ZoidSetAnim(zoid, anim);
        zoid->jump_phase = 3;
        break;
    case 3:
        if (zoid->animation_stopped != 0 || zoid->animation_looped != 0) {
            anim = 14;
            if (turn > 0.0f) {
                anim = 18;
            } else if (turn < 0.0f) {
                anim = 22;
            }
            zoid->jump_phase = 16;
            ZoidSetAnim(zoid, anim);
            zoid->jump_attack_phase = 0;
        }
        break;
    case 16:
        anim = 14;
        if (turn > 0.0f) {
            anim = 18;
        } else if (turn < 0.0f) {
            anim = 22;
        }
        if (zoid->current_animation != anim) {
            ZoidSetAnim(zoid, anim);
            zdLinierTm(zoid, 30);
        }
        zoid->jump_phase = 17;
        zoid->gene_frames = 0;
        break;
    case 17:
        zoid->gene_frames++;
        zdJumpMove(zoid);
        if (zoid->velocity[1] < 0.0f) {
            zoid->jump_phase = 32;
        }
        if (zoid->velocity[1] < 0.5) {
            zoid->jump_phase = 18;
        }
        break;
    case 18:
        zdJumpMove(zoid);
        if (zoid->velocity[1] < 0.0f) {
            zoid->jump_phase = 32;
        }
        if (zoid->jump_attack_phase == 0) {
            anim = 15;
            if (turn > 0.0f) {
                anim = 19;
            } else if (turn < 0.0f) {
                anim = 23;
            }
            if (zoid->current_animation != anim) {
                ZoidSetAnim(zoid, anim);
                zdLinierTm(zoid, 240);
            }
        }
        break;
    case 32:
        if (zoid->jump_attack_phase == 0) {
            anim = 15;
            if (turn > 0.0f) {
                anim = 19;
            } else if (turn < 0.0f) {
                anim = 23;
            }
            if (zoid->current_animation != anim) {
                ZoidSetAnim(zoid, anim);
                zdLinierTm(zoid, 240);
            }
        }
        zoid->jump_phase = 33;
    case 33:
        zdVaSet(zoid);
        zdJumpMove(zoid);
        mode = 0;
        if (control->field_00F4 != 0) {
            if (zoid->feet[0].joint != 0 && (zoid->feet[0].flags & 1)) {
                mode = 1;
            }
            if (zoid->feet[1].joint != 0 && (zoid->feet[1].flags & 1)) {
                mode = 1;
            }
            if (zoid->feet[2].joint != 0 && (zoid->feet[2].flags & 1)) {
                mode = 1;
            }
            if (zoid->feet[3].joint != 0 && (zoid->feet[3].flags & 1)) {
                mode = 1;
            }
            if (*(u32 *)(zoid->r_leg2_coobj + 0) != 0 && (*(u32 *)(zoid->r_leg2_coobj + CO_OFF(0x14)) != 0 || *(u32 *)(zoid->r_leg2_coobj + CO_OFF(0x18)) != 0)) {
                mode = 1;
            }
            if (*(u32 *)(zoid->r_leg1_coobj + 0) != 0 && (*(u32 *)(zoid->r_leg1_coobj + CO_OFF(0x14)) != 0 || *(u32 *)(zoid->r_leg1_coobj + CO_OFF(0x18)) != 0)) {
                mode = 1;
            }
            if (*(u32 *)(zoid->l_leg2_coobj + 0) != 0 && (*(u32 *)(zoid->l_leg2_coobj + CO_OFF(0x14)) != 0 || *(u32 *)(zoid->l_leg2_coobj + CO_OFF(0x18)) != 0)) {
                mode = 1;
            }
            if (*(u32 *)(zoid->l_leg1_coobj + 0) != 0 && (*(u32 *)(zoid->l_leg1_coobj + CO_OFF(0x14)) != 0 || *(u32 *)(zoid->l_leg1_coobj + CO_OFF(0x18)) != 0)) {
                mode = 1;
            }
        } else if (zoid->foot_contacts != 0 || zoid->grounded != 0) {
            mode = 1;
        }
        if (zoid->displacement[1] > 0.0f) {
            mode = 1;
        }
        if (*(u32 *)(zoid->bust_coobj + CO_OFF(0x18)) != 0) {
            mode = 1;
        }
        if (control->field_00F8 == 1) {
            if (zoid->field_1CF0 >= ((HSD_JObj *)zoid->camera_joint)->matrix[1][3]) {
                mode = 1;
            }
            if (zoid->position[1] <= zoid->ground_height) {
                mode = 1;
            }
        }
        // Brushing the edge of a ramp does not make it a landing.
        if (mode != 0 && control->field_00F4 == 4 && control->field_00F8 == 0 &&
            !zdCanLandQuadruped_vs3(zoid))
            mode = 0;
        if (mode != 0) {
            zoid->jump_phase = 48;
            zoid->field_1DD4 = 60;
        }
        break;
    case 48:
        zoid->jump_attack_phase = 0;
        if (zoid->velocity[1] > -1.2) {
            zoid->action = 0;
            zoid->jump_phase = 0;
            if (zoid->velocity[1] < -0.4 && control->field_00F8 != 1 &&
                (zoid->f_base_joint != 0 || zoid->joint != 0)) {
                jump_dust_vs3(zoid, -zoid->velocity[1]);
            }
            ZoidSetAnim(zoid, 1);
        } else {
            anim = 16;
            if (turn > 0.0f) {
                anim = 20;
            } else if (turn < 0.0f) {
                anim = 24;
            }
            if (control->field_00F8 != -1) {
                jump_dust_vs3(zoid, -zoid->velocity[1]);
            }
            ZoidSetAnim(zoid, anim);
            zoid->jump_phase = 49;
        }
        break;
    case 49:
        zoid->field_1BFC = 0;
        if (zoid->jump_attack_phase != 0) {
            zoid->feet[0].no_contact_frames = 0;
            zoid->feet[1].no_contact_frames = 0;
        }
        zoid->jump_attack_phase = 0;
        if (zoid->animation_stopped != 0 || zoid->animation_looped != 0) {
            zoid->jump_phase = 0;
            zoid->action = 0;
            ZoidSetAnim(zoid, 1);
        }
        break;
    }
    mode = 2;
    if (zoid->jump_phase == 1) {
        mode = 1;
    }
    if (zoid->jump_phase == 48) {
        mode = 0;
    }
    if (zoid->jump_phase == 49) {
        mode = 0;
    }
    if (zoid_vs3(zoid)->flight_mode_170 != 0) {
        mode = 3;
    }
    if (mode == 3) {
        ZoidWalkJ3(zoid);
    }
    if (mode == 2) {
        ZoidWalkJ(zoid);
    }
    if (mode == 1) {
        ZoidWalk(zoid);
    }
}
#endif

#ifdef ZOIDS_PORT64
extern void zdVoiceSc(ZoidState *zoid, s32 voice);

/* The port's ground object array has 0xB0-byte entries (s_grd.cpp). */
typedef struct ZoidGroundObject {
    void *source;
    f32 position[3];
    f32 matrix[3][4];
    f32 inverse[3][4];
    s32 slot;
    void *joint;
    u8 remaining[0x30];
} ZoidGroundObject;
extern ZoidGroundObject obj[50];

void calcAngA_vs3(ZoidState *zoid)
{
    if (!zoid)
        return;
    ZoidVs3Ext *ext = zoid_vs3(zoid);
    if (!ext)
        return;
    if (zoid->target_slot == 0xff)
        zoid->target_pending = 0;
    ext->f_1e94 = zoid->heading;
    if (!zoid->target_pending) {
        if (ext->b_1e87 && ext->object_index_1e89 < 50 &&
            obj[ext->object_index_1e89].joint) {
            f32 *position = obj[ext->object_index_1e89].position;
            ext->f_1e94 = atan2f(position[0] - zoid->position[0],
                                 position[2] - zoid->position[2]);
        }
    } else {
        ZoidState *target = &Zoid[zoid->target_slot];
        if (zoid->ai && ((ZoidAIMode *)zoid->ai)->mode == 2)
            target = &Zoid[((ZoidAIMode *)zoid->ai)->lock_target_index];
        if (!target->joint)
            zoid->target_pending = 0;
        ext->f_1e94 = atan2f(target->position[0] - zoid->position[0],
                             target->position[2] - zoid->position[2]);
    }
}

static void zdStop1Clear_vs3(ZoidState *zoid, ZoidVs3Ext *ext)
{
    ext->slide_speed = 0.0f;
    zoid->field_1C90[0] = zoid->field_1C90[1] = zoid->field_1C90[2] = 0.0f;
}

static void drift_contacts_vs3(ZoidState *zoid, const ZoidVs3Ext *ext)
{
    const float speed = zoid->action_phase ? ext->slide_speed : zoid->field_1C90[2];
    const float heading = zoid->action_phase ? ext->slide_heading : zoid->heading;
    for (s32 i = 0; i < 4; ++i) {
        FootJoint *foot = &zoid->feet[i];
        if (!foot->joint || !(foot->flags & 1)) continue;
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
        if (contact_dust_active()) {
            if (speed > 0.05f && (zoid->action_phase + i) % 3 == 0) {
                const float y = foot->ground_polygon_index == GROUND_POLYGON_NONE ?
                    zoid->ground_height : foot->ground;
                const float p[3] = {foot->joint->matrix[0][3], y, foot->joint->matrix[2][3]};
                drift_contact(p, speed * sinf(heading), speed * cosf(heading), foot->ground_polygon_index);
            }
            continue;
        }
#endif
        sEffectSet(0x39, 1, 0, foot->joint, 0);
    }
}

static s32 zdClimb_vs3(ZoidState *zoid, const f32 *next)
{
    if (zoid->position[1] > next[1] || zoid->ground_polygon == GROUND_POLYGON_NONE)
        return 0;
    Vec3 *normal = &grdcNormal[grdcPolygon[zoid->ground_polygon].normal_index];
    if ((double)normal->y >= cos(1.0471975333333332))
        return 0;
    f32 delta[3] = { next[0] - zoid->position[0], next[1] - zoid->position[1],
                     next[2] - zoid->position[2] };
    f32 length = sLenPoint3dR(delta);
    f32 normal_length = sLenPoint3dR((f32 *)normal);
    f32 product = (f32)((double)length * normal_length);
    f32 dot = (f32)((double)delta[0] * normal->x + (double)delta[1] * normal->y +
                    (double)delta[2] * normal->z);
    f32 angle = product == 0.0f ? 0.0f : (f32)((double)dot / product);
    return (double)angle < -0.2;
}

static void zdStop1Susumu_vs3(ZoidState *zoid)
{
    ZoidVs3Ext *ext = zoid_vs3(zoid);
    if (!ext || !zoid->slider_info)
        return;
    u8 mask = ((u8 *)zoid->slider_info)[0x712];
    f32 current[3], next[3], from[3], to[3], delta[3];
    for (s32 i = 0; i < 3; ++i)
        current[i] = from[i] = to[i] = zoid->position[i];
    from[1] = zoid->field_1A7C->matrix[1][3];
    to[1] = zoid->field_1A7C->matrix[1][3];
    delta[0] = ext->slide_speed * sinf(ext->slide_heading);
    delta[1] = 0.0f;
    delta[2] = ext->slide_speed * cosf(ext->slide_heading);
    current[1] = zdColPosY(current, 0);
    next[0] = current[0] + delta[0];
    next[1] = current[1];
    next[2] = current[2] + delta[2];
    u16 selector;
    next[1] = zdColPosY(next, &selector);
    if (selector == GROUND_POLYGON_NONE || zdClimb_vs3(zoid, next)) {
        zdStop1Clear_vs3(zoid, ext);
        return;
    }
    for (s32 i = 0; i < 3; ++i) {
        from[i] -= delta[i];
        to[i] += 5.0f * delta[i];
    }
    if (zoid->grounded &&
        (((mask & 1) && *(u16 *)(zoid->head_coobj + CO_OFF(0x24)) != GROUND_POLYGON_NONE) ||
         ((mask & 2) && *(u16 *)(zoid->neck_coobj + CO_OFF(0x24)) != GROUND_POLYGON_NONE) ||
          ((mask & 12) && *(u16 *)(zoid->bust_coobj + CO_OFF(0x24)) != GROUND_POLYGON_NONE))) {
        zdStop1Clear_vs3(zoid, ext);
        return;
    }
    GroundMask collision_mask = GXColorZoid_vs3;
    if (sColPt((Vec3 *)from, (Vec3 *)to, &collision_mask) != 10000.0f) {
        zdStop1Clear_vs3(zoid, ext);
        return;
    }
    if (ext->slide_speed != 0.0f) {
        f32 dy = next[1] - current[1];
        f32 slope = atan2f(dy, ext->slide_speed);
        if (dy > 0.0f) {
            ext->slide_speed *= cosf(slope);
            if (ext->slide_speed < 0.0f)
                ext->slide_speed = 0.0f;
            next[0] = current[0] + ext->slide_speed * sinf(ext->slide_heading);
            next[1] = current[1];
            next[2] = current[2] + ext->slide_speed * cosf(ext->slide_heading);
            next[1] = zdColPosY(next, &selector);
        }
        if ((double)dy < -0.55) {
            zoid->position[0] = next[0];
            zoid->position[2] = next[2];
            zoid->action = 2;
            zoid->jump_phase = 0x20;
            return;
        }
    }
    for (s32 i = 0; i < 3; ++i)
        zoid->position[i] = next[i];
}

static void rotAngStopA_vs3(ZoidState *zoid, ZoidVs3Ext *ext, f32 target)
{
    f32 step = (f32)((zoid->target_pending || ext->b_1e87 ? 1.5 : 1.0) *
                     0.1 * (double)zoid->field_1C84);
    f32 diff = target - zoid->heading;
    angLimit(&diff);
    if (diff != 0.0f) {
        if (step < absf(diff)) {
            zoid->heading += diff <= 0.0f ? -step : step;
            angLimit(&zoid->heading);
        } else {
            zoid->heading = target;
        }
    }
}

void ZoidStop1_vs3(ZoidState *zoid)
{
    u8 *control = (u8 *)zoid->anim_data;
    // Human-controlled slots can finish a stop without an AI controller.
    if (!control)
        return;
    ZoidVs3Ext *ext = zoid_vs3(zoid);
    if (!ext)
        return;
    ZoidSisei(zoid);
    drift_contacts_vs3(zoid, ext);
    ext->flags_1c04 |= 1;
    if (zoid->action_phase == 0) {
        if (zoid->target_pending)
            zdVoiceSc(zoid, 0x1d);
        ZoidSetAnim(zoid, 9);
        zdLinierTm(zoid, 30);
        zoid->action_phase = 1;
        ext->slide_heading = zoid->heading;
        ext->slide_speed = zoid->field_1C90[2];
        return;
    }
    if (zoid->animation_stopped || zoid->animation_looped || ext->slide_speed == 0.0f) {
        zoid->action = zoid->requested_action = 0;
        ZoidSetAnim(zoid, 1);
        HSD_JObjAnimAll(zoid->joint);
        zdStop1Clear_vs3(zoid, ext);
        zoid->step_heading = zoid->heading;
        return;
    }
    s32 requested = zoid->requested_action;
    if (requested == 2 || requested == 13 || (requested >= 23 && requested <= 26) ||
        (requested >= 45 && requested <= 48)) {
        zoid->action = 0;
        zoid->field_1C90[0] = zoid->field_1C90[1] = zoid->field_1C90[2] = ext->slide_speed;
    }
    ++zoid->action_phase;
    zoid->field_1BFC = 0;
    zdStop1Susumu_vs3(zoid);
    double decel = (zoid->action_phase < 30 ? 2.0 : 3.0) *
                   ((double)(f32)*(s32 *)(control + 0x310) / 10000.0);
    ext->slide_speed = (f32)((double)ext->slide_speed - decel);
    for (s32 i = 0; i < 3; ++i)
        zoid->field_1C90[i] = (f32)((double)zoid->field_1C90[i] - decel);
    if (zoid->action_phase > 57)
        zdStop1Clear_vs3(zoid, ext);
    if ((!zoid->ai || !zoid->ai_active || ((ZoidAIMode *)zoid->ai)->mode == 0) &&
        (double)absf(zoid->field_1C54) < 0.2) {
        ext->slide_speed = 0.0f;
    }
    if (ext->slide_speed < 0.0f)
        ext->slide_speed = 0.0f;
    for (s32 i = 0; i < 3; ++i)
        if (zoid->field_1C90[i] < 0.0f)
            zoid->field_1C90[i] = 0.0f;
    if (!zoid->target_pending && !ext->b_1e87) {
        if (!zoid->ai_active) {
            if ((double)zoid->field_1C74 < -0.1)
                rotAngStopA_vs3(zoid, ext, (f32)(0.17453292222222222 + (double)zoid->heading));
            if ((double)zoid->field_1C74 > 0.1)
                rotAngStopA_vs3(zoid, ext, (f32)((double)zoid->heading - 0.17453292222222222));
        }
    } else {
        rotAngStopA_vs3(zoid, ext, ext->f_1e94);
    }
}
#endif
}
#endif
