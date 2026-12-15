#version 450
layout(location = 0) in vec4 a_pos;
layout(location = 1) in vec4 a_nrm;
layout(location = 2) in uvec2 a_color;
layout(location = 3) in uvec2 a_texmtx;
layout(location = 4) in vec4 a_uv01;
layout(location = 5) in vec4 a_uv23;
layout(location = 6) in vec4 a_uv45;
layout(location = 7) in vec4 a_uv67;

layout(set = 1, binding = 0) uniform Interp { vec4 u_interp; };
layout(set = 1, binding = 1, std140) uniform Xform {
    vec4 xf_mem[64];
    vec4 nrm_mtx[10][3];
    vec4 post_mem[64];
    vec4 clip[4];
    vec4 light[8][6];
    ivec4 channel[4];
    ivec4 chan_count;
    vec4 mat_color[2];
    vec4 amb_color[2];
    ivec4 texgen[8];
    ivec4 used_coords;
    vec4 wide;
} x;
layout(set = 1, binding = 2, std140) uniform PrevXform {
    vec4 xf_mem[64];
    vec4 nrm_mtx[10][3];
    vec4 post_mem[64];
    vec4 clip[4];
    vec4 light[8][6];
    ivec4 channel[4];
    ivec4 chan_count;
    vec4 mat_color[2];
    vec4 amb_color[2];
    ivec4 texgen[8];
    ivec4 used_coords;
    vec4 wide;
} px;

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
layout(location = 20) out vec4 v_light;      // xyz = view-space direction to dominant light, w = ambient luminance (0..1), w < 0 means none
layout(location = 21) out float v_light_ndl; // vertex max(dot(N, L), 0)

