// Per-map procedural atmospheric sky shader (GLSL 450 -> Vulkan SPIR-V).
// Features 3-stop Rayleigh sky, crisp Mie solar/lunar disk, sweeping double-domain-warped
// 7-octave FBM clouds with directional sun self-shadowing, high wispy cirrus streaks,
// starry night sky, and tight horizon map-fog harmony.
// Portable to any native Vulkan renderer: bind SkyUBO (176 bytes, std140) and draw 3 vertices.

// Volumetric cloud lighting depth: 0 reproduces the original flat lighting exactly,
// 1 enables the deeper light march, multiple-scattering octaves and height ambient.
#define CLOUD_DEPTH 1

layout(location = 0) in vec2 v_ndc;

layout(std140, set = 3, binding = 0) uniform SkyUBO {
    vec4 cam_fwd;     // xyz = camera forward (unit), w = tan(fov_y * 0.5)
    vec4 cam_right;   // xyz = camera right   (unit), w = aspect * widen
    vec4 cam_up;      // xyz = camera up      (unit), w = elapsed time (seconds)
    vec4 sun_dir;     // xyz = WORLD-space direction toward sun/moon (unit), w = intensity
    vec4 zenith_col;  // rgb = zenith color,          w = cloud_coverage (0..1)
    vec4 horizon_col; // rgb = horizon color,         w = cloud_speed
    vec4 ground_col;  // rgb = below-horizon color,   w = haze_strength
    vec4 sun_col;     // rgb = sun/moon color,        w = star_strength (0..1)
    vec4 cloud_col;   // rgb = lit cloud color,       w = cloud_scale
    vec4 fog_tint;    // rgb = map fog color,         w = fog_blend (0..1)
    vec4 zi;
    vec4 lightning;
} sky;

#ifdef SKY_VOLUME_CLOUDS
layout(set = 2, binding = 0) uniform sampler2D u_cloud_noise;
layout(std140, set = 3, binding = 1) uniform CloudUBO {
    vec4 cam_pos;    // xyz = camera world position, w = phase index (0..N-1)
    vec4 layer;      // x = base height, y = top height, z = planet radius, w = max distance to layer
    vec4 phase;      // xy = phase grid (gx, gy), zw = phase offset (ox, oy) in cache texels
    vec4 cache_size; // xy = cache texels (W, H), z = 1 = coarse full refresh, w = 1 = history valid
    vec4 prev_cam;   // xyz = camera of the previous resolve (used by sky_cache_resolve.frag)
    vec4 wind_delta; // xyz = world displacement of the cloud pattern (used by sky_cache_resolve.frag)
} cl;

/* Cache texel this fragment fills. The phase bake renders into a dense sub-image
   holding one interleaved phase of the cache, so its cache coordinate comes from
   the phase grid rather than gl_FragCoord; the jitter stays stable in cache space. */
vec2 sky_cache_texel(void)
{
#ifdef SKY_CACHE_BAKE
    vec2 xy = floor(gl_FragCoord.xy) * cl.phase.xy + cl.phase.zw + 0.5;
    return min(xy, cl.cache_size.xy - 0.5);
#else
    return gl_FragCoord.xy;
#endif
}
#endif

layout(location = 0) out vec4 o_color;

float hash21(vec2 p)
{
    p = fract(p * vec2(123.34, 456.21));
    p += dot(p, p + 45.32);
    return fract(p.x * p.y);
}

vec2 hash22(vec2 p)
{
    vec3 p3 = fract(vec3(p.xyx) * vec3(0.1031, 0.1030, 0.0973));
    p3 += dot(p3, p3.yzx + 33.33);
    return fract((p3.xx + p3.yz) * p3.zy);
}

float hash31(vec3 p)
{
    p = fract(p * 0.1031);
    p += dot(p, p.yzx + 33.33);
    return fract((p.x + p.y) * p.z);
}

// Quintic-interpolated value noise (C2 continuous, zero grid seams)
float vnoise(vec2 p)
{
    vec2 i = floor(p);
    vec2 f = fract(p);
    vec2 u = f * f * f * (f * (f * 6.0 - 15.0) + 10.0);
    float a = hash22(i).x;
    float b = hash22(i + vec2(1.0, 0.0)).x;
    float c = hash22(i + vec2(0.0, 1.0)).x;
    float d = hash22(i + vec2(1.0, 1.0)).x;
    return mix(mix(a, b, u.x), mix(c, d, u.x), u.y);
}

