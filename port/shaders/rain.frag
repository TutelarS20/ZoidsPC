#version 450
#extension GL_GOOGLE_include_directive : require
#include "particle_depth.glsl"
layout(location = 0) in vec2 v_uv;
layout(location = 1) in vec4 v_color;
layout(location = 2) flat in float v_shape;
layout(location = 0) out vec4 out_color;
void main() {
    if (behindWorld()) discard;
    if (v_shape > 1.5) {
        float d = length(v_uv);
        float alpha = v_color.a * (1.0 - smoothstep(0.35, 1.0, d));
        if (alpha < 0.002) discard;
        out_color = vec4(v_color.rgb * alpha, alpha);
        return;
    }
    if (v_shape > 0.5) {
        float d = length(v_uv);
        float ring = (1.0 - smoothstep(0.12, 0.30, abs(d - 0.58))) *
                     (1.0 - smoothstep(0.82, 1.0, d));
        float alpha = v_color.a * ring;
        if (alpha < 0.002) discard;
        out_color = vec4(v_color.rgb * alpha, alpha);
        return;
    }
    float across = 1.0 - smoothstep(0.55, 1.0, abs(v_uv.y));
    float along = mix(0.18, 1.0, v_uv.x);
    float alpha = v_color.a * across * along;
    if (alpha < 0.002) discard;
    // Alpha zero preserves the background with premultiplied blending.
    out_color = vec4(v_color.rgb * alpha, 0.0);
}
