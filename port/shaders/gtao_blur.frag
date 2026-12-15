#version 450

layout(set = 2, binding = 0) uniform sampler2D u_ao;
layout(std140, set = 3, binding = 0) uniform Blur {
    vec4 params; // filter axis (xy), radius (z)
} blur;
layout(location = 0) out vec4 o_color;

void main() {
    ivec2 p = ivec2(gl_FragCoord.xy);
    vec2 center = texelFetch(u_ao, p, 0).rg;
    o_color = vec4(center, 0.0, 1.0);
    if (center.y <= 0.0 || center.y >= 320.0) return;

    const float spatial[4] = float[](1.0, 0.88, 0.60, 0.30);
    ivec2 axis = ivec2(blur.params.xy);
    ivec2 last = textureSize(u_ao, 0) - 1;
    float tolerance = min(blur.params.z * 0.35, max(0.10, center.y * 0.022));
    vec2 left = texelFetch(u_ao, max(p - axis, ivec2(0)), 0).rg;
    vec2 right = texelFetch(u_ao, min(p + axis, last), 0).rg;
    float a = center.y - left.y, b = right.y - center.y;
    // Only compensate for slope when both sides agree. A single depth jump
    // must not steer the kernel onto a different surface.
    float slope = left.y > 0.0 && right.y > 0.0 && a * b > 0.0 &&
                  abs(a - b) < max(tolerance * 0.25, 0.15 * abs(a + b))
                ? clamp((a + b) * 0.5, -tolerance, tolerance) : 0.0;
    float sum = center.x, total = 1.0;
    for (int i = -3; i <= 3; ++i) {
        if (i == 0) continue;
        vec2 tap = i == -1 ? left : i == 1 ? right :
            texelFetch(u_ao, clamp(p + i * axis, ivec2(0), last), 0).rg;
        float dz = tap.y - center.y;
        float delta = abs(dz - float(i) * slope) / tolerance;
        float w = tap.y > 0.0 && abs(dz) < blur.params.z
                ? spatial[abs(i)] * (1.0 - smoothstep(0.0, 1.0, delta)) : 0.0;
        sum += tap.x * w;
        total += w;
    }
    o_color.r = sum / total;
}
