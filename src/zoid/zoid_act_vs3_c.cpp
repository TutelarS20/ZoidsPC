#ifdef ZOIDS_PORT64
extern "C" {
#pragma readonly_strings on
#pragma dont_inline on
#pragma bool off
#include "zoid_act_vs3_internal.h"
#include "game_mode.h"

extern ZoidState Zoid[];
extern void ZoidSetAnim(ZoidState *zoid, s32 anim);
extern void setAnimRate(HSD_JObj *joint, f32 rate);
extern f32 sLenPoint3dR(f32 *point);
extern void ZoidToFly(ZoidState *zoid);
extern void ZoidSiseiFace(ZoidState *zoid);
extern f32 zdColPosY(f32 *point, u16 *selector);
extern void zdChgNormal(ZoidState *zoid);
extern void zdLinierTm(ZoidState *zoid, s32 frames);
extern void zdZuri(ZoidState *zoid);
extern void ZoidTurnR(ZoidState *zoid, s32 mode);
extern void ZoidTurnL(ZoidState *zoid, s32 mode);
extern void ZoidDash1(ZoidState *zoid);
extern void ZoidActDead(ZoidState *zoid);
extern void ZoidActMotion(ZoidState *zoid);
extern void ZoidActWin(ZoidState *zoid);
extern void angLimit(f32 *angle);
extern f32 sinf(f32 x);
extern f32 cosf(f32 x);
extern f32 sColPt(Vec3 *start, Vec3 *end, GroundMask *mask);
extern f32 beSide(f32 value, f32 target, f32 step);
extern s32 zdFaceAtk(ZoidState *zoid, f32 distance, f32 offset);
extern s32 ZoidSisei(ZoidState *zoid);
extern void zdAtackSetEffect(ZoidState *zoid, s32 effect);
extern void zdVoiceScG(ZoidState *zoid, s32 voice);
extern void zdSetXYZ(ZoidState *zoid);
extern void sGlobal2Local(HSD_JObj *joint);
extern void sMakeMatrix(HSD_JObj *joint);
extern void OSReport(const char *fmt, ...);
extern void ZoidInertiaAtk(ZoidState *zoid);
extern s32 zdAtkSub(ZoidState *zoid);
extern void zdAtkSubFor(ZoidState *zoid, s32 attack);
extern void zdAtkSubForPull(ZoidState *zoid, s32 attack);
extern f32 zdGoYA(ZoidState *zoid, f32 a, f32 b);
extern void coBakAtk(ZoidState *zoid);
extern s32 zdAtkSubLakka(ZoidState *zoid);

#ifdef ZOIDS_PORT64
void ZoidActAtack_vs3(ZoidState *zoid);
void ZoidMove_vs3(ZoidState *zoid)
{
    s32 damage_level;
    u8 *control;
    u8 *slider;
    u8 *table;
    u8 *mountp;
    s32 flag;
    s32 i;
    s32 j;
    f32 magnitude;
    f32 step;
    f32 relative;
    f32 relative2;
    f32 relative3;
    f32 knockback_length;
    f32 magnitude2;
    f32 magnitude3;
    f32 scale;
    f32 length;
    f32 sum;
    f32 v;
    Vec3 *normal;
    s32 index;

    ZoidVs3Ext *ext = zoid ? zoid_vs3(zoid) : 0;
    knockback_length = 0.0f;
    if (zoid != (void *)0 && zoid->joint != (void *)0) {
        if (zoid->action != zoid->field_1DAC) {
            zoid->field_1DAC = zoid->action;
            zoid->field_1DB0 = 0;
        } else {
            zoid->field_1DB0++;
        }
        if (zoid->death_started == 0) {
            zoid->lock_frames = 0;
        }
        flyZoid_vs3(zoid);
        zoid->field_1DA0 = -1;
        mountp = 0;
        slider = (u8 *)zoid->slider_info;
        control = (u8 *)zoid->anim_data;
        table = (u8 *)zoid->field_2090;
        if (slider != 0) {
            if (zoid->weapon_mount == 0x13) {
                mountp = slider + 2;
            } else {
                mountp = (u8 *)(uptr)((zoid->weapon_mount + 1) * 16 + 2);
                mountp = (u8 *)((uptr)slider + (uptr)mountp);
            }
        }
        damage_level = 0;
        if (zoid->field_1E5C != 0) {
            for (i = 0; i < 3; i++) {
                zoid->knockback[i] = zoid->field_1D20[i];
                zoid->field_1D20[i] = 0.0f;
            }
            if (zoid->field_1E5C & 2) {
                damage_level = 1;
            }
            if (zoid->field_1E5C & 4) {
                damage_level = 2;
            }
            if (zoid->health == 0) {
                damage_level = 2;
            }
        } else {
            knockback_length = sLenPoint3dR(zoid->knockback);
            if (knockback_length >= 1.0 && zoid->field_1D2C < 1.0f) {
                damage_level = 1;
            }
            if (knockback_length > 1.6666666f) {
                damage_level = 2;
            }
            if (knockback_length && zoid->health == 0 && zoid->action != 0x2A && zoid->action != 0x2B
                && zoid->death_started == 0) {
                damage_level = 2;
            }
            zoid->field_1D2C = knockback_length;
        }
        if (damage_level == 1 && zoid->jump_phase != 0) {
            if (zoid->field_1EB0 == 0 || zoid->field_1EB2 == 0) {
                damage_level = 2;
            }
        }
        ZoidToFly(zoid);
        for (i = 0; i < 3; i++) {
            zoid->field_1A9C[i] = zoid->joint->child->matrix[i][3];
            zoid->field_1C24[i] = zoid->position[i];
            if (zoid->field_1A7C != 0) {
                zoid->field_1A80[i] = zoid->field_1A7C->matrix[i][3];
            }
        }
        if (zoid->health <= 0) {
            zoid->health = 0;
        }
        if (zoid->health == 0) {
            if (zoid->field_1E54 != 0) {
                zoid->field_1E54--;
            }
            if (zoid->field_1E54 == 0) {
                if (zoid->action != 0x2A && zoid->action != 0x2B && zoid->death_started == 0) {
                    zoid->launch_velocity[1] = 0.0f;
                    zoid->action = 0x2A;
                    zoid->requested_action = 0x2A;
                    zoid->action_phase = 0;
                }
            }
        }
        if (*(s32 *)(control + 0x100) != 0) {
            if (damage_level == 1 && zoid->attack_index != -1) {
                zoid->field_1E50 = 0x78;
                damage_level = 0;
            }
            if (zoid->health == 0) {
                zoid->field_1BE4 = 1;
            }
            if (zoid->health > 0 && damage_level == 2) {
                damage_level = 1;
            }
            if (damage_level != 0) {
                for (i = 0; i < 3; i++) {
                    zoid->knockback[i] = 0.0f;
                    zoid->field_1D20[i] = 0.0f;
                    zoid->field_1E5C = 0;
                }
            }
            if (zoid->action == 0x2A || zoid->action == 0x2B) {
                damage_level = 0;
                knockback_length = 0.0f;
                if (zoid->requested_action == 0x1B) {
                    zoid->requested_action = 0;
                }
                if (zoid->requested_action == 0x22) {
                    zoid->requested_action = 0;
                }
            }
        }
        if (zoid->health == 0) {
            damage_level = 2;
        }
        if (damage_level != 0) {
            zoid->requested_action = 0x1B;
            if (damage_level == 2) {
                zoid->requested_action = 0x22;
                switch (zoid->action) {
                case 0x22: case 0x23: case 0x24: case 0x25: case 0x26:
                case 0x27: case 0x28: case 0x29: case 0x2A: case 0x2B:
                    break;
                default:
                    zoid->action = 0;
                    zoid->action_phase = 0;
                    zoid->gene_frames = 0;
                    zdChgNormal(zoid);
                    zdLinierTm(zoid, 0x3C);
                    zoid->death_pending = 0;
                    zoid->field_1C34 = 0;
                    zoid->requested_action = 0x22;
                    break;
                }
            }
            if (damage_level == 1) {
                if (zoid->action >= 0x1B && zoid->action <= 0x21) {
                    zoid->action = 0;
                    zoid->action_phase = 0;
                }
            }
        }
        if (knockback_length > 0.0f && zoid->health <= 0) {
            zoid->requested_action = 0x22;
            zoid->health = 0;
            if (zoid->action >= 0xD && zoid->action <= 0x16) {
                zoid->action = 0;
            }
            if (zoid->action >= 0x2C && zoid->action <= 0x30) {
                zoid->action = 0;
            }
        }
        dmgZoid_vs3(zoid);
        if (zoid->field_1374 != 0) {
            zoid->field_1C34 = 1;
            if (mountp && (s32)mountp[6] == 1) {
                zoid->field_1C34 = 0;
                if (zoid->position[1] < zoid->ground_height || zoid->grounded != 0) {
                    zoid->field_1BFC *= 0;
                }
                zoid->field_1C90[0] = zoid->field_1C90[1] = zoid->field_1C90[2] = 0.0f;
            }
            if (zoid->face_lock != 0) {
                ZoidSiseiFace(zoid);
            }
            return;
        }
        zoid->death_pending = 0;
        switch (zoid->action) {
        case 0:
            zoid->field_1C34 = 0;
            ZoidWalk_vs3(zoid);
            ZoidSuberi_vs3(zoid);
            zdZuri(zoid);
            zoid->jump_phase = 0;
            break;
        case 1:
        case 2:
            flag = 0;
            if (ext->flight_mode_170 != 0 || *(s32 *)(control + 0xA4) == 0) {
                flag = 1;
            }
            if (flag != 0) {
                zoid->requested_action = 0;
                zoid->action = 0;
                zoid->jump_phase = 0;
                break;
            }
            ZoidJump_vs3(zoid);
            break;
        case 0x33:
            zoid->field_1C34 = 0;
            zdModeGene_vs3(zoid);
            break;
        case 0x34:
            zoid->field_1C34 = 0;
            ZoidActFlyB_vs3(zoid);
            break;
        case 3:
            zoid->field_1C34 = 0;
            zoid->action = 0;
            break;
        case 4:
            zoid->field_1C34 = 0;
            ZoidTurnR(zoid, 0);
            break;
        case 8:
            zoid->field_1C34 = 0;
            ZoidTurnR(zoid, 1);
            break;
        case 10:
            zoid->field_1C34 = 0;
            ZoidTurnR(zoid, 2);
            break;
        case 6:
            zoid->field_1C34 = 0;
            ZoidTurnR(zoid, 3);
            break;
        case 5:
            zoid->field_1C34 = 0;
            ZoidTurnL(zoid, 0);
            break;
        case 9:
            zoid->field_1C34 = 0;
            ZoidTurnL(zoid, 1);
            break;
        case 11:
            zoid->field_1C34 = 0;
            ZoidTurnL(zoid, 2);
            break;
        case 7:
            zoid->field_1C34 = 0;
            ZoidTurnL(zoid, 3);
            break;
        case 12:
            zoid->field_1C34 = 0;
            ZoidStop1_vs3(zoid);
            break;
        case 0x2C:
            // Legacy Dash1 action kept by VS III. The C-stick requests 0x2D..0x30.
            zoid->field_1C34 = 0;
            ZoidDash1(zoid);
            break;
        case 13:
        case 14:
        case 15:
        case 16:
        case 17:
        case 18:
        case 19:
        case 20:
        case 21:
        case 22:
            zoid->field_1DA0 = zoid->action - 13;
            zoid->field_1C34 = 1;
            zoid->field_1DD4 = 0;
            ext->step_timer_1dd8 = 0;
            ZoidActAtack_vs3(zoid);
            break;
        case 23:
        case 24:
        case 25:
        case 26:
            zoid->field_1C34 = 1;
            if (ext->flight_mode_170 == 0) {
                ZoidActStep_vs3(zoid);
                if (zoid->action_phase < 0x30) ext->timer_1dfc = *(s32 *)(control + 0x314);
            } else {
                ZoidActStepF_vs3(zoid);
                ext->timer_1dfc = *(s32 *)(control + 0x314);
            }
            break;
        case 27:
        case 28:
        case 29:
        case 30:
        case 31:
        case 32:
        case 33:
            zoid->field_1C34 = 0;
            ZoidActDmg2_vs3(zoid);
            break;
        case 34:
        case 35:
        case 36:
        case 37:
        case 38:
        case 39:
        case 40:
            zoid->field_1C34 = 1;
            ZoidActDmg3_vs3(zoid);
            break;
        case 41:
            if (zoid->health == 0) {
                zoid->action = 0;
                zoid->requested_action = 0x22;
            }
            zoid->field_1C34 = 1;
            ZoidActDeadly_vs3(zoid);
            break;
        case 42:
            zoid->field_1C34 = 1;
            ZoidActDead(zoid);
            if (zoid->health == 0) {
                return;
            }
            break;
        case 43:
            zoid->field_1C34 = 1;
            ZoidActDeath_vs3(zoid);
            if (zoid->health == 0) {
                return;
            }
            break;
        case 49:
            zoid->field_1C34 = 1;
            ZoidActMotion(zoid);
            break;
        case 50:
            zoid->field_1C34 = 1;
            ZoidActWin(zoid);
            break;
        default:
            zoid->field_1C34 = 0;
            break;
        }
        if (zoid->action != 0) {
            return;
        }
        switch (zoid->requested_action) {
        case 0:
            break;
        case 1:
        case 2:
            zoid->jump_phase = zoid->requested_action;
            if (*(s32 *)(control + 0xA4) == 0) {
                zoid->jump_phase = 0;
            }
            if (zoid->jump_phase != 0 && *(s32 *)(control + 0xF4) != 0
                && zoid->ground_height < zoid->position[1] - 0.5) {
                if (zoid->feet[2].joint != 0 && !(zoid->feet[2].flags & 1)) {
                    zoid->jump_phase = 0;
                }
                if (zoid->feet[3].joint != 0 && !(zoid->feet[3].flags & 1)) {
                    zoid->jump_phase = 0;
                }
            }
            if (zoid->position[1] > (f32) * (s32 *)(control + 0xA4) + zdColPosY(zoid->position, 0)) {
                if (*(s32 *)(control + 0xF8) == 0) {
                    zoid->jump_phase = 0;
                } else if (zoid->grounded != 0 || zoid->field_1EAE != 0xFFFF) {
                    zoid->jump_phase = 0;
                }
            }
            if (zoid->jump_phase == 0) {
                zoid->requested_action = 0;
                break;
            }
            zoid->action_phase = 0;
            zoid->action = zoid->requested_action;
            zoid->requested_action = 0;
            break;
        case 0x33:
            zoid->action = zoid->requested_action;
            zoid->action_phase = 0;
            zoid->requested_action = 0;
            break;
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
        case 8:
        case 9:
        case 10:
        case 11:
            zoid->action = zoid->requested_action;
            zoid->action_phase = 0;
            zoid->requested_action = 0;
            break;
        case 12:
            zoid->action = zoid->requested_action;
            zoid->action_phase = 0;
            zoid->requested_action = 0;
            if (ext->flight_mode_170 == 0 && zoid->position[1] - zoid->ground_height > 0.5) zoid->action = 0;
            break;
        case 13:
            if (slider[0x710] != 0 && zoid->ground_height + 1.0f < zoid->joint->child->matrix[1][3] && zoid->ground_height + 1.0f < zoid->position[1]) {
                return;
            }
        case 14:
        case 15:
        case 16:
        case 17:
        case 18:
        case 19:
        case 20:
        case 21:
        case 22:
            if (ext->option6_16c != 0) { zoid->requested_action = 0; break; }
            if (zoid->field_1DD4 > 0x1E) {
                break;
            }
            if (ext->flight_mode_170 == 0 && 0.0f != zoid->high_angle) {
                break;
            }
            if (*(s32 *)(control + 0xF4) == 4 && *(s32 *)(control + 0xF8) == 0 && zoid->grounded == 0) {
                break;
            }
            zoid->field_1A78 = 1.0f;
            zoid->action = zoid->requested_action;
            zoid->action_phase = 0;
            zoid->requested_action = 0;
            break;
        case 23:
        case 24:
        case 25:
        case 26:
            step = zoid->step_heading;
            relative = step - zoid->heading;
            angLimit(&relative);
            magnitude = absf(relative);
            if (magnitude < 0.78539815) {
                zoid->action = 0x17;
            } else if (magnitude > 2.35619445) {
                zoid->action = 0x18;
            } else if (relative > 0.0f) {
                zoid->action = 0x1A;
            } else {
                zoid->action = 0x19;
            }
            if (magnitude > 1.5707963 && *(u16 *)(zoid->hip_coobj + CO_OFF(0x24)) != 0xFFFF) {
                zoid->requested_action = 0;
                zoid->action = 0;
                return;
            }
            if (ext->flight_mode_170 == 0) {
                zoid->launch_velocity[0] = zoid->displacement[0] + sinf(step);
                zoid->launch_velocity[2] = zoid->displacement[2] + cosf(step);
            }
        case 45:
        case 46:
        case 47:
        case 48:
            if (ext->timer_1dfc != 0) break;
            if (zoid->requested_action == 0x2D) {
                zoid->action = 0x17;
            }
            if (zoid->requested_action == 0x2E) {
                zoid->action = 0x18;
            }
            if (zoid->requested_action == 0x2F) {
                zoid->action = 0x19;
            }
            if (zoid->requested_action == 0x30) {
                zoid->action = 0x1A;
            }
            zoid->launch_velocity[1] = 0.01 *(f32) * (s32 *)(control + 0xD0) + zoid->displacement[1];
            if (zoid->launch_velocity[1] > 1.0f) {
                zoid->launch_velocity[1] = 1.0f;
            }
            if (ext->flight_mode_170 == 0 && zoid->ground_polygon != GROUND_POLYGON_NONE) {
                index = grdcPolygon[zoid->ground_polygon].normal_index;
                normal = &grdcNormal[index];
                zoid->launch_velocity[0] += normal->x;
                zoid->launch_velocity[2] += normal->z;
                zoid->launch_velocity[1] *= normal->y;
            }
            zoid->action_phase = 0;
            zoid->requested_action = 0;
            if (zoid->position[1] > 1.0f + zoid->ground_height) {
                flag = 0;
                if (*(s32 *)(control + 0xF8) == 0 && ext->flight_mode_170 == 0) {
                    flag = 1;
                } else if (zoid->grounded != 0 || zoid->field_1EAE != 0xFFFF) {
                    flag = 1;
                }
                if (zoid->action == 0x17 && *(u16 *)(zoid->hip_coobj + CO_OFF(0x24)) != 0xFFFF) {
                    flag = 1;
                }
                if (flag != 0) {
                    zoid->action = 0;
                }
            }
            if (ext->flight_mode_170 != 0 && (ext->ground_flags_1eac & 1)) zoid->action = 0;
            break;
        case 27:
            if (absf(zoid->knockback[1]) >= absf(zoid->knockback[0])
                && absf(zoid->knockback[1]) >= absf(zoid->knockback[2])) {
                if (zoid->knockback[1] > 0.0f) {
                    zoid->action = 0x21;
                } else {
                    zoid->action = 0x20;
                }
            } else {
                relative2 = vector_heading(zoid->knockback[0], zoid->knockback[2]) - zoid->heading;
                angLimit(&relative2);
                magnitude2 = absf(relative2);
                if (relative2 > 0.0f) {
                    zoid->action = 0x1E;
                } else {
                    zoid->action = 0x1D;
                }
                if (magnitude2 < 0.78539815) {
                    zoid->action = 0x1F;
                }
                if (magnitude2 > 2.35619445) {
                    zoid->action = 0x1C;
                }
            }
            zoid->knockback[0] += zoid->displacement[0];
            zoid->knockback[2] += zoid->displacement[2];
            for (i = 0; i < 3; i++) {
                zoid->launch_velocity[i] = zoid->knockback[i];
            }
            if (zoid->field_1E5C != 0) {
                zoid->field_1E5C = 0;
                for (i = 0; i < 3; i++) {
                    zoid->knockback[i] = 0.0f;
                    zoid->field_1D20[i] = 0.0f;
                }
            }
        case 28:
        case 29:
        case 30:
        case 31:
        case 32:
        case 33:
            zoid->action_phase = 0;
            zoid->requested_action = 0;
            break;
        case 34:
            length = sLenPoint3dR(zoid->knockback);
            if (length > 0.22) {
                zoid->knockback[0] = lit_1979[0] * (zoid->knockback[0] / length);
                zoid->knockback[1] = lit_1979[0] * (zoid->knockback[1] / length);
                zoid->knockback[2] = lit_1979[0] * (zoid->knockback[2] / length);
            }
            zoid->knockback[1] = 0.4 *((f32) * (s32 *)(table + 0x158) / 100.0);
            if (absf(zoid->knockback[1]) >= absf(zoid->knockback[0])
                && absf(zoid->knockback[1]) >= absf(zoid->knockback[2])) {
                zoid->knockback[1] = 0.4 *((f32) * (s32 *)(table + 0x158) / 100.0);
                if (zoid->knockback[1] > 0.0f) {
                    zoid->action = 0x28;
                } else {
                    zoid->action = 0x27;
                }
            } else {
                relative3 = vector_heading(zoid->knockback[0], zoid->knockback[2]) - zoid->heading;
                angLimit(&relative3);
                magnitude3 = absf(relative3);
                if (relative3 > 0.0f) {
                    zoid->action = 0x25;
                } else {
                    zoid->action = 0x24;
                }
                if (magnitude3 < 0.78539815) {
                    zoid->action = 0x26;
                }
                if (magnitude3 > 2.35619445) {
                    zoid->action = 0x23;
                }
                zoid->knockback[1] = 0.4 *((f32) * (s32 *)(table + 0x158) / 100.0);
            }
        case 35:
        case 36:
        case 37:
        case 38:
        case 39:
        case 40:
            sum = 0.0f;
            for (j = 0; j < 3; j++) {
                v = zoid->knockback[j];
                zoid->launch_velocity[j] = v;
                sum += v * v;
            }
            sum = square_root(sum);
            if (sum > lit_1979[0]) {
                for (j = 0; j < 3; j++) {
                    v = zoid->knockback[j];
                    zoid->launch_velocity[j] = lit_1979[0] * v / sum;
                }
            }
            v = (f32) * (s32 *)(table + 0x158) * (f32) * (s32 *)(table + 0x158) / 100.0 / 100.0;
            zoid->launch_velocity[0] *= v;
            zoid->launch_velocity[2] *= v;
            zoid->launch_velocity[1] = (f32) * (s32 *)(table + 0x158) / 100.0;
            zoid->launch_velocity[0] += zoid->displacement[0];
            zoid->launch_velocity[2] += zoid->displacement[2];
            zoid->action_phase = 0;
            zoid->requested_action = 0;
            if (zoid->field_1E5C != 0) {
                zoid->field_1E5C = 0;
                for (i = 0; i < 3; i++) {
                    zoid->knockback[i] = 0.0f;
                    zoid->field_1D20[i] = 0.0f;
                }
            }
            break;
        case 41:
        case 42:
        case 43:
            zoid->launch_velocity[1] = 0.0f;
            zoid->action = zoid->requested_action;
            zoid->action_phase = 0;
            zoid->requested_action = 0;
            break;
        case 49:
            zoid->action = zoid->requested_action;
            zoid->action_phase = 0;
            zoid->requested_action = 0;
            break;
        case 0x34:
            zoid->action = ext->flight_mode_170 ? zoid->requested_action : 0;
            zoid->action_phase = 0;
            zoid->requested_action = 0;
            break;
        case 50:
            if (zoid->foot_contacts != 0 || zoid->grounded != 0) {
                zoid->action = zoid->requested_action;
                zoid->action_phase = 0;
                zoid->requested_action = 0;
            }
            break;
        }
    }
    (void)slider;
}
#endif

#ifdef ZOIDS_PORT64
static void chkNav_vs3(ZoidState *zoid)
{
    if (!zoid) return;
    ZoidVs3Ext *ext = zoid_vs3(zoid);
    if (zoid->action_phase == 0) {
        ext->init_field_1a74 = 0;
        return;
    }
    if (ext->init_field_1a74 || !zoid->joint || !zoid->joint->child)
        return;
    HSD_JObj *child = zoid->joint->child;
    f32 from[3], to[3];
    for (int i = 0; i < 3; ++i) {
        f32 old = zoid->child_matrix[i][3];
        f32 now = child->matrix[i][3];
        f32 delta = now - old;
        from[i] = old - (i == 1 ? 0.0f : delta);
        to[i] = now + (i == 1 ? 0.0f : 2.0f * delta);
    }
    // VS III probes at the terrain-probe joint's Y (not the root/ground Y),
    // otherwise sColPt sweeps along the floor plane and immediately blocks melee motion.
    if (zoid->field_1A7C) {
        from[1] = ext->position_cache_1a8c[1];
        to[1] = zoid->field_1A7C->matrix[1][3];
    }
    GroundMask ground = {{0xff, 0, 0, 0}};
    u16 polygon = 0xffff;
    sColPosAndY((Vec3 *)to, &polygon, &ground);
    if (polygon == 0xffff) {
        ext->init_field_1a74 = 1;
        for (int i = 0; i < 3; ++i)
            child->matrix[i][3] = zoid->child_matrix[i][3];
        sGlobal2Local(child);
        sMakeMatrix(child);
    }
    GroundMask mask = GXColorZoid_vs3;
    if (sColPt((Vec3 *)from, (Vec3 *)to, &mask) != 10000.0f) {
        HSD_JObjSetTranslateX(child, zoid->field_1A40[0]);
        HSD_JObjSetTranslateZ(child, zoid->field_1A40[2]);
        sMakeMatrix(child);
        ext->init_field_1a74 = 1;
    }
}

void ZoidActAtack_vs3(ZoidState *zoid)
{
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
    chkNav_vs3(zoid);
    zoid->gene_frames = zoid->gene_frames + 1;
    // A paused landing cannot advance its animation to recover on its own.
    // Keep the existing five-second limit across repeated 3 -> 0x31 waits.
    if (zoid->gene_frames > 300 &&
        (zoid->action_phase == 0x11 || zoid->action_phase == 0x12 ||
         zoid->action_phase == 0x31 || zoid->action_phase == 3)) {
        OSReport("Melee recovery slot=%d model=%d phase=%d ground=%d y=%.2f floor=%.2f\n",
                 (int)(zoid - Zoid), zoid->type, zoid->action_phase, zoid->grounded,
                 zoid->position[1], zoid->ground_height);
        setAnimRate(zoid->joint, 1.0f);
        zoid->action_phase = 0x99;
    }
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
        } else if (zoid->field_1EB0 == 0 && zoid->field_1EAE == 0xffff && zoid_vs3(zoid)->flight_mode_170 == 0) {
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
            if (zoid->ground_normal_count != 0)
                ok = 1;
        }
        if (control->field_00F8 == 1)
            ok = 1;
        if (ok == 0 && zoid->action != 0xd && zoid->gene_frames < 0x1e)
            ok = 1;
        if (ok == 0) {
            coBakAtk(zoid);
            zoid->action_phase = 0x99;
            zoid->requested_action = 0;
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
            zoid->gene_frames = 0;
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
        if (turn != 0 || zoid_vs3(zoid)->init_field_1a74 != 0)
            zoid->ground_turn = 0xf;
        zoid_vs3(zoid)->init_field_1a74 = 0;
        zoid->displacement[0] = 0.0f;
        zoid->displacement[1] = 0.0f;
        zoid->displacement[2] = 0.0f;
        zoid->action_phase = 3;
        zoid->gene_frames = 0;
        break;
    case 3:
        zoid->ground_height = zdColPosY(zoid->position, 0);
        if (zoid->position[1] < zoid->ground_height) {
            zoid->height_offset -= 1.0f;
            zoid->position[1] += 1.0f;
        }
        if (zoid->height_offset < -2.0f)
            zoid->height_offset = beSide(zoid->height_offset, -2.0f, 0.2f);
        zoid->displacement[0] = zoid->displacement[1] = zoid->displacement[2] = 0.0f;
        zoid->attack_target = -2;
        if (zdAtkSubLakka(zoid) != 0) {
            zoid->action_phase = 0x31;
            setAnimRate(zoid->joint, 0.0f);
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
            zoid_vs3(zoid)->init_field_1a74 = 0;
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
            setAnimRate(zoid->joint, 0.5f);
        }
        ZoidInertiaAtk(zoid);
        zoid->field_1BFC = 0;
        break;
    }
}
#endif
}
#endif
