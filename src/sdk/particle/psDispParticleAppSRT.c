#include "ps_disp_internal.h"
#include "appsrt.h"
#include "gx_attr.h"
#include "gx_geometry.h"
#include "matrix.h"

#define NULL 0

extern f32 sinf(f32);
extern f32 cosf(f32);
#define PS_APPSTATUS_ONCE 1
#define PS_APPSTATUS_STILL 2

static inline void psScaleAppSRTAxes(HSD_Particle* pp, Mtx mtx)
{
    mtx[0][0] *= pp->size;
    mtx[1][0] *= pp->size;
    mtx[2][0] *= pp->size;
    mtx[0][1] *= pp->size;
    mtx[1][1] *= pp->size;
    mtx[2][1] *= pp->size;
    mtx[0][2] *= pp->size;
    mtx[1][2] *= pp->size;
    mtx[2][2] *= pp->size;
}

static inline void psDispSubAPPSRTPoint(HSD_Particle* pp)
{
    f32 dummy;
    Mtx scratch_mtx;
    Vec3 scratch_scale;
    f32 cur_x;
    f32 cur_y;
    f32 cur_z;
    f32 prev_x;
    f32 prev_y;
    f32 prev_z;
    u8 w;

    (void) &dummy;
    psSetCurrentMtx(GX_PNMTX1);
    if (pp->appsrt != NULL) {
        if (pp->appsrt->frameNum != psFrameNum) {
            f32 scale_x;
            f32 scale_y;

            if (pp->appsrt->status != PS_APPSTATUS_STILL) {
                Vec3* translate = &pp->appsrt->translate;
                Vec3* rotate = (Vec3*) &pp->appsrt->rot;
                Vec3* scale = &pp->appsrt->scale;
                MtxPtr mmtx = pp->appsrt->mmtx;

                HSD_MtxSRT(mmtx, scale, rotate, translate, NULL);
            }
            if (pp->appsrt->status == PS_APPSTATUS_ONCE) {
                pp->appsrt->status = PS_APPSTATUS_STILL;
            }
            PSMTXConcat(vmtx, pp->appsrt->mmtx, pp->appsrt->vmmtx);
            scale_x = pp->appsrt->vmmtx[0][0] * pp->appsrt->vmmtx[0][0] +
                      pp->appsrt->vmmtx[1][0] * pp->appsrt->vmmtx[1][0] +
                      pp->appsrt->vmmtx[2][0] * pp->appsrt->vmmtx[2][0];
            scale_x = sqrtf(scale_x);
            pp->appsrt->view_scale_x = scale_x;
            scale_y = pp->appsrt->vmmtx[0][1] * pp->appsrt->vmmtx[0][1] +
                      pp->appsrt->vmmtx[1][1] * pp->appsrt->vmmtx[1][1] +
                      pp->appsrt->vmmtx[2][1] * pp->appsrt->vmmtx[2][1];
            scale_y = sqrtf(scale_y);
            pp->appsrt->view_scale_y = scale_y;
            if (pp->appsrt->xA2 != 0) {
                PSMTXIdentity(scratch_mtx);
                scratch_mtx[0][3] = pp->appsrt->translate.x;
                scratch_mtx[1][3] = pp->appsrt->translate.y;
                scratch_mtx[2][3] = pp->appsrt->translate.z;
                PSMTXConcat(vmtx, scratch_mtx, scratch_mtx);
                HSD_MtxGetScale(scratch_mtx, &scratch_scale);
                PSMTXScale(pp->appsrt->vmmtx, scratch_scale.x,
                           scratch_scale.y, scratch_scale.z);
                pp->appsrt->vmmtx[0][3] = scratch_mtx[0][3];
                pp->appsrt->vmmtx[1][3] = scratch_mtx[1][3];
                pp->appsrt->vmmtx[2][3] = scratch_mtx[2][3];
            }
        }
        pp->appsrt->frameNum = psFrameNum;
    }
    cur_x = pp->appsrt->vmmtx[0][3] +
            (pp->appsrt->vmmtx[0][2] * pp->pos.z +
             (pp->appsrt->vmmtx[0][0] * pp->pos.x + pp->appsrt->vmmtx[0][1] * pp->pos.y));
    cur_y = pp->appsrt->vmmtx[1][3] +
            (pp->appsrt->vmmtx[1][2] * pp->pos.z +
             (pp->appsrt->vmmtx[1][0] * pp->pos.x + pp->appsrt->vmmtx[1][1] * pp->pos.y));
    cur_z = pp->appsrt->vmmtx[2][3] +
            (pp->appsrt->vmmtx[2][2] * pp->pos.z +
             (pp->appsrt->vmmtx[2][0] * pp->pos.x + pp->appsrt->vmmtx[2][1] * pp->pos.y));
    (void) (pp->pos.x, pp->pos.y);
    (void) (pp->pos.z, pp->size);
    if (pp->kind & Tornado) {
        f32 x;
        f32 y;
        f32 z;

        calcTornadoLastPos(pp, &x, &y, &z);
        prev_x =
            pp->appsrt->vmmtx[0][3] + (pp->appsrt->vmmtx[0][2] * z +
                               (pp->appsrt->vmmtx[0][0] * x + pp->appsrt->vmmtx[0][1] * y));
        prev_y =
            pp->appsrt->vmmtx[1][3] + (pp->appsrt->vmmtx[1][2] * z +
                               (pp->appsrt->vmmtx[1][0] * x + pp->appsrt->vmmtx[1][1] * y));
        prev_z =
            pp->appsrt->vmmtx[2][3] + (pp->appsrt->vmmtx[2][2] * z +
                               (pp->appsrt->vmmtx[2][0] * x + pp->appsrt->vmmtx[2][1] * y));
    } else {
        prev_x =
            pp->appsrt->vmmtx[0][3] + (pp->appsrt->vmmtx[0][2] * (pp->pos.z - pp->vel.z) +
                               (pp->appsrt->vmmtx[0][0] * (pp->pos.x - pp->vel.x) +
                                pp->appsrt->vmmtx[0][1] * (pp->pos.y - pp->vel.y)));
        prev_y =
            pp->appsrt->vmmtx[1][3] + (pp->appsrt->vmmtx[1][2] * (pp->pos.z - pp->vel.z) +
                               (pp->appsrt->vmmtx[1][0] * (pp->pos.x - pp->vel.x) +
                                pp->appsrt->vmmtx[1][1] * (pp->pos.y - pp->vel.y)));
        prev_z =
            pp->appsrt->vmmtx[2][3] + (pp->appsrt->vmmtx[2][2] * (pp->pos.z - pp->vel.z) +
                               (pp->appsrt->vmmtx[2][0] * (pp->pos.x - pp->vel.x) +
                                pp->appsrt->vmmtx[2][1] * (pp->pos.y - pp->vel.y)));
    }

    w = (pp->size > 42.5) ? 255.0f : 6.0f * pp->size;
    if (pp->kind & Trail) {
        GXColor draw_color;

        if (prevLineWidth != (s32) w) {
            prevLineWidth = w;
            GXSetLineWidth(w, GX_TO_ONE);
        }
        getClrTrail(pp, &draw_color);
        if (pp->kind & DispTexture) {
            setVtxDesc(2);
            GXBegin(GX_LINES, GX_VTXFMT2, 2);
        } else {
            setVtxDesc(3);
            GXBegin(GX_LINES, GX_VTXFMT3, 2);
        }
        GXPosition3f32(prev_x, prev_y, prev_z);
        GXColor4u8(draw_color.r, draw_color.g, draw_color.b,
                   (u8) ((f32) draw_color.a * pp->trail));
        if (pp->kind & DispTexture) {
            GXTexCoord1x8(0);
        }
        GXPosition3f32(cur_x, cur_y, cur_z);
        GXColor4u8(draw_color.r, draw_color.g, draw_color.b, draw_color.a);
        if (pp->kind & DispTexture) {
            GXTexCoord1x8(1);
        }
    } else {
        if (prevPointSize != (s32) w) {
            prevPointSize = w;
            GXSetPointSize(w, GX_TO_ONE);
        }
        if (pp->kind & DispTexture) {
            setVtxDesc(0);
            GXBegin(GX_POINTS, GX_VTXFMT0, 1);
        } else {
            setVtxDesc(1);
            GXBegin(GX_POINTS, GX_VTXFMT1, 1);
        }
        GXPosition3f32(cur_x, cur_y, cur_z);
        if (pp->kind & DispTexture) {
            GXTexCoord1x8(1);
        }
    }
}

