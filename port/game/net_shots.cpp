extern "C" {
#include "../../src/weapon/s_missile_internal.h"
#include "net_battle_internal.h"
#include "net_projectile_visual.h"
#include "net_zoids_vfx.h"
#include "../src/net_internal.h"
#include "../src/port_debug.h"
#include "../src/net_zoids.h"

static_assert(sizeof missileStart / sizeof *missileStart == NET_SHOT_POOL);
static unsigned shot_generation[NET_SHOT_POOL];
static int shot_age[NET_SHOT_POOL];
static unsigned shot_shown[NET_SHOT_POOL];

/* Never run missile movement or hit callbacks on these client-side models.
   Use the native display pool so battle teardown also releases their joints. */
static ZbShotVisual capture_visual(const Missile3 &m)
{
    ZbShotVisual v = {};
    v.hit = m.hit > 65535 ? 65535 : m.hit;
    v.clip = m.animation;
    const auto *anim = getAnimAobj(m.joint);
    const float frame = anim ? anim->current_frame : 0.f;
    v.frame16 = frame >= 4095.f ? 65520 : frame > 0 ? (unsigned short)(frame * 16 + .5f) : 0;
    for (int j = 0; j < 7; ++j) {
        const auto *joint = m.beam_joints[j];
        if (!joint) continue;
        v.mask |= 1u << j;
        for (int k = 0; k < 3; ++k) {
            const float x = (joint->matrix[k][3] - m.matrix[k][3]) * 64.f;
            v.offset[j][k] = x >= 32767 ? 32767 : x <= -32768 ? -32768 :
                             x > 0 ? (short)(x + .5f) : x < 0 ? (short)(x - .5f) : 0;
        }
    }
    return v;
}

int net_capture_shots(NetShot *out, unsigned *human_shots, int capacity, ZbShotVisual *visuals)
{
    int n = 0, active = 0;
    for (int i = 0; i < NET_SHOT_POOL; ++i) {
        Missile3 &m = missileStart[i];
        if (!(m.flags & 1) || m.purge_timer || !m.joint) {
            shot_age[i] = -1;
            continue;
        }
        if (!shot_generation[i] || shot_age[i] < 0 || shot_age[i] > m.update_count)
            ++shot_generation[i];
        shot_age[i] = m.update_count;
        ++active;
        if (n == capacity) continue;
        if (human_shots && m.owner) {
            const int player = zoids_roster_identity_for_slot(m.owner->index);
            if (player >= 0) *human_shots |= 1u << player;
        }
        if (visuals) visuals[n] = capture_visual(m);
        NetShot &s = out[n++];
        s.id = (shot_generation[i]<<8) | i;
        s.bullet = m.bullet;
        for (int j=0; j<3; ++j) {
            s.pos[j] = m.matrix[j][3];
            s.rotation[j] = m.joint->rotation[j];
        }
    }
    if (human_shots) squad_trace_ids(shot_generation, shot_age, sizeof shot_age / sizeof *shot_age);
    return active;
}

// The low byte is the native slot. Match the full generation before blending
// so that a reused slot never inherits the previous projectile's trail.
static void index_shots(const NetShot *shots, int capacity, const NetShot **index)
{
    for (int i = 0; i < capacity && shots[i].id; ++i) {
        const unsigned slot = shots[i].id & 255;
        if (slot < NET_SHOT_POOL) index[slot] = &shots[i];
    }
}

int net_present_shots(const NetShot *a, const NetShot *b, float t, unsigned *emitters, int capacity,
                      const ZbShotVisual *start, const ZbShotVisual *end)
{
    const NetShot *previous[NET_SHOT_POOL] = {}, *current[NET_SHOT_POOL] = {};
    index_shots(a, capacity, previous);
    index_shots(b, capacity, current);
    int shown = 0;
    for (int i = 0; i < NET_SHOT_POOL; ++i) {
        Missile3 &m = missileStart[i];
        if (!current[i] && !m.flags) continue;
        static const NetShot empty = {};
        const NetShot &s = current[i] ? *current[i] : empty;
        if (m.flags && (shot_shown[i] != s.id || m.bullet != s.bullet)) {
            if (m.joint) zb_detach_effects(m.joint);
            sMissilePurge(&m);
        }
        if (!s.id || s.bullet <= 0 || s.bullet >= 130 || !missileFile[s.bullet]) continue;
        const bool created = !m.flags;
        if (created) {
            if (!zb_projectile_spawn(&m, s.bullet)) continue;
            shot_shown[i] = s.id;
        }
        const NetShot *from = previous[i];
        if (!from || from->id != s.id || from->bullet != s.bullet) from = &s;
        const auto *latest = end ? &end[current[i] - b] : nullptr;
        const auto *prior = from == &s || !start ? latest : &start[from - a];
        const int started = zb_projectile_present(&m, from->pos, s.pos, s.rotation, t, created, prior, latest);
        if (emitters) *emitters += started;
        ++shown;
    }
    return shown;
}

void zb_trace_trail(unsigned tick, unsigned id)
{
    const auto &m = missileStart[id & 255];
    port_log("SIM phase %u %u %d %d\n", tick, id, m.hit, m.animation);
    for (int j = 0; j < 7; ++j) {
        if (!m.beam_joints[j]) continue;
        const auto &v = m.beam_joints[j]->matrix;
        port_log("SIM trail %u %u %d %.9g %.9g %.9g\n", tick, id, j, v[0][3], v[1][3], v[2][3]);
    }
}

// Read the native draw pool after presentation, including any obsolete models.
void net_trace_displayed_shots(unsigned tick, unsigned previous, unsigned hud, float blend)
{
    if (port_dbg_int("sim_trace") >= 4) {
        port_log("SIM sample %u %u %.9g\n", tick, previous, blend);
        for (int i = 0; i < NET_SHOT_POOL; ++i)
            if ((missileStart[i].flags & 1) && missileStart[i].joint)
                zb_trace_trail(tick, shot_shown[i]);
    }
    port_log("SIM flight %u %u %u %.9g\n", tick, previous, hud, blend);
    for (int i = 0; i < NET_SHOT_POOL; ++i) {
        const auto &m = missileStart[i];
        if ((m.flags & 1) && !m.purge_timer && m.joint)
            port_log("SIM drawn %u %d %.9g %.9g %.9g\n", shot_shown[i], m.bullet,
                     m.matrix[0][3], m.matrix[1][3], m.matrix[2][3]);
    }
}

void mission_reset_shot_ids(void)
{
    if (!net_mission_active()) return;
    for (int i = 0; i < NET_SHOT_POOL; ++i) {
        shot_generation[i] = 0;
        shot_age[i] = 0;
        shot_shown[i] = 0;
    }
}
}
