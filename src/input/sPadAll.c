#include "types.h"
#ifdef ZOIDS_PORT64
#include "../../port/src/port_game.h"
#endif

typedef struct PadState3 {
    s8 connected;
    s8 previous_connected;
    u8 reserved_02[2];
    u32 buttons;
    s32 field_08;
    s32 reset_hold_frames;
    u8 reserved_10[0x74];
    s8 rumble;
    s8 previous_rumble;
    u8 reserved_86[2];
} PadState3;

extern PadState3 *sPad3;
extern PadState3 *sPad4;
extern s32 (*sPad4dbgFunc)(void);
extern s32 reset2;
#ifdef ZOIDS_PORT64
s32 noPush;
s32 df999;
#else
extern s32 noPush;
extern s32 df999;
#endif
extern s32 sPadResetSTOP;
extern s32 sPad4dbgMenu(void);
extern void dInt(void);
extern void HSD_PadRenewStatus(void);
extern void sPadGet1(s32 port);
extern s32 IsReset(void);
extern void TEA_HotReset(u32 code);

#ifdef ZOIDS_PORT64
static void sPadAll_vs3(void)
{
    s32 i;
    s32 reset;

    dInt();
    HSD_PadRenewStatus();
    for (i = 0; i < 4; i++) {
        sPadGet1(i);
    }
    noPush++;
    if (sPad4->connected == 0) {
        sPad4dbgFunc = 0;
    } else if (sPad4->previous_connected == 0) {
        sPad4dbgFunc = sPad4dbgMenu;
        df999 = 0;
    }
    sPad3->reset_hold_frames = 0;
    sPad4->reset_hold_frames = 0;
    if (IsReset() != 0) {
        reset2 = 1;
    } else {
        if (sPadResetSTOP != 0) {
            reset2 = 0;
        }
        if (reset2 != 0) {
            reset2 = 0;
            TEA_HotReset(0);
        }
    }
}
#endif

void sPadAll(void)
{
    s32 i;
    s32 reset;

#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { sPadAll_vs3(); return; }
#endif
    dInt();
    HSD_PadRenewStatus();
    for (i = 0; i < 2; i++) {
        sPadGet1(i);
    }
    if (sPad4->connected == 0) {
        sPad4dbgFunc = 0;
    } else if (sPad4->previous_connected == 0) {
        sPad4dbgFunc = sPad4dbgMenu;
    }
    sPad3->reset_hold_frames = 0;
    sPad4->reset_hold_frames = 0;
    if (IsReset() != 0) {
        reset2 = 1;
    } else {
        if (sPadResetSTOP != 0) {
            reset2 = 0;
        }
        if (reset2 != 0) {
            reset2 = 0;
            TEA_HotReset(0);
        }
    }
}
