#pragma readonly_strings on
#include "game_camera.h"
#define efctFile efctFile_decl
#include "missile.h"
#undef efctFile

extern s32 efctNum;
extern s32 SE_TableList[];
extern s32 gameEndF;
extern CameraState *camTmp;
extern s32 usbForce;
extern void *efctBinB2;
extern s32 sprintf(char *buffer, const char *format, ...);
extern HSD_JObj *CopyJoint(void *archive);
extern void LoadArcAnimModel(void *archive, HSD_JObj *joint, s32 model, s32 selected);
extern HSD_JObj *searchJobjJoint(void *archive, HSD_JObj *joint, char *name);
extern void sLsrSet(HSD_JObj *source, ModelArchive *archive);
extern void sGlobal2Local(HSD_JObj *joint);
extern void sMakeMatrix(HSD_JObj *joint);
extern s32 camSe(CameraState *camera, s16 sound, f32 *point);
extern void HSD_JObjSetMtxDirtySub(HSD_JObj *joint);
extern void __assert(const char *file, u32 line, const char *expr);
extern void *sReadFileU(char *name, s32 force);
extern void *binB2(void *bin, s32 index, s32 *size);
extern ModelArchive *LoadArc2B(void *data, s32 size, EffectDat *dat);
extern void ZeroMemory(void *dst, u32 size);
extern void free(void *ptr);

#define JOBJ_MTX_INDEP_SRT 0x02000000
#define JOBJ_USER_DEF_MTX 0x800000
#define JOBJ_MTX_DIRTY 0x40
#pragma auto_inline off
static inline s32 HSD_JObjMtxIsDirty(HSD_JObj *jobj)
{
    jobj ? (void)0 : __assert("jobj.h", 605, "jobj");
    return !(jobj->flags & JOBJ_USER_DEF_MTX) && (jobj->flags & JOBJ_MTX_DIRTY);
}
#define HSD_JObjSetMtxDirty(jobj) \
    do { \
        if ((jobj) != 0 && !HSD_JObjMtxIsDirty(jobj)) \
            HSD_JObjSetMtxDirtySub(jobj); \
    } while (0)
static inline void HSD_JObjSetTranslateX(HSD_JObj *jobj, f32 value)
{
    jobj ? (void)0 : __assert("jobj.h", 952, "jobj");
    jobj->translation.x = value;
    if (!(jobj->flags & JOBJ_MTX_INDEP_SRT))
        HSD_JObjSetMtxDirty(jobj);
}

static ModelArchive *efctFile[136];
Effect sEffect[100];
/* Always built: release-side VFX test hooks mute effect SFX through effect_rt_set_mute_sfx.
   Defaults to 0, so the unmuted path is unchanged. */
static int g_dbg_mute_effect_sfx = 0;

/* O9: the start/end/a_1 joint lookups search efctFile[type] itself, which does
   not change while it is loaded, so their pointers are the same for every spawn
   of that type. The "te_%02d_joint" lookups search the per-spawn CopyJoint()
   tree instead: their names can be built once, their results cannot be cached. */
typedef struct {
    ModelArchive *archive;
    HSD_JObj *start;
    HSD_JObj *end;
    HSD_JObj *a1;
} EffectJointCache;
static EffectJointCache sEffectJointCache[136];
static char sEffectTeJointName[18][12];
static int sEffectTeJointNamesReady;

static void sEffectJointCacheClear(void)
{
    ZeroMemory(sEffectJointCache, sizeof sEffectJointCache);
}

static char *sEffectTeJointNameOf(s32 index)
{
    if (!sEffectTeJointNamesReady) {
        s32 i;
        for (i = 0; i < 18; i++)
            sprintf(sEffectTeJointName[i], "te_%02d_joint", i);
        sEffectTeJointNamesReady = 1;
    }
    return sEffectTeJointName[index];
}

void sEffectPrologueU(s32 force)
{
    s32 i;
    Effect *effect;
    void *data;
    s32 size;

    if (usbForce != 0) {
        force = 1;
    }
    sEffectJointCacheClear();
    efctBinB2 = sReadFileU("effect/ef.b", force);
    if (efctBinB2 == 0) {
        return;
    }
    for (i = 0; i < 136; i++) {
        data = binB2(efctBinB2, i, &size);
        if (data == 0) {
            continue;
        }
        efctFile[i] = LoadArc2B(data, size, &Tea_effectdat[i]);
        if (efctFile[i] != (void *)0 && efctFile[i]->model_data != 0 && efctFile[i]->models == (void *)0) {
            PurgeArc2(efctFile[i]);
            efctFile[i] = 0;
        }
    }
    for (i = 0; i < 100; i++) {
        effect = &sEffect[i];
        ZeroMemory(effect, sizeof(Effect));
        effect->root = 0;
    }
    sEfctLight = LoadArc2("effect/light.dat");
}

