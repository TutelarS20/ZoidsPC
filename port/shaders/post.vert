#version 450
layout(std140, set = 1, binding = 0) uniform PostVertex {
    vec4 src_rect;
} post;
layout(location = 0) out vec2 v_uv;
void main()
{
    vec2 p = vec2(float((gl_VertexIndex << 1) & 2), float(gl_VertexIndex & 2));
    gl_Position = vec4(p.x * 2.0 - 1.0, 1.0 - p.y * 2.0, 0.0, 1.0);
    v_uv = post.src_rect.xy + p * post.src_rect.zw;
}