float byte_round(float v) { return clamp(floor(v + 0.5), 0.0, 255.0); }
float component(uvec2 c, int ch, int k) {
    return float((c[ch] >> uint(24 - 8 * k)) & 255u);
}
vec2 uv_at(int i) {
    if (i == 0) return a_uv01.xy;
    if (i == 1) return a_uv01.zw;
    if (i == 2) return a_uv23.xy;
    if (i == 3) return a_uv23.zw;
    if (i == 4) return a_uv45.xy;
    if (i == 5) return a_uv45.zw;
    if (i == 6) return a_uv67.xy;
    return a_uv67.zw;
}
int texmtx_at(int i) {
    uint word = i < 4 ? a_texmtx.x : a_texmtx.y;
    int b = int((word >> uint((i & 3) * 8)) & 255u);
    return b == 255 ? -1 : b;
}
void light_sum(int ch, vec3 p, vec3 n, int comp, inout vec4 outv) {
    float len = dot(n, n);
    vec3 nn = len > 0.0 ? n * inversesqrt(len) : vec3(0.0);
    uint packed = uint(x.channel[ch].w);
    uint diff_fn = packed & 255u, attn_fn = (packed >> 8) & 255u;
    uint mask = packed >> 16;
    for (int i = 0; i < 8; ++i) {
        if ((mask & (1u << uint(i))) == 0u) continue;
        vec4 color = x.light[i][0], a = x.light[i][1], k = x.light[i][2];
        vec3 ld = x.light[i][3].xyz - p;
        float d2 = dot(ld, ld), dist = sqrt(d2);
        if (dist > 0.0) ld /= dist;
        float ndl = dot(nn, ld), attn = 1.0;
        if (attn_fn == 0u) {
            float t = ndl >= 0.0 ? dot(nn, x.light[i][4].xyz) : 0.0;
            t = max(t, 0.0);
            float ca = a.x + a.y*t + a.z*t*t;
            float da = k.x + k.y*t + k.z*t*t;
            attn = max(ca, 0.0) / (da != 0.0 ? da : 1e-6);
        } else if (attn_fn == 1u) {
            float t = max(dot(ld, x.light[i][4].xyz), 0.0);
            float ca = a.x + a.y*t + a.z*t*t;
            float da = k.x + k.y*dist + k.z*d2;
            attn = max(ca, 0.0) / (da != 0.0 ? da : 1e-6);
        }
        float diffuse = diff_fn == 0u ? 1.0 : diff_fn == 1u ? ndl : max(ndl, 0.0);
        for (int c = 0; c < comp; ++c)
            outv[c] += attn * diffuse * (comp == 1 ? color.a : color[c]);
    }
}
vec4 light_channel(int c, vec3 p, vec3 n, vec4 ch0) {
    vec4 result = vec4(0.0);
    uint present = uint(a_nrm.w);
    bool has_color = (present & (c == 0 ? 2u : 4u)) != 0u;
    if (c >= x.chan_count.x) {
        for (int k = 0; k < 4; ++k)
            result[k] = has_color ? component(a_color, c, k) : (c != 0 ? ch0[k] : 255.0);
        return result;
    }
    for (int part = 0; part < 2; ++part) {
        ivec4 ch = x.channel[c + part * 2];
        int first = part != 0 ? 3 : 0, last = part != 0 ? 4 : 3;
        vec4 matv = x.mat_color[c], amb = x.amb_color[c];
        for (int k = first; k < last; ++k) {
            float vtx = has_color ? component(a_color, c, k) : 0.0;
            if (ch.z == 1 && has_color) matv[k] = vtx;
            if (ch.y == 1 && has_color) amb[k] = vtx;
        }
        if (ch.x == 0) {
            for (int k = first; k < last; ++k) result[k] = byte_round(matv[k]);
            continue;
        }
        vec4 sum = vec4(0.0);
        if ((uint(ch.w) >> 16) != 0u) light_sum(c + part * 2, p, n, part != 0 ? 1 : 3, sum);
        for (int k = first; k < last; ++k)
            result[k] = byte_round(matv[k] * clamp(amb[k] / 255.0 + sum[k], 0.0, 1.0));
    }
    return result;
}
vec3 gen_texcoord(int coord, vec4 color, vec3 previous[8]) {
    if (coord >= x.used_coords.y) return vec3(0.0, 0.0, 1.0);
    ivec4 g = x.texgen[coord];
    uint func = uint(g.x) & 255u, src = uint(g.x) >> 8;
    vec4 inp = vec4(0.0, 0.0, 1.0, 1.0);
    if (src == 0u) inp = vec4(a_pos.xyz, 1.0);
    else if (src == 1u && (uint(a_nrm.w) & 1u) != 0u) inp = vec4(a_nrm.xyz, 1.0);
    else if (src == 19u) inp.xyz = color.rgb;
    else if (src >= 4u && src <= 11u) inp.xy = uv_at(int(src - 4u));
    vec3 c = vec3(0.0, 0.0, 1.0);
    if (func == 0u || func == 1u) {
        int row = texmtx_at(coord) >= 0 ? texmtx_at(coord) : g.y;
        for (int i = 0; i < 3; ++i)
            c[i] = (i >= (func == 0u ? 3 : 2) || row + i >= 64) ? 1.0 : dot(x.xf_mem[row+i], inp);
    } else if (func == 10u) c = vec3(color.r, color.g, 1.0);
    else {
        int from = src >= 12u && src <= 18u ? int(src - 12u) : 0;
        c = from < coord ? previous[from] : vec3(0.0, 0.0, 1.0);
    }
    if (g.z != 0) { float len = dot(c,c); if (len > 0.0) c *= inversesqrt(len); }
    int pr = g.w;
    return vec3(dot(x.post_mem[min(pr,63)], vec4(c,1.0)),
                dot(x.post_mem[min(pr+1,63)], vec4(c,1.0)),
                 dot(x.post_mem[min(pr+2,63)], vec4(c,1.0)));
}
vec4 clip_position(vec3 model_pos, int mtx, vec4 xf_mem[64], vec4 clip[4], vec4 wide) {
    vec3 pos = vec3(dot(xf_mem[mtx*3], vec4(model_pos,1.0)),
                    dot(xf_mem[mtx*3+1], vec4(model_pos,1.0)),
                    dot(xf_mem[mtx*3+2], vec4(model_pos,1.0)));
    vec4 clippos = vec4(dot(clip[0],vec4(pos,1.0)), dot(clip[1],vec4(pos,1.0)),
                        dot(clip[2],vec4(pos,1.0)), dot(clip[3],vec4(pos,1.0)));
    clippos.x = clippos.x / (wide.x > 0.0 ? wide.x : 1.0) + wide.y * clippos.w;
    return clippos;
}
void main() {
    int mtx = int(a_pos.w);
    vec3 pos = vec3(dot(x.xf_mem[mtx*3], vec4(a_pos.xyz,1.0)),
                    dot(x.xf_mem[mtx*3+1], vec4(a_pos.xyz,1.0)),
                    dot(x.xf_mem[mtx*3+2], vec4(a_pos.xyz,1.0)));
    vec4 previous_clip = clip_position(a_pos.xyz, mtx, px.xf_mem, px.clip, px.wide);
    vec4 current_clip = clip_position(a_pos.xyz, mtx, x.xf_mem, x.clip, x.wide);
    gl_Position = mix(previous_clip, current_clip, u_interp.x);
    v_cur_clip = current_clip;
    v_prev_clip = previous_clip;
    v_write_velocity = u_interp.y;
    v_kind = u_interp.z;
    v_blended = u_interp.w;
    v_paint_coord = a_pos.xyz;
    v_pos_view = pos;
    gl_PointSize = 1.0;
    vec3 n = vec3(0.0,0.0,1.0);
    if ((uint(a_nrm.w) & 1u) != 0u)
        n = vec3(dot(x.nrm_mtx[mtx][0],vec4(a_nrm.xyz,0.0)),
                 dot(x.nrm_mtx[mtx][1],vec4(a_nrm.xyz,0.0)),
                 dot(x.nrm_mtx[mtx][2],vec4(a_nrm.xyz,0.0)));
    v_nrm_view = normalize(n);
    v_light = vec4(0.0, 0.0, 0.0, -1.0);
    v_light_ndl = 0.0;
    if (x.chan_count.x > 0 && x.channel[0].x != 0) {
        uint lmask = uint(x.channel[0].w) >> 16;
        float best = 0.0;
        vec3 bestdir = vec3(0.0);
        for (int i = 0; i < 8; ++i) {
            if ((lmask & (1u << uint(i))) == 0u) continue;
            float lum = dot(x.light[i][0].rgb, vec3(0.299, 0.587, 0.114));
            vec3 ld = x.light[i][3].xyz - pos;
            if (lum > best && dot(ld, ld) > 0.0) { best = lum; bestdir = normalize(ld); }
        }
        if (best > 0.0) {
            float amb = dot(x.amb_color[0].rgb / 255.0, vec3(0.299, 0.587, 0.114));
            v_light = vec4(bestdir, clamp(amb, 0.0, 1.0));
            v_light_ndl = max(dot(normalize(n), bestdir), 0.0);
        }
    }
    vec4 c0 = light_channel(0,pos,n,vec4(0.0));
    vec4 c1 = light_channel(1,pos,n,c0);
    v_col0 = c0 / 255.0; v_col1 = c1 / 255.0;
    vec3 coords[8];
    for (int i=0;i<8;++i) {
        if ((uint(x.used_coords.x) & (1u<<uint(i))) != 0u)
            coords[i] = gen_texcoord(i,c0/255.0,coords);
        else coords[i]=vec3(0.0,0.0,1.0);
    }
    for (int i=0;i<8;++i) v_tc[i]=coords[i];
    v_eye = -pos.z; v_flags = (uint(a_nrm.w) & 1u) != 0u ? 0 : 1;
}
