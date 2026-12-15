#version 450
#extension GL_GOOGLE_include_directive : require
#include "post_depth.glsl"

layout(set = 2, binding = 0) uniform sampler2D u_depth;
layout(set = 2, binding = 1) uniform sampler2D u_color;
layout(set = 2, binding = 2) uniform sampler2D u_effects;
layout(std140, set = 3, binding = 0) uniform Ssgi {
    vec4 projection0;
    vec4 projection1;
    vec4 viewport0;
    vec4 viewport1;
    vec4 sizes; // visible EFB width and height, followed by gather width and height
    vec4 temporal; // mode, reusable history, phase, reserved
} gi;
layout(location = 0) out vec4 o_bounce; // indirect color and receiver depth

float view_depth(ivec2 p, ivec2 last) {
    float d = texelFetch(u_depth, clamp(p, ivec2(0), last), 0).r;
    return d < 1.0 ? linear_view_depth(d, gi.projection1, gi.viewport1) : 0.0;
}

vec3 tangent(ivec2 p, ivec2 axis, ivec2 last, vec3 ray, vec2 scale, float z) {
    float lo = view_depth(p - axis, last);
    float hi = view_depth(p + axis, last);
    bool use_lo = lo > 0.0 && (hi <= 0.0 || abs(lo - z) < abs(hi - z));
    float neighbor = use_lo ? lo : hi;
    if (neighbor <= 0.0 || abs(neighbor - z) > max(0.75, z * 0.035))
        return vec3(0.0);
    float dz = use_lo ? z - neighbor : neighbor - z;
    return vec3(vec2(axis) * scale * neighbor, 0.0) + ray * dz;
}

void main() {
    bool temporal = gi.temporal.x > 0.5;
    float radius = temporal ? 52.0 : 32.0;
    float limit = temporal ? 400.0 : 240.0;
    ivec2 last = ivec2(gi.sizes.xy) - 1;
    vec2 pixel = gl_FragCoord.xy * gi.sizes.xy / gi.sizes.zw;
    ivec2 p = min(ivec2(pixel), last);
    float z = view_depth(p, last);
    o_bounce = vec4(0.0, 0.0, 0.0, z);
    if (z <= 0.0 || z >= limit) return;

    vec2 scale = view_xy_per_texel(gi.projection0, gi.viewport0, gi.viewport1);
    vec3 ray = view_ray(vec2(p) + 0.5, gi.projection0, gi.projection1, gi.viewport0, gi.viewport1);
    vec3 dx = tangent(p, ivec2(1, 0), last, ray, scale, z);
    vec3 dy = tangent(p, ivec2(0, 1), last, ray, scale, z);
    vec3 surface = cross(dx, dy);
    float n2 = dot(surface, surface);
    if (n2 < 1e-12) return;
    vec3 normal = surface * inversesqrt(n2);
    if (dot(normal, ray) > 0.0) normal = -normal;

    vec2 span = vec2(radius) / (abs(scale) * z);
    span *= min(1.0, (temporal ? 192.0 : 96.0) / max(span.x, span.y));
    ivec2 cell = ivec2(gl_FragCoord.xy) & 1;
    float angle = (float(cell.x + 2 * cell.y) + 0.5) * 0.39269908;
    // Interleave directions across pixels and rotate on each new source frame.
    if (temporal) angle += gi.temporal.z * 2.39996323;
    vec2 direction = vec2(cos(angle), sin(angle));
    vec3 bounced = vec3(0.0);
    // Preserve the fixed three-ring pattern for spatial mode.
    const float rings[3] = float[](0.065, 0.22, 0.50);
    float jitter = fract(dot(vec2(p), vec2(0.06711, 0.00584)) + gi.temporal.z * 0.618034);
    for (int i = 0; i < (temporal ? 5 : 3); ++i) {
        float r = (float(i) + 0.45 + jitter * 0.55) / 5.0;
        float ring = temporal ? 0.025 + 0.84 * r * r : rings[min(i,2)];
        for (int j = 0; j < 4; ++j) {
            ivec2 offset = ivec2(round(direction * span * ring));
            direction = vec2(-direction.y, direction.x);
            ivec2 tap = p + offset;
            if (any(lessThan(tap, ivec2(0))) || any(greaterThan(tap, last))) continue;
            float sample_z = view_depth(tap, last);
            if (sample_z <= 0.0) continue;
            vec3 delta = ray * (sample_z - z) + vec3(vec2(offset) * scale * sample_z, 0.0);
            float distance_sq = dot(delta, delta);
            if (distance_sq < 0.04 || distance_sq >= radius * radius) continue;
            float facing = dot(normal, delta) * inversesqrt(distance_sq);
            if (facing <= 0.07) continue;
            // Test one point on the segment before paying for the color reads.
            // At the screen midpoint, perspective-correct depth is harmonic.
            float mid_z = 2.0 * z * sample_z / (z + sample_z);
            float blockers_z = view_depth((p + tap) / 2, last);
            if (blockers_z > 0.0 && blockers_z < mid_z - max(0.6, mid_z * 0.02)) continue;
            float falloff = 1.0 - distance_sq / (radius * radius);
            float weight = (facing - 0.07) * falloff * falloff;
            vec3 source = max(texelFetch(u_color, tap, 0).rgb - texelFetch(u_effects, tap, 0).rgb, vec3(0.0));
            bounced += source * source * weight;
        }
        direction = vec2(direction.x - direction.y, direction.x + direction.y) * 0.70710678;
    }
    float fade = 1.0 - smoothstep(temporal ? 200.0 : 125.0, limit, z);
    o_bounce.rgb = min(bounced * fade * (temporal ? 0.17 : 0.13), vec3(temporal ? 0.34 : 0.18));
}
