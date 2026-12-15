#ifndef ZOIDS_S_FILE_UNIT_INTERNAL_H
#define ZOIDS_S_FILE_UNIT_INTERNAL_H

#pragma readonly_strings on
#pragma dont_inline on
#pragma bool off
#include "types.h"
#ifdef ZOIDS_PORT64
#include "../../port/src/port_game.h"
#include "../../port/include/port_host.h"
#endif

typedef struct MapInfo2 {
    u8 pad_0000[0x321C];
#ifdef ZOIDS_PORT64
    /* VS III extends the on-disk byte image; these are signed converted words. */
    u8 vs3_pad_321c[0x3248 - 0x321C];
    s32 vs3_high;
    s32 vs3_low;
    u8 vs3_tail[0x3300 - 0x3250];
#endif
} MapInfo2;
#ifdef ZOIDS_PORT64
static_assert(__builtin_offsetof(MapInfo2, vs3_high) == 0x3248, "VS III map high offset");
static_assert(__builtin_offsetof(MapInfo2, vs3_low) == 0x324C, "VS III map low offset");
static_assert(sizeof(MapInfo2) == 0x3300, "VS III map image size");
#endif
extern s32 strcmp(const char *a, const char *b);
extern char *strcpy(char *dst, const void *src);
extern u32 strlen(const char *s);
extern s32 sprintf(char *buf, const char *fmt, ...);
extern void OSReport(const char *fmt, ...);
extern void ZeroMemory(void *p, u32 size);
extern void MemCpy(void *src, void *dst, u32 size);
extern void *sReadFileLenU(char *name, s32 mode, s32 *length);
extern void *sReadFileU(char *name, s32 mode);
extern void free(void *p);
extern void *malloc2(u32 size);
extern void *mallocSys(u32 size);
#ifdef ZOIDS_PORT64
extern u32 port_hsd_archive_size(void); /* port/game/game_data.c */
#endif
extern void mgSearchEnemy(void *mg);
extern void debug11(void);
extern void dspLoadNow(void);
extern s32 DVDOpen(char *name, void *info);
extern s32 DVDClose(void *info);
extern s32 fReadO(void *file, void *mem, s32 len);
extern s32 fReadO2(void *file, void *mem, s32 len, s32 off);
typedef struct DVDFileInfo3 {
    u8 pad_00[0x34];
    s32 length;
    u8 pad_38[8];
} DVDFileInfo3;
extern s32 fexist(char *name);
extern s32 HSD_ArchiveParse(void *arc, void *data, u32 size);
typedef struct ImageDesc3 {
    void *image;
    u16 width;
    u16 height;
    s32 format;
} ImageDesc3;
typedef struct TObj3 {
    u8 pad_00[P64SZ(0x58, 0x68)];
    ImageDesc3 *imagedesc;
} TObj3;
extern void putErr(const char *msg);
extern TObj3 *searchTObj(void *jobj);
extern s32 calc_doltexture_size(s32 format, s32 w, s32 h);
extern s32 SetTex2(void *data, void *dest, s32 size);
typedef struct ModelAnimation {
    void *joint;
    void **joint_animations;
    void **material_animations;
    void **shape_animations;
} ModelAnimation;
typedef struct ModelAnimationTable {
    ModelAnimation **models;
    void **camera;
    void **lights;
    void **fog;
} ModelAnimationTable;
typedef struct ModelArchive {
    char name[0x20];
    void *model_data;
    ModelAnimationTable *animations;
    void *owned_data;
    void *camera;
    void *lights;
    void *fog;
    s32 model_count;
    void *models[1];
} ModelArchive;
extern void *sLoad(char *name, void **data);
extern void *LoadArcLight(ModelArchive *archive);
extern void *HSD_CObjLoadDesc(void *desc);
extern void *HSD_FogLoadDesc(void *desc);
extern void *HSD_JObjLoadJoint(void *desc);
extern void HSD_JObjAddAnimAll(void *jobj, void *a, void *b, void *c);
extern void HSD_JObjReqAnimAll(void *jobj, f32 frame);
extern void HSD_ArchiveLoadDepends(void *arc, void *a, void *b, void *c);
extern void HSD_ArchiveResolveReference(void *arc, void *a);
extern ModelAnimationTable *HSD_ArchiveGetPublicAddress(void *arc, const char *name);
extern void sMakeMatrix(void *jobj);
extern void setAnimRate(void *jobj, f32 rate);
extern void Str2Lows(char *s);
extern void sArchivePurge(void *arc);
extern void *TEA_USBFileArchiveLoad(char *name, void **data);
extern s32 fexistU(char *name, s32 usb);
extern void *sArchiveMem(void *mem, s32 size);
typedef struct ClassInfo3 {
    u8 pad_00[HSD_CLASSINFO_RELEASE_OFS]; /* port64: was 0x30 */
    void (*release)(void *obj);
    void (*destroy)(void *obj);
} ClassInfo3;
typedef struct HSD_Obj3 {
    ClassInfo3 *class_info;
    u16 reference_count;
} HSD_Obj3;
extern void HSD_LObjRemoveAll(void *lobj);
extern void HSD_JObjRemoveAnimAll(void *jobj);
extern void HSD_JObjUnref(void *jobj);
typedef struct GXColor {
    u8 r;
    u8 g;
    u8 b;
    u8 a;
} GXColor;
typedef struct DVDFileInfo {
    u8 cb[0x30];
    u32 startAddr;
    u32 length;
    void *callback;
} DVDFileInfo;
typedef struct DVDDiskID {
    char gameName[4];
    char company[2];
    u8 diskNumber;
    u8 gameVersion;
    u8 streaming;
    u8 streamingBufSize;
    u8 padding[22];
} DVDDiskID;
typedef struct VIStatus3 {
    u8 pad_00[0x48];
    GXColor clear_clr;
} VIStatus3;
typedef struct Fog3 {
    u8 pad_00[0x18];
    GXColor color;
} Fog3;
extern VIStatus3 HSD_VIData;
extern Fog3 *fogG;
extern void HSD_VISetBlack(int black);
extern void HSD_VICopyXFB(int pass);
extern void HSD_VISetXFBDrawDone(void);
extern void VIWaitForRetrace(void);
extern void DVDCancelAll(void);
extern s32 DVDConvertPathToEntrynum(char *path);
extern s32 DVDReadAsyncPrio(void *file, void *address, s32 length, s32 offset, void (*callback)(s32, DVDFileInfo *), s32 prio);
extern void sbk(s32 result, DVDFileInfo *file);
extern void rCbk(s32 result, DVDFileInfo *file);
extern void diskError(s32 mode);
typedef struct GameModeState2 {
    u8 pad_00[4];
    s32 f04;
    s32 f08;
} GameModeState2;
extern GameModeState2 GameMode;
typedef struct JObj3 {
    u8 pad_00[P64SZ(8, 0x10)];
    struct JObj3 *next;
    struct JObj3 *parent;
    struct JObj3 *child;
} JObj3;
extern s32 DVDSeekAsyncPrio(DVDFileInfo *file, s32 offset, void (*callback)(s32, DVDFileInfo *), s32 prio);
extern s32 DVDCheckDisk(void);
extern s32 DVDGetCommandBlockStatus(void *block);
extern DVDDiskID *DVDGetCurrentDiskID(void);
extern s32 strncmp(const char *a, const char *b, u32 n);
extern void TEA_VoiceOff(void);
extern void HSD_FogSet(Fog3 *fog);
extern void HSD_StartRender(int pass);
extern void HSD_EndRender(void);
extern void sPadAll(void);
extern s32 DVDGetDriveStatus(void);
extern void diskError2(s32 error);
extern void diskError3(s32 message);
extern s32 fChk(char *path);
extern void HSD_StateInvalidate(s32 state);
extern void HSD_SetZSortMode(s32 a, s32 b);
extern void GXSetCullMode(s32 mode);
extern s32 sPadResetSTOP;
extern s32 sPutFontCamPrologue(void);
#ifdef ZOIDS_PORT64
/* port64: the definition's parameter order (floats and integers use separate registers
   on PowerPC, so this prototype worked there); the macro keeps the calls below as they are */
