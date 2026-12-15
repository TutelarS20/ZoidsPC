#ifndef NET_REMOTE_PAD_DEBUG_H
#define NET_REMOTE_PAD_DEBUG_H

#include "../include/port_host.h"

bool zb_debug_drop_remote_pad(unsigned sequence);
void zb_debug_trace_remote_pad(unsigned tick, unsigned sequence, const PortPad &pad);

#endif
