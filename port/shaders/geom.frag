#version 450
// The GX texture environment (TEV), one shader for every configuration: the stages are
// read from the uniform block (PortGfxTev, port/include/port_host.h) and evaluated with the
// hardware's integer math (8-bit inputs, signed 10-bit registers), as Dolphin's ubershaders
// do. Then alpha compare, fog and destination alpha.
// flags: 4 debug view (ZOIDS_GFX_DEBUG): textured surfaces show their coordinates as colors.
#ifdef IMGUI_MENU
// Match the stock ImGui SDL_GPU vertex shader; capture checks for a single UV and raster channel.
layout(location = 0) in struct { vec4 Color; vec2 UV; } In;
layout(std140, set = 3, binding = 1) uniform MenuRaster { uvec4 raster; };
#define v_col0 (raster.x==1u ? unpackUnorm4x8(raster.y) : In.Color)
#define v_col1 (raster.x==2u ? unpackUnorm4x8(raster.y) : In.Color)
layout(set = 2, binding = 0) uniform sampler2D menu_texture;
#if IMGUI_MENU == 3
layout(set = 2, binding = 1) uniform sampler2D menu_texture1;
layout(set = 2, binding = 2) uniform sampler2D menu_texture2;
layout(std140, set = 3, binding = 2) uniform MissionUV { vec4 transform[3]; };
vec2 coord_uv(uint coord) { return transform[coord].xy + In.UV * transform[coord].zw; }
ivec4 sample_map(uint map, vec2 uv) {
    vec4 c = map==0u ? texture(menu_texture,uv) :
             map==1u ? texture(menu_texture1,uv) : texture(menu_texture2,uv);
    return ivec4(round(c*255.0));
}
#else
vec2 coord_uv(uint coord) { return In.UV; }
ivec4 sample_map(uint map, vec2 uv) { return ivec4(round(texture(menu_texture,uv)*255.0)); }
#endif
#else
vec3 visor_emission = vec3(0.0);

layout(location = 0) in vec4 v_col0;
layout(location = 1) in vec4 v_col1;
layout(location = 2) in vec3 v_tc[8];
layout(location = 10) in float v_eye;
layout(location = 11) flat in int v_flags;
layout(location = 12) in vec4 v_cur_clip;
layout(location = 13) in vec4 v_prev_clip;

layout(set = 2, binding = 0) uniform sampler2D u_tex0;
layout(set = 2, binding = 1) uniform sampler2D u_tex1;
layout(set = 2, binding = 2) uniform sampler2D u_tex2;
layout(set = 2, binding = 3) uniform sampler2D u_tex3;
layout(set = 2, binding = 4) uniform sampler2D u_tex4;
layout(set = 2, binding = 5) uniform sampler2D u_tex5;
layout(set = 2, binding = 6) uniform sampler2D u_tex6;
layout(set = 2, binding = 7) uniform sampler2D u_tex7;
layout(set = 2, binding = 8) uniform samplerCube u_env_cube;
#ifdef ZOID_PAINT
layout(set = 2, binding = 9) uniform sampler2D paint_base;
layout(set = 2, binding = 10) uniform sampler2D paint_mask0;
layout(set = 2, binding = 11) uniform sampler2D paint_mask1;
layout(set = 2, binding = 12) uniform sampler2D paint_fixed;
layout(set = 2, binding = 13) uniform sampler2D paint_logo;
layout(std140, set = 3, binding = 3) uniform Paint {
    vec4 color[8]; // rgb, metallic
    vec4 rough[2];
    vec4 control; // wear, logo, texture-map bits, real normals
    vec4 visor;   // RGB tint, mode (1 = tint, 2 = original colour)
    vec4 visor_uv[2]; // fallback per-model lens trapezoid (paint.c table), reference-atlas texels
    vec4 visor_ctrl; // x: visor mask, y: palette table row, z: 0 legacy / 1 full / 2 tones / 3 flat
} paint;
#define PAINT_WEAR_ENABLED 0
#define PAINT_SPEC_STRENGTH wet.paint_tune[0].y
#define PAINT_CLEARCOAT wet.paint_tune[0].z
#define PAINT_WET_REFLECT wet.paint_tune[0].w
#define PAINT_WET_DARKEN wet.paint_tune[1].x
#define PAINT_WET_ROUGH wet.paint_tune[1].y
#define PAINT_BARE_ROUGH wet.paint_tune[1].z
#define PAINT_REFLECT_STRENGTH wet.paint_tune[2].x
#define PAINT_BARE_METAL (vec3(0.72, 0.73, 0.75) * wet.paint_tune[2].y)
#define PAINT_CLEARCOAT_EXP wet.paint_tune[2].z
#define PAINT_EDGE_SENS wet.paint_tune[3].x
#define PAINT_CHIP_NOISE wet.paint_tune[3].y
#define PAINT_SCRATCH_SPREAD wet.paint_tune[3].z
#define PAINT_SHOW_EDGES wet.paint_tune[3].w
#endif
#endif

layout(std140, set = 3, binding = 0) uniform Tev {
    uvec4 stage[16];
    ivec4 reg[4];
    ivec4 konst[4];
    uvec4 swap[4];
    uvec4 misc;
    vec4 fog;
} tev;

// TEV specialization (ZOIDS_TEV_SPEC=1 in the port): the stage configuration is baked
// here as Vulkan specialization constants so the driver can fold the switches and the
// stage loop. SPEC_ON=0 keeps the uniform-driven ubershader path exactly as before.
// Alpha compare references stay in the uniform (tev.misc.y >> 8); only the compare
// functions, the operator and a proof that the test always passes are baked.
layout(constant_id = 0) const uint SPEC_ON = 0u;
layout(constant_id = 1) const uint SPEC_NSTAGES = 1u;
layout(constant_id = 2) const uint SPEC_STAGE0_0 = 0u;
layout(constant_id = 3) const uint SPEC_STAGE0_1 = 0u;
layout(constant_id = 4) const uint SPEC_STAGE0_2 = 0u;
layout(constant_id = 5) const uint SPEC_STAGE0_3 = 0u;
layout(constant_id = 6) const uint SPEC_STAGE1_0 = 0u;
layout(constant_id = 7) const uint SPEC_STAGE1_1 = 0u;
layout(constant_id = 8) const uint SPEC_STAGE1_2 = 0u;
layout(constant_id = 9) const uint SPEC_STAGE1_3 = 0u;
layout(constant_id = 10) const uint SPEC_STAGE2_0 = 0u;
layout(constant_id = 11) const uint SPEC_STAGE2_1 = 0u;
layout(constant_id = 12) const uint SPEC_STAGE2_2 = 0u;
layout(constant_id = 13) const uint SPEC_STAGE2_3 = 0u;
layout(constant_id = 14) const uint SPEC_STAGE3_0 = 0u;
layout(constant_id = 15) const uint SPEC_STAGE3_1 = 0u;
layout(constant_id = 16) const uint SPEC_STAGE3_2 = 0u;
layout(constant_id = 17) const uint SPEC_STAGE3_3 = 0u;
layout(constant_id = 18) const uint SPEC_ALPHA_CMP = 7u;
layout(constant_id = 19) const uint SPEC_ALPHA_ALWAYS = 0u;
layout(constant_id = 20) const uint SPEC_MISC_Z = 0u;
layout(constant_id = 21) const uint SPEC_SWAP0 = 0x03020100u;
layout(constant_id = 22) const uint SPEC_SWAP1 = 0x03020100u;
layout(constant_id = 23) const uint SPEC_SWAP2 = 0x03020100u;
layout(constant_id = 24) const uint SPEC_SWAP3 = 0x03020100u;

uint tev_nstages()
{
    return SPEC_ON != 0u ? min(SPEC_NSTAGES, 4u) : clamp(tev.misc.x, 1u, 16u);
}

uint tev_stage_word(uint s, uint w)
{
    if (SPEC_ON == 0u)
        return tev.stage[s][w];
    if (s == 0u)
        return w == 0u ? SPEC_STAGE0_0 : w == 1u ? SPEC_STAGE0_1 : w == 2u ? SPEC_STAGE0_2 : SPEC_STAGE0_3;
    if (s == 1u)
        return w == 0u ? SPEC_STAGE1_0 : w == 1u ? SPEC_STAGE1_1 : w == 2u ? SPEC_STAGE1_2 : SPEC_STAGE1_3;
    if (s == 2u)
        return w == 0u ? SPEC_STAGE2_0 : w == 1u ? SPEC_STAGE2_1 : w == 2u ? SPEC_STAGE2_2 : SPEC_STAGE2_3;
    return w == 0u ? SPEC_STAGE3_0 : w == 1u ? SPEC_STAGE3_1 : w == 2u ? SPEC_STAGE3_2 : SPEC_STAGE3_3;
}

