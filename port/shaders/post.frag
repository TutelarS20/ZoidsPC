#version 450
#extension GL_GOOGLE_include_directive : require
#include "post_depth.glsl"
layout(location = 0) in vec2 v_uv;
layout(set = 2, binding = 0) uniform sampler2D u_efb;
layout(set = 2, binding = 1) uniform sampler2D u_depth;
layout(set = 2, binding = 2) uniform sampler2D u_velocity;
layout(set = 2, binding = 3) uniform sampler2D u_shadow_atlas;
layout(set = 2, binding = 4) uniform sampler2D u_fog;
layout(set = 2, binding = 5) uniform sampler2D u_gtao;
layout(set = 2, binding = 6) uniform samplerCube u_env_cube;
layout(set = 2, binding = 7) uniform sampler2D u_coverage;
layout(set = 2, binding = 8) uniform sampler2D u_fog_noise;
layout(set = 2, binding = 9) uniform sampler2D u_dust_or_effects;
layout(set = 2, binding = 10) uniform sampler2D u_ssgi;
layout(std140, set = 3, binding = 0) uniform Post {
    vec4 src_rect;
    vec4 params; /* view mode, CSM resolve, fog gather pass, half-res fog available */
    vec4 weather; /* rain intensity, diagnostic unmasked resolve, CSM usable tile mask, CSM slope bias */
    vec4 split01;
    vec4 split23;
    vec4 inv_view[3];
    vec4 projection0; /* type, p1, p2, p3 */
    vec4 projection1; /* p4, p5, p6, reserved */
    vec4 viewport0;   /* left, top, width, height */
    vec4 viewport1;   /* near, far, widen, darkness */
    vec4 light_clip[16];
    vec4 fog_params; /* start, end, enabled type, density multiplier */
    vec4 fog_color; /* rgb fog tint, ambient scattering multiplier */
    vec4 fog_eye_ground; /* froxel rows, froxel slices, ground y, falloff */
    vec4 fog_grid; /* half-res width, height, temporal enabled, reserved */
    vec4 fog_time; /* wind time, game serial, steps, picture index mod 16 */
    vec4 sun_dir;  /* world-space direction toward sun, CSM fog visibility flag */
    vec4 sun_color;
    vec4 gtao; /* active strength (0 = bypass), radius, reserved */
    vec4 scene_shadow; /* soft radius in atlas texels, strength, scene flag */
    /* Temporal froxel history: the camera, projection, viewport, crop and slice
       range of the inject that wrote the raw atlas now bound in u_fog. Written
       by gfx.c only on the froxel path, zeros otherwise. */
    vec4 froxel_prev_view[3];  /* world -> previous inject view (rigid inverse) */
    vec4 froxel_prev_proj0;    /* previous projection0 */
    vec4 froxel_prev_proj1;    /* previous projection1 */
    vec4 froxel_prev_vp0;      /* previous viewport0 */
    vec4 froxel_prev_vp1;      /* previous viewport1 */
    vec4 froxel_prev_src_rect; /* previous crop in EFB uv */
    vec4 froxel_temporal;      /* z jitter, history valid, previous zn, previous zf */
    vec4 fog_cloud_layer;      /* base height, top height, coverage, scale */
    vec4 fog_cloud;            /* wind offset x/z (world), enabled, shell radius */
    vec4 dust_color;           /* rgb, density (0 = off) */
    vec4 dust_shape;           /* ground y, height, wind speed, noise scale */
    vec4 dust_sim;             /* sim window min x, min z, 1/size, enabled */
    vec4 dust_kick;            /* kicked density, kick ground y, 1 when y is valid,
                                  particle fog switch (ZOIDS_PARTICLE_FOG) */
    vec4 sky_style;            /* Golden Sunset blend, SSGI strength, heat haze, cloud shade */
    vec4 blast[4]; // world-space centers and ages, in seconds
    vec4 wrecks[16]; // joint positions and stable slot seeds
    vec4 local_lights; // x enables finite scattering volumes, y = focus distance (0 disables lens), z = lightning
} post;
const vec2 poisson[16] = vec2[](
    vec2(-0.94201624,-0.39906216), vec2(0.94558609,-0.76890725),
    vec2(-0.09418410,-0.92938870), vec2(0.34495938,0.29387760),
    vec2(-0.91588581,0.45771432), vec2(-0.81544232,-0.87912464),
    vec2(-0.38277543,0.27676845), vec2(0.97484398,0.75648379),
    vec2(0.44323325,-0.97511554), vec2(0.53742981,-0.47373420),
    vec2(-0.26496911,-0.41893023), vec2(0.79197514,0.19090188),
    vec2(-0.24188840,0.99706507), vec2(-0.81409955,0.91437590),
    vec2(0.19984126,0.78641367), vec2(0.14383161,-0.14100790));
layout(location = 0) out vec4 o_color;
layout(location = 1) out vec4 o_froxel_segment;

float noise(vec2 p) {
    return fract(52.9829189 * fract(dot(p, vec2(0.06711056, 0.00583715))));
}
uint hash3(ivec3 p) {
    uint n=uint(p.x)*0x8da6b343u ^ uint(p.y)*0xd8163841u ^ uint(p.z)*0xcb1ab31fu;
    n^=n>>16; n*=0x7feb352du; n^=n>>15; n*=0x846ca68bu; n^=n>>16;
    return n;
}
float value_noise(vec3 p) {
    vec3 i = floor(p);
    vec3 f = fract(p);
    f = f * f * (3.0 - 2.0 * f);
    vec2 uv = i.xy + vec2(37.0, 17.0) * i.z + f.xy;
    vec2 rg = textureLod(u_fog_noise, (uv + 0.5) / 256.0, 0.0).rg;
    return mix(rg.x, rg.y, f.z);
}
float fog_fbm(vec3 p) {
    float n=0.0, amp=.571;
    for(int j=0;j<3;j++){ n+=value_noise(p)*amp; p=p*2.03+vec3(17.1,9.2,13.7); amp*=.5; }
    return n;
}

/*
 * Volumetric cloud shadow cast by the sky's cloud layer (sky_impl.glsl).
 * Minimal copies of cnoise / cloud_weather / cloud_profile / cloud_base with
 * identical math, reading the same noise texture (u_fog_noise is the sky bake's
 * cloud noise). fog_cloud_layer = base height, top height, coverage, scale;
 * fog_cloud = wind offset xz (world, march_clouds' wind), enabled, radius;
 * gfx.c writes both from the cloud bake of this frame.
 */
#define FOG_CLOUD_WORLD_SCALE 2600.0 /* CLOUD_WORLD_SCALE */

