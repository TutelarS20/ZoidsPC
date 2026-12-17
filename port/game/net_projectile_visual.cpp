extern "C" {
#include "../../src/weapon/s_missile_internal.h"
#include "../src/port_game.h"
#include "../src/port_debug.h"
#include "net_projectile_visual.h"
#include "net_battle_internal.h"
extern void zb_missile_clip(Missile3 *, int);
#include "net_zoids_vfx.h"

extern unsigned sEffectProjectileColor_vs3(s32 type);
extern void port_log(const char *fmt, ...);

constexpr unsigned kCachedColor = 0x01000000u;
static unsigned projectile_colors[sizeof missileFile / sizeof *missileFile];
static bool logged_trails[sizeof missileFile / sizeof *missileFile];

void vs3_projectile_reset_colors(void)
{
    ZeroMemory(projectile_colors, sizeof projectile_colors);
    ZeroMemory(logged_trails, sizeof logged_trails);
}

void vs3_projectile_bind_trail(Missile3 *m)
{
    constexpr int kTrailJoints = 7;
    char name[] = "to_to_to_to_to_to_beem_joint";
    constexpr int kPrefixLength = 3;
    for (int i = 0; i < kTrailJoints; ++i) {
        m->beam_joints[i] = searchJobjJoint(m->archive, m->joint,
                                          name + (kTrailJoints - 1 - i) * kPrefixLength);
        if (!i && !m->beam_joints[i]) break;
    }
}

void vs3_projectile_step_trail(Missile3 *m)
{
    HSD_JObj *head = m->beam_joints[0];
    if (head) {
        __builtin_memcpy(head->matrix, m->joint->matrix, sizeof head->matrix);
        for (int i = 0; i < 3; ++i)
            m->beam_positions[0][i] = m->matrix[i][3];
        sGlobal2Local(head);
        msFlyTrace(m);
    }
    if (m->light) {
        Vec3 pos = {m->matrix[0][3], m->matrix[1][3], m->matrix[2][3]};
        HSD_LObjSetPosition(m->light, &pos);
    }
}

void vs3_projectile_light_start(Missile3 *m)
{
    constexpr int kLightVariants = 3;
    static int next;
    if (!sLightMis) return;
    m->light = LoadArc2Light(sEfctLight, next + 1);
    next = (next + 1) % kLightVariants;
    if (m->light) {
        Vec3 pos = {m->matrix[0][3], m->matrix[1][3], m->matrix[2][3]};
        HSD_LObjSetPosition(m->light, &pos);
    }
}

unsigned vs3_projectile_color(Missile3 *m)
{
    unsigned &cached = projectile_colors[m->bullet];
    if (cached) return cached & ~kCachedColor;
    unsigned rgb = port_game_projectile_rgb(m->beam_joints[0]);
    if (!rgb) rgb = port_game_projectile_rgb(m->joint);
    if (!rgb) rgb = sEffectProjectileColor_vs3(Tea_bulletdat[m->bullet].fire_effect);
    if (!rgb) rgb = 0xffffffu;
    cached = rgb | kCachedColor;
    if (port_dbg_int("projectile_light_log"))
        port_log("projectile light: bullet %d source #%02X%02X%02X\n", m->bullet,
                 rgb & 255u, (rgb >> 8) & 255u, (rgb >> 16) & 255u);
    return rgb;
}

bool zb_projectile_spawn(Missile3 *m, int bullet)
{
    ModelArchive *archive = missileFile[bullet];
    if (!archive || !archive->model_data || !archive->models) return false;
    ZeroMemory(m, sizeof *m);
    m->joint = CopyJoint2(archive, 0);
    if (!m->joint) return false;
    m->archive = archive;
    m->bullet = bullet;
    m->kind = Tea_bulletdat[bullet].kind;
    vs3_projectile_bind_trail(m);
    if (archive->animations) sMissileSetAnim(m, 0);
    m->flags = 1; // Display and teardown; the replica never runs missile simulation.
    ++misALL;
    return true;
}

static void seed_model_trail(Missile3 *m, const float previous[3])
{
    for (unsigned i = 0; i < sizeof m->beam_joints / sizeof *m->beam_joints; ++i) {
        HSD_JObj *joint = m->beam_joints[i];
        if (!joint) continue;
        __builtin_memcpy(joint->matrix, m->matrix, sizeof joint->matrix);
        // Match VS III's initial spacing even before a second network sample arrives.
        for (int axis = 0; axis < 3; ++axis)
            joint->matrix[axis][3] = m->beam_positions[i][axis] = previous[axis] + 0.1f * i;
        HSD_JObjSetScaleX(joint, 1.0f);
        sGlobal2Local(joint);
    }
}

static void log_model_trail(const Missile3 *m)
{
    if (!m->beam_joints[1] || logged_trails[m->bullet] || !port_dbg_int("zb_trail_log")) return;
    const float *head = m->beam_positions[0], *tail = m->beam_positions[1];
    const Vec3 delta = {head[0] - tail[0], head[1] - tail[1], head[2] - tail[2]};
    const float length_sq = delta.x * delta.x + delta.y * delta.y + delta.z * delta.z;
    constexpr float kMinTraceLengthSq = 0.04f; // Exclude the initial 3 * 0.1^2 offset.
    if (length_sq < kMinTraceLengthSq) return;
    port_log("ZOIDS BATTLE: join projectile trail bullet=%d length_sq=%.3f\n", m->bullet, length_sq);
    logged_trails[m->bullet] = true;
}

int zb_projectile_present(Missile3 *m, const float from[3], const float to[3],
                          const float rotation[3], float t, bool created,
                          const ZbShotVisual *prior, const ZbShotVisual *latest)
{
    if (latest) {
        const auto &sample = t < 1.f ? *prior : *latest;
        m->hit = sample.hit;
        zb_missile_clip(m, sample.clip);
        float frame = sample.frame16;
        if (prior->clip == latest->clip && latest->frame16 >= prior->frame16)
            frame = sLiner(latest->frame16, prior->frame16, t);
        if (getAnimAobj(m->joint)) zb_sample_pose_animation(m->joint, frame / 16.f);
    } else HSD_JObjAnimAll(m->joint);
    for (int axis = 0; axis < 3; ++axis) m->joint->rotation[axis] = rotation[axis];
    HSD_JObjSetTranslateX(m->joint, sLiner(to[0], from[0], t));
    HSD_JObjSetTranslateY(m->joint, sLiner(to[1], from[1], t));
    HSD_JObjSetTranslateZ(m->joint, sLiner(to[2], from[2], t));
    sMakeMatrix(m->joint);
    __builtin_memcpy(m->matrix, m->joint->matrix, sizeof m->matrix);
    if (created) {
        if (!latest) seed_model_trail(m, from);
        vs3_projectile_light_start(m);
    }
    if (latest) {
        // The trail is a history filter. Running it again at the receiver
        // collapses the tail when a frame repeats and stretches it after loss.
        for (int j = 0; j < 7; ++j) {
            auto *joint = m->beam_joints[j];
            if (!joint || !(latest->mask & (1u << j))) continue;
            __builtin_memcpy(joint->matrix, m->matrix, sizeof joint->matrix);
            for (int k = 0; k < 3; ++k) {
                const float b = to[k] + latest->offset[j][k] / 64.f;
                const float a = (prior->mask & (1u << j)) ? from[k] + prior->offset[j][k] / 64.f : b;
                joint->matrix[k][3] = m->beam_positions[j][k] = sLiner(b, a, t);
            }
            sGlobal2Local(joint);
        }
        if (m->light) {
            Vec3 pos = {m->matrix[0][3], m->matrix[1][3], m->matrix[2][3]};
            HSD_LObjSetPosition(m->light, &pos);
        }
    } else vs3_projectile_step_trail(m);
    log_model_trail(m);
    if (!created) return 0;
    return zb_spawn_projectile_effect(Tea_bulletdat[m->bullet].fire_effect, m->joint,
                                      from, vs3_projectile_color(m));
}
}