uvec4 tev_swap_table(uint table)
{
    if (SPEC_ON == 0u)
        return tev.swap[table];
    uint p = table == 0u ? SPEC_SWAP0 : table == 1u ? SPEC_SWAP1
           : table == 2u ? SPEC_SWAP2 : SPEC_SWAP3;
    return uvec4(p & 255u, (p >> 8) & 255u, (p >> 16) & 255u, (p >> 24) & 255u);
}

uint tev_misc_z()
{
    return SPEC_ON != 0u ? SPEC_MISC_Z : tev.misc.z;
}

uint tev_alpha_cmp()
{
    return SPEC_ON != 0u ? SPEC_ALPHA_CMP : (tev.misc.y & 255u);
}

layout(location = 0) out vec4 o_color;
layout(location = 1) out vec2 o_velocity;
// Pipeline blending resets opaque pixels or accumulates translucent coverage.
layout(location = 2) out vec4 o_coverage;
#ifndef IMGUI_MENU
layout(location = 3) out vec4 o_effects;
#endif

#ifndef IMGUI_MENU
layout(location = 14) flat in float v_write_velocity;
layout(location = 15) in vec3 v_pos_view;
layout(location = 16) in vec3 v_nrm_view;
layout(location = 17) flat in float v_kind;
layout(location = 18) flat in float v_blended;
layout(location = 19) in vec3 v_paint_coord;
layout(location = 20) in vec4 v_light;
layout(location = 21) in float v_light_ndl;
layout(std140, set = 3, binding = 1) uniform DebugTint { uvec4 tint; uvec4 smoke; } debug_tint;
layout(std140, set = 3, binding = 2) uniform WetSurface {
    vec4 params; /* wetness, time, ... */
    vec4 up_view;
    vec4 sky_color; /* rgb = zenith colour, a = visor emission scale */
    vec4 sky_horizon;
    vec4 view[3];
    vec4 inv_view[3];
    vec4 paint_tune[4];
    vec4 drift[4];
    vec4 ground; /* x = extra roughness, y = animated credits terrain, z = lit Zoid */
    vec4 sky_fill; // sky irradiance, sync strength
    vec4 discharge; // view-space direction and flash envelope
} wet;
// Scene-light tint for alpha-blended smoke (audit V7): the hue of the frame's
// light, packed by gfx.c as 10-bit RGB in DebugTint flags[2] with bit 30 as
// the valid flag. Brightness is preserved (the CPU divided the light's
// luminance out), so white smoke reads warm at sunset and cool at night.
vec3 smoke_light_tint(vec3 rgb)
{
    uint p = debug_tint.tint.z;
    if ((p & 0x40000000u) == 0u)
        return rgb;
    vec3 t = vec3(float((p >> 20) & 1023u), float((p >> 10) & 1023u),
                  float(p & 1023u)) * (0.8 / 1023.0) + 0.6;
    return rgb * t;
}
// Particle fog distance (post.frag): particles write no depth, so the coverage
// target carries their own view distance, log-coded into 8 bits. G = code,
// B = particle coverage; both are blended with the same "over" factors as the
// scene color, so for any stack of particles G/B is their alpha-weighted mean
// distance, and non-particle overlays (G=B=0) only dilute the weight by
// preserving the ratio. Opaque draws reset everything to 0 as R is reset.
// geom_tl.vert (GPU transform) fills v_pos_view; geom.vert leaves it zero and
// its v_eye is the GX fog coordinate (-view z), which both paths provide.
float particle_depth_code()
{
    float dist = wet.up_view.w > 0.5 ? length(v_pos_view) : max(v_eye, 0.0);
    return clamp(log2(1.0 + dist) / log2(4001.0), 0.0, 1.0);
}
bool particle_kind()
{
    return v_kind == 1.0 || v_kind == 2.0; // PORT_GFX_KIND_PARTICLE / EFFECT
}
vec4 effect_color(vec4 color)
{
    bool effect = particle_kind() || v_kind == 6.0; // PORT_GFX_KIND_PROJECTILE
    return vec4(effect ? color.rgb : vec3(0.0), color.a);
}
vec4 coverage_out(float alpha)
{
    bool particle = particle_kind() || v_kind == 6.0; // Include transparent projectiles in depth coverage.
    return vec4(1.0, particle ? particle_depth_code() : 0.0,
                particle ? 1.0 : 0.0, alpha);
}
vec3 wet_world_position() {
    vec4 p = vec4(v_pos_view, 1.0);
    return vec3(dot(wet.inv_view[0], p), dot(wet.inv_view[1], p), dot(wet.inv_view[2], p));
}
vec2 coord_uv(uint coord)
{
    if (coord >= 8u)
        return vec2(0.0);
    vec3 t = v_tc[coord];
    return t.xy / (t.z != 0.0 ? t.z : 1.0);
}

float hash21(vec2 p)
{
    p = fract(p * vec2(123.34, 456.21));
    p += dot(p, p + 45.32);
    return fract(p.x * p.y);
}

#ifdef ZOID_PAINT
float paint_vnoise(vec2 p)
{
    vec2 i = floor(p), f = fract(p);
    vec2 u = f * f * (3.0 - 2.0 * f);
    float a = hash21(i), b = hash21(i + vec2(1.0, 0.0));
    float c = hash21(i + vec2(0.0, 1.0)), d = hash21(i + vec2(1.0, 1.0));
    return mix(mix(a, b, u.x), mix(c, d, u.x), u.y);
}

vec3 paint_scratches(vec2 uv, float wear)
{
    vec3 s = vec3(0.0);
    for (int layer = 0; layer < 2; layer++) {
        vec2 p = uv * (layer == 0 ? 24.0 : 41.0) + float(layer) * 17.3;
        vec2 cell = floor(p), f = fract(p);
        if (hash21(cell + 3.1) > wear * 1.6) continue;
        float ang = hash21(cell + 7.7) * 3.14159;
        vec2 dir = vec2(cos(ang), sin(ang));
        vec2 ctr = vec2(hash21(cell + 11.3), hash21(cell + 19.9)) * 0.5 + 0.25;
        vec2 d = f - ctr;
        float along = abs(dot(d, dir));
        vec2 perp = vec2(-dir.y, dir.x);
        float sc = dot(d, perp);
        float across = abs(sc);
        float len = 0.2 + 0.25 * hash21(cell + 23.7);
        float w = 0.035;
        float m = (1.0 - smoothstep(w * 0.5, w, across)) * (1.0 - smoothstep(len * 0.8, len, along));
        if (m > s.x) s = vec3(m, -sign(sc) * perp * m);
    }
    return s;
}
#endif

float puddle_corner(ivec2 cell)
{
    /* Hash the lattice in integers so adjacent cells get bit-identical values
       at shared corners, regardless of floating-point compiler optimizations. */
    uvec2 u = uvec2(cell);
    uint h = u.x * 0x8da6b343u ^ u.y * 0xd8163841u;
    h ^= h >> 16;
    h *= 0x7feb352du;
    h ^= h >> 15;
    h *= 0x846ca68bu;
    h ^= h >> 16;
    return float(h >> 8) * (1.0 / 16777216.0);
}

float value_noise(vec2 p)
{
    ivec2 i = ivec2(floor(p));
    vec2 f = fract(p);
    f = f * f * (3.0 - 2.0 * f);
    return mix(mix(puddle_corner(i), puddle_corner(i + ivec2(1, 0)), f.x),
               mix(puddle_corner(i + ivec2(0, 1)), puddle_corner(i + ivec2(1, 1)), f.x), f.y);
}

float puddle_fbm(vec2 p)
{
    float v = 0.0, a = 0.5;
    float fine_octave_fade = 1.0 - smoothstep(60.0, 160.0, length(v_pos_view));
    for (int i = 0; i < 3; ++i) {
        v += a * value_noise(p) * (i == 2 ? fine_octave_fade : 1.0);
        p = p * 2.03 + 17.1;
        a *= 0.5;
    }
    return v / 0.875;
}

