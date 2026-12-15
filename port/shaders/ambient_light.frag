#version 450
// Broad, brightness-adaptive optical diffusion. The engine composites on
// world color before HUD and reconstruction.
layout(set = 2, binding = 0) uniform sampler2D u_source;
layout(std140, set = 3, binding = 0) uniform AmbientLight {
    vec4 params; // source texel size, last visible Y, mode
    vec4 effect; // strength
} ambient;
layout(location = 0) in vec2 v_uv;
layout(location = 0) out vec4 o_color;

float luminance(vec3 c) {
    return dot(c, vec3(0.2126, 0.7152, 0.0722));
}

void main() {
    vec2 texel = ambient.params.xy;
    if (ambient.params.w < 0.5) {
        vec4 sum = vec4(0.0);
        for (int y = -1; y <= 1; ++y) {
            for (int x = -1; x <= 1; ++x) {
                vec2 uv = clamp(v_uv + vec2(x, y) * texel * 5.0, texel * 0.5,
                                vec2(1.0 - texel.x * 0.5, ambient.params.z));
                vec3 color = texture(u_source, uv).rgb;
                float luma = luminance(color);
                float hot = smoothstep(0.35, 0.92, max(luma, max(max(color.r, color.g), color.b) * 0.77));
                float tap_weight = float((2 - abs(x)) * (2 - abs(y)));
                sum += vec4(color * hot, luma) * tap_weight;
            }
        }
        o_color = sum * (1.0 / 16.0);
    } else if (ambient.params.w < 1.5) {
        vec4 sum = texture(u_source, v_uv) * 4.0;
        for (int y = -1; y <= 1; y += 2)
            for (int x = -1; x <= 1; x += 2)
                sum += texture(u_source, v_uv + vec2(x, y) * texel * 2.5);
        sum += texture(u_source, v_uv + vec2(texel.x * 4.5, 0.0));
        sum += texture(u_source, v_uv - vec2(texel.x * 4.5, 0.0));
        sum += texture(u_source, v_uv + vec2(0.0, texel.y * 4.5));
        sum += texture(u_source, v_uv - vec2(0.0, texel.y * 4.5));
        o_color = sum * (1.0 / 12.0);
    } else {
        vec4 diffuse = texture(u_source, v_uv);
        float exposure = mix(1.0, 0.35, smoothstep(0.20, 0.80, diffuse.a));
        o_color = vec4(min(diffuse.rgb * exposure * ambient.effect.x * 0.55, vec3(0.24)), 0.0);
    }
}
