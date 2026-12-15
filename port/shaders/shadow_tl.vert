#version 450
layout(location = 0) in vec4 a_pos;
layout(set = 1, binding = 0, std140) uniform Xform {
    vec4 xf_mem[30];  // GX position matrix palette (10 by 3 rows)
    vec4 clip[4];
} x;
void main() {
    int row = int(a_pos.w) * 3;
    vec4 p = vec4(a_pos.xyz, 1.0);
    vec4 v = vec4(dot(x.xf_mem[row], p), dot(x.xf_mem[row + 1], p),
                  dot(x.xf_mem[row + 2], p), 1.0);
    gl_Position = vec4(dot(x.clip[0], v), dot(x.clip[1], v),
                       dot(x.clip[2], v), dot(x.clip[3], v));
}
