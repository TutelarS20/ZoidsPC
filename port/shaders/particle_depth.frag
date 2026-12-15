#version 450
// Half-resolution particle pass: build a conservative half-size depth target by keeping the
// farthest (maximum) depth of each 2x2 full-resolution block.
layout(set = 2, binding = 0) uniform sampler2D u_depth;

void main()
{
    ivec2 full_size = textureSize(u_depth, 0);
    ivec2 last = max(full_size - 1, ivec2(0));
    ivec2 p = ivec2(gl_FragCoord.xy) * 2;
    float d = 0.0;
    for (int y = 0; y < 2; ++y)
        for (int x = 0; x < 2; ++x)
            d = max(d, texelFetch(u_depth, clamp(p + ivec2(x, y), ivec2(0), last), 0).r);
    gl_FragDepth = d;
}
