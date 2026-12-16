extern "C" {
#pragma readonly_strings on
#pragma dont_inline on
#pragma bool off
#include "zoid_internal.h"
#include "ground_collision.h"
#ifdef ZOIDS_PORT64
#include "../../port/game/net_zoids_vfx.h"
#include "../../port/include/port_drift.h"
#endif

/* The legacy ground simulation drains this ring once per frame.
   Procedural contacts go directly to their bounded particle queue. */
#define PORT_ZOID_FOOTSTEP_RING 32
static float zoid_footstep_ring[PORT_ZOID_FOOTSTEP_RING][5];
static int zoid_footstep_count;

/* One ring entry: world position plus the horizontal velocity the dust
   simulation turns into an outward kick. */
void zoid_footstep_push_xyz(const float *pos, float vx, float vz)
{
    float *event;

    if (pos == 0 || zoid_footstep_count >= PORT_ZOID_FOOTSTEP_RING)
        return;
#ifdef ZOIDS_PORT64
    if (port_footstep_mode() == FOOTSTEP_CONTACT) {
        contact_step(pos, vx, vz, GROUND_POLYGON_NONE);
        return;
    }
#endif
    event = zoid_footstep_ring[zoid_footstep_count++];
    event[0] = pos[0];
    event[1] = pos[1];
    event[2] = pos[2];
    event[3] = vx;
    event[4] = vz;
}

static void zoid_footstep_push(const FootJoint *foot, const f32 *velocity)
{
    f32 pos[3];

    if (zoid_footstep_count >= PORT_ZOID_FOOTSTEP_RING)
        return;
    const HSD_JObj *joint = foot->joint;
    pos[0] = joint->matrix[0][3];
    pos[1] = joint->matrix[1][3];
    pos[2] = joint->matrix[2][3];
#ifdef ZOIDS_PORT64
    if (port_footstep_mode() == FOOTSTEP_CONTACT) {
        if (foot->ground_polygon_index != GROUND_POLYGON_NONE)
            pos[1] = foot->ground;
        contact_step(pos, velocity[0], velocity[2], foot->ground_polygon_index);
        return;
    }
#endif
    zoid_footstep_push_xyz(pos, velocity ? velocity[0] : 0.0f,
                           velocity ? velocity[2] : 0.0f);
#ifdef ZOIDS_PORT64
    zb_record_footstep(pos, velocity ? velocity[0] : 0.0f,
                      velocity ? velocity[2] : 0.0f);
#endif
}

int port_zoid_footsteps(float *xyzv, int max)
{
    int count, i;

    if (!xyzv || max <= 0)
        return 0;
    count = zoid_footstep_count;
    if (count > PORT_ZOID_FOOTSTEP_RING)
        count = PORT_ZOID_FOOTSTEP_RING;
    if (count > max)
        count = max;
    for (i = 0; i < count; i++) {
        int c;
        for (c = 0; c < 5; c++)
            xyzv[i * 5 + c] = zoid_footstep_ring[i][c];
    }
    zoid_footstep_count = 0;
    return count;
}


#pragma force_active on
u64 Zoid[16 * sizeof(ZoidState) / sizeof(u64)]; /* 16 zoids; was 16176 = 16 * 0x1F98 / 8 */

#ifdef ZOIDS_PORT64
ZoidState *zoid_rt_at(s32 i) { return &((ZoidState *)Zoid)[i]; }
s32 zoid_rt_type(s32 i) { return i >= 0 && i < 16 ? zoid_rt_at(i)->type : -1; }
const char *zoid_rt_name(s32 i)
{
    return i >= 0 && i < 16 ? ((ZoidState *)Zoid)[i].name : "";
}
#endif
u32 zdsMotTBL[1338] = {
    0x00000000, 0x00000000, 0x00000002, 0x00000002, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 
    0x00000002, 0x00000002, 0x00000096, 0x00000096, 0x00000096, 0x00000096, 0x00000094, 0x00000094, 
    0x00000003, 0x00000096, 0x00000094, 0x00000094, 0x00000003, 0x00000096, 0x00000094, 0x00000094, 
    0x00000003, 0x000000F2, 0x000000F0, 0x000000F0, 0x000000F3, 0x000000F2, 0x000000F0, 0x000000F0, 
    0x000000F3, 0x000000F2, 0x000000F0, 0x000000F0, 0x000000F3, 0x000000F2, 0x000000F0, 0x000000F0, 
    0x000000F3, 0x000000F3, 0x000000F3, 0x000000F3, 0x0000000B, 0x0000000B, 0x0000000B, 0x0000000B, 
    0x0000000B, 0x0000000B, 0x000000F3, 0x000000F3, 0x000000F3, 0x000000F3, 0x000000F3, 0x000000F3, 
    0x000000F1, 0x000000F3, 0x000000E2, 0x000000F0, 0x000000F0, 0x000000F2, 0x000000F2, 0x0000000A, 
    0x0000000A, 0x000000FA, 0x000000FA, 0x0000000A, 0x000000FA, 0x0000000A, 0x000000FA, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x00000008, 0x0000000A, 
    0x000000FA, 0x000000F0, 0x0000000A, 0x00000008, 0x00000008, 0x00000008, 0x00000008, 0x00000008, 
    0x00000008, 0x00000008, 0x00000008, 0x00000008, 0x00000008, 0x00000008, 0x00000008, 0x00000008, 
    0x00000008, 0x00000008, 0x00000008, 0x00000008, 0x00000008, 0x00000008, 0x00000008, 0x00000008, 
    0x00000008, 0x00000008, 0x00000008, 0x00000008, 0x00000008, 0x00000008, 0x00000008, 0x00000008, 
    0x00000008, 0x00000008, 0x00000008, 0x00000008, 0x00000008, 0x00000008, 0x00000008, 0x00000008, 
    0x00000008, 0x00000008, 0x00000008, 0x00000008, 0x00000008, 0x00000008, 0x00000008, 0x00000008, 
    0x00000008, 0x00000008, 0x00000008, 0x00000008, 0x00000008, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x00000008, 0x00000008, 0x00000008, 0x00000008, 
    0x00000008, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 
    0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x0000000A, 0x00000000, 
    0x00000000, 0x00000000, 
};
#pragma force_active off
#undef lit_485
#define lit_485 "jobj.h"
#undef lit_486
#define lit_486 "jobj"
#ifdef ZOIDS_PORT64
void ZoidInitControlDefaults_vs3(ZoidControlData *control)
{
    if (CS32(control, 0x310) < 2)
        CS32(control, 0x310) = 2;
    if (CS32(control, 0x33C) == 0 && CS32(control, 0x338) == 0) {
        CS32(control, 0x33C) = 0x32;
        CS32(control, 0x338) = 10;
    }
}
#endif
#ifdef ENABLE_DEBUG_MENU
void zoid_rt_scan_native_groups(const ZoidState *zoid, s32 index, s32 type, u8 reserved[10])
{
    s32 g;
    s32 k;
    for (g = 0; g < 10; g++)
        reserved[g] = 0;
    for (k = 0; k < 28; k++) {
        s32 wp;
        if (!zoid->weapon_slots[k].joint)
            continue;
        wp = GameZoid[index].weapons[k];
        if (wp < 0)
            continue;
        for (g = 0; g < 10; g++) {
            if (wp == Tea_zoiddat[type].mount_parts[g]) {
                reserved[g] = 1;
                break;
            }
        }
    }
}

s32 zoid_rt_pick_weapon_group(ZoidState *zoid, s32 type, s32 part, const u8 reserved[10])
{
    s32 mount;
    for (mount = 0; mount < 10; mount++) {
        if (part == Tea_zoiddat[type].mount_parts[mount])
            return mount;
    }
    if (!port_dbg_menu_get_split_weapons())
        return 9;
    /* Assign each custom (non-native) weapon its own unused group (0..9) so it can be
     * cycled and fired individually instead of dumping every custom weapon into group 9.
     * Prefer groups 4..9 first (control->field_0140[4..9] == 0: standard free-fire). */
    for (mount = 4; mount < 10; mount++) {
        if (zoid->weapon_mounts[mount].active == 0 && !reserved[mount])
            return mount;
    }
    for (mount = 0; mount < 4; mount++) {
        if (zoid->weapon_mounts[mount].active == 0 && !reserved[mount]) {
            if (zoid->anim_data != 0)
                ((ZoidControlData *)zoid->anim_data)->field_0140[mount] = 0;
            return mount;
        }
    }
    return 9;
}
#endif
#include "game_mode.h"

extern void port_menu_scene_get_sun(float *offset, float *elevation);
int scene_env_float(const char *text, float *value, const char **end_out)
{
    char *end;
    float parsed;
    if (!text || !*text) return 0;
    parsed = strtof(text, &end);
    if (end == text) return 0;
    *value = parsed;
    if (end_out) *end_out = end;
    else if (*end != '\0') return 0;
    return 1;
}

void scene_log_effective(float x, float y, float z, float heading)
{
    float offset, elev;
    port_menu_scene_get_sun(&offset, &elev);
    port_log("scene: pos %.3f,%.3f,%.3f heading %.3f sun_off %.3f elev %.3f\n",
             x, y, z, heading, offset, elev);
}

s32 demo_env_int(const char *text, s32 fallback)
{
    s32 value = 0;
    s32 sign = 1;
    if (text == 0 || *text == '\0') return fallback;
    if (*text == '-') { sign = -1; ++text; }
    if (*text == '\0') return fallback;
    while (*text >= '0' && *text <= '9')
        value = value * 10 + (*text++ - '0');
    return *text == '\0' ? value * sign : fallback;
}
extern f32 zdColPosY(f32 *point, u16 *selector);
#ifdef ZOIDS_PORT64
/* VS III uses the low signed half of each converted coordinate word.  The
   high half of x is the optional start height; byte BE selects that height. */
void ZoidStartPos_vs3(ZoidState *zoid, const MapUnitV2 *unit)
{
    zoid->position[0] = (s16)(u16)unit->x;
    zoid->position[2] = (s16)(u16)unit->z;
    if (*((const u8 *)unit + 0xBE) == 0) {
        zoid->position[1] = 100.0f;
        zoid->position[1] = 1.0f + zdColPosY(zoid->position, 0);
        zoid->position[1] = 100.0f + zdColPosY(zoid->position, 0);
        zoid->position[1] = 1.0f + zdColPosY(zoid->position, 0);
    } else {
        zoid->position[1] = (s16)((u32)unit->x >> 16);
    }
    zoid->heading = 2 * (3.1415926 * (f32)(s16)(u16)unit->heading) / 360.0;
}
#endif
#pragma force_active on
extern const f64 lit_1423[1] = { 0.01 };
#pragma force_active off

extern f32 zdPosY(ZoidState *zoid, u16 *selector);

#ifdef ZOIDS_PORT64
extern "C" void zdGetDeadPoly_vs3(void *zoid, f32 *position);
extern "C" s32 offShadow;
bool zdWalkingQuadruped_vs3(ZoidState *zoid)
{
    const ZoidControlData *control = (const ZoidControlData *)zoid->anim_data;
    return control && control->field_00F4 == 4 && control->field_00F8 == 0 &&
           zoid->action == 0 && zoid->jump_phase == 0 && !zoid->death_pending &&
           zoid_vs3(zoid)->flight_mode_170 == 0;
}

/* Nearby upward-facing floors only. Full terrain queries still serve jumps and wall sweeps. */
bool zdWalkableFloor_vs3(Vec3 point, f32 tolerance, u16 *selector, f32 *floor)
{
    if (!grdcCol || offShadow) return false;
    const u16 *table = sColPosTBL(&point);
    if (!table) return false;
    bool found = false;
    for (; *table != GROUND_POLYGON_NONE; ++table) {
        const u16 index = *table;
        if (index >= grdcPn) continue;
        const GroundPolygon &poly = grdcPolygon[index];
        if (poly.normal_index >= grdcNn || grdcNormal[poly.normal_index].y < 0.5f ||
            poly.material >= grdcMn || !(grdcMat[poly.material].bits[0] & 7) ||
            !sColPosPolygonON(&point, index))
            continue;
        const f32 y = sColGetPolyY(index, &point);
        const f32 distance = __builtin_fabsf(y - point.y);
        if (distance <= tolerance && (!found || distance < tolerance)) {
            *floor = y;
            *selector = index;
            tolerance = distance;
            found = true;
        }
    }
    return found;
}

f32 zdGetBasePoly_vs3(ZoidState *zoid, f32 *point)
{
    GroundMask *mask = 0;
    Vec3 *normal = 0;
    u16 selector;
    // VS III's zdPosY uses the body position, not the camera joint.
    f32 y = zdColPosY(zoid->position, &selector);
    if (zdWalkingQuadruped_vs3(zoid)) {
        Vec3 root = {zoid->position[0], zoid->position[1], zoid->position[2]};
        zdWalkableFloor_vs3(root, 1.75f, &selector, &y);
    }
    u16 original = selector;
    if (zoid->field_1AA8 <= y) {
        y = zoid->position[1];
        selector = GROUND_POLYGON_NONE;
    }
    if (selector != GROUND_POLYGON_NONE) {
        mask = &grdcMat[grdcPolygon[selector].material];
        if (zoid->ai_active == 0) {
            if (mask->bits[0] & 4) {
                zoid->field_1E74 = 1;
                if (!zoid->death_started) zoid->death_started = 1;
            }
        } else if (mask->bits[0] & 6) zoid->field_1E78++;
        else zoid->field_1E78 = 0;
        if (mask->bits[2] & 2) zoid->field_1E7C = 1;
        normal = &grdcNormal[grdcPolygon[selector].normal_index];
    }
    zoid->ground_material = mask;
    zoid->ground_polygon = selector;
    zoid_vs3(zoid)->ground_object_1eb8 = (s16)original;
    zoid->ground_normal = (f32 *)normal;
    zdGetDeadPoly_vs3(zoid, point);
    return y;
}
#endif

#pragma push
#pragma dont_inline off

#ifdef ZOIDS_PORT64
extern char *getenv(const char *name);
extern long strtol(const char *text, char **end, int base);
extern double strtod(const char *text, char **end);
extern "C" int port_zoid_pose_default_motion(int *animation, float *frame);
extern "C" void port_scene_motion_tick(void)
{
    static s32 checked;
    static s32 enabled;
    static s32 animation;
    static s32 hold_frame;
    static s32 applied;
    static f32 frame;
    static s32 logged;
    ZoidState *zoids = (ZoidState *)Zoid;
    if (!port_menu_scene_active()) return;
    if (!checked) {
        const char *env = getenv("ZOIDS_SCENE_MOTION");
        int default_animation;
        float default_frame;
        checked = 1;
        if (env && *env) {
            char *end;
            long value = strtol(env, &end, 10);
            if (end != env && value >= 0 && value <= 0x65 &&
                (*end == '\0' || (*end == ',' && end[1] != '\0'))) {
                animation = (s32)value;
                if (*end == ',') {
                    char *frame_end;
                    frame = (f32)strtod(end + 1, &frame_end);
                    if (frame_end == end + 1 || *frame_end != '\0') {
                        OSReport("scene motion invalid env %s\n", env);
                        return;
                    }
                    hold_frame = 1;
                }
                enabled = 1;
            } else {
                OSReport("scene motion invalid env %s\n", env);
            }
        } else if (port_zoid_pose_default_motion(&default_animation, &default_frame)) {
            animation = default_animation;
            frame = default_frame;
            hold_frame = 1;
            enabled = 1;
        }
    }
    if (!logged) {
        ModelAnimationTable *table = zoids[0].animations;
        s32 valid = 0;
        s32 i;
        if (table && table->models && table->models[0] && table->models[0]->joint_animations) {
            for (i = 0; i < 64; ++i)
                if (table->models[0]->joint_animations[i]) ++valid;
            OSReport("scene anim count %d (valid indices 0..63:", valid);
            for (i = 0; i < 64; ++i)
                if (table->models[0]->joint_animations[i]) OSReport(" %d", i);
            OSReport(")\n");
        } else {
            OSReport("scene anim count unavailable (no animation table)\n");
        }
        logged = 1;
    }
    if (!enabled) return;
    ZoidState *zoid = &zoids[0];
    ModelAnimationTable *table = zoid->animations;
    if (!table || !table->models || !table->models[0] ||
        !table->models[0]->joint_animations ||
        !table->models[0]->joint_animations[animation]) {
        OSReport("scene motion invalid index %d; ignored\n", animation);
        enabled = 0;
        return;
    }
    if (!applied || zoid->current_animation != animation) {
        ZoidSetAnim(zoid, animation);
        if (!applied)
            OSReport("scene motion %d end %.3f\n", animation, zoid->animation_end_frame);
        applied = 1;
    }
    if (hold_frame && zoid->joint) {
        if (zoid->aobj) HSD_AObjSetCurrentFrame(zoid->aobj, frame);
        HSD_JObjReqAnimAll(zoid->joint, frame);
    }
}
#endif
#pragma pop

#include "missile.h"
void ftSmoke(ZoidState *zoid, FootJoint *foot, s32 frame)
{
    HSD_JObj *joint;
    u32 flags;

    if (zoid == (void *)0) {
        return;
    }
    if (foot == (void *)0) {
        return;
    }
    joint = foot->joint;
    if (joint == (void *)0) {
        return;
    }
    flags = foot->flags;
    if ((flags & FOOT_FLAG_CONTACT) && !(flags & FOOT_FLAG_PREVIOUS_CONTACT) && frame > 3) {
        if (port_footstep_mode() == FOOTSTEP_NATIVE)
            sEffectSet(56, 1, 0, joint, 0);
        /* Same touchdown the game just puffed: hand the port a footstep event
           (foot joint world position plus the Zoid's horizontal velocity). */
        zoid_footstep_push(foot, zoid->displacement);
    }
    if (flags & FOOT_FLAG_CONTACT) {
        flags |= FOOT_FLAG_PREVIOUS_CONTACT;
    } else {
        flags &= ~FOOT_FLAG_PREVIOUS_CONTACT;
    }
    foot->flags = flags;
}

#define Zoid ((ZoidState *)Zoid)
#ifdef ZOIDS_PORT64
void shadowSetZoidObjects_vs3(void *shadow, s32 index)
{
    ZoidShadowLo(shadow, &Zoid[index]);
    for (s32 i = 0; i < 16; ++i) {
        if (i != index && Zoid[index].joint != 0 && Zoid[index].distances[i] <= 100.0f)
            ZoidShadowLo(shadow, &Zoid[i]);
    }
}
#endif
#undef Zoid
#define Zoid ((ZoidState *)Zoid)

#ifdef ZOIDS_PORT64

s32 zdAI_WeaponMountReady_vs3(s32 index)
{
    if (index < 0 || index >= 16)
        return 0;
    const ZoidState &zoid = Zoid[index];
    if (!zoid.joint || !zdWeaponMountReady_vs3(&zoid))
        return 0;

    /* The mount can reach state 2 before its weapons finish deploying. */
    const WeaponMount &mount = zoid.weapon_mounts[zoid.weapon_mount];
    bool ready = false;
    for (const WeaponMountEntry &entry : mount.entries) {
        if (!entry.active || entry.slot < 0 || entry.slot >= 30)
            continue;
        const s32 animation = sWeaponGetAnim(zoid.weapon_slots[entry.slot].weapon);
        if (animation < 0)
            continue;
        if (animation != 1 && animation != 2)
            return 0;
        ready = true;
    }
    return ready;
}

#endif
#undef Zoid
#ifdef PORT_GAME_API
extern int weapon_rt_replace_battle_part(void *zoid, int physical_slot, int part);
extern void port_log(const char *fmt, ...);

int zoid_rt_apply_battle_loadout(int type, int field, int value)
{
    ZoidState *zoids = (ZoidState *)Zoid;
    int applied = 0;
    for (int i = 0; i < PORT_DBG_MAX_ZOIDS; ++i) {
        ZoidState *z = &zoids[i];
        if (!z->joint || z->type != type)
            continue;
        if (field == PORT_GAME_LOADOUT_COLOR) {
            int ok = ZoidColor(z, value, 0);
            port_log("mods: %s loadout fighter %d Zoid %d color = %d%s\n",
                     ok ? "applied" : "rejected", i, type, value, ok ? "" : " (color unavailable)");
            applied |= ok;
        } else {
            // Slots use the same garage-to-physical mount map as the menu loadout.
            int mount = Tea_zoiddat[type].mount[field];
            int ok = weapon_rt_replace_battle_part(z, mount, value);
            port_log("mods: %s loadout fighter %d Zoid %d slot%d = part %d%s\n",
                     ok ? "applied" : "rejected", i, type, field, value,
                     ok ? "" : " (weapon or mount unavailable)");
            applied |= ok;
        }
    }
    return applied;
}

int zoid_rt_apply_battle_stat(int type, int field, int value)
{
    ZoidState *zoids = (ZoidState *)Zoid;
    int applied = 0;
    static const char *const names[PORT_GAME_STAT_COUNT] = {
        "health", "energy", "armor", "speed", "turn", "radar_range", "search_range"
    };
    if (field < 0 || field >= PORT_GAME_STAT_COUNT)
        return 0;
    for (int i = 0; i < PORT_DBG_MAX_ZOIDS; ++i) {
        ZoidState *z = &zoids[i];
        if (!z->joint || z->type != type)
            continue;
        switch (field) {
        case PORT_GAME_STAT_HEALTH:
            z->health = value;
            z->max_health = value;
            *(s32 *)((u8 *)z + ZS_0148) = value;
            zdCalcCoDmg(z);
            break;
        case PORT_GAME_STAT_ENERGY:
            z->option_energy = (s16)value;
            z->option_energy_max = (s16)value;
            break;
        case PORT_GAME_STAT_ARMOR:
            z->armor = value;
            break;
        case PORT_GAME_STAT_SPEED:
            z->field_1F04 = value;
            if (z->anim_data != 0)
                z->speed_bonus = value - *(s32 *)((u8 *)z->anim_data + 0xBC);
            break;
        case PORT_GAME_STAT_TURN:
            z->field_20EC = value;
            if (z->anim_data != 0)
                z->turn_bonus = value - *(s32 *)((u8 *)z->anim_data + 0xC4);
            break;
        case PORT_GAME_STAT_RADAR_RANGE:
            z->field_1EF8 = (f32)value;
            break;
        case PORT_GAME_STAT_SEARCH_RANGE:
            z->search_range = (f32)value;
            break;
        default:
            continue;
        }
        port_log("mods: applied stat fighter %d Zoid %d %s = %d\n", i, type, names[field], value);
        applied = 1;
    }
    return applied;
}
#endif
#pragma force_active on
ModelArchive *sdTest;
u32 dbgZoidColi;
u32 sZoidEx;
s32 sZoidHG;
ModelArchive *steFile;
void *steMobj;
s32 csrDispON;
ModelArchive *csrFile;
s32 csrNum = -1;
#pragma explicit_zero_data on
static u8 gap_802F14F4[4] = { 0x00, 0x00, 0x00, 0x00 };
#pragma explicit_zero_data off
CamTmpV2 *camTmp = (CamTmpV2 *)&sCamera;
u32 sCamNS2 = 0x00000001;
#if defined(ENABLE_DEBUG_MENU) || defined(PORT_GAME_API)
int zoid_rt_preview_is_active(int side)
{
    const ZoidState *z;
    if (side < 0 || side > 1)
        return 0;
    z = &((const ZoidState *)Zoid)[side];
    return (z->joint != 0 && z->archive != 0) ? 1 : 0;
}

int zoid_rt_preview_type(int side)
{
    const ZoidState *z;
    if (!zoid_rt_preview_is_active(side))
        return -1;
    z = &((const ZoidState *)Zoid)[side];
    return (int)z->type;
}

int zoid_rt_preview_has_mount_joint(int side, int mount)
{
    const ZoidState *z;
    if (!zoid_rt_preview_is_active(side) || mount < 0 || mount >= 28)
        return 0;
    z = &((const ZoidState *)Zoid)[side];
    return (z->weapon_slots[mount].joint != 0) ? 1 : 0;
}

int zoid_rt_preview_reload_zoid(int side, int zoid_id, int color)
{
    ZoidState *z;
    char path[120];
    int max_zoids = PORT_IS_VS3 ? 300 : 151;
    int exists = 0;

    if (!zoid_rt_preview_is_active(side))
        return 0;
    if (zoid_id < 0 || zoid_id >= max_zoids)
        return 0;
    if ((unsigned char)Tea_zoiddat[zoid_id].model_name[0] < 0x20 ||
        (unsigned char)Tea_zoiddat[zoid_id].model_name[0] > 0x7E)
        return 0;

    sprintf(path, "zoid/%s.dat", Tea_zoiddat[zoid_id].model_name);
    if (fexistU(path, 0) != 0)
        exists = 1;
    if (!exists) {
        sprintf(path, "zoid/HG/%s.dat", Tea_zoiddat[zoid_id].model_name);
        if (fexistU(path, 0) != 0)
            exists = 1;
    }
    if (!exists && PORT_IS_VS3) {
        sprintf(path, "zoid/low/%s.dat", Tea_zoiddat[zoid_id].model_name);
        if (fexistU(path, 0) != 0)
            exists = 1;
    }
    if (!exists)
        return 0;

    if (color < 0)
        color = 0;
    if (color > 15)
        color = 15;

    z = &((ZoidState *)Zoid)[side];
    ZoidWeaponPurge(z);
    ZoidPurge(z);
    ZoidInitC(z, zoid_id, color);
    if (z->joint == 0)
        return 0;
    return 1;
}

void zoid_rt_preview_apply_color(int side, int color)
{
    ZoidState *z;
    if (!zoid_rt_preview_is_active(side))
        return;
    if (color < 0)
        color = 0;
    if (color > 15)
        color = 15;
    z = &((ZoidState *)Zoid)[side];
    ZoidColor(z, color, 0);
}

void zoid_rt_preview_remount_weapons(int side, const int parts[10],
                                     const int mounts[10], const int colors[10],
                                     int option_part)
{
    ZoidState *z;
    int i;

    if (!zoid_rt_preview_is_active(side))
        return;
    z = &((ZoidState *)Zoid)[side];
    ZoidWeaponPurge(z);

    if (parts && mounts) {
        for (i = 0; i < 10; i++) {
            int part = parts[i];
            int mount = mounts[i];
            char mdl[16];
            char path[64];

            if (part <= 0 || part >= 450 || mount < 0 || mount >= 28)
                continue;
            if (z->weapon_slots[mount].joint == 0)
                continue;
            if (part_rt_copy_model(part, mdl, (int)sizeof(mdl)) <= 0)
                continue;
            sprintf(path, "weapon/%s.dat", mdl);
            if (fexistU(path, 0) == 0)
                continue;
            sWeaponMount(part, z, mount, i);
            if (colors && colors[i] > 0) {
                s32 widx = z->weapon_slots[mount].weapon;
                if (widx >= 0 && widx < 100)
                    sWeaponColor(widx, colors[i], 0);
            }
        }
    }

    if (option_part > 0 && option_part < 450) {
        zdLoadOption(z, option_part);
    }
}

void zoid_rt_get_position_by_index(int zoid_idx, float out_pos[3])
{
    const ZoidState *z;
    if (!out_pos)
        return;
    out_pos[0] = out_pos[1] = out_pos[2] = 0.0f;
    if (zoid_idx < 0 || zoid_idx >= 16)
        return;
    z = &((const ZoidState *)Zoid)[zoid_idx];
    if (z->joint != 0) {
        out_pos[0] = z->position[0];
        out_pos[1] = z->position[1];
        out_pos[2] = z->position[2];
    }
}

void zoid_rt_add_hd_shadow_objects(void *shadow, int center_idx, float max_dist, int include_weapons)
{
    ZoidState *zoids = (ZoidState *)Zoid;
    ZoidState *center;
    f32 max_d2 = max_dist * max_dist;
    s32 i;
    if (!shadow || center_idx < 0 || center_idx >= 16)
        return;
    center = &zoids[center_idx];
    if (center->joint != 0) {
        HSD_ShadowAddObject((HSD_Shadow *)shadow, center->joint);
        if (include_weapons)
            weapon_rt_add_hd_shadow_objects(shadow, (const void *)center);
    }
    for (i = 0; i < 16; i++) {
        ZoidState *z = &zoids[i];
        f32 dx, dz;
        if (i == center_idx || z->joint == 0)
            continue;
        if (center->joint != 0) {
            dx = z->position[0] - center->position[0];
            dz = z->position[2] - center->position[2];
            if (dx * dx + dz * dz > max_d2)
                continue;
        }
        HSD_ShadowAddObject((HSD_Shadow *)shadow, z->joint);
        if (include_weapons)
            weapon_rt_add_hd_shadow_objects(shadow, (const void *)z);
    }
}
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
void zoid_rt_disp_csm_casters(const float clip[4][4])
{
    const ZoidState *zoids = (const ZoidState *)Zoid;
    /* Conservative world-space padding for large bodies, extended poses and
       weapons mounted under the root. Project the radius onto each clip axis. */
    const float radius = 32.0f;
    float pad[3];
    for (int axis = 0; axis < 3; ++axis) {
        const float *r = clip[axis];
        pad[axis] = radius * __builtin_sqrtf(r[0]*r[0] + r[1]*r[1] + r[2]*r[2]);
    }
    PORT_ZOID_KIND_BEGIN();
    for (int i = 0; i < 16; ++i) {
        /* Like the HD caster list, use the posed root, not ZoidAllDisp's
           gameplay/cursor/LOD wrapper. Include opaque and alpha-cutout joints. */
        const ZoidState *z = &zoids[i];
        if (!z->joint)
            continue;
        int outside = 0;
        for (int axis = 0; axis < 3; ++axis) {
            const float *r = clip[axis];
            const float center = r[0]*z->position[0] + r[1]*z->position[1] + r[2]*z->position[2] + r[3];
            /* Axis 2 is depth: shadow casters in front of the light near plane
               (clip z < 0) are pancaked to depth 0 by depth clamp, so only the
               far side culls them. */
            if ((axis != 2 && center < -1.0f - pad[axis]) || center > 1.0f + pad[axis]) {
                outside = 1;
                break;
            }
        }
        if (!outside)
            HSD_JObjDispAll(z->joint, 0, 1 | 4, 0);
    }
    PORT_ZOID_KIND_END();
}
#endif
#endif
#pragma force_active off
}
