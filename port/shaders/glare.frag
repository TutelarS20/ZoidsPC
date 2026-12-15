#version 450
/*
 * Light glare: star streaks from the bloom prefilter and bright, visible
 * sources in the world color before fog. Stretch them along `streaks`
 * directions, rotated by `rotation`.
 * Each ray has an exponential falloff and a slight chromatic fringe.
 * Normalize each axis before combining them so adding more streaks does not
 * weaken each one. One quarter-resolution pass; the bloom
 * composite adds the result with its own gain, independent of bloom's.
 *
 * texel:  1/src_w, 1/src_h, source texels per tap, chromatic tint
 * params: streak count, rotation (radians), taps per direction, falloff
 */
layout(set = 2, binding = 0) uniform sampler2D u_src;
layout(set = 2, binding = 1) uniform sampler2D u_world;
layout(std140, set = 3, binding = 0) uniform Glare {
    vec4 texel;
    vec4 params;
    vec4 world_rect;
} glare;
layout(location = 0) in vec2 v_uv;
layout(location = 0) out vec4 o_color;

const float PI = 3.14159265359;

vec3 glare_source(vec2 uv) {
    uv = clamp(uv, vec2(0.0), vec2(1.0));
    vec3 bloom = texture(u_src, uv).rgb;
    vec3 world = texture(u_world, glare.world_rect.xy + uv * glare.world_rect.zw).rgb;
    float peak = max(max(world.r, world.g), world.b);
    /* A separate, steep bright pass preserves compact highlights such as
       the visible solar disc. Their light is still depth-tested in the EFB. */
    float hot = smoothstep(0.92, 0.985, peak);
    return max(bloom, world * (0.55 * hot * hot));
}

void main() {
    const int MAX_STREAKS = 8;
    const int MAX_TAPS = 12;
    int streaks = int(glare.params.x + 0.5);
    int taps = int(glare.params.z + 0.5);
    float shift = glare.texel.w;
    vec3 streak = vec3(0.0);
    float total = 0.0;
    for (int t = 1; t <= taps; ++t)
        total += 2.0 * exp(-float(t) * glare.params.w);
    for (int d = 0; d < MAX_STREAKS; ++d) {
        if (d >= streaks) break;
        /* Directions cover a half turn; every ray is sampled both ways. */
        float angle = glare.params.y + PI * float(d) / float(streaks);
        vec2 dir = vec2(cos(angle), sin(angle)) * glare.texel.xy;
        vec3 sum = vec3(0.0);
        for (int t = 1; t <= MAX_TAPS; ++t) {
            if (t > taps) break;
            float w = exp(-float(t) * glare.params.w);
            vec2 o = dir * (glare.texel.z * float(t));
            vec3 c = glare_source(v_uv + o) + glare_source(v_uv - o);
            float fringe = shift * float(t - 1) / float(taps);
            sum += c * vec3(1.0 - fringe, 1.0, 1.0 + fringe) * w;
        }
        streak = max(streak, sum / max(total, 1e-5));
    }
    /* Keep the directional spill into neighbouring pixels. A uniformly
       bright cloud already has bloom and should not gain a second veil. */
    vec3 local = glare_source(v_uv);
    vec3 delta = streak - local;
    float spill = max(max(max(delta.r, delta.g), delta.b), 0.0);
    float peak = max(max(streak.r, streak.g), streak.b);
    float compressed = spill / (1.0 + 6.0 * spill);
    o_color = vec4(streak * (compressed / max(peak, 1e-5)), 1.0);
}
