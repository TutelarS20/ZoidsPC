#ifdef ZOIDS_PORT64
/* port64: each module's alloc_data was a separate static in the original (aobj.c, fobj.c, id.c) */
#define alloc_data aobj_alloc_data
#endif
#include "aobj.h"

extern struct HSD_ObjAllocData alloc_data;
extern void HSD_ObjAllocInit(struct HSD_ObjAllocData *data, u32 size, u32 alignment);

void HSD_AObjInitAllocData(void)
{
    HSD_ObjAllocInit(&alloc_data, sizeof(HSD_AObj), 4);
}
