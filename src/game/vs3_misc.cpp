#include "types.h"
#include "../../port/src/port_game.h"
extern "C" {
#include "model_archive.h"
#include "game_mode.h"
#include "zoid3.h"
#include "../zoid/zoid_vs3.h"
}
#include "../stage/s_grd_vs3.h"
#include "../collision/col_vs3.h"
extern "C" f32 atan2f(f32 y, f32 x);

extern "C" {
extern u8 IveSave[], IveSaveFlag[];
extern ModelArchive *dspBP;
extern u8 *sPad1;
extern void *mgP;
extern void *fogG;
extern struct { u8 pad[0x48]; u32 color; } HSD_VIData;
void sDispLoadPartsBP(void);
void sDispPurgePartsBP(void);
void HSD_VISetBlack(s32);
void HSD_SetZSortMode(s32, s32);
void gClear(void);
s32 jobjAnim(void *);
void sPadAll(void);
s32 sReadPre(void);
void waitV(s32);
HSD_JObj *GetChild(HSD_JObj *, s32, s32, s32, s32, s32);
void jobjCopyPos(HSD_JObj *, HSD_JObj *);
void jobjDispAll(HSD_JObj *);
void HSD_StartRender(s32);
void HSD_EndRender(void);
s32 HSD_CObjSetCurrent(void *);
void HSD_CObjEndCurrent(void);
void HSD_LObjSetCurrentAll(void *);
void HSD_LObjSetupInit(void *);
void HSD_VICopyXFB(s32);
void HSD_VISetXFBDrawDone(void);
void VIWaitForRetrace(void);
void angLimit(f32 *);
void sLinear1D(f32 *, f32, f32);
}

static void allRankDraw(s32 rank)
{
    HSD_JObj *root = dspBP->models[0];
    if (jobjAnim(root)) {
        SetAnimArc2(dspBP, 0, 1);
        jobjAnim(root);
    }
    if (!root) return;
    HSD_JObj *title = GetChild(root, 0, GameMode.game_type == 4 ? 11 : 12, -1, -1, -1);
    HSD_JObj *value = GetChild(root, 0, 9, 5 - rank, -1, -1);
    if (!title || !value) return;
    jobjCopyPos(title, value);
    HSD_StartRender(0);
    if (HSD_CObjSetCurrent(dspBP->camera)) {
        HSD_LObjSetCurrentAll(dspBP->lights);
        HSD_LObjSetupInit(dspBP->camera);
        jobjDispAll(title);
        jobjDispAll(value);
        HSD_CObjEndCurrent();
    }
    HSD_EndRender();
    HSD_VICopyXFB(0);
    HSD_VISetXFBDrawDone();
    VIWaitForRetrace();
}

extern "C" void showRankWithPump(s32 rank, void (*pump)(void))
{
    sDispLoadPartsBP();
    if (!dspBP) return;
    HSD_VIData.color = 0;
    HSD_VISetBlack(0);
    HSD_SetZSortMode(1, 1);
    gClear();
    SetAnimArc2(dspBP, 0, 0);
    jobjAnim(dspBP->models[0]);
    do {
        allRankDraw(rank);
        sPadAll();
        if (pump) pump();
    } while (!sPad1[0x5d]);
    while (sReadPre()) {
        sPadAll();
        if (pump) pump();
        waitV(3);
    }
    fogG = 0;
    HSD_VIData.color = 0;
    HSD_VISetBlack(0);
    HSD_SetZSortMode(1, 1);
    gClear();
    sDispPurgePartsBP();
}

extern "C" void allRank(void)
{
    s32 rank = (s8)IveSave[0x1c7e] / (GameMode.game_type == 4 ? 19 : 10);
    if (rank < 1) rank = 1;
    if (rank > 4) rank = 5;
    if (GameMode.game_type == 4 && (s8)IveSaveFlag[0x1c7e] < rank)
        IveSaveFlag[0x1c7e] = (u8)rank;
    showRankWithPump(rank, nullptr);
}

