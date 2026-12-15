extern "C" {
#pragma readonly_strings on
#pragma dont_inline on
#pragma bool off
#include "s_missile_internal.h"
void misProc00(Missile3 *missile, Vec3 *target)
{
    Vec3 local;
    MisMtx rot;
    f32 angle;

    PSMTXMultVec(missile->inverse, target, &local);
    if ((missile->update_count & 0x20) && local.x < 0.0f) {
        PSMTXRotRad(rot, 'Z', 0.17453292f);
        PSMTXConcat(missile->matrix, rot, missile->matrix);
    } else {
        angle = 0.0f;
        if (local.z > 0.0f) {
            angle = -0.017453292f;
        }
        if (local.z < 0.0f) {
            angle = 0.017453292f;
        }
        if (0.0f != angle) {
            PSMTXRotRad(rot, 'Y', angle);
            PSMTXConcat(missile->matrix, rot, missile->matrix);
        }
        angle = 0.0f;
        if (local.y > 0.0f) {
            angle = 0.034906585f;
        }
        if (local.y < 0.0f) {
            angle = -0.034906585f;
        }
        if (0.0f != angle) {
            PSMTXRotRad(rot, 'Z', angle);
            PSMTXConcat(missile->matrix, rot, missile->matrix);
        }
    }
}
void misProc01(Missile3 *missile, Vec3 *target)
{
    Vec3 local;
    MisMtx rot;
    f32 angle;

    PSMTXMultVec(missile->inverse, target, &local);
    if ((missile->update_count & 0x10) && local.x < 0.0f) {
        PSMTXRotRad(rot, 'Z', 0.34906584f);
        PSMTXConcat(missile->matrix, rot, missile->matrix);
    } else {
        angle = 0.0f;
        if (local.z > 0.0f) {
            angle = -0.08726646f;
        }
        if (local.z < 0.0f) {
            angle = 0.08726646f;
        }
        if (0.0f != angle) {
            PSMTXRotRad(rot, 'Y', angle);
            PSMTXConcat(missile->matrix, rot, missile->matrix);
        }
        angle = 0.0f;
        if (local.y > 0.0f) {
            angle = -0.17453292f;
        }
        if (local.y < 0.0f) {
            angle = 0.17453292f;
        }
        if (0.0f != angle) {
            PSMTXRotRad(rot, 'X', angle);
            PSMTXConcat(missile->matrix, rot, missile->matrix);
        }
    }
}
void misProc02(Missile3 *missile, Vec3 *target)
{
    Vec3 local;
    MisMtx rot;
    f32 angle;
    s32 elapsed = missile->update_count - missile->proc_delay;

    PSMTXMultVec(missile->inverse, target, &local);
    if (elapsed % 15 == 0) {
        angle = 0.0f;
        if (local.z > 0.0f) {
            angle = -0.017453292f;
        }
        if (local.z < 0.0f) {
            angle = 0.017453292f;
        }
        if (0.0f != angle) {
            PSMTXRotRad(rot, 'Y', angle);
            PSMTXConcat(missile->matrix, rot, missile->matrix);
        }
    }
    angle = 0.0f;
    if (local.y > 0.0f) {
        angle = 0.0017453292f;
    }
    if (local.y < 0.0f) {
        angle = -0.0017453292f;
    }
    if (0.0f != angle) {
        PSMTXRotRad(rot, 'X', angle);
        PSMTXConcat(missile->matrix, rot, missile->matrix);
    }
}
#pragma dont_inline off
static inline f32 absf(f32 value)
{
    *(u32 *)&value &= 0x7FFFFFFF;
    return value;
}

void misProc03(Missile3 *missile, Vec3 *target)
{
    Vec3 local;
    MisMtx rot;
    f32 angle;
    s32 elapsed = missile->update_count - missile->proc_delay;

    PSMTXMultVec(missile->inverse, target, &local);
    if (elapsed < 60) {
        if (elapsed % 15 == 0 && local.x < 0.0f) {
            PSMTXRotRad(rot, 'Z', 0.34906584f);
            PSMTXConcat(missile->matrix, rot, missile->matrix);
        }
    } else {
        if (elapsed % 15 == 0) {
            angle = 0.0f;
            if (local.z > 0.0f) {
                angle = -0.34906584f;
            }
            if (local.z < 0.0f) {
                angle = 0.17453292f;
            }
            if (local.x > 100.0f && absf(angle) < 0.0017453292482296542) {
                angle = 2.0 * (3.1415926 * (f32)(HSD_Randi(10) - 5)) / 360.0;
            }
            if (0.0f != angle) {
                PSMTXRotRad(rot, 'Y', angle);
                PSMTXConcat(missile->matrix, rot, missile->matrix);
            }
        }
        if (elapsed % 15 == 10) {
            angle = 0.0f;
            if (local.y > 0.0f) {
                angle = 0.34906584f;
            }
            if (local.y < 0.0f) {
                angle = -0.17453292f;
            }
            if (0.0f != angle) {
                PSMTXRotRad(rot, 'Z', angle);
                PSMTXConcat(missile->matrix, rot, missile->matrix);
            }
        }
        PSMTXRotRad(rot, 'X', 0.17453292f);
        PSMTXConcat(missile->matrix, rot, missile->matrix);
    }
}
#pragma dont_inline on
void misProcAT20(Missile3 *missile, Vec3 *target)
{
    Vec3 local;
    MisMtx rot;
    f32 angle;

    PSMTXMultVec(missile->inverse, target, &local);
    angle = 0.0f;
    if (local.z > 0.0f) {
        angle = -missile->turn_rate;
    }
    if (0.0f != angle) {
        PSMTXRotRad(rot, 'Y', angle);
        PSMTXConcat(missile->matrix, rot, missile->matrix);
    }
    angle = 0.0f;
    if (local.y > 0.0f) {
        angle = -0.17453292f;
    }
    if (local.y < 0.0f) {
        angle = 0.17453292f;
    }
    if (0.0f != angle) {
        while (angle) {
            PSMTXRotRad(rot, 'X', angle);
            PSMTXConcat(missile->matrix, rot, missile->matrix);
            PSMTXMultVec(missile->inverse, target, &local);
            angle *= 0.5f;
            if (0.0f == local.y) {
                break;
            }
            if (local.y > 0.0f && angle > 0.0f) {
                angle = -angle;
            }
            if (local.y < 0.0f && angle < 0.0f) {
                angle = -angle;
            }
        }
    }
}
void misProcAT50(Missile3 *missile, Vec3 *target)
{
    Vec3 local;
    MisMtx rot;
    f32 angle;

    PSMTXMultVec(missile->inverse, target, &local);
    if ((missile->update_count & 0x20) && local.x < 0.0f) {
        PSMTXRotRad(rot, 'Z', 0.017453292f);
        PSMTXConcat(missile->matrix, rot, missile->matrix);
    } else {
        angle = 0.0f;
        if (local.z > 0.0f) {
            angle = -0.017453292f;
        }
        if (local.z < 0.0f) {
            angle = 0.017453292f;
        }
        if (0.0f != angle) {
            PSMTXRotRad(rot, 'Y', angle);
            PSMTXConcat(missile->matrix, rot, missile->matrix);
        }
        angle = 0.0f;
        if (local.y > 0.0f) {
            angle = 0.017453292f;
        }
        if (local.y < 0.0f) {
            angle = -0.017453292f;
        }
        if (0.0f != angle) {
            PSMTXRotRad(rot, 'Z', angle);
            PSMTXConcat(missile->matrix, rot, missile->matrix);
        }
    }
}

void misProcStraight(Missile3 *missile)
{
}
#pragma dont_inline off

void misProcParabola(Missile3 *missile)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { misProcParabola_vs3(missile); return; }
#endif
    MisMtx rot;
    Vec3 velocity;
    volatile f32 root;
    f32 angle;
    f32 previous;
    f32 current;
    f32 length;
    f32 offset;
    s32 i;

    if (missile->matrix[1][1] < 0.0f) {
        PSMTXRotRad(rot, 'X', 3.1415925f);
        PSMTXConcat(missile->matrix, rot, missile->matrix);
    } else if (0.0f != missile->matrix[1][2]) {
        angle = 0.5235988f;
        if (missile->matrix[1][2] < 0.0f)
            angle = -angle;
        while (angle && missile->matrix[1][2]) {
            if (missile->matrix[1][2] < 0.0f) {
                while (missile->matrix[1][2] < 0.0f) {
                    PSMTXRotRad(rot, 'X', angle);
                    PSMTXConcat(missile->matrix, rot, missile->matrix);
                }
                if (missile->matrix[1][2] > 0.0f)
                    angle = -(angle / 2.0f);
            } else if (missile->matrix[1][2] > 0.0f) {
                while (missile->matrix[1][2] > 0.0f) {
                    PSMTXRotRad(rot, 'X', angle);
                    PSMTXConcat(missile->matrix, rot, missile->matrix);
                }
                if (missile->matrix[1][2] < 0.0f)
                    angle = -(angle / 2.0f);
            }
        }
    }
    for (i = 0; i < 3; i++) {
        (&velocity.x)[i] = missile->matrix[i][0] * missile->speed;
    }
    previous = velocity.y;
    velocity.y = previous - 0.025;
    current = velocity.y;
    missile->speed = sLenPoint3dR(&velocity);
    if (missile->speed > 0.1) {
        length = sqrt4(velocity.x * velocity.x + velocity.z * velocity.z, &root);
        if (length > 0.1) {
            offset = atan2f(length, current);
            angle = atan2f(length, previous) - offset;
            if (angle) {
                PSMTXRotRad(rot, 'Z', angle);
                PSMTXConcat(missile->matrix, rot, missile->matrix);
            }
        } else {
            PSMTXRotRad(rot, 'Z', 0.034906585f);
            PSMTXConcat(missile->matrix, rot, missile->matrix);
        }
    }
}
#pragma dont_inline on

