#version 450
// Procedural sky fullscreen triangle (GLSL 450 -> Vulkan SPIR-V).
// Portable to native Vulkan with zero vertex buffers (draw 3 vertices).
layout(location = 0) out vec2 v_ndc;

void main()
{
    vec2 p = vec2(float((gl_VertexIndex << 1) & 2), float(gl_VertexIndex & 2)); // (0,0) (2,0) (0,2)
    vec2 ndc = vec2(p.x * 2.0 - 1.0, 1.0 - p.y * 2.0); // x: -1..+1 (L..R), y: +1..-1 (T..B)
    gl_Position = vec4(ndc, 0.999999, 1.0);
    v_ndc = ndc;
}
