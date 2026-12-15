#include "net_zoids_pilots.h"
#include "net_zoids.h"
#include "../../include/zoids_battle_starters.h"

static const int pilots[] = {VS3_STARTING_PILOTS};
enum { COUNT = sizeof pilots / sizeof pilots[0] };
_Static_assert((int)COUNT >= (int)ZOIDS_PARTY_CAPACITY, "starter for each seat");

int zoids_pilot_allowed(const GameSaveRecord *catalog, int id)
{
    return id >= 0 && id < 120 && catalog->person_got[id];
}

int zoids_pilot_for_seat(unsigned seat)
{
    return seat < ZOIDS_PARTY_CAPACITY ? pilots[seat] : -1;
}

int zoids_pilot_cycle(const GameSaveRecord *catalog, int id, int step)
{
    const int count = catalog->person_count;
    for (int i = 0; i < count; ++i)
        if (catalog->persons[i] == id) return catalog->persons[(i + count + step % count) % count];
    return -1;
}
