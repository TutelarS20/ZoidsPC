#include "ground_collision.h"
extern u32 *grdcD2TBL;
extern u16 *grdcH2TBL;
u16 *sColPosTBL(Vec3 *point)
{
    s32 index;

    index = sColPos(point);
    if (index >= grdcDivX * grdcDivZ) {
        return 0;
    }
#if defined(__SIZEOF_POINTER__) && __SIZEOF_POINTER__ == 8
    /* port64: a NaN x makes sColPos return 0x80000000 + row * grdcDivX. The GameCube
       computed the table address in 32 bits, where index * 4 wraps back into the table
       (column 0 of that row); here it would read 8 GB below it. */
    if (index < 0)
        index = (s32)((u32)index & 0x3FFFFFFF);
    if (index >= grdcDivX * grdcDivZ)
        return 0;
    /* see sColPrologue */
    return grdcD2TBL[index] != 0 ? grdcH2TBL + (grdcD2TBL[index] - 1) : 0;
#else
    return (u16 *)grdcD2TBL[index];
#endif
}
