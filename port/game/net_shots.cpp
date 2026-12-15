extern "C" {
#include "../../src/weapon/s_missile_internal.h"
#include "net_battle_internal.h"
#include "net_projectile_visual.h"
#include "net_zoids_vfx.h"
#include "../src/net_internal.h"
#include "../src/net_zoids.h"

static_assert(sizeof missileStart / sizeof *missileStart == NET_SHOT_POOL);
static unsigned shot_generation[NET_SHOT_POOL];
static int shot_age[NET_SHOT_POOL];
static unsigned shot_shown[NET_SHOT_POOL];

/* Never run missile movement or hit callbacks on these client-side models.
   Use the native display pool so battle teardown also releases their joints. */
int net_capture_shots(NetShot *out, unsigned *human_shots, int capacity)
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

int net_present_shots(const NetShot *a, const NetShot *b, float t, unsigned *emitters, int capacity)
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
        const int started = zb_projectile_present(&m, from->pos, s.pos, s.rotation, t, created);
        if (emitters) *emitters += started;
        ++shown;
    }
    return shown;
}

void mission_reset_shot_ids(void)
{
    if (!net_mission() || !net_role()) return;
    for (int i = 0; i < NET_SHOT_POOL; ++i) {
        shot_generation[i] = 0;
        shot_age[i] = 0;
        shot_shown[i] = 0;
    }
}
}
