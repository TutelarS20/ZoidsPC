#version 450
#extension GL_GOOGLE_include_directive : require
#include "post_depth.glsl"

layout(set = 2, binding = 0) uniform sampler2D u_raw;
layout(set = 2, binding = 1) uniform sampler2D u_depth;
layout(set = 2, binding = 2) uniform sampler2D u_history;
layout(set = 2, binding = 3) uniform sampler2D u_history_depth;

layout(std140, set = 3, binding = 0) uniform FogTemporal {
    vec4 src_rect;          // floats 0..3
    vec4 inv_view[3];       // 4..15
    vec4 projection0;       // 16..19
    vec4 projection1;       // 20..23
    vec4 viewport0;         // 24..27
    vec4 viewport1;         // 28..31

    vec4 prev_inv_view[3];  // 32..43; retained with the history camera
    vec4 prev_view[3];      // 44..55
    vec4 prev_projection0;  // 56..59
    vec4 prev_projection1;  // 60..63
    vec4 prev_viewport0;    // 64..67
    vec4 prev_viewport1;    // 68..71
    vec4 prev_src_rect;     // 72..75

    vec4 control;           // 76: history valid; 77: sky fog distance
} fog;

layout(location = 0) out vec4 o_fog;
layout(location = 1) out float o_depth;

vec2 raw_uv(ivec2 pixel)
{
    return fog.src_rect.xy +
        (vec2(pixel) + 0.5) / vec2(textureSize(u_raw, 0)) * fog.src_rect.zw;
}

float raw_depth(vec2 uv)
{
    ivec2 size = textureSize(u_depth, 0);
    ivec2 pixel = clamp(ivec2(uv * vec2(size)), ivec2(0), size - 1);
    return texelFetch(u_depth, pixel, 0).r;
}

/* Positive linear view Z for geometry; negative fog distance for sky. */
float signed_depth(ivec2 pixel)
{
    float depth = raw_depth(raw_uv(pixel));
    return depth >= 1.0
        ? -max(fog.control.y, 0.001)
        : max(linear_view_depth(depth, fog.projection1, fog.viewport1), 0.001);
}

bool depth_matches(float sample_z, float expected_z, bool sky)
{
    if (isnan(sample_z) || isinf(sample_z) || sample_z == 0.0)
        return false;
    if ((sample_z < 0.0) != sky)
        return false;
    return abs(abs(sample_z) - expected_z) / max(expected_z, 0.001) <= 0.08;
}

bool in_previous_viewport(vec2 pixel)
{
    return all(greaterThanEqual(pixel, fog.prev_viewport0.xy)) &&
           all(lessThan(pixel, fog.prev_viewport0.xy + fog.prev_viewport0.zw));
}

void main()
{
    ivec2 size = textureSize(u_raw, 0);
    ivec2 center = clamp(ivec2(gl_FragCoord.xy), ivec2(0), size - 1);
    vec4 current = texelFetch(u_raw, center, 0);
    float center_z = signed_depth(center);
    bool sky = center_z < 0.0;

    o_fog = current;
    o_depth = center_z;

    if (fog.control.x < 0.5)
        return;

    /* Clamp only against current raw samples on the same depth layer. */
    vec4 lo = current;
    vec4 hi = current;
    for (int y = -1; y <= 1; ++y) {
        for (int x = -1; x <= 1; ++x) {
            ivec2 tap = center + ivec2(x, y);
            if (any(lessThan(tap, ivec2(0))) ||
                any(greaterThanEqual(tap, size)))
                continue;

            float tap_z = signed_depth(tap);
            if (!depth_matches(tap_z, abs(center_z), sky))
                continue;

            vec4 value = texelFetch(u_raw, tap, 0);
            lo = min(lo, value);
            hi = max(hi, value);
        }
    }

    vec2 uv = raw_uv(center);
    vec3 ray = view_ray(uv * vec2(textureSize(u_depth, 0)),
                        fog.projection0, fog.projection1,
                        fog.viewport0, fog.viewport1);

    /* Sky uses the same finite endpoint distance as march_volfog(). */
    vec3 view_position = sky
        ? normalize(ray) * abs(center_z)
        : ray * center_z;

    vec4 vp = vec4(view_position, 1.0);
    vec3 world = vec3(dot(fog.inv_view[0], vp),
                      dot(fog.inv_view[1], vp),
                      dot(fog.inv_view[2], vp));

    vec4 wp = vec4(world, 1.0);
    vec3 previous = vec3(dot(fog.prev_view[0], wp),
                         dot(fog.prev_view[1], wp),
                         dot(fog.prev_view[2], wp));

    float previous_z = -previous.z;
    if (!(previous_z > 0.001))
        return;

    /*
     * Exact inverse of post_depth.glsl's view_ray().
     * GX perspective offsets, EFB-scaled viewport and widen all participate.
     */
    vec2 previous_ray = previous.xy / previous_z;
    vec2 projection_offset =
        vec2(fog.prev_projection0.z, fog.prev_projection1.x) /
        fog.prev_projection0.yw;

    vec2 previous_pixel =
        fog.prev_viewport0.xy + fog.prev_viewport0.zw * 0.5 +
        (previous_ray - projection_offset) /
        view_xy_per_texel(fog.prev_projection0,
                          fog.prev_viewport0, fog.prev_viewport1);

    if (!in_previous_viewport(previous_pixel))
        return;

    vec2 previous_efb_uv =
        previous_pixel / vec2(textureSize(u_depth, 0));
    vec2 previous_uv =
        (previous_efb_uv - fog.prev_src_rect.xy) / fog.prev_src_rect.zw;

    if (any(lessThan(previous_uv, vec2(0.0))) ||
        any(greaterThanEqual(previous_uv, vec2(1.0))))
        return;

    /*
     * Geometry compares against its predicted previous-camera Z.
     * Sky's stored distance remains the configured finite fog distance.
     */
    float expected_z = sky ? abs(center_z) : previous_z;

    /* Manual bilinear history sampling, rejecting each incompatible tap. */
    ivec2 history_size = textureSize(u_history, 0);
    vec2 grid = previous_uv * vec2(history_size) - 0.5;
    ivec2 base = ivec2(floor(grid));
    vec2 blend = fract(grid);

    vec4 history_sum = vec4(0.0);
    float weight_sum = 0.0;

    for (int i = 0; i < 4; ++i) {
        ivec2 offset = ivec2(i & 1, i >> 1);
        ivec2 tap = base + offset;
        if (any(lessThan(tap, ivec2(0))) ||
            any(greaterThanEqual(tap, history_size)))
            continue;

        vec2 tap_efb_uv = fog.prev_src_rect.xy +
            (vec2(tap) + 0.5) / vec2(history_size) * fog.prev_src_rect.zw;
        if (!in_previous_viewport(tap_efb_uv * vec2(textureSize(u_depth, 0))))
            continue;

        float history_z = texelFetch(u_history_depth, tap, 0).r;
        if (!depth_matches(history_z, expected_z, sky))
            continue;

        vec2 bilinear = mix(1.0 - blend, blend, vec2(offset));
        float weight = bilinear.x * bilinear.y;
        history_sum += texelFetch(u_history, tap, 0) * weight;
        weight_sum += weight;
    }

    if (weight_sum <= 0.000001)
        return;

    vec4 history = clamp(history_sum / weight_sum, lo, hi);
    o_fog = mix(history, current, 0.12);
}
