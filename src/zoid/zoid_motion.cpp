extern "C" {
#pragma readonly_strings on
#pragma dont_inline on
#pragma bool off
#include "zoid_internal.h"
#include "ground_collision.h"

#include "ground_collision.h"

#define DEG(x) (2.0 * (3.1415926 * (x)) / 360.0)

extern f32 zdGetBasePoly(ZoidState *zoid, f32 *point);
extern f32 zdColPosY(f32 *point, u16 *selector);
extern void sLinier3d(f32 *current, f32 *target, f32 fraction);
extern void sLinear1D(f32 *value, f32 target, f32 step);
extern void chkDeep(FootJoint *foot, s32 *found, f32 *minimum);
extern void chkDeepCo(void *coobj, s32 *found, f32 *depth);
extern f32 sLenPoint3dR(f32 *point);
extern void zdSetXYZ(ZoidState *zoid);
extern void calcBaseF(ZoidState *zoid);
extern void calcBaseB(ZoidState *zoid);
extern void ik3d(ZoidState *zoid, FootJoint *foot);

void ZoidPutXZ(ZoidState *zoid)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { ZoidPutXZ_vs3(zoid); return; }
#endif
    u16 poly;
    HSD_JObj *joint;
    f32 rx;
    f32 rz;
    s32 lifted;
    f32 dead;
    f32 deep;
    s32 found;
    f32 cur[3];
    f32 prev[3];
    f32 back[3];
    f32 top[3];
    f32 test[3];
    f32 pos[3];
    u16 selector;
    Vec3 *normal;
    u8 unused0[20];
    s32 landed;
    u8 *slider;
    s32 count;
    f32 rate;
    f32 low;
    f32 diff;
    f32 dx;
    f32 add;
    f32 add2;
    f32 sum;
    f32 limit;
    f32 y;
    f32 len;
    f32 hit;
    f32 frac;
    f32 probe;
    s32 mode;
    u8 *control;
    HSD_JObj *jobj;
    GroundPolygon *polygon;
    s32 any;
    u8 unused1[16];
    s32 supported;
    s32 all_supported;
    s32 any2;
    s32 i;
    s32 j;
    s32 m;
    s32 k;
    s32 n;

    landed = 0;
    joint = zoid->joint;
    lifted = 0;
    if (zoid == (void *)0)
        return;
    if (zoid->joint == (void *)0)
        return;
    control = (u8 *)zoid->anim_data;
    if (control == 0)
        return;
    slider = (u8 *)zoid->slider_info;
    if (slider == 0)
        return;
    rate = DEG((f32)((f32) * (u16 *)(slider + 0x706) / lit_1886[0]));
    limit = DEG((f32) * (u16 *)(slider + 0x708));
    mode = zoid->current_animation;
    dead = 2.0 + 2.0f * zoid->senter_translation_y;
    if (mode == 2)
        mode = 1;
    y = zdGetBasePoly(zoid, zoid->position);
    poly = zoid->ground_polygon;
    zoid->ground_height = y;
    jobj = zoid->field_1A7C;
    if (jobj != 0) {
        for (i = 0; i < 3; i++) {
            cur[i] = zoid->position[i];
            prev[i] = zoid->field_1C24[i];
            top[i] = jobj->matrix[i][3];
        }
        for (k = 0; k < 10; k++) {
            frac = 0.1 * (10 - k);
            for (i = 0; i < 3; i++) {
                back[i] = prev[i];
                test[i] = top[i];
            }
            sLinier3d(back, cur, frac);
            for (i = 0; i < 3; i++)
                test[i] -= cur[i] - back[i];
            hit = zdColPosY(test, 0);
            if (!(hit > test[1]))
                break;
        }
        for (i = 0; i < 3; i++)
            zoid->position[i] = back[i];
        for (j = 0; j < 3; j++)
            pos[j] = jobj->matrix[j][3];
        probe = zdColPosY(pos, &selector);
#ifdef ZOIDS_PORT64
        /* a u16 never equals -1: with no ground below, the GameCube read grdcPolygon[0xFFFF]
           (out of the array, harmless there; normal is not used) */
        if (selector != GROUND_POLYGON_NONE)
#else
        if (selector != -1)
#endif
            polygon = &grdcPolygon[selector];
        else
            polygon = 0;
        if (polygon != 0)
            normal = &grdcNormal[polygon->normal_index];
        else
            normal = 0;
        rx = probe - jobj->matrix[1][3];
        if (rx > 1.0f)
            rx = 0.0f;
        if (rx > 0.0f) {
            if (zoid->death_pending != 0 && rx > 0.025)
                rx = 0.025f;
            zoid->position[1] += rx;
        }
    }
    diff = y - zoid->position[1];
    if (diff < zoid->field_19FC - 0.2) {
        lifted = 1;
        diff = zoid->field_19FC - 0.2;
        y = zoid->position[1] + diff;
    }
    low = y;
    if (*(s32 *)(control + 0xF8) != 0) {
        any = 0;
        if (*(s32 *)(control + 0xF8) == 2) {
            if (mode == 4 || mode == 5 || mode == 6)
                any = 1;
        } else {
            any = 1;
        }
        if (any) {
            zoid->height_offset = 0.0f;
            landed = 1;
            if (zoid->position[1] < y)
                zoid->position[1] = y;
        }
    }
    if (zoid->field_1C34 == 0) {
        found = 0;
        deep = 100.0f;
        sum = 0.0f;
        count = 0;
        supported = 0;
        all_supported = 1;
        if (landed == 0) {
            if (*(s32 *)(control + 0xF4) != 2) {
                if (zoid->feet[0].joint != 0) {
                    chkDeep(&zoid->feet[0], &found, &deep);
                    if (low > zoid->feet[0].ground)
                        low = zoid->feet[0].ground;
                    count++;
                    sum += zoid->feet[0].ground;
                    if (!(zoid->feet[0].flags & FOOT_FLAG_SUPPORTED))
                        all_supported = 0;
                    else
                        supported++;
                }
                if (zoid->feet[1].joint != 0) {
                    chkDeep(&zoid->feet[1], &found, &deep);
                    if (low > zoid->feet[1].ground)
                        low = zoid->feet[1].ground;
                    count++;
                    sum += zoid->feet[1].ground;
                    if (!(zoid->feet[1].flags & FOOT_FLAG_SUPPORTED))
                        all_supported = 0;
                    else
                        supported++;
                }
            }
            if (zoid->feet[2].joint != 0) {
                chkDeep(&zoid->feet[2], &found, &deep);
                if (low > zoid->feet[2].ground)
                    low = zoid->feet[2].ground;
                count++;
                sum += zoid->feet[2].ground;
                if (!(zoid->feet[2].flags & FOOT_FLAG_SUPPORTED))
                    all_supported = 0;
                else
                    supported++;
            }
            if (zoid->feet[3].joint != 0) {
                chkDeep(&zoid->feet[3], &found, &deep);
                if (low > zoid->feet[3].ground)
                    low = zoid->feet[3].ground;
                count++;
                sum += zoid->feet[3].ground;
                if (!(zoid->feet[3].flags & FOOT_FLAG_SUPPORTED))
                    all_supported = 0;
                else
                    supported++;
            }
            if (zoid->feet[2].joint != 0 && zoid->feet[3].joint != 0) {
                if (zoid->feet[2].depth < 0.0f && zoid->feet[3].depth < 0.0f)
                    found = 0;
            }
            if (count < 1) {
                (void)0;
            } else {
                sum = sum / count;
            }
            if (*(s32 *)(control + 0x104)) {
                (void)0;
            }
            add = 0.0002f;
            any2 = 0;
            if (all_supported == 0) {
                if (found == 0 || !(deep > 0.2))
                    any2 = 1;
            }
            if (zoid->feet[3].joint != 0 && !(zoid->feet[3].flags & FOOT_FLAG_CONTACT))
                any2 = 1;
            if (zoid->feet[2].joint != 0 && !(zoid->feet[2].flags & FOOT_FLAG_CONTACT))
                any2 = 1;
            if (any2) {
                if (zoid->height_offset_speed >= 0.0f)
                    zoid->height_offset_speed = 0.0f;
                if (mode == 4 || mode == 5)
                    add *= 0.1;
                zoid->height_offset_speed -= add;
                if (count - supported >= 2)
                    zoid->height_offset_speed -= add;
            }
            if (zoid->height_offset_speed > lit_1423[0])
                zoid->height_offset_speed = 0.01f;
            if (zoid->height_offset_speed < -0.01)
                zoid->height_offset_speed = -0.01f;
            zoid->height_offset += zoid->height_offset_speed;
        }
        if (found != 0) {
            add2 = 0.0f;
            if (deep > lit_1423[0])
                add2 = 0.0001f;
            if (deep > 0.1)
                add2 = 0.0007f;
            if (deep > 0.3)
                add2 = 0.002f;
            if (deep > 0.7)
                add2 = 0.007f;
            if (deep > 1.0f)
                add2 = 0.01f;
            if (zoid->field_1DD4 != 0)
                add2 = deep / 10.0;
            zoid->height_offset += add2;
            zoid->height_offset_speed = 0.0f;
        }
        found = 0;
        deep = 0.0f;
        chkDeepCo(zoid->bust_coobj, &found, &deep);
        if (slider[0x70B] & 4) {
            chkDeepCo(zoid->hip_coobj, &found, &deep);
            chkDeepCo(zoid->neck_coobj, &found, &deep);
        }
        if (found != 0 && (slider[0x70B] & 4))
            zoid->height_offset += deep;
        if (zoid->field_1DD4 != 0)
            zoid->field_1DD4--;
        if (mode > 3 && landed != 0)
            supported = 1;
        if (supported == 0 || lifted != 0) {
            zoid->field_1BFC++;
            if (zoid->field_1360 != 0)
                zoid->field_1BFC = 0;
            if ((slider[0x70F] & 4) && *(u32 *)(zoid->bust_coobj + CO_OFF(0x18)) != 0)
                zoid->field_1BFC = 0;
            if ((slider[0x70F] & 8) && *(u32 *)(zoid->hip_coobj + CO_OFF(0x18)) != 0)
                zoid->field_1BFC = 0;
            if (zoid->field_1BFC > *(s32 *)(control + 0xE4) && zoid->field_1BE4 == 0
                && *(s32 *)(control + 0xF8) == 0 && zoid->action != 2 && zoid->action != 1) {
                zoid->action = 1;
                zoid->jump_phase = 32;
                zoid->velocity[0] = 0.0f;
                zoid->velocity[1] = -0.001f;
                zoid->velocity[2] = 0.0f;
                zoid->field_1BFC = 0;
                zoid->action = 2;
                if (0.0f == zoid->displacement[1])
                    zoid->displacement[1] = -0.001f;
                len = sLenPoint3dR(zoid->displacement);
                if (len > 0.7) {
                    for (n = 0; n < 3; n++)
                        zoid->displacement[n] *= 0.7 / len;
                }
                return;
            }
        } else {
            zoid->field_1BFC = 0;
        }
        if (zoid->height_offset < low - y - 2.0f)
            zoid->height_offset = low - y - 2.0f;
        zoid->position[1] = y;
    }
    if (y > zoid->ground_height && zoid->height_offset < 0.0f) {
        dx = y - zoid->ground_height;
        if (dx > -zoid->height_offset) {
            y += zoid->height_offset;
            zoid->height_offset = 0.0f;
        } else {
            y = zoid->ground_height;
            zoid->height_offset += dx;
        }
        zoid->position[1] = y;
    }
    rx = 0.0f;
    rz = 0.0f;
    if (poly != GROUND_POLYGON_NONE)
        sColGetRxRz(&grdcNormal[grdcPolygon[poly].normal_index], zoid->heading, &rx, &rz);
    if (rx > limit)
        rx = limit;
    if (rz > limit)
        rz = limit;
    if (rx < -limit)
        rx = -limit;
    if (rz < -limit)
        rz = -limit;
    if (*(s32 *)(control + 0xF8) == 1) {
        if (zoid->position[1] > 2.0f + zoid->ground_height) {
            rx = 0.0f;
            rz = 0.0f;
        }
    }
    sLinear1D(&zoid->ground_rx, rx, rate);
    sLinear1D(&zoid->ground_rz, rz, rate);
    zdSetXYZ(zoid);
    calcBaseF(zoid);
    calcBaseB(zoid);
    zdSetXYZ(zoid);
    sMakeMatrix(zoid->joint);
    zoid->ground_normal_count = 0;
    for (m = 0; m < 3; m++)
        zoid->ground_normal_sum[m] = 0.0f;
    if (*(s32 *)(control + 0xF4) != 2) {
        ik3d(zoid, &zoid->feet[0]);
        ik3d(zoid, &zoid->feet[1]);
    }
    ik3d(zoid, &zoid->feet[2]);
    ik3d(zoid, &zoid->feet[3]);
    if (zoid->field_1BFC < 0)
        zoid->field_1BFC = 0;
    (void)sum;
    (void)sum;
    (void)y;
}

