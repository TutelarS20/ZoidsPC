#include "types.h"
#include "joint.h"
#ifdef ZOIDS_PORT64
#include "../../port/src/port_game.h"
#endif

typedef struct CameraState3 {
    u8 pad_000[0x228];
    struct Vec3 relative_origin;
    u8 pad_220[0x38];
    f32 planar[2];
    u8 zp_gap_end[0x4];
} CameraState3;

extern CameraState3 *camTmp;
extern s32 sDispClipOnOff;

static inline f32 absf(f32 value)
{
    *(u32 *)&value &= 0x7FFFFFFF;
    return value;
}

s32 grdCamChkR(HSD_JObj *joint)
{
    f32 side;
    f32 forward;
    f32 dx;
    f32 dz;

    f32 scale = 1.0f;
#ifdef ZOIDS_PORT64
    scale = port_draw_distance_scale();
#endif
    const f32 range = 1100.0f * scale;
    dx = joint->matrix[0][3] - camTmp->relative_origin.x;
    dz = joint->matrix[2][3] - camTmp->relative_origin.z;
    if (sDispClipOnOff == 2) {
        if (absf(dx) > 250.0f * scale)
            return 0;
        if (absf(dz) > 250.0f * scale)
            return 0;
    }
    if (dx * dx + dz * dz > range * range)
        return 0;
    side = dx * camTmp->planar[0] - dz * camTmp->planar[1];
    forward = dx * camTmp->planar[1] + dz * camTmp->planar[0];
    if (forward < -390.0f)
        return 0;
    if (forward > range)
        return 0;
    if (side > 1000.0f * scale)
        return 0;
    if (side < -1000.0f * scale)
        return 0;
    if (side - forward > 600.0f * scale)
        return 0;
    if (side + forward < -600.0f * scale)
        return 0;
    return 1;
}
