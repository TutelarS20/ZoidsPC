/* Decodes a DTK stream (.adp) to a 16-bit stereo 48 kHz WAV and prints its statistics:
     zoids_dtk2wav <in.adp> [out.wav]
   A well-formed voice file decodes without clipping runs and has silence at the ends. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#include "dtk.h"

static void put32(FILE *f, unsigned v) { fputc(v & 255, f), fputc(v >> 8 & 255, f), fputc(v >> 16 & 255, f), fputc(v >> 24, f); }
static void put16(FILE *f, unsigned v) { fputc(v & 255, f), fputc(v >> 8 & 255, f); }

int main(int argc, char **argv)
{
    if (argc < 2) {
        fprintf(stderr, "usage: zoids_dtk2wav <in.adp> [out.wav]\n");
        return 2;
    }
    FILE *f = fopen(argv[1], "rb");
    if (!f)
        return perror(argv[1]), 1;
    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    fseek(f, 0, SEEK_SET);
    unsigned char *data = malloc((size_t)size);
    if (!data || fread(data, 1, (size_t)size, f) != (size_t)size)
        return fprintf(stderr, "read failed\n"), 1;
    fclose(f);
    long blocks = size / DTK_BLOCK_BYTES, frames = blocks * DTK_BLOCK_SAMPLES;
    short *pcm = malloc((size_t)frames * 4);
    DtkState st;
    memset(&st, 0, sizeof st);
    for (long b = 0; b < blocks; b++)
        dtk_decode_block(&st, data + b * DTK_BLOCK_BYTES, pcm + b * DTK_BLOCK_SAMPLES * 2);
    double sum = 0;
    int peak = 0;
    long clipped = 0;
    for (long i = 0; i < frames * 2; i++) {
        int v = pcm[i] < 0 ? -pcm[i] : pcm[i];
        peak = v > peak ? v : peak;
        clipped += v >= 32767;
        sum += (double)pcm[i] * pcm[i];
    }
    printf("%s: %ld frames (%.2f s), peak %d, rms %.0f, clipped %ld\n", argv[1], frames, frames / (double)DTK_RATE, peak,
           sqrt(sum / (double)(frames * 2)), clipped);
    if (argc > 2) {
        FILE *o = fopen(argv[2], "wb");
        if (!o)
            return perror(argv[2]), 1;
        fwrite("RIFF", 1, 4, o), put32(o, 36 + (unsigned)frames * 4), fwrite("WAVEfmt ", 1, 8, o);
        put32(o, 16), put16(o, 1), put16(o, 2), put32(o, DTK_RATE), put32(o, DTK_RATE * 4), put16(o, 4), put16(o, 16);
        fwrite("data", 1, 4, o), put32(o, (unsigned)frames * 4);
        fwrite(pcm, 4, (size_t)frames, o);
        fclose(o);
    }
    return 0;
}
