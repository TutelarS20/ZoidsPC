#include "net_zoids_wire.h"
#include "port_host.h"

int zoids_result_valid(const ZoidsBattleResult *r)
{
    if (!r || r->outcome < ZOIDS_RESULT_DRAW || r->outcome > ZOIDS_RESULT_VICTORY)
        return 0;
    if (r->reason != ZOIDS_RESULT_ELIMINATION &&
        (r->reason != ZOIDS_RESULT_TIMEOUT || r->outcome != ZOIDS_RESULT_DRAW ||
         r->remaining_ticks))
        return 0;
    const uint64_t sum = (uint64_t)r->time_bp + r->host_hp_bp + r->join_hp_bp +
                         r->bonus_bp[0] + r->bonus_bp[1];
    return r->time_bp <= ZOIDS_RESULT_MAX_TIME_BP && sum == r->total_bp &&
           r->rank <= 5 && r->campaign_rank <= 5 &&
           (r->outcome == ZOIDS_RESULT_VICTORY
                ? ((!sum && !r->campaign_rank) || r->rank != 0)
                : (!sum && !r->rank && !r->campaign_rank));
}

void zoids_result_encode(uint8_t *out, const ZoidsBattleResult *r)
{
    const uint32_t words[] = {r->elapsed_ticks, r->remaining_ticks, r->time_bp,
                             r->host_hp_bp, r->join_hp_bp, r->bonus_bp[0],
                             r->bonus_bp[1], r->total_bp};
    out[0] = (uint8_t)r->outcome;
    out[1] = (uint8_t)r->reason;
    for (unsigned i = 0; i < sizeof words / sizeof *words; ++i)
        zoids_put32(out + 2 + 4 * i, words[i]);
    out[ZOIDS_WIRE_RESULT_BP_END] = r->rank;
    out[ZOIDS_WIRE_RESULT_BP_END + 1] = r->campaign_rank;
}

int zoids_result_decode(ZoidsBattleResult *r, const uint8_t *in)
{
    uint32_t *words[] = {&r->elapsed_ticks, &r->remaining_ticks, &r->time_bp,
                         &r->host_hp_bp, &r->join_hp_bp, &r->bonus_bp[0],
                         &r->bonus_bp[1], &r->total_bp};
    r->outcome = (ZoidsNetResult)in[0];
    r->reason = (ZoidsResultReason)in[1];
    for (unsigned i = 0; i < sizeof words / sizeof *words; ++i)
        *words[i] = zoids_get32(in + 2 + 4 * i);
    r->rank = in[ZOIDS_WIRE_RESULT_BP_END];
    r->campaign_rank = in[ZOIDS_WIRE_RESULT_BP_END + 1];
    return zoids_result_valid(r);
}

void zoids_result_log(const ZoidsBattleResult *r, unsigned attempt, int player)
{
    port_log("ZOIDS BATTLE: %s result panel attempt=%u outcome=%u reason=%u "
             "elapsed=%u remaining=%u bp=%u,%u,%u,%u,%u total=%u\n",
             player ? "join" : "host", attempt, (unsigned)r->outcome, (unsigned)r->reason,
             r->elapsed_ticks, r->remaining_ticks, r->time_bp, r->host_hp_bp,
              r->join_hp_bp, r->bonus_bp[0], r->bonus_bp[1], r->total_bp);
    port_log("ZOIDS BATTLE: %s campaign result attempt=%u rank=%u campaign_rank=%u\n",
             player ? "join" : "host", attempt, r->rank, r->campaign_rank);
}
