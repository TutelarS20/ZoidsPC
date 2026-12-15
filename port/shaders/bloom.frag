#version 450
/*
 * Dual-Kawase bloom (Marius Bjorge, "Bandwidth-efficient rendering",
 * SIGGRAPH 2015). Four modes share this shader; gfx.c selects one per pass
 * through texel.w:
 *   0 prefilter  post target -> level 0 (soft knee + Karis average)
 *   1 down       level i -> level i+1, 5 bilinear taps of the Dual-Kawase pair
 *   2 up         level i+1 -> level i, 8-tap tent, added by blending
 *   3 composite  level 0 -> post target, scaled, added by blending
 *
 * The scene is LDR (RGBA8 UNORM), so brightness and thresholds are 0..1.
 */
layout(set = 2, binding = 0) uniform sampler2D u_src;
layout(set = 2, binding = 1) uniform sampler2D u_emissive_mask;
layout(set = 2, binding = 2) uniform sampler2D u_glare;
layout(std140, set = 3, binding = 0) uniform Bloom {
    vec4 texel;  /* 1/src_w, 1/src_h, scene prefilter gain, mode */
    vec4 knee;   /* threshold, threshold - knee, 2*knee, 0.25/(knee+1e-5) */
    vec4 params; /* relative emissive gain, composite gain, glare gain, source-to-coverage Y scale */
} bloom;
layout(location = 0) in vec2 v_uv;
layout(location = 0) out vec4 o_color;

float luma(vec3 c) {
    return dot(c, vec3(0.2126, 0.7152, 0.0722));
}

/* Unity/Karis soft knee on the brightest channel: b below the knee does
   nothing, b above the threshold passes whole, and the quadratic segment
   between them keeps the curve smooth so it does not pop. */
vec3 soft_knee(vec3 c) {
    float b = max(max(c.r, c.g), c.b);
    float soft = clamp(b - bloom.knee.y, 0.0, bloom.knee.z);
    soft = soft * soft * bloom.knee.w;
    float contribution = max(soft, b - bloom.knee.x) / max(b, 1e-5);
    return c * contribution;
}

void main() {
    vec2 uv = v_uv;
    int mode = int(bloom.texel.w + 0.5);

    if (mode == 0) {
        /* Four bilinear taps at +-0.5 source texel cover the 2x2 source box
           of one dest texel. The Karis weight 1/(1+luma) keeps one very
           bright pixel from dominating its neighbours (and flickering). */
        vec2 h = bloom.texel.xy * 0.5;
        vec3 sum = vec3(0.0);
        float total = 0.0;
        for (int i = 0; i < 4; ++i) {
            vec2 o = vec2(i == 1 || i == 3 ? h.x : -h.x,
                          i >= 2 ? h.y : -h.y);
            vec3 tap = texture(u_src, uv + o).rgb;
            float w = 1.0 / (1.0 + luma(tap));
            sum += soft_knee(tap) * w;
            total += w;
        }
        vec3 result = sum / max(total, 1e-5) * bloom.texel.z;
        if (bloom.params.x > 0.0) {
            /* Find the strongest coverage sample so a distant lens survives
               downsampling. The winning tap also supplies the halo colour. */
            vec2 coverage_scale = vec2(1.0, bloom.params.w);
            vec2 mask_uv = uv * coverage_scale;
            vec2 mt = 1.0 / vec2(textureSize(u_emissive_mask, 0));
            const vec2 neighbours[4] = vec2[4](vec2(1, 0), vec2(-1, 0), vec2(0, 1), vec2(0, -1));
            vec2 best_offset = vec2(0.0);
            float mask = texture(u_emissive_mask, mask_uv).a;
            for (int i = 0; i < 4; ++i) {
                vec2 offset = neighbours[i] * mt;
                float tap = texture(u_emissive_mask, mask_uv + offset).a;
                if (tap > mask) {
                    mask = tap;
                    best_offset = offset;
                }
            }
            if (mask > 0.0) {
                vec3 glow_src = texture(u_src, uv + best_offset / coverage_scale).rgb;
                /* Keep dark emitters legible while preserving their channel ratios. */
                float peak = max(glow_src.r, max(glow_src.g, glow_src.b));
                glow_src *= max(1.0, 0.35 / max(peak, 1e-5));
                result += glow_src * mask * bloom.params.x;
            }
        }
        o_color = vec4(result, 1.0);
        return;
    }

    if (mode == 1) {
        vec2 hp = bloom.texel.xy * 0.5;
        vec3 sum = texture(u_src, uv).rgb * 4.0;
        sum += texture(u_src, uv - hp).rgb;
        sum += texture(u_src, uv + hp).rgb;
        sum += texture(u_src, uv + vec2(hp.x, -hp.y)).rgb;
        sum += texture(u_src, uv - vec2(hp.x, -hp.y)).rgb;
        o_color = vec4(sum / 8.0, 1.0);
        return;
    }

    if (mode == 2) {
        vec2 hp = bloom.texel.xy * 0.5;
        vec2 hp2 = hp * 2.0;
        vec3 sum = texture(u_src, uv + vec2(hp2.x, 0.0)).rgb;
        sum += texture(u_src, uv + vec2(-hp2.x, 0.0)).rgb;
        sum += texture(u_src, uv + vec2(0.0, hp2.y)).rgb;
        sum += texture(u_src, uv + vec2(0.0, -hp2.y)).rgb;
        sum += texture(u_src, uv + vec2(hp.x, hp.y)).rgb * 2.0;
        sum += texture(u_src, uv + vec2(-hp.x, hp.y)).rgb * 2.0;
        sum += texture(u_src, uv + vec2(hp.x, -hp.y)).rgb * 2.0;
        sum += texture(u_src, uv + vec2(-hp.x, -hp.y)).rgb * 2.0;
        o_color = vec4(sum / 12.0, 1.0);
        return;
    }

    /* Composite: added onto the post target (rgb only), never re-read here.
       Light glare has its own gain so it stays independent of scene bloom. */
    vec3 color = texture(u_src, uv).rgb * bloom.params.y;
    if (bloom.params.z > 0.0)
        color += texture(u_glare, uv).rgb * bloom.params.z;
    o_color = vec4(color, 0.0);
}