void sEffectEpilogue(void)
{
    Effect *effect;
    s32 i;

    sEffectJointCacheClear();
    PurgeArc2(sEfctLight);
    sEfctLight = 0;
    for (i = 0; i < 100; i++) {
        effect = &sEffect[i];
        sEffectPurge(effect);
        effect->root = 0;
    }
    for (i = 0; i < 136; i++) {
        if (efctFile[i] != 0) {
            PurgeArc2(efctFile[i]);
        }
        efctFile[i] = 0;
    }
    if (efctBinB2 != 0)
        free(efctBinB2);
    efctBinB2 = 0;
}

#ifdef ZOIDS_PORT64
#include "../../port/src/port_game.h"
#include "../../port/game/net_zoids_vfx.h"
#include "../../port/include/port_host.h"
#include "lobj.h"
extern void *memcpy(void *destination, const void *source, u32 size);
extern HSD_LObj *sEffectLights_vs3[100];
static u8 procedural_blast[100];

int sEffectBlast_vs3(const Effect *effect)
{
    return procedural_blast[effect - sEffect];
}

/* Death emits 105 and 47 at the same joint before animation starts. Pair
   them only when the renderer has accepted the replacement. */
static void register_blast(Effect *effect)
{
    procedural_blast[effect - sEffect] = 0;
    if (effect->type != 47 || !port_gfx_blast(effect->position)) return;
    procedural_blast[effect - sEffect] = 1;
    for (int i = 0; i < 100; ++i) {
        Effect *smoke = &sEffect[i];
        if (!smoke->root || smoke->type != 105 || smoke->zoid != effect->zoid) continue;
        if (smoke->position[0] == effect->position[0] &&
            smoke->position[1] == effect->position[1] &&
            smoke->position[2] == effect->position[2])
            procedural_blast[i] = 1;
    }
}
extern unsigned int sEffectProjectileColors_vs3[100];
extern u32 sLightEfct;
extern HSD_LObj *LoadArc2Light(ModelArchive *, s32);
enum { FX_NATIVE, FX_REPLICA_ATTACHED, FX_REPLICA_WORLD };

static int sEffectSet_vs3(s32 type, s32 mode, const f32 *position, HSD_JObj *source,
                          struct ZoidState *zoid, unsigned int projectile_rgb, int playback,
                          const f32 *trail_origin)
{
    HSD_JObj *root;
    ModelArchive *archive;
    HSD_JObj *start;
    HSD_JObj *end;
    Effect *effect;
    s32 i;
    s32 j;
    s32 se;
    s32 sound;
    char name[100];

    if (type <= 0)
        return 0;
    if (type >= 136)
        return 0;
    archive = efctFile[type];
    if (archive == (void *)0)
        return 0;
    if (archive->model_data == (void *)0)
        return 0;
    start = searchJobjJoint(archive, archive->models[0], "start_joint");
    end = searchJobjJoint(archive, archive->models[0], "end_joint");
    if (end == (void *)0)
        start = 0;
    if (start != 0) {
        if (!source || playback == FX_REPLICA_WORLD)
            return 0; /* A beam needs a moving source; projectile replicas supply one. */
        // VS3: unsure: VS III passes type as a third argument; the shared BL helper accepts two.
        sLsrSet(source, archive);
        return 1;
    }
    efctNum++;
    for (i = 0; i < 100; i++) {
        if (efctNum >= 100)
            efctNum = 0;
        effect = &sEffect[efctNum];
        if (effect->root == (void *)0)
            break;
        efctNum++;
    }
    if (i == 100)
        return 0;
    root = CopyJoint(archive);
    if (root == (void *)0)
        return 0;
    effect->a1_joint = searchJobjJoint(archive, archive->models[0], "a_1_joint");
    if (source != 0) {
        for (i = 0; i < 18; i++) {
            sprintf(name, "te_%02d_joint", i);
            effect->joints[i].joint = searchJobjJoint(archive, root, name);
            for (j = 0; j < 3; j++)
                effect->joints[i].position[j] = 0.01 + (source->matrix[j][3] + 0.01 * i);
        }
        for (i = 0; i < 60; i++) {
            for (j = 0; j < 3; j++)
                effect->history[i][j] = 0.01 + (source->matrix[j][3] + 0.01 * i);
        }
    }
    sEffectLights_vs3[effect - sEffect] = 0;
    sEffectProjectileColors_vs3[effect - sEffect] = projectile_rgb;
    effect->root = root;
    effect->type = type;
    effect->archive = archive;
    effect->mode = mode;
    effect->source = playback == FX_REPLICA_WORLD && source ? root : source;
    effect->zoid = zoid;
    if (mode == 0) {
        for (i = 0; i < 3; i++)
            effect->position[i] = position[i];
    }
    if (mode == 1 || mode == 2 || mode == 3) {
        for (i = 0; i < 3; i++) {
            effect->position[i] = source->matrix[i][3];
            for (j = 0; j < 4; j++)
                effect->root->matrix[i][j] = source->matrix[i][j];
        }
        HSD_JObjSetTranslateX(effect->root, effect->position[0]);
        sGlobal2Local(effect->root);
        sMakeMatrix(effect->root);
    }
    register_blast(effect);
    LoadArcAnimModel(archive, root, 0, 0);
    if (trail_origin) zb_seed_projectile_effect(effect, trail_origin);
    sound = Tea_effectdat[type].se;
    if (sound < 0)
        return 1;
    se = SE_TableList[sound];
    if (se < 0)
        return 1;
    if (playback == FX_NATIVE && gameEndF == 0 && !g_dbg_mute_effect_sfx) {
        effect->se_voice = camSe(camTmp, sound, effect->position);
        effect->se_playing = 1;
        effect->se = se;
    }
    if (sLightEfct != 0) {
        s16 light_kind;
        /* The disc record is host-endian after extraction. */
        memcpy(&light_kind, Tea_effectdat[type].reserved_0C, sizeof(light_kind));
        if (light_kind != 0) {
            if (light_kind > 3) light_kind = 3;
            sEffectLights_vs3[effect - sEffect] = LoadArc2Light(sEfctLight, light_kind - 1);
        }
    }
    return 1;
}