void ZoidPutLandingXZ(ZoidState *zoid)
{
    HSD_JObj *joint;
    f32 rx;
    f32 rz;
    f32 dx;
    f32 dz;
    f32 ground_sum;
    f32 weight_sum;
    f32 y;
    f32 low;
    u16 selector;
    ZoidControlData *control;
    s32 count;
    s32 i;

    joint = zoid->joint;
    if (zoid == (void *)0) {
        return;
    }
    if (zoid->joint == (void *)0) {
        return;
    }
    control = (ZoidControlData *)zoid->anim_data;
    if (control == 0) {
        return;
    }
    y = zdGetBasePoly(zoid, zoid->position);
    selector = zoid->ground_polygon;
    count = 0;
    zoid->ground_height = y;
    low = y;
    weight_sum = 0.0f;
    ground_sum = 0.0f;
    if (control->field_00F4 != 2) {
        if (zoid->feet[0].joint != 0) {
            weight_sum += 1.0f;
            ground_sum += zoid->feet[0].ground;
            if (zoid->feet[0].flags & FOOT_FLAG_SUPPORTED) {
                count++;
            }
            if (low > zoid->feet[0].ground) {
                low = zoid->feet[0].ground;
            }
        }
        if (zoid->feet[1].joint != 0) {
            weight_sum += 1.0f;
            ground_sum += zoid->feet[1].ground;
            if (zoid->feet[1].flags & FOOT_FLAG_SUPPORTED) {
                count++;
            }
            if (low > zoid->feet[1].ground) {
                low = zoid->feet[1].ground;
            }
        }
    }
    if (zoid->feet[2].joint != 0) {
        weight_sum += 1.0f;
        ground_sum += zoid->feet[2].ground;
        if (zoid->feet[2].flags & FOOT_FLAG_SUPPORTED) {
            count++;
        }
        if (low > zoid->feet[2].ground) {
            low = zoid->feet[2].ground;
        }
    }
    if (zoid->feet[3].joint != 0) {
        weight_sum += 1.0f;
        ground_sum += zoid->feet[3].ground;
        if (zoid->feet[3].flags & FOOT_FLAG_SUPPORTED) {
            count++;
        }
        if (low > zoid->feet[3].ground) {
            low = zoid->feet[3].ground;
        }
    }
    rx = 0.0f;
    rz = 0.0f;
    if (selector != GROUND_POLYGON_NONE) {
        sColGetRxRz(&grdcNormal[grdcPolygon[selector].normal_index], zoid->heading, &rx, &rz);
    }
    dx = rx - zoid->ground_rx;
    dz = rz - zoid->ground_rz;
    if (dx < 0.5235987666666666) {
        if (dx > lit_1423[0]) {
            dx = 0.01f;
        }
    } else {
        dx = 0.1f;
    }
    if (dx > -0.5235987666666666) {
        if (dx < -0.01) {
            dx = -0.01f;
        }
    } else {
        dx = -0.1f;
    }
    zoid->ground_rx += dx;
    zoid->ground_rz += dz;
    if (zoid->position[1] < low - 1.0f) {
        zoid->position[1] = low - 1.0f;
    }
    if (zoid->position[1] < y) {
        zoid->height_offset += zoid->position[1] - y;
        zoid->position[1] = y;
        if (zoid->height_offset < -0.1) {
            zoid->height_offset += lit_1423[0];
        }
    }
    zdSetXYZ(zoid);
    sMakeMatrix(zoid->joint);
    zoid->ground_normal_count = 0;
    for (i = 0; i < 3; i++) {
        zoid->ground_normal_sum[i] = 0.0f;
    }
    if (control->field_00F4 != 2) {
        ik3d(zoid, &zoid->feet[0]);
        ik3d(zoid, &zoid->feet[1]);
    }
    ik3d(zoid, &zoid->feet[2]);
    ik3d(zoid, &zoid->feet[3]);
    zoid->foot_contacts = count;
    if (count != 0) {
        if ((zoid->jump_phase & 0xF0) == 32) {
            zoid->field_1DD4 = 60;
        }
    }
}
#pragma push
#pragma dont_inline off
void ZoidPutJumpingXZ_core(ZoidState *zoid)
{
    ZoidControlData *control;
    HSD_JObj *joint;
    s32 i;

    if (zoid == (void *)0) {
        return;
    }
    if (zoid->joint == (void *)0) {
        return;
    }
    control = (ZoidControlData *)zoid->anim_data;
    if (zoid->height_offset < 0.0f) {
        zoid->height_offset += 0.02;
    }
    if (zoid->height_offset > 0.0f) {
        zoid->height_offset -= 0.02;
    }
    joint = zoid->joint;
    zdSetXYZ(zoid);
    if (zoid->f_base_joint != (void *)0 && control->field_00F4 == 4) {
        if (zoid->f_base_rx > 0.0f) {
            zoid->f_base_rx -= 5 * 3.1415926 / 180.0;
        }
        if (zoid->f_base_rx < 0.0f) {
            zoid->f_base_rx += 5 * 3.1415926 / 180.0;
        }
        if (zoid->f_base_rz > 0.0f) {
            zoid->f_base_rz -= 5 * 3.1415926 / 180.0;
        }
        if (zoid->f_base_rz < 0.0f) {
            zoid->f_base_rz += 5 * 3.1415926 / 180.0;
        }
        HSD_JObjSetRotationX(zoid->f_base_joint, zoid->f_base_rx);
        HSD_JObjSetRotationZ(zoid->f_base_joint, zoid->f_base_rz);
    }
    if (zoid->b_base_joint != (void *)0 && control->field_00F4 != 0) {
        if (zoid->ground_rx > 0.0f) {
            zoid->ground_rx -= 5 * 3.1415926 / 180.0;
        }
        if (zoid->ground_rx < 0.0f) {
            zoid->ground_rx += 5 * 3.1415926 / 180.0;
        }
        if (zoid->ground_rz > 0.0f) {
            zoid->ground_rz -= 5 * 3.1415926 / 180.0;
        }
        if (zoid->ground_rz < 0.0f) {
            zoid->ground_rz += 5 * 3.1415926 / 180.0;
        }
        HSD_JObjSetRotationX(zoid->b_base_joint, zoid->ground_rx);
        HSD_JObjSetRotationZ(zoid->b_base_joint, zoid->ground_rz);
    }
    zdSetXYZ(zoid);
    sMakeMatrix(zoid->joint);
    zoid->ground_normal_count = 0;
    for (i = 0; i < 3; ) {
        zoid->ground_normal_sum[i++] = 0.0f;
    }
    if (control->field_00F4 != 2) {
        ik3d(zoid, &zoid->feet[0]);
        ik3d(zoid, &zoid->feet[1]);
    }
    ik3d(zoid, &zoid->feet[2]);
    ik3d(zoid, &zoid->feet[3]);
}
void ZoidPutJumpingXZ(ZoidState *zoid)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { ZoidPutJumpingXZ_vs3(zoid); return; }
#endif
    ZoidPutJumpingXZ_core(zoid);
}

