/* Data the Dolphin SDK provides to the game (values from zoidR.elf). */
#include <stdint.h>

#include "port.h"

/* bus clock: OSGetTime() ticks run at __OSBusClock / 4 (40.5 MHz on the GameCube); the
   port's OSGetTime keeps the same tick rate so the game's time math stays unchanged */
uint32_t __OSBusClock = 162000000u;

/* current OS heap handle (OSSetCurrentHeap); -1 = none */
volatile int32_t __OSCurrHeap = -1;

/* "fix" save region: on the GameCube a fixed block at the top of RAM (0x811EFF00 ..
   0x811FFFFC) that survives a soft reset; the game copies settings there (0x6A90 bytes)
   and reads them back after OSResetSystem */
static _Alignas(32) uint8_t fix_region[0x811FFFFC - 0x811EFF00 + 4];
void *fixSt = fix_region;
void *fixEd = fix_region + sizeof(fix_region) - 4;

/* GXRenderModeObj (same field types as the SDK's, so the same layout: 0x3C bytes) */
typedef struct PortRenderMode {
    uint32_t viTVmode;
    uint16_t fbWidth, efbHeight, xfbHeight, viXOrigin, viYOrigin, viWidth, viHeight;
    uint32_t xFBmode;
    uint8_t field_rendering, aa;
    uint8_t sample_pattern[12][2];
    uint8_t vfilter[7];
} PortRenderMode;
_Static_assert(sizeof(PortRenderMode) == 0x3C, "GXRenderModeObj size");

/* NTSC 640x480, interlaced, double-strike filter */
PortRenderMode GXNtsc480IntDf = {
    0, 640, 480, 480, 40, 0, 640, 480, 1, 0, 0,
    { { 6, 6 }, { 6, 6 }, { 6, 6 }, { 6, 6 }, { 6, 6 }, { 6, 6 },
      { 6, 6 }, { 6, 6 }, { 6, 6 }, { 6, 6 }, { 6, 6 }, { 6, 6 } },
    { 8, 8, 10, 12, 10, 8, 8 },
};
