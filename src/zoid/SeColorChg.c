#include "audio.h"

#ifdef ZOIDS_PORT64
/* port64: SeOn takes an s32 (src/zoid/SeOn.c); declared u16 here, an optimized x64 build sets
   only the low 16 bits of the argument register and SeOn indexes its table with the rest */
extern s32 SeOn(s32 id);
#else
extern void SeOn(u16 id);
#endif

void SeColorChg(void)
{
    SeOn(0x70);
}