#pragma pop

#define Zoid ((ZoidState *)Zoid)


void ZoidAllPutXZ(void)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { ZoidAllPutXZ_vs3(); return; }
#endif
    s32 i;
    s32 state;
    s32 group;
    ZoidState *zoid;
    u8 *anim;

    for (i = 0; i < 16; i++) {
        zoid = &Zoid[i];
        if (zoid->joint != (void *)0) {
            anim = (u8 *)zoid->anim_data;
            if (anim == 0 || *(s32 *)(anim + 0xF8) == 3)
                continue;
            state = zoid->jump_phase;
            group = state & 0xF0;
            if (state == 0) {
                ZoidPutXZ(&Zoid[i]);
            } else if (state <= 3 && zoid->field_1C90[2]) {
                ZoidPutJumpingXZ(&Zoid[i]);
            } else if (group == 16) {
                ZoidPutJumpingXZ(&Zoid[i]);
            } else if (group == 32) {
                ZoidPutLandingXZ(&Zoid[i]);
            } else if (group == 48) {
                ZoidPutLandingXZ(&Zoid[i]);
            } else {
                ZoidPutLandingXZ(&Zoid[i]);
            }
        }
    }
}
#undef Zoid

namespace { extern const f64 lit_5938[1]; extern const f64 lit_5939[1]; extern const f64 lit_5940[1]; }
extern void angLimit(f32 *angle);
extern f32 sinf(f32 x);
extern f32 cosf(f32 x);


