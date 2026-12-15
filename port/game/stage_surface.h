#ifndef PORT_STAGE_SURFACE_H
#define PORT_STAGE_SURFACE_H

#include "../include/port_drift.h"

/* Rows end at exclusive Z coordinates. Each shared row is a sequence of
   (exclusive X end << 3) | material, terminated by the edge of the grid. */
typedef struct { unsigned short end, first; } SurfaceRow;
typedef struct { unsigned short first, count, background; } SurfaceMap;
#include "stage_surfaces.inc"

static int stage_surface_at(unsigned stage, float x, float z)
{
    if (stage >= sizeof surface_maps / sizeof surface_maps[0] || !surface_maps[stage].count)
        return DRIFT_SOIL;
    const SurfaceMap *map = &surface_maps[stage];
    float col = x / SURFACE_CELL + SURFACE_SIZE / 2;
    float row = z / SURFACE_CELL + SURFACE_SIZE / 2;
    if (!(col >= 0 && col < SURFACE_SIZE && row >= 0 && row < SURFACE_SIZE))
        return map->background;
    unsigned lo = map->first, hi = lo + map->count;
    while (lo < hi) {
        unsigned mid = (lo + hi) / 2;
        if (surface_rows[mid].end <= (unsigned)row) lo = mid + 1;
        else hi = mid;
    }
    const unsigned short *span = &surface_spans[surface_rows[lo].first];
    while ((*span >> 3) <= (unsigned)col) ++span;
    return *span & 7;
}

#endif
