extern "C" {
#pragma readonly_strings on
#pragma dont_inline on
#pragma bool off
#include "zoid_internal.h"

#include "ground_collision.h"

extern void sGlobal2Local(HSD_JObj *joint);
extern void HSD_JObjSetMtxDirtySub(HSD_JObj *joint);
extern f32 zdColPosY(f32 *point, u16 *selector);
extern void PSMTXRotRad(f32 m[3][4], s8 axis, f32 rad);
extern void PSMTXMultVecSR(f32 m[3][4], Vec3 *src, Vec3 *dst);
extern void PSMTXConcat(f32 a[3][4], f32 b[3][4], f32 ab[3][4]);
extern f32 angLimitAbs(f32 value, f32 limit);

#pragma push
#pragma dont_inline off

static inline f32 ik3dFabsf(f32 *v)
{
    return (*(u32 *)v &= 0x7FFFFFFF, *v);
}

void ik3d(ZoidState *zoid, FootJoint *foot)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { ik3d_vs3(zoid, foot); return; }
#endif
    Vec3 point;
    f32 ry;
    f32 ty;
    u16 selector;
    Vec3 normal;
    Vec3 front;
    f32 m[3][4];
    f32 diff;
    f32 (*mtx)[4];
    HSD_JObj *joint;
    Vec3 *n;
    f32 offset;
    f32 y;
    f32 val;
    f32 zero_a;
    f32 zero_b;
    s32 mode;
    s32 hit;
    s32 i;

    (void)0.3;
    hit = 0;
    if (foot == (void *)0)
        return;
    foot->flags &= ~FOOT_FLAG_CONTACT;
    joint = foot->joint;
    if (joint == (void *)0)
        return;
    mode = zoid->current_animation;
    if (mode == 2)
        mode = 1;
    offset = foot->offset;
    mtx = joint->matrix;
    ty = HSD_JObjGetTranslationY(joint);
    point.x = mtx[0][3];
    point.y = foot->height - offset;
    point.z = mtx[2][3];
    y = zdColPosY(&point.x, &selector);
    if (y > zoid->field_1AA8) {
        selector = GROUND_POLYGON_NONE;
        y = point.y - 10.0f;
    }
    if (zoid->field_1DD4 != 0)
        mtx[1][3] = (mtx[1][3] + (y + offset)) / 2.0f;
    foot->ground_polygon_index = selector;
    foot->ground = y;
    foot->depth = y - point.y;
    if (zoid->death_pending != 0)
        return;
    zero_a = 0.0f;
    zero_b = 0.0f;
    ry = ik3dGetRotationY(joint);
    if (mode != 1) {
        if (foot->field_2C < 0.0f)
            foot->field_2C += 0.1;
        if (foot->field_2C >= 0.0f)
            foot->field_2C = 0.0f;
    }
    if (y >= point.y)
        hit = 1;
    diff = y - mtx[1][3];
    if (ik3dFabsf(&diff) < 0.06)
        hit = 1;
    if (y > mtx[1][3])
        hit = 1;
    if (hit == 0) {
        foot->rot_z = 1.0f;
        foot->rot_x = 1.0f;
    }
    foot->no_contact_frames++;
    if (hit != 0) {
        zoid->grounded = 1;
        foot->no_contact_frames = 0;
        val = 0.002 + (y + offset);
        mtx[1][3] = val;
        foot->flags |= FOOT_FLAG_CONTACT | FOOT_FLAG_SUPPORTED;
        if (selector != GROUND_POLYGON_NONE) {
            n = &grdcNormal[grdcPolygon[selector].normal_index];
            zoid->ground_normal_count++;
            for (i = 0; i < 3; i++)
                zoid->ground_normal_sum[i] += (&n->x)[i];
            normal.x = n->x;
            normal.y = n->y;
            normal.z = n->z;
            front.x = mtx[0][1];
            front.y = mtx[1][1];
            front.z = mtx[2][1];
            PSMTXRotRad(m, 'Y', -zoid->heading);
            PSMTXMultVecSR(m, &normal, &normal);
            PSMTXMultVecSR(m, &front, &front);
            if (normal.x < front.x) {
                if (foot->rot_z < 0.0f)
                    foot->rot_z = -0.95 * foot->rot_z;
                if (foot->rot_z < lit_1883[0])
                    foot->rot_z = 0.001f;
                PSMTXRotRad(m, 'Z', 0.017453292f * foot->rot_z);
                PSMTXConcat(mtx, m, mtx);
            }
            if (normal.x > front.x) {
                if (foot->rot_z > 0.0f)
                    foot->rot_z = -0.95 * foot->rot_z;
                if (foot->rot_z > -0.001)
                    foot->rot_z = -0.001f;
                PSMTXRotRad(m, 'Z', 0.017453292f * foot->rot_z);
                PSMTXConcat(mtx, m, mtx);
            }
            if (normal.z > front.z) {
                if (foot->rot_x < 0.0f)
                    foot->rot_x = -0.95 * foot->rot_x;
                if (foot->rot_x < lit_1883[0])
                    foot->rot_x = 0.001f;
                PSMTXRotRad(m, 'X', 0.017453292f * foot->rot_x);
                PSMTXConcat(mtx, m, mtx);
            }
            if (normal.z < front.z) {
                if (foot->rot_x > 0.0f)
                    foot->rot_x = -0.95 * foot->rot_x;
                if (foot->rot_x > -0.001)
                    foot->rot_x = -0.001f;
                PSMTXRotRad(m, 'X', 0.017453292f * foot->rot_x);
                PSMTXConcat(mtx, m, mtx);
            }
            foot->field_14 = zero_a;
            foot->field_18 = zero_b;
        }
        ik3dSetTranslateX(joint, 0.0f);
        sGlobal2Local(joint);
        zero_a = ik3dGetRotationX(joint);
        zero_b = ik3dGetRotationZ(joint);
        zero_a = angLimitAbs(zero_a, 0.7853981f);
        zero_b = angLimitAbs(zero_b, 0.7853981f);
        HSD_JObjSetRotationX(joint, zero_a);
        HSD_JObjSetRotationZ(joint, zero_b);
    } else {
        if (mtx[1][3] > point.y + zoid->senter_translation_y) {
            mtx[1][3] = point.y + zoid->senter_translation_y;
            ik3dSetTranslateX(joint, 0.0f);
            sGlobal2Local(joint);
        }
    }
    if (foot->no_contact_frames > 15) {
        if (foot->no_contact_frames > 600)
            foot->no_contact_frames = 600;
        foot->flags &= ~FOOT_FLAG_SUPPORTED;
    }
}
#pragma pop
#pragma push
#pragma dont_inline off
void ik3dOn(ZoidState *zoid, FootJoint *foot)
{
    HSD_JObj *joint;
    f32 (*matrix)[4];
    f32 offset;
    f32 y;
    Vec3 point;
    u16 selector;

    if (zoid == (void *)0) {
        return;
    }
    if (zoid->joint == (void *)0) {
        return;
    }
    joint = foot->joint;
    if (joint == (void *)0) {
        return;
    }
    matrix = joint->matrix;
    offset = foot->offset;
    point.x = matrix[0][3];
    point.y = foot->height - offset;
    point.z = matrix[2][3];
    y = zdColPosY(&point.x, &selector);
    if (y > zoid->field_1AA8) {
        y = point.y - 10.0f;
        selector = GROUND_POLYGON_NONE;
    }
    foot->ground_polygon_index = selector;
    foot->ground = y;
    if (zoid->death_pending != 0) {
        return;
    }
    matrix[1][3] = (y + offset) - 10.0f;
    foot->depth = 0.0f;
    ik3dSetTranslateX(foot->joint, 0.0f);
    sGlobal2Local(foot->joint);
}
#pragma pop
extern f32 *grdcGetNormal(u16 selector);

