extern "C" {
#pragma readonly_strings on
#pragma bool off
#include "zoid_act_vs3_internal.h"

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
extern void ZoidInertiaAtk(ZoidState *zoid);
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

s32 zdLakkaTest2(ZoidState *zoid)
{
    if (zoid == (void *)0) {
        return 0;
    }
    if (zoid->joint == (void *)0) {
        return 0;
    }
    if ((zoid->movement_flags & 3) != 2) {
        return 0;
    }
    if (zoid->ground_normal_count != 0) {
        return 0;
    }
    if (*(u32 *)(zoid->r_arm2_coobj + CO_OFF(0x18)) != 0) {
        return 0;
    }
    if (*(u32 *)(zoid->r_arm1_coobj + CO_OFF(0x18)) != 0) {
        return 0;
    }
    if (*(u32 *)(zoid->l_arm2_coobj + CO_OFF(0x18)) != 0) {
        return 0;
    }
    if (*(u32 *)(zoid->l_arm1_coobj + CO_OFF(0x18)) != 0) {
        return 0;
    }
    if (*(u32 *)(zoid->r_leg2_coobj + CO_OFF(0x18)) != 0) {
        return 0;
    }
    if (*(u32 *)(zoid->r_leg1_coobj + CO_OFF(0x18)) != 0) {
        return 0;
    }
    if (*(u32 *)(zoid->l_leg2_coobj + CO_OFF(0x18)) != 0) {
        return 0;
    }
    if (*(u32 *)(zoid->l_leg1_coobj + CO_OFF(0x18)) != 0) {
        return 0;
    }
    return 1;
}

#pragma push
#pragma auto_inline off
f32 ZoidCalcAngle(ZoidState *zoid, Vec3 *point)
{
    f32 dx;
    f32 dy;
    f32 dz;
    f32 theta;
    f32 angle;

    if (zoid == (void *)0) {
        return 100.0f;
    }
    if (zoid->joint == (void *)0) {
        return 100.0f;
    }
    dx = point->x - zoid->position[0];
    dy = point->y - zoid->position[1];
    dz = point->z - zoid->position[2];
    if (dx == 0.0f && dz == 0.0f) {
        return 100.0f;
    }
    theta = atan2f(dx, dz);
    angle = theta - zoid->heading;
    angLimit(&angle);
    return angle;
}
#pragma pop
void zdFace(ZoidState *zoid)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { zdFace_vs3(zoid); return; }
#endif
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
    data = (u8 *)zoid->anim_data;
    limit = 2.0 * (3.1415926 * (f32)*(s32 *)(data + 0xcc)) / 360.0;
    if (zoid->face_lock != 0)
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

void ZoidSiseiFace(ZoidState *zoid)
{
    f32 saveA = zoid->face_yaw;
    f32 saveB = zoid->face_pitch;
    f32 yawA;
    f32 yawB;

    zdFace(zoid);
    yawA = zoid->face_yaw;
    if (zoid->buckle_joint != 0)
        HSD_JObjSetRotationY(zoid->buckle_joint, 8.0 * yawA / 53.0);
    if (zoid->field_1AD8 != 0)
        HSD_JObjSetRotationY(zoid->field_1AD8, 20.0 * yawA / 53.0);
    if (zoid->field_1ADC != 0)
        HSD_JObjSetRotationY(zoid->field_1ADC, 25.0 * yawA / 53.0);
    yawB = zoid->face_pitch;
    if (zoid->buckle_joint != 0)
        HSD_JObjSetRotationX(zoid->buckle_joint, 8.0 * yawB / 53.0);
    if (zoid->field_1AD8 != 0)
        HSD_JObjSetRotationX(zoid->field_1AD8, 20.0 * yawB / 53.0);
    if (zoid->field_1ADC != 0)
        HSD_JObjSetRotationX(zoid->field_1ADC, 25.0 * yawB / 53.0);
}
#undef lit_732
#define lit_732 "jobj.h"
#undef lit_733
#define lit_733 "jobj"
#undef lit_734
#define lit_734 "!(jobj->flags & JOBJ_USE_QUATERNION)"
#pragma push
#pragma auto_inline off
s32 ZoidSisei(ZoidState *zoid)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) return ZoidSisei_vs3(zoid);
#endif
    f32 angle;

    if (zoid->field_1ACC != 0) {
        angle = zoid->senter_roll;
        HSD_JObjSetTranslateX(zoid->field_1ACC, zoid->senter_translation_y * sinf(angle));
        HSD_JObjSetTranslateY(zoid->field_1ACC, zoid->senter_translation_y * cosf(angle));
        HSD_JObjSetTranslateZ(zoid->field_1ACC, zoid->senter_translation_z - absf(zoid->senter_translation_y * sinf(angle)));
    }
    if (zoid->f_base_joint != 0) {
        HSD_JObjSetRotationY(zoid->f_base_joint, zoid->f_base_ry);
    }
    ZoidSiseiFace(zoid);
}
#pragma pop
extern void zdEffectMountTm(ZoidState *zoid, s32 mount, s32 effect, s32 tm);

