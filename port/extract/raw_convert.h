/* Converters for the game's non-HSD binary files (big-endian on the disc). Each converts a
   whole file in place to little-endian; layouts stay the same unless noted per format. */
#ifndef ZOIDS_RAW_CONVERT_H
#define ZOIDS_RAW_CONVERT_H

#include <stddef.h>

typedef enum RawResult {
    RAW_NOT_HANDLED = 0, /* not a format this module knows: copy unchanged */
    RAW_CONVERTED = 1,
    RAW_FAILED = -1      /* known format, but the contents do not check out (see err) */
} RawResult;

/* which game's files are converted; extract_main sets it (--game, or auto from sys/boot.bin).
   Zoids VS III (GZVJ) uses the same formats, but a few files grew (see convert_mg / pa / ai). */
typedef enum RawGame {
    RAW_GAME_BL = 0,  /* Zoids Battle Legends / VS II */
    RAW_GAME_VS3 = 1  /* Zoids VS III */
} RawGame;
extern RawGame raw_game;

/* rel: path relative to the disc's files/ ('/'-separated); buf/size: the file, converted in
   place, unless the converter sets *out (malloc'd, *out_size bytes) because the size changes */
RawResult raw_convert(const char *rel, unsigned char *buf, size_t size, unsigned char **out, size_t *out_size,
                      const char **kind, char *err, size_t err_size);

#endif
