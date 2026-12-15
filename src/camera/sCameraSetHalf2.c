#include "zoid3.h"
#include "cobj.h"

typedef struct CameraState3 {
    s32 mode;
    s32 half;
    struct HSD_LObj *lights;
    struct HSD_Shadow *shadow;
    u8 reserved_010[0x1C];
    f32 focus_distance;
    s32 mount_index;
    s32 mount_timer;
    u8 reserved_038[0x14];
    s8 mount_blocked[0x14];
    s8 mount_hidden[0x14];
    Vec3 mount_positions[0x14];
    s32 mount_times[0x14];
    u8 reserved_1B4[8];
    s32 field_1BC;
    struct HSD_JObj *field_170;
    struct ZoidState *zoid;
    s32 target_index;
    u8 reserved_1CC[0x18];
    s32 field_1E4;
    u8 reserved_1E8[0xC];
    struct Vec3 relative_origin;
    struct Vec3 focus;
    struct Vec3 field_208;
    struct Vec3 eye;
    struct Vec3 interest;
    struct Vec3 saved_eye;
    struct Vec3 saved_interest;
    struct HSD_CObj *cobj;
    struct Vec3 direction;
    f32 planar[2];
    f32 planar_length;
    f32 yaw;
    f32 projection[7];
    f32 viewport[6];
    f32 view[3][4];
    f32 inverse_view[3][4];
    u8 reserved_2F8[4];
    f32 fov;
    struct HSD_JObj *field_300;
    f32 zoid_distance[0x10];
    u8 reserved_344[0x240];
    s32 range_index;
    s32 target_marker_count;
    s32 range_timer;
    u8 zp_gap_end[0x4];
} CameraState3;

extern HSD_CameraDescPerspective cameraNormal;
extern s32 sCamNN;
extern s32 sCamNS;
extern void sCameraReset(CameraState3 *camera);

void sCameraSetHalf2(CameraState3 *camera, s32 first)
{
    Scissor firstScissor = {0, 640, 0, 240};
    Scissor secondScissor = {0, 640, 240, 480};
    HSD_RectS16 firstViewport = {0, 640, 0, 240};
    HSD_RectS16 secondViewport = {0, 640, 240, 480};
    if (camera != (void *)0) {
        sCameraReset(camera);
        camera->cobj = HSD_CObjLoadDesc((HSD_CObjDesc *)&cameraNormal);
        HSD_CObjSetScissor(camera->cobj, first ? &firstScissor : &secondScissor);
        HSD_CObjSetViewport(camera->cobj, first ? &firstViewport : &secondViewport);
        HSD_CObjSetAspect(camera->cobj, 2.66F);
        camera->field_170 = 0;
        camera->zoid = 0;
        camera->mode = 2;
        sCamNN = 2;
        sCamNS = 0;
        camera->half = first ? 0 : 1;
    }
}
