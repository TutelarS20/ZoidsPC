#include <assert.h>
#include <stdio.h>
#include "../game/stage_surface.h"

#define COUNT(a) (sizeof(a) / sizeof((a)[0]))

/* Check every compressed range and both sides of each lookup boundary. */
int main(void)
{
    int stages = 0, mixed = 0;
    unsigned materials = 0;
    for (unsigned stage = 0; stage < COUNT(surface_maps); ++stage) {
        const SurfaceMap *m = &surface_maps[stage];
        if (!m->count) continue;
        assert(m->first + m->count <= COUNT(surface_rows));
        assert(m->background < DRIFT_SURFACES);
        ++stages;
        unsigned mask = 0, z = 0;
        for (unsigned i = m->first; i < m->first + m->count; ++i) {
            const SurfaceRow *r = &surface_rows[i];
            assert(z < r->end && r->end <= SURFACE_SIZE);
            unsigned x = 0;
            for (unsigned j = r->first; x < SURFACE_SIZE; ++j) {
                assert(j < COUNT(surface_spans));
                int kind = surface_spans[j] & 7;
                unsigned end = surface_spans[j] >> 3;
                assert(x < end && end <= SURFACE_SIZE && kind < DRIFT_SURFACES);
                float left = ((int)x - SURFACE_SIZE/2)*SURFACE_CELL;
                float top = ((int)z - SURFACE_SIZE/2)*SURFACE_CELL;
                assert(stage_surface_at(stage, left, top) == kind);
                assert(stage_surface_at(stage, ((int)end-SURFACE_SIZE/2)*SURFACE_CELL-0.5f,
                                        (r->end-SURFACE_SIZE/2)*SURFACE_CELL-0.5f) == kind);
                mask |= 1u << kind;
                x = end;
            }
            z = r->end;
        }
        assert(z == SURFACE_SIZE);
        if (mask & (mask-1)) ++mixed;
        materials |= mask;
    }
    assert(stages == 116 && materials == (1u << DRIFT_SURFACES)-1);
    assert(stage_surface_at(4, 622, 799) == DRIFT_ROAD);
    assert(stage_surface_at(6, -500, 700) == DRIFT_GRASS);
    assert(stage_surface_at(26, 0, 0) == DRIFT_SAND);
    assert(stage_surface_at(56, 0, 0) == DRIFT_ROAD);
    assert(stage_surface_at(56, 100, 0) == DRIFT_SAND);
    assert(stage_surface_at(71, -180, 154) == DRIFT_ROCK);
    assert(stage_surface_at(71, 0, 0) == DRIFT_SNOW);
    assert(stage_surface_at(127, 0, 0) == DRIFT_ROCK);
    assert(stage_surface_at(1000, 0, 0) == DRIFT_SOIL);
    printf("Contact surfaces passed: %d stages, %d mixed, %zu bytes\n", stages, mixed,
           sizeof surface_maps + sizeof surface_rows + sizeof surface_spans);
    return 0;
}
