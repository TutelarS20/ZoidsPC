// Read-only telemetry for the B005 four-process stress fixture.
extern "C" {
#include "../../src/zoid/zoid_internal.h"
#include "../src/net_zoids_arena.h"
#include "net_battle_internal.h"

static unsigned frame_us()
{
    static long long previous;
    const long long now = port_ticks();
    const long long elapsed = now - previous;
    previous = now;
    return (unsigned)(elapsed * 2 / 81); // 40.5 MHz
}

void squad_trace_host(unsigned tick)
{
    if (!zoids_stress_enemies || gameStartF) return;
    char targets[ZOIDS_NET_MAX_CPU + 1] = {};
    unsigned n = 0, players = 0;
    for (unsigned i = 0; i < ZOIDS_NET_MAX_SLOTS; ++i) {
        const auto &z = ((const ZoidState *)Zoid)[i];
        const bool alive = z.joint && z.health > 0 && !z.death_started;
        const int player = zoids_roster_identity_for_slot(i);
        if (player >= 0 && alive) players |= 1u << player;
        if (zoids_roster_controller_for_slot(i) != ZOIDS_CPU || n >= ZOIDS_NET_MAX_CPU) continue;
        // Clearing a lock resets target_slot to zero, which is also P1's slot.
        const int target = z.target_pending ? zoids_roster_identity_for_slot(z.target_slot) : -1;
        targets[n++] = !alive ? 'x' : target < 0 ? '-' : (char)('1' + target);
    }
    port_log("LOADTEST host %u %u %u %s\n", tick, frame_us(), players, targets);
}

// Each stress process runs one battle. Track generations, not repeated
// appearances of a projectile in successive snapshots.
static unsigned distinct, transmitted;

void squad_trace_ids(const unsigned *generations, const int *ages, unsigned capacity)
{
    if (!zoids_stress_enemies || gameStartF) return;
    static unsigned seen[256]; // low byte of a NetShot ID
    for (unsigned i = 0; i < capacity && i < 256; ++i) {
        if (ages[i] < 0 || seen[i] == generations[i]) continue;
        seen[i] = generations[i];
        ++distinct;
    }
}

void squad_trace_projectiles(unsigned tick, const NetShot *shots, int active)
{
    if (!zoids_stress_enemies) return;
    unsigned count = 0, hash = 2166136261u;
    while (count < NET_SHOT_POOL && shots[count].id) ++count;
    const u8 *bytes = (const u8 *)shots;
    for (unsigned i = 0; i < sizeof(NetShot) * count; ++i) hash = (hash ^ bytes[i]) * 16777619u;
    port_log("LOADTEST shots %u %d %u %08x\n", tick, active, count, hash);
    if (active >= 0 && !gameStartF) {
        static unsigned sent[256];
        for (unsigned i = 0; i < count; ++i) {
            const unsigned id = shots[i].id, slot = id & 255;
            if (sent[slot] == id) continue;
            sent[slot] = id;
            ++transmitted;
        }
        port_log("LOADTEST ids %u %u %u\n", tick, distinct, transmitted);
    }
}

void squad_trace_display(unsigned tick, int shown)
{
    if (zoids_stress_enemies) port_log("LOADTEST display %u %u %d\n", tick, frame_us(), shown);
}
}
