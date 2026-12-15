#ifdef ZOIDS_PORT64
extern "C" {
#include "zoid_vs3.h"

static struct {
    const void *key;
    ZoidVs3Ext ext;
} vs3_zoids[16];

ZoidVs3Ext *zoid_vs3(const void *zoid)
{
    s32 i, free_slot = -1;
    for (i = 0; i < 16; ++i) {
        if (vs3_zoids[i].key == zoid)
            return &vs3_zoids[i].ext;
        if (vs3_zoids[i].key == 0 && free_slot < 0)
            free_slot = i;
    }
    if (free_slot < 0 || zoid == 0)
        return 0;
    vs3_zoids[free_slot].key = zoid;
    vs3_zoids[free_slot].ext = {};
    return &vs3_zoids[free_slot].ext;
}

void zoid_vs3_reset(void)
{
    for (s32 i = 0; i < 16; ++i) {
        vs3_zoids[i].key = 0;
        vs3_zoids[i].ext = {};
    }
}
}
#endif
