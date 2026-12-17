#pragma once
#include "../include/port_host.h"

// The legacy wire repeats four samples. Retain the newest four sequence
// positions across polls and consume each at most once, oldest first.
struct BattleSample { unsigned seq; PortPad pad; };

class BattleCommands {
    BattleSample slots[4] = {};
    unsigned newest = 0;
    unsigned consumed = 0;
public:
    void offer(BattleSample sample)
    {
        if (sample.seq <= consumed) return;
        if (sample.seq > newest) newest = sample.seq;
        if (newest - sample.seq >= 4) return;
        auto &slot = slots[sample.seq % 4];
        if (slot.seq != sample.seq) slot = sample;
    }

    BattleSample take()
    {
        BattleSample next = {};
        for (const auto &s : slots)
            if (s.seq > consumed && newest - s.seq < 4 && (!next.seq || s.seq < next.seq))
                next = s;
        if (next.seq) consumed = next.seq;
        next.pad.buttons &= 0xfff;
        return next;
    }
};
