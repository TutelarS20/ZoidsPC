#ifndef PORT64_STATIC_DESC_H
#define PORT64_STATIC_DESC_H

/* Typed stand-ins for HSD descriptors that the decomp keeps as u32 blobs (static data in
   ttl_main.cpp, camera.cpp, s_font_unit.cpp). The blobs hold 32-bit pointers, so on the
   64-bit port they are replaced by these structs, which have the same fields and field
   order as HSD_WObjDesc / HSD_LightDesc / HSD_CameraDescPerspective (include/wobj.h,
   lobj.h, cobj.h) and so the same native layout. Separate names keep them from clashing
   with the local typedefs of the files that use them. */

#include "types.h"

typedef struct P64WObjDesc {
    const char *class_name;
    f32 position[3];
    void *render_description;
} P64WObjDesc;

typedef struct P64LightDesc {
    const char *class_name;
    void *next;
    u16 flags, attnflags;
    u8 color[4];
    P64WObjDesc *position, *interest;
    void *u; /* shininess / point / spot / attn descriptor */
} P64LightDesc;

typedef struct P64CameraDescPerspective {
    const char *class_name;
    u16 flags;
    u16 projection_type;
    s16 viewport[4];  /* xmin, xmax, ymin, ymax */
    u16 scissor[4];   /* left, right, top, bottom */
    P64WObjDesc *eyepos;
    P64WObjDesc *interest;
    f32 roll;
    f32 *up_vector;
    f32 nnear;
    f32 ffar;
    f32 fov;
    f32 aspect;
    f32 pad_frustum[2]; /* HSD_CObjDesc is a union; its frustum member is 8 bytes longer */
} P64CameraDescPerspective;

/* offset of ModelArchive.models (include/model_archive.h), read raw by a few game files */
#ifdef ZOIDS_PORT64
#define MODELARCHIVE_MODELS_OFS 0x58
#else
#define MODELARCHIVE_MODELS_OFS 0x3C
#endif

/* offset of HSD_ClassInfo.release (include/class.h): game files that call class methods
   through local copies of the class info pad up to it (checked in port/game/game_data.c) */
#ifdef ZOIDS_PORT64
#define HSD_CLASSINFO_RELEASE_OFS 0x58
#else
#define HSD_CLASSINFO_RELEASE_OFS 0x30
#endif

#endif
