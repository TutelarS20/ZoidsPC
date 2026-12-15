#version 450
#extension GL_GOOGLE_include_directive : require
#include "sky_cache_map.glsl"

layout(location = 0) in vec2 v_uv;
layout(location = 0) out vec4 o_color;
layout(set = 2, binding = 0) uniform sampler2D u_depth;
/* Directional cloud cache, or a one-texel visibility probe from the direct sky. */
layout(set = 2, binding = 1) uniform sampler2D u_sky;
layout(std140, set = 3, binding = 0) uniform SolarGlare {
    vec4 screen;     // sun UV, aspect, disc radius in units of visible height
    vec4 sun;        // world direction, intensity
    vec4 world_rect; // visible EFB region without overscan
    vec4 animation;  // time, rotation in turns, sky cache available, reserved
} glare;

const float TAU = 6.28318530718;
const vec2 disc_samples[9] = vec2[](
    vec2(0.0), vec2(0.76, 0.0), vec2(-0.76, 0.0), vec2(0.0, 0.76), vec2(0.0, -0.76),
    vec2(0.53, 0.53), vec2(-0.53, 0.53), vec2(0.53, -0.53), vec2(-0.53, -0.53));

float sky_at(vec2 uv) {
    if (any(lessThan(uv, vec2(0.0))) || any(greaterThanEqual(uv, vec2(1.0))))
        return 0.0;
    ivec2 size = textureSize(u_depth, 0);
    vec2 efb_uv = glare.world_rect.xy + uv * glare.world_rect.zw;
    ivec2 pixel = clamp(ivec2(efb_uv * vec2(size)), ivec2(0), size - 1);
    return texelFetch(u_depth, pixel, 0).r >= 1.0 ? 1.0 : 0.0;
}

float visible_disc(vec2 disc) {
    float visible = 0.0;
    for (int i = 0; i < disc_samples.length(); ++i)
        visible += sky_at(glare.screen.xy + disc * disc_samples[i]);
    return visible / float(disc_samples.length());
}

float cloud_visibility() {
    if (glare.animation.z > 0.5)
        return clamp(textureLod(u_sky, sky_cache_uv(glare.sun.xyz), 0.0).a, 0.0, 1.0);
    return clamp(texelFetch(u_sky, ivec2(0), 0).r, 0.0, 1.0);
}

float ray_hash(float cell) {
    float h = fract(cell * 0.1031);
    h *= h + 33.33;
    return fract(h * (h + h));
}

/* Integer periods keep the rays continuous across the angular seam. */
float ray_noise(float x, float period) {
    float cell = floor(x);
    float f = smoothstep(0.0, 1.0, fract(x));
    return mix(ray_hash(mod(cell, period)), ray_hash(mod(cell + 1.0, period)), f);
}

void main() {
    vec2 quarter_pixel = 0.25 * fwidth(v_uv);
    vec2 delta = (v_uv - glare.screen.xy) * vec2(glare.screen.z, 1.0);
    float radius = length(delta) / 0.25;
    o_color = vec4(0.0);
    if (radius >= 1.0)
        return;

    // The disc controls total brightness. Resolve each glare pixel separately
    // so a roof can hide individual streaks without dimming the open sky.
    vec2 diagonal = quarter_pixel * vec2(1.0, -1.0);
    float coverage = 0.25 * (sky_at(v_uv + quarter_pixel) + sky_at(v_uv - quarter_pixel) +
                             sky_at(v_uv + diagonal) + sky_at(v_uv - diagonal));
    if (coverage == 0.0)
        return;
    vec2 disc = glare.screen.w * vec2(1.0 / glare.screen.z, 1.0);
    float low_sun = smoothstep(-0.04, 0.03, glare.sun.y);
    float visibility = coverage * visible_disc(disc) * cloud_visibility() * glare.sun.w * low_sun;
    if (visibility <= 0.0)
        return;

    float turns = (radius > 1e-5 ? atan(delta.y, delta.x) / TAU : 0.0) - glare.animation.y;
    float time = glare.animation.x;
    float bands = ray_noise(turns * 30.0 + time * 0.17 + radius * 0.54, 30.0);
    float detail = ray_noise(turns * 43.0 - time * 0.21 - radius * 0.76, 43.0);
    float rays = smoothstep(0.22, 0.55, bands * detail);
    float reach = mix(0.52, 1.0, bands);
    float fade = smoothstep(0.035, 0.12, radius) * (1.0 - smoothstep(0.20, reach, radius));
    float halo = exp(-radius * radius * 30.0) * (1.0 - smoothstep(0.65, 1.0, radius));

    vec3 golden = mix(vec3(1.0, 0.88, 0.57), vec3(1.0, 0.62, 0.23), radius);
    vec3 fringe = 0.5 + 0.5 * cos(TAU * (radius * 1.35 + vec3(0.0, 0.67, 0.33)));
    vec3 ray_color = mix(golden, fringe, 0.10 * smoothstep(0.28, 0.92, radius));
    o_color.rgb = visibility * (0.31 * rays * fade * ray_color +
                                0.095 * halo * vec3(1.0, 0.68, 0.31));
}