void sEffectSetProjectile_vs3(s32 type, HSD_JObj *source, unsigned int rgb)
{
    sEffectSet_vs3(type, 1, 0, source, 0, rgb, FX_NATIVE, 0);
}

int zb_spawn_projectile_effect(int type, HSD_JObj *source, const float previous[3], unsigned rgb)
{
    if (type <= 0 || type >= 136) return 0;
    const int kind = Tea_effectdat[type].kind;
    const int trace = kind == EFFECT_KIND_FOLLOW || kind == EFFECT_KIND_TRACE;
    return sEffectSet_vs3(type, trace ? 2 : 1, 0, source, 0, rgb, FX_REPLICA_ATTACHED, previous);
}

int zb_replay_effect(int type, int mode, const float matrix[3][4],
                     HSD_JObj *source, struct ZoidState *zoid, unsigned rgb)
{
    if (source)
        return sEffectSet_vs3(type, mode, 0, source, zoid, rgb, FX_REPLICA_ATTACHED, 0);
    HSD_JObj initial = {0};
    memcpy(initial.matrix, matrix, sizeof initial.matrix);
    /* Only the matrix is read from initial. The effect keeps its own root. */
    return sEffectSet_vs3(type, 1, 0, &initial, 0, rgb, FX_REPLICA_WORLD, 0);
}

int zb_replay_point_effect(int type, const float position[3])
{
    return sEffectSet_vs3(type, 0, position, 0, 0, 0, FX_REPLICA_WORLD, 0);
}

void zb_detach_effects(HSD_JObj *source)
{
    for (int i = 0; i < 100; ++i) {
        Effect *effect = &sEffect[i];
        if (effect->root && effect->source == source) {
            effect->source = effect->root;
            effect->mode = 1; /* Let already-emitted particles and history age out. */
        }
    }
    zb_detach_beams(source);
}

unsigned int sEffectProjectileColor_vs3(s32 type)
{
    if (type <= 0 || type >= 136 || !efctFile[type] || !efctFile[type]->models)
        return 0;
    return port_game_projectile_rgb(efctFile[type]->models[0]);
}
#endif

void sEffectSet(s32 type, s32 mode, f32 *position, HSD_JObj *source, struct ZoidState *zoid)
{
    HSD_JObj *root;
    ModelArchive *archive;
    HSD_JObj *start;
    HSD_JObj *end;
    Effect *effect;
    EffectJointCache *joint_cache;
    s32 i;
    s32 j;
    s32 se;
    s32 sound;

#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) {
        if (sEffectSet_vs3(type, mode, position, source, zoid, 0, FX_NATIVE, 0))
            zb_record_effect(type, mode, position, source, zoid);
        return;
    }
