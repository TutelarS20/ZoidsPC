#version 450
#extension GL_GOOGLE_include_directive : require
#include "sky_cache_map.glsl"
#include "post_depth.glsl"

layout(location = 0) in vec2 v_uv;
layout(location = 0) out vec4 o_color;
layout(set = 2, binding = 0) uniform sampler2D u_source;
layout(set = 2, binding = 1) uniform sampler2D u_depth;
layout(std140, set = 3, binding = 0) uniform SunShafts {
    vec4 screen;     // sun UV, aspect, unused
    vec4 sun_color;
    vec4 world_rect;
    vec4 forward;    // xyz world forward, w vertical half-FOV tangent
    vec4 right;      // xyz world right, w aspect
    vec4 up;
    vec4 params;     // pass: mask or gather, cached sky, strength, unused
    vec4 projection1;
    vec4 viewport1;
} shafts;

float sky_depth_coverage(vec2 uv) {
    ivec2 size = textureSize(u_depth, 0);
    vec2 coord = shafts.world_rect.xy + uv * shafts.world_rect.zw;
    ivec2 pixel = ivec2(coord * vec2(size) - 0.5);
    float sky = 0.0;
    for (int i = 0; i < 4; ++i) {
        ivec2 offset = ivec2(i & 1, i >> 1);
        float depth = texelFetch(u_depth, clamp(pixel + offset, ivec2(0), size - 1), 0).r;
        sky += depth >= 1.0 ? 1.0 : 0.0;
    }
    return sky * 0.25;
}

float sky_light(vec2 uv) {
    float open_sky = sky_depth_coverage(uv);
    if (open_sky <= 0.0)
        return 0.0;

    float transmission;
    if (shafts.params.y > 0.5) {
        vec2 ndc = vec2(uv.x * 2.0 - 1.0, 1.0 - uv.y * 2.0);
        vec3 ray = normalize(shafts.forward.xyz +
                             shafts.right.xyz * (ndc.x * shafts.forward.w * shafts.right.w) +
                             shafts.up.xyz * (ndc.y * shafts.forward.w));
        transmission = textureLod(u_source, sky_cache_uv(ray), 0.0).a;
    } else {
        transmission = texelFetch(u_source, ivec2(0), 0).r;
    }
    return open_sky * clamp(transmission, 0.0, 1.0);
}

// Compare the opening along this ray with the sky on either side. Uniform
// sky contributes no directional contrast. Cache it once in the mask so the
// radial pass only needs one filtered sample per step.
const float source_radius = 0.22;
float source_mask(float radius) {
    if (radius >= source_radius) return 0.0;
    float center = sky_light(v_uv);
    if (center <= 0.0) return 0.0;
    vec2 axis = v_uv - shafts.screen.xy;
    vec2 side = 0.36 * vec2(-axis.y / shafts.screen.z, axis.x * shafts.screen.z);
    float adjacent = 0.5 * (sky_light(v_uv + side) + sky_light(v_uv - side));
    float halo = exp(-88.0 * radius * radius) * (1.0 - smoothstep(0.17, source_radius, radius));
    return halo * (0.075 * center + 1.65 * max(center - adjacent, 0.0));
}

float radial_shafts(float radius) {
    const int taps = 32;
    vec2 axis = (v_uv - shafts.screen.xy) / radius;
    float reach = min(radius, source_radius);
    float light = 0.0;
    for (int i = 0; i < taps; ++i) {
        float d = (float(i) + 0.5) * reach / float(taps);
        vec2 uv = shafts.screen.xy + axis * d;
        light += textureLod(u_source, uv, 0.0).r;
    }
    light /= float(taps);
    // Roll off intense slivers without flattening the weaker shafts.
    return light / (1.0 + 0.85 * light);
}

void main() {
    float radius = length((v_uv - shafts.screen.xy) * vec2(shafts.screen.z, 1.0));
    if (shafts.params.x < 0.5) {
        o_color = vec4(source_mask(radius), 0.0, 0.0, 1.0);
        return;
    }
    o_color = vec4(0.0);
    if (radius >= 0.72 || radius <= 0.02)
        return;

    // The visible length of the beam ends at the first opaque surface.
    float depth = textureLod(u_depth, shafts.world_rect.xy + v_uv * shafts.world_rect.zw, 0.0).r;
    if (depth >= 1.0) return;
    float path = 1.0;
    if (shafts.viewport1.y > shafts.viewport1.x) {
        float z = linear_view_depth(depth, shafts.projection1, shafts.viewport1);
        path = smoothstep(8.0, 135.0, z);
    }
    float falloff = smoothstep(0.02, 0.10, radius) * (1.0 - smoothstep(0.31, 0.72, radius));
    o_color.rgb = shafts.sun_color.rgb * (radial_shafts(radius) * path * falloff * shafts.params.z);
}
