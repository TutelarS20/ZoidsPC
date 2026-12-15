#include "../../port/src/port_menu_scope.h"
extern "C" {
#include "s_file_unit_internal.h"
#ifdef ZOIDS_PORT64
#include "../../port/src/localization.h"
#endif
#pragma force_active on
static s32 adr[16];
MapInfo2 mgI;
static char det_Fname[80];
static char det_Mem[400];
/* port64: was static */ s32 arc2;
s32 usbForce;
/* port64: was static */ s32 dOpen;
s32 dspLoadF;
/* port64: was static */ s32 rCbkR;
s32 dbgAllocS;
s32 dbgAllocU;
s32 enemyZoid[2];
s32 enemyChara[2];
#pragma force_active off
#pragma dont_inline on
extern char *strNameGame;
extern char *strNameMake;
#pragma force_active on
#ifdef ZOIDS_PORT64
/* port64: the 32-bit string addresses below, resolved via zoidR.elf (@371..@376, @1702..@1706).
   lit_1738 is the compiler's jump table for calc_doltexture_size and has no meaning here. */
static const char *diskErrMsg[10] = {
    "file error",
    "Disc Cover is open.\nIf you wish to continue the game\nplease close the Disc Cover.",
    "Insert the ZOIDS BATTLE LEGENDS Game Disc.",
    "Insert the ZOIDS BATTLE LEGENDS Game Disc.",
    "The Game Disc could not be read.\nPlease read the Nintendo GameCube Instruction Booklet\nfor more information.",
    "An error has occurred.\nTurn the power off and refer\nto the Nintendo GameCube Instruction Booklet\nfor more information.",
    "\x83G\x83\x89\x81[", "\x83G\x83\x89\x81[", "\x83G\x83\x89\x81[", "\x83G\x83\x89\x81[",
};
static const char *rdMapStr[6] = { "B", "M", "D", "V", "F", "Q" };
#else
static u32 diskErrMsg[10] = {
    0x80119BB0, 0x80119BBC, 0x80119C10, 0x80119C10, 0x80119C3C, 0x80119CAC, 0x802F2850, 0x802F2850, 
    0x802F2850, 0x802F2850, 
};
static u32 rdMapStr[5] = {
    0x802F2948, 0x802F294C, 0x802F2950, 0x802F2954, 0x802F2958, 
};
static u32 lit_1738[15] = {
    0x80013300, 0x80013320, 0x80013320, 0x80013338, 0x80013338, 0x80013338, 0x80013354, 0x80013370, 
    0x80013300, 0x80013320, 0x80013338, 0x80013370, 0x80013370, 0x80013370, 0x80013300,
};
#endif
static const char lit_371[11] = "file error";
static const char lit_372[82] = "Disc Cover is open.\nIf you wish to continue the game\nplease close the Disc Cover.";
static const char lit_373[43] = "Insert the ZOIDS BATTLE LEGENDS Game Disc.";
static const char lit_374[109] = "The Game Disc could not be read.\nPlease read the Nintendo GameCube Instruction Booklet\nfor more information.";
static const char lit_375[119] = "An error has occurred.\nTurn the power off and refer\nto the Nintendo GameCube Instruction Booklet\nfor more information.";
static const char lit_394[9] = "LOADing\n";
#pragma force_active off
#ifdef ZOIDS_PORT64
static s32 fChk_vs3(char *path)
{
    DVDFileInfo file;

    if (DVDCheckDisk() == 0)
        return 0;
    if (DVDConvertPathToEntrynum("ZOIDS.VS3") == -1)
        return 0;
    if (DVDOpen(path, &file) == 0)
        return 0;
    DVDSeekAsyncPrio(&file, 10, sbk, 2);
    DVDClose(&file);
    if (DVDCheckDisk() == 0)
        return 0;
    if (DVDConvertPathToEntrynum("ZOIDS.VS3") == -1)
        return 0;
    if (DVDOpen(path, &file) == 0)
        return 0;
    DVDSeekAsyncPrio(&file, 0, sbk, 2);
    DVDClose(&file);
    if (DVDCheckDisk() == 0)
        return 0;
    return 1;
}
#endif
s32 fChk(char *path)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) return fChk_vs3(path);
#endif
    DVDFileInfo file;

    if (DVDCheckDisk() == 0)
        return 0;
    if (DVDConvertPathToEntrynum("ZOIDS.VS2") == -1)
        return 0;
    if (DVDOpen(path, &file) == 0)
        return 0;
    DVDSeekAsyncPrio(&file, 10, sbk, 2);
    DVDClose(&file);
    if (DVDCheckDisk() == 0)
        return 0;
    if (DVDConvertPathToEntrynum("ZOIDS.VS2") == -1)
        return 0;
    if (DVDOpen(path, &file) == 0)
        return 0;
    DVDSeekAsyncPrio(&file, 0, sbk, 2);
    DVDClose(&file);
    if (DVDCheckDisk() == 0)
        return 0;
    return 1;
}
#undef lit_494
#define lit_494 "ZOIDS.VS2"
#pragma force_active on
static const char lit_668[9] = "PreOpen:";
static const char lit_705[50] = "error alloc from usrHeap .......................\n";
static const char lit_712[19] = "\x83\x81\x83\x82\x83\x8a\x82\xaa\x91\xab\x82\xe8\x82\xdc\x82\xb9\x82\xf1";
static const char lit_376[7] = "\x83G\x83\x89\x81[";
static const char lit_377[5] = "GZSE";
static const char lit_378[3] = "70";
static const f32 lit_386[1] = { 0.0f };
const char lit_473[7] = "error\n";
namespace { __declspec(section ".sdata2") extern const f32 lit_474[1] = { 0.0f }; }
static const f32 lit_475[1] = { -300.0f };
static const f32 lit_476[1] = { 0.6f };
static const f32 lit_477[1] = { 0.7f };
#pragma force_active off
#ifdef ZOIDS_PORT64
static const char *diskErrMsg_vs3[10] = {
    "file error",
    "\203f\203B\203X\203N\203J\203o\201[\202\252\212J\202\242\202\304\202\242\202\334\202\267\201B\203Q\201[\203\200\202\360\221\261\202\257\202\351\217\352\215\207\202\315\201A\012\203f\203B\203X\203N\203J\203o\201[\202\360\225\302\202\337\202\304\202\255\202\276\202\263\202\242\201B",
    "\203]\203C\203h\203o\201[\203T\203X\202R\202\314\203f\203B\203X\203N\202\360\203Z\203b\203g\012\202\265\202\304\202\255\202\276\202\263\202\242\201B",
    "\202\261\202\314\203f\203B\203X\203N\202\315\203]\203C\203h\203o\201[\203T\203X\202R\202\314\012\203f\203B\203X\203N\202\305\202\315\202\240\202\350\202\334\202\271\202\361\201B\012\203]\203C\203h\203o\201[\203T\203X\202R\202\314\203f\203B\203X\203N\202\360\203Z\203b\203g\012\202\265\202\304\202\255\202\276\202\263\202\242\201B",
    "\203f\203B\203X\203N\202\360\223\307\202\337\202\334\202\271\202\361\202\305\202\265\202\275\201B\012\202\255\202\355\202\265\202\255\202\315\201A\226{\221\314\202\314\216\346\210\265\220\340\226\276\217\221\202\360\012\202\250\223\307\202\335\202\255\202\276\202\263\202\242\201B",
    "\203G\203\211\201[\202\252\224\255\220\266\202\265\202\334\202\265\202\275\201B\012\226{\221\314\202\314\203p\203\217\201[\203{\203^\203\223\202\360\211\237\202\265\202\304\223d\214\271\202\360\012\202n\202e\202e\202\311\202\265\201A\226{\221\314\202\314\216\346\210\265\220\340\226\276\217\221\202\314\012\216w\216\246\202\311\217]\202\301\202\304\202\255\202\276\202\263\202\242\201B",
    "\203G\203\211\201[",
    "\203G\203\211\201[",
    "\203G\203\211\201[",
    "\203G\203\211\201[",
};
static void diskError3_vs3(s32 message)
{
    s32 i;
    if (message == 5)
        sPadResetSTOP = 1;
    for (i = 0; i < 10; i++) {
        HSD_StartRender(0);
        OSReport("E%d.", message);
        if (sPutFontCamPrologue() != 0) {
            if (message != 0) {
                if (message < 0)
                    message = 6;
                if (message > 7)
                    message = 6;
                sPutStringXYC2((char *)diskErrMsg_vs3[message], (GXColor){255, 255, 255, 255},
                               (GXColor){0, 0, 0, 0}, 0, 2, 3, lit_474[0], lit_474[0], lit_475[0], lit_476[0], lit_477[0]);
                HSD_StateInvalidate(-1);
            }
            HSD_CObjEndCurrent();
        }
        OSReport("n.");
        HSD_EndRender();
        HSD_VICopyXFB(0);
        HSD_VISetXFBDrawDone();
        for (s32 wait = 0; wait < i * 2; ++wait)
            VIWaitForRetrace();
        sPadAll();
        DVDGetDriveStatus();
    }
}
#endif
void diskError3(s32 message)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { diskError3_vs3(message); return; }
#endif
    s32 i;
    if (message == 5)
        sPadResetSTOP = 1;
    for (i = 0; i < 10; i++) {
        HSD_StartRender(0);
        OSReport("E%d.", message);
        if (sPutFontCamPrologue() != 0) {
            BL_MENU_CAMERA("disc_error");
            if (message != 0) {
                if (message < 0)
                    message = 6;
                if (message > 7)
                    message = 6;
                sPutStringXYC2(((char **)diskErrMsg)[message], (GXColor){255, 255, 255, 255},
                               (GXColor){0, 0, 0, 0}, 0, 2, 3, lit_474[0], lit_474[0], lit_475[0], lit_476[0], lit_477[0]);
                HSD_StateInvalidate(-1);
            }
            HSD_CObjEndCurrent();
        }
        OSReport("n.");
        HSD_EndRender();
        HSD_VICopyXFB(0);
        HSD_VISetXFBDrawDone();
        VIWaitForRetrace();
        sPadAll();
        DVDGetDriveStatus();
    }
}
#undef lit_521
#define lit_521 "E%d."
#undef lit_522
#define lit_522 "n."
#pragma dont_inline off
#ifdef ZOIDS_PORT64
static void diskError2_vs3(s32 error)
{
    s32 message = 0;
    s32 pad_b;
    s32 pad_a;
    DVDFileInfo file;
    s32 status;
    s32 timer;
    s32 opened;

    OSReport(lit_473);
    pad_a = 0;
    pad_b = 0;
    timer = 15;
    opened = 0;
    VIWaitForRetrace();
    HSD_StateInvalidate(-1);
    HSD_SetZSortMode(0, 0);
    GXSetCullMode(0);
    setEraseColor((GXColor){ 0, 0, 0, 0 });
    HSD_FogSet(0);
    status = 0;
    for (;;) {
        DVDCheckDisk();
        DVDGetDriveStatus();
        VIWaitForRetrace();
        sPadAll();
        if (timer != 0)
            timer--;
        else
            error = 0;
        if (error != 0)
            message = error;
        if (status == 1) {
            status = DVDGetDriveStatus();
            continue;
        }
        diskError3(message);
        status = DVDGetDriveStatus();
        OSReport("A0");
        message = 0;
        if (status == 5) {
            message = 1;
            error = 0;
        }
        if (status == 4)
            message = 2;
        if (status == 6)
            message = 3;
        if (status == 0 && error != 3 && fChk((char *)"ZOIDS.VS3") == 0) {
            (void)0;
            break;
        }
        if (status == 11)
            message = 4;
        if (status == -1)
            message = 5;
        OSReport("[%d.%d]", status, message);
        if (message != 0)
            timer = 60;
        if (timer != 0 && DVDCheckDisk() != 0) {
            message = 1;
            continue;
        }
        if (message != 0 || timer != 0 || (status != 0 && status != -1) || error != 0 || status != 0)
            continue;
        break;
    }
    if (opened != 0)
        DVDClose(&file);
    OSReport("A9 ");
    if (fogG != 0)
        setEraseColor(fogG->color);
    HSD_StateInvalidate(-1);
    DVDCheckDisk();
    DVDGetDriveStatus();
    VIWaitForRetrace();
    sPadAll();
}
#endif
void diskError2(s32 error)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { diskError2_vs3(error); return; }
#endif
    s32 message = 0;
    s32 pad_b;
    s32 pad_a;
    DVDFileInfo file;
    s32 status;
    s32 timer;
    s32 opened;

    OSReport(lit_473);
    pad_a = 0;
    pad_b = 0;
    timer = 15;
    opened = 0;
    VIWaitForRetrace();
    HSD_StateInvalidate(-1);
    HSD_SetZSortMode(0, 0);
    GXSetCullMode(0);
    setEraseColor((GXColor){ 0, 0, 0, 0 });
    HSD_FogSet(0);
    status = 0;
    for (;;) {
        DVDCheckDisk();
        DVDGetDriveStatus();
        VIWaitForRetrace();
        sPadAll();
        if (timer != 0)
            timer--;
        else
            error = 0;
        if (error != 0)
            message = error;
        if (status == 1) {
            status = DVDGetDriveStatus();
            continue;
        }
        diskError3(message);
        status = DVDGetDriveStatus();
        OSReport("A0");
        message = 0;
        if (status == 5) {
            message = 1;
            error = 0;
        }
        if (status == 4)
            message = 2;
        if (status == 6)
            message = 3;
        if (status == 0 && error != 3 && fChk(lit_494) == 0) {
            (void)0;
            break;
        }
        if (status == 11)
            message = 4;
        if (status == -1)
            message = 5;
        OSReport("[%d.%d]", status, message);
        if (message != 0)
            timer = 60;
        if (timer != 0 && DVDCheckDisk() != 0) {
            message = 1;
            continue;
        }
        if (message != 0 || timer != 0 || (status != 0 && status != -1) || error != 0 || status != 0)
            continue;
        break;
    }
    if (opened != 0)
        DVDClose(&file);
    OSReport("A9 ");
    if (fogG != 0)
        setEraseColor(fogG->color);
    HSD_StateInvalidate(-1);
    DVDCheckDisk();
    DVDGetDriveStatus();
    VIWaitForRetrace();
    sPadAll();
}
#pragma dont_inline on
#undef lit_579
#define lit_579 "A0"
#undef lit_580
#define lit_580 "[%d.%d]"
#undef lit_581
#define lit_581 "A9 "
#pragma dont_inline off
#ifdef ZOIDS_PORT64
/* sPad has the same pointer-free 0x88-byte layout on the host. */
typedef struct DiskErrorPad { u8 pad[0x84]; s8 rumble; s8 previous_rumble; u8 tail[2]; } DiskErrorPad;
extern DiskErrorPad sPad[9];
extern void HSD_PadRumbleOffN(u8 port);
static void sPadAllRumbleOFF_vs3(void)
{
    for (u8 port = 0; port < 4; ++port) {
        sPad[port].rumble = 0;
        sPad[port].previous_rumble = 0;
        HSD_PadRumbleOffN(port);
    }
}
static void diskError_vs3(s32 mode)
{
    DVDFileInfo file;
    DVDDiskID *id;
    s32 state;
    s32 bad;
    s32 opened = 0;

    dOpen = 0;
    HSD_VISetBlack(0);
    HSD_VICopyXFB(0);
    HSD_VISetXFBDrawDone();
    VIWaitForRetrace();
    HSD_VICopyXFB(0);
    HSD_VISetXFBDrawDone();
    VIWaitForRetrace();
    sPadAllRumbleOFF_vs3();
    for (;;) {
        diskError2(mode);
        (void)-opened;
        DVDCancelAll();
        (void)(u16)bad;
        OSReport("D-");
        if (DVDConvertPathToEntrynum("ZOIDS.VS3") == -1) {
            mode = 3;
            OSReport("D3");
            continue;
        }
        if (!(opened = DVDOpen("ZOIDS.VS3", &file))) {
            mode = 3;
            OSReport("D4");
            continue;
        }
        if (!DVDReadAsyncPrio(&file, adr, 32, 0, sbk, 2)) {
            mode = 3;
            OSReport("D6");
            continue;
        }
        for (;;) {
            (void)mode;
            (void)mode;
            (void)mode;
            (void)mode;
            (void)mode;
            (void)mode;
            (void)mode;
            DVDCheckDisk();
            state = DVDGetCommandBlockStatus(&file.cb);
            OSReport("%d.", state);
            if (state == 0)
                break;
            if (state == 1)
                continue;
            if (state == 2)
                continue;
            if (state == 4)
                diskError2(2);
            else if (state == 6)
                diskError2(3);
            break;
        }
        DVDClose(&file);
        if (!DVDCheckDisk()) {
            OSReport("D/");
            mode = 1;
            DVDClose(&file);
            continue;
        }
        bad = 0;
        id = DVDGetCurrentDiskID();
        if (id == (void *)0)
            bad = 1;
        if (id != 0 && strncmp(id->gameName, strNameGame, 4) != 0)
            bad = 1;
        if (id != 0 && strncmp(id->company, strNameMake, 2) != 0)
            bad = 1;
        if (bad != 0) {
            OSReport("Din");
            mode = 3;
            continue;
        }
        if (!(opened = DVDOpen("ZOIDS.VS3", &file))) {
            mode = 3;
            OSReport("D7");
            continue;
        }
        break;
    }
    DVDCancelAll();
    DVDClose(&file);
    TEA_VoiceOff();
    OSReport("Dh");
    setEraseColor((GXColor){ 0, 0, 0, 0 });
    HSD_FogSet(0);
    HSD_StartRender(0);
    HSD_EndRender();
    HSD_VICopyXFB(0);
    HSD_VISetXFBDrawDone();
    VIWaitForRetrace();
    sPadAll();
    DVDGetDriveStatus();
    if (fogG != 0)
        HSD_FogSet(fogG);
    if (fogG != 0)
        setEraseColor(fogG->color);
}
#endif
void diskError(s32 mode)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { diskError_vs3(mode); return; }
#endif
    DVDFileInfo file;
    DVDDiskID *id;
    s32 state;
    s32 bad;
    s32 opened = 0;

    dOpen = 0;
    HSD_VISetBlack(0);
    HSD_VICopyXFB(0);
    HSD_VISetXFBDrawDone();
    VIWaitForRetrace();
    HSD_VICopyXFB(0);
    HSD_VISetXFBDrawDone();
    VIWaitForRetrace();
    for (;;) {
        diskError2(mode);
        (void)-opened;
        DVDCancelAll();
        (void)(u16)bad;
        OSReport("D-");
        if (DVDConvertPathToEntrynum(lit_494) == -1) {
            mode = 3;
            OSReport("D3");
            continue;
        }
        if (!(opened = DVDOpen(lit_494, &file))) {
            mode = 3;
            OSReport("D4");
            continue;
        }
        if (!DVDReadAsyncPrio(&file, adr, 32, 0, sbk, 2)) {
            mode = 3;
            OSReport("D6");
            continue;
        }
        for (;;) {
            (void)mode;
            (void)mode;
            (void)mode;
            (void)mode;
            (void)mode;
            (void)mode;
            (void)mode;
            DVDCheckDisk();
            state = DVDGetCommandBlockStatus(&file.cb);
            OSReport("%d.", state);
            if (state == 0)
                break;
            if (state == 1)
                continue;
            if (state == 2)
                continue;
            if (state == 4)
                diskError2(2);
            else if (state == 6)
                diskError2(3);
            break;
        }
        DVDClose(&file);
        if (!DVDCheckDisk()) {
            OSReport("D/");
            mode = 1;
            DVDClose(&file);
            continue;
        }
        bad = 0;
        id = DVDGetCurrentDiskID();
        if (id == (void *)0)
            bad = 1;
        if (id != 0 && strncmp(id->gameName, strNameGame, 4) != 0)
            bad = 1;
        if (id != 0 && strncmp(id->company, strNameMake, 2) != 0)
            bad = 1;
        if (bad != 0) {
            OSReport("Din");
            mode = 3;
            continue;
        }
        if (!(opened = DVDOpen(lit_494, &file))) {
            mode = 3;
            OSReport("D7");
            continue;
        }
        break;
    }
    DVDCancelAll();
    DVDClose(&file);
    TEA_VoiceOff();
    OSReport("Dh");
    setEraseColor((GXColor){ 0, 0, 0, 0 });
    HSD_FogSet(0);
    HSD_StartRender(0);
    HSD_EndRender();
    HSD_VICopyXFB(0);
    HSD_VISetXFBDrawDone();
    VIWaitForRetrace();
    sPadAll();
    DVDGetDriveStatus();
    if (fogG != 0)
        HSD_FogSet(fogG);
    if (fogG != 0)
        setEraseColor(fogG->color);
}
#pragma dont_inline on
#undef lit_634
#define lit_634 "D-"
#undef lit_635
#define lit_635 "D3"
#undef lit_636
#define lit_636 "D4"
#undef lit_637
#define lit_637 "D6"
#undef lit_638
#define lit_638 "%d."
#undef lit_639
#define lit_639 "D/"
#undef lit_640
#define lit_640 "Din"
#undef lit_641
#define lit_641 "D7"
#undef lit_642
#define lit_642 "Dh"
#ifdef ZOIDS_PORT64
static s32 chkVS3_vs3(void)
{
    DVDFileInfo file;
    s32 ok = DVDOpen("ZOIDS.VS3", &file);
    if (ok) DVDClose(&file);
    return ok != 0;
}
#endif
s32 chkVS3(void)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) return chkVS3_vs3();
#endif
    DVDFileInfo file;
    s32 ok;
    ok = DVDOpen("ZOIDS.VS2", &file);
    if (!ok)
        return 0;
    DVDClose(&file);
    return 1;
}
#ifdef ZOIDS_PORT64
static s32 chkVS_vs3(void)
{
    free(sReadFileU("ZOIDS.VS3", 0));
    return 0;
}
#endif
s32 chkVS(void)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) return chkVS_vs3();
#endif
    free(sReadFileU("ZOIDS.VS2", 0));
    return 0;
}
#pragma force_active on
static const char lit_669[4] = "Cl:";
static const char lit_670[4] = "V3n";
static const char lit_671[4] = "V3a";
static const char lit_672[4] = "Op:";
static const char lit_673[8] = "PreRet:";
#pragma force_active off
#ifdef ZOIDS_PORT64
extern ModelArchive *dspLoad;
extern u32 VIGetRetraceCount(void);
extern s32 HSD_CObjSetCurrent(void *camera);
void port_vs3_loading_frame(void (*capture)(void))
{
    static u32 last_retrace;
    const bool show_loading = dspLoad != 0 && dspLoadF > 0;
    if (!show_loading && !capture) return;
    u32 now = VIGetRetraceCount();
    if (!capture && now == last_retrace) return;
    last_retrace = now;
    HSD_StateInvalidate(-1);
    HSD_SetZSortMode(0, 0);
    GXSetCullMode(0);
    setEraseColor((GXColor){0, 0, 0, 0});
    HSD_FogSet(0);
    VIWaitForRetrace();
    HSD_StartRender(0);
    if (capture) capture();
    // The first scene fog setup still needs a current HSD camera after loading.
    if (show_loading && HSD_CObjSetCurrent(dspLoad->camera))
        HSD_CObjEndCurrent();
    port_gfx_mark_loading();
    HSD_EndRender();
    HSD_VICopyXFB(0);
    HSD_VISetXFBDrawDone();
    // The next capture already waits before starting its render.
    if (!capture)
        VIWaitForRetrace();
    sPadAll();
}
static s32 fReadO2_vs3(void *file, void *memory, s32 length, s32 offset)
{
    s32 result;

    rCbkR = 0;
    OSReport("Syns");
    if (offset < 0) {
        OSReport("fReadO2 ofst<0 ofst=%d error------------------------\n", offset);
        offset = 0;
    }
    result = DVDReadAsyncPrio(file, memory, (length + 31) & ~31, offset, rCbk, 2);
    OSReport("Syne");
    if (result == 0) {
        OSReport("Synr");
        return -1;
    }
    for (;;) {
        s32 state;

        if (!DVDCheckDisk())
            diskError(0);
        state = DVDGetCommandBlockStatus(file);
        if (state == 0)
            break;
        if (state == 1 || state == 2) {
            port_vs3_loading_frame(0);
            continue;
        }
        diskError(0);
    }
    return 1;
}
#endif
s32 fReadO2(void *file, void *memory, s32 length, s32 offset)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) return fReadO2_vs3(file, memory, length, offset);
#endif
    s32 result;

    rCbkR = 0;
    OSReport("Syns");
    result = DVDReadAsyncPrio(file, memory, (length + 31) & ~31, offset, rCbk, 2);
    OSReport("Syne");
    if (result == 0) {
        OSReport("Synr");
        return -1;
    }
    for (;;) {
        s32 state;

        if (!DVDCheckDisk())
            diskError(0);
        state = DVDGetCommandBlockStatus(file);
        if (state == 0)
            break;
        if (state == 1 || state == 2)
            continue;
        diskError(0);
    }
    return 1;
}
#pragma force_active on
static const char lit_793[21] = "sArcMem error lost \n";
static const char lit_843[6] = "%s_%s";
static const char lit_873[7] = "lobj.h";
static const char lit_874[5] = "lobj";
#pragma force_active off
namespace { extern const f32 lit_474[1]; }
s32 LoadArc(ModelArchive *archive, char *name)
{
    char *base;
    char *p;
    s32 length;
    s32 unused = 0;
    void *data;
    void *joint;

    p = name;
    base = name;
    for (; *p != 0; p++) {
        if (*p == '/')
            base = p + 1;
    }
    length = strlen(base);
    strcpy(archive->name, base);
    Str2Lows(archive->name);
    if (length > 4)
        archive->name[length - 4] = 0;
    archive->model_data = 0;
    archive->owned_data = 0;
    archive->models[0] = 0;
    if (!fexist(name)) {
        OSReport("not found. [%s]*************************\n", name);
        return 0;
    }
    archive->model_data = sLoad(name, &data);
    archive->owned_data = data;
    HSD_ArchiveLoadDepends(archive->model_data, 0, 0, 0);
    HSD_ArchiveResolveReference(archive->model_data, 0);
    archive->animations = HSD_ArchiveGetPublicAddress(archive->model_data, "scene_data");
    archive->lights = LoadArcLight(archive);
    if (archive->animations->models != 0) {
        joint = HSD_JObjLoadJoint(archive->animations->models[0]->joint);
        archive->models[0] = joint;
        HSD_JObjAddAnimAll(joint,
                           archive->animations->models[0]->joint_animations ? *archive->animations->models[0]->joint_animations : 0,
                           archive->animations->models[0]->material_animations ? *archive->animations->models[0]->material_animations : 0,
                           archive->animations->models[0]->shape_animations ? *archive->animations->models[0]->shape_animations : 0);
    }
    sMakeMatrix(joint);
    HSD_JObjReqAnimAll(joint, lit_474[0]);
    setAnimRate(joint, 1.0f);
    archive->camera = HSD_CObjLoadDesc(*archive->animations->camera);
    if (archive->animations->fog != 0 && *archive->animations->fog != 0)
        archive->fog = HSD_FogLoadDesc(*archive->animations->fog);
    OSReport("LoadArc  -----%5d %s\n", arc2, name);
    arc2++;
    return 1;
}
#undef lit_904
#define lit_904 "not found. [%s]*************************\n"
#undef lit_905
#define lit_905 "scene_data"
#undef lit_907
#define lit_907 "LoadArc  -----%5d %s\n"
namespace { extern const f32 lit_474[1]; extern const f32 lit_906[1]; }
ModelArchive *LoadArc2_(char *name, s32 usb)
{
    char *p;
    s32 count;
    ModelAnimationTable *scene;
    char *base;
    s32 i = 0;
    void *joint;
    s32 size;
    void *model_data;
    ModelArchive *archive;
    void *data;

    data = 0;
    if (usbForce != 0)
        usb = 1;
    if (usb != 0) {
        model_data = TEA_USBFileArchiveLoad(name, &data);
    } else {
        if (!fexistU(name, usb)) {
            OSReport(lit_904, name);
            return 0;
        }
        model_data = sLoad(name, &data);
    }
    if (model_data == 0)
        return 0;
    OSReport("LoadArc2 -----%5d %s\n", arc2, name);
    arc2++;
    HSD_ArchiveLoadDepends(model_data, 0, 0, 0);
    HSD_ArchiveResolveReference(model_data, 0);
    scene = HSD_ArchiveGetPublicAddress(model_data, lit_905);
    count = 0;
    if (scene->models != 0) {
        while (scene->models[count] != 0)
            count++;
    }
    /* ModelArchive + one extra model pointer per model */
#ifdef ZOIDS_PORT64
    size = sizeof(ModelArchive) + count * sizeof(void *);
#else
    size = count * 4 + 0x40;
#endif
    archive = (ModelArchive *)malloc2(size);
    if (archive == (void *)0) {
        if (data != 0)
            free(data);
        if (model_data != 0)
            sArchivePurge(model_data);
        putErr(lit_712);
        return 0;
    }
    ZeroMemory(archive, size);
    archive->owned_data = data;
    archive->animations = scene;
    archive->model_data = model_data;
    (size = 0, arc2);
    archive->model_count = count;
    p = name;
    i = count + -name[count];
    base = name;
    for (; *p != 0; p++) {
        if (*p == '/')
            base = p + 1;
    }
    size = strlen(base);
    strcpy(archive->name, base);
    if (size > 4)
        archive->name[size - 4] = 0;
    if (scene->models != 0) {
        for (i = 0; i < count; i++) {
            joint = HSD_JObjLoadJoint(scene->models[i]->joint);
            if (joint != (void *)0) {
                HSD_JObjAddAnimAll(joint,
                                   scene->models[i]->joint_animations ? *scene->models[i]->joint_animations : 0,
                                   scene->models[i]->material_animations ? *scene->models[i]->material_animations : 0,
                                   scene->models[i]->shape_animations ? *scene->models[i]->shape_animations : 0);
                archive->models[i] = joint;
                sMakeMatrix(joint);
                HSD_JObjReqAnimAll(joint, lit_474[0]);
                setAnimRate(joint, 1.0f);
            }
        }
    }
    archive->lights = LoadArcLight(archive);
    archive->camera = HSD_CObjLoadDesc(*scene->camera);
    if (scene->fog != 0 && *scene->fog != 0)
        archive->fog = HSD_FogLoadDesc(*scene->fog);
    return archive;
}
#undef lit_978
#define lit_978 "LoadArc2 -----%5d %s\n"
namespace { extern const f32 lit_474[1]; extern const f32 lit_906[1]; }
ModelArchive *LoadArc2B(void *mem, s32 memsize, char *name)
{
    s32 i = 0;
    ModelAnimationTable *scene;
    void *joint;
    s32 count;
    ModelArchive *archive;
    void *model_data;
    s32 size;

    model_data = sArchiveMem(mem, memsize);
    if (model_data == 0)
        return 0;
    OSReport("LoadArc2B -----%5d %s\n", arc2, name);
    arc2++;
    HSD_ArchiveLoadDepends(model_data, 0, 0, 0);
    HSD_ArchiveResolveReference(model_data, 0);
    scene = HSD_ArchiveGetPublicAddress(model_data, lit_905);
    count = 0;
    if (scene->models != 0) {
        while (scene->models[count] != 0)
            count++;
    }
    /* ModelArchive + one extra model pointer per model */
#ifdef ZOIDS_PORT64
    size = sizeof(ModelArchive) + count * sizeof(void *);
#else
    size = count * 4 + 0x40;
#endif
    archive = (ModelArchive *)malloc2(size);
    if (archive == (void *)0) {
        if (model_data != 0)
            sArchivePurge(model_data);
        putErr(lit_712);
        return 0;
    }
    ZeroMemory(archive, size);
    archive->owned_data = 0;
    archive->animations = scene;
    archive->model_data = model_data;
    archive->model_count = count;
    strcpy(archive->name, name);
    if (scene->models != 0) {
        for (i = 0; i < count; i++) {
            joint = HSD_JObjLoadJoint(scene->models[i]->joint);
            if (joint != (void *)0) {
                HSD_JObjAddAnimAll(joint,
                                   scene->models[i]->joint_animations ? *scene->models[i]->joint_animations : 0,
                                   scene->models[i]->material_animations ? *scene->models[i]->material_animations : 0,
                                   scene->models[i]->shape_animations ? *scene->models[i]->shape_animations : 0);
                archive->models[i] = joint;
                sMakeMatrix(joint);
                HSD_JObjReqAnimAll(joint, lit_474[0]);
                setAnimRate(joint, 1.0f);
            }
        }
    }
    archive->lights = LoadArcLight(archive);
    archive->camera = HSD_CObjLoadDesc(*scene->camera);
    if (scene->fog != 0 && *scene->fog != 0)
        archive->fog = HSD_FogLoadDesc(*scene->fog);
    return archive;
}
#undef lit_1008
#define lit_1008 "LoadArc2B -----%5d %s\n"
#pragma force_active on
static const char lit_1097[21] = "light anim TBL non \n";
static const char lit_1098[32] = "light non anim  req=%d(in %d) \n";
static const char lit_1154[35] = "PurgeArc2 -----------------%5d %s\n";
#pragma force_active off
#pragma dont_inline off
void PurgeArc2(ModelArchive *archive)
{
#ifdef ZOIDS_PORT64
    port_gx_dl_cache_clear(); /* Archived display-list memory may be reused. */
#endif
    if (archive != (void *)0 && archive->model_data != 0) {
        s32 model;
        OSReport("lobj free ---------------------------------\n");
        if (archive->lights != 0) {
            HSD_LObjRemoveAll(archive->lights);
            archive->lights = 0;
        }
        OSReport("cobj free \n");
        if (archive->camera != 0) {
            unreference_object(archive->camera);
            archive->camera = 0;
        }
        for (model = 0; model < archive->model_count; model++) {
            if (archive->models[model] != 0) {
                HSD_JObjRemoveAnimAll(archive->models[model]);
                HSD_JObjUnref(archive->models[model]);
                archive->models[model] = 0;
            }
        }
        if (archive->fog != 0) {
            unreference_object(archive->fog);
            archive->fog = 0;
        }
        if (archive->model_data != 0)
            sArchivePurge(archive->model_data);
        archive->model_data = 0;
        arc2--;
        OSReport(lit_1154, arc2, archive);
        if (archive->owned_data != 0)
            free(archive->owned_data);
        archive->owned_data = 0;
        OSReport("fl ");
        free(archive);
        OSReport("free OK \n ");
    }
}
#pragma dont_inline on
#undef lit_1195
#define lit_1195 "lobj free ---------------------------------\n"
#undef lit_1196
#define lit_1196 "cobj free \n"
#undef lit_1197
#define lit_1197 "fl "
#undef lit_1198
#define lit_1198 "free OK \n "
JObj3 *GetChild(JObj3 *joint, s32 first, s32 second, s32 third, s32 fourth, s32 fifth)
{
    s32 path[8];
    s32 *p;

    if (first == -1)
        return joint;
    path[0] = first;
    path[1] = second;
    path[2] = third;
    path[3] = fourth;
    path[4] = fifth;
    path[5] = -1;
    p = path;
    for (;;) {
        for (first = *p; first > 0; first--) {
            joint = joint ? joint->next : 0;
            if (joint == (JObj3 *)0)
                return 0;
        }
        if (*++p == -1)
            return joint;
        joint = joint ? joint->child : 0;
    }
}
#ifdef ZOIDS_PORT64
/* VS III remembers the last successful map for its map help loader. */
static s32 fBtl_vs3 = -1;
static s32 fMapNo_vs3 = -1;
static void *rdMapInfo_vs3(s32 mode, s32 number)
{
    char name[256];
    void *data;
    s32 length = 0;

    if (mode == 3) {
        if (GameMode.f08 == 1)
            mode = 4;
        if (GameMode.f04 == 5)
            mode = 5;
    }
    ZeroMemory(&mgI, 0x3300);
    if (PORT_IS_BL_CAMPAIGN && mode == 1)
        sprintf(name, "menu/map_info_dat_US/%s%03d.mg", rdMapStr[mode], number);
    else
        sprintf(name, "menu/map_info_dat/%s%03d.mg", rdMapStr[mode], number);
    data = sReadFileLenU(name, 0, &length);
    if (data == (void *)0)
        return 0;
    if (length > 0x3300)
        length = 0x3300;
    if (length > 0)
        MemCpy(data, &mgI, length);
    free(data);
    mgSearchEnemy(&mgI);
    if (length <= 0x3248) {
        mgI.vs3_high = 200;
        mgI.vs3_low = 0;
    } else if (mgI.vs3_high < mgI.vs3_low) {
        mgI.vs3_high = (s32)((u32)mgI.vs3_low + 1000u);
    }
    fBtl_vs3 = mode;
    fMapNo_vs3 = number;
    port_locale_map(&mgI, mode, number);
    return &mgI;
}
void getLastMapInfo_vs3(s32 *mode, s32 *number)
{
    if (mode != 0)
        *mode = fBtl_vs3;
    if (number != 0)
        *number = fMapNo_vs3;
}
#endif
void *rdMapInfo(s32 mode, s32 number)
{
    char name[256];
    void *data;

#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3)
        return rdMapInfo_vs3(mode, number);
#endif
    if (mode == 3) {
        if (GameMode.f08 == 1)
            mode = 4;
    }
    ZeroMemory(&mgI, 0x321C);
    sprintf(name, "menu/map_info_dat/%s%03d.mg", ((char **)rdMapStr)[mode], number);
    data = sReadFileU(name, 0);
    if (data == (void *)0)
        return 0;
    MemCpy(data, &mgI, 0x321C);
    free(data);
    mgSearchEnemy(&mgI);
#ifdef ZOIDS_PORT64
    port_locale_map(&mgI, mode, number);
#endif
    return &mgI;
}
#undef lit_1714
#define lit_1714 "menu/map_info_dat/%s%03d.mg"
#pragma force_active on
static const char lit_1740[22] = "imgsize=%d tsize=%d \n";
#pragma force_active off
#ifdef ZOIDS_PORT64
static char *det_Load_vs3(char *name)
{
    s32 length;
    void *data;
    dspLoadF = 0;
    if (strcmp(name, det_Fname) == 0) return det_Mem;
    det_Mem[0] = 0;
    strcpy(det_Fname, name);
    data = sReadFileLenU(name, 0, &length);
    if (data) {
        if (length > 0x18d) length = 0x18d;
        if (length < 0) length = 0;
        ((char *)data)[length] = 0;
        strcpy(det_Mem, data);
        free(data);
    }
    return det_Mem;
}
#endif
char *det_Load(char *name)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) return det_Load_vs3(name);
#endif
    s32 length;
    void *data;
    if (strcmp(name, det_Fname) == 0)
        return det_Mem;
    det_Mem[0] = 0;
    strcpy(det_Fname, name);
    data = sReadFileLenU(name, 0, &length);
    if (data == 0)
        return det_Mem;
    if (length > 0x18d)
        length = 0x18d;
    if (length < 0)
        length = 0;
    ((char *)data)[length] = 0;
    strcpy(det_Mem, data);
    free(data);
    return det_Mem;
}
s32 jobjColor(void *jobj, char *name, s32 usb)
{
    ImageDesc3 *desc;
    TObj3 *tobj;
    void *data;
    void *image;
    s32 size;

    if (jobj == (void *)0) {
        putErr("jobjColor : jobj not found.");
        return 0;
    }
    tobj = searchTObj(jobj);
    if (tobj == (void *)0) {
        putErr("jobjColor : tobj not found.");
        return 0;
    }
    desc = tobj->imagedesc;
    if (desc == (void *)0) {
        putErr("jobjColor : imagedesc(tobj) not found.");
        return 0;
    }
    size = calc_doltexture_size(desc->format, desc->width, desc->height);
    image = desc->image;
    data = sReadFileU(name, usb);
    if (data != 0 && SetTex2(data, image, size) != 0) {
        free(data);
        return 1;
    }
    if (data == (void *)0) {
        putErr("jobjColor : file not found.");
        return 0;
    }
    OSReport("tex set. error   jobj-tex (%d,%d,[%d])\n", desc->width, desc->height, desc->format);
    if (desc->format != 14) {
        putErr("jobjColor : set Tex  error    jobj-tex not CMPR");
        OSReport("jobj -tex   not CMPR\n");
    }
    free(data);
    return 0;
}
#undef lit_1756
#define lit_1756 "jobjColor : jobj not found."
#undef lit_1757
#define lit_1757 "jobjColor : tobj not found."
#pragma force_active on
char *strNameGame = (char *)lit_377;
char *strNameMake = (char *)lit_378;
static const char lit_1408[7] = "jobj.h";
static const char lit_1409[5] = "jobj";
static const f64 lit_1629[1] = { 1.0 };
static const char lit_1702[2] = "B";
static const char lit_1703[2] = "M";
static const char lit_1704[2] = "D";
static const char lit_1705[2] = "V";
static const char lit_1706[2] = "F";
#pragma force_active off
}
