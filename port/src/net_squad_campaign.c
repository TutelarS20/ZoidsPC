#include "net_squad_progress.h"
#include "zoids_battle_spec.h"

// Legacy completed saves stopped at stage ten. Native VS III starts the
// next run at stage zero with the same BP, fleet and equipment.
void squad_resume(SquadProgress *p)
{
    if (p->stage != ZOIDS_BATTLE_STAGES) return;
    p->stage = p->ranked = p->rank_sum = p->variant = 0;
}

unsigned squad_final_rank(const SquadProgress *p, unsigned rank)
{
    if (p->stage != ZOIDS_BATTLE_STAGES - 1) return 0;
    const unsigned average = (p->rank_sum + rank) / (p->ranked + 1);
    return average ? average : 1;
}