float fbm(vec2 p, int octs)
{
    const mat2 m = mat2(0.80, -0.60, 0.60, 0.80);
    float v = 0.0;
    float a = 0.5;
    float norm = 0.0;
    for (int i = 0; i < octs; i++) {
        v += a * vnoise(p);
        norm += a;
        p = m * p * 2.04 + vec2(17.3, 9.1);
        a *= 0.52;
    }
    return v / norm;
}

// Big, sweeping, feathery clouds via double-domain-warped multi-octave FBM (no round blobs!)
float cloud_fbm(vec2 p, float coverage, float time, float speed)
{
    vec2 wind = vec2(0.020, 0.009) * time * speed;
    vec2 q = p + wind;
    // Broad, rounded cloud masses with smaller eroded edges.
    vec2 warp = vec2(fbm(q * 0.65 + vec2(4.2, 9.1), 3),
                     fbm(q * 0.65 + vec2(8.3, 2.8), 3)) - 0.5;
    vec2 shape = q * vec2(0.85, 1.05) + warp * 0.48;
    float body = fbm(shape, 5);
    float detail = fbm(q * 3.2 + warp * 0.7, 3);
    float d = body - (1.0 - detail) * 0.14;
    float threshold = mix(0.64, 0.25, clamp(coverage, 0.0, 1.0));
    return smoothstep(threshold, threshold + 0.18, d);
}

// High-altitude wind-swept cirrus streaks
float cirrus_fbm(vec2 p, float time, float speed)
{
    vec2 wind = vec2(0.020, 0.009) * time * speed * 0.55;
    vec2 q = p + wind;
    float w = fbm(q * 0.35, 3);
    float s = fbm(vec2(q.x * 0.40 + w * 1.40, q.y * 1.85 - w * 0.60), 5);
    return smoothstep(0.54, 0.83, s);
}

#include "sky_cache_map.glsl"
#include "sky_stars.glsl"
#include "sky_zi.glsl"
#include "sky_tonemap.glsl"

vec3 star_nebula(vec3 dir)
{
    float band = exp(-pow(dot(dir, normalize(vec3(0.35, 0.78, -0.52))) * 3.4, 2.0));
    float neb = fbm(dir.xz / (abs(dir.y) + 0.65) * 2.2 + vec2(3.1, 1.7), 4);
    return vec3(0.06, 0.09, 0.18) * band * smoothstep(0.38, 0.86, neb);
}

vec3 starfield(vec3 dir, float time)
{
    return star_points(dir, time) + star_nebula(dir);
}

#ifdef SKY_VOLUME_CLOUDS
#define CLOUD_STEPS 32
#if CLOUD_DEPTH
#define CLOUD_LIGHT_STEPS 6
#else
#define CLOUD_LIGHT_STEPS 4
#endif
// March tuning: DETAIL samples are dt long; SEARCH samples skip empty air with
// CLOUD_SEARCH_MUL * dt steps and hand the ray back to DETAIL at the first hit.
// After CLOUD_EMPTY_TO_SEARCH consecutive empty DETAIL samples the ray searches again.
#define CLOUD_EMPTY_TO_SEARCH 3
#define CLOUD_SEARCH_MUL 2.0
#define CLOUD_SIGMA 0.010
#define CLOUD_WORLD_SCALE 2600.0
#define CLOUD_WIND_SPEED 22.0

float cnoise(vec3 p)
{
    vec3 i = floor(p);
    vec3 f = fract(p);
    f = f * f * (3.0 - 2.0 * f);
    vec2 uv = i.xy + vec2(37.0, 17.0) * i.z + f.xy;
    vec2 rg = textureLod(u_cloud_noise, (uv + 0.5) / 256.0, 0.0).rg;
    return mix(rg.x, rg.y, f.z);
}

float remap01(float v, float lo, float hi)
{
    return clamp((v - lo) / max(hi - lo, 1e-4), 0.0, 1.0);
}

// Henyey-Greenstein without the 1/(4*pi) factor (1.0 = isotropic).
float hg(float mu, float g)
{
    float g2 = g * g;
    return (1.0 - g2) / pow(max(1.0 + g2 - 2.0 * g * mu, 1e-3), 1.5);
}

// Density stages, in cost order, so a march sample evaluates each one at most once.
// q = (p + wind) * (scale / CLOUD_WORLD_SCALE) is the scaled world position.

// (a) World-anchored weather map: the two 2D weather cnoise (xz only) folded into coverage.
float cloud_weather(vec3 q, float coverage)
{
    float wm = cnoise(vec3(q.xz * 0.23, 1.7)) * 0.65 + cnoise(vec3(q.xz * 0.61, 5.3)) * 0.35;
    return clamp(coverage * 1.15 + (wm - 0.5) * 0.9, 0.0, 1.0);
}