void misProcFloat(Missile3 *missile)
{
}
void misProcGround(Missile3 *missile)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { misProcGround_vs3(missile); return; }
#endif
    Vec3 position;
    Vec3 local;
    u16 polygon_index;
    s32 normal_index;
    MisMtx rot;
    s32 i;
    Vec3 *normal;
    f32 angle;
    u8 unused[4];

    if (missile->hit_ground == 0) {
        misProcParabola(missile);
        return;
    }
    missile->speed = 0.0f;
    for (i = 0; i < 3; i++) {
        (&position.x)[i] = missile->matrix[i][3];
    }
    sColPosY(&position, &polygon_index);
    if (polygon_index == GROUND_POLYGON_NONE)
        return;
    normal_index = grdcPolygon[polygon_index].normal_index;
    normal = &grdcNormal[normal_index];
    if (normal == 0)
        return;
    for (i = 0; i < 3; i++) {
        (&position.x)[i] -= (&normal->x)[i];
    }

    PSMTXMultVec(missile->inverse, &position, &local);
    angle = 0.0f;
    if (local.z > 0.017453292222222222) {
        angle = -0.017453292f;
    }
    if (local.z < -0.017453292222222222) {
        angle = 0.017453292f;
    }
    if (angle) {
        PSMTXRotRad(rot, 'Y', angle);
        PSMTXConcat(missile->matrix, rot, missile->matrix);
    }
    angle = 0.0f;
    if (local.y > 0.017453292222222222) {
        angle = 0.017453292f;
    }
    if (local.y < -0.017453292222222222) {
        angle = -0.017453292f;
    }
    if (angle) {
        PSMTXRotRad(rot, 'Z', angle);
        PSMTXConcat(missile->matrix, rot, missile->matrix);
    }
}
void misProc(Missile3 *missile)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { misProc_vs3(missile); return; }
#endif
    MisZoid3 *zoid;
    Missile3 *target_missile;
    HSD_JObj *jobj;
    f32 (*mtx)[4];
    Vec3 target_position;
    s32 i;

    switch (missile->proc) {
    case 6:
        misProcStraight(missile);
        break;
    case 7:
        misProcParabola(missile);
        break;
    case 8:
        misProcFloat(missile);
        break;
    case 9:
        misProcGround(missile);
        break;
    default:
        zoid = missile->target_zoid;
        jobj = 0;
        if (zoid != 0) {
            jobj = zoid->camera_joint;
        } else {
            target_missile = missile->target_missile;
            if (target_missile != 0) {
                jobj = target_missile->joint;
            }
        }
        if (jobj == 0) {
            jobj = grdObjGetJObj(missile->lock);
        }
        if (jobj == 0)
            return;
        mtx = jobj->matrix;
        if (mtx == 0)
            return;
        for (i = 0; i < 3; i++) {
            (&target_position.x)[i] = mtx[i][3];
        }
        switch (missile->proc) {
        case 0:
            misProc00(missile, &target_position);
            break;
        case 1:
            misProc01(missile, &target_position);
            break;
        case 2:
            misProc02(missile, &target_position);
            break;
        case 3:
            misProc03(missile, &target_position);
            break;
        case 5:
            misProcAT50(missile, &target_position);
            break;
        case 4:
            misProcAT20(missile, &target_position);
            break;
        }
        break;
    }
}
void msFlyTrace(Missile3 *missile)
{
    s32 bullet;
    f32 rate;
    s32 i;
    s32 k;
    s32 n;
    s32 j;

    if (missile == (void *)0)
        return;
    if (missile->purge_timer != 0)
        return;
    if (missile->beam_joints[0] == 0)
        return;
    bullet = missile->bullet;
    rate = (f32)Tea_bulletdat[bullet].trace_rate * 0.01;
    for (i = 6; i > 0; i--) {
        if (missile->beam_joints[i] != (void *)0 && missile->beam_joints[i - 1] != (void *)0) {
            for (k = 0; k < 3; k++) {
                missile->beam_positions[i][k] = sLiner(missile->beam_positions[i - 1][k], missile->beam_positions[i][k], rate);
                missile->beam_joints[i]->matrix[k][3] = missile->beam_positions[i][k];
            }
            for (n = 0; n < 3; n++) {
                for (j = 0; j < 3; j++)
                    missile->beam_joints[i]->matrix[n][j] = missile->beam_joints[i - 1]->matrix[n][j];
            }
            sGlobal2Local(missile->beam_joints[i]);
        }
    }
}
#pragma dont_inline off

