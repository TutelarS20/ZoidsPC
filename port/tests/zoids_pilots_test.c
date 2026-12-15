#include <assert.h>
#include "../src/net_zoids_pilots.h"
#include "../src/net_zoids.h"
#include "../../include/zoids_battle_starters.h"

int main(void)
{
    const int starters[] = {VS3_STARTING_PILOTS};
    for (unsigned seat = 0; seat < ZOIDS_PARTY_CAPACITY; ++seat)
        assert(zoids_pilot_for_seat(seat) == starters[seat]);
    assert(zoids_pilot_for_seat(ZOIDS_PARTY_CAPACITY) == -1);
    GameSaveRecord catalog = {0};
    for (unsigned i = 0; i < sizeof starters / sizeof starters[0]; ++i) {
        catalog.persons[catalog.person_count++] = starters[i];
        catalog.person_got[starters[i]] = 1;
    }
    int pilot = starters[0];
    for (unsigned i = 0; i < sizeof starters / sizeof starters[0]; ++i) {
        assert(zoids_pilot_allowed(&catalog, pilot) && pilot == starters[i]);
        int next = zoids_pilot_cycle(&catalog, pilot, 1);
        assert(zoids_pilot_cycle(&catalog, next, -1) == pilot);
        pilot = next;
    }
    assert(pilot == starters[0] && zoids_pilot_cycle(&catalog, pilot, -1) == 61);
    assert(!zoids_pilot_allowed(&catalog, -1) && !zoids_pilot_allowed(&catalog, 256));
    assert(zoids_pilot_cycle(&catalog, 255, 1) == -1);
    assert(!zoids_pilot_allowed(&catalog, 33));
    catalog.persons[catalog.person_count++] = 33;
    catalog.person_got[33] = 1;
    assert(zoids_pilot_allowed(&catalog, 33));
    assert(zoids_pilot_cycle(&catalog, 61, 1) == 33);
    assert(zoids_pilot_cycle(&catalog, 33, 1) == 0);
    return 0;
}
