#version 450
#extension GL_GOOGLE_include_directive : require
// Resolve pass for the progressive sky cache (GLSL 450 -> Vulkan SPIR-V).
// Writes the whole destination cache every frame: the texels of this frame's
// phase come from the dense phase sub-image (sky_bake.frag rendered it), every
// other texel is reprojected from the previous cache through the cloud shell
// using this frame's wind and camera delta. A few cheap fetches per texel; the
// expensive ray march never runs here.
layout(location = 0) in vec2 v_ndc;

layout(set = 2, binding = 0) uniform sampler2D u_phase;
layout(set = 2, binding = 1) uniform sampler2D u_prev;

layout(std140, set = 3, binding = 0) uniform CloudUBO {
    vec4 cam_pos;    // xyz = camera world position, w = phase index (-1 for reprojection only)
    vec4 layer;      // x = base height, y = top height, z = planet radius, w = max distance to layer
    vec4 phase;      // xy = phase grid (gx, gy), zw = phase offset (ox, oy) in cache texels
    vec4 cache_size; // xy = cache texels, z = 1 = coarse full refresh, w = 1 = history valid
    vec4 prev_cam;   // xyz = camera of the previous resolve (history reprojection)
    vec4 wind_delta; // xyz = world displacement of the cloud pattern since the previous resolve
} cl;

#include "sky_cache_map.glsl"

layout(location = 0) out vec4 o_color;

const float PI = 3.141592653589793;

// Equirect cache mapping shared with the bake (sky_impl.glsl) and lookup
// (sky_cached.frag): row 0 is the zenith, the last row SKY_CACHE_LAT_MIN.
vec3 sky_cache_dir(vec2 uv)
{
    float lon = (uv.x * 2.0 - 1.0) * PI;
    float lat = SKY_CACHE_LAT_MIN +
                (1.0 - uv.y) * (0.5 * PI - SKY_CACHE_LAT_MIN);
    return vec3(sin(lon) * cos(lat), sin(lat), cos(lon) * cos(lat));
}

// Bilinear fetch with U wrapping (longitude seam) and V clamped to the last row.
vec4 sky_cache_bilinear(sampler2D tex, vec2 uv, vec2 size)
{
    vec2 pos = uv * size - 0.5;
    vec2 base = floor(pos);
    vec2 f = pos - base;
    ivec2 i = ivec2(base);
    int w = int(size.x);
    int h = int(size.y);
    int x0 = ((i.x % w) + w) % w;
    int x1 = (x0 + 1) % w;
    int y0 = clamp(i.y, 0, h - 1);
    int y1 = clamp(i.y + 1, 0, h - 1);
    vec4 a = texelFetch(tex, ivec2(x0, y0), 0);
    vec4 b = texelFetch(tex, ivec2(x1, y0), 0);
    vec4 c = texelFetch(tex, ivec2(x0, y1), 0);
    vec4 d = texelFetch(tex, ivec2(x1, y1), 0);
    return mix(mix(a, b, f.x), mix(c, d, f.x), f.y);
}

void main()
{
    ivec2 p = ivec2(gl_FragCoord.xy);
    ivec2 size = ivec2(cl.cache_size.xy + 0.5);
    ivec2 grid = ivec2(cl.phase.xy + 0.5);
    ivec2 off = ivec2(cl.phase.zw + 0.5);

    if (cl.cache_size.z >= 0.5) {
        // Full refresh: every cache texel, bilinearly upsampled from cell centres.
        vec2 phase_size = vec2(textureSize(u_phase, 0));
        vec2 uv = (vec2(p) + 0.5) / (vec2(grid) * phase_size);
        o_color = sky_cache_bilinear(u_phase, uv, phase_size);
        return;
    }

    // This phase owns the cache texels matching its offset.
    if (cl.cam_pos.w >= 0.0 && p.x % grid.x == off.x && p.y % grid.y == off.y) {
        o_color = texelFetch(u_phase, ivec2(p.x / grid.x, p.y / grid.y), 0);
        return;
    }

    // No history (first frame, stage cut, camera jump): keep the same texel.
    if (cl.cache_size.w < 0.5) {
        o_color = texelFetch(u_prev, p, 0);
        return;
    }

    // Texel centre -> direction -> world point on the cloud shell at mid-height
    // (same planet model as march_clouds in sky_impl.glsl).
    vec2 uv = (vec2(p) + 0.5) / vec2(size);
    vec3 dir = sky_cache_dir(uv);
    float R = cl.layer.z;
    vec3 o = vec3(0.0, R + cl.cam_pos.y, 0.0);
    float shell_r = R + 0.5 * (cl.layer.x + cl.layer.y);
    float b = dot(o, dir);
    float disc = b * b - (dot(o, o) - shell_r * shell_r);
    if (disc <= 0.0) {
        // Ray misses the shell (below the horizon band): copy the same texel.
        o_color = texelFetch(u_prev, p, 0);
        return;
    }
    float t = -b + sqrt(disc);
    if (t <= 0.0) {
        o_color = texelFetch(u_prev, p, 0);
        return;
    }
    vec3 P = cl.cam_pos.xyz + dir * t;

    // The cloud now at P was at P - wind_delta; look it up from the previous camera.
    vec3 history_v = (P - cl.wind_delta.xyz) - cl.prev_cam.xyz;
    float history_len = length(history_v);
    if (history_len < 1e-3) {
        o_color = texelFetch(u_prev, p, 0);
        return;
    }
    vec3 history = history_v / history_len;
    vec2 history_uv = sky_cache_uv(history);
    if (history_uv.y < 0.0 || history_uv.y > 1.0) {
        o_color = texelFetch(u_prev, p, 0);
        return;
    }
    o_color = sky_cache_bilinear(u_prev, history_uv, vec2(size));
}