static inline void GXPosition2f32(f32 x, f32 y)
{
    GXWGFifo.f32 = x;
    GXWGFifo.f32 = y;
}

static inline void psDispSubAppSRT(HSD_Particle* pp, u8* texform)
{
    Mtx draw_mtx;
    f32 w0;
    f32 w1;
    f32 pad;
    Vec3 scratch_scale;
    f32 x_extent;
    f32 y_extent;
    f32 ax;
    f32 ay;
    f32 bx;
    f32 by;
    f32 angle;
    u8* it = texform;
    f32 pm12;
    f32 pm11;
    f32 pm10;
    f32 pm13;
    f32 pm02;
    f32 pm03;
    f32 om10;
    f32 om11;
    f32 om12;
    f32 om02;
    f32 om01;
    f32 om00;
    f32 pm01;
    f32 pm00;
    f32 prev_pos_x;
    f32 prev_pos_y;
    f32 prev_pos_z;
    f32 w0inv;
    f32 w1inv;
    f32 cur_x;
    f32 cur_y;
    f32 cur_z;

    if (pp->appsrt->frameNum != psFrameNum) {
        f32 scale_x;
        f32 scale_y;

        if (pp->appsrt->status != PS_APPSTATUS_STILL) {
            Vec3* translate = &pp->appsrt->translate;
            Vec3* rotate = (Vec3*) &pp->appsrt->rot;
            Vec3* scale = &pp->appsrt->scale;
            MtxPtr mmtx = pp->appsrt->mmtx;

            HSD_MtxSRT(mmtx, scale, rotate, translate, NULL);
        }
        if (pp->appsrt->status == PS_APPSTATUS_ONCE) {
            pp->appsrt->status = PS_APPSTATUS_STILL;
        }
        PSMTXConcat(vmtx, pp->appsrt->mmtx, pp->appsrt->vmmtx);
        scale_x = pp->appsrt->vmmtx[0][0] * pp->appsrt->vmmtx[0][0] +
                  pp->appsrt->vmmtx[1][0] * pp->appsrt->vmmtx[1][0] +
                  pp->appsrt->vmmtx[2][0] * pp->appsrt->vmmtx[2][0];
        scale_x = sqrtf(scale_x);
        pp->appsrt->view_scale_x = scale_x;
        scale_y = pp->appsrt->vmmtx[0][1] * pp->appsrt->vmmtx[0][1] +
                  pp->appsrt->vmmtx[1][1] * pp->appsrt->vmmtx[1][1] +
                  pp->appsrt->vmmtx[2][1] * pp->appsrt->vmmtx[2][1];
        scale_y = sqrtf(scale_y);
        pp->appsrt->view_scale_y = scale_y;
        if (pp->appsrt->xA2 != 0) {
            PSMTXIdentity(draw_mtx);
            draw_mtx[0][3] = pp->appsrt->translate.x;
            draw_mtx[1][3] = pp->appsrt->translate.y;
            draw_mtx[2][3] = pp->appsrt->translate.z;
            PSMTXConcat(vmtx, draw_mtx, draw_mtx);
            HSD_MtxGetScale(draw_mtx, &scratch_scale);
            PSMTXScale(pp->appsrt->vmmtx, scratch_scale.x,
                       scratch_scale.y, scratch_scale.z);
            pp->appsrt->vmmtx[0][3] = draw_mtx[0][3];
            pp->appsrt->vmmtx[1][3] = draw_mtx[1][3];
            pp->appsrt->vmmtx[2][3] = draw_mtx[2][3];
        }
        pp->appsrt->frameNum = psFrameNum;
    }
    {
        f32 pos_x;
        f32 pos_y;

        PSMTXCopy(pp->appsrt->vmmtx, draw_mtx);
        cur_x = draw_mtx[0][3] + (draw_mtx[0][2] * pp->pos.z +
                                  (draw_mtx[0][0] * (pos_x = pp->pos.x) +
                                   draw_mtx[0][1] * (pos_y = pp->pos.y)));
        cur_y = draw_mtx[1][3] +
                (draw_mtx[1][2] * pp->pos.z +
                 (draw_mtx[1][0] * pos_x + draw_mtx[1][1] * pos_y));
        cur_z = draw_mtx[2][3] +
                (draw_mtx[2][2] * pp->pos.z +
                 (draw_mtx[2][0] * pos_x + draw_mtx[2][1] * pos_y));
        if (pp->kind & Tornado) {
            f32 x;
            f32 y;
            f32 z;

            calcTornadoLastPos(pp, &x, &y, &z);
            prev_pos_x =
                draw_mtx[0][3] + (draw_mtx[0][2] * z +
                                  (draw_mtx[0][0] * x + draw_mtx[0][1] * y));
            prev_pos_y =
                draw_mtx[1][3] + (draw_mtx[1][2] * z +
                                  (draw_mtx[1][0] * x + draw_mtx[1][1] * y));
            prev_pos_z =
                draw_mtx[2][3] + (draw_mtx[2][2] * z +
                                  (draw_mtx[2][0] * x + draw_mtx[2][1] * y));
        } else {
            f32 dz = pp->pos.z - pp->vel.z;
            f32 dx = pp->pos.x - pp->vel.x;
            f32 dy = pp->pos.y - pp->vel.y;

            prev_pos_x =
                draw_mtx[0][3] + (draw_mtx[0][2] * dz +
                                  (draw_mtx[0][0] * dx + draw_mtx[0][1] * dy));
            prev_pos_y =
                draw_mtx[1][3] + (draw_mtx[1][2] * dz +
                                  (draw_mtx[1][0] * dx + draw_mtx[1][1] * dy));
            prev_pos_z =
                draw_mtx[2][3] + (draw_mtx[2][2] * dz +
                                  (draw_mtx[2][0] * dx + draw_mtx[2][1] * dy));
        }
        psScaleAppSRTAxes(pp, draw_mtx);
        (void) &pad;
    }
    x_extent = pp->appsrt->view_scale_x * pp->size;
    y_extent = pp->appsrt->view_scale_y * pp->size;
    if (it == NULL) {
        ay = y_extent;
        by = -ay;
        ax = bx = x_extent;
    } else {
        ay = 0.0f;
        ax = x_extent;
        by = -y_extent;
        bx = ay;
    }
    if ((pp->kind & Trail) || (pp->kind & DirVec)) {
        f32 vf1;
        f32 vf2;
        f32 m00 = pp->appsrt->vmmtx[0][0];
        f32 m01 = pp->appsrt->vmmtx[0][1];
        f32 m02 = pp->appsrt->vmmtx[0][2];
        f32 m03 = pp->appsrt->vmmtx[0][3];
        f32 m10 = pp->appsrt->vmmtx[1][0];
        f32 m11 = pp->appsrt->vmmtx[1][1];
        f32 m12 = pp->appsrt->vmmtx[1][2];
        f32 m13 = pp->appsrt->vmmtx[1][3];
        f32 m20 = pp->appsrt->vmmtx[2][0];
        f32 m21 = pp->appsrt->vmmtx[2][1];
        f32 m22 = pp->appsrt->vmmtx[2][2];
        f32 m23 = pp->appsrt->vmmtx[2][3];
        if (0.0f == prj[0]) {
            f32 prev_x;
            f32 prev_y;
            f32 prev_z;

            if (pp->kind & Tornado) {
                calcTornadoLastPos(pp, &prev_x, &prev_y, &prev_z);
            } else {
                prev_x = pp->pos.x - pp->vel.x;
                prev_y = pp->pos.y - pp->vel.y;
                prev_z = pp->pos.z - pp->vel.z;
            }
            w0 = pp->appsrt->vmmtx[2][3] +
                 (pp->appsrt->vmmtx[2][2] * pp->pos.z +
                  (pp->appsrt->vmmtx[2][0] * pp->pos.x + pp->appsrt->vmmtx[2][1] * pp->pos.y));
            pm00 = prj[1] * pp->appsrt->vmmtx[0][0] + prj[2] * pp->appsrt->vmmtx[2][0];
            pm01 = prj[1] * pp->appsrt->vmmtx[0][1] + prj[2] * pp->appsrt->vmmtx[2][1];
            pm02 = prj[1] * pp->appsrt->vmmtx[0][2] + prj[2] * pp->appsrt->vmmtx[2][2];
            pm03 = prj[1] * pp->appsrt->vmmtx[0][3] + prj[2] * pp->appsrt->vmmtx[2][3];
            pm10 = prj[3] * pp->appsrt->vmmtx[1][0] + prj[4] * pp->appsrt->vmmtx[2][0];
            pm11 = prj[3] * pp->appsrt->vmmtx[1][1] + prj[4] * pp->appsrt->vmmtx[2][1];
            pm12 = prj[3] * pp->appsrt->vmmtx[1][2] + prj[4] * pp->appsrt->vmmtx[2][2];
            pm13 = prj[3] * pp->appsrt->vmmtx[1][3] + prj[4] * pp->appsrt->vmmtx[2][3];
            w0inv = -1.0f / w0;
            w1 = pp->appsrt->vmmtx[2][3] +
                 (pp->appsrt->vmmtx[2][2] * prev_z +
                  (pp->appsrt->vmmtx[2][0] * prev_x + pp->appsrt->vmmtx[2][1] * prev_y));
            w1inv = -1.0f / w1;
            vf1 = w0inv * (pm03 + (pm02 * pp->pos.z +
                                  (pm00 * pp->pos.x + pm01 * pp->pos.y))) -
                  w1inv *
                      (pm03 + (pm02 * prev_z + (pm00 * prev_x + pm01 * prev_y)));
            vf2 =
                w0inv * (pm13 + (pm12 * pp->pos.z +
                                (pm10 * pp->pos.x + pm11 * pp->pos.y))) -
                w1inv * (pm13 + (pm12 * prev_z + (pm10 * prev_x + pm11 * prev_y)));
        } else {
            om00 = prj[1] * pp->appsrt->vmmtx[0][0] + prj[2];
            om01 = prj[1] * pp->appsrt->vmmtx[0][1] + prj[2];
            om02 = prj[1] * pp->appsrt->vmmtx[0][2] + prj[2];
            om10 = prj[3] * pp->appsrt->vmmtx[1][0] + prj[4];
            om11 = prj[3] * pp->appsrt->vmmtx[1][1] + prj[4];
            om12 = prj[3] * pp->appsrt->vmmtx[1][2] + prj[4];
            if (pp->kind & Tornado) {
                f32 tx;
                f32 ty;
                f32 tz;
                calcTornadoLastPos(pp, &tx, &ty, &tz);
                {
                    f32 dx;
                    f32 dy;
                    f32 dz;

                    dy = pp->pos.y - ty;
                    dx = pp->pos.x - tx;
                    dz = pp->pos.z - tz;
                    vf1 = om02 * dz + (om00 * dx + om01 * dy);
                    vf2 = om12 * dz + (om10 * dx + om11 * dy);
                }
            } else {
                f32 vz;
                f32 vx;
                f32 vy;

                vy = pp->vel.y;
                vx = pp->vel.x;
                vz = pp->vel.z;
                vf1 = om02 * vz + (om00 * vx + om01 * vy);
                vf2 = om12 * vz + (om10 * vx + om11 * vy);
            }
        }
        if (psMaskAbsLtF32(vf2, FLT_MIN)) {
            angle = (-vf1 >= 0.0f) ? 1.5707964f : -1.5707964f;
        } else {
            angle = atan2f(-vf1, vf2);
        }
        if (pp->kind & DirVec) {
            angle += pp->rotate;
        }
    } else {
        angle = pp->rotate;
    }
    if (psMaskAbsGtF32(angle, 0.01)) {
        f32 c = cosf(angle);
        f32 s = sinf(angle);
        f32 old_x = ax;
        ax = c * ax - s * ay;
        ay = s * old_x + c * ay;
        old_x = bx;
        bx = c * bx - s * by;
        by = s * old_x + c * by;
    }
    psSetCurrentMtx(GX_PNMTX1);
    if (pp->kind & Trail) {
        f32 xl;
        f32 yl;
        f32 zl;
        GXColor draw_color;

        getClrTrail(pp, &draw_color);
        if (it == NULL) {
            if (pp->kind & DispTexture) {
                setVtxDesc(2);
                GXBegin(GX_QUADS, GX_VTXFMT2, 4U);
            } else {
                setVtxDesc(3);
                GXBegin(GX_QUADS, GX_VTXFMT3, 4U);
            }
            GXPosition3f32(-ax + prev_pos_x, -ay + prev_pos_y, prev_pos_z);
            GXColor4u8(draw_color.r, draw_color.g, draw_color.b,
                       (u8) ((f32) draw_color.a * pp->trail));
            if (pp->kind & DispTexture) {
                GXTexCoord1x8((pp->kind >> 16) & 0xC);
            }
            GXPosition3f32(-bx + cur_x, -by + cur_y, cur_z);
            GXColor4u8(draw_color.r, draw_color.g, draw_color.b, draw_color.a);
            if (pp->kind & DispTexture) {
                GXTexCoord1x8(((pp->kind >> 16) & 0xC) + 1);
            }
            GXPosition3f32(ax + cur_x, ay + cur_y, cur_z);
            GXColor4u8(draw_color.r, draw_color.g, draw_color.b, draw_color.a);
            if (pp->kind & DispTexture) {
                GXTexCoord1x8(((pp->kind >> 16) & 0xC) + 2);
            }
            GXPosition3f32(bx + prev_pos_x, by + prev_pos_y, prev_pos_z);
            GXColor4u8(draw_color.r, draw_color.g, draw_color.b,
                       (u8) ((f32) draw_color.a * pp->trail));
            if (pp->kind & DispTexture) {
                GXTexCoord1x8(((pp->kind >> 16) & 0xC) + 3);
            }
        } else {
            f32 trail_alpha = 255.0f * (1.0f - pp->trail);
            f32 axis_len = sqrtf(bx * bx + by * by);

            if (!psMaskAbsLtF32(axis_len, FLT_MIN)) {
                f32 dx = cur_x - prev_pos_x;
                f32 dy = cur_y - prev_pos_y;
                f32 dz = cur_z - prev_pos_z;
                u32 primitive_count;

                xl = dx * dx;
                yl = dy * dy;
                zl = dz * dz;
                axis_len = sqrtf(zl + (xl + yl)) / axis_len;
                if (axis_len < 1.0f) {
                    axis_len = 1.0f;
                }
                primitive_count = *(u32*) it;

                bx *= axis_len;
                by *= axis_len;
                it += sizeof(u32);
                for (; primitive_count != 0; primitive_count--) {
                    GXPrimitive primitive = it[0];
                    u8 count = it[1];
                    s32 i;

                    it += 4;
                    if (pp->kind & DispTexture) {
                        setVtxDesc(5);
                        GXBegin(primitive, GX_VTXFMT5, count);
                    } else {
                        setVtxDesc(3);
                        GXBegin(primitive, GX_VTXFMT3, count);
                    }
                    for (i = count; i > 0; i--) {
                        f32 s = *(f32*) &it[0];
                        f32 sx = 2.0f * (s - 0.5f);
                        f32 t;
                        f32 tx;
                        s32 converted_alpha;
                        s32 alpha;

                        if (pp->kind & TexFlipS) {
                            s = 1.0f - s;
                        }
                        t = *(f32*) &it[4];
                        it += 8;
                        alpha = (s32) (255.0f - t * trail_alpha);
                        converted_alpha = (s32) (255.0f - t * trail_alpha);
                        if (converted_alpha < 0) {
                            alpha = 0;
                        }
                        if (alpha > 0xFF) {
                            alpha = 0xFF;
                        }
                        tx = 2.0f * (t - 0.5f);
                        if (pp->kind & TexFlipT) {
                            t = 1.0f - t;
                        }
                        GXPosition3f32(cur_x + ax * sx + bx * tx,
                                       cur_y + ay * sx + by * tx, cur_z);
                        GXColor4u8(draw_color.r, draw_color.g, draw_color.b,
                                   (u8) alpha);
                        if (pp->kind & DispTexture) {
                            GXWGFifo.f32 = s;
                            GXWGFifo.f32 = t;
                        }
                    }
                }
            }
        }
    } else if (it == NULL) {
        if (pp->kind & DispTexture) {
            setVtxDesc(0);
            GXBegin(GX_QUADS, GX_VTXFMT0, 4U);
        } else {
            setVtxDesc(1);
            GXBegin(GX_QUADS, GX_VTXFMT1, 4U);
        }
        GXWGFifo.f32 = -ax + cur_x;
        GXWGFifo.f32 = -ay + cur_y;
        GXWGFifo.f32 = cur_z;
        if (pp->kind & DispTexture) {
            GXWGFifo.u8 = (pp->kind >> 16) & 0xC;
        }
        GXWGFifo.f32 = -bx + cur_x;
        GXWGFifo.f32 = -by + cur_y;
        GXWGFifo.f32 = cur_z;
        if (pp->kind & DispTexture) {
            GXWGFifo.u8 = ((pp->kind >> 16) & 0xC) + 1;
        }
        GXWGFifo.f32 = ax + cur_x;
        GXWGFifo.f32 = ay + cur_y;
        GXWGFifo.f32 = cur_z;
        if (pp->kind & DispTexture) {
            GXWGFifo.u8 = ((pp->kind >> 16) & 0xC) + 2;
        }
        GXWGFifo.f32 = bx + cur_x;
        GXWGFifo.f32 = by + cur_y;
        GXWGFifo.f32 = cur_z;
        if (pp->kind & DispTexture) {
            GXWGFifo.u8 = ((pp->kind >> 16) & 0xC) + 3;
        }
    } else {
        u32 primitive_count = *(u32*) it;

        it += sizeof(u32);
        for (; primitive_count != 0; primitive_count--) {
            GXPrimitive prim = it[0];
            u8 count = it[1];
            s32 i;
            it += 4;
            if (pp->kind & DispTexture) {
                setVtxDesc(4);
                GXBegin(prim, GX_VTXFMT4, count);
            } else {
                setVtxDesc(1);
                GXBegin(prim, GX_VTXFMT1, count);
            }
            for (i = count; i > 0; i--) {
                f32 s = *(f32*) &it[0];
                f32 sx = 2.0f * (s - 0.5f);
                f32 t;
                f32 tx;

                if (pp->kind & TexFlipS) {
                    s = 1.0f - s;
                }
                t = *(f32*) &it[4];
                it += 8;
                tx = 2.0f * (t - 0.5f);
                if (pp->kind & TexFlipT) {
                    t = 1.0f - t;
                }
                GXPosition2f32(cur_x + ax * sx + bx * tx, cur_y + ay * sx + by * tx);
 GXWGFifo.f32 = cur_z;
                if (pp->kind & DispTexture) {
                    GXWGFifo.f32 = s;
                    GXWGFifo.f32 = t;
                }
            }
        }
    }
}

void psDispParticleAppSRTPoint(HSD_Particle* pp)
{
    psDispSubAPPSRTPoint(pp);
}

void psDispParticleAppSRT(HSD_Particle* pp, u8* texform)
{
    psDispSubAppSRT(pp, texform);
}
