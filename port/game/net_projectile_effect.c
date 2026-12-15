#include "missile.h"
#include "net_zoids_vfx.h"

/* Position-only events use the identity basis in ZLZB v10. Let the original
   effect author control their scale and orientation instead of forcing SRT. */
int zb_effect_has_point_basis(const float matrix[3][4])
{
    for (int row = 0; row < 3; ++row)
        for (int col = 0; col < 3; ++col)
            if (matrix[row][col] != (float)(row == col)) return 0;
    return 1;
}

void zb_seed_projectile_effect(Effect *effect, const float previous[3])
{
    const unsigned history_count = sizeof effect->history / sizeof *effect->history;
    const unsigned joint_count = sizeof effect->joints / sizeof *effect->joints;
    for (unsigned axis = 0; axis < 3; ++axis) {
        for (unsigned i = 0; i < history_count; ++i)
            effect->history[i][axis] = previous[axis];
        for (unsigned i = 0; i < joint_count; ++i)
            effect->joints[i].position[axis] = previous[axis];
    }
}
