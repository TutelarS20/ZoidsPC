#include "types.h"
#ifdef ZOIDS_PORT64
#include "../../port/src/port_game.h"
extern s32 SE_TableList[357];
extern s16 TEA_BGMMAXNUM;

/* Fills all 357 entries of VS III's SE_TableList at 0x8013a480. */
static void vs3_InitSeTable(void)
{
    s32 i;
    SE_TableList[0] = -1;
    for (i = 1; i <= 175; ++i)
        SE_TableList[i] = 319 + i;
    for (; i < 256; ++i)
        SE_TableList[i] = -1;
    for (; i < 346; ++i)
        SE_TableList[i] = 495 + i - 256;
    SE_TableList[346] = 319;
    for (i = 347; i < 357; ++i)
        SE_TableList[i] = -1;
}
#endif

extern u8 TeaSoundSfxLoadNum;
extern void sReadPre(void);
extern void HSD_AudioSFXPop(void);
extern void TEA_SoundSfxLoad(char *path, s32 group);

void TEA_SoundDefLoad(void)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3)
    {
        vs3_InitSeTable();
        TEA_BGMMAXNUM = 0x45;
    }
#endif
    sReadPre();
    for (;;) {
        if (TeaSoundSfxLoadNum == 0)
            break;
        HSD_AudioSFXPop();
        TeaSoundSfxLoadNum--;
    }
    TEA_SoundSfxLoad("audio/se/se", 8);
#ifdef ZOIDS_PORT64
    if (!PORT_IS_VS3)
#endif
    TeaSoundSfxLoadNum = 1;
}
