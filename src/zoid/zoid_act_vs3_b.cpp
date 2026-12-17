#ifdef ZOIDS_PORT64
extern "C" {
#pragma readonly_strings on
#pragma dont_inline on
#pragma bool off
#include "zoid_act_vs3_internal.h"
#include "game_mode.h"

extern ZoidState Zoid[];
extern u32 vsyncN;
extern u32 battle_sim_tick;
extern void ZoidSetAnim(ZoidState *zoid, s32 anim);
extern void setAnimRate(HSD_JObj *joint, f32 rate);
extern f32 sLenPoint3dR(f32 *point);
extern f32 zdColPosY(f32 *point, u16 *selector);
extern void zdChgNormal(ZoidState *zoid);
extern void zdLinierTm(ZoidState *zoid, s32 frames);
extern void angLimit(f32 *angle);
extern f32 sinf(f32 x);
extern f32 cosf(f32 x);
extern void getWarn(f32 *position, f32 *out);
extern f32 sColPt(Vec3 *start, Vec3 *end, GroundMask *mask);
extern void ZoidSusumuStepVF(ZoidState *zoid);
extern s32 zdLakkaTest2(ZoidState *zoid);
extern f32 ZoidCalcAngle(ZoidState *zoid, Vec3 *point);
extern f32 beSide(f32 value, f32 target, f32 step);
extern void ZoidSusumuV(ZoidState *zoid);
extern void ZoidSusumuStepV(ZoidState *zoid);
extern s32 sCamNN;
extern void zdAtackSetEffect(ZoidState *zoid, s32 attack);
extern void zdVoiceScG(ZoidState *zoid, s32 voice);
extern void sEffectSet(s32 type, s32 mode, f32 *position, HSD_JObj *source, ZoidState *zoid);
extern void HSD_JObjAnimAll(HSD_JObj *joint);
extern void zdVoiceSc(ZoidState *zoid, s32 voice);
extern void stepMove(ZoidState *zoid);
extern s32 zdCol(ZoidState *zoid, f32 *vec, f32 distance);
extern void PartnerFace(s32 face, s32 frames);
extern void zdSetXYZ(ZoidState *zoid);
extern void sMakeMatrix(HSD_JObj *joint);
extern void zdFootBak(ZoidState *zoid);
extern void ZoidCopyAnim(ZoidState *zoid);
extern void zdCoStartPos(ZoidState *zoid);
extern void zdGenePos(ZoidState *zoid);
extern void OSReport(const char *fmt, ...);
extern void ZoidInitParam(ZoidState *zoid);
extern s32 gameEndF;
extern s32 winF;
extern s32 net_mission(void);
extern s32 net_role(void);
extern void mission_bump_generation(s32 slot);
extern void zdEffectPurge(ZoidState *zoid);
extern void ZoidMove(ZoidState *zoid);
extern void zdCalcRot(ZoidState *zoid);
extern void ZoidCount(ZoidState *zoid);
extern void ZoidSpdA(ZoidState *zoid);
extern void sColGetPolygonCenter(u16 polygon, f32 *center);
extern void zdLinier(ZoidState *zoid);
extern void zdGroundPolyClear(ZoidState *zoid);
extern void ZoidDownBody(ZoidState *zoid);
extern void ZoidGround(ZoidState *zoid);
extern void ZoidCoBAK(ZoidState *zoid, u8 *object);
extern void ZoidGrdON(ZoidState *zoid);
extern void zdCalcCoDmg(ZoidState *zoid);
extern void zdEffectMountInt(ZoidState *zoid);
extern void ZoidInertiaAtk(ZoidState *zoid);
extern f32 sLenPoint3d(Vec3 *first, Vec3 *second);

#ifdef ZOIDS_PORT64
void ZoidTurnR_vs3(ZoidState *zoid, s32 mode)
{
    ZoidVs3Ext *ext = zoid_vs3(zoid);
    u8 *control = (u8 *)zoid->field_2090;
    f32 turn = control ? (f32)*(s32 *)(control + 0x154) : 90.0f;
    f32 diff;

    if (turn <= 0.0f) {
        zoid->action = 0;
        return;
    }
    if (zoid->action_phase == 0) {
        ZoidSetAnim(zoid, 12);
        zoid->action_phase = 1;
        return;
    }
    if (zoid->action_phase != 1)
        return;

    if (mode == 0 && (double)absf(zoid->field_1C54) < 0.04)
        zoid->animation_stopped = 1;
    if (mode == 0 && (zoid->target_pending || ext->b_1e87) && zoid->ai_active == 0) {
        diff = zoid->step_heading - zoid->heading;
        angLimit(&diff);
        if (diff >= 0.0f)
            zoid->animation_stopped = 1;
    }
    if (zoid->ai_active == 0 && !zoid->target_pending && !ext->b_1e87 &&
        zoid->field_1C74 < 0.0f)
        zoid->animation_stopped = 1;
    if (mode == 2 && zoid->target_pending && zoid->target_slot < 16 &&
        (double)absf(zoid->target_angles[zoid->target_slot]) < 0.08726646111111111)
        zoid->animation_stopped = 1;
    if (mode == 3) {
        diff = zoid->field_1C58 - zoid->heading;
        angLimit(&diff);
        if (diff >= 0.0f) {
            zdChgNormal(zoid);
            if ((double)absf(diff) < 0.05235987666666667)
                zoid->heading = zoid->field_1C58;
            else
                zoid->requested_action = 7;
            return;
        }
    }
    if (!zoid->animation_stopped && !zoid->animation_looped) {
        zoid->heading = (f32)((double)zoid->heading -
            (2.0 * 3.1415926 * (double)(turn / 20.0f)) / 360.0);
    } else {
        zoid->action = 0;
        ((JointPose *)zoid->pose)->child->rotation[1] = 0.0f;
        ZoidSetAnim(zoid, 1);
        HSD_JObjAnimAll(zoid->joint);
    }
    if (mode == 3) {
        diff = zoid->field_1C58 - zoid->heading;
        angLimit(&diff);
        if (diff >= 0.0f) {
            zoid->heading = zoid->field_1C58;
            zdChgNormal(zoid);
        }
    }
}
#endif

#ifdef ZOIDS_PORT64
void ZoidTurnL_vs3(ZoidState *zoid, s32 mode)
{
    ZoidVs3Ext *ext = zoid_vs3(zoid);
    u8 *control = (u8 *)zoid->field_2090;
    f32 turn = control ? (f32)*(s32 *)(control + 0x154) : 90.0f;
    f32 diff;

    if (turn <= 0.0f) {
        zoid->action = 0;
        return;
    }
    if (zoid->action_phase == 0) {
        ZoidSetAnim(zoid, 11);
        zoid->action_phase = 1;
        return;
    }
    if (zoid->action_phase != 1)
        return;

    if (mode == 0 && (double)absf(zoid->field_1C54) < 0.04)
        zoid->animation_stopped = 1;
    if (mode == 0 && (zoid->target_pending || ext->b_1e87) && zoid->ai_active == 0) {
        diff = zoid->step_heading - zoid->heading;
        angLimit(&diff);
        if (diff <= 0.0f)
            zoid->animation_stopped = 1;
    }
    if (zoid->ai_active == 0 && !zoid->target_pending && !ext->b_1e87 &&
        zoid->field_1C74 > 0.0f)
        zoid->animation_stopped = 1;
    if (mode == 2 && zoid->target_pending && zoid->target_slot < 16 &&
        (double)absf(zoid->target_angles[zoid->target_slot]) < 0.08726646111111111)
        zoid->animation_stopped = 1;
    if (mode == 3) {
        diff = zoid->field_1C58 - zoid->heading;
        angLimit(&diff);
        if (diff <= 0.0f) {
            zdChgNormal(zoid);
            if ((double)absf(diff) < 0.05235987666666667)
                zoid->heading = zoid->field_1C58;
            else
                zoid->requested_action = 6;
            return;
        }
    }
    if (!zoid->animation_stopped && !zoid->animation_looped) {
        zoid->heading = (f32)((double)zoid->heading +
            (2.0 * 3.1415926 * (double)(turn / 20.0f)) / 360.0);
    } else {
        zoid->action = 0;
        ((JointPose *)zoid->pose)->child->rotation[1] = 0.0f;
        ZoidSetAnim(zoid, 1);
        HSD_JObjAnimAll(zoid->joint);
    }
    if (mode == 3) {
        diff = zoid->field_1C58 - zoid->heading;
        angLimit(&diff);
        if (diff <= 0.0f) {
            zoid->heading = zoid->field_1C58;
            zdChgNormal(zoid);
        }
    }
}
#endif

#ifdef ZOIDS_PORT64
void stepMove_vs3(ZoidState *zoid)
{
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
    if (ai != 0 && zoid->ai_active != 0) {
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
#endif

#ifdef ZOIDS_PORT64
extern "C++" void limitHigh_vs3(f32 *position);
extern "C++" void limitHighAng_vs3(ZoidState *zoid);

static s32 zdActFlyB_susumu_vs3(ZoidState *zoid)
{
    ZoidVs3Ext *ext = zoid_vs3(zoid);
    f32 speed = ext->fly_b_speed_1d60;
    if (speed == 0.0f)
        return 1;
    f32 horizontal = speed * cosf(ext->fly_b_pitch_1d58);
    f32 vertical = speed * sinf(ext->fly_b_pitch_1d58);
    if (horizontal == 0.0f && vertical == 0.0f)
        return 1;

    f32 direction[3] = { horizontal * sinf(ext->fly_b_heading_1d5c),
                         -vertical,
                         horizontal * cosf(ext->fly_b_heading_1d5c) };
    f32 previous[3], next[3], from[3], to[3];
    HSD_JObj *body_joint = *(HSD_JObj **)zoid->body_coobj;
    // VS3: unsure: treat an absent joint's GC low-memory read as zero.
    f32 radius = body_joint ? body_joint->scale.x : 0.0f;
    f32 factor = radius / speed;
    for (s32 i = 0; i < 3; ++i) {
        previous[i] = zoid->position[i];
        next[i] = zoid->position[i] + direction[i];
        f32 base = i == 1 ? (zoid->field_1A7C ? zoid->field_1A7C->matrix[1][3] : 0.0f)
                          : zoid->position[i];
        to[i] = base + factor * direction[i] * 0.5f;
        from[i] = base - factor * direction[i] * 0.25f;
    }
    limitHigh_vs3(next);
    limitHighAng_vs3(zoid);
    GroundMask mask = GXColorZoid_vs3;
    if (sColPt((Vec3 *)from, (Vec3 *)to, &mask) != 10000.0f) {
        zoid->field_1C90[0] = zoid->field_1C90[1] = zoid->field_1C90[2] = 0.0f;
        ext->fly_b_speed_1d60 = 0.0f;
        return 1;
    }
    for (s32 i = 0; i < 3; ++i)
        zoid->position[i] = next[i];
    u16 selector;
    f32 ground = zdColPosY(zoid->position, &selector);
    if (selector == GROUND_POLYGON_NONE) {
        for (s32 i = 0; i < 3; ++i)
            zoid->position[i] = zoid->field_1C24[i];
        ext->fly_b_speed_1d60 = 0.0f;
        Vec3 warning;
        getWarn(zoid->position, (f32 *)&warning);
        zoid->heading += ZoidCalcAngle(zoid, &warning);
        return 1;
    }
    if (ground <= 0.3 + zoid->field_1AA8) {
        if (ground <= zoid->position[1])
            return 0;
        if (zoid->position[1] - 1.0f <= ground) {
            zoid->position[1] = (f32)(ground + 0.5);
            ext->fly_b_speed_1d60 = (f32)(ext->fly_b_speed_1d60 * 0.7);
            if (ext->fly_b_pitch_1d58 > 0.0f)
                ext->fly_b_pitch_1d58 = (f32)(-ext->fly_b_pitch_1d58 * 0.7);
        } else {
            for (s32 i = 0; i < 3; ++i)
                zoid->position[i] = previous[i];
        }
        return 1;
    }
    return 0;
}

void ZoidActFlyB_vs3(ZoidState *zoid)
{
    if (!zoid->slider_info)
        return;
    ZoidVs3Ext *ext = zoid_vs3(zoid);
    if (zoid->action_phase > 0 && zoid->action_phase < 0x30)
        zdActFlyB_susumu_vs3(zoid);
    limitHigh_vs3(zoid->position);
    limitHighAng_vs3(zoid);
    if (zoid->action_phase == 0x10) {
        if (ext->fly_b_speed_1d60 != 0.0f) {
            s32 deceleration = *(s32 *)((u8 *)zoid->anim_data + 0x33c);
            ext->fly_b_speed_1d60 = (f32)(ext->fly_b_speed_1d60 - 0.005 * (f32)deceleration);
            if (ext->fly_b_speed_1d60 < 0.0f)
                ext->fly_b_speed_1d60 = 0.0f;
        }
        if (zoid->field_1C90[2] < 0.0f)
            zoid->field_1C90[2] = 0.0f;
        if (ext->fly_b_speed_1d60 <= zoid->field_1C90[2])
            zoid->action_phase = 0x30;
    } else if (zoid->action_phase == 0) {
        ZoidSetAnim(zoid, 0x41);
        zoid->action_phase = 0x10;
        s32 voice = 1;
        if (GameMode.game_type == 1 || GameMode.game_type == 4) {
            voice = zoid->slot == Zoid[0].slot;
            if (zoid == &Zoid[2])
                voice = 0;
        }
        if (voice)
            zdVoiceScG(zoid, 0x1c);
        zdAtackSetEffect(zoid, 5);
        ext->fly_b_speed_1d60 = zoid->field_1C90[2] +
            (f32)*(s32 *)((u8 *)zoid->anim_data + 0x338);
        ext->fly_b_heading_1d5c = zoid->heading;
        ext->fly_b_pitch_1d58 = zoid->high_angle;
    } else {
        zdChgNormal(zoid);
    }
    zoid->field_1C74 = 0.0f;
}
#endif

#ifdef ZOIDS_PORT64
void ZoidActStep_vs3(ZoidState *zoid)
{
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
    zoid_vs3(zoid)->drift_timer_1ca0 = 0;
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
            zdLinierTm(zoid, 60);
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
        case 0x30:
            ZoidSetAnim(zoid, tblD[zoid->action - 0x17]);
            zoid_vs3(zoid)->step_timer_1dd8 = 60;
            zoid->action_phase = 0x31;
            if (zoid->field_1C90[1] >= 15.0)
                zoid->action_phase = 0x99;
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
#endif

#ifdef ZOIDS_PORT64
void ZoidActStepF_vs3(ZoidState *zoid)
{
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
        if (zoid->action_phase >= 0x10 && zoid->action_phase < 0x31)
            ZoidSusumuStepVF(zoid);
        sLinear1D(&zoid->high_angle, 0.0f, 0.01745329238474369f);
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
#endif

#ifdef ZOIDS_PORT64
void ZoidActDmg2_vs3(ZoidState *zoid)
{
    s32 motions[6] = {44, 45, 46, 47, 48, 49};
    register s32 i;
    u8 *anim;

    anim = (u8 *)zoid->anim_data;
    if (anim != 0 && *(s32 *)(anim + 0x100) != 0) {
        zoid->field_1E50 = 60;
        for (i = 0; i < 3; i++) {
            zoid->knockback[i] = 0.0f;
            zoid->field_1D20[i] = 0.0f;
        }
        zoid->field_1E5C = 0;
    }
    zoid->gene_frames += 1;
    switch (zoid->action_phase) {
    case 0:
        zoid->gene_frames = 0;
        ZoidSetAnim(zoid, motions[zoid->action - 0x1C]);
        zoid->action_phase = 1;
        if (Zoid[2].joint != 0 && zoid == &Zoid[2] && zoid->slot == 0) {
            PartnerFace(4, 60);
        }
        for (i = 0; i < 3; i++) {
            zoid->field_1D20[i] = 0.0f;
        }
        break;
    case 1:
        if (zoid->gene_frames > 120) {
            zoid->action_phase = 0x99;
        }
        if (zoid->animation_stopped == 0 && zoid->animation_looped == 0) {
            break;
        }
    default:
        zoid->action = 0;
        zoid->field_1C90[0] = zoid->field_1C90[1] = zoid->field_1C90[2] = 0.0f;
        zdChgNormal(zoid);
        zdLinierTm(zoid, 60);
        break;
    }
}
#endif

#ifdef ZOIDS_PORT64
extern void sGlobal2Local(HSD_JObj *joint);
static void zdLinearAnimAllBak1_vs3(HSD_JObj *joint, JointPose *pose)
{
    if (!joint || !pose) return;
    for (s32 r = 0; r < 3; ++r)
        for (s32 c = 0; c < 4; ++c) joint->matrix[r][c] = pose->matrix[r][c];
    joint->translation = pose->translation;
    joint->scale = pose->scale;
    for (s32 i = 0; i < 3; ++i) joint->rotation[i] = pose->rotation[i];
    sGlobal2Local(joint);
    joint->translation = pose->translation;
    joint->scale = pose->scale;
    for (s32 i = 0; i < 3; ++i) joint->rotation[i] = pose->rotation[i];
    HSD_JObj *child = joint->child;
    for (JointPose *p = pose->child; child && p; p = p->next, child = child->next)
        zdLinearAnimAllBak1_vs3(child, p);
}
static void zdLinearAnimAllBak_vs3(ZoidState *zoid)
{
    JointPose *pose = (JointPose *)zoid->pose;
    if (zoid->joint && pose) zdLinearAnimAllBak1_vs3(zoid->joint->child, pose->child);
}
void ZoidActDmg3_vs3(ZoidState *zoid)
{
    s32 hit[6] = {50, 51, 52, 53, 55, 54};
    s32 i;
    s32 j;
    s32 k;
    u32 *c;
    ZoidCtl3 *control;
    ZoidAnim3 *anim;
    u8 *slider;

    control = (ZoidCtl3 *)zoid->field_2090;
    anim = (ZoidAnim3 *)zoid->anim_data;
    slider = (u8 *)zoid->slider_info;
    if (control == 0) {
        return;
    }
    if (slider == 0) {
        return;
    }
    c = (u32 *)zoid->bust_coobj;
    if (*c == 0) {
        c = (u32 *)zoid->neck_coobj;
    }
    if (*c == 0) {
        c = (u32 *)zoid->hip_coobj;
    }
    if (*c) {
        (void)0;
    }
    zoid->displacement[0] = 0.0f;
    zoid->displacement[1] = 0.0f;
    zoid->displacement[2] = 0.0f;
    if (zoid->requested_action == 27) {
        zoid->requested_action = 0;
    }
    if (zoid->requested_action == 34) {
        zoid->requested_action = 0;
    }
    zoid->death_pending = 0;
    if (zoid->action_phase > 0 && zoid->action_phase <= 48) {
        ZoidSusumuV(zoid);
        zoid->field_1BFC = 0;
    }
    if (zoid->field_1E50 < 2) {
        zoid->field_1E50 = 2;
    }
    switch (zoid->action_phase) {
    case 0:
        ZoidSetAnim(zoid, hit[zoid->action - 35]);
        zoid->interpolation_remaining = zoid_vs3(zoid)->flight_mode_170 ? 60 : 6;
        zoid->interpolation_duration = zoid->interpolation_remaining;
        zoid->action_phase = 1;
        zoid->field_1E50 = 30;
        for (i = 0; i < 3; i++) {
            zoid->knockback[i] = 0.0f;
            zoid->field_1D20[i] = 0.0f;
        }
        zoid->gene_frames = 0;
    case 1:
        if (slider[0x70b] & 4) {
            zoid->height_offset = 0.0f;
        }
        if (anim->f0F8 == 3)
            zoid->height_offset = 0.0f;
        zoid->death_pending = 0;
        zoid->field_1C34 = 0;
        if (zoid->animation_looped == 0 && zoid->animation_stopped == 0) {
            break;
        }
    case 16:
        ZoidSetAnim(zoid, 56);
        zoid->interpolation_remaining = 60;
        zoid->interpolation_duration = 60;
        zoid->action_phase = 17;
        zoid->position[1] = zoid->position[1] + lit_1704[0] * (0.4 * ((f32)control->f158 / 100.0));
        zoid->grounded = 0;
        if (control->f158 == 0) {
            zoid->action_phase = 32;
        }
        zdSetXYZ(zoid);
        break;
    case 17:
        zoid->gene_frames++;
        if (zoid->gene_frames > 600) {
            zoid->action_phase = 32;
        }
        if (zoid->grounded == 0) {
            break;
        }
    case 32:
        for (j = 0; j < 3; j++) {
            zoid->launch_velocity[j] *= 0.7;
        }
        zoid->gene_frames = 0;
        zoid->launch_velocity[1] *= 0.3;
        zoid->action_phase = 33;
    case 33:
        zoid->launch_velocity[1] *= 0.3;
        zoid->field_1C34 = 0;
        for (k = 0; k < 3; k++) {
            zoid->launch_velocity[k] *= 0.9;
        }
        if (zoid->animation_stopped == 0 && zoid->animation_looped == 0) {
            break;
        }
        zoid->launch_velocity[1] *= 0.3;
    case 48:
        zoid->field_1C34 = 0;
        zoid->action_phase = 49;
        zoid->field_1DBC = 0;
        zoid->launch_velocity[1] *= 0.3;
    case 49:
        zoid->death_pending = 1;
        if (zoid->health <= 0) {
            zoid->health = 0;
            zoid->launch_velocity[1] = 0.0f;
            zoid->action = 42;
            zoid->action_phase = 0;
            zoid->requested_action = 42;
            break;
        }
        if ((s32)zoid->field_1DBC >= control->f15c) {
            if (zoid_vs3(zoid)->flight_mode_170 && (zoid->requested_action == 13 || zoid->requested_action == 2))
                zoid->action = 0;
            if (zoid->requested_action == 13) {
                zdAtackSetEffect(zoid, 7);
                zoid->action_phase = 80;
                zdVoiceScG(zoid, 5);
                break;
            } else if (zoid->requested_action == 2) {
                if (zoid->field_1E50 < 90) {
                    zoid->field_1E50 = 90;
                }
                zoid->action_phase = 96;
                break;
            }
        }
        zoid->field_1DBC++;
        if ((s32)zoid->field_1DBC > control->f160) {
            zoid->action_phase = 64;
        }
        break;
    case 64:
        zoid->field_1C34 = 0;
        ZoidSetAnim(zoid, 57);
        zdLinearAnimAllBak_vs3(zoid);
        zoid->action_phase = 65;
    case 65:
        zoid->field_1C34 = 0;
        if (zoid->field_1E50 < 60) {
            zoid->field_1E50 = 60;
        }
        if (zoid->animation_stopped == 0 && zoid->animation_looped == 0) {
            break;
        }
    default:
    case 153:
        zoid->field_1C90[0] = zoid->field_1C90[1] = zoid->field_1C90[2] = 0.0f;
        zoid->launch_velocity[0] = 0.0f;
        zoid->launch_velocity[1] = 0.0f;
        zoid->launch_velocity[2] = 0.0f;
        zoid->displacement[0] = 0.0f;
        zoid->displacement[1] = 0.0f;
        zoid->displacement[2] = 0.0f;
        zoid->knockback[0] = 0.0f;
        zoid->knockback[1] = 0.0f;
        zoid->knockback[2] = 0.0f;
        zoid->field_1D20[0] = 0.0f;
        zoid->field_1D20[1] = 0.0f;
        zoid->field_1D20[2] = 0.0f;
        zoid->action = 0;
        zoid->requested_action = 0;
        zdChgNormal(zoid);
        break;
    case 80:
        zoid->requested_action = 0;
        ZoidSetAnim(zoid, 62);
        zoid->action_phase = 81;
    case 81:
        if (zoid->animation_stopped == 0 && zoid->animation_looped == 0) {
            break;
        }
        zoid->action_phase = 153;
        break;
    case 96:
        zoid->requested_action = 0;
        ZoidSetAnim(zoid, 58);
        zoid->action_phase = 97;
    case 97:
        if (zoid->animation_stopped == 0 && zoid->animation_looped == 0) {
            break;
        }
        ZoidSetAnim(zoid, 59);
        zoid->launch_velocity[1] = 0.55f;
        zoid->launch_velocity[0] = 0.0f;
        zoid->launch_velocity[2] = 0.0f;
        if (zoid->ground_normal) {
            zoid->launch_velocity[0] = zoid->ground_normal->x;
            zoid->launch_velocity[2] = zoid->ground_normal->z;
        }
        zoid->action_phase = 98;
        zoid->gene_frames = 0;
    case 98:
        ZoidSusumuV(zoid);
        if (zoid->launch_velocity[1] > 0.0f) {
            break;
        }
        ZoidSetAnim(zoid, 60);
        zoid->action_phase = 99;
    case 99:
        zoid->gene_frames++;
        if (zoid->gene_frames > 300) {
            zoid->action_phase = 100;
        }
        if (anim->f0F8 == 1 && zoid->ground_height >= zoid->position[1]) {
            zoid->action_phase = 100;
            break;
        }
        ZoidSusumuV(zoid);
        if (zoid->grounded == 0 && zoid->ground_normal_count == 0) {
            break;
        }
    case 100:
        zoid->launch_velocity[0] = 0.0f;
        zoid->launch_velocity[1] = 0.0f;
        zoid->launch_velocity[2] = 0.0f;
        zoid->displacement[0] = 0.0f;
        zoid->displacement[1] = 0.0f;
        zoid->displacement[2] = 0.0f;
        ZoidSetAnim(zoid, 61);
        zoid->action_phase = 101;
    case 101:
        zoid->launch_velocity[0] = 0.0f;
        zoid->launch_velocity[1] = 0.0f;
        zoid->launch_velocity[2] = 0.0f;
        zoid->displacement[0] = 0.0f;
        zoid->displacement[1] = 0.0f;
        zoid->displacement[2] = 0.0f;
        if (zoid->animation_stopped != 0 || zoid->animation_looped != 0) {
            zoid->action_phase = 153;
        }
        break;
    }
}
#endif

#ifdef ZOIDS_PORT64
extern "C++" void zdAnimRate_vs3(f32 rate, ZoidState *zoid);
void ZoidActDeadly_vs3(ZoidState *zoid)
{
    if (zoid != (void *)0 && zoid->joint != (void *)0) {
        switch (zoid->action_phase) {
        case 0:
            ZoidSetAnim(zoid, 0x34);
            zoid->action_phase = 1;
            break;
        case 1:
            if (zoid->animation_stopped != 0 || zoid->animation_looped != 0) {
                ZoidSetAnim(zoid, 0x38);
                zoid->action_phase = 2;
            } else {
                break;
            }
        case 2:
            if (zoid->animation_stopped != 0 || zoid->animation_looped != 0) {
                ZoidSetAnim(zoid, 0x38);
                zoid->action_phase = 3;
            } else {
                break;
            }
        case 3:
            if (zoid->animation_stopped != 0 || zoid->animation_looped != 0) {
                ZoidSetAnim(zoid, 0x38);
                zoid->action_phase = 4;
            } else {
                break;
            }
        case 4:
            zdAnimRate_vs3(0.0f, zoid);
            zoid->death_pending = 1;
            break;
        }
    }
}
#endif

#ifdef ZOIDS_PORT64
void zdGenePos_vs3(ZoidState *zoid)
{
    if (!zoid || !zoid->joint) return;
    ZoidVs3Ext *ext = zoid_vs3(zoid);
    zoid->position[0] = (f32)zoid->gene_x;
    zoid->position[2] = (f32)zoid->gene_z;
    zoid->position[1] = 100.0f;
    zoid->position[1] = zdColPosY(zoid->position, &zoid->ground_polygon) + 10.0f;
    if (ext->start_height_mode_20b0)
        zoid->position[1] = (f32)ext->start_height_20ac;
    for (s32 i = 0; i < 3; ++i) {
        f32 pos = zoid->position[i];
        zoid->field_1A9C[i] = zoid->field_1C24[i] = zoid->field_1A80[i] = pos;
        // VS3: unsure: these new position caches must be shared by other VS III users.
        ext->position_cache_1a8c[i] = pos;
        zoid->displacement[i] = zoid->knockback[i] = zoid->field_1D20[i] = 0.0f;
        if (zoid->field_1A7C) zoid->field_1A7C->matrix[i][3] = pos;
        zoid->child_matrix[i][3] = pos;
        zoid->field_1A40[i] = pos;
        ext->position_cache_1a34[i] = pos;
        ext->child_anim_previous_1a4c[i] = pos;
        ext->child_anim_current_1a64[i] = pos;
        ext->safe_position_1ebc[i] = pos;
    }
    *(s32 *)zoid->pad_19F8 = 0;
    zdSetXYZ(zoid);
    sMakeMatrix(zoid->joint);
    zdFootBak(zoid);
    ZoidCopyAnim(zoid);
    zdCoStartPos(zoid);
}
#endif

#ifdef ZOIDS_PORT64
void zdModeGene_vs3(ZoidState *zoid)
{
    if (!zoid || !zoid->joint) return;
    ++zoid->gene_frames;
    zdGenePos(zoid);
    if (zoid->gene_frames > 15) {
        zoid->action = 0;
        zoid->requested_action = 2;
        zoid->death_pending = 0;
        zoid->position[1] = 100.0f;
        ZoidVs3Ext *ext = zoid_vs3(zoid);
        if (ext->start_height_mode_20b0)
            zoid->position[1] = (f32)ext->start_height_20ac;
        else
            zoid->position[1] = 1.0f + zdColPosY(zoid->position, (u16 *)0);
        zoid->position[0] = (f32)zoid->gene_x;
        zoid->position[2] = (f32)zoid->gene_z;
    }
}
#endif

#ifdef ZOIDS_PORT64
void ZoidActDeath_vs3(ZoidState *zoid)
{
    s32 max_health;
    s32 gene_x;
    s32 gene_z;
    s32 i;

    if (zoid == (void *)0)
        return;
    if (zoid->joint == (void *)0)
        return;
    zoid->death_pending = 1;
    if (gameEndF != 0)
        return;
    if (winF != 0)
        return;
    zoid->lock_frames++;
    if (zoid->field_20BC == 0)
        return;
    if (zoid->field_20B8 != 0)
        zoid->field_20B8--;
    if (zoid->field_20B8 != 0)
        return;
    zoid->option_use_state = 0;
    gene_x = zoid->gene_x;
    gene_z = zoid->gene_z;
    OSReport("geneX=%d geneZ=%d \n", gene_x, gene_z);
    zdEffectPurge(zoid);
    max_health = zoid->max_health;
    ZoidInitParam(zoid);
    zoid->gene_frames = 0;
    zoid->death_pending = 1;
    zoid->gene_x = gene_x;
    zoid->gene_z = gene_z;
    zoid->health = max_health;
    zoid->max_health = max_health;
    zoid->field_20B8 = zoid->field_20B4;
    zoid->field_20BC--;
    zoid->position[0] = zoid->gene_x;
    zoid->position[2] = zoid->gene_z;
    zoid->position[1] = 100.0f;
    zoid->position[1] = 1.0f + zdColPosY(zoid->position, 0);
    if (zoid_vs3(zoid)->start_height_mode_20b0)
        zoid->position[1] = (f32)zoid_vs3(zoid)->start_height_20ac;
    for (i = 0; i < 3; i++) {
        zoid->field_1A9C[i] = zoid->position[i];
        zoid->field_1C24[i] = zoid->position[i];
        zoid->field_1A80[i] = zoid->position[i];
        zoid->displacement[i] = 0.0f;
        (&zoid->knockback[0])[i] = 0.0f;
        zoid->field_1D20[i] = 0.0f;
    }
    zdSetXYZ(zoid);
    sMakeMatrix(zoid->joint);
    ZoidCopyAnim(zoid);
    zdCoStartPos(zoid);
    ZoidSetAnim(zoid, 3);
    sMakeMatrix(zoid->joint);
    zoid->position[0] = zoid->gene_x;
    zoid->position[2] = zoid->gene_z;
    zoid->position[1] = zdColPosY(zoid->position, &zoid->ground_polygon);
    if (zoid_vs3(zoid)->start_height_mode_20b0)
        zoid->position[1] = (f32)zoid_vs3(zoid)->start_height_20ac;
    zdSetXYZ(zoid);
    sMakeMatrix(zoid->joint);
    ZoidCopyAnim(zoid);
    zdCoStartPos(zoid);
    zoid->position[0] = zoid->gene_x;
    zoid->position[2] = zoid->gene_z;
    zoid->position[1] = zdColPosY(zoid->position, &zoid->ground_polygon);
    if (zoid_vs3(zoid)->start_height_mode_20b0)
        zoid->position[1] = (f32)zoid_vs3(zoid)->start_height_20ac;
    zdSetXYZ(zoid);
    zoid->action = 0x33;
    if (net_mission() == 21 && net_role() == 1 &&
        GameMode.game_type == 4 && GameMode.map == 21)
        mission_bump_generation(zoid->index);
}
#endif

#ifdef ZOIDS_PORT64
void flyZoid_vs3(ZoidState *zoid)
{
    if (!zoid || !zoid->joint) return;
    u8 *control = (u8 *)zoid->anim_data;
    zdLimitHigh_vs3(zoid);
    if (*(s32 *)(control + 0xf8) == 1 &&
        (zoid->requested_action == 0xc || zoid->requested_action == 0x2c))
        zoid->requested_action = 0;
}
#endif

#ifdef ZOIDS_PORT64
void dmgZoid_vs3(ZoidState *zoid)
{
    if (!zoid || !zoid->joint || zoid->requested_action < 0x22 ||
        zoid->requested_action > 0x28 || zoid->action == 0) return;
    zoid->jump_phase = 0;
    s32 action = zoid->action;
    if ((action >= 1 && action <= 2) || (action >= 0xc && action <= 0x1a) ||
        action == 0x29 || (action >= 0x2c && action <= 0x30) || action == 0x34)
        zoid->action = 0;
}
#endif

#ifdef ZOIDS_PORT64
void zdCalcRot_vs3(ZoidState *zoid)
{
    if (zoid == 0 || zoid->joint == 0 || zoid->anim_data == 0 ||
        zoid->jump_phase != 0 || zoid->action != 0 || zoid->field_1360 != 0)
        return;

    ZoidVs3Ext *ext = zoid_vs3(zoid);
    f32 diff = zoid->step_heading - zoid->heading;
    f32 turn = zoid->field_1C54;
    angLimit(&diff);
    s32 ai_target = zoid->ai_active != 0 && zoid->ai != 0 &&
        *(s32 *)((u8 *)zoid->ai + 0x40) != 0;
    s32 locked = ext->flight_mode_170 != 0 && ai_target;
    if (locked)
        zoid->stick_angle = diff;
    angLimit(&zoid->stick_angle);

    /* Constants are the VS III DOL doubles at 8038A328..8038A340. */
    s32 reverse = diff < -2.6179938333333337 || diff > 2.6179938333333337;
    s32 right = !reverse && diff < -1.0471975333333332;
    s32 left = !reverse && diff > 1.0471975333333332;
    s32 fast = absf(turn) > 0.2;

    if (ext->drift_timer_1ca0 != 0)
        --ext->drift_timer_1ca0;
    if (zoid->current_animation == 5 &&
        0.9 * ((f64)*(s32 *)((u8 *)zoid->anim_data + 0xBC) / 100.0) < zoid->field_1C90[1] &&
        zoid->field_1C90[1] > 0.1)
        ext->drift_timer_1ca0 = 5;
    if (ext->drift_timer_1ca0 != 0 && reverse && fast && ext->flight_mode_170 == 0) {
        zoid->requested_action = 12;
        zoid->action_phase = 0;
        ext->drift_timer_1ca0 = 0;
        return;
    }

    if (ext->flight_mode_170 != 0 || ai_target)
        reverse = 0;
    if (locked)
        right = left = fast = 0;
    if (zoid->current_animation < 4 && zoid->field_1C90[0] == 0.0f) {
        if (right || left) {
            if (fast) {
                zoid->requested_action = right ? 4 : 5;
                zoid->steer = 0.0f;
            }
            return;
        }
    }
    if (reverse && fast) {
        turn = -turn;
        diff = (f32)((f64)diff + 3.1415926);
        angLimit(&diff);
        angLimit(&zoid->step_heading);
    }
    zoid->steer = diff;
    if (absf(diff) < 0.034906584444444444)
        zoid->steer = 0.0f;
    if (locked)
        zoid->steer = diff;
    if (diff >= 0.0f)
        zoid->steer = diff <= 0.034906584444444444 ? 0.0f : diff;
    else
        zoid->steer = diff >= -0.034906584444444444 ? 0.0f : diff;
    if (turn < 0.0f)
        zoid->steer = -zoid->steer;
    zoid->field_1C90[0] = turn;
}
#endif

#ifdef ZOIDS_PORT64
void ZoidCount_vs3(ZoidState *zoid)
{
    if (!zoid) return;
    ZoidVs3Ext *ext = zoid_vs3(zoid);
    if (zoid->field_1C4C) --zoid->field_1C4C;
    if (ext->timer_1dfc) --ext->timer_1dfc;
    if (ext->walk_block_timer_1cb8) --ext->walk_block_timer_1cb8;
    if (ext->timer_1ccc) --ext->timer_1ccc;
}
#endif

#ifdef ZOIDS_PORT64
extern "C++" void sZoidTarget_vs3(ZoidState *zoid);
extern s32 HSD_Randi(s32 maximum);
static void zdCoObjSpark1_vs3(ZoidState *zoid, u8 *part, u32 phase)
{
    if (battle_sim_tick % 20 != phase) return;
    s32 hp = *(s32 *)(part + CO_OFF(0x68));
    s32 maxhp = *(s32 *)(part + CO_OFF(0x6c));
    HSD_JObj *joint = *(HSD_JObj **)part;
    if (maxhp != 0 && hp * 100 / maxhp < 51 && joint)
        sEffectSet(0x28, 2, 0, joint, zoid);
}
static void zdCoObjSpark_vs3(ZoidState *zoid)
{
    u8 *parts[] = { zoid->body_coobj, zoid->head_coobj, zoid->neck_coobj,
        zoid->bust_coobj, zoid->hip_coobj, zoid->l_arm1_coobj, zoid->l_arm2_coobj,
        zoid->r_arm1_coobj, zoid->r_arm2_coobj, zoid->l_leg1_coobj,
        zoid->l_leg2_coobj, zoid->r_leg1_coobj, zoid->r_leg2_coobj,
        zoid->pad_1128, zoid->pad_1128 + 0x9C, zoid->tail_coobjs[0], zoid->tail_coobjs[1], zoid->tail_coobjs[2],
        zoid->tail_coobjs[3], zoid->tail_coobjs[4], zoid->tail_coobjs[5],
        zoid->tail_coobjs[6], zoid->tail_coobjs[7] };
    if (zoid->stel_state != 0 || HSD_Randi(6) != 0) return;
    for (s32 i = 0; i < 23; ++i) {
        if (parts[i]) zdCoObjSpark1_vs3(zoid, parts[i], (u32)i);
    }
}
static bool dashAction(s32 action)
{
    return action == 0x2c || (action >= 0x17 && action <= 0x1a) ||
           (action >= 0x2d && action <= 0x30);
}

void dashLog(ZoidState *zoid, s32 index, s32 action, s32 request, s32 phase)
{
    if (!port_dash_log_enabled ||
        !(dashAction(action) || dashAction(request) || dashAction(zoid->action)))
        return;
    f32 horizontal[3] = {zoid->position[0] - zoid->field_1C24[0], 0.0f,
                         zoid->position[2] - zoid->field_1C24[2]};
    OSReport("dash %s frame=%u zoid=%d action=%02x req=%02x phase=%02x -> %02x/%02x "
             "anim=%d stop=%d loop=%d flight=%d cooldown=%d xz=%.6f dy=%.6f "
             "walk=%.6f/%.6f/%.6f launch=%.6f/%.6f/%.6f\n",
             PORT_IS_VS3 ? "vs3" : "bl", vsyncN, index, action, request, phase,
             zoid->action, zoid->action_phase, zoid->current_animation, zoid->animation_stopped,
             zoid->animation_looped, PORT_IS_VS3 ? zoid_vs3(zoid)->flight_mode_170 : 0,
             PORT_IS_VS3 ? zoid_vs3(zoid)->timer_1dfc : 0, sLenPoint3dR(horizontal),
             zoid->position[1] - zoid->field_1C24[1], zoid->field_1C90[0], zoid->field_1C90[1],
             zoid->field_1C90[2], zoid->launch_velocity[0], zoid->launch_velocity[1],
             zoid->launch_velocity[2]);
    if (!PORT_IS_VS3) return;
    const u8 *prm = (const u8 *)zoid->anim_data;
    const u8 *pa = (const u8 *)zoid->slider_info;
    if (!prm) return;
    if ((request >= 0x2d && request <= 0x30 && zoid->action_phase == 0) ||
        (action == 0x2c && phase == 0)) {
        extern u8 mgI[];
        extern void *mgP;
        const u8 *map = (const u8 *)mgP;
        const u32 *warn = map ? (const u32 *)(map + 0x322c) : 0;
        const s32 *bounds = (const s32 *)(mgI + 0x3248);
        const s32 mount = zoid->weapon_mount == 19 ? 0 : zoid->weapon_mount + 1;
        const HSD_JObj *body = *(HSD_JObj **)zoid->body_coobj;
        OSReport("dash-data vs3 frame=%u zoid=%d "
                 "prm_04=%d prm_98=%d prm_bc=%d prm_c8=%d prm_cc=%d prm_100=%d "
                 "prm_310=%d prm_338=%d prm_33c=%d pa_712=%u mount_flag=%d "
                 "height=%d/%d ai_height=%d/%d warn=%08x/%d/%d radius=%.6f\n",
                 vsyncN, index, *(const s32 *)(prm + 4), *(const s32 *)(prm + 0x98),
                 *(const s32 *)(prm + 0xbc), *(const s32 *)(prm + 0xc8),
                 *(const s32 *)(prm + 0xcc), *(const s32 *)(prm + 0x100),
                 *(const s32 *)(prm + 0x310), *(const s32 *)(prm + 0x338),
                 *(const s32 *)(prm + 0x33c), pa ? pa[0x712] : 0,
                 pa && mount >= 0 && mount < 20 ? pa[16 * mount + 8] : 0,
                 bounds[0], bounds[1], bounds[2], bounds[3], warn ? warn[0] : 0,
                 warn ? (s32)warn[1] : 0, warn ? (s32)warn[2] : 0,
                 body ? body->scale.x : 0.0f);
    }
    const HSD_AObj *aobj = zoid->aobj;
    const s32 anim = zoid->current_animation;
    const u8 *motion = (const u8 *)&Tea_zoiddat[zoid->type] + 2 * anim;
    const u16 poly = zoid->ground_polygon;
    const Vec3 normal = poly != GROUND_POLYGON_NONE
        ? grdcNormal[grdcPolygon[poly].normal_index] : Vec3{0, 0, 0};
    OSReport("dash-input vs3 frame=%u zoid=%d type=%d "
             "prm_d0=%d prm_f8=%d prm_fc=%d prm_314=%d pa_70c=%u "
             "anim=%d frame=%.3f end=%.3f rate=%.3f flags=%08x "
             "se=%d vol=%d effect=%d mount=%d ground=%d feet=%d poly=%u "
             "normal=%.6f/%.6f/%.6f body_contact=%u/%u/%u "
             "pos=%.3f/%.3f/%.3f ground_y=%.3f probe_y=%.3f\n",
             vsyncN, index, zoid->type, *(const s32 *)(prm + 0xd0),
             *(const s32 *)(prm + 0xf8), *(const s32 *)(prm + 0xfc),
             *(const s32 *)(prm + 0x314), pa ? pa[0x70c] : 0,
             anim, aobj ? aobj->current_frame : 0.0f, aobj ? aobj->end_frame : 0.0f,
             aobj ? aobj->rate : 0.0f, aobj ? aobj->flags : 0u,
             *(const s16 *)(motion + 0xee), *(const s16 *)(motion + 0x24c),
             *(const s16 *)(motion + 0x3aa), *(const s16 *)(motion + 0x508),
             zoid->grounded, zoid->ground_normal_count, poly, normal.x, normal.y, normal.z,
             *(const u32 *)(zoid->neck_coobj + CO_OFF(0x18)),
             *(const u32 *)(zoid->bust_coobj + CO_OFF(0x18)),
             *(const u32 *)(zoid->hip_coobj + CO_OFF(0x18)),
             zoid->position[0], zoid->position[1], zoid->position[2], zoid->ground_height,
             zoid->field_1A7C ? zoid->field_1A7C->matrix[1][3] : zoid->position[1]);
}

void ZoidAllMove_vs3(void)
{
    ZoidState *zoid;
    s32 n;
    s32 m;
    s32 k;
    s32 j;
    s32 i;
    ZoidState *partner;
    s32 best;
    s32 count;
    f32 dead;
    f32 after;
    f32 before;
    u16 selector;

    for (i = 0; i < 16; i++) {
        zoid = &Zoid[i];
        if (zoid->joint == 0)
            continue;
        sZoidTarget_vs3(zoid);
        if (zoid->rumble_timer != 0)
            zoid->rumble_timer--;
        if (zoid->field_1E50 != 0)
            zoid->field_1E50--;
        if (zoid->health_bar_timer != 0)
            zoid->health_bar_timer--;
        angLimit(&zoid->heading);
        zdCalcRot(zoid);
        angLimit(&zoid->heading);
        calcAngA_vs3(zoid);
        const s32 action = zoid->action, request = zoid->requested_action, phase = zoid->action_phase;
        ZoidMove(zoid);
        ZoidVs3Ext *ext = zoid_vs3(zoid);
        if (ext->flight_mode_170 == 0 && ext->ground_object_1eb8 == -1 &&
            zoid->action == 0 && ext->anim_attack_flag_1df4 == 0) {
            f32 center[3];
            for (j = 0; j < 3; j++)
                zoid->position[j] = ext->safe_position_1ebc[j];
            sColPosY((Vec3 *)zoid->position, &selector);
            if (zoid->field_1EBA != GROUND_POLYGON_NONE) {
                sColGetPolygonCenter(zoid->field_1EBA, center);
                sLinear1D(&zoid->position[0], center[0], 0.1f);
                sLinear1D(&zoid->position[2], center[2], 0.1f);
            }
        } else if (zoid->ground_polygon != GROUND_POLYGON_NONE) {
            zoid->field_1EBA = zoid->ground_polygon;
        }
        zdColPosY(zoid->position, &selector);
        if (selector == GROUND_POLYGON_NONE) {
            if (ext->ground_object_1eb8 != -1)
                for (j = 0; j < 3; j++) zoid->position[j] = ext->safe_position_1ebc[j];
        } else {
            ext->ground_object_1eb8 = (s16)selector;
            for (j = 0; j < 3; j++) ext->safe_position_1ebc[j] = zoid->position[j];
        }
        zdLinier(zoid);
        zdSetXYZ(zoid);
        sMakeMatrix(zoid->joint);
        zdFootBak(zoid);
        zdGroundPolyClear(zoid);
        if (zoid->action != 0x33) {
            if (zoid->death_pending != 0) ZoidDownBody(zoid);
            if (zoid->death_pending == 0) ZoidGround(zoid);
        }
        angLimit(&zoid->heading);
        zoid->previous_animation = zoid->current_animation;
        zoid->field_1C9C = zoid->field_1C90[0];
        zoid->field_19FC = zoid->position[1] - zoid->field_1C24[1];
        for (m = 0; m < 4; m++) {
            for (n = 0; n < 3; n++)
                zoid->child_matrix[n][m] = zoid->joint->child->matrix[n][m];
        }
        zoid->field_1A40[0] = zoid->joint->child->translation.x;
        zoid->field_1A40[1] = zoid->joint->child->translation.y;
        zoid->field_1A40[2] = zoid->joint->child->translation.z;
        zoid->heading_delta = zoid->joint->child->rotation[1];
        if (zoid->field_1A7C != 0)
            for (j = 0; j < 3; j++) ext->position_cache_1a8c[j] = zoid->field_1A7C->matrix[j][3];
        ZoidSpdA(zoid);
        dashLog(zoid, i, action, request, phase);
        ZoidCoBAK(zoid, zoid->body_coobj);
        ZoidCoBAK(zoid, zoid->head_coobj);
        ZoidCoBAK(zoid, zoid->neck_coobj);
        ZoidCoBAK(zoid, zoid->bust_coobj);
        ZoidCoBAK(zoid, zoid->hip_coobj);
        ZoidCoBAK(zoid, zoid->tail_coobjs[0]);
        ZoidCoBAK(zoid, zoid->l_arm1_coobj);
        ZoidCoBAK(zoid, zoid->r_arm1_coobj);
        ZoidCoBAK(zoid, zoid->l_leg1_coobj);
        ZoidCoBAK(zoid, zoid->r_leg1_coobj);
        ZoidCoBAK(zoid, zoid->l_arm2_coobj);
        ZoidCoBAK(zoid, zoid->r_arm2_coobj);
        ZoidCoBAK(zoid, zoid->l_leg2_coobj);
        ZoidCoBAK(zoid, zoid->r_leg2_coobj);
        ZoidGrdON(zoid);
        ZoidCount(zoid);
        for (k = 0; k < 3; k++) {
            dead = 1.0f / 600.0f;
            sLinear1D(&zoid->knockback[k], 0.0f, dead);
        }
        zdCalcCoDmg(zoid);
        zdEffectMountInt(zoid);
        zdCoObjSpark_vs3(zoid);
        ext->field_1c14 = 0;
    }
    zoid = Zoid;
    partner = &Zoid[2];
    if (zoid->joint != 0 && partner->joint != 0 && sCamNN == 1 && zoid->slot == partner->slot && gameEndF == 0
        && GameMode.game_type == 1) {
        if (partner->max_health == 0)
            partner->max_health = 100;
        before = (f32)partner->field_0150 / (f32)partner->max_health;
        after = (f32)partner->health / (f32)partner->max_health;
        if (before >= 0.5 && after < 0.5) {
            zdVoiceScG(partner, 12);
            PartnerFace(4, 60);
        }
        if (partner->field_0150 != 0 && partner->health == 0 && zoid->health != 0)
            zdVoiceSc(partner, 15);
        if (zoid->field_0150 != 0 && zoid->health == 0 && partner->health != 0)
            zdVoiceSc(zoid, 9);
    }
    if (GameMode.game_type == 1 || GameMode.game_type == 4) {
        i = 0;
        count = 0;
        best = -1;
        for (; i < 16; i++) {
            zoid = &Zoid[i];
            if (zoid->joint != 0 && zoid->slot != Zoid[0].slot) {
                if (zoid->health == 0 && zoid->field_0150 != 0)
                    best = i;
                if (zoid->health != 0)
                    count++;
            }
        }
        if (best != -1)
            zdVoiceSc(&Zoid[best], 8);
    }
    for (i = 0; i < 16; i++) {
        zoid = &Zoid[i];
        if (zoid->joint != 0)
            zoid->field_0150 = zoid->health;
    }
}

#endif

#ifdef ZOIDS_PORT64
void zdAtkSubForPull_vs3(ZoidState *zoid, s32 attack)
{
    if (!zoid || !zoid->joint) return;
    ZoidVs3Ext *ext = zoid_vs3(zoid);
    if (zoid->field_1A78 > 1.0f) zoid->field_1A78 = 1.0f;
    if (zoid->field_1A78 < 0.0f) zoid->field_1A78 = 0.0f;
    f32 z;
    if (zoid->attack_target < 0) {
        z = HSD_JObjGetTranslationZ(zoid->joint->child) * zoid->field_1A78;
    } else {
        ZoidState *target = &Zoid[zoid->attack_target];
        if (!target->joint || zoid->ground_turn || ext->init_field_1a74) return;
        if (*(s16 *)((u8 *)Tea_zoiddat + zoid->type * 0x7fc + attack * 2 + 0x76e) == 0) return;
        f32 range = *(s16 *)((u8 *)Tea_zoiddat + zoid->type * 0x7fc + attack * 2 + 0x6c6);
        if (range == 0.0f) return;
        range += (f32)*(s32 *)((u8 *)zoid->anim_data + 0x2e4) / 10.0;
        if (range == 0.0f) return;
        f32 distance = sLenPoint3d((Vec3 *)zoid->position, (Vec3 *)target->position);
        if (distance < 1.0f) distance = 1.0f;
        f32 scale = distance / range;
        if (scale < 0.1) scale = 0.1f;
        if (scale > 1.0f) scale = 1.0f;
        zoid->field_1A78 = beSide(zoid->field_1A78, scale, 0.1f);
        z = ext->child_anim_current_1a64[2] * zoid->field_1A78;
    }
    HSD_JObjSetTranslateZ(zoid->joint->child, z);
    sMakeMatrix(zoid->joint);
    HSD_JObjSetupMatrix(zoid->joint);
}
#endif

#ifdef ZOIDS_PORT64
s32 zdAtkSubLakka_vs3(ZoidState *zoid)
{
    if (!zoid->slider_info) return 0;
    ZoidLakkaCtl *control = (ZoidLakkaCtl *)zoid->anim_data;
    ZoidVs3Ext *ext = zoid_vs3(zoid);
    if (control->field_00F8 == 1 || control->field_00F8 == 3 || ext->flight_mode_170 != 0)
        return 0;
    s8 mode = ((s8 *)zoid->slider_info)[0x714 + zoid->attack_index];
    if (mode == 1) {
        if (!zoid->grounded) {
            zoid->displacement[1] -= 0.025;
            zoid->position[1] += zoid->displacement[1];
        }
        return 0;
    }
    if (zoid->ground_turn || ext->init_field_1a74)
        for (s32 i = 0; i < 3; ++i) zoid->displacement[i] = 0.0f;
    if (mode == 2) {
        if ((zoid->movement_flags & 3) != 2) return 0;
    } else {
        if (!(zoid->movement_flags & 1) && !zoid->grounded) {
            zoid->displacement[1] -= 0.025;
            zoid->position[1] += zoid->displacement[1];
        }
        if (!zdLakkaTest2(zoid)) {
            if (zoid->action_phase == 3) {
                zoid->displacement[1] -= 0.0075f;
                zoid->position[1] += zoid->displacement[1];
            }
            return 0;
        }
    }
    setAnimRate(zoid->joint, 0.0f);
    for (s32 i = 0; i < 3; ++i)
        zoid->displacement[i] = *(f32 *)((u8 *)zoid + ZS_04E4 + i * 4);
    ZoidInertiaAtk(zoid);
    f32 lift = zoid->height_offset;
    zoid->position[1] += lift;
    zoid->height_offset -= lift;
    zoid->field_1C24[1] += lift;
    zoid->field_1BFC = 0;
    return 1;
}
#endif
}
#endif