vec2 wet_ground_coords(vec2 world_xz)
{
    // The credits scroll the ground beneath a stationary camera and Zoid.
    return wet.ground.y > 0.5 ? coord_uv(0u) * 48.0 : world_xz;
}

float stage_puddle_mask(vec2 xz, float distance_fade, float up_weight)
{
    if (wet.params.x <= 0.3)
        return 0.0;
    if (wet.ground.y > 0.5) {
        // Repeat smoothly with the road texture. Dry the same patches in place.
        vec2 p = xz * (6.2831853 / 48.0);
        vec2 q = sin(p) * 1.8 + cos(p.yx) * 0.45;
        float n = puddle_fbm(q + 0.3 * sin(3.0 * p.yx));
        float edge = max(0.08, fwidth(n));
        return smoothstep(0.51, 0.51 + edge, n) * smoothstep(0.3, 0.95, wet.params.x)
               * distance_fade * up_weight;
    }
    float threshold = mix(0.85, 0.52, wet.params.x);
    float n = puddle_fbm(xz * 0.22);
    float edge_width = max(0.08, fwidth(n) * 1.5);
    return smoothstep(threshold, threshold + edge_width, n) *
           distance_fade * up_weight;
}

/* Thin wet film adapted from gennai's Wet Floor Overlay with Puddles (MIT).
   The stage's existing puddles are composited over this layer. See CREDITS.md. */
vec3 stage_wet_film(vec3 ground, vec2 xz, vec3 n, vec3 incident, mat3 view_to_world,
                    float wetness, float near_fade)
{
    float film = wet.ground.y > 0.5 ? 0.65 * smoothstep(0.0, 0.85, wetness)
                                   : smoothstep(0.0, 0.50, wetness);
    vec2 cells = xz * 9.0;
    float footprint = max(fwidth(cells.x), fwidth(cells.y));
    float bump_fade = near_fade * (1.0 - smoothstep(0.35, 1.35, footprint));
    vec2 gradient = vec2(0.0);
    if (bump_fade > 0.0) {
        const float spacing = 0.08;
        float center = value_noise(cells);
        gradient = vec2(value_noise(cells + vec2(spacing, 0.0)),
                        value_noise(cells + vec2(0.0, spacing))) - center;
        gradient /= spacing;
    }
    vec3 bump = vec3(-gradient.x, 0.0, -gradient.y) * (0.12 * film * bump_fade);
    vec3 film_normal = normalize(n + transpose(view_to_world) * bump);
    vec3 reflection = view_to_world * reflect(incident, film_normal);
    vec3 sky = mix(wet.sky_horizon.rgb, wet.sky_color.rgb, clamp(reflection.y, 0.0, 1.0));
    if (wet.sky_horizon.w > 0.5)
        sky = textureLod(u_env_cube, reflection, mix(4.5, 1.35 + 1.25 * wet.ground.x, film)).rgb;

    float grazing = 1.0 - clamp(dot(film_normal, -incident), 0.0, 1.0);
    float fresnel = 0.040 + mix(0.48, 0.17, wet.ground.x) * grazing * grazing * grazing;
    return mix(ground * (1.0 - 0.50 * film), sky, fresnel * film);
}

/* Procedural advection for the original smoke texel. Retaining that texel
   preserves its TEV-driving RGB contrast, pose and authored alpha silhouette.
   A seed-phased triangle wave gives each particle a cheap, smooth billow. */
vec2 proc_smoke_uv(vec2 uv, uint group, uint seed, float time)
{
    float t = mod(time, 1024.0);
    float phase = fract(t * (1.0 / 32.0) + float(seed & 255u) * (1.0 / 256.0));
    float wave = 1.0 - abs(phase * 2.0 - 1.0);
    float strength = group == 1u ? 0.08 : group == 2u ? 0.12 : 0.16;
    float motion = (wave - 0.5) * strength;
    vec2 d = uv - 0.5;
    vec2 spun = vec2(d.y, -d.x) * motion;
    return clamp(vec2(0.5) + d * (1.0 + motion * 0.25) + spun,
                 vec2(0.0), vec2(1.0));
}

// Death effects keep their animated texture, lifetime and original blend mode.
// Warp only the interior, leaving the transparent border of each sprite intact.
vec2 death_uv(vec2 uv, float time, uint seed, out float heat)
{
    vec2 d = uv - 0.5;
    vec2 p = uv*5.0 + float(seed & 63u);
    p.y += time*0.85;
    vec2 flow = vec2(value_noise(p), value_noise(p*1.91+13.0));
    heat = dot(flow,vec2(0.68,0.32));
    return uv + (flow-0.5)*0.095*max(0.0,1.0-4.0*dot(d,d));
}

vec3 ripple_layer(vec2 p, float t, float offset)
{
    const float cell = 1.5;
    vec2 grid = floor((p + offset) / cell);
    vec2 f = fract((p + offset) / cell);
    vec3 total = vec3(0.0);
    for (int y = -1; y <= 1; ++y) for (int x = -1; x <= 1; ++x) {
        vec2 id = grid + vec2(x, y);
        float seed = hash21(id + 19.7 + offset);
        if (seed > wet.params.z * 0.85) continue;
        vec2 center = vec2(x, y) + 0.04 + 0.92 * vec2(hash21(id + 2.1), hash21(id + 8.3));
        vec2 delta = f - center;
        float dist = length(delta) * cell;
        float phase = fract(t * 1.6667 + hash21(id + 31.4));
        float radius = phase * cell;
        float ring = exp(-pow((dist - radius) / 0.075, 2.0)) * (1.0 - phase);
        vec2 radial = dist > 1e-4 ? delta / dist : vec2(0.0);
        total.xy += radial * ring * 0.10;
        total.z += ring * 0.06;
    }
    return total;
}

#ifdef ZOID_PAINT
vec3 apply_visor(vec3 source, vec3 albedo, vec2 uv, float baked_mask)
{
    bool auto_color = paint.visor.a > 1.5;
    if (paint.visor.a <= 0.5 || (auto_color && wet.sky_color.a <= 0.0))
        return albedo;
    float weight = baked_mask;
    if (paint.visor_ctrl.x <= 0.5) {
        // Fallback trapezoid in reference-atlas texels.
        vec2 p = uv * 512.0;
        float denom = paint.visor_uv[0].w - paint.visor_uv[0].z;
        float t = abs(denom) > 1e-5 ? clamp((p.y - paint.visor_uv[0].z) / denom, 0.0, 1.0) : 0.0;
        weight = float(p.y >= paint.visor_uv[0].x && p.y <= paint.visor_uv[0].y &&
                       p.x >= mix(paint.visor_uv[1].x, paint.visor_uv[1].y, t) - 0.25 &&
                       p.x <= mix(paint.visor_uv[1].z, paint.visor_uv[1].w, t) + 0.25);
    }
    if (weight <= 0.001)
        return albedo;
    float peak = max(source.r, max(source.g, source.b));
    float neutral = min(source.r, min(source.g, source.b));
    vec3 hue;
    if (auto_color) {
        vec3 original_hue = source / max(peak, 1e-5);
        hue = mix(vec3(1.0, 0.85, 0.63), original_hue, smoothstep(0.025, 0.14, peak));
        peak = max(peak, 0.40);
    } else {
        vec3 tint = paint.visor.rgb;
        hue = tint / max(max(tint.r, max(tint.g, tint.b)), 1e-5);
        albedo = mix(albedo, vec3(neutral) + (peak - neutral) * hue, weight);
    }
    if (wet.sky_color.a > 0.0) {
        float core = smoothstep(0.52, 0.98, peak);
        vec3 glow_color = mix(hue, vec3(1.0), 0.16 * core);
        visor_emission = glow_color * (peak * (1.43 - 0.47 * peak)) * weight * wet.sky_color.a;
    }
    return albedo;
}
#endif

#ifdef ZOID_PAINT
vec3 palette_tint(float gray, vec3 tint)
{
    return floor((gray <= 128.0 ? tint * gray / 128.0 :
        tint + (255.0 - tint) * (gray - 128.0) / 127.0) + .5);
}

