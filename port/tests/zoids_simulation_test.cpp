#include <cassert>
#include "../game/net_zoids_armament.h"
#include "../game/net_zoids_visual.h"
#include "../../src/game/battle_simulation.h"
#include "../game/battle_commands.h"
#include "../game/net_remote_pad_timeout.h"

struct Trace {
    int next = 0;
    bool help;
    void event(int index) { assert(next++ == index); }
    void distances() { event(0); }
    void before_animation() { event(1); }
    void animate() { event(2); }
    void after_animation() { event(3); }
    void matrices() { event(next == 4 ? 4 : 12); }
    void move() { assert(!help); event(5); }
    void after_move() { if (help) event(5); event(6); }
    void terrain() { event(7); }
    void missiles() { event(8); }
    void particles() { event(9); }
    void targets() { event(10); if (help) event(11); }
    void place() { assert(!help); event(11); }
    void weapons() { event(13); }
    void contacts() { event(14); }
    void projectiles() { event(15); }
    void finish() { event(16); }
};

int main()
{
    ZbRibbons ribbons = {};
    ribbons.count = 2;
    ribbons.rows[0] = {0, 1, {}};
    ribbons.rows[1] = {479, 449, {}};
    assert(ribbons.valid());
    ribbons.rows[1].address = 0;
    assert(!ribbons.valid());
    ribbons.rows[1].address = 480;
    assert(!ribbons.valid());
    ribbons.count = 101;
    assert(!ribbons.valid());
    ZbArmament kit = {};
    assert(kit.valid());
    kit.units[15] = {32767, 244, 180, 255, 144};
    kit.weapons[99] = {(15 << 8) | (29 << 3) | 4, 449, 65535};
    assert(kit.valid());
    kit.weapons[0] = kit.weapons[99];
    --kit.weapons[0].address;
    assert(!kit.valid());
    const ZbWeaponPose invalid[] = {ZbWeaponPose{4096, 1, 0}, {240, 1, 0}, {5, 1, 0},
                             {0, 450, 0}, {0, 0, 1}};
    for (auto bad : invalid) {
        kit.weapons[0] = bad;
        assert(!kit.valid());
    }
    kit.weapons[0] = {};
    kit.units[0].enemy_smoke = 181;
    assert(!kit.valid());
    kit.units[0] = {};
    kit.units[0].cloak_target = 17;
    assert(!kit.valid());
    for (int start = 0; start <= 2; ++start) {
        Trace t{0, start == 2};
        battle::step_world(t, t, start);
        assert(t.next == 17);
        for (int end = 0; end <= 13; ++end)
            assert(battle::playing(start, end) == (!start && !end));
    }
    assert(battle::remaining(-1, true) == -1);
    assert(battle::remaining(0, true) == 0);
    assert(battle::remaining(1, true) == 0);
    assert(battle::remaining(5, false) == 5);

    for (int mode = 1; mode <= 5; ++mode) {
        battle::ResultTransition transition;
        for (int round = 0; round < 2; ++round) {
            int phase = 2;
            int duration = mode == 5 ? 3 : mode == 2 ? 6 : 12;
            for (int tick = 1; tick <= duration; ++tick) {
                phase = transition.before_draw(phase, mode);
                assert(phase == (tick == duration ? 4 : 3));
            }
            assert(transition.before_draw(5, mode) == 5);
            assert(transition.after_draw(5, mode) == 5);
            assert(transition.after_draw(6, mode) == (duration == 12 ? 7 : 8));
            assert(transition.after_draw(7, mode) == 8);
            assert(transition.after_draw(12, mode) == 12);
        }
    }

    BattleCommands commands;
    PortPad pad = {};
    pad.buttons = 0x1100;
    commands.offer({4, pad});
    commands.offer({2, pad});
    commands.offer({2, {}});
    commands.offer({3, pad});
    commands.offer({1, pad});
    for (unsigned n = 1; n <= 4; ++n) {
        auto sample = commands.take();
        assert(sample.seq == n && sample.pad.buttons == 0x100);
        commands.offer(sample);
    }
    assert(!commands.take().seq);
    commands.offer({50, pad});
    commands.offer({46, pad});
    assert(commands.take().seq == 50);
    commands = {};
    for (unsigned n = 1; n <= 60 * 60 * 4; ++n) {
        commands.offer({n, pad});
        commands.offer({n-1, {}});
        assert(commands.take().seq == n);
    }
    assert(!zb_snapshot_expired(558, 556)); // shots arrived ahead of the HUD
    assert(!zb_snapshot_expired(558, 558)); // paused host clock
    assert(!zb_snapshot_expired(558, 581));
    assert(zb_snapshot_expired(558, 582));
    assert(zb_snapshot_expired(564, 650)); // late delivery during selective loss
    assert(!zb_can_interpolate(0, 2, 0));
    assert(zb_can_interpolate(430, 432, 0));
    assert(!zb_can_interpolate(430, 432, 431));
    assert(zb_can_interpolate(431, 432, 431));
    assert(zb_can_interpolate(430, 453, 0));
    assert(!zb_can_interpolate(430, 454, 0));
    assert(!zb_can_interpolate(430, 780, 431));
    assert(!zb_can_interpolate(780, 430, 0));
    NetRemotePadTimeout remote;
    assert(remote.accept(2, pad));
    for (int i = 0; i < 24; ++i) {
        assert(!remote.accept(1, {}));
        assert(remote.step().buttons == pad.buttons);
    }
    assert(!remote.step().buttons);
    assert(remote.accept(3, pad));
    assert(remote.step().buttons == pad.buttons);
}
