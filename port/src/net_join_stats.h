#pragma once
#include <stdint.h>

/* Game thread owns all counters. The renderer only reads the published line. */
typedef struct {
    uint32_t highest, received, duplicates, reordered;
    uint64_t seen;
} NetDelivery;

static inline void net_delivery_record(NetDelivery *d, uint32_t seq)
{
    if (!seq) return;
    if (seq > d->highest) {
        uint32_t advance = seq - d->highest;
        d->seen = advance < 64 ? d->seen << advance : 0;
        d->highest = seq;
    } else {
        uint32_t age = d->highest - seq;
        if (age >= 64) return;
        if (d->seen & (UINT64_C(1) << age)) {
            ++d->duplicates;
            return;
        }
        ++d->reordered;
    }
    d->seen |= UINT64_C(1) << (d->highest - seq);
    ++d->received;
}

int net_join_rtt(void);
void net_join_begin(int version);
void net_join_event(const char *event, unsigned revision, unsigned attempt);
void net_join_end(int reason);
uint32_t net_join_poll(uint64_t now);
void net_join_receive(uint32_t seq);
void net_join_pong(uint32_t id, uint32_t highest, uint32_t received);