// (b) Vertical profile from height and coverage (no noise).
float cloud_profile(float h, float cov)
{
    float top_h = mix(0.45, 1.0, cov);
    return smoothstep(0.0, 0.12, h) * (1.0 - smoothstep(top_h * 0.55, top_h, h));
}

// (c) 3-octave base shape remapped to the coarse density.
float cloud_base(vec3 q, float cov, float profile)
{
    vec3 s = q * vec3(1.0, 1.6, 1.0);
    float shape = cnoise(s) * 0.55 + cnoise(s * 2.07 + 11.3) * 0.30 + cnoise(s * 4.13 + 23.1) * 0.15;
    return clamp((shape - (1.0 - cov * 0.8)) * 3.0, 0.0, 1.0) * profile;
}

// (d) 2-octave erosion of an already known coarse density (primary march only).
float cloud_erode(float d, vec3 q, float h)
{
    float ero = cnoise(q * 9.1 + 3.7) * 0.6 + cnoise(q * 19.7 + 8.9) * 0.4;
    return remap01(d, ero * 0.32 * (1.0 - 0.5 * h), 1.0);
}

// Coarse density (a + b + c, never eroded): what the light march and SEARCH samples use.
// Returns 0 before touching the 3D shape noise when the profile is already empty.
// q receives the scaled world position so the caller can erode that same sample.
float cloud_coarse(vec3 p, float h, float coverage, float scale, vec3 wind, out vec3 q)
{
    q = (p + wind) * (scale / CLOUD_WORLD_SCALE);
    float cov = cloud_weather(q, coverage);
    float profile = cloud_profile(h, cov);
    if (profile <= 0.0)
        return 0.0;
    return cloud_base(q, cov, profile);
}

