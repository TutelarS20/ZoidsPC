extern "C" {
#pragma readonly_strings on
#pragma dont_inline on
#pragma bool off
#include "sub_unit_internal.h"

#ifdef ZOIDS_PORT64
extern void port_vs3_loading_frame(void (*capture)(void));
s32 TEA_SoundSfxLoad_vs3(char *name, s16 id)
{
    char path[80];
    sReadPre();
    sprintf(path, "%s.sam", name);
    OSReport("sound SFX load [%s] \n", path);
    if (!fexist(path)) return 0;
    if (!sFileLenAlloc(path)) {
        OSReport("sam  out of memory %s\n", path);
        return 0;
    }
    if (HSD_AudioSFXLoad(name, id) == 1) {
        // PORT: the original tests == 0 (a no-op on GC, where the read is still busy here); port reads finish synchronously, so wait while busy instead.
        while (HSD_AudioSFXLoadCheck() != 0) {
            sReadPre();
            port_vs3_loading_frame(0);
        }
        strcpy(TeaSfxNamePush[TeaSoundSfxLoadNum].name, name);
        TeaSfxNamePush[TeaSoundSfxLoadNum].id = id;
        TeaSfxNamePush[TeaSoundSfxLoadNum].flag = 1;
        ++TeaSoundSfxLoadNum;
        TeaSfxNamePush[TeaSoundSfxLoadNum].flag = 0;
        OSReport("SE Load Num=%d fn=%s\n", TeaSoundSfxLoadNum, path);
    }
    return 1;
}
#endif
#pragma readonly_strings off
}
