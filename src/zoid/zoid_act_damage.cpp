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

extern void PartnerFace(s32 face, s32 frames);


void ZoidActDmg2(ZoidState *zoid)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { ZoidActDmg2_vs3(zoid); return; }
#endif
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
        zdChgNormal(zoid);
        zdLinierTm(zoid, 60);
        break;
    }
}
extern void ZoidSusumuV(ZoidState *zoid);
extern void zdSetXYZ(ZoidState *zoid);
extern void zdAtackSetEffect(ZoidState *zoid, s32 effect);
extern void zdVoiceScG(ZoidState *zoid, s32 voice);
extern void HSD_JObjAnimAll(HSD_JObj *joint);


void ZoidActDmg3(ZoidState *zoid)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { ZoidActDmg3_vs3(zoid); return; }
#endif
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
        zoid->interpolation_remaining = 15;
        zoid->interpolation_duration = 15;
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
        zoid->death_pending = 0;
        zoid->field_1C34 = 0;
        if (zoid->animation_looped == 0 && zoid->animation_stopped == 0) {
            break;
        }
    case 16:
        ZoidSetAnim(zoid, 56);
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
            if (zoid->requested_action == 13) {
                zdAtackSetEffect(zoid, 7);
                zoid->action_phase = 80;
                zdVoiceScG(zoid, 5);
                break;
            } else if (zoid->requested_action == 2) {
                if (zoid->field_1E50 < 60) {
                    zoid->field_1E50 = 60;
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
        ZoidSetAnim(zoid, 1);
        HSD_JObjAnimAll(zoid->joint);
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


void ZoidActDeadly(ZoidState *zoid)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { ZoidActDeadly_vs3(zoid); return; }
#endif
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
            setAnimRate(zoid->joint, 0.0f);
            zoid->death_pending = 1;
            break;
        }
    }
}
extern void sEffectSet(s32 type, s32 mode, f32 *position, HSD_JObj *source, ZoidState *zoid);
extern void PartnerFace(s32 face, s32 frames);
extern s32 sCamNN;

void ZoidActDead(ZoidState *zoid)
{
    HSD_JObj *joint;

    if (zoid != (void *)0 && zoid->joint != (void *)0) {
        zoid->lock_frames = 0;
        zoid->death_pending = 1;
        if (zoid->death_started == 0) {
            zoid->death_started = 1;
            joint = zoid->buckle_joint;
            if (joint == 0) {
                joint = zoid->bust_base_joint;
            }
            if (joint == 0) {
                joint = zoid->joint;
            }
            sEffectSet(105, 2, 0, joint, zoid);
            sEffectSet(47, 3, 0, joint, zoid);
            if (zoid == &Zoid[2] && sCamNN == 1 && Zoid[2].joint != 0 &&
                Zoid[0].slot == Zoid[2].slot) {
                PartnerFace(7, 120);
            }
        }
        zoid->action = 0x2B;
    }
}
extern void sMakeMatrix(HSD_JObj *joint);
extern void zdFootBak(ZoidState *zoid);
extern void ZoidCopyAnim(ZoidState *zoid);
extern void zdCoStartPos(ZoidState *zoid);

void zdGenePos(ZoidState *zoid)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { zdGenePos_vs3(zoid); return; }
#endif
    s32 i;

    if (zoid != (void *)0 && zoid->joint != (void *)0) {
        zoid->position[0] = (f32)zoid->gene_x;
        zoid->position[2] = (f32)zoid->gene_z;
        zoid->position[1] = 100.0f;
        zoid->position[1] = zdColPosY(zoid->position, &zoid->ground_polygon) + 10.0f;
        for (i = 0; i < 3; i++) {
            zoid->field_1A9C[i] = zoid->position[i];
            zoid->field_1C24[i] = zoid->position[i];
            zoid->field_1A80[i] = zoid->position[i];
            zoid->displacement[i] = 0.0f;
            zoid->knockback[i] = 0.0f;
            zoid->field_1D20[i] = 0.0f;
            if (zoid->field_1A7C != 0) {
                zoid->field_1A7C->matrix[i][3] = zoid->position[i];
            }
        }
        zdSetXYZ(zoid);
        sMakeMatrix(zoid->joint);
        zdFootBak(zoid);
        ZoidCopyAnim(zoid);
        zdCoStartPos(zoid);
    }
}
#pragma push
#pragma auto_inline off
void zdModeGene(ZoidState *zoid)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { zdModeGene_vs3(zoid); return; }
#endif
    if (zoid != (void *)0 && zoid->joint != (void *)0) {
        zoid->gene_frames++;
        zdGenePos(zoid);
        if (zoid->gene_frames > 15) {
            zoid->action = 0;
            zoid->requested_action = 2;
            zoid->death_pending = 0;
            zoid->position[1] = 100.0f;
            zoid->position[1] = 1.0f + zdColPosY(zoid->position, (u16 *)0);
            zoid->position[0] = (f32)zoid->gene_x;
            zoid->position[2] = (f32)zoid->gene_z;
        }
    }
}
#pragma pop
extern void OSReport(const char *fmt, ...);
extern void ZoidCopyAnim(ZoidState *zoid);
extern void ZoidInitParam(ZoidState *zoid);
extern s32 gameEndF;
extern s32 winF;
extern void sMakeMatrix(HSD_JObj *joint);
extern void zdCoStartPos(ZoidState *zoid);
extern void zdEffectPurge(ZoidState *zoid);
extern void zdSetXYZ(ZoidState *zoid);