float fogcloud_noise(vec3 p) {
    vec3 i = floor(p);
    vec3 f = fract(p);
    f = f * f * (3.0 - 2.0 * f);
    vec2 uv = i.xy + vec2(37.0, 17.0) * i.z + f.xy;
    vec2 rg = textureLod(u_fog_noise, (uv + 0.5) / 256.0, 0.0).rg;
    return mix(rg.x, rg.y, f.z);
}
float fogcloud_weather(vec3 q, float coverage) {
    float wm = fogcloud_noise(vec3(q.xz * 0.23, 1.7)) * 0.65 +
               fogcloud_noise(vec3(q.xz * 0.61, 5.3)) * 0.35;
    return clamp(coverage * 1.15 + (wm - 0.5) * 0.9, 0.0, 1.0);
}
float fogcloud_profile(float h, float cov) {
    float top_h = mix(0.45, 1.0, cov);
    return smoothstep(0.0, 0.12, h) * (1.0 - smoothstep(top_h * 0.55, top_h, h));
}
float fogcloud_base(vec3 q, float cov, float profile) {
    vec3 s = q * vec3(1.0, 1.6, 1.0);
    float shape = fogcloud_noise(s) * 0.55 + fogcloud_noise(s * 2.07 + 11.3) * 0.30 +
                  fogcloud_noise(s * 4.13 + 23.1) * 0.15;
    return clamp((shape - (1.0 - cov * 0.8)) * 3.0, 0.0, 1.0) * profile;
}

/* Project onto the curved cloud shell used in the sky bake. The stable root
   keeps the intersection precise with a large shell radius. */
float cloud_ray_distance(float eye_radius, float layer_radius, float radial_sun) {
    float delta = (layer_radius - eye_radius) * (layer_radius + eye_radius);
    return delta / max(radial_sun + sqrt(radial_sun * radial_sun + delta), 1e-4);
}

float cloud_transmittance(vec3 world) {
    if (post.fog_cloud.z < 0.5) return 1.0;
    vec3 sun = post.sun_dir.xyz;
    float fade = smoothstep(0.0, 0.08, sun.y);
    float base = post.fog_cloud_layer.x;
    float top = post.fog_cloud_layer.y;
    if (fade <= 0.0 || world.y >= top) return 1.0;
    float coverage = post.fog_cloud_layer.z;
    float scale = post.fog_cloud_layer.w;
    vec3 wind = vec3(post.fog_cloud.x, 0.0, post.fog_cloud.y);
    float radius = post.fog_cloud.w;
    float eye_radius = radius + world.y;
    float radial_sun = eye_radius * sun.y;
    float entry = cloud_ray_distance(eye_radius, radius + max(base, world.y), radial_sun);
    float exit = cloud_ray_distance(eye_radius, radius + top, radial_sun);
    float od = 0.0;
    for (int i = 0; i < 2; ++i) {
        float t = mix(entry, exit, i == 0 ? 0.25 : 0.60);
        float h = (length(vec3(0.0, eye_radius, 0.0) + sun * t) - radius - base) / (top - base);
        vec3 p = world + sun * t;
        vec3 q = (p + wind) * (scale / FOG_CLOUD_WORLD_SCALE);
        float cov = fogcloud_weather(q, coverage);
        float density = fogcloud_base(q, cov, fogcloud_profile(h, cov));
        if (density > 0.0) {
            // Match sky_impl's cloud_erode so gaps in the cloud admit sunlight.
            float edge = fogcloud_noise(q * 9.1 + 3.7) * 0.6 + fogcloud_noise(q * 19.7 + 8.9) * 0.4;
            float threshold = edge * 0.32 * (1.0 - 0.5 * h);
            od += max(density - threshold, 0.0) / (1.0 - threshold);
        }
    }
    /* Two coarse densities cannot represent a full optical-depth march.
       Bound their optical thickness so thin edges still transmit sunlight. */
    od *= 0.0011 * min(exit - entry, 5200.0);
    return mix(1.0, exp(-od), fade);
}
#define CSM_NORMAL_OFFSET 1.0
bool shadow_tile_usable(int c) {
    return (int(post.weather.z) & (1 << c)) != 0;
}
float cascade_shadow(vec3 world, vec3 dwdx, vec3 dwdy, int c) {
    if (!shadow_tile_usable(c)) return -1.0;
    vec3 rn = cross(dwdx, dwdy);
    float rn_len = length(rn);
    if (rn_len > 1e-10) {
        vec3 nrm = rn / rn_len;
        vec3 cam = vec3(post.inv_view[0].w, post.inv_view[1].w, post.inv_view[2].w);
        if (dot(nrm, cam - world) < 0.0) nrm = -nrm;
        float ndl = clamp(dot(nrm, normalize(post.sun_dir.xyz)), -1.0, 1.0);
        float sin_t = sqrt(max(0.0, 1.0 - ndl * ndl));
        float tile_px = float(textureSize(u_shadow_atlas, 0).x / 2);
        float texel_world = 2.0 / max(length(post.light_clip[c*4+0].xyz) * tile_px, 1e-6);
        float max_r = (post.scene_shadow.z > 0.5 && post.scene_shadow.x > 0.0) ? max(3.0, post.scene_shadow.x) : 3.0;
        world += nrm * texel_world * (0.75 + max_r * sin_t) * CSM_NORMAL_OFFSET;
    }
    vec4 q = vec4(dot(post.light_clip[c*4+0], vec4(world,1)),
                  dot(post.light_clip[c*4+1], vec4(world,1)),
                  dot(post.light_clip[c*4+2], vec4(world,1)), 1.0);
    vec3 ndc = q.xyz / q.w;
    if (any(lessThan(ndc.xy, vec2(-1))) || any(greaterThan(ndc.xy, vec2(1))) ||
        ndc.z < 0.0 || ndc.z > 1.0) return -1.0;
    vec2 tile = vec2(float(c & 1), float(c >> 1));
    vec2 uv = (tile + ndc.xy * vec2(0.5, -0.5) + 0.5) * 0.5;
    vec2 texel = 1.0 / vec2(textureSize(u_shadow_atlas, 0));
    vec2 uv_min = tile * 0.5 + texel * 0.5;
    vec2 uv_max = (tile + 1.0) * 0.5 - texel * 0.5;
    vec3 light_z = post.light_clip[c*4+2].xyz;
    float slope = min(max(abs(dot(light_z, dwdx)), abs(dot(light_z, dwdy))), 0.006);
    float receiver = ndc.z - (0.0005 + slope * post.weather.w);
    float result = 0.0;
    float radius = 3.0;
    if (c == 0 && post.scene_shadow.z > 0.5 && post.scene_shadow.x > 0.0) {
        float blockers = 0.0, blocker_depth = 0.0;
        for (int i=0; i<8; ++i) {
            vec2 tap = clamp(uv + poisson[i*2] * (3.0 * texel), uv_min, uv_max);
            float d = textureLod(u_shadow_atlas, tap, 0.0).r;
            if (d < receiver) { blocker_depth += d; blockers += 1.0; }
        }
        if (blockers > 0.0)
            radius = min(post.scene_shadow.x,
                         max(1.0, (receiver - blocker_depth / blockers) * post.scene_shadow.x * 48.0));
    }
    // Fixed offsets in atlas space: a surface moving across the screen should
    // not change its sample pattern.
    // Cascade 0: 16 taps, cascade 1: 8, cascades 2-3: 4 (penumbra variation is invisible there).
    int taps = c == 0 ? 16 : c == 1 ? 8 : 4;
    int stride = 16 / taps;
    for (int i=0; i<16; i += stride) {
        vec2 tap = clamp(uv + poisson[i] * (radius * texel), uv_min, uv_max);
        float d = textureLod(u_shadow_atlas, tap, 0.0).r;
        result += receiver > d ? 1.0 : 0.0;
    }
    return result / float(taps);
}
vec3 reconstruct_view(float depth, vec2 uv) {
    return view_ray(uv * vec2(textureSize(u_depth, 0)), post.projection0, post.projection1,
                    post.viewport0, post.viewport1) * linear_view_depth(depth, post.projection1, post.viewport1);
}