// Read IDs only at level-zero texel centres, preserving the model's wrap mode.
// Interpolation happens on the reconstructed colour, never on the index.
vec3 palette_texel(vec2 at, int row, int mode, out vec2 surface)
{
    ivec4 m = ivec4(round(textureLod(paint_mask0, (at+.5)/512.0, 0.0)*255.0));
    int ch = m.b - 1;
    if (m.a != 255 || ch < 0 || ch >= 8) {
        surface = vec2(0.0, .75);
        return vec3(m.rgb)/255.0;
    }
    surface = vec2(paint.color[ch].a, paint.rough[ch/4][ch%4]);
    vec3 edited = palette_tint(float(m.r), round(paint.color[ch].rgb*255.0));
    if (mode == 3) return edited/255.0;
    vec3 curve = round(texelFetch(paint_mask1, ivec2(m.r,row+ch),0).rgb*255.0);
    vec3 mid = round(texelFetch(paint_mask1, ivec2(128,row+ch),0).rgb*255.0);
    vec3 value = curve + edited - palette_tint(float(m.r),mid);
    if (mode == 1) {
        vec3 pos = texelFetch(paint_mask1,ivec2(m.g,row+8),0).rgb;
        vec3 neg = texelFetch(paint_mask1,ivec2(m.g+256,row+8),0).rgb;
        value += round((pos-neg)*255.0);
    }
    return clamp(value/255.0,0.0,1.0);
}
#endif

ivec4 sample_map(uint map, vec2 uv)
{
    vec4 c;
    switch (map) {
    case 0u: c = texture(u_tex0, uv); break;
    case 1u: c = texture(u_tex1, uv); break;
    case 2u: c = texture(u_tex2, uv); break;
    case 3u: c = texture(u_tex3, uv); break;
    case 4u: c = texture(u_tex4, uv); break;
    case 5u: c = texture(u_tex5, uv); break;
    case 6u: c = texture(u_tex6, uv); break;
    default: c = texture(u_tex7, uv); break;
    }
    vec3 source_color = c.rgb;
#ifdef ZOID_PAINT
    if ((uint(paint.control.z) & (1u << map)) != 0u) {
        int paint_flags = int(paint.control.w + 0.5);
        vec4 base_sample = texture(paint_base, uv);
        if ((paint_flags & 4) != 0) {
            c.rgb = apply_visor(source_color, source_color, uv, base_sample.a);
            return ivec4(round(c * 255.0));
        }
        int mode = int(paint.visor_ctrl.z);
        bool paint_raw = (paint_flags & 1) != 0;
        bool paint_src = (paint_flags & 2) != 0;
        float detail = base_sample.r * (255.0/128.0);
        vec3 albedo = vec3(0.0);
        float metal = 0.0, roughness = 0.0;
        if (mode > 0) {
            vec2 at = uv*512.0-.5, blend = fract(at);
            for (int i=0;i<4;++i) {
                vec2 offset = vec2(i&1, i>>1);
                vec2 w = mix(1.0-blend, blend, offset);
                vec2 surface;
                albedo += (w.x*w.y)*palette_texel(floor(at)+offset,int(paint.visor_ctrl.y),mode,surface);
                metal += (w.x*w.y)*surface.x;
                roughness += (w.x*w.y)*surface.y;
            }
        } else {
            vec4 masks[2] = vec4[2](texture(paint_mask0, uv), texture(paint_mask1, uv));
            for (int ch = 0; ch < 8; ch++) {
                float weight = masks[ch/4][ch%4];
                albedo += weight * paint.color[ch].rgb;
                metal += weight * paint.color[ch].a;
                roughness += weight * paint.rough[ch/4][ch%4];
            }
            albedo = clamp(albedo * detail, 0.0, 1.0);
        }
        if (paint_src) albedo = c.rgb;
        float lum = dot(albedo, vec3(.299,.587,.114));
#if PAINT_WEAR_ENABLED
        float wear = paint.control.x;
        // Edge/corner detector: mesh convexity and
        // painted detail gradients at atlas-texel scale.
        vec3 cn0 = normalize(v_nrm_view);
        vec3 dnx = dFdx(cn0), dny = dFdy(cn0);
        vec3 dpx = dFdx(v_pos_view), dpy = dFdy(v_pos_view);
        float curv_geo = 0.5 * (dot(dnx, dpx) / max(dot(dpx, dpx), 1e-6) +
                                dot(dny, dpy) / max(dot(dpy, dpy), 1e-6));
        float edge_geo = clamp(curv_geo * 0.6, 0.0, 1.0);
        vec2 texel = 1.0 / vec2(textureSize(paint_base, 0));
        float edge_detail = abs(texture(paint_base, uv+vec2(texel.x,0)).r -
                                texture(paint_base, uv-vec2(texel.x,0)).r) +
                            abs(texture(paint_base, uv+vec2(0,texel.y)).r -
                                texture(paint_base, uv-vec2(0,texel.y)).r);
        float edge = clamp(max(edge_geo, clamp(edge_detail * 4.0, 0.0, 1.0)) * PAINT_EDGE_SENS, 0.0, 1.0);
        float edge_w = smoothstep(0.15, 0.85, edge);
        float chip_n = paint_vnoise(uv * 64.0) * 0.65 + paint_vnoise(uv * 160.0) * 0.35;
        float chip_score = edge_w * mix(1.0, chip_n * 1.6, PAINT_CHIP_NOISE);
        float chip_t = 1.0 - clamp(wear, 0.0, 1.0) * 0.85;
        float chips = smoothstep(chip_t - 0.06, chip_t + 0.06, chip_score) * step(0.001, wear);
        vec3 scr = paint_scratches(uv, wear) * mix(smoothstep(0.05, 0.5, edge), 1.0, PAINT_SCRATCH_SPREAD);
        float exposed = max(chips, scr.x);
        albedo = mix(albedo, vec3(lum), wear * 0.30) * (1.0 - wear * 0.15);
        albedo = mix(albedo, PAINT_BARE_METAL * clamp(detail, 0.6, 1.2), exposed);
        metal = mix(metal, 1.0, exposed);
        roughness = mix(roughness, PAINT_BARE_ROUGH, exposed);
        if (PAINT_SHOW_EDGES > 0.5) {
            albedo = mix(vec3(edge_w), vec3(1.0, 0.15, 0.1), exposed);
            metal = 0.0;
        }
#else
        const float wear = 0.0;
        const vec3 scr = vec3(0.0);
#endif
        float rain_wet = clamp(wet.params.x, 0.0, 1.0);
        roughness = mix(roughness, roughness * PAINT_WET_ROUGH, rain_wet);
        // A bounded reflection multiplier enters TEV as albedo, never as an
        // unlit post-add. Existing lighting/shadow/fog therefore still attenuate it.
        vec3 pnrm = normalize(v_nrm_view);
        float sheen;
        if (paint_raw) {
            vec3 n = pnrm;
            vec3 v = normalize(-v_pos_view + vec3(0,0,1e-5));
            float facing = clamp(dot(n,v),0.0,1.0);
            vec3 reflected = reflect(-v,n);
            sheen = (.15 + .35*clamp(reflected.y*.5+.5,0.0,1.0) +
                     .5*pow(1.0-facing,3.0)) * (1.0-.8*roughness);
        } else sheen = (.2+.5*lum)*(1.0-.8*roughness);
        albedo = mix(albedo, albedo*.78 + vec3(sheen*.22), clamp(metal,0.0,1.0));
        if (paint_raw) {
            vec3 rpv = normalize(-v_pos_view + vec3(0.0, 0.0, 1e-5));
            vec3 rv = reflect(-rpv, pnrm);
            bool has_view = dot(wet.view[0].xyz, wet.view[0].xyz) > 0.5;
            vec3 sky_c = dot(wet.sky_color.rgb, vec3(1.0)) > 0.01 ? wet.sky_color.rgb : vec3(0.62, 0.68, 0.75);
            vec3 hor_c = dot(wet.sky_horizon.rgb, vec3(1.0)) > 0.01 ? wet.sky_horizon.rgb : vec3(0.75, 0.75, 0.72);
            vec3 up_v = has_view ? normalize(wet.up_view.xyz) : vec3(0.0, 1.0, 0.0);
            float ry = dot(rv, up_v);
            vec3 env = ry >= 0.0 ? mix(hor_c, sky_c, sqrt(clamp(ry, 0.0, 1.0)))
                                 : mix(hor_c, vec3(0.30, 0.27, 0.22), clamp(-ry * 3.0, 0.0, 1.0));
            if (has_view && wet.sky_horizon.w > 0.5) {
                mat3 v2w = mat3(wet.view[0].xyz, wet.view[1].xyz, wet.view[2].xyz);
                env = mix(env, textureLod(u_env_cube, v2w * rv, roughness * 5.0).rgb, 0.8);
            }
            float rfacing = clamp(dot(pnrm, rpv), 0.0, 1.0);
            float fres = mix(0.6, 1.0, pow(1.0 - rfacing, 5.0));
            vec3 refl_col = env * mix(vec3(1.0), albedo, 0.5);
            albedo = mix(albedo, refl_col, clamp(metal, 0.0, 1.0) * fres * (1.0 - 0.6 * roughness) * PAINT_REFLECT_STRENGTH);
            float wet_film = clamp(wet.params.x, 0.0, 1.0);
            float coat_f = mix(0.10, 1.0, pow(1.0 - rfacing, 4.0));
            albedo = albedo * (1.0 - PAINT_WET_DARKEN * wet_film) + env * coat_f * wet_film * PAINT_WET_REFLECT;
        }
        vec4 fixed_layer = texture(paint_fixed, uv);
        vec4 logo = texture(paint_logo, uv);
        if (!paint_src && mode == 0) {
            albedo = mix(albedo, fixed_layer.rgb*(1.0-wear*.18), fixed_layer.a);
            albedo = mix(albedo, logo.rgb*(1.0-wear*.22), logo.a*paint.control.y);
        }
        if (paint_raw && v_light.w >= 0.0) {
            vec3 pn = pnrm;
            vec3 pl = normalize(v_light.xyz);
            float amb = max(v_light.w, 0.05);
            float ndl_px = max(dot(pn, pl), 0.0);
            float ratio = (amb + ndl_px) / (amb + v_light_ndl);
            albedo *= clamp(ratio, 0.6, 1.5);
            vec3 pv = normalize(-v_pos_view + vec3(0.0, 0.0, 1e-5));
            vec3 ph = normalize(pl + pv);
            float gloss = mix(8.0, 64.0, clamp(1.0 - roughness, 0.0, 1.0));
            float spec = pow(max(dot(pn, ph), 0.0), gloss) * (1.0 - roughness) * PAINT_SPEC_STRENGTH;
            albedo += vec3(spec) * step(0.0, ndl_px - 1e-4);
            vec3 cn = normalize(v_nrm_view);
            float cc = pow(max(dot(cn, ph), 0.0), PAINT_CLEARCOAT_EXP) * PAINT_CLEARCOAT * rain_wet;
            albedo += vec3(cc) * step(0.0, dot(cn, pl));
        }
        albedo = apply_visor(mode > 0 ? albedo : source_color, albedo, uv, base_sample.a);
        c.rgb = clamp(albedo, 0.0, 1.0);
        // c.a remains the original GX texture's alpha.
    }
#endif
    return ivec4(round(c * 255.0));
}

