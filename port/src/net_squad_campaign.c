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

// VS III batFlag marks one bit per battle, starting at system flag 10.
// The host draws once in Battle Entry. The final four records are B036-B039.
unsigned squad_auto_variant(const SquadProgress *p, unsigned preferred, unsigned roll)
{
    const unsigned final = (ZOIDS_BATTLE_STAGES - 1) * ZOIDS_BATTLE_VARIANTS;
    unsigned pending[ZOIDS_BATTLE_VARIANTS], count = 0;
    for (unsigned variant = 0; variant < ZOIDS_BATTLE_VARIANTS; ++variant) {
        const unsigned record = final + variant;
        if (!((uint8_t)p->flags[10 + record / 8] & (1u << (record % 8))))
            pending[count++] = variant;
    }
    if (count == ZOIDS_BATTLE_VARIANTS) return preferred;
    if (count) return pending[roll % count];
    // All cleared. Choose a nonzero offset from the last completed route.
    return (p->variant + 1 + roll % (ZOIDS_BATTLE_VARIANTS - 1)) % ZOIDS_BATTLE_VARIANTS;
}
