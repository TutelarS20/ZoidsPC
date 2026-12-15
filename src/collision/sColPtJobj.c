#include "ground_collision.h"
#include "joint.h"

f32 sColPtJobj(HSD_JObj *a, HSD_JObj *b, GroundMask *mask)
{
    if (a == 0)
        return GROUND_NO_HIT;
    if (b == 0)
        return GROUND_NO_HIT;
    Vec3 start = {a->matrix[0][3], a->matrix[1][3], a->matrix[2][3]};
    Vec3 end = {b->matrix[0][3], b->matrix[1][3], b->matrix[2][3]};
    GroundMask mask_copy = *mask;
    return sColPt(&start, &end, &mask_copy);
}