#pragma push
#pragma auto_inline off
void zdAtackSetEffect(ZoidState *zoid, s32 attack)
{
    s32 i;
    s32 effect;
    s32 mount;
    s32 tm;

    tm = Tea_zoiddat[zoid->type].attack_tm[attack];
    for (i = 0; i < 2; i++) {
        effect = Tea_zoiddat[zoid->type].attack_effects[attack][i];
        mount = Tea_zoiddat[zoid->type].attack_effect_mounts[attack][i];
        if (effect > 0 && zoid->weapon_slots[mount].joint != (void *)0) {
            zdEffectMountTm(zoid, mount, effect, tm);
        }
    }
}
#pragma pop
extern void zdAtackSetEffect(ZoidState *zoid, s32 effect);
extern void zdVoiceScG(ZoidState *zoid, s32 voice);
extern void sEffectSet(s32 type, s32 mode, f32 *position, HSD_JObj *source, ZoidState *zoid);
extern void zdJumpMove(ZoidState *zoid);
extern void zdVaSet(ZoidState *zoid);
extern void ZoidWalkJ(ZoidState *zoid);
extern f64 cos(f64 x);

void ZoidJump(ZoidState *zoid)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { ZoidJump_vs3(zoid); return; }
#endif
    f32 vy;
    void *cam;
    f32 power[41] = {
        0.0f, 0.3f, 0.34f, 0.4f, 0.47f, 0.5f, 0.57f, 0.6f, 0.66f, 0.69f, 0.7f, 0.76f, 0.79f, 0.8f,
        0.831f, 0.865f, 0.9f, 0.93f, 0.96f, 0.985f, 1.0f, 1.03f, 1.06f, 1.08f, 1.1f, 1.12f, 1.14f,
        1.16f, 1.18f, 1.2f, 1.22f, 1.24f, 1.26f, 1.28f, 1.3f, 1.32f, 1.34f, 1.36f, 1.38f, 1.4f, 0.0f,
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
        zoid->field_1CF0 = ((HSD_JObj *)zoid->camera_joint)->matrix[1][3];
        if (control->field_00F8 != 1) {
            sEffectSet(0x3c, 1, 0, zoid->f_base_joint, 0);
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
            if (zoid->velocity[1] < -0.8 && control->field_00F8 != 1) {
                sEffectSet(0x3c, 1, 0, zoid->f_base_joint, 0);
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
                sEffectSet(0x3c, 1, 0, zoid->f_base_joint, 0);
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
    if (control != 0 && control->field_00F8 == 3) {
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
#pragma force_active on
static const f32 lit_1626[1] = { -1.0f };
static const f32 lit_1651[1] = { 0.026179938f };
static const f32 lit_1652[1] = { 0.5235988f };
static const f32 lit_1653[1] = { 15.0f };
static const f32 lit_1783[1] = { 3.761582e-37f };
static const f32 lit_1980[1] = { 10000.0f };
#pragma force_active off
#pragma force_active on
void ZoidCount(ZoidState *zoid)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { ZoidCount_vs3(zoid); return; }
#endif
    if (zoid == 0) {
        return;
    }
    if (zoid->field_1C4C != 0) {
        zoid->field_1C4C--;
    }
}
#pragma pop
void ZoidSpdA(ZoidState *zoid)
{
    f32 sum;
    f32 value;
    f64 scale;
    s32 i;

    if (zoid != 0 && zoid->joint != 0) {
        sum = 0.0f;
        for (i = 0; i < 3; i++) {
            zoid->previous_displacement[i] = zoid->displacement[i];
            zoid->displacement[i] = zoid->position[i] - zoid->field_1C24[i];
            value = zoid->displacement[i];
            sum = value * value + sum;
            zoid->displacement_change[i] = zoid->displacement[i] - zoid->previous_displacement[i];
        }
        zoid->speed = square_root(sum);
        if (zoid->field_1EB0 != 0 || zoid->field_1EB2 != 0) {
            for (i = 0; i < 3; i++) {
                zoid->displacement[i] = 0.0f;
            }
        }
    }
}
#include "game_mode.h"
extern s32 sCamNN;
extern s32 gameEndF;
extern void zdCalcRot(ZoidState *zoid);
extern void sColGetPolygonCenter(u16 polygon, f32 *center);
extern void sLinear1D(f32 *value, f32 target, f32 step);
extern void zdLinier(ZoidState *zoid);
extern void zdSetXYZ(ZoidState *zoid);
extern void sMakeMatrix(HSD_JObj *joint);
extern void zdFootBak(ZoidState *zoid);
extern void zdGroundPolyClear(ZoidState *zoid);
extern void ZoidDownBody(ZoidState *zoid);
extern void ZoidGround(ZoidState *zoid);
extern void sGlobal2Local(HSD_JObj *joint);
extern void ZoidSpdA(ZoidState *zoid);
extern void ZoidCoBAK(ZoidState *zoid, u8 *object);
extern void ZoidGrdON(ZoidState *zoid);
extern void ZoidCount(ZoidState *zoid);
extern void zdCalcCoDmg(ZoidState *zoid);
extern void zdEffectMountInt(ZoidState *zoid);
extern void zdVoiceSc(ZoidState *zoid, s32 voice);
extern void zdVoiceScG(ZoidState *zoid, s32 voice);
extern void PartnerFace(s32 face, s32 frames);


void ZoidAllMove(void)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { ZoidAllMove_vs3(); return; }
#endif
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
        if (zoid->rumble_timer != 0)
            zoid->rumble_timer--;
        if (zoid->field_1E50 != 0)
            zoid->field_1E50--;
        if (zoid->health_bar_timer != 0)
            zoid->health_bar_timer--;
        angLimit(&zoid->heading);
        zdCalcRot(zoid);
        angLimit(&zoid->heading);
#ifdef ZOIDS_PORT64
        if (PORT_IS_VS3) calcAngA_vs3(zoid);
        const s32 action = zoid->action, request = zoid->requested_action, phase = zoid->action_phase;
#endif
        ZoidMove(zoid);
        if (zoid->ground_polygon == GROUND_POLYGON_NONE) {
            for (j = 0; j < 3; j++)
                zoid->position[j] = zoid->field_1C24[j];
            sColPosY((Vec3 *)zoid->position, &selector);
            if (selector == GROUND_POLYGON_NONE) {
                if (zoid->position[0] < 0.0f)
                    zoid->position[0] += 1.0f;
                if (zoid->position[2] < 0.0f)
                    zoid->position[2] += 1.0f;
                if (zoid->position[0] > 0.0f)
                    zoid->position[0] -= 1.0f;
                if (zoid->position[2] > 0.0f)
                    zoid->position[2] -= 1.0f;
            }
            if (zoid->field_1EBA != GROUND_POLYGON_NONE)
                sColGetPolygonCenter(zoid->field_1EBA, zoid->position);
        } else {
            zoid->field_1EBA = zoid->ground_polygon;
        }
        zdLinier(zoid);
        zdSetXYZ(zoid);
        sMakeMatrix(zoid->joint);
        zdFootBak(zoid);
        zdGroundPolyClear(zoid);
        if (zoid->death_pending != 0)
            ZoidDownBody(zoid);
        if (zoid->death_pending == 0)
            ZoidGround(zoid);
        angLimit(&zoid->heading);
        zoid->previous_animation = zoid->current_animation;
        zoid->field_1C9C = zoid->field_1C90[0];
        zoid->field_19FC = zoid->position[1] - zoid->field_1C24[1];
        for (m = 0; m < 4; m++) {
            for (n = 0; n < 3; n++)
                zoid->child_matrix[n][m] = zoid->joint->child->matrix[n][m];
        }
        sGlobal2Local(zoid->joint->child);
        zoid->field_1A40[0] = zoid->joint->child->translation.x;
        zoid->field_1A40[1] = zoid->joint->child->translation.y;
        zoid->field_1A40[2] = zoid->joint->child->translation.z;
        zoid->heading_delta = zoid->joint->child->rotation[1];
        ZoidSpdA(zoid);
#ifdef ZOIDS_PORT64
        dashLog(zoid, i, action, request, phase);
#endif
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

s32 zdAtkSub(ZoidState *zoid)
{
    register s32 i;
    register ZoidState *target;
    f32 best;
    register f32 d;
    f32 distance;

    if (zoid != (void *)0 && zoid->joint != (void *)0 && zoid->attack_target <= -1) {
        best = lit_1626[0];
        for (i = 0; i < 16; i++) {
            target = &Zoid[i];
            if (target->joint != (void *)0 && target->stel_state != 2 && zoid->attack_in_range[i] != 0 && !((d = zoid->distances[i]) <= 0.0f)) {
                if (lit_1626[0] == best || distance > d) {
                    distance = zoid->distances[i];
                    best = i;
                }
            }
        }
        zoid->attack_target = best;
    }
}
extern f32 sLenJobj(HSD_JObj *a, HSD_JObj *b);
extern f32 ZoidCalcAngle(ZoidState *zoid, Vec3 *target);

void zdAtkSubFor(ZoidState *zoid, s32 attack)
{
    ZoidState *target;
    f32 angle;
    f32 limit;

    if (zoid != (void *)0 && zoid->joint != (void *)0) {
        if (zoid->attack_target != -1 && zoid->attack_target != -2 && zoid->action_phase != 3) {
            limit = lit_1651[0];
            if (zoid->action_phase == 0) {
                limit = lit_1652[0];
            }
            target = &Zoid[zoid->attack_target];
            if (target->joint != (void *)0 &&
                (zoid->action_phase == 0 || !(sLenJobj(zoid->joint->child, target->joint->child) < lit_1653[0]))) {
                angle = ZoidCalcAngle(zoid, (Vec3 *)target->position);
                if (angle > limit) {
                    angle = limit;
                }
                if (angle < -limit) {
                    angle = -limit;
                }
                zoid->heading += angle;
                angLimit(&zoid->heading);
            }
        }
    }
    attack = attack;
}
extern void sMakeMatrix(HSD_JObj *joint);
extern f32 sLenPoint3d(Vec3 *first, Vec3 *second);
extern f32 beSide(f32 value, f32 target, f32 step);

void zdAtkSubForPull(ZoidState *zoid, s32 attack)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { zdAtkSubForPull_vs3(zoid, attack); return; }
#endif
    f32 z;
    f32 scale;
    f32 range;
    f32 dist;
    f32 value;
    ZoidState *target;
    u8 *data;

    if (zoid != (void *)0 && zoid->joint != (void *)0) {
        if (zoid->field_1A78 > 1.0f) {
            zoid->field_1A78 = 1.0f;
        }
        if (zoid->field_1A78 < 0.0f) {
            zoid->field_1A78 = 0.0f;
        }
        if (zoid->attack_target < 0) {
            scale = zoid->field_1A78;
            z = HSD_JObjGetTranslationZ(zoid->joint->child);
            HSD_JObjSetTranslateZ(zoid->joint->child, z * scale);
            sMakeMatrix(zoid->joint);
            HSD_JObjSetupMatrix(zoid->joint);
        } else {
            target = &Zoid[zoid->attack_target];
            if (target->joint == (void *)0) {
                return;
            }
            data = (u8 *)zoid->anim_data;
            if (zoid->ground_turn != 0) {
                return;
            }
            if (*(s16 *)((u8 *)Tea_zoiddat + zoid->type * 0x7FC + attack * 2 + 0x76E) == 0) {
                return;
            }
            range = *(s16 *)((u8 *)Tea_zoiddat + zoid->type * 0x7FC + attack * 2 + 0x6C6);
            if (0.0f == range) {
                return;
            }
            range = range + (f32)*(s32 *)(data + 0x2e4) / lit_1704[0];
            if (0.0f == range) {
                return;
            }
            dist = sLenPoint3d((Vec3 *)zoid->position, (Vec3 *)target->position);
            if (dist < 1.0f) {
                dist = 1.0f;
            }
            scale = dist / range;
            if (scale < 0.1) {
                scale = 0.1f;
            }
            if (scale > 1.0f) {
                scale = 1.0f;
            }
            zoid->field_1A78 = beSide(zoid->field_1A78, scale, 0.1f);
            z = HSD_JObjGetTranslationZ(zoid->joint->child);
            value = z * zoid->field_1A78;
            HSD_JObjSetTranslateZ(zoid->joint->child, value);
            sMakeMatrix(zoid->joint);
            HSD_JObjSetupMatrix(zoid->joint);
        }
    }
}
#pragma push
#pragma auto_inline off
void coBakAtk(ZoidState *zoid)
{
    s32 axis;

    for (axis = 0; axis < 3; axis++)
        zoid->displacement[axis] = *(f32 *)((u8 *)zoid + ZS_04E4 + axis * 4);
    ZoidInertiaAtk(zoid);
}
#pragma pop
extern s32 zdLakkaTest2(ZoidState *zoid);
extern void ZoidInertiaAtk(ZoidState *zoid);

s32 zdAtkSubLakka(ZoidState *zoid)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) return zdAtkSubLakka_vs3(zoid);
#endif
    s32 i;
    ZoidLakkaCtl *control;
    f32 lift;

    control = (ZoidLakkaCtl *)zoid->anim_data;
    if (control->field_00F8 == 1) {
        return 0;
    }
    if (zoid->ground_turn != 0) {
        for (i = 0; i < 3; i++) {
            zoid->displacement[i] = 0.0f;
        }
    }
    if ((zoid->movement_flags & 1) == 0 && zoid->grounded == 0) {
        zoid->displacement[1] -= 0.025;
        zoid->position[1] += zoid->displacement[1];
    }
    if (zdLakkaTest2(zoid) == 0) {
        return 0;
    }
    setAnimRate(zoid->joint, 0.0f);
    for (i = 0; i < 3; i++) {
        zoid->displacement[i] = *(f32 *)((u8 *)zoid + ZS_04E4 + i * 4);
    }
    ZoidInertiaAtk(zoid);
    lift = zoid->height_offset;
    zoid->position[1] += lift;
    zoid->height_offset -= lift;
    zoid->field_1C24[1] += lift;
    zoid->field_1BFC = 0;
    return 1;
}
#include "game_mode.h"
extern void OSReport(const char *fmt, ...);
extern f32 beSide(f32 value, f32 target, f32 step);
extern s32 ZoidSisei(ZoidState *zoid);
extern s32 zdAtkSub(ZoidState *zoid);
extern void zdAtkSubFor(ZoidState *zoid, s32 attack);
extern void zdAtkSubForPull(ZoidState *zoid, s32 attack);
extern s32 zdFaceAtk(ZoidState *zoid, f32 distance, f32 offset);
extern f32 zdGoYA(ZoidState *zoid, f32 a, f32 b);
extern void coBakAtk(ZoidState *zoid);
extern void zdAtackSetEffect(ZoidState *zoid, s32 effect);
extern void zdSetXYZ(ZoidState *zoid);
extern void sMakeMatrix(HSD_JObj *joint);
extern void ZoidInertiaAtk(ZoidState *zoid);
extern s32 zdAtkSubLakka(ZoidState *zoid);
extern void zdVoiceScG(ZoidState *zoid, s32 voice);


