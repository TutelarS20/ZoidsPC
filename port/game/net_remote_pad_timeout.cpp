#include "net_remote_pad_timeout.h"

namespace {
constexpr unsigned kRemotePadTimeoutTicks = 24; // 400 ms at 60 Hz
}

bool NetRemotePadTimeout::accept(unsigned sequence, const PortPad &pad)
{
    if (sequence <= sequence_) return false;
    sequence_ = sequence;
    pad_ = pad;
    ticks_left_ = kRemotePadTimeoutTicks;
    return true;
}

PortPad NetRemotePadTimeout::step()
{
    // The first step consumes the fresh sample; the 24th dry step is neutral.
    if (!ticks_left_) return {};
    --ticks_left_;
    return pad_;
}
