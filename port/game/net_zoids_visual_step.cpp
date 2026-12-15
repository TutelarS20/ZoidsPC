extern "C" {
#include "../../src/game/main_unit_internal.h"
#include "net_zoids_vfx.h"

extern void HSD_JObjReqAnimAll(HSD_JObj *joint, float frame);
extern void HSD_JObjAnimAll(HSD_JObj *joint);

static int sampling_pose;

int zb_sampling_pose(void) { return sampling_pose; }

void zb_sample_pose_animation(HSD_JObj *joint, float frame)
{
    sampling_pose = 1;
    HSD_JObjReqAnimAll(joint, frame);
    HSD_JObjAnimAll(joint);
    sampling_pose = 0;
}

void zb_update_effects(void)
{
    // Move native effect roots and trails before sampling their emitters.
    sLsrMove();
    sEffectAnimAll();
    psInterpretParticles(0);
    psExecGenerator(0);
}

int zb_replay_dust(const float position[3])
{
    // World dust must not inherit an animated joint's scale or orientation.
    return zb_replay_point_effect(ZB_FX_FOOTSTEP, position);
}
}