void sSetRxRzF(ZoidState *zoid, FootJoint *front, FootJoint *back, f32 *rx, f32 *rz)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { sSetRxRzF_vs3(zoid, front, back, rx, rz); return; }
#endif
    f32 position[3];
    u16 polygon;
    Vec3 *normal;
    s32 i;

    if (back->joint == (void *)0) {
        return;
    }
    for (i = 0; i < 3; i++) {
        position[i] = (front->joint->matrix[i][3] + back->joint->matrix[i][3]) / 2.0f;
    }
    zdColPosY(position, &polygon);
    normal = (Vec3 *)grdcGetNormal(polygon);
    if (normal == (void *)0) {
        return;
    }
    sColGetRxRz(normal, zoid->heading, rx, rz);
}

void chkDeep(FootJoint *foot, s32 *found, f32 *minimum)
{
    if (!(foot->depth > 0.0f)) return;
    *found = 1;
    if (foot->depth < *minimum) {
        *minimum = foot->depth;
    }
}
void chkDeepCo(void *coobj, s32 *found, f32 *depth)
{
    f32 d;
    if (*(HSD_JObj **)coobj != 0) {
        d = *(f32 *)((u8 *)coobj + CO_OFF(0x94)) - (*(f32 *)((u8 *)coobj + CO_OFF(0x98)) - *(f32 *)((u8 *)coobj + CO_OFF(0x08)));
        if (d > 0.0f) {
            *found = 1;
            if (d > *depth)
                *depth = d;
        }
    }
}
#pragma push
#pragma dont_inline off
void calcBaseB(ZoidState *zoid)
{
    ZoidControlData *control;
    u16 *slider;

    if (zoid && zoid->joint != 0 && (control = (ZoidControlData *)zoid->anim_data) != 0 && (slider = zoid->slider_info) != 0 && zoid->b_base_joint != 0) {
        if (control->field_00F8 == 1) {
            HSD_JObjSetRotationX(zoid->b_base_joint, zoid->ground_rx);
            HSD_JObjSetRotationZ(zoid->b_base_joint, zoid->ground_rz);
        } else if (control->field_00F4 != 0) {
            HSD_JObjSetRotationX(zoid->b_base_joint, zoid->ground_rx);
            HSD_JObjSetRotationZ(zoid->b_base_joint, zoid->ground_rz);
        }
    }
    slider = slider;
}
#pragma pop

}
