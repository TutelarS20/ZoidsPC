#version 450
// Composite the premultiplied half-resolution particle target into the full-resolution EFB.
// Four half texels are weighted by bilinear coverage and by how closely their depth matches
// the full-resolution depth at this pixel, so particles behind geometry stay hidden.
layout(set = 2, binding = 0) uniform sampler2D u_half_color;
layout(set = 2, binding = 1) uniform sampler2D u_full_depth;
layout(set = 2, binding = 2) uniform sampler2D u_half_depth;
// Particle fog depth of the half-res surface (geom.frag writes it into the
// velocity output of that run): R = summed coverage alpha, G = summed
// alpha * log-coded view distance, so G/R is the alpha-weighted mean distance.
// Folded into o_coverage so post.frag can fog half-resolution particles at
// their own distance, exactly like full-resolution ones.
layout(set = 2, binding = 3) uniform sampler2D u_half_coverage;

layout(location = 0) out vec4 o_color;
layout(location = 1) out vec4 o_velocity;
layout(location = 2) out vec4 o_coverage;
layout(location = 3) out vec4 o_effects;

void main()
{
    ivec2 full_size = textureSize(u_full_depth, 0);
    ivec2 half_size = textureSize(u_half_depth, 0);
    ivec2 full = clamp(ivec2(gl_FragCoord.xy), ivec2(0), max(full_size - 1, ivec2(0)));
    float full_depth = texelFetch(u_full_depth, full, 0).r;

    vec2 grid = (vec2(gl_FragCoord.xy) / vec2(full_size)) * vec2(half_size) - 0.5;
    ivec2 base = ivec2(floor(grid));
    vec2 blend = fract(grid);

    vec4 color = vec4(0.0);
    /* rg = coverage alpha, alpha * depth code of the same four taps. */
    vec2 fog_weight = vec2(0.0);
    float weight_sum = 0.0;
    for (int i = 0; i < 4; ++i) {
        ivec2 offset = ivec2(i & 1, i >> 1);
        float bilinear = (offset.x == 0 ? 1.0 - blend.x : blend.x) *
                         (offset.y == 0 ? 1.0 - blend.y : blend.y);
        if (bilinear <= 0.0)
            continue;
        ivec2 tap = clamp(base + offset, ivec2(0), max(half_size - 1, ivec2(0)));
        float half_depth = texelFetch(u_half_depth, tap, 0).r;
        float weight = bilinear / (0.00001 + abs(full_depth - half_depth));
        color += texelFetch(u_half_color, tap, 0) * weight;
        fog_weight += texelFetch(u_half_coverage, tap, 0).rg * weight;
        weight_sum += weight;
    }

    vec4 result = weight_sum > 0.0 ? color / weight_sum : vec4(0.0);
    float alpha = weight_sum > 0.0 ? fog_weight.x / weight_sum : 0.0;
    float code = alpha > 1e-6 ? clamp(fog_weight.y / fog_weight.x, 0.0, 1.0) : 0.0;
    o_color = result;
    o_effects = result;
    o_velocity = vec4(0.0);
    /* The coverage target blends with ONE / ONE_MINUS_SRC_ALPHA here, so the
       outputs are premultiplied by the particle opacity: G stays alpha-weighted
       like geom.frag's blend, and B keeps the existing coverage accumulation. */
    o_coverage = vec4(result.a, result.a * code, result.a, result.a);
}
