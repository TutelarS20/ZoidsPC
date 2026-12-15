extern "C" {
#pragma readonly_strings on
#pragma dont_inline on
#pragma bool off
#include "main_unit_internal.h"

#pragma force_active on
/* fix buffer: header (8) + GameMode (0x48) + IveSaveFlag + 3 IveSave records */
#define FIX_SIZE (0x50 + 4 * SAVE_REC_SIZE)
#ifdef ZOIDS_PORT64
u32 fixt[FIX_SIZE / 4];
#else
static u32 fixt[FIX_SIZE / 4];
#endif
static const char lit_371[15] = "tex/1_B_KA.DTX";
namespace { __declspec(section ".rodata") extern const char lit_1338[26] = "StFixTbl size=%d tbl=%d \n"; }
#pragma force_active off
void init_alloc(s32 heaps)
{
    void *lo = OSGetArenaLo();
    void *hi = OSGetArenaHi();
    lo = OSInitAlloc(lo, hi, heaps);
    OSSetArenaLo(lo);
    OSReport("mem arena %dk \n", (s32)(((sptr)hi - (sptr)lo) / 1024));
    usrLO = (uptr)lo;
}
#undef lit_1412
#define lit_1412 "mem arena %dk \n"

void init_2(void)
{
    u8 *lo;
    u8 *hi;
    u8 *t;
    lo = (u8 *)(((uptr)OSGetArenaLo() + 0x1f) & ~(uptr)0x1f);
    if ((uptr)lo == usrLO) {
        OSReport("memory arena error   lo==usrLO \n");
    }
    hi = (u8 *)OSGetArenaHi();
    if (OSGetPhysicalMemSize() == 0x3000000) {
        t = hi; t -= 0x1800000;
        if (t > lo) hi = t;
    }
    usrHeap = OSCreateHeap(lo, hi);
    if (usrHeap == -1) {
        OSReport("keep alloc arena error usrHeap.....................\n");
    } else {
        OSReport("memomry arena heap ......................%dk\n", (hi - lo) / 1024);
    }
    (void)lo; (void)hi; (void)t; (void)t;
}
#undef lit_1423
#define lit_1423 "memory arena error   lo==usrLO \n"
#undef lit_1424
#define lit_1424 "keep alloc arena error usrHeap.....................\n"
#undef lit_1425
#define lit_1425 "memomry arena heap ......................%dk\n"
#pragma force_active on
static const char lit_1432[70] = "-------------------------------------test---------------------------\n";
#pragma force_active off
namespace { extern const f32 lit_1453[1]; }
extern void putUSA(void);
void main(void)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { main_vs3(); return; }
#endif
    s32 d9c = 0;
    s32 d98 = 0;
    s32 d94 = 0;
    s32 d90 = 0;
    s32 d8c = 0;
    f32 d88 = 0.0f;
    s32 d84 = 3;
    RM3 rm;
    OSCalendarTime ct;
    s32 ver0, ver1, ver2, ver3;
    F1 b;
    u32 n;
    s32 buffers_result;
    s32 mode_result;
    s32 heap_result;
    static s32 queue[130];
#ifdef ZOIDS_PORT64
    /* A new host process has no preserved fixt; stage the restored fix region before
       fixGet reads it, just as the GameCube reboot path does. */
#endif
    if (OSGetResetCode() == 0x80000000
#ifdef ZOIDS_PORT64
        || (u16)OSGetResetCode() == 0x8800
#endif
    ) {
        OSSetSaveRegion(fixSt, fixEd);
        fixSave();
    }
    init_alloc(2);
    sPadRep = 0;
    memcpy(&rm, GXNtsc480IntDf, 0x3c);
    buffers_result = HSD_SetInitParameter(1, 2);
    (void)buffers_result;
    mode_result = HSD_SetInitParameter(4, &rm);
    (void)mode_result;
    heap_result = HSD_SetInitParameter(5, 0x8c0000);
    (void)heap_result;
    HSD_Init();
    init_2();
    sFileInit();
    configClear();
    if ((u16)OSGetResetCode() == 0x8800) {
        GameMode.f38 = 1;
    }
    if (OSGetResetCode() == 0x80000000) {
        GameMode.f38 = 1;
    }
    if (GameMode.f38 == 1) {
        if (fixGet() == 0) {
            OSReport("fixGet error\n");
        } else {
            OSReport("fixGet OK \n");
            configGet();
        }
        GameMode.f38 = 1;
        GameMode.game_type = 0;
    }
    OSReport("resetcode=%X \n", OSGetResetCode());
    GameMode.f48 = GameMode.f48 + 1;
    n = GameMode.f48;
    n &= 0xffff;
    goto c1;
b1:
    n -= 100000;
c1:
    if (n > 100000) goto b1;
    goto c2;
b2:
    n--;
    HSD_Randi(10);
c2:
    if (n != 0) goto b2;
    F1 a = *(const F1 *)lit_1453;
    b = a;
    HSD_VIData.f48 = b;
    fogG = 0;
    HSD_FogSet(0);
    if (OSGetPhysicalMemSize() == 0x3000000) {
        OSReport("dev mem alloc \n");
    }
    HSD_GetVersion(&ver0, &ver1, &ver2, &ver3);
    OSReport("ver %d %d %d %d \n", ver0, ver1, ver2, ver3);
    OSTicksToCalendarTime(OSGetTime(), &ct);
    OSReport("NowTime %d/%d/%d %02d:%02d:%02d \n", ct.year, ct.mon, ct.mday, ct.hour, ct.min, ct.sec);
    debug11();
    HSD_PadInit(10, queue, 0, 0);
    sPadInit();
    VIWaitForRetrace();
    sPadAll();
    VIWaitForRetrace();
    sPadAll();
    HSD_VISetBlack(0);
    VIWaitForRetrace();
    sPadAll();
    VIWaitForRetrace();
    sPadAll();
    sFontInit();
    OSReport("--------------test-----------ok--------\n");
    if (GameMode.f38 == 0)
        putUSA();
    debug11();
    debug11();
    debug11();
    dspLoad = LoadArc2("menu/loading/loading.dat");
    debug11();
    debug11();
    debug11();
    dspLoadF = 1;
    OSReport("load ok=================\n");
    sReadPre();
    debug11();
    TEA_SoundInit();
    OSReport("\n sound init \n");
    debug11();
    sReadPre();
    TEA_SoundDefLoad();
    debug11();
    OSReport("\n end sound def load  \n");
    debug11();
    configGet();
    sReadPre();
    TEA_defstatusload();
    TEA_mcInit();
    if (OSGetSoundMode() == 0) {
        OSReport("mono !!--------------------------\n");
        sndOutputMode(0);
    }
    n = 0;
    if (n != 0) {
        sFontInit();
        dspLoad = LoadArc2("menu/loading/loading.dat");
        TEA_SoundDefLoad();
    }
    sCameraInit();
    menu_saveloadiconp = LoadArc2("menu/saveload/mc/icon.dat");
    OSReport("icon ok\n");
    menu_yesnop = LoadArc2("menu/caution/caution.dat");
    dspLoadF = 0;
    while (1) {
        initPtcl();
        readPtcl("ptcl/Zoid_eff");
        mainLoop();
        waitV(3);
        forgetPtcl();
        OSReport("forget partcle \n");
        HSD_AudioSFXKeyOffAll();
        TeaBgm(-1);
        waitV(3);
        TEA_AudioSeqStop();
        TEA_AudioSeqFree();
        if (TeaSoundSfxLoadNum > 1) {
            TEA_SoundSfxPop();
        }
        if (GameMode.game_type == 1 && GameMode.win == 0) {
            GameMode.f38 = 2;
        }
    }
}
#undef lit_1482
#define lit_1482 "fixGet error\n"
#undef lit_1483
#define lit_1483 "fixGet OK \n"
#undef lit_1484
#define lit_1484 "resetcode=%X \n"
#undef lit_1485
#define lit_1485 "dev mem alloc \n"
#undef lit_1486
#define lit_1486 "ver %d %d %d %d \n"
#undef lit_1487
#define lit_1487 "NowTime %d/%d/%d %02d:%02d:%02d \n"
#undef lit_1488
#define lit_1488 "--------------test-----------ok--------\n"
#undef lit_1489
#define lit_1489 "menu/loading/loading.dat"
#undef lit_1490
#define lit_1490 "load ok=================\n"
#undef lit_1491
#define lit_1491 "\n sound init \n"
#undef lit_1492
#define lit_1492 "\n end sound def load  \n"
#undef lit_1493
#define lit_1493 "mono !!--------------------------\n"
#undef lit_1494
#define lit_1494 "menu/saveload/mc/icon.dat"
#undef lit_1495
#define lit_1495 "icon ok\n"
#undef lit_1496
#define lit_1496 "menu/caution/caution.dat"
#undef lit_1497
#define lit_1497 "ptcl/Zoid_eff"
#undef lit_1498
#define lit_1498 "forget partcle \n"
namespace { extern const char lit_1338[26]; }
void fixPut(void)
{
    s32 size;
    s32 total;
    s32 sum;
    u8 *base;

    size = 0x48;
    total = 0;
    total += size;
    fix = (FixData *)fixSt;
    MemCpy(&GameMode, (u8 *)fix + 8, 0x48);
    size = SAVE_REC_SIZE;
    total += size;
    MemCpy(IveSaveFlag, (u8 *)fix + 0x50, SAVE_REC_SIZE);
    total += size;
    MemCpy(IveSave, (u8 *)fix + 0x50 + SAVE_REC_SIZE, SAVE_REC_SIZE);
    total += size;
    MemCpy(IveSave + SAVE_REC_SIZE, (u8 *)fix + 0x50 + 2 * SAVE_REC_SIZE, SAVE_REC_SIZE);
    total += size;
    MemCpy(IveSave + 4 * SAVE_REC_SIZE, (u8 *)fix + 0x50 + 3 * SAVE_REC_SIZE, SAVE_REC_SIZE);
    fix->size = total;
    if ((u32)total >= FIX_SIZE) {
        OSReport(lit_1338, FIX_SIZE, total);
    }
    size = 0;
    sum = 0;
    base = (u8 *)fix + 4;
    for (; size < total; size++) {
        sum += base[size];
    }
    fix->sum = sum;
}
s32 fixGet(void)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) return fixGet_vs3();
#endif
    s32 i = 0x48;
    s32 sum;
    s32 size = 0;
    u8 *p;
    i = 0;
    sum = 0;
    fix = (FixData *)fixt;
    size = fix->size;
    p = (u8 *)fix + 4;
    for (; i < size; i++) {
        sum += p[i];
    }
    ZeroMemory(&GameMode, 0x48);
    ZeroMemory(IveSaveFlag, SAVE_REC_SIZE);
    ZeroMemory(IveSave, SAVE_REC_SIZE);
    ZeroMemory(IveSave + SAVE_REC_SIZE, SAVE_REC_SIZE);
    ZeroMemory(IveSave + 2 * SAVE_REC_SIZE, SAVE_REC_SIZE);
    ZeroMemory(IveSave + 3 * SAVE_REC_SIZE, SAVE_REC_SIZE);
    ZeroMemory(IveSave + 4 * SAVE_REC_SIZE, SAVE_REC_SIZE);
    if (fix->sum != sum) {
        return 0;
    }
    MemCpy((u8 *)fix + 8, &GameMode, 0x48);
    MemCpy((u8 *)fix + 0x50, IveSaveFlag, SAVE_REC_SIZE);
    MemCpy((u8 *)fix + 0x50 + SAVE_REC_SIZE, IveSave, SAVE_REC_SIZE);
    MemCpy((u8 *)fix + 0x50 + 2 * SAVE_REC_SIZE, IveSave + SAVE_REC_SIZE, SAVE_REC_SIZE);
    MemCpy((u8 *)fix + 0x50 + 3 * SAVE_REC_SIZE, IveSave + 4 * SAVE_REC_SIZE, SAVE_REC_SIZE);
    return 1;
}
void fixSave(void)
{
    MemCpy((void *)fixSt, fixt, FIX_SIZE);
    fix = (FixData *)fixSt;
    fix->sum = -1;
}
#pragma force_active on
namespace { __declspec(section ".sdata2") extern const f32 lit_1453[1] = { 0.0f }; }
#pragma force_active off
#pragma readonly_strings off
}
