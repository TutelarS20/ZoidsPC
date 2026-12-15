#include "thp_player.h"

#ifdef ZOIDS_PORT64
/* port64: player.c's flag (the decomp splits this function into its own file) */
extern BOOL THPPlayerInitialized;
#define Initialized THPPlayerInitialized
#else
static BOOL Initialized;
#endif

extern OSMessage PopUsedTextureSet(void);
extern void PushFreeTextureSet(void *tex);

void THPPlayerDrawDone()
{
    GXDrawDone();
    if (Initialized) {
        while (TRUE) {
            void *tex = PopUsedTextureSet();
            if (tex == (void *)0)
                break;
            PushFreeTextureSet(tex);
        }
    }
}
