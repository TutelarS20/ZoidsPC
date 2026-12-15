/* HSD archive conversion: GameCube layout (big-endian, 32-bit pointers) to the port's
   layout (little-endian, 64-bit pointers).

   Output format: the HSD archive format with every field little-endian, the data section
   in the 64-bit layout of the HSD headers, and relocation entries pointing at 8-byte
   pointer slots. header.pad[0] = HSD_PORT_MAGIC, header.pad[1] = HSD_PORT_VERSION. */
#ifndef HSD_CONVERT_H
#define HSD_CONVERT_H

#include <stddef.h>
#include <stdint.h>

#define HSD_PORT_MAGIC 0x4834365Au /* "Z64H" read as little-endian */
#define HSD_PORT_VERSION 1u

typedef struct HsdIssue {
    char key[96];      /* what went wrong, without the file name: used to group issues */
    char detail[160];  /* with offsets */
} HsdIssue;

typedef struct HsdResult {
    uint8_t *out;      /* converted archive (malloc'd), NULL on fatal errors */
    size_t out_size;
    uint32_t nb_reloc_in, nb_reloc_out;
    uint32_t unexplained;   /* source pointers the converter did not reach or understand */
    uint32_t unreachable;   /* of those, outside any object reachable from the roots */
    uint32_t dead;          /* source pointers in dead data (no pointer path from a root) */
    HsdIssue *issues;
    size_t nb_issues;
    int fatal;
} HsdResult;

/* 1 if b looks like a GameCube HSD archive */
int hsd_is_archive(const uint8_t *b, size_t n);
/* converts; always fills res (free with hsd_result_free) */
void hsd_convert(const uint8_t *src, size_t n, HsdResult *res);
void hsd_result_free(HsdResult *res);

#endif
