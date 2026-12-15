#include "net_zoids_progress.h"
#include <string.h>

enum { WINS = 0, LOSSES = 4, DRAWS = 8, SECONDS = 12, STATUS = 16, RESERVED, FLAGS };

void zoids_progress_encode(uint8_t *out, const ZoidsProgress *p)
{
    zoids_put32(out + WINS, p->wins);
    zoids_put32(out + LOSSES, p->losses);
    zoids_put32(out + DRAWS, p->draws);
    zoids_put32(out + SECONDS, p->seconds);
    out[STATUS] = p->status;
    out[RESERVED] = 0;
    memcpy(out + FLAGS, p->flags, sizeof p->flags);
}

int zoids_progress_decode(ZoidsProgress *p, const uint8_t *in)
{
    if (in[RESERVED] || in[STATUS] & ~(ZOIDS_PROGRESS_ARENA_BLOCKED | ZOIDS_PROGRESS_SAVE_FAILED) ||
        zoids_get32(in + SECONDS) > INT32_MAX) return 0;
    p->wins = zoids_get32(in + WINS);
    p->losses = zoids_get32(in + LOSSES);
    p->draws = zoids_get32(in + DRAWS);
    p->seconds = zoids_get32(in + SECONDS);
    p->status = in[STATUS];
    memcpy(p->flags, in + FLAGS, sizeof p->flags);
    return 1;
}
