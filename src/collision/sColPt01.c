#include "ground_collision.h"
#ifdef ZOIDS_PORT64
#include "../../port/src/port_game.h"
extern f32 sColPt01n_vs3(Vec3 *start, Vec3 *end, u16 *indices,
                         GroundMask *mask, u16 *polygon);

static f32 sColPt01_vs3(Vec3 *start, Vec3 *end, u16 *indices, GroundMask *mask)
{
    GroundMask mask_copy = *mask;
    return sColPt01n_vs3(start, end, indices, &mask_copy, 0);
}
#endif

f32 sColPt01(Vec3 *start, Vec3 *end, u16 *indices, GroundMask *mask)
{
    GroundMask mask_copy;
    GroundPolygon *polygon;
    f32 result;

#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3)
        return sColPt01_vs3(start, end, indices, mask);
#endif
    if (indices == (void *)0)
        return 10000.0f;
    while (*indices != 0xFFFF) {
        polygon = &grdcPolygon[*indices];
        mask_copy = *mask;
        result = sColPt00(start, end, polygon, &mask_copy);
        if (10000.0f != result)
            return result;
        indices++;
    }
    return 10000.0f;
}
