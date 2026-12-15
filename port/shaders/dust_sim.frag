#version 450
/*
 * Interactive ground dust: a 2D shallow-water style simulation in the xz plane,
 * run at a fixed 256x256 resolution over a DUST_SIM_SIZE world-unit square that
 * follows the camera. One full-screen pass reads last frame's state and writes
 * the next one (ping-pong textures, see gfx.c).
 *
 * State per texel (RGBA16F):
 *   r = kicked dust amount (settles back to 0)
 *   gb = 2D velocity in sim-uv per second
 *   a = unused (kept at 1)
 *
 * Per texel: semi-Lagrangian advection of the amount and velocity, continuity
 * from the velocity divergence, exponential settling and damping, vorticity
 * confinement from the curl gradient, a soft disc per footstep event (recorded
 * where the game spawns its own footstep effect) and Zoid body capsules that
 * only stir the velocity, so a running Zoid drags its puffs behind it. This is
 * an original implementation of the usual grid-fluid steps (advection,
 * continuity, pressure/height coupling through divergence, damping, vorticity
 * confinement); no third-party code is copied.
 */
layout(set = 2, binding = 0) uniform sampler2D u_prev;
layout(std140, set = 3, binding = 0) uniform DustSim {
    vec4 params;   /* scroll x, scroll y (uv), dt, have_prev */
    vec4 params2;  /* settle, damping, vorticity, footstep count */
    vec4 params3;  /* capsule radius uv, unused, world size, 1 / size */
    vec4 brush_from[16]; /* last uv x, y, radius uv, strength */
    vec4 brush_to[16];   /* current uv x, y, velocity uv/s x, y */
    vec4 footstep[32];   /* uv x, y, radius uv, strength */
} sim;
layout(location = 0) out vec4 o_color;

const float SIM_RES = 256.0;
const vec2 TEXEL = vec2(1.0 / SIM_RES);

bool sim_inside(vec2 uv) {
    return all(greaterThanEqual(uv, vec2(0.0))) &&
           all(lessThan(uv, vec2(1.0)));
}

/* Window space is only valid inside last frame's window: everything outside
   it (the camera moved the window) reads as zero. Before the first step there
   is no previous state at all. */
vec4 sim_fetch(vec2 uv) {
    if (sim.params.w < 0.5 || !sim_inside(uv))
        return vec4(0.0);
    return texture(u_prev, uv);
}

float sim_curl(vec2 uv) {
    vec2 l = sim_fetch(uv - vec2(TEXEL.x, 0.0)).gb;
    vec2 r = sim_fetch(uv + vec2(TEXEL.x, 0.0)).gb;
    vec2 d = sim_fetch(uv - vec2(0.0, TEXEL.y)).gb;
    vec2 u = sim_fetch(uv + vec2(0.0, TEXEL.y)).gb;
    return ((r.y - l.y) - (u.x - d.x)) * (0.5 / TEXEL.x);
}

void main() {
    vec2 uv = gl_FragCoord.xy / SIM_RES;
    vec2 scroll = sim.params.xy;
    float dt = sim.params.z;
    float have_prev = sim.params.w;
    float settle = sim.params2.x;
    float damping = sim.params2.y;
    float vorticity = sim.params2.z;
    int foot_count = int(sim.params2.w + 0.5);
    float radius = sim.params3.x;

    vec2 puv = uv + scroll;
    vec4 p = have_prev > 0.5 ? sim_fetch(puv) : vec4(0.0);
    vec2 vel = p.gb;

    /* Velocity neighbours of the previous state: divergence and curl. */
    vec2 vl = sim_fetch(puv - vec2(TEXEL.x, 0.0)).gb;
    vec2 vr = sim_fetch(puv + vec2(TEXEL.x, 0.0)).gb;
    vec2 vd = sim_fetch(puv - vec2(0.0, TEXEL.y)).gb;
    vec2 vu = sim_fetch(puv + vec2(0.0, TEXEL.y)).gb;
    float div = ((vr.x - vl.x) + (vu.y - vd.y)) * (0.5 / TEXEL.x);

    /* Semi-Lagrangian advection of the previous state. */
    vec2 src = puv - vel * dt;
    vec4 s0 = sim_fetch(src);
    vec4 sn = 0.25 * (sim_fetch(src + vec2(TEXEL.x, 0.0)) +
                      sim_fetch(src - vec2(TEXEL.x, 0.0)) +
                      sim_fetch(src + vec2(0.0, TEXEL.y)) +
                      sim_fetch(src - vec2(0.0, TEXEL.y)));
    vec4 s = mix(s0, sn, 0.15);

    /* Continuity: compression raises the amount, expansion lowers it. */
    float amount = max(s.r * (1.0 - div * dt), 0.0);
    /* Dust hangs in the air: exponential settling. */
    amount *= exp(-settle * dt);

    /* Velocity damping plus vorticity confinement, so swirls survive; the
       confinement force follows the gradient of |curl| (curl gradient trick). */
    vec2 v = s.gb * exp(-damping * dt);
    float wc = sim_curl(puv);
    float wr = sim_curl(puv + vec2(TEXEL.x, 0.0));
    float wl = sim_curl(puv - vec2(TEXEL.x, 0.0));
    float wu = sim_curl(puv + vec2(0.0, TEXEL.y));
    float wd = sim_curl(puv - vec2(0.0, TEXEL.y));
    vec2 curl_grad = vec2(abs(wr) - abs(wl), abs(wu) - abs(wd)) *
                     (0.5 / TEXEL.x);
    vec2 n = curl_grad / (length(curl_grad) + 1e-5);
    v += vorticity * vec2(n.y, -n.x) * wc * dt;

    /* Zoid bodies only stir the existing dust: they drag it along at half the
       body velocity inside their radius and add no dust of their own, so a
       running Zoid pulls its own footstep puffs into a trail behind it. */
    for (int i = 0; i < 16; ++i) {
        float strength = sim.brush_from[i].w;
        if (strength <= 0.0)
            continue;
        vec2 a = sim.brush_from[i].xy;
        vec2 b = sim.brush_to[i].xy;
        vec2 seg = b - a;
        float seg_sq = max(dot(seg, seg), 1e-12);
        float t = clamp(dot(uv - a, seg) / seg_sq, 0.0, 1.0);
        vec2 closest = a + seg * t;
        vec2 delta = uv - closest;
        float dist = length(delta);
        vec2 body_vel = sim.brush_to[i].zw;
        float speed = length(body_vel);
        float m = (1.0 - smoothstep(radius * 0.6, radius, dist)) *
                  strength * smoothstep(0.0, 0.02, speed);
        if (m <= 0.0)
            continue;
        v = mix(v, body_vel * 0.5, m * (1.0 - exp(-6.0 * dt)));
    }

    /* Footstep puffs: a soft disc per touchdown event, plus a small outward
       velocity ring so the puff spreads, low over the ground. */
    for (int i = 0; i < 32; ++i) {
        if (i >= foot_count)
            break;
        vec4 f = sim.footstep[i];
        if (f.w <= 0.0 || f.z <= 0.0)
            continue;
        vec2 delta = uv - f.xy;
        float dist = length(delta);
        float m = 1.0 - smoothstep(0.0, f.z, dist);
        if (m <= 0.0)
            continue;
        amount += f.w * m;
        vec2 outward = dist > 1e-6 ? delta / dist : vec2(0.0);
        v += outward * (0.03 * m * f.w);
    }

    amount = clamp(amount, 0.0, 2.0);
    float speed = length(v);
    if (speed > 0.5)
        v *= 0.5 / speed;
    o_color = vec4(amount, v, 1.0);
}
