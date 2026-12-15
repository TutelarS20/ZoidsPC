#version 450
// geometry pass: vertices arrive in clip space (port/game/gx_geom.c) with the lighting
// channels already lit and the texture coordinates already generated (s, t, q)
layout(location = 0) in vec4 a_pos;
layout(location = 1) in vec3 a_nrm;
layout(location = 2) in float a_flags;
layout(location = 3) in vec4 a_col0;
layout(location = 4) in vec4 a_col1;
layout(location = 5) in float a_eye;
layout(location = 6) in vec3 a_tc0;
layout(location = 7) in vec3 a_tc1;
layout(location = 8) in vec3 a_tc2;
layout(location = 9) in vec3 a_tc3;
layout(location = 10) in vec3 a_tc4;
layout(location = 11) in vec3 a_tc5;
layout(location = 12) in vec3 a_tc6;
layout(location = 13) in vec3 a_tc7;
layout(location = 14) in vec4 a_prev; // the same vertex in the previous frame (port/src/gfx.c)
layout(location = 15) in vec3 a_paint_coord;

// x: where the picture falls between the previous frame (0) and this one (1)
layout(set = 1, binding = 0) uniform Interp { vec4 u_interp; };

layout(location = 0) out vec4 v_col0;
layout(location = 1) out vec4 v_col1;
layout(location = 2) out vec3 v_tc[8];
layout(location = 10) out float v_eye;
layout(location = 11) flat out int v_flags;
layout(location = 12) out vec4 v_cur_clip;
layout(location = 13) out vec4 v_prev_clip;
layout(location = 14) flat out float v_write_velocity;
layout(location = 15) out vec3 v_pos_view;
layout(location = 16) out vec3 v_nrm_view;
layout(location = 17) flat out float v_kind;
layout(location = 18) flat out float v_blended;
layout(location = 19) out vec3 v_paint_coord;
layout(location = 20) out vec4 v_light;
layout(location = 21) out float v_light_ndl;

void main()
{
    gl_Position = mix(a_prev, a_pos, u_interp.x);
    v_cur_clip = a_pos;
    v_prev_clip = a_prev;
    v_write_velocity = u_interp.y;
    v_kind = u_interp.z;
    v_blended = u_interp.w;
    v_paint_coord = a_paint_coord;
    v_pos_view = vec3(0.0);
    v_nrm_view = vec3(0.0, 1.0, 0.0);
    v_light = vec4(0.0, 0.0, 0.0, -1.0);
    v_light_ndl = 0.0;
    gl_PointSize = 1.0; // also used with point-list topology
    v_col0 = a_col0;
    v_col1 = a_col1;
    v_tc[0] = a_tc0;
    v_tc[1] = a_tc1;
    v_tc[2] = a_tc2;
    v_tc[3] = a_tc3;
    v_tc[4] = a_tc4;
    v_tc[5] = a_tc5;
    v_tc[6] = a_tc6;
    v_tc[7] = a_tc7;
    v_eye = a_eye;
    v_flags = int(a_flags + 0.5);
}
