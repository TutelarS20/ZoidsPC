#ifndef PORT64_HSD_SETS_H
#define PORT64_HSD_SETS_H

/* Scene-level descriptor pairs of HSD archives ("scene_data"). The decomp types
   ModelAnimationTable.camera / .fog as HSD_CObjDesc ** / HSD_FogDesc ** because the game
   only reads their first word (*camera, *fog); in the data each points to one of these
   {descriptor, animations} pairs. Used by the data extractor's schema
   (port/tools/gen_hsd_schema.py), not by the game. */

#include "cobj.h"
#include "fog.h"
#include "aobj.h"

typedef struct HSD_CameraSet {
    union HSD_CObjDesc *desc;
    struct HSD_CameraAnim **anims;
} HSD_CameraSet;

/* fog animation entry: 8 bytes in the data (epilogue/ending.dat), the game never loads it */
typedef struct HSD_FogAnim {
    HSD_AObjDesc *aobjdesc;
    HSD_AObjDesc *adj_aobjdesc;
} HSD_FogAnim;

typedef struct HSD_FogSet {
    HSD_FogDesc *desc;
    HSD_FogAnim **anims;
} HSD_FogSet;

#endif
