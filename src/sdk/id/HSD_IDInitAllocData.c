#ifdef ZOIDS_PORT64
/* port64: each module's alloc_data was a separate static in the original (aobj.c, fobj.c, id.c) */
#define alloc_data id_alloc_data
#endif
/* Based on https://github.com/doldecomp/melee/blob/master/src/sysdolphin/baselib/id.c.
 */
#include "id.h"

void HSD_IDInitAllocData(void)
{
    HSD_ObjAllocInit(&alloc_data, sizeof(IDEntry), 4);
}
