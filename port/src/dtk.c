/* DTK (DVD streaming audio) decoder. Block layout: byte 0 is the left channel's header,
   byte 1 the right one's (high nibble: predictor 0-3, low nibble: shift), bytes 2-3 repeat
   them, and bytes 4-31 hold one sample per channel each (left in the low nibble). The
   predictor works on values with 6 fraction bits, as the hardware's stream decoder does. */
#include "dtk.h"

static int16_t decode(int32_t nibble, int32_t header, int32_t *hist)
{
    int32_t p = 0;
    switch (header >> 4) {
    case 1:
        p = hist[0] * 0x3c;
        break;
    case 2:
        p = hist[0] * 0x73 - hist[1] * 0x34;
        break;
    case 3:
        p = hist[0] * 0x62 - hist[1] * 0x37;
        break;
    default:
        break;
    }
    p = (p + 0x20) >> 6;
    if (p < -0x200000)
        p = -0x200000;
    if (p > 0x1fffff)
        p = 0x1fffff;
    int32_t cur = ((int32_t)(int16_t)(nibble << 12) >> (header & 0xf)) * 64 + p;
    hist[1] = hist[0];
    hist[0] = cur;
    cur >>= 6;
    if (cur < -0x8000)
        cur = -0x8000;
    if (cur > 0x7fff)
        cur = 0x7fff;
    return (int16_t)cur;
}

void dtk_decode_block(DtkState *st, const uint8_t block[DTK_BLOCK_BYTES], int16_t out[DTK_BLOCK_SAMPLES * 2])
{
    for (int i = 0; i < DTK_BLOCK_SAMPLES; i++) {
        uint8_t b = block[4 + i];
        out[i * 2] = decode(b & 0xf, block[0], st->hist[0]);
        out[i * 2 + 1] = decode(b >> 4, block[1], st->hist[1]);
    }
}
