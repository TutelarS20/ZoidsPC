#ifdef ZOIDS_PORT64
/* port64: each module's alloc_data was a separate static in the original (aobj.c, fobj.c, id.c) */
#define alloc_data aobj_alloc_data
#endif
#include "aobj.h"

extern struct HSD_ObjAllocData alloc_data;
extern void HSD_ObjFree(struct HSD_ObjAllocData *data, void *object);

void HSD_AObjFree(HSD_AObj *animation)
{
    if (animation != 0) {
        HSD_ObjFree(&alloc_data, animation);
    }
}
