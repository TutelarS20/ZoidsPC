#ifdef ZOIDS_PORT64
/* port64: each module's alloc_data was a separate static in the original (aobj.c, fobj.c, id.c) */
#define alloc_data fobj_alloc_data
#endif
#include "fobj.h"

extern struct HSD_ObjAllocData alloc_data;
extern void HSD_ObjFree(struct HSD_ObjAllocData *data, void *object);

void HSD_FObjFree(HSD_FObj *function)
{
    HSD_ObjFree(&alloc_data, function);
}
