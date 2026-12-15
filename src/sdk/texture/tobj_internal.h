#ifndef ZOIDS_TOBJ_INTERNAL_H
#define ZOIDS_TOBJ_INTERNAL_H

/* Private to the TObj split: tobj.c registers this entry, tobj_tev.c defines it. */
#include "tobj.h"

void TObjMakeTExp(HSD_TObj *tobj, u32 lightmap, u32 lightmap_done, HSD_TExp **c,
                  HSD_TExp **a, HSD_TExp **list);

#endif