extern void sPutStringXYC2(char *text, f32 x, f32 y, f32 z, f32 scale_x, f32 scale_y, GXColor color,
                           GXColor shadow, s32 alpha, s32 flags, s32 align);
/* (variadic: the colours are often compound literals whose commas split macro arguments) */
#define sPutStringXYC2(...) port_sPutStringXYC2_old(__VA_ARGS__)
static inline void port_sPutStringXYC2_old(char *text, GXColor color, GXColor shadow, s32 alpha, s32 flags,
                                           s32 align, f32 x, f32 y, f32 z, f32 sx, f32 sy)
{
    (sPutStringXYC2)(text, x, y, z, sx, sy, color, shadow, alpha, flags, align);
}
#else
extern void sPutStringXYC2(char *text, GXColor color, GXColor shadow, s32 alpha, s32 flags, s32 align, f32 x,
                           f32 y, f32 z, f32 scale_x, f32 scale_y);
#endif
extern void HSD_CObjEndCurrent(void);
#pragma dont_inline off
static inline void setEraseColor(GXColor color)
{
    HSD_VIData.clear_clr = color;
}
static inline s32 decrement_reference(HSD_Obj3 *object)
{
    s32 result;
    if ((result = (object->reference_count == (u16)-1)))
        return result;
    result = object->reference_count == 0;
    object->reference_count--;
    return result;
}
static inline void delete_object(void *object)
{
    if (object != 0) {
        ((HSD_Obj3 *)object)->class_info->release(object);
        ((HSD_Obj3 *)object)->class_info->destroy(object);
    }
}
static inline void unreference_object(void *object)
{
    if (object != 0 && decrement_reference((HSD_Obj3 *)object))
        delete_object(object);
}
#pragma dont_inline on


extern const char lit_473[7];
extern s32 fReadO2(void *file, void *memory, s32 length, s32 offset);

#endif
