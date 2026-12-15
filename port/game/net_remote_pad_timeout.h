#ifndef NET_REMOTE_PAD_TIMEOUT_H
#define NET_REMOTE_PAD_TIMEOUT_H

#include "../include/port_host.h"

class NetRemotePadTimeout {
public:
    bool accept(unsigned sequence, const PortPad &pad);
    PortPad step();
    unsigned sequence() const { return sequence_; }

private:
    unsigned sequence_ = 0;
    unsigned ticks_left_ = 0;
    PortPad pad_ = {};
};

#endif