extern "C" s32 calcRank(s32 v)
{
    if (GameMode.game_type == 1) {
        if (v > 89) return 5;
        if (v > 79) return 4;
        if (v > 59) return 3;
        if (v > 39) return 2;
    } else {
        if (v > 79) return 5;
        if (v > 64) return 4;
        if (v > 49) return 3;
        if (v > 19) return 2;
    }
    return 1;
}

extern "C" void antiV3(ZoidState *zoid)
{
    ZoidVs3Ext *ext = zoid_vs3(zoid);
    // VS3: ZoidGround must populate this vector when it starts timer_1ccc.
    f32 *v = ext->anti_vector_1cc0;
    if (ext->timer_1ccc) {
        f32 length = sLenPoint3dR2_vs3((Vec3 *)v);
        if (v[1] <= length && length != 0.0f) {
            f32 angle = atan2f(v[0], v[2]);
            angLimit(&angle);
            sLinear1D(&zoid->heading, angle, 0.0872664600610733f);
        }
    }
}

extern s32 grdObjDeadRecord_vs3(s32 index, s32 type);

s32 grdObjDead_vs3(s32 id)
{
    s32 count = 0;
    for (s32 i = 0; i < 50; ++i)
        count += grdObjDeadRecord_vs3(i, id);
    return count;
}

struct Cam3 {
    u8 pad0[8];
    void *lights, *shadow;
    u8 pad1[0x1b8];
    ZoidState *zoid;
    u8 pad2[0x80];
    void *cobj;
};

extern "C" {
void camOnWin00_vs3(void *, void *);
}

void camOnDie_vs3(Cam3 *camera)
{
    if (!camera || !camera->cobj || !camera->zoid) return;
    ZoidState *zoid = camera->zoid;
    if (mgP) {
        s32 index = (s8)((u8 *)mgP)[0x3093];
        if (index >= 0 && index < 16) {
            // Port Zoid records use a fixed 0x2230-byte stride.
            ZoidState *candidate = (ZoidState *)((u8 *)Zoid + index * 0x2230);
            if (candidate->joint)
                zoid = candidate;
        }
    }
    camOnWin00_vs3(camera, zoid);
}

extern "C" {
extern u8 cameraNormal[];
extern s32 sCamNN;
void sCameraReset(void *);
void *HSD_CObjLoadDesc(void *);
void HSD_CObjSetScissor(void *, u16 *);
void HSD_CObjSetViewport(void *, s16 *);
void HSD_CObjSetAspect(void *, f32);
}

extern "C" void sCameraSetQuat(Cam3 *camera, s32 n)
{
    static u16 scissors[4][4] = {
        {0, 320, 0, 240}, {320, 640, 0, 240},
        {0, 320, 240, 480}, {320, 640, 240, 480}
    };
    static s16 viewports[4][4] = {
        {0, 320, 0, 240}, {320, 640, 0, 240},
        {0, 320, 240, 480}, {320, 640, 240, 480}
    };
    if (!camera) return;
    sCameraReset(camera);
    camera->cobj = HSD_CObjLoadDesc(cameraNormal);
    HSD_CObjSetScissor(camera->cobj, scissors[n]);
    HSD_CObjSetViewport(camera->cobj, viewports[n]);
    HSD_CObjSetAspect(camera->cobj, 1.33f);
    *(void **)((u8 *)&camera->zoid - sizeof(void *)) = 0;
    camera->zoid = 0;
    *(s32 *)camera->pad0 = 4;
    *(s32 *)(camera->pad0 + 4) = n;
    sCamNN = 4;
}

static u8 *fMsgHelp_vs3;
static s32 lenMsgHelp_vs3;
static s32 pgMsgHelp_vs3 = -1;
static ModelArchive *dspMsgHelp_vs3;
static ModelArchive *dspMsgHelpPage_vs3;
static char fileMsgHelp_vs3[256];