void ZoidActAtack(ZoidState *zoid)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { ZoidActAtack_vs3(zoid); return; }
#endif
    AtkTbl5 tblA = *(const AtkTbl5 *)lit_1733;
    AtkTbl5 tblB = *(const AtkTbl5 *)lit_1734;
    f32 saved[3];
    f32 pos[3];
    GroundMask mask;
    f32 lift;
    f32 dist;
    f32 range;
    s32 i;
    s32 ok;
    ZoidControlData *control;
    u8 *camera;
    s32 attack;
    u8 *slider;
    s32 busy;
    s32 flags;
    s32 voice;
    s32 grounded;
    s32 turn;

    if (zoid == (void *)0)
        return;
    control = (ZoidControlData *)zoid->anim_data;
    if (control == (void *)0)
        return;
    slider = (u8 *)zoid->slider_info;
    if (slider == 0)
        return;
    camera = (u8 *)zoid->camera;
    if (zoid->requested_action == 2)
        zoid->requested_action = 0;
    if (zoid->requested_action == 1)
        zoid->requested_action = 0;
    busy = 0;
    if (zoid->requested_action == 0x1b)
        busy = 1;
    if (zoid->requested_action == 0x22)
        busy = 1;
    if (busy != 0)
        zoid->action_phase = 0x99;
    turn = zoid->ground_turn;
    attack = zoid->action - 0xd;
    turn = turn;
    turn = turn;
    slider = slider;
    busy = busy;
    flags = flags;
    zoid->face_yaw = beSide(zoid->face_yaw, 0.0f, lit_1977[0]);
    zoid->face_pitch = beSide(zoid->face_pitch, 0.0f, lit_1977[0]);
    zoid->senter_roll = beSide(zoid->senter_roll, 0.0f, lit_1977[0]);
    zoid->f_base_ry = beSide(zoid->f_base_ry, 0.0f, lit_1977[0]);
    ZoidSisei(zoid);
    if (zoid->action_phase == 0)
        zoid->attack_target = -1;
    zdAtkSub(zoid);
    zdAtkSubFor(zoid, attack);
    zoid->jump_attack_phase = 0;
    zdAtkSubForPull(zoid, attack);
    range = (f32)Tea_zoiddat[zoid->type].attack_range[attack];
    zoid->gene_frames = zoid->gene_frames + 1;
    switch (zoid->action_phase) {
    case 0:
        lift = zoid->height_offset;
        if (lift > 0.0f) {
            zoid->position[1] = zoid->position[1] + lift;
            zoid->height_offset = zoid->height_offset - lift;
            zoid->field_1C24[1] = zoid->field_1C24[1] + lift;
        }
        if (camera != 0)
            *(s32 *)(camera + 0x34) = 600;
        if (zoid->action == 0xd) {
            zoid->gene_frames = 0;
        } else if (zoid->field_1EB0 == 0 && zoid->field_1EAE == 0xffff) {
            zoid->ground_turn = 0;
        }
        ok = 1;
        dist = lit_1978[0];
        if (slider[0x70b] & 2) {
            dist = range;
            if (dist < lit_1978[0])
                dist = lit_1978[0];
        }
        if (zdFaceAtk(zoid, dist, 0.0f) != 0)
            ok = 0;
        if (zdGoYA(zoid, 0.0f, 0.5f) > 1.0f)
            ok = 0;
        if (zdGoYA(zoid, 0.0f, 1.0f) > 1.0f)
            ok = 0;
        if (zdGoYA(zoid, 0.0f, lit_1979[0]) > 1.0f)
            ok = 0;
        if (zdGoYA(zoid, 0.0f, lit_1978[0]) > 1.0f)
            ok = 0;
        if (zoid->action != 0xd && zoid->attack_target != -1) {
            /* _1783 is 03 00 00 00 on GameCube; don't read its float bytes. */
            mask = (GroundMask){{0x03, 0, 0, 0}};
            if (sColPtJobj((HSD_JObj *)zoid->camera_joint, (HSD_JObj *)Zoid[zoid->attack_target].camera_joint, &mask) == GROUND_NO_HIT)
                ok = 1;
        }
        if (ok == 0) {
            zoid->action_phase = 0x99;
            for (i = 0; i < 3; i++)
                saved[i] = zoid->joint->child->matrix[i][3];
            ZoidSetAnim(zoid, 1);
            for (i = 0; i < 3; i++)
                zoid->position[i] = saved[i];
            zdSetXYZ(zoid);
            sMakeMatrix(zoid->joint);
            return;
        }
        ok = 1;
        if (control->field_00F4 == 4 && control->field_00F8 == 0) {
            if (zoid->grounded == 0 && zoid->field_1EB0 == 0)
                ok = 0;
        }
        if (control->field_00F8 == 1)
            ok = 1;
        if (ok == 0 && zoid->action != 0xd && zoid->gene_frames < 0x1e)
            ok = 1;
        if (ok == 0) {
            coBakAtk(zoid);
            zoid->action_phase = 0x99;
            OSReport(lit_1981);
            return;
        }
        zoid->gene_frames = 0;
        ZoidSetAnim(zoid, tblA.v[zoid->action - 0xd]);
        if (zoid->field_1EB0 != 0)
            zoid->ground_turn = 0xf;
        zdAtackSetEffect(zoid, attack);
        zoid->action_phase = 1;
        zdAtkSub(zoid);
        if (zoid->action == 0xd) {
            voice = 1;
            if (GameMode.game_type == 1 && zoid == &Zoid[2] && zoid->slot == Zoid[0].slot)
                voice = 0;
            if (voice != 0)
                zdVoiceScG(zoid, zoid->action + 5);
        }
        zoid->field_1C90[0] = 0.0f;
        zoid->field_1C90[1] = 0.0f;
        zoid->field_1C90[2] = 0.0f;
        for (i = 0; i < 3; i++) {
            zoid->displacement[i] = 0.0f;
            zoid->field_1C24[i] = zoid->position[i];
        }
        break;
    case 0x11:
        setAnimRate(zoid->joint, 0.0f);
        if (zoid->ground_turn != 0)
            zoid->ground_turn = 0xf;
        if (zoid->field_1EAE != 0xffff || zoid->field_1EB0 != 0 || *(u32 *)(zoid->r_leg2_coobj + CO_OFF(0x1c)) != 0 || *(u32 *)(zoid->l_leg2_coobj + CO_OFF(0x1c)) != 0) {
            zoid->ground_turn = 0xf;
            zoid->action_phase = 0x13;
            zoid->grounded_frames = 0;
            for (i = 0; i < 3; i++)
                zoid->displacement[i] = 0.0f;
            break;
        }
        if (zoid->grounded != 0) {
            zoid->action_phase = 0x12;
            zoid->grounded_frames = 0;
            zoid->ground_turn = 0xf;
            if (control->field_00F8 == 2) {
                zoid->action_phase = 0x13;
                zoid->grounded_frames = 0;
                for (i = 0; i < 3; i++)
                    zoid->displacement[i] = 0.0f;
            }
        }
        ZoidInertiaAtk(zoid);
        zoid->field_1BFC = 0;
        break;
    case 0x12:
        setAnimRate(zoid->joint, 0.0f);
        if (zoid->field_1EAE != 0xffff || zoid->field_1EB0 != 0) {
            zoid->ground_turn = 0xf;
            zoid->action_phase = 0x13;
            zoid->grounded_frames = 0;
            for (i = 0; i < 3; i++)
                zoid->displacement[i] = 0.0f;
            break;
        }
        zoid->grounded_frames = zoid->grounded_frames + 1;
        ok = 0;
        if (control->field_00F4 != 0) {
            if (*(u32 *)(zoid->r_leg2_coobj + 0) != 0 && (*(u32 *)(zoid->r_leg2_coobj + CO_OFF(0x14)) != 0 || *(u32 *)(zoid->r_leg2_coobj + CO_OFF(0x18)) != 0))
                ok = 1;
            if (*(u32 *)(zoid->l_leg2_coobj + 0) != 0 && (*(u32 *)(zoid->l_leg2_coobj + CO_OFF(0x14)) != 0 || *(u32 *)(zoid->l_leg2_coobj + CO_OFF(0x18)) != 0))
                ok = 1;
            if (*(u32 *)(zoid->head_coobj + 0) != 0 && (*(u32 *)(zoid->head_coobj + CO_OFF(0x14)) != 0 || *(u32 *)(zoid->head_coobj + CO_OFF(0x18)) != 0))
                ok = 1;
            if ((zoid->feet[2].flags & 1) || (zoid->feet[3].flags & 1))
                ok = 1;
        }
        if (zoid->grounded_frames > 6)
            ok = 1;
        if (zoid->grounded != 0)
            ok = 1;
        if (ok != 0) {
            zoid->displacement[0] = 0.0f;
            zoid->displacement[2] = 0.0f;
            if (zoid->displacement[1] > 0.0f)
                zoid->displacement[1] = lit_1982[0];
            zoid->displacement[1] = lit_1982[0];
            zoid->action_phase = 0x13;
        } else {
            ZoidInertiaAtk(zoid);
            zoid->field_1BFC = 0;
        }
        break;
    case 1:
        if (camera != 0)
            *(s32 *)(camera + 0x34) = 600;
        if (range > lit_1979[0]) {
            grounded = 1;
            flags = slider[0x70e];
            if (zoid->grounded == 0)
                grounded = 0;
            if (grounded != 0) {
                if ((flags & 1) && *(u16 *)(zoid->head_coobj + CO_OFF(0x24)) != 0xffff)
                    zoid->ground_turn = 1;
                if ((flags & 2) && *(u16 *)(zoid->neck_coobj + CO_OFF(0x24)) != 0xffff)
                    zoid->ground_turn = 1;
                if ((flags & 4) && *(u16 *)(zoid->bust_coobj + CO_OFF(0x24)) != 0xffff)
                    zoid->ground_turn = 1;
            }
        }
        if (zoid->ground_turn != 0)
            zoid->ground_turn = 0xf;
        ok = 0;
        if (zdAtkSubLakka(zoid) != 0) {
            zoid->action_phase = 0x11;
            setAnimRate(zoid->joint, 0.0f);
            break;
        }
        if (zoid->animation_stopped == 0 && zoid->animation_looped == 0)
            ok = 1;
        if (ok != 0)
            break;
    case 0x13:
        zoid->gene_frames = 0;
        if (zoid->requested_action == 0xd && attack + 1 < control->attack_chain_length) {
            zoid->action++;
            zoid->action_phase = 0;
            zoid->requested_action = 0;
            zoid->gene_frames = 0;
            break;
        }
        zoid->action_phase = 2;
    case 2:
        if (zoid->field_1EAE != 0xffff || zoid->field_1EB0 != 0)
            turn = 0xf;
        zoid->attack_target = -2;
        ZoidSetAnim(zoid, tblB.v[zoid->action - 0xd]);
        if (turn != 0)
            zoid->ground_turn = 0xf;
        zoid->displacement[0] = 0.0f;
        zoid->displacement[1] = 0.0f;
        zoid->displacement[2] = 0.0f;
        zoid->action_phase = 3;
        zoid->gene_frames = 0;
        break;
    case 3:
        zoid->attack_target = -2;
        zoid->gene_frames = zoid->gene_frames + 1;
        if (zdAtkSubLakka(zoid) != 0) {
            zoid->action_phase = 0x31;
            zoid->gene_frames = 0;
            setAnimRate(zoid->joint, 0.0f);
            break;
        }
        if (zoid->gene_frames > 0x12c) {
            zoid->action_phase = 0x99;
            break;
        }
        if (zoid->animation_stopped == 0 && zoid->animation_looped == 0)
            break;
    default:
        zoid->action = 0;
        if (zoid->requested_action == 0x1b) {
            zdChgNormal(zoid);
            zoid->requested_action = 0x1b;
        } else if (zoid->requested_action == 0x22) {
            zdChgNormal(zoid);
            zoid->requested_action = 0x22;
        } else {
            zoid->requested_action = 0;
            zdChgNormal(zoid);
            if (turn != 0)
                zoid->ground_turn = 0xf;
            if (zoid->field_1EAE == 0xffff && turn != 0) {
                for (i = 0; i < 3; i++) {
                    zoid->displacement[i] = 0.0f;
                    zoid->launch_velocity[i] = 0.0f;
                }
            }
            if (camera != 0)
                *(s32 *)(camera + 0x34) = 600;
            zoid->field_1DA0 = -1;
        }
        break;
    case 0x31:
        if (zoid->displacement[1] > 0.0f)
            zoid->displacement[1] = 0.0f;
        if (zoid->launch_velocity[1] > 0.0f)
            zoid->launch_velocity[1] = 0.0f;
        if (zoid->grounded != 0) {
            zoid->action_phase = 3;
            zoid->grounded_frames = 0;
        }
        if (zoid->gene_frames > 0x12c)
            zoid->action_phase = 0x99;
        ZoidInertiaAtk(zoid);
        zoid->field_1BFC = 0;
        break;
    }
}
}
