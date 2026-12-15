#version 450
#extension GL_GOOGLE_include_directive : require
#include "post_depth.glsl"

layout(set = 2, binding = 0) uniform sampler2D u_depth;
layout(std140, set = 3, binding = 0) uniform GTAO {
    vec4 projection0;
    vec4 projection1;
    vec4 viewport0;
    vec4 viewport1;
    vec4 params; // radius (world units), half-resolution extent (yz), shown EFB height
} ao;
layout(location = 0) out vec4 o_color;

const float pi = 3.14159265;
const int bayer[16] = int[](0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5);

float sample_z(ivec2 p, ivec2 last) {
    float d = texelFetch(u_depth, clamp(p, ivec2(0), last), 0).r;
    return d < 1.0 ? linear_view_depth(d, ao.projection1, ao.viewport1) : 0.0;
}

vec3 offset_position(float z, ivec2 offset, vec3 ray, vec2 pixel_scale, float center_z) {
    return vec3(vec2(offset) * pixel_scale * z, 0.0) + ray * (z - center_z);
}

float horizon_tap(float horizon, float open_cos, ivec2 center, ivec2 offset, ivec2 last,
                  vec3 ray, vec2 pixel_scale, float z, vec3 V, vec3 N, float inv_radius_sq) {
    ivec2 tap = center + offset;
    if (any(lessThan(tap, ivec2(0))) || any(greaterThan(tap, last))) return horizon;
    float sz = sample_z(tap, last);
    if (sz <= 0.0) return horizon;
    vec3 delta = offset_position(sz, offset, ray, pixel_scale, z);
    float dist_sq = dot(delta, delta);
    float inv_dist = inversesqrt(max(dist_sq, 1e-12));
    // Rounded texel offsets need not lie exactly in the slice. Reject coplanar
    // samples before comparing horizons so flat, sloped surfaces stay lit.
    if (dot(N, delta) * inv_dist <= 0.025) return horizon;
    // Pull thin/distant occluders toward the open hemisphere, not toward the camera.
    float weight = 1.0 - smoothstep(0.20, 1.0, dist_sq * inv_radius_sq);
    float sample_cos = dot(delta, V) * inv_dist - 0.025;
    return max(horizon, mix(open_cos, sample_cos, weight));
}

// Jimenez et al.: integral from 0 to h of cos(theta - n) * sin(theta) dtheta.
// The common factor 1/2 cancels when divided by the unoccluded integral.
float integrate_side(float h_cos, float n_cos, float n_sin) {
    float h_sin_sq = max(0.0, 1.0 - h_cos * h_cos);
    return n_cos * h_sin_sq + n_sin * (acos(h_cos) - sqrt(h_sin_sq) * h_cos);
}

void main() {
    ivec2 size = textureSize(u_depth, 0);
    ivec2 shown = ivec2(size.x, int(ao.params.w));
    ivec2 last = shown - 1;
    // Nearest texel to the half-res pixel center, with deterministic ties.
    ivec2 p = (2 * ivec2(gl_FragCoord.xy) + 1) * shown / (2 * ivec2(ao.params.yz));
    float z = sample_z(p, last);
    o_color = vec4(1.0, z, 0.0, 1.0);
    if (z <= 0.0 || z >= 320.0) return;

    vec2 scale = view_xy_per_texel(ao.projection0, ao.viewport0, ao.viewport1);
    vec3 ray = view_ray(vec2(p) + 0.5, ao.projection0, ao.projection1, ao.viewport0, ao.viewport1);
    vec3 V = normalize(-ray);
    ivec2 x = ivec2(1, 0), y = ivec2(0, 1);
    float l = p.x > 0 ? sample_z(p - x, last) : 0.0;
    float r = p.x < last.x ? sample_z(p + x, last) : 0.0;
    float u = p.y > 0 ? sample_z(p - y, last) : 0.0;
    float d = p.y < last.y ? sample_z(p + y, last) : 0.0;
    bool use_l = l > 0.0 && (r <= 0.0 || abs(l - z) < abs(r - z));
    bool use_u = u > 0.0 && (d <= 0.0 || abs(u - z) < abs(d - z));
    float zx = use_l ? l : r, zy = use_u ? u : d;
    float radius = ao.params.x;
    // An isolated thin feature has no trustworthy surface normal on that axis.
    if (zx <= 0.0 || zy <= 0.0 || max(abs(zx - z), abs(zy - z)) > radius * 0.65) return;
    vec3 dx = use_l ? -offset_position(l, -x, ray, scale, z)
                    :  offset_position(r,  x, ray, scale, z);
    vec3 dy = use_u ? -offset_position(u, -y, ray, scale, z)
                    :  offset_position(d,  y, ray, scale, z);
    vec3 N = normalize(cross(dx, dy));
    N = dot(N, V) < 0.0 ? -N : N;

    ivec2 cell = ivec2(gl_FragCoord.xy) & 3;
    float angle = (float(bayer[cell.x + 4 * cell.y]) + 0.5) * (pi / 48.0);
    float jitter = (float(bayer[cell.y + 4 * ((cell.x + 1) & 3)]) + 0.5) / 16.0;
    vec2 dir = vec2(cos(angle), sin(angle));
    const mat2 rotate60 = mat2(0.5, 0.8660254, -0.8660254, 0.5);
    vec2 efb_per_half = vec2(size.x, ao.params.w) / ao.params.yz;
    // GX focal lengths in half-res pixels, with widescreen and viewport scale.
    vec2 focal = 1.0 / abs(scale * efb_per_half);
    float inv_radius_sq = 1.0 / (radius * radius);
    float visible = 0.0, open = 0.0;
    for (int slice = 0; slice < 3; ++slice, dir = rotate60 * dir) {
        vec3 tangent = vec3(dir * vec2(sign(scale.x), sign(scale.y)), 0.0);
        tangent = normalize(tangent - V * dot(tangent, V));
        float nc = dot(N, V), ns = dot(N, tangent);
        float len_sq = nc * nc + ns * ns;
        if (len_sq < 1e-8) continue;
        vec2 n = vec2(nc, ns) * inversesqrt(len_sq);
        float hp = -n.y, hm = n.y; // open hemisphere limits, in cosine space
        vec2 extent = focal * dir * (radius / z);
        vec2 stride = extent * (clamp(length(extent), 3.0, 48.0) / length(extent)) * efb_per_half;
        for (int step = 0; step < 3; ++step) {
            float t = (float(step) + 0.55 + 0.45 * jitter) / 3.0;
            ivec2 offset = ivec2(round(stride * (t * (0.55 + 0.45 * t))));
            if (all(equal(offset, ivec2(0)))) continue;
            hp = horizon_tap(hp, -n.y, p, offset, last, ray, scale, z, V, N, inv_radius_sq);
            hm = horizon_tap(hm,  n.y, p, -offset, last, ray, scale, z, V, N, inv_radius_sq);
        }
        // Normalize against the same quadrature with open horizons, so a
        // tilted unoccluded plane remains white for every dither orientation.
        float unoccluded = 2.0 * (n.x + n.y * atan(n.y, max(n.x, 1e-7)));
        float coverage = (hp == -n.y && hm == n.y) ? unoccluded :
            integrate_side(clamp(hp, -1.0, 1.0), n.x, n.y) +
            integrate_side(clamp(hm, -1.0, 1.0), n.x, -n.y);
        float projected = sqrt(len_sq);
        visible += coverage * projected;
        open += unoccluded * projected;
    }
    float visibility = clamp(visible / max(open, 1e-6), 0.0, 1.0);
    o_color.r = mix(visibility, 1.0, smoothstep(180.0, 320.0, z));
}
