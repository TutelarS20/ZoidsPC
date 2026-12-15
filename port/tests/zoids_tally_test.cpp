#include <cassert>
#include "../src/port_online_result.h"

static unsigned sounds;
extern "C" int SeOn(int id)
{
    assert(id == 0x57);
    ++sounds;
    return 0;
}

static PortOnlineResult sample(unsigned frame, ZoidsNetResult outcome = ZOIDS_RESULT_VICTORY, bool skip = false, bool done = false)
{
    PortOnlineResult result{};
    auto &r = result.battle;
    r.outcome = outcome;
    r.time_bp = 5950;
    r.host_hp_bp = 1200;
    r.join_hp_bp = 921;
    r.bonus_bp[0] = 10;
    r.bonus_bp[1] = 2;
    r.total_bp = 8083;
    r.rank = 4;
    result.show_rank = done;
    zoids_tally_step(&result, frame, skip);
    assert(r.total_bp == 8083 && r.rank == 4);
    return result;
}

int main()
{
    assert(!sample(1).tally_frame);
    assert(!sample(89).tally_frame);
    assert(sample(90).tally_frame == 1);
    assert(!sample(149).shown[5]);
    assert(sample(150).shown[5] == 22);
    const auto done = sample(1339);
    assert(done.shown[5] == 8083 && !done.show_rank);
    assert(!sample(1399).show_rank);
    assert(sample(1400).show_rank && sounds == 1);
    assert(sample(1401, ZOIDS_RESULT_VICTORY, false, true).show_rank && sounds == 1);
    assert(!sample(1).tally_frame);
    for (unsigned frame = 2; frame < 1400; ++frame)
        assert(!sample(frame).show_rank);
    assert(sample(1400).show_rank && sounds == 2);
    assert(!sample(149, ZOIDS_RESULT_VICTORY, true).show_rank);
    assert(sample(150).can_skip);
    const auto skip = sample(151, ZOIDS_RESULT_VICTORY, true);
    assert(skip.show_rank && !skip.can_skip && skip.shown[5] == 8083 && sounds == 3);
    const auto after = sample(152, ZOIDS_RESULT_VICTORY, false, true);
    assert(after.show_rank && after.shown[5] == 8083 && sounds == 3);
    assert(!sample(1500, ZOIDS_RESULT_DEFEAT, true).tally_frame);
    assert(!sample(1500, ZOIDS_RESULT_DRAW).tally_frame);
}
