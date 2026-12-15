/* Initialized game variables that the decomp sources only declare extern: its hybrid
   build takes them from the original executable's .data/.sdata. Values from zoidR.elf
   (port/tools/dump_data.py). Compiled with the game's headers (part of zoids_game). */
#include "types.h"
#include "object.h"
#include "gx_tev.h"

extern void ObjInfoInit(void);
extern u8 mgI[];

f32 HSD_AudioOutPutGain = 1.0f;
char *MC_FILENAME_MSG = "ZOIDSVS2.TEA"; /* memory card file name */
s16 MemCardKeepBlock = 10;
s16 TEA_BGMMAXNUM = 0x30;
s16 TEA_SEVOL = 0x7F;
s16 TEA_VOICEVOL = 0x7F;
s16 TEA_BGMVOL = 0x7F;
s16 TEA_BGMNO = -1;
s32 TXT_Menu_size = 0x3CEE; /* menu text's length; the port sets it to the loaded file's length */
GXColor gxWhite = { 0xFF, 0xFF, 0xFF, 0xFF };
GXColor gxBack = { 0x00, 0x00, 0x00, 0x00 };
HSD_ClassInfo hsdObj = { { ObjInfoInit } }; /* filled in by ObjInfoInit */
void *mgP = mgI;
s32 scale_width = 640;
s32 scale_height = 480;
s32 strConfAll = 0x9D;
s32 strConfNextAll = 0x1518;
f32 strConfUp = 0.075f;
s32 usrHeap = -1;

/* sound effect id table; sized for Zoids VS III's 357-entry table (0x594 bytes).
   Only the first 322 entries are initialized here; BL never reads past 321. */
s32 SE_TableList[357] = {
    -1, 320, 321, 322, 323, 324, 325, 326, 327, 328, 329, 330,
    331, 332, 333, 334, 335, 336, 337, 338, 339, 340, 341, 342,
    343, 344, 345, 346, 347, 348, 349, 350, 351, 352, 353, 354,
    355, 356, 357, 358, 359, 360, 361, 362, 363, 364, 365, 366,
    367, 368, 369, 370, 371, 372, 373, 374, 375, 376, 377, 378,
    379, 380, 381, 382, 383, 384, 385, 386, 387, 388, 389, 390,
    391, 392, 393, 394, 395, 396, 397, 398, 399, 400, 401, 402,
    403, 404, 405, 406, 407, 408, 409, 410, 411, 412, 413, 414,
    415, 416, 417, 418, 419, 420, 421, 422, 423, 424, 425, 426,
    427, 428, 429, 430, 431, 432, 433, 434, 435, 436, 437, 438,
    439, 440, 441, 442, 443, 444, 445, 446, 447, 448, 449, 450,
    451, 452, 453, 454, 455, 456, 457, 458, 459, 460, 461, 462,
    463, 464, 465, 466, 467, 468, 469, 470, 471, 472, 473, 474,
    475, 476, 477, 478, 479, 480, 481, 482, 483, 484, 485, 486,
    487, 488, 489, 490, 491, 492, 493, 494, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, 495, 496, 497, 498, 499, 500, 501, 502,
    503, 504, 505, 506, 507, 508, 509, 510, 511, 512, 513, 514,
    515, 516, 517, 518, 519, 520, 521, 522, 523, 524, 525, 526,
    527, 528, 529, 530, 531, 532, 533, 534, 535, 536, 537, 538,
    539, 540, 541, 542, 543, 544, 545, 546, 547, 548, -1, 319,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1
};

/* sizeof(HSD_Archive) for game files that allocate one without including archive.h */
#include "archive.h"
u32 port_hsd_archive_size(void) { return sizeof(HSD_Archive); }

#include "class.h"
_Static_assert(__builtin_offsetof(HSD_ClassInfo, release) == HSD_CLASSINFO_RELEASE_OFS, "HSD_CLASSINFO_RELEASE_OFS");
#include "model_archive.h"
#include "objalloc.h"
_Static_assert(__builtin_offsetof(ModelArchive, models) == MODELARCHIVE_MODELS_OFS, "MODELARCHIVE_MODELS_OFS");

/* object pools that were separate statics named alloc_data in aobj.c, fobj.c and id.c; the
   split files reach them as aobj_/fobj_/id_alloc_data (one shared symbol broke the pool sizes) */
HSD_ObjAllocData aobj_alloc_data;
HSD_ObjAllocData fobj_alloc_data;
HSD_ObjAllocData id_alloc_data;