#endif
ivec4 swizzle(ivec4 c, uint table)
{
    uvec4 s = tev_swap_table(table);
    return ivec4(c[s.x], c[s.y], c[s.z], c[s.w]);
}

const int kfrac[8] = int[8](255, 223, 191, 159, 128, 96, 64, 32);

ivec3 konst_color(uint sel)
{
    if (sel < 8u)
        return ivec3(kfrac[sel]);
    if (sel < 12u)
        return ivec3(0);
    if (sel < 16u)
        return tev.konst[sel - 12u].rgb;
    return ivec3(tev.konst[sel & 3u][(sel - 16u) >> 2]);
}

int konst_alpha(uint sel)
{
    if (sel < 8u)
        return kfrac[sel];
    if (sel < 16u)
        return 0;
    return tev.konst[sel & 3u][(sel - 16u) >> 2];
}

// d + lerp(a, b, c) (or d - lerp) with bias and scale, rounded as the hardware does
int tev_lerp(int A, int B, int C, int D, uint bias, bool sub, bool alpha, uint shift)
{
    C += C >> 7;
    if (bias == 1u)
        D += 128;
    else if (bias == 2u)
        D -= 128;
    int lerp = (A << 8) + (B - A) * C;
    if (shift != 3u) {
        lerp = lerp << shift;
        D = D << shift;
    }
    if ((shift == 3u) == alpha)
        lerp = lerp + (sub ? 127 : 128);
    int result = lerp >> 8;
    result = sub ? D - result : D + result;
    if (shift == 3u)
        result = result >> 1;
    return result;
}

bool compare(int a, int b, bool eq) { return eq ? a == b : a > b; }

int pack16(ivec4 v) { return (v.g << 8) | v.r; }
int pack24(ivec4 v) { return (v.b << 16) | (v.g << 8) | v.r; }

ivec3 color_input(uint arg, ivec4 r[4], ivec4 tex, ivec4 ras, ivec3 k)
{
    switch (arg) {
    case 0u: return r[0].rgb;
    case 1u: return ivec3(r[0].a);
    case 2u: return r[1].rgb;
    case 3u: return ivec3(r[1].a);
    case 4u: return r[2].rgb;
    case 5u: return ivec3(r[2].a);
    case 6u: return r[3].rgb;
    case 7u: return ivec3(r[3].a);
    case 8u: return tex.rgb;
    case 9u: return ivec3(tex.a);
    case 10u: return ras.rgb;
    case 11u: return ivec3(ras.a);
    case 12u: return ivec3(255);
    case 13u: return ivec3(128);
    case 14u: return k;
    default: return ivec3(0);
    }
}

int alpha_input(uint arg, ivec4 r[4], ivec4 tex, ivec4 ras, int k)
{
    switch (arg) {
    case 0u: return r[0].a;
    case 1u: return r[1].a;
    case 2u: return r[2].a;
    case 3u: return r[3].a;
    case 4u: return tex.a;
    case 5u: return ras.a;
    case 6u: return k;
    default: return 0;
    }
}

bool alpha_test(uint comp, int a, int ref)
{
    switch (comp) {
    case 0u: return false;
    case 1u: return a < ref;
    case 2u: return a == ref;
    case 3u: return a <= ref;
    case 4u: return a > ref;
    case 5u: return a != ref;
    case 6u: return a >= ref;
    default: return true;
    }
}

#ifndef IMGUI_MENU
vec3 skid_light(vec3 base)
{
    if (wet.drift[0].w <= 0.0 || wet.up_view.w < 0.5 || v_blended != 0.0 ||
        (v_kind != 4.0 && v_kind != 5.0) || v_flags != 0 || dot(v_nrm_view,v_nrm_view) < 1e-6)
        return vec3(0.0);

    vec3 world = wet_world_position();
    mat3 to_world = mat3(wet.view[0].xyz, wet.view[1].xyz, wet.view[2].xyz);
    vec3 n = normalize(to_world * v_nrm_view);
    vec3 reflected = reflect(normalize(to_world * v_pos_view), n);
    float diffuse = 0.0, specular = 0.0;
    for (int i = 0; i < 4; ++i) {
        vec3 d = wet.drift[i].xyz - world;
        float r2 = dot(d,d);
        if (r2 >= 16.0 || wet.drift[i].w <= 0.0) continue;
        vec3 l = d * inversesqrt(max(r2, 1e-5));
        float fade = 1.0 - r2 / 16.0;
        float flux = 1.65 * wet.drift[i].w * fade * fade / (0.65 + r2);
        float facing = max(dot(n,l), 0.0);
        diffuse += flux * facing;
        specular += flux * min(4.0 * facing, 1.0) * pow(max(dot(reflected,l),0.0), 24.0);
    }
    float gloss = mix(v_kind == 5.0 ? 0.25 : 0.04, 0.85, wet.params.x);
    vec3 response = (0.055 + 0.65 * base) * diffuse + gloss * specular;
    return vec3(1.0, 0.52, 0.19) * response / (1.0 + 2.0 * response);
}
#endif

