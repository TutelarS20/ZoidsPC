#include "zoid3.h"

typedef struct CameraState3 {
    u8 pad_000[0x1C8];
    HSD_JObj *field_1C0;
    ZoidState *zoid;
    s32 target_index;
    u8 zp_gap_end[0x4];
} CameraState3;

void sCameraTargetZoid(CameraState3 *camera, ZoidState *zoid)
{
    HSD_JObj *joint;
    if (camera != (void *)0 && zoid != (void *)0) {
        camera->zoid = zoid;
        joint = 0;
        camera->target_index = *((u8 *)zoid + ZS_1D88);
        zoid->camera = camera;
        if (*(HSD_JObj **)((u8 *)zoid + ZS_045C) != 0)
            joint = *(HSD_JObj **)((u8 *)zoid + ZS_045C);
        else if (*(HSD_JObj **)((u8 *)zoid + ZS_04F8) != 0)
            joint = *(HSD_JObj **)((u8 *)zoid + ZS_04F8);
        else if (*(HSD_JObj **)((u8 *)zoid + ZS_0594) != 0)
            joint = *(HSD_JObj **)((u8 *)zoid + ZS_0594);
        else if (*(HSD_JObj **)((u8 *)zoid + ZS_06CC) != 0)
            joint = *(HSD_JObj **)((u8 *)zoid + ZS_06CC);
        else if (*(HSD_JObj **)((u8 *)zoid + ZS_0768) != 0)
            joint = *(HSD_JObj **)((u8 *)zoid + ZS_0768);
        camera->field_1C0 = joint;
    }
}