void sMove(Missile3 *missile)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { sMove_vs3(missile); return; }
#endif
    f32 step[3];
    Vec3 position;
    s32 k;
    s32 i;
    s32 j;
    register s32 m;

    if (missile == (void *)0)
        return;
    missile->update_count++;
    if (missile->purge_timer != 0)
        return;
    if (missile->hit != 0)
        return;
    if (missile->se) {
        (void)0;
    }
    for (k = 0; k < 3; k++) {
        for (j = 0; j < 4; j++) {
            missile->previous[k][j] = missile->matrix[k][j];
        }
    }
    if (sAObjAnimeAll(missile->joint) != 0) {
        if (missile->animation == 0) {
            sMissileSetAnim(missile, 1);
            missile->hit = 1;
        } else {
            missile->purge_timer = 1;
            sMissileSetAnim(missile, 2);
        }
    }
    if (missile->kind != 4 && missile->hit_ground != 0)
        missile->speed = 0.0f;
    for (k = 0; k < 3; k++) {
        step[k] = missile->matrix[k][0] * missile->speed;
        missile->matrix[k][3] += step[k];
    }
    if (missile->proc != 7 && missile->kind != 4) {
        missile->speed += missile->accel;
        if (missile->speed > missile->max_speed)
            missile->speed = missile->max_speed;
    }
    PSMTXInverse(missile->matrix, missile->inverse);
    if (missile->proc_delay < missile->update_count)
        misProc(missile);
    HSD_JObjSetTranslateX(missile->joint, missile->matrix[0][3]);
    HSD_JObjSetTranslateY(missile->joint, missile->matrix[1][3]);
    HSD_JObjSetTranslateZ(missile->joint, missile->matrix[2][3]);
    sMakeMatrix(missile->joint);
    for (i = 0; i < 3; i++) {
        for (j = 0; j < 4; j++) {
            missile->joint->matrix[i][j] = missile->matrix[i][j];
        }
    }
    sGlobal2Local(missile->joint);
    if (missile->beam_joints[0] != 0) {
        for (m = 0; m < 3; m++) {
            missile->beam_positions[0][m] = missile->matrix[m][3];
        }
        for (i = 0; i < 3; i++) {
            for (j = 0; j < 4; j++) {
                missile->beam_joints[0]->matrix[i][j] = missile->joint->matrix[i][j];
            }
        }
        sGlobal2Local(missile->beam_joints[0]);
        msFlyTrace(missile);
        for (k = 1; k < 7; k++) {
            if (missile->beam_joints[k] == (void *)0)
                break;
        }
    }
    if (missile->light != 0) {
        position.x = missile->matrix[0][3];
        position.y = missile->matrix[1][3];
        position.z = missile->matrix[2][3];
        HSD_LObjSetPosition(missile->light, &position);
    }
}
#pragma dont_inline on
}
