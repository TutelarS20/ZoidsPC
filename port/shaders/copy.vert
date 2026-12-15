#version 450
// EFB-to-texture copy (port/src/gfx.c): one triangle covering the target; v_uv runs over the
// copied region of the EFB, (0, 0) at its top left
layout(std140, set = 1, binding = 0) uniform Copy {
    vec4 rect; // u0, v0, u1, v1 in the EFB
} copy;

layout(location = 0) out vec2 v_uv;

void main()
{
    vec2 p = vec2(float((gl_VertexIndex << 1) & 2), float(gl_VertexIndex & 2)); // (0,0) (2,0) (0,2)
    gl_Position = vec4(p.x * 2.0 - 1.0, 1.0 - p.y * 2.0, 0.0, 1.0);
    v_uv = mix(copy.rect.xy, copy.rect.zw, p);
}
