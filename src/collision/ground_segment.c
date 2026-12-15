#include "ground_collision.h"

#pragma dont_inline on
/* port64: sColPt01 takes the mask by pointer (sColPt01.c); Metrowerks passed this by-value
   argument as a pointer to a copy */
#ifdef ZOIDS_PORT64
f32 sColPt01(Vec3 *start, Vec3 *end, u16 *indices, GroundMask *mask);
#define SCOLPT01_MASK(m) (m) /* sColPt01 copies the mask itself */
#else
f32 sColPt01(Vec3 *start, Vec3 *end, u16 *indices, GroundMask mask);
#define SCOLPT01_MASK(m) (*(m))
#endif

f32 sColPt(Vec3 *start, Vec3 *end, GroundMask *mask)
{
    u16 *start_indices = sColPosTBL(start);
    u16 *end_indices = sColPosTBL(end);
    f32 fraction = sColPt01(start, end, start_indices, SCOLPT01_MASK(mask));
    if (fraction != GROUND_NO_HIT)
        return fraction;
    if (start_indices == end_indices)
        return GROUND_NO_HIT;
    {
        return sColPt01(start, end, end_indices, SCOLPT01_MASK(mask));
    }
}




