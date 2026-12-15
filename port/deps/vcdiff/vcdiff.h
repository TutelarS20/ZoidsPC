/* SPDX-License-Identifier: MIT */
#ifndef ZOIDS_VCDIFF_H
#define ZOIDS_VCDIFF_H

#include <stdint.h>
#include <stdio.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Decode an uncompressed, default-code-table VCDIFF patch using source windows
   and optional xdelta3 Adler-32 checksums. Streams must be binary and start at
   offset zero. Returns an error string (NULL on success). The progress callback
   returns zero to cancel. The caller owns and closes all three streams. */
const char *vcdiff_decode(FILE *source, FILE *patch, FILE *output, uint64_t output_limit,
                          int (*progress)(uint64_t patch_bytes, void *user), void *user);

#ifdef __cplusplus
}
#endif
#endif