// Returns rgb = in-scattered light, a = transmittance.
vec4 march_clouds(vec3 dir, vec3 sun_d, float coverage, float scale, float time, float speed, float sun_i)
{
    float R = cl.layer.z;
    vec3 cam = cl.cam_pos.xyz;
    vec3 o = vec3(0.0, R + cam.y, 0.0);
    float rb = R + cl.layer.x;
    float rt = R + cl.layer.y;
    float b = dot(o, dir);
    float oo = dot(o, o);
    float hb = b * b - (oo - rb * rb);
    float ht = b * b - (oo - rt * rt);
    if (ht < 0.0)
        return vec4(0.0, 0.0, 0.0, 1.0);
    float t_top = -b + sqrt(ht);
    float cam_r = sqrt(oo);
    float t0;
    float t1;
    if (cam_r < rb) {
        t0 = -b + sqrt(max(hb, 0.0));
        t1 = t_top;
    } else if (cam_r < rt) {
        t0 = 0.0;
        float t_base = -b - sqrt(max(hb, 0.0));
        t1 = (hb > 0.0 && t_base > 0.0) ? t_base : t_top;
    } else {
        return vec4(0.0, 0.0, 0.0, 1.0);
    }
    if (t1 <= t0 || t0 > cl.layer.w)
        return vec4(0.0, 0.0, 0.0, 1.0);
    t1 = min(t1, t0 + 9000.0);

    float dt = (t1 - t0) / float(CLOUD_STEPS);
    vec2 jp = sky_cache_texel();
    float jitter = fract(52.9829189 * fract(dot(jp, vec2(0.06711056, 0.00583715))));
    vec3 wind = vec3(1.0, 0.0, 0.42) * time * speed * CLOUD_WIND_SPEED;
    float mu = dot(dir, sun_d);
#if CLOUD_DEPTH
    // Multiple-scattering phase: every octave widens the lobe (g *= b) with a
    // smaller weight (contribution *= c), normalized to keep the mean brightness.
    float phase = 0.0;
    {
        float g_fwd = 0.62;
        float g_back = -0.22;
        float w = 1.0;
        for (int k = 0; k < 3; k++) {
            phase += mix(hg(mu, g_fwd), hg(mu, g_back), 0.30) * w;
            g_fwd *= 0.5;
            g_back *= 0.5;
            w *= 0.5;
        }
        phase *= 1.0 / 1.75;
    }
#else
    float phase = mix(hg(mu, 0.62), hg(mu, -0.22), 0.30);
#endif
    vec3 sun_light = sky.sun_col.rgb * (0.25 + 0.90 * sun_i);
    vec3 amb_top = mix(sky.zenith_col.rgb, sky.horizon_col.rgb, 0.35);
    vec3 amb_bot = mix(sky.horizon_col.rgb, sky.ground_col.rgb, 0.5) * 0.65;
    // Clear blue domes have white clouds even over a dusty horizon.
    vec3 cloud_horizon = sky.horizon_col.rgb;
    if (sky.zi.y > 0.0) {
        cloud_horizon = vec3(0.73, 0.85, 0.98);
        amb_top = mix(sky.zenith_col.rgb, cloud_horizon, 0.74);
        amb_bot = cloud_horizon * 0.85;
        sun_light = mix(sun_light, vec3(sun_light.r), 0.88);
    }

    float T = 1.0;
    vec3 S = vec3(0.0);
    float t = t0 + dt * jitter;
    // Two-mode march. SEARCH samples only evaluate the coarse density and jump
    // CLOUD_SEARCH_MUL * dt through empty air; on a hit the ray steps back to the last
    // empty sample and re-enters in DETAIL (coarse + erosion + lighting, dt steps).
    // Search samples contribute no opacity, so only DETAIL steps integrate.
    float t_empty = t0;
    bool searching = true;
    int empty_detail = 0;
    for (int i = 0; i < CLOUD_STEPS * 2; i++) {
        if (T < 0.02)
            break;
        if (t >= t1)
            break;
        float step_len = (searching ? dt * CLOUD_SEARCH_MUL : dt);
        step_len = min(step_len, t1 - t);
        if (step_len <= 0.0)
            break;

        vec3 pc = o + dir * t;
        float h = (length(pc) - rb) / (rt - rb);
        bool in_layer = (h >= 0.0 && h <= 1.0);
        vec3 pw = cam + dir * t;
        vec3 q = vec3(0.0);
        float d = 0.0;
        if (in_layer)
            d = cloud_coarse(pw, h, coverage, scale, wind, q);

        if (searching) {
            if (d > 0.001) {
                // Cloud ahead: step back one search step (never past the last known
                // empty sample) and continue with dt steps.
                t = max(t - step_len, t_empty);
                searching = false;
                empty_detail = 0;
            } else {
                t_empty = t;
                t += step_len;
            }
            continue;
        }

        if (d > 0.001)
            d = cloud_erode(d, q, h);
        if (d <= 0.001) {
            // Negligible sample: no lighting, and enough of them hand the ray back to SEARCH.
            t += step_len;
            if (++empty_detail >= CLOUD_EMPTY_TO_SEARCH) {
                searching = true;
                t_empty = t;
                empty_detail = 0;
            }
            continue;
        }
        empty_detail = 0;

        float od = 0.0;
#if CLOUD_DEPTH
        // Finer first step, still growing geometrically: thick interiors gather
        // enough optical depth to go dark while the near field stays resolved.
        float ls = 70.0;
#else
        float ls = 90.0;
#endif
        vec3 lp = pw;
        for (int j = 0; j < CLOUD_LIGHT_STEPS; j++) {
            lp += sun_d * ls;
            float lh = (length(o + (lp - cam)) - rb) / (rt - rb);
            if (lh > 1.0)
                break;
            vec3 lq;
            od += cloud_coarse(lp, clamp(lh, 0.0, 1.0), coverage, scale, wind, lq) * ls;
            ls *= 1.7;
        }
#if CLOUD_DEPTH
        // Cheap multiple scattering: each octave attenuates less (extinction *= a)
        // and contributes less (c), so thin edges gain light and cores keep a soft
        // floor instead of going black. Three fixed octaves, no extra noise.
        float ms = 0.0;
        float ext = od * CLOUD_SIGMA;
        float ms_w = 1.0;
        for (int k = 0; k < 3; k++) {
            ms += exp(-ext) * ms_w;
            ext *= 0.5;
            ms_w *= 0.5;
        }
        float powder = 1.0 - exp(-od * CLOUD_SIGMA * 2.0);
        float lit = ms * 0.70 * mix(1.0, 2.0 * powder, 0.35);
        // Ambient inside the layer: cool, darker base; warm, brighter top.
        float hz = clamp(h, 0.0, 1.0);
        vec3 amb_low = mix(amb_bot, cloud_horizon, 0.45) * 0.55;
        vec3 amb_high = mix(amb_top, sky.sun_col.rgb * 0.5 + sky.cloud_col.rgb * 0.5, 0.45);
        vec3 amb = mix(amb_low, amb_high, hz * hz);
#else
        float beer = max(exp(-od * CLOUD_SIGMA), exp(-od * CLOUD_SIGMA * 0.25) * 0.7);
        float powder = 1.0 - exp(-od * CLOUD_SIGMA * 2.0);
        float lit = beer * mix(1.0, 2.0 * powder, 0.35);
        vec3 amb = mix(amb_bot, amb_top, h);
#endif
        vec3 Lc = sky.cloud_col.rgb * (sun_light * lit * (0.55 + 0.9 * phase) + amb * 0.8);

        float Ts = exp(-d * CLOUD_SIGMA * step_len);
        S += T * (1.0 - Ts) * Lc;
        T *= Ts;
        t += step_len;
    }

    float far = clamp(t0 / cl.layer.w, 0.0, 1.0);
    far *= far;
    S = mix(S, cloud_horizon * (1.0 - T), far * 0.6);
    // Fade premultiplied scatter and opacity together at the horizon.
    return mix(vec4(S, T), vec4(0.0, 0.0, 0.0, 1.0), far * far);
}
#endif

