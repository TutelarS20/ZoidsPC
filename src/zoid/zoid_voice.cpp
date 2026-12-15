extern "C" {
#pragma readonly_strings on
#pragma dont_inline on
#pragma bool off
#include "zoid_internal.h"

extern void *sReadFileU(char *name, s32 usb);

void zdVoiceScript(ZoidState *zoid)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { zdVoiceScript_vs3(zoid); return; }
#endif
    char path[100];
    if (zoid->joint != 0) {
        sprintf(path, "chara/v_sc/man_%02d.sc", zoid->person);
        zoid->field_0028 = sReadFileU(path, 0);
        OSReport("voice script [%s] %s \n", path, zoid->field_0028 != 0 ? "OK" : "GGG not dound");
    }
}
#undef lit_1198
#define lit_1198 "chara/v_sc/man_%02d.sc"
#undef lit_1199
#define lit_1199 "voice script [%s] %s \n"
#undef lit_1200
#define lit_1200 "OK"
#undef lit_1201
#define lit_1201 "GGG not dound"
extern void zdVoiceScript(ZoidState *zoid);

#define Zoid ((ZoidState *)Zoid)
void ZoidVoiceScript(void)
{
    s32 i;
    ZoidState *zoid;
    for (i = 0; i < 16; i++) {
        zoid = &Zoid[i];
        if (zoid->joint != 0)
            zdVoiceScript(zoid);
    }
}
#undef Zoid
#include "random.h"
#define Zoid ((ZoidState *)Zoid)

s32 zdVoiceScriptCalc(VoiceEntry *entry, ZoidState *zoid, s32 a, s32 b)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) return zdVoiceScriptCalc_vs3(entry, zoid, a, b);
#endif
    s32 i;
    s32 type;
    s32 typeA;
    s32 typeB;
    s32 person;
    s32 personA;
    s32 personB;
    s32 f68;
    s32 f64;
    s8 *choices;
    s8 result;

    if (entry == 0) {
        return -1;
    }
    type = zoid->type;
    person = zoid->person;
    f68 = zoid->field_1E68;
    f64 = zoid->field_1E64;
    typeA = Zoid[a].type;
    typeB = Zoid[b].type;
    personA = Zoid[a].person;
    personB = Zoid[b].person;
    for (i = 0; i < 20; i++, entry++) {
        choices = entry->choices;
        switch (entry->kind) {
        case 0:
            return -1;
        case 1:
            break;
        case 2:
            if (entry->value == person) break;
            continue;
        case 3:
            if (entry->value == type) break;
            continue;
        case 4:
            if (entry->value == personA) break;
            continue;
        case 5:
            if (entry->value == typeA) break;
            continue;
        case 6:
            if (entry->value == personB) break;
            continue;
        case 7:
            if (entry->value == typeB) break;
            continue;
        case 8:
            if (entry->value != f68) continue;
            zoid->field_1E68 = -1;
            break;
        case 9:
            if (entry->value != f64) continue;
            zoid->field_1E64 = -1;
            break;
        default:
            continue;
        }
        if (entry->flags & 1) {
            result = choices[HSD_Randi(4)];
        } else {
            result = choices[0];
        }
        return result;
    }
    return -1;
}
#undef Zoid
#include "game_mode.h"
extern s32 zdVoiceScriptCalc(VoiceEntry *entry, ZoidState *zoid, s32 a, s32 b);
#define Zoid ((ZoidState *)Zoid)


void zdVoiceSc(ZoidState *zoid, s32 id)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { zdVoiceSc_vs3(zoid, id); return; }
#endif
    void *pack;
    VoiceEntry *script;
    VoiceEntry *entries;
    s32 flag;
    s32 team;
    s32 index;
    s32 i;
    ZoidState *other;
    s32 target;
    s32 voice;

    if (zoid == 0) {
        return;
    }
    if (zoid->joint == 0) {
        return;
    }
    pack = zoid->field_0028;
    if (pack == 0) {
        return;
    }
    script = (VoiceEntry *)binB(pack, id);
    if (script == 0) {
        OSReport("no script ---------[%d] \n", id);
    }
    if (script == 0) {
        return;
    }
    entries = script;
    flag = 0;
    if (GameMode.game_type == 2) {
        flag = 1;
    }
    if (GameMode.game_type == 3) {
        flag = 1;
    }
    if (flag == 0) {
        if (zoid == &Zoid[0]) {
            flag = 1;
        }
        if (zoid == &Zoid[2]) {
            flag = 1;
        }
    }
    if (flag == 0) {
        if (camTmp == 0) {
            return;
        }
        if (camTmp->zoid_distance[zoid->index] > 500.0f) {
            return;
        }
    }
    team = zoid->slot;
    index = -1;
    for (i = 0; i < 16; i++) {
        other = &Zoid[i];
        if (other != zoid && other->joint != 0 && team == other->slot) {
            index = i;
            break;
        }
    }
    target = zoid->target_slot;
    if (zoid->target_pending == 0) {
        target = -1;
    }
    if (target != -1 && Zoid[target].joint != 0) {
        target = -1;
    }
    voice = zdVoiceScriptCalc(entries, zoid, index, target);
    if (voice != -1) {
        camVoiceOn(zoid->person, voice);
    }
}
#undef Zoid
#undef lit_1296
#define lit_1296 "no script ---------[%d] \n"

void zdVoiceScG(ZoidState *zoid, s32 voice)
{
    if (gameEndF == 0) {
        zdVoiceSc(zoid, voice);
    }
}

}
