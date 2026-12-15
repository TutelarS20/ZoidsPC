#include "types.h"
extern s32 TEA_USBFileR2(char *name);
void *sReadFileUSB(char *name)
{
    return (void *)(sptr)TEA_USBFileR2(name); /* port64: returns 0 (stub) */
}