float resolve_gtao(float depth, vec2 uv) {
    if (post.gtao.x <= 0.0 || depth >= 1.0) return 1.0;
    float z = linear_view_depth(depth, post.projection1, post.viewport1);
    if (z <= 0.0 || z >= 320.0) return 1.0;
    ivec2 size = textureSize(u_gtao, 0);
    vec2 grid = (uv - post.src_rect.xy) / post.src_rect.zw * vec2(size) - 0.5;
    ivec2 base = ivec2(floor(grid));
    vec2 blend = fract(grid);
    float tolerance = min(post.gtao.y * 0.25, max(0.08, z * 0.014));
    float sum = 0.0, total = 0.0;
    for (int i = 0; i < 4; ++i) {
        ivec2 offset = ivec2(i & 1, i >> 1);
        vec2 tap = texelFetch(u_gtao, clamp(base + offset, ivec2(0), size - 1), 0).rg;
        vec2 bilinear = mix(1.0 - blend, blend, vec2(offset));
        float delta = abs(tap.y - z) / tolerance;
        float w = tap.y > 0.0 ? bilinear.x * bilinear.y * (1.0 - smoothstep(0.0, 1.0, delta)) : 0.0;
        sum += tap.x * w;
        total += w;
    }
    if (total <= 0.01) return 1.0;
    // Fade marginal matches to white rather than turning a subpixel feature
    // abruptly dark when its first valid half-res neighbor comes into range.
    float visibility = mix(1.0, clamp(sum / total, 0.0, 1.0), smoothstep(0.01, 0.20, total));
    return post.gtao.x == 1.0 ? visibility : pow(visibility, post.gtao.x);
}

vec3 resolve_ssgi(float depth, vec2 uv) {
    if (depth >= 1.0) return vec3(0.0);
    float z = linear_view_depth(depth, post.projection1, post.viewport1);
    if (z <= 0.0) return vec3(0.0);
    ivec2 size = textureSize(u_ssgi, 0);
    vec2 grid = (uv - post.src_rect.xy) / post.src_rect.zw * vec2(size) - 0.5;
    ivec2 base = ivec2(floor(grid));
    vec2 phase = fract(grid);
    float tolerance = max(0.5, z * 0.028);
    vec3 sum = vec3(0.0);
    float weight_sum = 0.0;
    for (int i = 0; i < 4; ++i) {
        ivec2 offset = ivec2(i & 1, i >> 1);
        vec4 tap = texelFetch(u_ssgi, clamp(base + offset, ivec2(0), size - 1), 0);
        vec2 bilinear = mix(1.0 - phase, phase, vec2(offset));
        float weight = tap.a > 0.0 ? bilinear.x * bilinear.y *
            (1.0 - smoothstep(0.0, tolerance, abs(tap.a - z))) : 0.0;
        sum += tap.rgb * weight;
        weight_sum += weight;
    }
    return sum / max(weight_sum, 0.25);
}

float fog_visibility(vec3 world, float vd) {
    if (post.sun_dir.w < 0.5 || vd < post.split01.x || vd > post.split23.x)
        return 1.0;
    int c = vd < post.split01.y ? 0 : vd < post.split01.z ? 1 : vd < post.split01.w ? 2 : 3;
    if (!shadow_tile_usable(c)) return 1.0;
    vec4 p = vec4(world, 1.0);
    // The atlas cascades are orthographic, so clip w is always one.
    vec3 ndc = vec3(dot(post.light_clip[c*4+0], p),
                    dot(post.light_clip[c*4+1], p),
                    dot(post.light_clip[c*4+2], p));
    if (any(greaterThan(abs(ndc.xy), vec2(1.0))) || ndc.z < 0.0 || ndc.z > 1.0)
        return 1.0;
    ivec2 tile_size = textureSize(u_shadow_atlas, 0) / 2;
    ivec2 texel = ivec2((ndc.xy * vec2(0.5, -0.5) + 0.5) * vec2(tile_size));
    texel = min(texel, tile_size - 1) + ivec2(c & 1, c >> 1) * tile_size;
    float atlas_depth = texelFetch(u_shadow_atlas, texel, 0).r;
    return ndc.z - 0.0015 > atlas_depth ? 0.0 : 1.0;
}

float hg_phase(float cos_theta, float g) {
    float den = 1.0 + g*g - 2.0*g*cos_theta;
    return (1.0 - g*g) / (12.5663706 * den * sqrt(den));
}

/* Fog and dust share the same directional light budget. In the desert,
   the dust could otherwise clip the whole sun-facing region on its own. */
float fog_solar_phase(vec3 world_dir) {
    float cos_theta = clamp(dot(world_dir, post.sun_dir.xyz), -1.0, 1.0);
    return 0.45 * min(hg_phase(cos_theta, 0.55), 0.40);
}

float fog_depth(vec2 uv) {
    ivec2 size = textureSize(u_depth, 0);
    return texelFetch(u_depth, clamp(ivec2(uv * vec2(size)), ivec2(0), size - 1), 0).r;
}

/*
 * Shared fog medium: the legacy per-pixel march and the froxel inject pass
 * both call these, so the two paths cannot drift apart.
 */
struct FogMedium {
    float sigma;
    float k;
    vec3 ambient;
    vec3 sun;
};

FogMedium fog_medium(vec3 world_dir) {
    FogMedium m;
    m.sigma = 0.96 / max(post.fog_params.y - post.fog_params.x, 1.0) *
              post.fog_params.w * (1.0 + 0.6 * post.weather.x);
    m.k = max(post.fog_eye_ground.w, 0.0);
    // Keep shaded air subdued while preserving sun-facing shafts.
    m.ambient = 0.43 * post.fog_color.rgb * post.fog_color.a;
    m.sun = post.sun_color.rgb * (0.055 + 1.4 * fog_solar_phase(world_dir));
    return m;
}

float fog_density(FogMedium m, vec3 world) {
    float height = world.y - post.fog_eye_ground.z;
    vec3 wind = vec3(0.020, 0.0, 0.009) * post.fog_time.x * 2.5;
    vec3 wind_axis = normalize(vec3(0.020, 0.0, 0.009));
    vec3 cross_axis = vec3(-wind_axis.z, 0.0, wind_axis.x);
    vec3 advected = world * 0.015 + wind;
    vec3 streak = vec3(dot(advected, wind_axis) * 0.48,
                       advected.y * 1.35, dot(advected, cross_axis));
    float banks = smoothstep(0.25, 0.72, fog_fbm(streak));
    return m.sigma * exp(clamp(-m.k * height, -30.0, 30.0)) *
           (0.35 + 1.30 * banks);
}

vec3 fog_scatter(FogMedium m, vec3 world, float vd) {
    return m.ambient + m.sun * fog_visibility(world, vd) * cloud_transmittance(world);
}

