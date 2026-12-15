#include "jobj.h"
#ifdef ZOIDS_PORT64
#include "../../port/src/port_game.h"
#include "lobj.h"
#define sEffectPurge sEffectPurge_decl_only
#include "missile.h"
#undef sEffectPurge
extern HSD_LObj *sEffectLights_vs3[100];
#endif

typedef struct Effect3 {
    HSD_JObj *root;
    u8 pad_04[0x41C - 4];
    s32 se_playing;
    u32 se_voice;
} Effect3;

extern void jobjUnrefAll(HSD_JObj *joint);

#ifdef ZOIDS_PORT64
static void sEffectPurge_vs3(Effect3 *raw)
{
    Effect *effect = (Effect *)raw;
    HSD_LObj *light;
    u16 *count;
    if (effect == 0 || effect->root == 0)
        return;
    effect->se_playing = 0;
    if (effect >= sEffect && effect < sEffect + 100) {
        light = sEffectLights_vs3[effect - sEffect];
        if (light != 0) {
            count = &light->parent.reference_count;
            if (*count == (u16)-1 || (*count)-- == 0) {
                HSD_Class *object = (HSD_Class *)light;
                object->class_info->release(object);
                object->class_info->destroy(object);
            }
            sEffectLights_vs3[effect - sEffect] = 0;
        }
    }
    jobjUnrefAll(effect->root);
    effect->root = 0;
}
#endif

void sEffectPurge(Effect3 *effect)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { sEffectPurge_vs3(effect); return; }
#endif
    if (effect != (void *)0 && effect->root != (void *)0) {
        if (effect->se_playing != 0) {
            effect->se_playing = 0;
        }
        jobjUnrefAll(effect->root);
        effect->root = 0;
    }
}