void ZoidActDeath(ZoidState *zoid)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { ZoidActDeath_vs3(zoid); return; }
#endif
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
    zdSetXYZ(zoid);
    sMakeMatrix(zoid->joint);
    ZoidCopyAnim(zoid);
    zdCoStartPos(zoid);
    zoid->position[0] = zoid->gene_x;
    zoid->position[2] = zoid->gene_z;
    zoid->position[1] = zdColPosY(zoid->position, &zoid->ground_polygon);
    zdSetXYZ(zoid);
    zoid->action = 0x33;
}
#undef lit_2379
#define lit_2379 "geneX=%d geneZ=%d \n"
#pragma push
#pragma auto_inline off

void ZoidActMotion(ZoidState *zoid)
{
    s32 changed;

    changed = 0;
    if (zoid->current_animation != zoid->field_1DEC) {
        changed = 1;
    }
    if (zoid->animation_looped != 0) {
        changed = 1;
    }
    if (zoid->animation_stopped != 0) {
        changed = 1;
    }
    if (changed != 0) {
        ZoidSetAnim(zoid, zoid->field_1DEC);
    }
}
#pragma pop
#pragma push
#pragma auto_inline off

void ZoidActWin(ZoidState *zoid)
{
    s32 changed;

    changed = 0;
    if (zoid->current_animation != 3) {
        changed = 1;
    }
    if (changed != 0) {
        if (zoid == Zoid) {
            OSReport("mot-Win\n");
        }
        ZoidSetAnim(zoid, 3);
    }
    zoid->field_1C34 = 0;
}
#pragma pop
#undef lit_2400
#define lit_2400 "mot-Win\n"
#pragma force_active on
static const char lit_2467[9] = "foot=%X\n";
#pragma force_active off
#pragma push
#pragma auto_inline off
void flyZoid(ZoidState *zoid)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { flyZoid_vs3(zoid); return; }
#endif
    register u8 *control;

    if (zoid != 0 && zoid->joint != 0) {
        control = (u8 *)zoid->anim_data;
        if (*(s32 *)(control + 0xF8) == 1) {
            switch (zoid->requested_action) {
            case 0xC:
            case 0x2C:
                zoid->requested_action = 0;
                break;
            }
        }
    }
}
#pragma pop
#pragma push
#pragma auto_inline off

void dmgZoid(ZoidState *zoid)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { dmgZoid_vs3(zoid); return; }
#endif
    void *control;

    if (zoid != 0 && zoid->joint != 0) {
        control = zoid->anim_data;
        if (zoid->requested_action >= 0x22 && zoid->requested_action <= 0x28 && zoid->action != 0) {
            zoid->jump_phase = 0;
            switch (zoid->action) {
            case 0x1:
            case 0x2:
            case 0xC:
            case 0xD:
            case 0xE:
            case 0xF:
            case 0x10:
            case 0x11:
            case 0x12:
            case 0x13:
            case 0x14:
            case 0x15:
            case 0x16:
            case 0x17:
            case 0x18:
            case 0x19:
            case 0x1A:
            case 0x29:
            case 0x2C:
            case 0x2D:
            case 0x2E:
            case 0x2F:
            case 0x30:
                zoid->action = 0;
                break;
            }
        }
    }
}
#pragma pop

}
