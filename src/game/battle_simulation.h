#pragma once

// One native tick. Paused sessions and replicas never enter the simulation.
namespace battle {
inline int remaining(int ticks, bool running)
{
    return ticks > 0 && running ? ticks - 1 : ticks;
}

inline bool playing(int start, int end)
{
    return start == 0 && end == 0;
}

// VS III filter/filter.dat starts on the first call and completes on
// the eleventh update. Preserve the original full-rate local timing for
// each ruleset without counting actual viewports or rendered frames.
struct ResultTransition {
    int elapsed = 0;

    static int rate(int mode) { return mode == 5 ? 4 : mode == 2 ? 2 : 1; }

    int before_draw(int phase, int mode) {
        if (phase == 2) elapsed = 0;
        if (phase != 2 && phase != 3) return phase;
        elapsed += rate(mode);
        return elapsed >= 12 ? 4 : 3;
    }

    static int after_draw(int phase, int mode) {
        if (phase == 6) return rate(mode) == 1 ? 7 : 8;
        return phase == 7 ? 8 : phase;
    }
};

// Matrices and animation are authoritative inputs to collision. Keep the
// two matrix passes in this order even with a null presentation adapter.
template<class World, class View>
inline void step_world(World &world, View &view, const int &start)
{
    world.distances();
    view.before_animation();
    world.animate();
    view.after_animation();
    world.matrices();
    if (start != 2) world.move();
    view.after_move();
    world.terrain();
    world.missiles();
    view.particles();
    world.targets();
    if (start != 2) world.place();
    world.matrices();
    world.weapons();
    world.contacts();
    world.projectiles();
    view.finish();
}
}
