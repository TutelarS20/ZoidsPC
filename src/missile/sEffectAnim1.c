#include "missile.h"
#include "jobj.h"
#ifdef ZOIDS_PORT64
#include "particle.h"
#include "../../port/src/port_game.h"
extern int sEffectBlast_vs3(const Effect *effect);
#endif

#define NULL ((void *)0)

extern s32 getEndF(HSD_JObj *joint);

void sEffectAnim1(Effect *effect)
{
    if (effect != NULL && effect->root != NULL) {
#ifdef ZOIDS_PORT64
        u8 previous = psEffectSource;
        psEffectSource = 0;
        if (PORT_IS_VS3 && (effect->type == 105 || effect->type == 47))
            psEffectSource = sEffectBlast_vs3(effect) ? PS_REPLACED_BLAST : effect->type;
#endif
        HSD_JObjAnimAll(effect->root);
#ifdef ZOIDS_PORT64
        psEffectSource = previous;
#endif
        if (getEndF(effect->root) != 0)
            sEffectPurge(effect);
    }
}