/*
 * Ground dust: a second medium carried by the same froxel inject. It is only
 * sampled by froxel_inject(); the legacy per-pixel march_volfog() does not
 * include it, because the blowing sheets need the per-slice segment
 * integration to stay cheap (one medium sample per froxel, not per pixel).
 * dust_color = rgb + density (0 disables), dust_shape = ground y, height,
 * wind speed, noise scale, dust_kick.x = peak density of the footstep puffs
 * (independent of the ambient density), dust_kick.y = their own ground y,
 * valid when dust_kick.z > 0.5 (else dust_shape.x is used). The wind direction
 * is the fog's; the scale, speed and streak stretch are the dust's own so it
 * reads as sheets of sand rather than fog.
 */
struct DustMedium {
    float density;
    float height;
    vec3 color;
};

/* Dust is on with either medium: ambient sheets (dust_color.w) or the kicked
   puffs (dust_kick.x). A kick-only profile has ambient density exactly 0. */
bool dust_active(void) {
    return post.dust_color.w > 0.0 || post.dust_kick.x > 0.0;
}

DustMedium dust_medium(void) {
    DustMedium m;
    /* post.weather.x is the rain intensity: wet ground keeps the dust down. */
    m.density = post.dust_color.w * (1.0 - 0.8 * clamp(post.weather.x, 0.0, 1.0));
    m.height = max(post.dust_shape.y, 1.0);
    m.color = post.dust_color.rgb;
    return m;
}

float dust_density(DustMedium m, vec3 world) {
    float h = max(world.y - post.dust_shape.x, 0.0);
    float falloff = exp(-h / m.height);
    float kicked = 0.0;
    /* Kicked dust from the interactive simulation, when the froxel path ran
       for this frame. The window is square around the camera and fades at its
       edge so the trail does not cut off in view. */
    if (post.dust_sim.w > 0.0) {
        vec2 suv = (world.xz - post.dust_sim.xy) * post.dust_sim.z;
        if (all(greaterThanEqual(suv, vec2(0.0))) &&
            all(lessThan(suv, vec2(1.0)))) {
            vec4 cell = texture(u_dust_or_effects, suv);
            vec2 edge = min(suv, vec2(1.0) - suv);
            float edge_fade = smoothstep(0.0, 0.06, min(edge.x, edge.y));
            /* Footstep puffs hug the ground: a soft 6-unit top. The kicked
               peak density is its own term, independent of the ambient one.
               It also has its own ground y from the footstep events; the
               ambient estimate can sit below the terrain and zero the puffs.
               The +1.0 lets the puff start just under the foot joint. */
            float kick_height = 6.0;
            float kick_density = post.dust_kick.x;
            float kick_ground = post.dust_kick.z > 0.5 ?
                                post.dust_kick.y : post.dust_shape.x;
            float kh = max(world.y - kick_ground + 1.0, 0.0);
            float top = exp(-kh / kick_height) *
                        (1.0 - smoothstep(0.0, 3.0 * kick_height, kh));
            kicked = kick_density * cell.r * edge_fade * top;
            /* Break the puffs up with the sim's own flow so they read as
               clumps of sand, not as a flat smear. */
            kicked *= 0.6 + 0.8 *
                      fog_fbm((world - vec3(cell.gb.x, 0.0, cell.gb.y) * 2.0) *
                              0.12);
        }
    }
    vec3 wind_axis = normalize(vec3(0.020, 0.0, 0.009));
    vec3 cross_axis = vec3(-wind_axis.z, 0.0, wind_axis.x);
    vec3 advected = world * post.dust_shape.w +
                    wind_axis * (post.fog_time.x * post.dust_shape.z);
    vec3 streak = vec3(dot(advected, wind_axis) * 0.35,
                       advected.y * 2.0,
                       dot(advected, cross_axis));
    float banks = smoothstep(0.30, 0.75, fog_fbm(streak));
    /* Never coat the lens: fade any dust close to the camera eye. */
    vec3 eye = vec3(post.inv_view[0].w, post.inv_view[1].w, post.inv_view[2].w);
    float camera_fade = smoothstep(8.0, 40.0, distance(world, eye));
    return (m.density * falloff * (0.25 + 1.5 * banks) + kicked) * camera_fade;
}

vec3 dust_scatter(DustMedium m, vec3 world, vec3 world_dir, float vd) {
    float amb = 0.25 + 0.35 * dot(post.sun_color.rgb, vec3(0.299, 0.587, 0.114));
    return m.color * amb +
           post.sun_color.rgb * m.color * fog_solar_phase(world_dir) *
           fog_visibility(world, vd) * cloud_transmittance(world);
}

// RGB = accumulated in-scatter; alpha = remaining transmittance.
vec4 march_volfog(float depth, vec2 uv) {
    vec4 fog = vec4(0.0, 0.0, 0.0, 1.0);
    if (post.fog_params.z <= 1.5 || post.fog_params.w <= 0.0)
        return fog;
    vec3 vp = reconstruct_view(depth < 1.0 ? depth : 0.999999, uv);
    float d = depth < 1.0 ? length(vp) : post.fog_params.y * 1.2;
    float begin = max(post.fog_params.x, 0.0);
    if (d <= begin)
        return fog;
    vec3 view_dir = normalize(vp);
    vec3 world_origin = vec3(post.inv_view[0].w, post.inv_view[1].w, post.inv_view[2].w);
    vec3 world_dir = normalize(vec3(dot(post.inv_view[0].xyz, view_dir),
                                    dot(post.inv_view[1].xyz, view_dir),
                                    dot(post.inv_view[2].xyz, view_dir)));
    FogMedium medium = fog_medium(world_dir);
    bool temporal = post.fog_grid.z > 0.5;
    int steps = int(clamp(post.fog_time.z, temporal ? 12.0 : 16.0, 64.0));
    float step_len = (d - begin) / float(steps);
    float jitter = temporal
        ? noise(gl_FragCoord.xy + vec2(5.588238 * mod(post.fog_time.w, 16.0)))
        : fract(noise(gl_FragCoord.xy) + post.fog_time.y * 0.6180339);
    for (int s = 0; s < steps; ++s) {
        float t = begin + (float(s) + jitter) * step_len;
        vec3 world = world_origin + world_dir * t;
        float density = fog_density(medium, world);
        float step_T = exp(-density * step_len);
        vec3 scatter_color = fog_scatter(medium, world, -view_dir.z * t);
        fog.rgb += fog.a * scatter_color * (1.0 - step_T);
        fog.a *= step_T;
        if (fog.a < 0.001) break; // less than one LDR code value remains
    }
    return fog;
}

/*
 * Froxel volume (Wronski, "Volumetric Fog", SIGGRAPH 2014).
 *
 * The grid is FX x FY x FZ froxels in one atlas texture. The atlas is laid out
 * as column blocks: the FZ == 64 slices of one froxel column (x, y) are the
 * 8x8 texel block at (x*8, y*8), so a slice scan reads one contiguous block
 * instead of 64 tiles 160x90 texels apart.
 * The grid parameters use unused fields of existing uniform slots:
 *   FX      = post.projection1.w   (reserved)
 *   FY, FZ  = post.fog_eye_ground.xy (reserved)
 *   tiles   = post.fog_grid.w      (reserved)
 *   z_near, z_far = post.gtao.zw   (reserved)
 * Slice depth grows exponentially: z(s) = z_near * pow(z_far/z_near, s/FZ).
 * This file only injects the medium; the slice integration runs in
 * froxel_scan.frag, two radix-8 passes ping-ponging the two atlases.
 * The inject may read last frame's medium coefficients from u_fog
 * (froxel_temporal); froxel_prev_* then describe that frame.
 */
