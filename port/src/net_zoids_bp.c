#include "net_zoids_rewards.h"

void zoids_bp_rows(s32 rows[ZOIDS_BP_ROWS], s32 ticks, s32 leader_hp,
                   s32 partner_hp, s32 leader_bonus, s32 leader_bonus2)
{
    enum { BP_PER_SECOND = 10 };
    s32 time = ticks > 0 ? ticks / ZOIDS_RESULT_TICKS_PER_SECOND * BP_PER_SECOND : 0;
    rows[0] = time > ZOIDS_RESULT_MAX_TIME_BP ? ZOIDS_RESULT_MAX_TIME_BP : time;
    rows[1] = leader_hp;
    rows[2] = partner_hp;
    rows[3] = leader_bonus;
    rows[4] = leader_bonus2;
}