void main()
{
#if defined(SKY_GLARE_PROBE)
    vec3 dir = normalize(sky.sun_dir.xyz);
#elif defined(SKY_CACHE_BAKE)
    /* Phase bake: map the sub-image texel through its cache texel to the same
       full-cache NDC the whole-target bake used (row 0 = zenith). */
    vec2 uv = sky_cache_texel() / cl.cache_size.xy;
    vec2 cache_ndc = vec2(uv.x * 2.0 - 1.0, 1.0 - uv.y * 2.0);
    float lon = cache_ndc.x * 3.141592653589793;
    /* Rows span SKY_CACHE_LAT_MIN..+PI/2, so cache_ndc.y = +1 stays the zenith. */
    float lat = SKY_CACHE_LAT_MIN +
                (cache_ndc.y * 0.5 + 0.5) * (1.570796326794897 - SKY_CACHE_LAT_MIN);
    vec3 dir = vec3(sin(lon) * cos(lat),
                    sin(lat),
                    cos(lon) * cos(lat));
#else
    float tan_y = sky.cam_fwd.w;
    float tan_x = tan_y * sky.cam_right.w;
    vec3 dir = normalize(sky.cam_fwd.xyz +
                         sky.cam_right.xyz * (v_ndc.x * tan_x) +
                         sky.cam_up.xyz * (v_ndc.y * tan_y));
#endif

    vec3 sun_d = normalize(sky.sun_dir.xyz);
    float sun_intensity = sky.sun_dir.w;
    float time = sky.cam_up.w;
    float coverage = sky.zenith_col.w;
    float cloud_speed = sky.horizon_col.w;
    float haze = sky.ground_col.w;
    float star_str = sky.sun_col.w;
    float cloud_scale = max(sky.cloud_col.w, 0.2);
    float fog_blend = sky.fog_tint.w;

    float up = dir.y;
    float sun_dot = dot(dir, sun_d);
    float sun_elev = sun_d.y;

    // 1. Rich 3-stop atmospheric sky gradient (cobalt zenith -> bright cerulean -> luminous horizon)
    vec3 mid_col = mix(sky.zenith_col.rgb * 0.55 + sky.horizon_col.rgb * 0.45,
                       sky.zenith_col.rgb * 0.35 + sky.horizon_col.rgb * 0.65,
                       clamp(haze * 0.45, 0.0, 0.65));
    float t1 = pow(clamp(1.0 - max(up, 0.0), 0.0, 1.0), 1.55);
    float t2 = pow(clamp(1.0 - max(up, 0.0), 0.0, 1.0), mix(5.2, 3.2, clamp(haze * 0.6, 0.0, 1.0)));
    // Keep the stage-specific haze low beneath the clear blue gradient.
    if (sky.zi.y > 0.0) {
        mid_col = mix(sky.zenith_col.rgb, vec3(0.36,0.73,1.0), min(1.0, sun_intensity));
        t1 = 1.0 - smoothstep(0.02, sky.zi.y > 0.5 ? 0.57 : 0.69, up);
        t2 = exp(-max(up, 0.0) * 16.0);
    }
    vec3 col = mix(mix(sky.zenith_col.rgb, mid_col, t1), sky.horizon_col.rgb, t2);

    if (sky.zi.w != 2.0) {
        // Approximate Rayleigh and forward Mie scattering, retaining map palette.
        float mu = clamp(sun_dot, -1.0, 1.0);
        float air = 1.0 / (max(up, 0.0) + 0.16);
        float rayleigh = 0.75 * (1.0 + mu * mu);
        float g = mix(0.76, 0.80, sky.zi.y);
        float mie = (1.0 - g*g) / pow(max(1.0 + g*g - 2.0*g*mu, 0.01), 1.5);
        vec3 ray_tint = sky.zenith_col.rgb;
        if (sky.zi.w == 1.0) {
            ray_tint = mix(ray_tint, vec3(dot(ray_tint,vec3(0.299,0.587,0.114))),0.07);
        }
        col += (ray_tint * rayleigh * 0.035 + sky.sun_col.rgb * mie * 0.012)
               * (1.0 - exp(-air * 0.35)) * sun_intensity;

        // Subtle directional horizon glow toward the sun
        float sun_band = pow(clamp(sun_dot * 0.5 + 0.5, 0.0, 1.0), 4.0) * pow(1.0 - abs(up), 5.0);
        col += sky.sun_col.rgb * sun_band * (0.08 + 0.22 * (1.0 - clamp(sun_elev, 0.0, 1.0))) * clamp(haze, 0.0, 1.2);
    }

    // Smooth below-horizon continuation
    if (up < 0.0) {
        float t_grd = (1.0 - smoothstep(-0.35, 0.0, up));
        col = mix(sky.horizon_col.rgb, sky.ground_col.rgb, t_grd);
    }

    if (sky.zi.w != 0.0 && up > 0.0 && up < 0.24) {
        float n = fbm(dir.xz*4.0 + vec2(7.2,3.7), 2);
        float center = 0.105 + 0.035*sin(9.0*dot(dir.xz,vec2(0.83,0.56))+3.0*n);
        float x = (up-center)/0.043;
        float band = exp(-x*x)*smoothstep(0.02,0.07,up)*(1.0-smoothstep(0.17,0.24,up));
        vec3 metal = mix(vec3(0.84,0.46,0.29),vec3(0.28,0.65,0.62),smoothstep(0.32,0.68,n));
        metal = mix(metal,vec3(0.35,0.48,0.70),smoothstep(0.12,0.20,up)*0.55);
        col += metal * band * (0.45+0.55*n) * (sky.zi.w == 2.0 ? 0.027 : 0.014);
    }

    // 2. Stars (night / twilight presets only)
    if (star_str > 0.01 && up > 0.0) {
        float star_vis = smoothstep(0.03, 0.35, up) * star_str;
#ifdef SKY_CACHE_BAKE
        col += star_nebula(dir) * star_vis; // point stars are added at full resolution by sky_cached.frag
#else
        col += (sky.zi.w == 0.0 ? starfield(dir,time) : star_nebula(dir)) * star_vis;
#endif
    }

    // 3. Crisp Solar / Lunar disk + tight atmospheric corona
    float sun_vis = smoothstep(-0.04, 0.03, up);
    float halo_wide = pow(max(sun_dot, 0.0), 14.0) * (0.10 + 0.08 * clamp(haze, 0.0, 1.2));
    float halo_tight = pow(max(sun_dot, 0.0), 220.0) * 0.42;
    float disk = smoothstep(0.99972, 0.99990, sun_dot) * 1.85;
    vec3 sun_glow = sky.sun_col.rgb * (halo_wide + halo_tight) * sun_intensity * sun_vis;
    vec3 sun_disk = sky.sun_col.rgb * disk * sun_intensity * sun_vis;
    if (sky.zi.w == 0.0) {
        col += sun_glow;
    } else if (sky.zi.w == 1.0) {
        float m = max(sun_dot,0.0);
        vec3 halo_tint = mix(sky.sun_col.rgb,vec3(1.0,0.79,0.55),
                            0.48*(1.0-smoothstep(0.0,0.35,sun_elev)));
        col += halo_tint*(0.12*pow(m,25.0)+0.53*pow(m,350.0))*sun_intensity*sun_vis;
    }

#ifndef SKY_GLARE_PROBE
    if (sky.zi.w == 1.0)
        col += zi_day_moons(dir, sun_d, col);
    if (sky.zi.w == 2.0 || (sky.zi.w == 1.0 && sky.zi.y == 0.0))
        col += zi_debris(dir, sun_d, sky.zi.w == 2.0);
#endif

    // 4. Sweeping 2-layer procedural clouds (high wispy cirrus + grand domain-warped cumulus banks)
    float cloud_occ = 0.0;
    float zi_cirrus_trans = 1.0;
#ifdef SKY_VOLUME_CLOUDS
    if (coverage > 0.01 && up > -0.02) {
        if (up > 0.006) {
            float dome_hi = up + 0.14 * (1.0 - up);
            vec2 cir_uv = (dir.xz / max(dome_hi, 0.045)) * (1.00 * cloud_scale);
            float cir = cirrus_fbm(cir_uv, time, cloud_speed) * smoothstep(0.02, 0.22, up) * 0.18 * clamp(coverage * 1.4, 0.0, 1.0);
            vec3 cir_col = mix(sky.horizon_col.rgb, sky.cloud_col.rgb, 0.80);
            col = mix(col, cir_col, cir);
            zi_cirrus_trans = 1.0 - cir;
        }
        vec4 cv = march_clouds(dir, sun_d, coverage, cloud_scale, time, cloud_speed, sun_intensity);
        col = col * cv.a + cv.rgb;
        cloud_occ = 1.0 - cv.a;
    }
#else
    if (coverage > 0.01 && up > 0.006) {
        // High wispy cirrus streaks
        float dome_hi = up + 0.14 * (1.0 - up);
        vec2 cir_uv = (dir.xz / max(dome_hi, 0.045)) * (1.00 * cloud_scale);
        float cir = cirrus_fbm(cir_uv, time, cloud_speed) * smoothstep(0.02, 0.22, up) * 0.18 * clamp(coverage * 1.4, 0.0, 1.0);
        vec3 cir_col = mix(sky.horizon_col.rgb, sky.cloud_col.rgb, 0.80);
        col = mix(col, cir_col, cir);
        zi_cirrus_trans = 1.0 - cir;

        // Main sweeping cumulus cloud layer with 3-tap directional sun self-shadowing
        float dome = up + 0.11 * (1.0 - up);
        vec2 u0 = (dir.xz / max(dome, 0.045)) * (1.05 * cloud_scale);
        // A lower, independently advected bank fills gaps as humidity rises.
        float overcast = smoothstep(0.40, 0.92, coverage);
        float low = 0.0;
        float low_shadow = 0.0;
        float low_detail = 0.0;
        if (overcast > 0.001) {
            vec2 low_uv = dir.xz / max(up + 0.18, 0.045) * cloud_scale * 1.65;
            low_uv += vec2(12.0, 7.0);
            float bank_coverage = mix(0.28, 0.90, overcast);
            low = cloud_fbm(low_uv, bank_coverage, time, cloud_speed * 0.65);
            vec2 light_off = sun_d.xz / max(abs(sun_d.y) + 0.5, 0.5);
            low_shadow = cloud_fbm(low_uv + light_off * 0.32, bank_coverage, time, cloud_speed * 0.65);
            low_detail = fbm((low_uv + vec2(0.020, 0.009) * time * cloud_speed * 0.65) * 2.7, 4);
        }
        float c0 = cloud_fbm(u0, mix(coverage, 0.78, overcast), time, cloud_speed);

        if (c0 > 0.004) {
            vec2 sun_off = sun_d.xz / max(abs(sun_d.y) + 0.50, 0.50);
            float cs1 = cloud_fbm(u0 + sun_off * 0.11, mix(coverage, 0.78, overcast), time, cloud_speed);
            float cs2 = cloud_fbm(u0 + sun_off * 0.28, mix(coverage, 0.78, overcast), time, cloud_speed);

            // Sculpted sunlit ridges + soft luminous sky-tinted undersides
            float edge_lit = clamp(0.68 + (c0 - cs1) * 1.15 + (c0 - cs2) * 0.65, 0.0, 1.0);
            float thick = clamp(1.0 - (cs1 * 0.45 + cs2 * 0.55) * 0.50, 0.46, 1.0);
            float lit = clamp(edge_lit * 0.55 + thick * 0.30, 0.0, 1.0);
            float silver = pow(max(sun_dot, 0.0), 10.0) * (1.0 - c0 * 0.65) * 0.35 * sun_intensity;

            vec3 shd_col = mix(sky.zenith_col.rgb * 0.30 + sky.horizon_col.rgb * 0.70,
                               sky.cloud_col.rgb * 0.70, 0.48);
            vec3 lit_col = sky.cloud_col.rgb * (0.98 + 0.06 * sun_intensity) + sky.sun_col.rgb * silver;
            vec3 c_rgb = mix(shd_col, lit_col, lit);
            float relief = clamp(0.52 + (c0 - cs2) * 1.3 - cs1 * 0.28, 0.0, 1.0);
            vec3 storm_rgb = sky.cloud_col.rgb * mix(0.38, 1.05, relief);
            c_rgb = mix(c_rgb, storm_rgb, overcast);

            float fade = smoothstep(0.01, 0.15, up);
            float aerial = pow(1.0 - clamp(up, 0.0, 1.0), 5.0) * 0.40;
            c_rgb = mix(c_rgb, sky.horizon_col.rgb, aerial);

            cloud_occ = c0 * fade * 0.95;
            col = mix(col, c_rgb, cloud_occ);
        }
        float low_occ = low * overcast * smoothstep(0.006, 0.12, up);
        float low_relief = clamp(0.48 + (low - low_shadow) * 1.25 + (low_detail - 0.5) * 0.8 - low * 0.20, 0.0, 1.0);
        vec3 low_col = mix(sky.cloud_col.rgb * mix(0.28, 0.90, low_relief), sky.horizon_col.rgb, 0.12);
        col = mix(col, low_col, low_occ);
        cloud_occ = 1.0 - (1.0 - cloud_occ) * (1.0 - low_occ);
    }
#endif

    // Sun disk shines through gaps and dims cleanly behind thick clouds
    float disk_transmission = 1.0 - clamp(cloud_occ, 0.0, 1.0);
    if (sky.zi.w != 0.0)
        disk_transmission *= zi_cirrus_trans;
#ifndef SKY_CACHE_BAKE
    if (sky.zi.w == 0.0)
        col += sun_disk * disk_transmission;
#endif

    if (sky.zi.w != 0.0 && up > 0.0) {
        float rim = cloud_occ * (1.0-cloud_occ);
        float grazing = 1.0-smoothstep(0.04,0.28,up);
        float facing = max(sun_dot,0.0);
        col += vec3(0.54,0.69,0.74)*(0.050*rim*grazing*(0.35+0.65*facing*facing));
    }
    if (sky.zi.x > 0.0) {
        // Backlight through gaps and thin cloud edges, using the existing march's opacity.
        float facing = pow(max(sun_dot, 0.0), 12.0);
        float rim = 4.0 * cloud_occ * (1.0 - cloud_occ);
        vec3 glow = vec3(1.0, 0.53, 0.22) * (0.16 + 0.23 * disk_transmission);
        vec3 edge = vec3(1.0, 0.80, 0.46) * (0.48 * rim);
        col += (glow + edge) * (sky.zi.x * sun_intensity * sun_vis * facing);
    }

    // Keep suspended dust on the distant sky, outside the camera fog volume.
    if (sky.zi.y > 0.0) {
        float dust = 1.0 - smoothstep(0.0,0.055,abs(up));
        col = mix(col, sky.horizon_col.rgb, dust * sky.zi.y * 0.48);
    }
    // 5. Tight horizon-only map fog harmony
    if (fog_blend > 0.001) {
        float fog_band = exp(-pow(max(up, 0.0) * (sky.zi.y > 0.5 ? 34.0 : 16.0), 1.8));
        if (up < 0.0)
            fog_band = mix(1.0, 0.55, (1.0 - smoothstep(-0.30, 0.0, up)));
        float fog_weight = fog_band * fog_blend;
        if (sky.zi.w == 0.0) {
            col = mix(col,sky.fog_tint.rgb,fog_weight);
        } else {
            vec3 tint = sky.fog_tint.rgb;
            float above = smoothstep(0.0,0.025,up);
            vec3 sheen = mix(vec3(0.010,0.006,0.003),vec3(0.003,0.009,0.011),
                             smoothstep(-0.65,0.65,dir.x));
            col = mix(col,tint+above*sheen,fog_weight);
        }
        disk_transmission *= 1.0 - fog_weight;
    }

#if defined(SKY_GLARE_PROBE)
    o_color = vec4(disk_transmission, 0.0, 0.0, 1.0);
#elif defined(SKY_CACHE_BAKE)
    o_color = vec4(col, disk_transmission);
#else
    if (sky.zi.w != 0.0) {
        if (sky.zi.w == 1.0)
            col += zi_sun_disk(dir,sun_d,sky.sun_col.rgb,sun_intensity)*disk_transmission;
        vec4 moon = vec4(0.0);
        if (sky.zi.w == 2.0)
            moon = zi_moons(dir,sun_d,sky.zi.z);
        vec3 points = vec3(0.0);
        if (star_str > 0.01 && up > 0.0)
            points = star_points(dir,time)*vec3(0.94,0.99,1.04)*
                     (smoothstep(0.03,0.35,up)*star_str);
        col += (points*(1.0-moon.a)+moon.rgb)*disk_transmission;
    }

    // Gentle highlight compression + 8-bit anti-banding dither
    if (sky.lightning.x > 0.0)
        col += zi_lightning(dir, sky.lightning, disk_transmission);
    col = sky_tonemap(col, sky.zi.x);
    float dither = (hash21(gl_FragCoord.xy) - 0.5) / 255.0;
    o_color = vec4(clamp(col + dither, 0.0, 1.0), 1.0);
#endif
}