vec4 froxel_grid(void) {
    return vec4(post.projection1.w, post.fog_eye_ground.x,
                post.fog_eye_ground.y, post.fog_grid.w);
}

/* Column-block atlas address of froxel (x, y, s): the 64 slices of a column
   are one 8x8 block, slice s at (s % 8, s / 8) inside the block. */
ivec2 froxel_texel(int x, int y, int s) {
    return ivec2(x, y) * 8 + ivec2(s % 8, s / 8);
}

float froxel_slice_z(float s) {
    vec4 g = froxel_grid();
    float zn = post.gtao.z, zf = post.gtao.w;
    return zn * exp(log(zf / zn) * s / g.z);
}

/* View-space ray for a froxel centre uv, unit length. */
vec3 froxel_view_dir(vec2 uv) {
    vec3 ray = view_ray(uv * vec2(textureSize(u_depth, 0)), post.projection0,
                        post.projection1, post.viewport0, post.viewport1);
    return normalize(ray);
}

/* Manual x/y bilinear over the four column blocks around the sample: the
   column-block atlas has no tile-aligned hardware filtering, so each slice
   needs four texelFetch reads blended by the fract of the grid position. */
vec4 froxel_blend(int s, ivec2 c0, ivec2 c1, vec2 w) {
    vec4 r00 = texelFetch(u_fog, froxel_texel(c0.x, c0.y, s), 0);
    vec4 r10 = texelFetch(u_fog, froxel_texel(c1.x, c0.y, s), 0);
    vec4 r01 = texelFetch(u_fog, froxel_texel(c0.x, c1.y, s), 0);
    vec4 r11 = texelFetch(u_fog, froxel_texel(c1.x, c1.y, s), 0);
    return mix(mix(r00, r10, w.x), mix(r01, r11, w.x), w.y);
}

/* History lookup of the medium coefficients in slice-centre coordinates ps (0..FZ-1):
   bilinear in x/y and lerp between the two slices, i.e. the same eight
   texelFetch reads as resolve_froxel() but from the inject's u_fog binding.
   The caller has already bounded fuv and ps. */
vec4 froxel_blend_hist(vec2 fuv, float ps) {
    vec4 g = froxel_grid();
    vec2 grid = vec2(g.x, g.y);
    vec2 gxy = clamp(fuv * grid - 0.5, vec2(0.0), grid - 1.0);
    ivec2 c0 = ivec2(floor(gxy));
    ivec2 c1 = min(c0 + 1, ivec2(grid) - 1);
    vec2 w = gxy - vec2(c0);
    int s0 = int(floor(ps));
    int s1 = min(s0 + 1, int(g.z) - 1);
    vec4 r0 = froxel_blend(s0, c0, c1, w);
    vec4 r1 = froxel_blend(s1, c0, c1, w);
    return mix(r0, r1, fract(ps));
}

/*
 * Reproject local scattering and extinction per unit distance, then integrate
 * using this frame's slice thickness. Reusing integrated segments would import
 * the optical thickness of a different slice as the camera moves.
 */
vec4 froxel_inject(void) {
    vec4 empty = vec4(0.0);
    bool fog_on = post.fog_params.z > 1.5 && post.fog_params.w > 0.0;
    bool dust_on = dust_active();
    if (!fog_on && !dust_on)
        return empty;
    vec4 g = froxel_grid();
    int fx = int(g.x), fy = int(g.y), fz = int(g.z), tiles = int(g.w);
    if (fx <= 0 || fy <= 0 || fz != 64 || tiles != 8)
        return empty;
    /* Column block: 8x8 froxels (a column) per block, slice fastest. */
    ivec2 px = ivec2(gl_FragCoord.xy);
    int x = px.x / 8, y = px.y / 8;
    int slice = (px.y % 8) * 8 + (px.x % 8);
    if (x >= fx || y >= fy)
        return empty;
    vec2 fuv = (vec2(x, y) + 0.5) / vec2(fx, fy);
    vec2 uv = post.src_rect.xy + fuv * post.src_rect.zw;
    vec3 view_dir = froxel_view_dir(uv);
    vec3 world_dir = normalize(vec3(dot(post.inv_view[0].xyz, view_dir),
                                    dot(post.inv_view[1].xyz, view_dir),
                                    dot(post.inv_view[2].xyz, view_dir)));
    vec3 eye = vec3(post.inv_view[0].w, post.inv_view[1].w, post.inv_view[2].w);
    float t = froxel_slice_z(float(slice) + post.froxel_temporal.x);
    vec3 world = eye + world_dir * t;
    float vd = -view_dir.z * t;
    /* Density-weighted in-scatter of both media in the slice. */
    float density = 0.0;
    vec3 scatter_rgb = vec3(0.0);
    if (fog_on) {
        FogMedium medium = fog_medium(world_dir);
        density = fog_density(medium, world);
        scatter_rgb = fog_scatter(medium, world, vd) * density;
    }
    float a = density;
    if (dust_on) {
        DustMedium dust = dust_medium();
        float dust_a = dust_density(dust, world);
        scatter_rgb += dust_scatter(dust, world, world_dir, vd) * dust_a;
        a += dust_a;
    }
    // Bound the half-float history even below ground. At optical depth 16
    // a slice is already opaque to the color target.
    float min_dz = froxel_slice_z(1.0) - froxel_slice_z(0.0);
    float max_a = min(1024.0, 16.0 / max(min_dz, 1e-5));
    vec4 result = vec4(scatter_rgb, a) * min(1.0, max_a / max(a, 1e-6));
    if (post.froxel_temporal.y < 0.5)
        return result;

    /* Reproject the unjittered slice centre through the previous inject. */
    float tc = froxel_slice_z(float(slice) + 0.5);
    vec4 wp = vec4(eye + world_dir * tc, 1.0);
    vec3 previous = vec3(dot(post.froxel_prev_view[0], wp),
                         dot(post.froxel_prev_view[1], wp),
                         dot(post.froxel_prev_view[2], wp));
    float previous_z = -previous.z;
    float pzn = post.froxel_temporal.z, pzf = post.froxel_temporal.w;
    if (!(previous_z > 0.001) || pzn <= 0.0 || pzf <= pzn)
        return result;

    /* Exact inverse of post_depth.glsl's view_ray(), as fog_temporal.frag. */
    vec2 previous_ray = previous.xy / previous_z;
    vec2 projection_offset =
        vec2(post.froxel_prev_proj0.z, post.froxel_prev_proj1.x) /
        post.froxel_prev_proj0.yw;
    vec2 previous_pixel =
        post.froxel_prev_vp0.xy + post.froxel_prev_vp0.zw * 0.5 +
        (previous_ray - projection_offset) /
        view_xy_per_texel(post.froxel_prev_proj0,
                          post.froxel_prev_vp0, post.froxel_prev_vp1);
    vec2 previous_efb_uv = previous_pixel / vec2(textureSize(u_depth, 0));
    vec2 previous_uv = (previous_efb_uv - post.froxel_prev_src_rect.xy) /
                       post.froxel_prev_src_rect.zw;
    if (any(lessThan(previous_uv, vec2(0.0))) ||
        any(greaterThanEqual(previous_uv, vec2(1.0))))
        return result;

    /* Slice-centre coordinate in the previous frame's exponential slices. */
    float ps = g.z * log(length(previous) / pzn) / log(pzf / pzn) - 0.5;
    if (ps < 0.0 || ps > g.z - 1.0)
        return result;

    vec4 history = froxel_blend_hist(previous_uv, ps);
    float density_delta = abs(history.a - result.a) / max(max(history.a, result.a), 1e-5);
    float history_weight = 0.9 * (1.0 - smoothstep(0.20, 0.65, density_delta));
    return mix(result, history, history_weight);
}