void main()
{
    ivec4 col0 = ivec4(round(v_col0 * 255.0));
    ivec4 col1 = ivec4(round(v_col1 * 255.0));
    ivec4 r[4] = ivec4[4](tev.reg[0], tev.reg[1], tev.reg[2], tev.reg[3]);
    uint nstages = tev_nstages();
    uint last_cdest = 0u, last_adest = 0u;
#ifndef IMGUI_MENU
    /* Uniform per draw: 0 for every batch that is not procedural smoke, so
       those draws never execute the noise. */
    float heat = 0.5;
    uint proc_smoke_kind = debug_tint.smoke.x;
    uint proc_smoke_group = debug_tint.smoke.y;
    uint proc_smoke_seed = debug_tint.smoke.z;
    float proc_smoke_time = uintBitsToFloat(debug_tint.smoke.w);
#endif
#ifndef IMGUI_MENU
    if ((v_flags & 4) != 0) { // debug view
        uint map = (tev.stage[0].z >> 4) & 15u;
        o_color = map != 15u ? vec4(fract(coord_uv(tev.stage[0].z & 15u)), 0.6, 1.0) : v_col0;
        o_coverage = coverage_out(o_color.a);
        // Half-res particle run: attachment 1 is the particle fog depth target
        // (there is no velocity target in that pass), written premultiplied.
        if (debug_tint.tint.w != 0u)
            o_velocity = vec2(o_color.a, o_color.a * coverage_out(o_color.a).g);
        // Same emissive gain as the main return below: additive particle/effect
        // batches carry it so the debug view behaves identically.
        float gain = uintBitsToFloat(debug_tint.tint.y);
        if (gain > 0.0)
            o_color.rgb *= gain;
        o_color.rgb = smoke_light_tint(o_color.rgb);
        if (debug_tint.tint.x != 0u)
            o_color.rgb = mix(o_color.rgb, debug_tint.tint.x == 2u ? vec3(0.0, 1.0, 1.0) : vec3(1.0, 0.0, 1.0), 0.5);
        o_effects = effect_color(o_color);
        return;
    }

#endif
    for (uint s = 0u; s < nstages; s++) {
        uvec4 st = uvec4(tev_stage_word(s, 0u), tev_stage_word(s, 1u),
                         tev_stage_word(s, 2u), tev_stage_word(s, 3u));
        uint coord = st.z & 15u, map = (st.z >> 4) & 15u, rasch = (st.z >> 8) & 3u;
        ivec4 tex;
        if (map == 15u) {
            tex = ivec4(255);
        } else {
#ifndef IMGUI_MENU
            /* Only the smoke batch's TEX MAP 0 sample is replaced; everything
               else keeps the straight texture fetch. */
            if (proc_smoke_kind > 0u && map == 0u) {
                vec2 smoke_uv = proc_smoke_kind >= 3u
                    ? death_uv(coord_uv(coord), proc_smoke_time, proc_smoke_seed, heat)
                    : proc_smoke_uv(coord_uv(coord), proc_smoke_group, proc_smoke_seed, proc_smoke_time);
                tex = swizzle(sample_map(map, smoke_uv), (st.z >> 14) & 3u);
            } else
#endif
            tex = swizzle(sample_map(map, coord_uv(coord)), (st.z >> 14) & 3u);
        }
        ivec4 ras = rasch == 0u ? col0 : rasch == 1u ? col1 : ivec4(0);
        ras = swizzle(ras, (st.z >> 12) & 3u);
        ivec3 kc = konst_color((st.y >> 16) & 31u);
        int ka = konst_alpha((st.y >> 21) & 31u);

        // inputs a, b, c are 8 bits; d is the full signed register
        ivec3 ca = color_input(st.x & 15u, r, tex, ras, kc) & 255;
        ivec3 cb = color_input((st.x >> 4) & 15u, r, tex, ras, kc) & 255;
        ivec3 cc = color_input((st.x >> 8) & 15u, r, tex, ras, kc) & 255;
        ivec3 cd = color_input((st.x >> 12) & 15u, r, tex, ras, kc);
        int aa = alpha_input((st.x >> 16) & 7u, r, tex, ras, ka) & 255;
        int ab = alpha_input((st.x >> 19) & 7u, r, tex, ras, ka) & 255;
        int ac = alpha_input((st.x >> 22) & 7u, r, tex, ras, ka) & 255;
        int ad = alpha_input((st.x >> 25) & 7u, r, tex, ras, ka);

        uint cop = st.y & 255u, aop = (st.y >> 8) & 255u;
        bool csub = (cop & 1u) != 0u, asub = (aop & 1u) != 0u;
        uint cbias = (cop >> 1) & 3u, abias = (aop >> 1) & 3u;
        uint cscale = (cop >> 3) & 3u, ascale = (aop >> 3) & 3u;

        ivec3 cres;
        if (cbias != 3u) {
            cres = ivec3(tev_lerp(ca.r, cb.r, cc.r, cd.r, cbias, csub, false, cscale),
                         tev_lerp(ca.g, cb.g, cc.g, cd.g, cbias, csub, false, cscale),
                         tev_lerp(ca.b, cb.b, cc.b, cd.b, cbias, csub, false, cscale));
        } else { // compare: d + (a op b ? c : 0)
            ivec4 A = ivec4(ca, aa), B = ivec4(cb, ab);
            if (cscale == 3u) {
                cres = cd + ivec3(compare(A.r, B.r, csub) ? cc.r : 0, compare(A.g, B.g, csub) ? cc.g : 0,
                                  compare(A.b, B.b, csub) ? cc.b : 0);
            } else {
                bool t = cscale == 0u ? compare(A.r, B.r, csub)
                         : cscale == 1u ? compare(pack16(A), pack16(B), csub) : compare(pack24(A), pack24(B), csub);
                cres = cd + (t ? cc : ivec3(0));
            }
        }
        int ares;
        if (abias != 3u) {
            ares = tev_lerp(aa, ab, ac, ad, abias, asub, true, ascale);
        } else { // the color compares use the color inputs; A8 compares the alphas
            ivec4 A = ivec4(ca, aa), B = ivec4(cb, ab);
            bool t = ascale == 0u ? compare(A.r, B.r, asub)
                     : ascale == 1u ? compare(pack16(A), pack16(B), asub)
                     : ascale == 2u ? compare(pack24(A), pack24(B), asub) : compare(aa, ab, asub);
            ares = ad + (t ? ac : 0);
        }
        cres = (cop & 32u) != 0u ? clamp(cres, 0, 255) : clamp(cres, -1024, 1023);
        ares = (aop & 32u) != 0u ? clamp(ares, 0, 255) : clamp(ares, -1024, 1023);
        last_cdest = (cop >> 6) & 3u;
        last_adest = (aop >> 6) & 3u;
        r[last_cdest].rgb = cres;
        r[last_adest].a = ares;
    }

    ivec4 result = ivec4(r[last_cdest].rgb, r[last_adest].a) & 255;
#ifdef ZOID_PAINT
    if ((uint(paint.control.z) & 256u) != 0u) {
        // Native attachments use independent atlases. Keep their light and
        // fine detail, with the secondary paint in recesses and primary on panels.
        vec3 source = vec3(result.rgb) / 255.0;
        float luma = dot(source, vec3(.299, .587, .114));
        vec3 tint = mix(paint.color[1].rgb, paint.color[0].rgb, smoothstep(.035, .18, luma));
        vec3 coated = tint * (luma / .34);
        coated = mix(coated, vec3(luma), smoothstep(.38, .95, luma));
        result.rgb = ivec3(round(clamp(mix(source, coated, .88), 0.0, 1.0) * 255.0));
    }
#endif

    // With a baked configuration that always passes, the driver folds this whole block
    // away, so no discard is reachable and early depth testing stays enabled.
    if (SPEC_ALPHA_ALWAYS == 0u) {
        uint ac = tev.misc.y;
        uint acmp = tev_alpha_cmp();
        bool p0 = alpha_test(acmp & 7u, result.a, int((ac >> 8) & 255u));
        bool p1 = alpha_test((acmp >> 3) & 7u, result.a, int((ac >> 16) & 255u));
        uint aop = (acmp >> 6) & 3u;
        bool pass = aop == 0u ? (p0 && p1) : aop == 1u ? (p0 || p1) : aop == 2u ? (p0 != p1) : (p0 == p1);
        if (!pass)
            discard;
    }

#ifndef IMGUI_MENU
    float visor_transmission = 1.0;
    uint fog_type = tev_misc_z() & 7u;
    if (fog_type >= 2u) {
        float range = tev.fog.y - tev.fog.x;
        float f = clamp(range != 0.0 ? (v_eye - tev.fog.x) / range : 0.0, 0.0, 1.0);
        if (fog_type == 4u)
            f = 1.0 - exp2(-8.0 * f);
        else if (fog_type == 5u)
            f = 1.0 - exp2(-8.0 * f * f);
        else if (fog_type == 6u)
            f = exp2(-8.0 * (1.0 - f));
        else if (fog_type == 7u)
            f = exp2(-8.0 * (1.0 - f) * (1.0 - f));
        int ifog = int(round(f * 256.0));
        visor_transmission = float(256 - ifog) / 256.0;
        uint fc = tev.misc.w;
        ivec3 fogc = ivec3(int(fc & 255u), int((fc >> 8) & 255u), int((fc >> 16) & 255u));
        result.rgb = (result.rgb * (256 - ifog) + fogc * ifog) >> 8;
    }
#endif
    if (((tev_misc_z() >> 8) & 1u) != 0u)
        result.a = int((tev_misc_z() >> 16) & 255u);
    o_color = vec4(result) / 255.0;
#ifndef IMGUI_MENU
    // Use headroom in the LDR world target so lens details survive and bright
    // texels can feed the existing bloom. Coverage alpha is reserved for the
    // separate emissive mask below; material alpha and visible coverage stay intact.
    // visor_emission is only nonzero when the paint shader sampled a verified
    // lens UV, so no draw-kind gate is needed (and the garage's direct JObj
    // path does not set the ZOID kind).
    // Native materials and visor-only draws bypass the paint atlas.
    if (wet.ground.z > 0.5 && dot(v_nrm_view,v_nrm_view) > 0.0001) {
        vec3 n = normalize(v_nrm_view);
        float hemi = clamp(0.5 + 0.5*dot(n, wet.up_view.xyz), 0.0, 1.0);
        vec3 bounce = wet.sky_fill.rgb * (0.06 + 0.32*hemi);
        if (wet.discharge.w > 0.0) {
            float facing = max(dot(n, normalize(wet.discharge.xyz)), 0.0);
            bounce += vec3(0.48,0.78,1.0)*wet.discharge.w*(0.37*hemi + facing);
        }
        vec3 reflected = bounce * wet.sky_fill.w * (0.21 + sqrt(o_color.rgb));
        float lens = smoothstep(0.0, 0.35, max(visor_emission.r, max(visor_emission.g, visor_emission.b)));
        o_color.rgb += clamp(reflected,0.0,1.0)*visor_transmission*(1.0-lens)*(1.0-o_color.rgb);
    }
    o_color.rgb += visor_emission * visor_transmission * (1.0 - o_color.rgb);
    if (proc_smoke_kind == 3u) {
        // Attenuate stacked additive shells before bloom.
        if (proc_smoke_group == 6u || proc_smoke_group == 7u) {
            // Many expanding wave fronts overlap at the start of the blast.
            o_color.rgb *= vec3(0.075,0.042,0.018);
            o_color.a *= 0.32;
        } else {
            o_color.rgb *= mix(vec3(0.22,0.055,0.018),vec3(0.85,0.52,0.21),heat);
        }
    } else if (proc_smoke_kind == 4u) {
        float ember = max(0.0,o_color.r-o_color.b);
        vec3 soot = vec3(dot(o_color.rgb,vec3(0.3,0.6,0.1))) * vec3(0.88,0.92,1.0);
        o_color.rgb = mix(soot,o_color.rgb,smoothstep(0.0,0.42,ember));
        o_color.rgb *= 0.56+0.86*heat;
        o_color.rgb += vec3(0.65,0.16,0.02)*ember*smoothstep(0.42,0.8,heat);
        o_color.g = min(o_color.g,0.88*o_color.r+0.12*o_color.b);
        if (proc_smoke_group == 0u) {
            // Keep the wide soot layer translucent even in front of the camera.
            o_color.rgb += vec3(0.055,0.059,0.063)*heat;
            o_color.a *= 0.18+0.47*heat;
        } else {
            o_color.a *= 0.52+0.46*heat;
        }
    }
#endif
#ifdef IMGUI_MENU
    o_coverage = vec4(1.0, 0.0, 0.0, o_color.a);
#else
    o_coverage = coverage_out(o_color.a);
    /* The unused coverage alpha stores a fog-attenuated emissive mask. The
       material alpha is deliberately not a factor: an alpha-tested lens can
       end with alpha 0 while still being visible, which used to erase the
       mask. */
    o_coverage.a = clamp(max(max(visor_emission.r, visor_emission.g), visor_emission.b) *
                         visor_transmission, 0.0, 1.0);
#endif
    vec3 original_tev_rgb = o_color.rgb;
#ifndef IMGUI_MENU
    if (v_blended == 0.0 && wet.params.x > 0.0 &&
        (v_kind == 4.0 || (v_kind == 5.0 && dot(v_nrm_view, v_nrm_view) > 0.0))) {
        vec3 world = wet_world_position();
        vec3 n_authored = normalize(v_nrm_view);
        vec3 up_view = normalize(wet.up_view.xyz);
        float up = clamp(dot(n_authored, up_view), 0.0, 1.0);
        float up_weight = v_kind == 4.0 ? smoothstep(0.55, 0.85, up) : 1.0;
        vec3 n = v_kind == 4.0 ? normalize(mix(n_authored, up_view, up_weight)) : n_authored;
        vec3 incident = normalize(v_pos_view);
        // WetSurface stores rows; passing those as GLSL columns constructs R^T.
        mat3 view_to_world = mat3(wet.view[0].xyz, wet.view[1].xyz, wet.view[2].xyz);
        bool env_active = wet.sky_horizon.w > 0.5;
        float puddle = 0.0;
        float dist = length(v_pos_view);
        float puddle_distance_fade = 1.0 - smoothstep(260.0, 400.0, dist);
        float near_effect_fade = 1.0 - smoothstep(40.0, 90.0, dist);
        float w = wet.params.x * (v_kind == 4.0
            ? mix(0.45, 1.0, up_weight)
            : 0.35);
        if (v_kind == 4.0) {
            vec2 xz = wet_ground_coords(world.xz);
            vec3 damp_ground = o_color.rgb * mix(1.0, 0.62, w);
            float lum = dot(damp_ground, vec3(0.299, 0.587, 0.114));
            damp_ground = mix(vec3(lum), damp_ground, 1.0 + 0.15 * w);
            vec3 film_color = damp_ground;
            if (up_weight > 0.0)
                film_color = mix(damp_ground, stage_wet_film(o_color.rgb, xz, n, incident,
                                 view_to_world, wet.params.x, near_effect_fade), up_weight);
            o_color.rgb = film_color;
            if (wet.params.x > 0.3) {
                puddle = stage_puddle_mask(xz, puddle_distance_fade, up_weight);
                vec3 ripple = vec3(0.0);
                if (wet.params.z > 0.0) {
                    ripple += ripple_layer(xz, wet.params.y, 0.0) * puddle * near_effect_fade;
                    ripple += ripple_layer(xz, wet.params.y + 0.31, 0.73) * puddle * near_effect_fade;
                }
                vec3 ripple_view = vec3(wet.view[0].x * ripple.x - wet.view[0].z * ripple.y,
                                        wet.view[1].x * ripple.x - wet.view[1].z * ripple.y,
                                        wet.view[2].x * ripple.x - wet.view[2].z * ripple.y);
                vec3 reflected_n = normalize(n + ripple_view);
                float facing = clamp(dot(reflected_n, -incident), 0.0, 1.0);
                float reflection_fade = mix(1.0, 0.55, smoothstep(60.0, 250.0, dist));
                float fresnel = min(mix(0.25, 0.9, pow(1.0 - facing, 5.0)), 0.6) * reflection_fade;
                vec3 sky = mix(wet.sky_color.rgb, wet.sky_horizon.rgb, 1.0 - facing);
                if (env_active && puddle > 0.0) {
                    vec3 refl_view = reflect(incident, reflected_n);
                    sky = textureLod(u_env_cube, view_to_world * refl_view, 0.0).rgb;
                    fresnel = min(mix(0.32, 0.92, pow(1.0 - facing, 5.0)), 0.78) * reflection_fade;
                }
                vec3 puddle_color = mix(damp_ground * 0.35, sky, fresnel);
                puddle_color += sky * ripple.z * reflection_fade * (env_active ? 0.4 : 1.0);
                if (!env_active) {
                    float grazing = pow(1.0 - max(dot(n, -incident), 0.0), 5.0);
                    puddle_color += wet.sky_color.rgb * (min(grazing * 0.55, 0.30) * w);
                }
                o_color.rgb = mix(o_color.rgb, puddle_color, puddle);
            }
        }
        if (wet.params.z > 0.01) {
                float facing_up = smoothstep(0.3, 0.8, dot(n, normalize(wet.up_view.xyz)));
                if (facing_up > 0.0 && near_effect_fade > 0.0) {
                    vec2 splash_xz = v_kind == 4.0 ? wet_ground_coords(world.xz) : world.xz;
                    float cell_size = v_kind == 5.0 ? 0.35 : 0.6;
                    vec2 cell = floor(splash_xz / cell_size);
                    float seed = hash21(cell + 73.1);
                    float period = mix(0.5, 1.5, hash21(cell + 18.7));
                    float phase = mod(wet.params.y + hash21(cell + 41.9) * period, period);
                    float active_probability = wet.params.z * (v_kind == 5.0 ? 0.72 : 0.28);
                    if (seed < active_probability && phase < 0.12) {
                        vec2 center = (cell + vec2(hash21(cell + 5.3), hash21(cell + 9.7))) * cell_size;
                        float radius = cell_size * 0.20;
                        float d = length(splash_xz - center);
                        float crown = (1.0 - smoothstep(radius * 0.65, radius, d)) *
                                      (1.0 - phase / 0.12) * near_effect_fade;
                        if (v_kind == 4.0)
                            crown *= wet.ground.y > 0.5 ? 1.0 - puddle :
                                     1.0 - smoothstep(0.48, 0.64, puddle_fbm(world.xz * 0.22));
                        o_color.rgb = mix(o_color.rgb, mix(wet.sky_color.rgb, vec3(1.0), 0.5),
                                          crown * wet.params.z * facing_up * (v_kind == 5.0 ? 0.72 : 0.34));
                    }
                }
        }
        if (v_kind == 5.0) {
            float fresnel = pow(1.0 - max(dot(n, -incident), 0.0), 5.0);
            vec3 sheen = wet.sky_color.rgb;
            if (env_active && fresnel > 0.005)
                sheen = mix(sheen, textureLod(u_env_cube, view_to_world * reflect(incident, n), 0.0).rgb, 0.5);
            o_color.rgb += sheen * (min(fresnel * 0.55, 0.30) * w);
        }
    }
    if (wet.params.w > 0.0 && v_blended == 0.0) {
        int mode = int(wet.params.w + 0.5);
        bool has_position = wet.up_view.w > 0.5;
        bool has_normal = wet.up_view.w > 0.5 && v_flags == 0 && dot(v_nrm_view, v_nrm_view) > 0.0;
        vec3 n = has_normal ? normalize(v_nrm_view) : vec3(0.0);
        if (mode == 1) {
            vec3 world = wet_world_position();
            o_color.rgb = has_position ? vec3(fract(world.x * 0.05), fract(world.z * 0.05),
                                               fract(world.y * 0.05)) : vec3(1.0, 0.0, 1.0);
        } else if (mode == 2) {
            vec3 base = v_kind == 4.0 ? (has_normal ? vec3(0.0, 1.0, 0.0) : vec3(1.0, 0.0, 0.0))
                      : v_kind == 5.0 ? vec3(0.0, 0.0, 1.0) : vec3(0.5);
            o_color.rgb = base * (has_normal ? 0.5 + 0.5 * dot(n, normalize(wet.up_view.xyz)) : 1.0);
        } else if (mode == 3) {
            o_color.rgb = has_normal ? n * 0.5 + 0.5 : vec3(1.0, 0.0, 1.0);
        } else if (mode == 4 && v_kind == 4.0 && wet.params.x > 0.0 &&
                   v_blended == 0.0) {
            float up_weight = smoothstep(0.55, 0.85,
                clamp(dot(normalize(v_nrm_view), normalize(wet.up_view.xyz)), 0.0, 1.0));
            o_color.rgb = vec3(up_weight);
        } else if (mode == 5 && v_kind == 4.0 && wet.params.x > 0.0) {
            vec3 world = wet_world_position();
            float up = clamp(dot(normalize(v_nrm_view), normalize(wet.up_view.xyz)), 0.0, 1.0);
            float up_weight = smoothstep(0.55, 0.85, up);
            float distance_fade = 1.0 - smoothstep(260.0, 400.0, length(v_pos_view));
            float w = smoothstep(0.0, 0.50, wet.params.x) * up_weight;
            float puddle = stage_puddle_mask(wet_ground_coords(world.xz), distance_fade, up_weight);
            /* R reports darkening weight; G/B show the exact grayscale puddle mask. */
            o_color.rgb = vec3(w, puddle, puddle);
        } else if (mode == 6 && v_kind == 4.0) {
            o_color.rgb = abs(o_color.rgb - original_tev_rgb) * 4.0;
        } else if (mode == 7 && v_kind == 5.0) {
            vec3 cell = fract(v_paint_coord * 0.08);
            float stripe = step(0.5, fract((v_paint_coord.x + v_paint_coord.z) * 0.08));
            float checker = mod(floor(v_paint_coord.x * 0.08) +
                                floor(v_paint_coord.y * 0.08) +
                                floor(v_paint_coord.z * 0.08), 2.0);
            vec3 pattern = mix(vec3(checker), cell, 0.5 + 0.5 * stripe);
            o_color.rgb = mix(o_color.rgb, pattern, 0.5);
        }
    }
#endif
#ifndef IMGUI_MENU
    vec2 cur_ndc = v_cur_clip.xy / v_cur_clip.w;
    vec2 prev_ndc = v_prev_clip.xy / v_prev_clip.w;
    vec2 cur_uv = vec2(cur_ndc.x * 0.5 + 0.5, 0.5 - cur_ndc.y * 0.5);
    vec2 prev_uv = vec2(prev_ndc.x * 0.5 + 0.5, 0.5 - prev_ndc.y * 0.5);
    o_velocity = v_write_velocity != 0.0 && any(notEqual(v_cur_clip, v_prev_clip))
        ? cur_uv - prev_uv : vec2(0.0);
    // Half-res particle run (gfx.c DebugTint flags[3]): the second attachment
    // takes the particle fog depth in place of the velocity output, since this
    // run has no velocity target. Same premultiplied pair the coverage target
    // gets from the alpha-weighted blend in a full-resolution draw.
    if (debug_tint.tint.w != 0u)
        o_velocity = vec2(o_color.a, o_color.a * coverage_out(o_color.a).g);
#else
    o_velocity = vec2(0.0);
    // Match native DETAIL and SETTING panel chrome to the ImGui HUD.
    vec3 ink = o_color.rgb;
    if (raster.z != 0u && ink.b > ink.r + 0.30 && ink.g > ink.r + 0.10 &&
        ink.b > ink.g + (raster.z == 1u ? 0.10 : -0.06)) {
        float brightness = smoothstep(0.15, 0.85, ink.b);
        if (raster.z == 1u)
            o_color.rgb = mix(vec3(0.27, 0.12, 0.02), vec3(1.0, 0.60, 0.04), brightness);
        else if (raster.z == 2u)
            o_color.rgb = mix(vec3(3, 124, 86), vec3(7, 249, 173), brightness) / 255.0;
        else
            o_color.rgb = mix(vec3(0.02, 0.22, 0.31), vec3(0.21, 0.78, 0.94), brightness);
    }
#endif
#ifndef IMGUI_MENU
    // Additive emissive particle gain, passed in DebugTint flags[1] as float
    // bits: brightens explosions, fire and sparks so they feed the bloom
    // prefilter. Alpha is left untouched.
    float emissive_gain = uintBitsToFloat(debug_tint.tint.y);
    if (emissive_gain > 0.0)
        o_color.rgb *= emissive_gain;
    // Alpha-blended smoke takes the scene light hue (audit V7); same return
    // point as the gain, and no-op unless gfx.c set the valid flag for this
    // batch.
    o_color.rgb = smoke_light_tint(o_color.rgb);
    if (debug_tint.tint.x != 0u)
        o_color.rgb = mix(o_color.rgb, debug_tint.tint.x == 2u ? vec3(0.0, 1.0, 1.0) : vec3(1.0, 0.0, 1.0), 0.5);
    o_effects = effect_color(o_color);
    // Reuse the effects buffer so GTAO only attenuates the receiver.
    vec3 sparkLight = skid_light(o_color.rgb);
    o_color.rgb += sparkLight;
    o_effects.rgb += sparkLight;
#endif
}