#pragma push
#pragma dont_inline off
#pragma auto_inline off
void zdStep0f(ZoidState *zoid, f32 angle)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { zdStep0f_vs3(zoid, angle); return; }
#endif
    s32 busy;
    f32 magnitude;
    f32 heading;

    if (zoid != (void *)0 && zoid->joint != (void *)0) {
        if (zoid->action == 0x2a) return;
        if (zoid->action == 0x2b) return;
        if (zoid->requested_action >= 0x1b && zoid->requested_action <= 0x28) return;
        if (zoid->action >= 0x1b && zoid->action <= 0x28) return;
        busy = 0;
        if (zoid->action == 0x17) busy = 1;
        if (zoid->action == 0x18) busy = 1;
        if (zoid->action == 0x19) busy = 1;
        if (zoid->action == 0x1a) busy = 1;
        if (zoid->action == 0x2d) busy = 1;
        if (zoid->action == 0x2e) busy = 1;
        if (zoid->action == 0x2f) busy = 1;
        if (zoid->action == 0x30) busy = 1;
        if (zoid->action >= 0xd && zoid->action <= 0x16) busy = 1;
        if (zoid->jump_phase != 0) busy = 1;
        if (busy != 0) {
            zoid->requested_action = 0;
        } else {
            angLimit(&angle);
            heading = zoid->heading + angle;
            zoid->launch_velocity[0] = lit_5938[0] * zoid->displacement[0] + sinf(heading);
            zoid->launch_velocity[2] = lit_5938[0] * zoid->displacement[2] + cosf(heading);
            magnitude = absf(angle);
            zoid->requested_action = 0x2d;
            if (magnitude < lit_5939[0]) {
                zoid->requested_action = 0x2d;
            } else if (magnitude > lit_5940[0]) {
                zoid->requested_action = 0x2e;
            } else if (angle > 0.0f) {
                zoid->requested_action = 0x30;
            } else {
                zoid->requested_action = 0x2f;
            }
        }
    }
}
#pragma pop
void zdStep1(ZoidState *zoid, s32 degrees)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { zdStep1_vs3(zoid, degrees); return; }
#endif
    if (zoid == (void *)0) {
        return;
    }
    if (zoid->joint == (void *)0) {
        return;
    }
    if (zoid->action == 0x2a) {
        return;
    }
    if (zoid->action == 0x2b) {
        return;
    }
    zoid->step_heading = (2.0 * (3.1415926 * (f32)degrees)) / 360.0 + zoid->heading;
    angLimit(&zoid->step_heading);
    zoid->requested_action = 0x17;
}