/* Bilinear-in-x/y, lerp-in-depth lookup of the integrated volume at a known
   view distance. resolve_froxel() decodes the distance from the depth buffer;
   the particle fog path already has it (particles write no depth, so it comes
   from the coverage target), so both share this body. */
vec4 froxel_at_distance(vec2 uv, float d) {
    vec4 g = froxel_grid();
    float fx = g.x, fy = g.y, fz = g.z;
    int tiles = int(g.w);
    float zn = post.gtao.z, zf = post.gtao.w;
    if (fx <= 0.0 || fy <= 0.0 || fz != 64.0 || tiles != 8 ||
        zn <= 0.0 || zf <= zn || d <= zn)
        return vec4(0.0, 0.0, 0.0, 1.0);
    float lr = log(zf / zn);
    float s = fz * log(d / zn) / lr - 1.0;
    vec2 fuv = (uv - post.src_rect.xy) / post.src_rect.zw;
    vec2 grid = vec2(fx, fy);
    vec2 gxy = clamp(fuv * grid - 0.5, vec2(0.0), grid - 1.0);
    ivec2 c0 = ivec2(floor(gxy));
    ivec2 c1 = min(c0 + 1, ivec2(grid) - 1);
    vec2 w = gxy - vec2(c0);
    if (s < 0.0) {
        /* Below the end of slice 0: scale S, lerp T from clear. */
        float k = clamp(d / froxel_slice_z(1.0), 0.0, 1.0);
        vec4 r = froxel_blend(0, c0, c1, w);
        return vec4(r.rgb * k, mix(1.0, r.a, k));
    }
    s = min(s, fz - 1.0);
    int s0 = int(floor(s));
    int s1 = min(s0 + 1, int(fz) - 1);
    vec4 r0 = froxel_blend(s0, c0, c1, w);
    vec4 r1 = froxel_blend(s1, c0, c1, w);
    return mix(r0, r1, fract(s));
}

/* Bilinear-in-x/y, lerp-in-depth lookup of the integrated volume. */
vec4 resolve_froxel(vec2 uv, float depth) {
    vec4 g = froxel_grid();
    float fx = g.x, fy = g.y, fz = g.z;
    int tiles = int(g.w);
    float zn = post.gtao.z, zf = post.gtao.w;
    if (fx <= 0.0 || fy <= 0.0 || fz != 64.0 || tiles != 8 ||
        zn <= 0.0 || zf <= zn)
        return vec4(0.0, 0.0, 0.0, 1.0);
    float d = depth < 1.0 ? length(reconstruct_view(depth, uv))
                          : (post.fog_params.y > 0.0 ? post.fog_params.y * 1.2 : zf);
    if (d <= zn)
        return vec4(0.0, 0.0, 0.0, 1.0); /* nothing in front of the volume */
    return froxel_at_distance(uv, d);
}

/* Particles write no depth, so the coverage target carries their alpha-weighted
   view distance: G = log2(1 + d) / log2(4001), B = particle coverage (geom.frag
   and particle_composite.frag). Decode it back for the froxel lookup. */
float particle_fog_distance(vec4 cov) {
    return exp2(clamp(cov.g / cov.b, 0.0, 1.0) * log2(4001.0)) - 1.0;
}

vec4 resolve_volfog(vec2 uv) {
    vec4 clear_fog = vec4(0.0, 0.0, 0.0, 1.0);
    /* Dust rides in the froxel atlas too: do not early-out when only dust is
       active. Without a resolved froxel atlas (post.params.w) the dust is
       skipped by the march_volfog() fallback. */
    if ((post.fog_params.z <= 1.5 || post.fog_params.w <= 0.0) &&
        !dust_active())
        return clear_fog;
    float depth = fog_depth(uv);
    if (post.params.w < 0.5)
        return march_volfog(depth, uv);
    /* Froxel volume bound in u_fog; the atlas needs no bilateral resolve. */
    if (post.projection1.w > 0.5) {
        /* ZOIDS_VOLFOG_FROXEL=split: same-frame A/B, legacy per-pixel march on
           the right half of the view and the froxel volume on the left. The
           flag rides in post.sun_color.a, the one float of the post block that
           nothing else writes (gfx.c sets only the rgb) or reads. */
        if (post.sun_color.a > 0.5 &&
            uv.x >= post.src_rect.x + 0.5 * post.src_rect.z)
            return march_volfog(depth, uv);
        return resolve_froxel(uv, depth);
    }
    ivec2 size = textureSize(u_fog, 0);
    vec2 grid = (uv - post.src_rect.xy) / post.src_rect.zw * vec2(size) - 0.5;
    ivec2 base = ivec2(floor(grid));
    vec2 blend = fract(grid);
    bool sky = depth >= 1.0;
    float vd = sky ? 0.0 : -reconstruct_view(depth, uv).z;
    float tolerance = max(2.0, vd * 0.04);
    vec4 sum = vec4(0.0);
    float total = 0.0;
    for (int i = 0; i < 4; ++i) {
        ivec2 offset = ivec2(i & 1, i >> 1);
        ivec2 tap = clamp(base + offset, ivec2(0), size - 1);
        vec2 tap_uv = post.src_rect.xy + (vec2(tap) + 0.5) / vec2(size) * post.src_rect.zw;
        float tap_depth = fog_depth(tap_uv);
        if ((tap_depth >= 1.0) != sky)
            continue;
        vec2 bilinear = mix(1.0 - blend, blend, vec2(offset));
        float w = bilinear.x * bilinear.y;
        if (!sky) {
            float delta = (-reconstruct_view(tap_depth, tap_uv).z - vd) / tolerance;
            w *= exp2(-4.0 * delta * delta);
        }
        sum += w * texelFetch(u_fog, tap, 0);
        total += w;
    }
    // A thin foreground silhouette can be absent from all four half-res samples.
    return total > 0.01 ? sum / total : march_volfog(depth, uv);
}

// Shallow sight lines cross more hot air. Anchor the turbulence to the
// world ray so turning the camera does not drag the ripples across the dunes.
#include "blast.glsl"

