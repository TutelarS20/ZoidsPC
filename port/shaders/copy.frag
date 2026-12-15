#version 450
// EFB-to-texture copy: the EFB color converted as the copy format stores it, then written the
// way the texture unit reads that format back (I and IA formats as gray, quantized to their
// bits), so sampling the result is sampling what the game's texture would hold.
layout(location = 0) in vec2 v_uv;

layout(set = 2, binding = 0) uniform sampler2D u_efb;

layout(std140, set = 3, binding = 0) uniform Copy {
    uvec4 mode; // x: GXTexFmt of the copy; y: debug HD shadow PCF radius * 100
#ifdef ENABLE_DEBUG_MENU
    vec4 rect;  // exact EFB UV bounds (u0, v0, u1, v1) of the copied region
#endif
} copy;

layout(location = 0) out vec4 o_color;

// keep the top bits of an 8-bit value and expand them back to 8 bits, as the texture unit does
float q(float v, int bits)
{
    int i = int(round(clamp(v, 0.0, 1.0) * 255.0)) >> (8 - bits);
    int e = i << (8 - bits);
    for (int s = bits; s < 8; s += bits)
        e |= (i << (8 - bits)) >> s;
    return float(e & 255) / 255.0;
}

void main()
{
    // Final black overlay for headless title-scene presentation.
    if (copy.mode.x == 0x100u) {
        o_color = vec4(0.0, 0.0, 0.0, float(copy.mode.y) / 65535.0);
        return;
    }
    vec4 c = texture(u_efb, v_uv);
    // intensity copies go through the hardware's RGB to Y conversion (BT.601, 16..235)
    float y = (66.0 * c.r + 129.0 * c.g + 25.0 * c.b) / 256.0 + 16.0 / 255.0;
    switch (copy.mode.x) {
    case 0x00u: o_color = vec4(q(y, 4)); break;                         // I4
    case 0x01u: o_color = vec4(q(y, 8)); break;                         // I8
    case 0x02u: o_color = vec4(vec3(q(y, 4)), q(c.a, 4)); break;        // IA4
    case 0x03u: o_color = vec4(vec3(y), c.a); break;                    // IA8
    case 0x04u: o_color = vec4(q(c.r, 5), q(c.g, 6), q(c.b, 5), 1.0); break; // RGB565
    case 0x05u:                                                         // RGB5A3
        o_color = c.a >= 1.0 ? vec4(q(c.r, 5), q(c.g, 5), q(c.b, 5), 1.0)
                             : vec4(q(c.r, 4), q(c.g, 4), q(c.b, 4), q(c.a, 3));
        break;
    case 0x20u:
#ifdef ENABLE_DEBUG_MENU
        if (copy.mode.y != 0u) {
            // HD Soft Shadow Map pass: smooth 8-bit 9-tap Poisson PCF blur (replaces blocky 4-bit R4)
            vec2 texel = 1.0 / vec2(textureSize(u_efb, 0));
            float rad = float(copy.mode.y) * 0.01;
            vec2 span = max(copy.rect.zw - copy.rect.xy, texel * 4.0);
            vec2 local_uv = (v_uv - copy.rect.xy) / span;
            // Clamp taps strictly inside the copied shadow rect (critical in 16:9 where rect.x > 0)
            vec2 uv_min = copy.rect.xy + texel * 2.0;
            vec2 uv_max = max(uv_min, copy.rect.zw - texel * 2.0);
            const vec2 taps[8] = vec2[8](
                vec2(-0.707, -0.707), vec2( 0.707, -0.707),
                vec2(-0.707,  0.707), vec2( 0.707,  0.707),
                vec2(-1.000,  0.000), vec2( 1.000,  0.000),
                vec2( 0.000, -1.000), vec2( 0.000,  1.000)
            );
            float acc = texture(u_efb, clamp(v_uv, uv_min, uv_max)).r * 0.28;
            for (int i = 0; i < 8; i++) {
                vec2 suv = clamp(v_uv + taps[i] * texel * rad, uv_min, uv_max);
                acc += texture(u_efb, suv).r * 0.09;
            }
            // Fade outer border smoothly to pure white (1.0) so GX_CLAMP never smears an edge across the map
            float edge_d = min(min(local_uv.x, 1.0 - local_uv.x), min(local_uv.y, 1.0 - local_uv.y));
            float border_fade = smoothstep(0.005, 0.04, edge_d);
            acc = mix(1.0, acc, border_fade);
            o_color = vec4(acc);
            break;
        }
#endif
        o_color = vec4(q(c.r, 4));
        break; // R4 (read as I4)
    case 0x22u: o_color = vec4(vec3(q(c.r, 4)), q(c.a, 4)); break;      // RA4 (IA4)
    case 0x23u: o_color = vec4(vec3(c.r), c.a); break;                  // RA8 (IA8)
    case 0x27u: o_color = vec4(c.a); break;                             // A8
    case 0x28u: o_color = vec4(c.r); break;                             // R8
    case 0x29u: o_color = vec4(c.g); break;                             // G8
    case 0x2Au: o_color = vec4(c.b); break;                             // B8
    case 0x2Bu: o_color = vec4(vec3(c.g), c.r); break;                  // RG8 (IA8: R in alpha)
    case 0x2Cu: o_color = vec4(vec3(c.b), c.g); break;                  // GB8 (IA8: G in alpha)
    case 0x30u: {                                                       // motion vector debug view
        vec2 v = texture(u_efb, v_uv).xy * vec2(textureSize(u_efb, 0));
        float m = clamp(length(v) * 0.5, 0.0, 1.0);                     // 2 internal pixels -> full
        vec2 d = v / max(length(v), 1e-5);
        o_color = vec4((0.5 + 0.5 * d) * m, m, 1.0);
        break;
    }
    default: o_color = c; break;                                        // RGBA8, YUVA8
    }
}
