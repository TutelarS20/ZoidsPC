#pragma once

#include "net_zoids_wire.h"

enum {
    ZOIDS_PROGRESS_BYTES = 4 * 4 + 2 + ZOIDS_CAMPAIGN_FLAG_BYTES,
    ZOIDS_PROGRESS_ARENA_BLOCKED = 1, ZOIDS_PROGRESS_SAVE_FAILED = 2
};

typedef struct ZoidsProgress {
    uint32_t wins, losses, draws, seconds;
    uint8_t status;
    int8_t flags[ZOIDS_CAMPAIGN_FLAG_BYTES];
} ZoidsProgress;

void zoids_progress_encode(uint8_t *out, const ZoidsProgress *progress);
int zoids_progress_decode(ZoidsProgress *progress, const uint8_t *in);