vec2 heat_refraction(vec2 uv, float strength) {
    float depth = textureLod(u_depth, uv, 0.0).r;
    float distance_z = depth >= 1.0 ? 1e5 : linear_view_depth(depth, post.projection1, post.viewport1);
    float weight = strength * smoothstep(55.0, 220.0, distance_z);
    if (weight <= 0.0) return uv;

    vec2 size = vec2(textureSize(u_depth, 0));
    vec3 ray = normalize(view_ray(uv * size, post.projection0, post.projection1,
                                  post.viewport0, post.viewport1));
    vec3 dir = vec3(dot(post.inv_view[0].xyz, ray), dot(post.inv_view[1].xyz, ray),
                    dot(post.inv_view[2].xyz, ray));
    weight *= smoothstep(-0.24, -0.045, dir.y) * (1.0 - smoothstep(0.015, 0.12, dir.y));
    if (weight <= 0.0) return uv;

    // Broad rising cells and faster, thinner eddies. Vertical bending dominates.
    float t = post.fog_time.x;
    vec3 p = dir * vec3(39.0, 118.0, 39.0);
    float a = value_noise(p + t * vec3(0.8, -3.1, 0.55)) - 0.5;
    float b = value_noise(p * 2.3 + t * vec3(-1.2, -6.5, 1.7)) - 0.5;
    vec2 bend = vec2(1.6 * (a - b), 5.6 * a + 2.8 * b);
    vec2 offset = bend * weight * (size.y * post.src_rect.w / 1080.0) / size;
    vec2 edge = 0.5 / size;
    vec2 sample_uv = clamp(uv + offset, post.src_rect.xy + edge,
                           post.src_rect.xy + post.src_rect.zw - edge);
    // Don't pull a nearby silhouette into the distant background.
    float tap = textureLod(u_depth, sample_uv, 0.0).r;
    if (tap < 1.0 && linear_view_depth(tap, post.projection1, post.viewport1) < 55.0)
        return uv;
    return sample_uv;
}

// Perspective circle of confusion. Compare reciprocal depths so the
// distant terrain cannot pull focused armour into the background blur.
vec3 lens_sample(vec2 uv, float depth, vec3 center, float focus)
{
    float z = linear_view_depth(depth, post.projection1, post.viewport1);
    float ratio = depth >= 1.0 ? 0.0 : focus / max(z, 0.001);
    float blur = smoothstep(0.18, 0.92, abs(1.0-ratio));
    // Keep the high-intensity plasma core resolved against the defocused sky.
    if (depth >= 1.0 && post.local_lights.z > 0.0)
        blur *= 1.0 - smoothstep(0.38, 0.85, center.g)*min(1.0, 3.0*post.local_lights.z);
    if (blur < 0.02) return center;
    vec2 pixel = 1.0 / vec2(textureSize(u_efb, 0));
    vec2 radius = blur * (post.src_rect.w / pixel.y) * pixel;
    vec2 radial = (uv - post.src_rect.xy) / post.src_rect.zw - 0.5;
    vec3 sum = center;
    vec3 weight = vec3(1.0);
    for (int i = 0; i < 16; ++i) {
        vec2 delta = poisson[i] * 0.0042 * radius;
        vec2 tap = clamp(uv + delta, post.src_rect.xy + pixel*0.5,
                         post.src_rect.xy + post.src_rect.zw - pixel*0.5);
        float d = textureLod(u_depth, tap, 0.0).r;
        float tz = linear_view_depth(d, post.projection1, post.viewport1);
        float other = d >= 1.0 ? 0.0 : focus / max(tz, 0.001);
        float w = 1.0 - smoothstep(0.12, 0.42, abs(ratio-other));
        // Bias opposite sides of the aperture by channel at the frame edges.
        float fringe = dot(poisson[i], radial) * 0.85;
        vec3 aperture = w * vec3(1.0+fringe,1.0,1.0-fringe);
        sum += textureLod(u_efb, tap, 0.0).rgb * aperture;
        weight += aperture;
    }
    return sum / weight;
}