f32 zdGoY(ZoidState *zoid, f32 angle, f32 distance)
{
    f32 origin[3];
    f32 target[3];
    s32 axis;
    f32 a0;
    f32 a1;

    if (zoid == (void *)0) {
        return 0.0f;
    }
    if (zoid->joint == (void *)0) {
        return 0.0f;
    }
    for (axis = 0; axis < 3; axis++) {
        origin[axis] = zoid->position[axis];
        target[axis] = zoid->position[axis];
    }
    origin[1] = zoid->ground_height;
    target[1] = zoid->ground_height;
    a0 = angle + zoid->heading;
    target[0] += distance * sinf(a0);
    a1 = angle + zoid->heading;
    target[2] += distance * cosf(a1);
    target[1] = zdColPosY(target, 0);
    return target[1] - origin[1];
}
extern f32 atan2f(f32 y, f32 x);


f32 zdGoYA(ZoidState *zoid, f32 angle, f32 distance)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) return zdGoYA_vs3(zoid, angle, distance);
#endif
    register f32 result;
    f32 ny;
    f32 origin[3];
    f32 target[3];
    u16 selector;
    f32 mtx[3][4];
    Vec3 normal;
    s32 axis;
    f32 pb;
    f32 sin_angle;
    f32 cos_angle;
    f32 dy;

    if (zoid == (void *)0)
        return 0.0f;
    if (zoid->joint == (void *)0)
        return 0.0f;
    if (0.0f == distance) {
        Vec3 *ground;
        if (zoid->ground_polygon == GROUND_POLYGON_NONE)
            return 0.0f;
        ground = &grdcNormal[grdcPolygon[zoid->ground_polygon].normal_index];
        PSMTXRotRad(mtx, 'Y', -zoid->heading - angle);
        PSMTXMultVecSR(mtx, ground, &normal);
        ny = normal.y;
        result = -atan2f(normal.z, ny);
        return result;
    }
    for (axis = 0; axis < 3; axis++) {
        origin[axis] = zoid->position[axis];
        target[axis] = zoid->position[axis];
    }
    origin[1] = zoid->ground_height;
    target[1] = zoid->ground_height;
    sin_angle = angle + zoid->heading;
    target[0] += distance * sinf(sin_angle);
    cos_angle = angle + zoid->heading;
    target[2] += distance * cosf(cos_angle);
    target[1] = zdColPosY(target, &selector);
    dy = target[1] - origin[1];
    pb = atan2f(dy, distance);
    return pb;
}

#pragma force_active on
namespace { __declspec(section ".sdata2") extern const f64 lit_5938[1] = { 0.8 }; }
namespace { __declspec(section ".sdata2") extern const f64 lit_5939[1] = { 0.78539815 }; }
namespace { __declspec(section ".sdata2") extern const f64 lit_5940[1] = { 2.35619445 }; }
#pragma force_active off

}
