/* GameCube DVD streaming audio (DTK / .adp): 32-byte blocks of 28 stereo samples, 4-bit
   ADPCM. No SDL dependency (decoding only). */
#ifndef ZOIDS_DTK_H
#define ZOIDS_DTK_H
#include <stdint.h>

#define DTK_BLOCK_BYTES 32
#define DTK_BLOCK_SAMPLES 28
#define DTK_RATE 48000 /* AIInit sets the stream sample rate to 48 kHz; the game never changes it */

typedef struct DtkState {
    int32_t hist[2][2]; /* per channel: last two decoded values (with 6 fraction bits) */
} DtkState;

/* one block to 28 interleaved stereo frames (left, right) */
void dtk_decode_block(DtkState *st, const uint8_t block[DTK_BLOCK_BYTES], int16_t out[DTK_BLOCK_SAMPLES * 2]);

#endif
