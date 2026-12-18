#include <assert.h>
#include "vs3_pilot_roster.h"
#include "../src/net_zoids_pilots.h"
#include "../src/net_zoids.h"
#include "../../include/zoids_battle_starters.h"

int main(void)
{
    GameSaveRecord damaged = {0};
    damaged.person_count = 6;
    damaged.persons[0] = damaged.persons[5] = -1;
    damaged.persons[1] = 4;
    damaged.persons[2] = 120;
    damaged.persons[3] = 119;
    damaged.persons[4] = 75;
    vs3_compact_pilots(&damaged);
    assert(damaged.person_count == 3 && damaged.persons[0] == 4);
    assert(damaged.persons[1] == 119 && damaged.persons[2] == 75);
    assert(damaged.persons[3] == -1 && damaged.persons[5] == -1);
    damaged.person_count = -1;
    vs3_compact_pilots(&damaged);
    assert(damaged.person_count == 0);
    for (int i = 0; i < 120; ++i) damaged.persons[i] = (s8)i;
    damaged.person_count = 127;
    vs3_compact_pilots(&damaged);
    assert(damaged.person_count == 120 && damaged.persons[119] == 119);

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