extern "C" {
void *sReadFileLenU(char *, s32, s32 *);
s32 fexist(char *);
s32 sprintf(char *, const char *, ...);
s32 strcmp(const char *, const char *);
char *strcpy(char *, const char *);
void free(void *);
void getLastMapInfo_vs3(s32 *mode, s32 *number);
}

void purgeMsgHelp_vs3(void);

static void loadMsgHelp_vs3(void)
{
    static const char *mapNames[] = { "B", "M", "D", "V", "F", "Q" };
    char path[260];
    s32 length;
    purgeMsgHelp_vs3();
    length = 0;
    s32 mode = -1, number = -1;
    getLastMapInfo_vs3(&mode, &number);
    if (mode < 0 || mode > 5 || number < 0 || PORT_IS_BL_CAMPAIGN)
        return;
    sprintf(path, "menu/map_info_dat/%s%03d.msg", mapNames[mode], number);
    if (fexist(path)) {
        fMsgHelp_vs3 = (u8 *)sReadFileLenU(path, 0, &length);
        if (fMsgHelp_vs3)
            lenMsgHelp_vs3 = (u32)length / 0x110;
        s32 hasText = 0;
        for (s32 p = 0; fMsgHelp_vs3 && p < lenMsgHelp_vs3; ++p) {
            if (fMsgHelp_vs3[p * 0x110 + 0x10] != 0) {
                hasText = 1;
                break;
            }
        }
        if (!hasText) {
            free(fMsgHelp_vs3);
            fMsgHelp_vs3 = 0;
            lenMsgHelp_vs3 = 0;
            return;
        }
        dspMsgHelp_vs3 = LoadArc2((char *)"disp/top_message.dat");
    }
}

s32 isMsgHelp_vs3(void)
{
    loadMsgHelp_vs3();
    return fMsgHelp_vs3 != 0;
}

s32 isMsgHelpPage_vs3(s32 page)
{
    char path[264];
    pgMsgHelp_vs3 = -1;
    if (!fMsgHelp_vs3 || page < 0 || page >= lenMsgHelp_vs3)
        return 0;
    if (fMsgHelp_vs3[page * 0x110] == 0) {
        if (dspMsgHelpPage_vs3)
            PurgeArc2(dspMsgHelpPage_vs3);
        dspMsgHelpPage_vs3 = 0;
        fileMsgHelp_vs3[0] = 0;
    } else {
        sprintf(path, "disp/%s", (char *)(fMsgHelp_vs3 + page * 0x110));
        if (strcmp(path, fileMsgHelp_vs3) != 0) {
            strcpy(fileMsgHelp_vs3, path);
            if (dspMsgHelpPage_vs3)
                PurgeArc2(dspMsgHelpPage_vs3);
            dspMsgHelpPage_vs3 = LoadArc2(path);
        }
    }
    pgMsgHelp_vs3 = page;
    return 1;
}

void clearMsgHelpPage_vs3(void)
{
    pgMsgHelp_vs3 = -1;
}

void getMsgHelpDisplayState_vs3(u8 **data, s32 *page,
                                ModelArchive **frame, ModelArchive **picture)
{
    if (data) *data = fMsgHelp_vs3;
    if (page) *page = pgMsgHelp_vs3;
    if (frame) *frame = dspMsgHelp_vs3;
    if (picture) *picture = dspMsgHelpPage_vs3;
}

void purgeMsgHelp_vs3(void)
{
    if (dspMsgHelp_vs3) {
        PurgeArc2(dspMsgHelp_vs3);
        dspMsgHelp_vs3 = 0;
    }
    if (dspMsgHelpPage_vs3) {
        PurgeArc2(dspMsgHelpPage_vs3);
        dspMsgHelpPage_vs3 = 0;
        fileMsgHelp_vs3[0] = 0;
    }
    if (fMsgHelp_vs3) {
        free(fMsgHelp_vs3);
        fMsgHelp_vs3 = 0;
    }
}