#endif
    if (type <= 0)
        return;
    if (type >= 136)
        return;
    archive = efctFile[type];
    if (archive == (void *)0)
        return;
    if (archive->model_data == (void *)0)
        return;
    joint_cache = &sEffectJointCache[type];
    if (joint_cache->archive != archive) {
        joint_cache->archive = archive;
        joint_cache->start = searchJobjJoint(archive, archive->models[0], "start_joint");
        joint_cache->end = searchJobjJoint(archive, archive->models[0], "end_joint");
        joint_cache->a1 = searchJobjJoint(archive, archive->models[0], "a_1_joint");
        if (joint_cache->end == (void *)0)
            joint_cache->start = 0;
    }
    start = joint_cache->start;
    end = joint_cache->end;
    if (end == (void *)0)
        start = 0;
    if (start != 0) {
        sLsrSet(source, archive);
        return;
    }
    efctNum++;
    for (i = 0; i < 100; i++) {
        if (efctNum >= 100)
            efctNum = 0;
        effect = &sEffect[efctNum];
        if (effect->root == (void *)0)
            break;
        efctNum++;
    }
    if (i == 100)
        return;
    root = CopyJoint(archive);
    if (root == (void *)0)
        return;
    effect->a1_joint = joint_cache->a1;
    if (source != 0) {
        for (i = 0; i < 18; i++) {
            effect->joints[i].joint =
                searchJobjJoint(archive, root, sEffectTeJointNameOf(i));
            for (j = 0; j < 3; j++)
                effect->joints[i].position[j] = 0.01 + (source->matrix[j][3] + 0.01 * i);
        }
        for (i = 0; i < 60; i++) {
            for (j = 0; j < 3; j++)
                effect->history[i][j] = 0.01 + (source->matrix[j][3] + 0.01 * i);
        }
    }
    effect->root = root;
    effect->type = type;
    effect->archive = archive;
    effect->mode = mode;
    effect->source = source;
    effect->zoid = zoid;
    if (mode == 0) {
        for (i = 0; i < 3; i++)
            effect->position[i] = position[i];
    }
    if (mode == 1 || mode == 2 || mode == 3) {
        for (i = 0; i < 3; i++) {
            effect->position[i] = source->matrix[i][3];
            for (j = 0; j < 4; j++)
                effect->root->matrix[i][j] = source->matrix[i][j];
        }
        HSD_JObjSetTranslateX(effect->root, effect->position[0]);
        sGlobal2Local(effect->root);
        sMakeMatrix(effect->root);
    }
    LoadArcAnimModel(archive, root, 0, 0);
    sound = Tea_effectdat[type].se;
    if (sound < 0)
        return;
    se = SE_TableList[sound];
    if (se < 0)
        return;
    if (gameEndF == 0 && !g_dbg_mute_effect_sfx) {
        effect->se_voice = camSe(camTmp, sound, effect->position);
        effect->se_playing = 1;
        effect->se = se;
    }
}
#if defined(ENABLE_DEBUG_MENU) || defined(PORT_GAME_API)
#include "../../port/include/port_debug_menu_bridge.h"

void effect_rt_set_mute_sfx(int mute)
{
    g_dbg_mute_effect_sfx = mute ? 1 : 0;
}

void effect_rt_clear_all(void)
{
    s32 i;
    for (i = 0; i < 100; i++) {
        if (sEffect[i].root != (void *)0) {
            sEffectPurge(&sEffect[i]);
            sEffect[i].root = 0;
        }
    }
}

int effect_rt_pick_loaded_random(unsigned int *rng_state)
{
    int candidates[136];
    int count = 0;
    int i;
    unsigned int x;

    for (i = 1; i < 136; i++) {
        ModelArchive *arc = efctFile[i];
        if (!arc || !arc->model_data || !arc->models || !arc->models[0])
            continue;
        /* Skip beam-laser archives (start_joint + end_joint) that attach directly to source joint */
        if (searchJobjJoint(arc, arc->models[0], "start_joint") != (void *)0 &&
            searchJobjJoint(arc, arc->models[0], "end_joint") != (void *)0)
            continue;
        candidates[count++] = i;
    }
    if (count <= 0)
        return 0;
    x = rng_state ? *rng_state : 0x9E3779B9u;
    if (x == 0)
        x = 0x9E3779B9u;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    if (rng_state)
        *rng_state = x;
    return candidates[(int)(x % (unsigned int)count)];
}

int effect_rt_is_loaded(int effect_id)
{
    if (effect_id <= 0 || effect_id >= 136)
        return 0;
    return (efctFile[effect_id] != (void *)0 && efctFile[effect_id]->model_data != (void *)0) ? 1 : 0;
}

void effect_rt_fill_debug(PortDbgSnapshot *snap)
{
    s32 i;
    s32 active = 0;
    s32 loaded = 0;
    if (!snap)
        return;
    for (i = 0; i < 5; i++)
        snap->loaded_effect_mask[i] = 0;
    for (i = 0; i < 100; i++) {
        if (sEffect[i].root != (void *)0)
            active++;
    }
    for (i = 1; i < 136; i++) {
        if (effect_rt_is_loaded(i)) {
            loaded++;
            snap->loaded_effect_mask[i >> 5] |= (1u << (i & 31));
        }
    }
    snap->active_effect_count = active;
    snap->loaded_effect_count = loaded;
}
#endif
