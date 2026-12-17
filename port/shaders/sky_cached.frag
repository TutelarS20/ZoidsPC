#version 450
#extension GL_GOOGLE_include_directive : require

layout(location = 0) in vec2 v_ndc;
layout(set = 2, binding = 0) uniform sampler2D u_sky_cache;

layout(std140, set = 3, binding = 0) uniform SkyUBO {
    vec4 cam_fwd;
    vec4 cam_right;
    vec4 cam_up;
    vec4 sun_dir;
    vec4 zenith_col;
    vec4 horizon_col;
    vec4 ground_col;
    vec4 sun_col;
    vec4 cloud_col;
    vec4 fog_tint;
    vec4 zi;
    vec4 lightning;
} sky;

#include "sky_cache_map.glsl"
#include "sky_stars.glsl"
#include "sky_zi.glsl"
#include "sky_tonemap.glsl"

layout(location = 0) out vec4 o_color;

float hash21(vec2 p)
{
    p = fract(p * vec2(123.34, 456.21));
    p += dot(p, p + 45.32);
    return fract(p.x * p.y);
}

/* Cubic B-spline reconstruction from four bilinear taps (fast bicubic trick).
   U wraps across the longitude seam (REPEAT sampler), V clamps to the last row. */
vec4 texture_sky_bicubic(sampler2D tex, vec2 uv)
{
    vec2 size = vec2(textureSize(tex, 0));
    vec2 inv_size = 1.0 / size;
    vec2 coord = uv * size - 0.5;
    vec2 f = fract(coord);
    vec2 base = floor(coord);

    vec2 f2 = f * f;
    vec2 f3 = f2 * f;
    vec2 w0 = (-f3 + 3.0 * f2 - 3.0 * f + 1.0) * (1.0 / 6.0);
    vec2 w1 = ( 3.0 * f3 - 6.0 * f2 + 4.0) * (1.0 / 6.0);
    vec2 w2 = (-3.0 * f3 + 3.0 * f2 + 3.0 * f + 1.0) * (1.0 / 6.0);
    vec2 w3 = f3 * (1.0 / 6.0);

    /* Taps sit between texel pairs: (-1,0), (1,2) per axis. */
    vec4 s = vec4(w0.x + w1.x, w2.x + w3.x, w0.y + w1.y, w2.y + w3.y);
    vec4 c = base.xxyy + vec2(-0.5, 1.5).xyxy;
    vec4 off = (c + vec4(w1.x, w3.x, w1.y, w3.y) / s) * inv_size.xxyy;

    vec4 s0 = textureLod(tex, off.xz, 0.0);
    vec4 s1 = textureLod(tex, off.yz, 0.0);
    vec4 s2 = textureLod(tex, off.xw, 0.0);
    vec4 s3 = textureLod(tex, off.yw, 0.0);

    float fx = s.x / (s.x + s.y);
    float fy = s.z / (s.z + s.w);
    return mix(mix(s3, s2, fx), mix(s1, s0, fx), fy);
}

void main()
{
    float tan_y = sky.cam_fwd.w;
    float tan_x = tan_y * sky.cam_right.w;
    vec3 dir = normalize(sky.cam_fwd.xyz +
                         sky.cam_right.xyz * (v_ndc.x * tan_x) +
                         sky.cam_up.xyz * (v_ndc.y * tan_y));

    /* Equirect cache covering SKY_CACHE_LAT_MIN..+PI/2: v = 0 zenith, 1 = LAT_MIN.
       Directions below LAT_MIN clamp to the last row (sampler clamps V). */
    vec2 uv = sky_cache_uv(dir);

    /* Explicit LOD 0 avoids longitude-seam derivative artifacts. */
    vec4 background = texture_sky_bicubic(u_sky_cache, uv);

    vec3 col;
    if (sky.zi.w == 0.0) {
        float sun_dot = dot(dir, normalize(sky.sun_dir.xyz));
        float sun_vis = smoothstep(-0.04, 0.03, dir.y);
        float disk = smoothstep(0.99972, 0.99990, sun_dot) * 1.85;

        col = background.rgb +
              sky.sun_col.rgb * disk * sky.sun_dir.w *
              sun_vis * background.a;

        float star_str = sky.sun_col.w;
        if (star_str > 0.01 && dir.y > 0.0)
            col += star_points(dir, sky.cam_up.w) * smoothstep(0.03, 0.35, dir.y) * star_str * background.a;
    }
    else {
        col = background.rgb;
        vec3 s = normalize(sky.sun_dir.xyz);
        if (sky.zi.w == 1.0)
            col += zi_sun_disk(dir,s,sky.sun_col.rgb,sky.sun_dir.w)*background.a;
        vec4 moon = vec4(0.0);
        if (sky.zi.w == 2.0)
            moon = zi_moons(dir,s,sky.zi.z);
        vec3 points = vec3(0.0);
        float star_str = sky.sun_col.w;
        if (star_str > 0.01 && dir.y > 0.0)
            points = star_points(dir,sky.cam_up.w)*vec3(0.94,0.99,1.04)*
                     (smoothstep(0.03,0.35,dir.y)*star_str);
        col += (points*(1.0-moon.a)+moon.rgb)*background.a;
    }

    if (sky.lightning.x > 0.0)
        col += zi_lightning(dir, sky.lightning, background.a);
    col = sky_tonemap(col, sky.zi.x);
    float dither = (hash21(gl_FragCoord.xy) - 0.5) / 255.0;
    o_color = vec4(clamp(col + dither, 0.0, 1.0), 1.0);
}
