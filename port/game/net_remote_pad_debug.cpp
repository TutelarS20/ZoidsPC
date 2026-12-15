#include "net_remote_pad_debug.h"
#include "../src/port_debug.h"

namespace {
constexpr unsigned kDropStartSequence = 600;
}

bool zb_debug_drop_remote_pad(unsigned sequence)
{
    const int ticks = port_dbg_int("zb_pad_drop_ticks");
    if (ticks <= 0 || sequence < kDropStartSequence) return false;
    const unsigned elapsed = sequence - kDropStartSequence;
    if (!elapsed || elapsed == static_cast<unsigned>(ticks))
        port_log("ZOIDS BATTLE: join pad %s seq=%u\n", elapsed ? "resume" : "cut", sequence);
    return elapsed < static_cast<unsigned>(ticks);
}

void zb_debug_trace_remote_pad(unsigned tick, unsigned sequence, const PortPad &pad)
{
    if (!port_dbg_int("zb_pad_trace")) return;
    port_log("ZOIDS BATTLE: host pad tick=%u seq=%u pad=%d,%d,%d,%d,%d,%d,%d\n",
             tick, sequence, pad.buttons, pad.stick_x, pad.stick_y,
             pad.substick_x, pad.substick_y, pad.trigger_l, pad.trigger_r);
}
