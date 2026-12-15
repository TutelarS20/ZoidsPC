#version 450
// Fast approximate AA. Work in display-encoded color and skip flat areas.
layout(location = 0) in vec2 v_uv;
layout(set = 2, binding = 0) uniform sampler2D scene;
layout(std140, set = 3, binding = 0) uniform Limits { vec4 bounds; };
layout(location = 0) out vec4 color;

vec4 sample_scene(vec2 uv)
{
    return textureLod(scene, clamp(uv, bounds.xy, bounds.zw), 0.0);
}

float luma(vec3 rgb)
{
    return dot(rgb, vec3(0.299, 0.587, 0.114));
}

void main()
{
    vec2 pixel = 1.0 / vec2(textureSize(scene, 0));
    vec4 center = sample_scene(v_uv);
    float m = luma(center.rgb);
    float nw = luma(sample_scene(v_uv - pixel).rgb);
    float ne = luma(sample_scene(v_uv + vec2(pixel.x, -pixel.y)).rgb);
    float sw = luma(sample_scene(v_uv + vec2(-pixel.x, pixel.y)).rgb);
    float se = luma(sample_scene(v_uv + pixel).rgb);
    float lo = min(m, min(min(nw, ne), min(sw, se)));
    float hi = max(m, max(max(nw, ne), max(sw, se)));
    if (hi - lo < max(0.03125, hi * 0.125)) {
        color = center;
        return;
    }

    // Trace along the edge. Reject wide taps that cross into another surface.
    vec2 edge = vec2(sw + se - nw - ne, nw + sw - ne - se);
    float bias = max((nw + ne + sw + se) / 32.0, 1.0 / 128.0);
    edge = pixel * clamp(edge / (min(abs(edge.x), abs(edge.y)) + bias), -8.0, 8.0);
    vec3 inner = 0.5 * (sample_scene(v_uv - edge / 6.0).rgb + sample_scene(v_uv + edge / 6.0).rgb);
    vec3 wide = inner * 0.5 + 0.25 * (sample_scene(v_uv - edge * 0.5).rgb +
                                     sample_scene(v_uv + edge * 0.5).rgb);
    float y = luma(wide);
    color = vec4(y < lo || y > hi ? inner : wide, center.a);
}