void main() {
    if (post.params.z > 1.5) {
        // Keep the reprojectable medium and the integrated segment in separate
        // targets. The two prefix-scan passes only read the segment.
        vec4 medium = froxel_inject();
        ivec2 cell = ivec2(gl_FragCoord.xy) % 8;
        float slice = float(cell.y * 8 + cell.x);
        float dz = froxel_slice_z(slice + 1.0) - froxel_slice_z(slice);
        float optical_depth = medium.a * dz;
        float transmission = exp(-optical_depth);
        float integral = optical_depth > 1e-4 ? (1.0 - transmission) / medium.a : dz;
        o_color = medium;
        o_froxel_segment = vec4(medium.rgb * integral, transmission);
        return;
    }
    if (post.params.z > 0.5) {
        vec2 uv = post.src_rect.xy + gl_FragCoord.xy / post.fog_grid.xy * post.src_rect.zw;
        o_color = march_volfog(fog_depth(uv), uv);
        return;
    }
    float view_mode = post.params.x;
    if (view_mode >= 7.5) {
        vec2 uv = (v_uv - post.src_rect.xy) / post.src_rect.zw;
        float lon = (uv.x * 2.0 - 1.0) * 3.14159265;
        float lat = (0.5 - uv.y) * 3.14159265;
        vec3 dir = vec3(sin(lon) * cos(lat), sin(lat), cos(lon) * cos(lat));
        o_color = vec4(texture(u_env_cube, dir).rgb, 1.0);
        return;
    }
    if (view_mode >= 6.5) {
        o_color = vec4(vec3(resolve_gtao(texture(u_depth, v_uv).r, v_uv)), 1.0);
        return;
    }
    if (view_mode >= 4.5) {
        vec4 fog = resolve_volfog(v_uv);
        o_color = vec4(view_mode < 5.5 ? vec3(fog.a) : fog.rgb, 1.0);
        return;
    }
    if (view_mode >= 3.5) {
        float depth = texture(u_depth, v_uv).r;
        if (depth == 1.0) { o_color=vec4(0,0,0,1); return; }
        float z = depth;
        float view_depth=-reconstruct_view(z,v_uv).z;
        int c = view_depth < post.split01.y ? 0 :
                view_depth < post.split01.z ? 1 :
                view_depth < post.split01.w ? 2 : 3;
        if (view_depth < post.split01.x || view_depth > post.split23.x) {
            o_color=vec4(0,0,0,1); return;
        }
        const vec3 colors[4]=vec3[](vec3(1,.15,.12),vec3(.15,1,.2),vec3(.15,.35,1),vec3(1,.75,.1));
        o_color=vec4(colors[c],1); return;
    }
    if (view_mode >= 2.5) {
        ivec2 tile = clamp(ivec2(v_uv * 2.0), ivec2(0), ivec2(1));
        if (!shadow_tile_usable(tile.x + 2*tile.y)) { o_color=vec4(0,0,0,1); return; }
        o_color = vec4(vec3(pow(texture(u_shadow_atlas, v_uv).r, 8.0)), 1.0); return;
    }
    if (view_mode >= 1.5) { o_color=vec4(abs(texture(u_velocity,v_uv).rg)*40.0,0,1); return; }
    if (view_mode >= 0.5) { o_color=vec4(vec3(pow(texture(u_depth,v_uv).r,32.0)),1); return; }

    // Refract the world and its lighting together. HUD composition runs later.
    float heat = post.sky_style.z * (1.0 - smoothstep(0.0, 0.25, post.weather.x));
    vec2 scene_uv = heat > 0.0 ? heat_refraction(v_uv, heat) : v_uv;
    vec4 fire;
    vec3 rim;
    blast_resolve(v_uv, scene_uv, fire, rim);
    vec4 scene=texture(u_efb,scene_uv);
    float depth=texture(u_depth,scene_uv).r;
    if (post.local_lights.y > 0.0)
        scene.rgb = lens_sample(scene_uv, depth, scene.rgb, post.local_lights.y);
    vec4 cover=texture(u_coverage,scene_uv);
    // Recover the receiver contribution from the already blended EFB.
    // Clamp to the visible range, since GX color targets saturate on additive blends.
    vec3 effects = vec3(0.0);
    bool cloud_shade = post.sky_style.w > 0.0;
    if (post.weather.y < 0.5 && (cloud_shade || post.gtao.x > 0.0 || post.params.y > 0.5 || post.sky_style.y > 0.0))
        effects = clamp(texture(u_dust_or_effects, scene_uv).rgb, vec3(0.0), scene.rgb);
    scene.rgb = (scene.rgb - effects) * resolve_gtao(depth, scene_uv);
    if (post.params.y > 0.5 || cloud_shade) {
        vec3 view_pos=depth < 1.0 ? reconstruct_view(depth,scene_uv) : vec3(0.0);
        vec4 vp=vec4(view_pos,1);
        vec3 world=vec3(dot(post.inv_view[0],vp),dot(post.inv_view[1],vp),dot(post.inv_view[2],vp));
        // All lanes in the quad participate before any sky/split branch.
        vec3 dwdx=dFdx(world), dwdy=dFdy(world);
        float vd=-view_pos.z;
        float occlusion = 0.0;
        if (post.scene_shadow.w > 0.5) {
            vec3 p = world - post.split23.yzw;
            vec3 gn = cross(dwdx, dwdy);
            float nlen = length(gn);
            if (depth < 1.0 && vd >= post.split01.x && vd < post.split23.x &&
                abs(p.y) < 0.20 && length(p.xz) < 12.0 &&
                nlen > 1e-8 && abs(gn.y) >= 0.85 * nlen) {
                float s = max(0.0, cascade_shadow(world, dwdx, dwdy, 0));
                s *= (1.0 - smoothstep(10.0, 12.0, length(p.xz))) *
                     (1.0 - smoothstep(54.0, 60.0, vd));
                scene.rgb *= 1.0 - post.viewport1.w * s;
            }
        } else if (post.params.y > 0.5 && vd >= post.split01.x && vd <= post.split23.x) {
            int c=vd<post.split01.y?0:vd<post.split01.z?1:vd<post.split01.w?2:3;
            float s0=c==0?post.split01.x:c==1?post.split01.y:c==2?post.split01.z:post.split01.w;
            float s1=c==0?post.split01.y:c==1?post.split01.z:c==2?post.split01.w:post.split23.x;
            float shadow=max(0.0,cascade_shadow(world,dwdx,dwdy,c));
            float blend_start=s1-(s1-s0)*0.1;
            if (vd>blend_start) {
                float next=c<3?cascade_shadow(world,dwdx,dwdy,c+1):0.0;
                if(next>=0.0) shadow=mix(shadow,next,smoothstep(blend_start,s1,vd));
            }
            float strength = post.scene_shadow.z > 0.5 ? post.scene_shadow.y : 1.0;
            occlusion = shadow * strength;
            scene.rgb *= 1.0 - post.viewport1.w * occlusion;
        }
        // Modulate the exposed surface before indirect light, effects and fog.
        if (cloud_shade && depth < 1.0 && vd > 0.0 && occlusion < 1.0) {
            float blocked = 1.0 - cloud_transmittance(world);
            scene.rgb *= 1.0 - post.sky_style.w * blocked * (1.0 - occlusion);
        }
    }
    if (post.sky_style.y > 0.0) {
        vec3 bounce = min(resolve_ssgi(depth, scene_uv) * post.sky_style.y, vec3(0.55));
        scene.rgb += bounce * (1.0 - clamp(cover.r, 0.0, 1.0)) *
            (0.35 + 0.65 * sqrt(clamp(scene.rgb, 0.0, 1.0)));
    }
    scene.rgb += effects;
    if (post.weather.x > 0.0 && !(post.fog_params.z > 1.5 && post.fog_params.w > 0.0)) {
        float linear_d = length(reconstruct_view(depth, scene_uv));
        float veil = post.weather.x * 0.35 * smoothstep(60.0, 560.0, linear_d);
        if (depth == 1.0) veil *= 0.5;
        scene.rgb = mix(scene.rgb, vec3(.42,.46,.49), veil);
    }
    if ((post.fog_params.z > 1.5 && post.fog_params.w > 0.0) ||
        dust_active()) {
        vec4 fog = resolve_volfog(scene_uv);
        if (depth >= 1.0 && post.sky_style.x > 0.0) {
            /* The procedural sky already contains atmospheric haze.
               Let it show above the horizon while keeping ground fog in place. */
            vec3 dir = normalize(reconstruct_view(0.999999, scene_uv));
            float up = dot(post.inv_view[1].xyz, dir);
            float sky_weight = 0.68 * post.sky_style.x * smoothstep(0.015, 0.19, up);
            fog = mix(fog, vec4(0.0, 0.0, 0.0, 1.0), sky_weight);
        }
        /* Translucent particles write no depth, so the fog above belongs to the
           opaque background behind them. The coverage target carries their own
           alpha-weighted distance (G/B): fog them where they are instead. One
           extra froxel lookup, only on particle pixels; cov.b ~ 0 (and the
           ZOIDS_PARTICLE_FOG=0 switch) keeps the previous result untouched. */
        bool froxel_ready = post.params.w > 0.5 && post.projection1.w > 0.5 &&
            (post.sun_color.a <= 0.5 ||
             scene_uv.x < post.src_rect.x + 0.5 * post.src_rect.z); /* not the march half of the split A/B */
        if (post.dust_kick.w > 0.5 && froxel_ready && cover.b > (1.0 / 255.0)) {
            vec4 fog_p = froxel_at_distance(scene_uv, particle_fog_distance(cover));
            float w = clamp(cover.b, 0.0, 1.0);
            fog.a = mix(fog.a, fog_p.a, w);
            fog.rgb = mix(fog.rgb, fog_p.rgb, w);
        }
        scene.rgb = scene.rgb * fog.a + fog.rgb;
    }
    if (post.local_lights.y > 0.0) {
        // The EFB is already display encoded. Grade lightly in linear space.
        vec3 linear = pow(max(scene.rgb,vec3(0)), vec3(2.2));
        vec3 film = vec3(1.7,1.8,1.9)*linear/(1.0+linear);
        scene.rgb = mix(scene.rgb, pow(film, vec3(1.0/1.8)), 0.24);
    }
    o_color=vec4(scene.rgb*(1.0-fire.a)+fire.rgb+rim,scene.a);
}
