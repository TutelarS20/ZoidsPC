#include <string.h>
#include <math.h>
#include "gfx_tl_ref.h"

enum {
    TG_POS = 0, TG_NRM = 1, TG_BINRM = 2, TG_TANGENT = 3,
    TG_TEX0 = 4, TG_TEX7 = 11, TG_TEXCOORD0 = 12, TG_COLOR0 = 19,
    TG_MTX3X4 = 0, TG_MTX2X4 = 1, TG_SRTG = 10,
    SRC_REG = 0, SRC_VTX = 1, DF_NONE = 0, DF_SIGN = 1,
    AF_SPEC = 0, AF_SPOT = 1
};

void port_gfx_gpu_vertex(const PortGfxRawVertex *r, PortGfxGpuVertex *g)
{
    g->pos[0] = r->pos[0]; g->pos[1] = r->pos[1]; g->pos[2] = r->pos[2];
    g->pos[3] = (float)r->mtx;
    g->nrm[0] = r->nrm[0]; g->nrm[1] = r->nrm[1]; g->nrm[2] = r->nrm[2];
    g->nrm[3] = (float)((r->flags[0] ? 1u : 0u) |
                        (r->flags[1] ? 2u : 0u) | (r->flags[2] ? 4u : 0u));
    g->color[0] = r->color[0]; g->color[1] = r->color[1];
    g->texmtx[0] = g->texmtx[1] = 0xffffffffu;
    for (unsigned i = 0; i < PORT_GFX_TEX_COORDS; i++) {
        unsigned v = r->texmtx[i] < 0 ? 255u : (unsigned)r->texmtx[i] & 255u;
        g->texmtx[i / 4] = (g->texmtx[i / 4] & ~(255u << ((i % 4) * 8))) |
                           (v << ((i % 4) * 8));
    }
    float *uv[8] = {g->uv01, g->uv01 + 2, g->uv23, g->uv23 + 2,
                    g->uv45, g->uv45 + 2, g->uv67, g->uv67 + 2};
    for (unsigned i = 0; i < 8; i++) {
        uv[i][0] = r->uv[i][0]; uv[i][1] = r->uv[i][1];
    }
}

static unsigned char to_u8(float v)
{
    return (unsigned char)(v <= 0 ? 0 : v >= 255 ? 255 : (unsigned)(v + 0.5f));
}

static void light_sum(const PortGfxXform *x, unsigned ch, const float p[3],
                      const float nrm[3], unsigned comp, float *out)
{
    float len = nrm[0] * nrm[0] + nrm[1] * nrm[1] + nrm[2] * nrm[2];
    float inv = len > 0 ? 1.0f / sqrtf(len) : 0;
    float n[3] = {nrm[0] * inv, nrm[1] * inv, nrm[2] * inv};
    unsigned packed = (unsigned)x->channel[ch][3];
    unsigned diff_fn = packed & 255, attn_fn = (packed >> 8) & 255;
    unsigned light_mask = packed >> 16;
    for (unsigned i = 0; i < 8; i++) {
        if (!(light_mask & (1u << i))) continue;
        const float *color = x->light[i][0], *a = x->light[i][1], *k = x->light[i][2];
        const float *pos = x->light[i][3], *dir = x->light[i][4];
        float ld[3] = {pos[0] - p[0], pos[1] - p[1], pos[2] - p[2]};
        float d2 = ld[0] * ld[0] + ld[1] * ld[1] + ld[2] * ld[2];
        float dist = sqrtf(d2);
        if (dist > 0) ld[0] /= dist, ld[1] /= dist, ld[2] /= dist;
        float ndl = n[0] * ld[0] + n[1] * ld[1] + n[2] * ld[2];
        float attn = 1;
        if (attn_fn == AF_SPEC) {
            float t = ndl >= 0 ? n[0] * dir[0] + n[1] * dir[1] + n[2] * dir[2] : 0;
            if (t < 0) t = 0;
            float ca = a[0] + a[1] * t + a[2] * t * t;
            float da = k[0] + k[1] * t + k[2] * t * t;
            attn = (ca > 0 ? ca : 0) / (da != 0 ? da : 1e-6f);
        } else if (attn_fn == AF_SPOT) {
            float t = ld[0] * dir[0] + ld[1] * dir[1] + ld[2] * dir[2];
            if (t < 0) t = 0;
            float ca = a[0] + a[1] * t + a[2] * t * t;
            float da = k[0] + k[1] * dist + k[2] * d2;
            attn = (ca > 0 ? ca : 0) / (da != 0 ? da : 1e-6f);
        }
        float diffuse = diff_fn == DF_NONE ? 1 : diff_fn == DF_SIGN ? ndl : (ndl > 0 ? ndl : 0);
        for (unsigned c = 0; c < comp; c++)
            out[c] += attn * diffuse * color[comp == 1 ? 3 : c];
    }
}

static void light_channel(const PortGfxRawVertex *r, const PortGfxXform *x,
                          unsigned c, const float p[3], const float n[3],
                          unsigned char out[4], const unsigned char ch0[4])
{
    if (c >= (unsigned)x->chan_count[0]) {
        for (unsigned k = 0; k < 4; k++)
            out[k] = r->flags[c + 1] ? (unsigned char)(r->color[c] >> (24 - k * 8)) : c ? ch0[k] : 255;
        return;
    }
    unsigned char unpacked[4];
    for (unsigned k = 0; k < 4; k++) unpacked[k] = (unsigned char)(r->color[c] >> (24 - k * 8));
    const unsigned char *vtx = r->flags[c + 1] ? unpacked : 0;
    for (unsigned part = 0; part < 2; part++) {
        const int *ch = &x->channel[c + part * 2][0];
        unsigned first = part ? 3 : 0, last = part ? 4 : 3;
        float mat[4], amb[4];
        for (unsigned k = first; k < last; k++) {
            mat[k] = ch[2] == SRC_VTX && vtx ? vtx[k] : x->mat_color[c][k];
            amb[k] = ch[1] == SRC_VTX && vtx ? vtx[k] : x->amb_color[c][k];
        }
        if (!ch[0]) {
            for (unsigned k = first; k < last; k++) out[k] = to_u8(mat[k]);
            continue;
        }
        float sum[4] = {0, 0, 0, 0};
        if ((unsigned)x->channel[c + part * 2][3] >> 16)
            light_sum(x, c + part * 2, p, n, part ? 1 : 3, part ? &sum[3] : sum);
        for (unsigned k = first; k < last; k++) {
            float lit = amb[k] / 255.0f + sum[k];
            lit = lit < 0 ? 0 : lit > 1 ? 1 : lit;
            out[k] = to_u8(mat[k] * lit);
        }
    }
}

static void gen_texcoord(const PortGfxRawVertex *r, const PortGfxXform *x,
                         const unsigned char color[4], unsigned coord, float o[3])
{
    if (coord >= (unsigned)x->used_coords[1]) {
        o[0] = o[1] = 0;
        o[2] = 1;
        return;
    }
    const int *g = x->texgen[coord];
    unsigned func = g[0] & 255, src = (unsigned)g[0] >> 8;
    float in[4] = {0, 0, 1, 1};
    o[0] = o[1] = 0; o[2] = 1;
    if (src == TG_POS) in[0] = r->pos[0], in[1] = r->pos[1], in[2] = r->pos[2];
    else if (src == TG_NRM) {
        if (r->flags[0]) in[0] = r->nrm[0], in[1] = r->nrm[1], in[2] = r->nrm[2];
    } else if (src == TG_COLOR0)
        in[0] = color[0] / 255.0f, in[1] = color[1] / 255.0f, in[2] = color[2] / 255.0f;
    else if (src >= TG_TEX0 && src <= TG_TEX7) {
        unsigned t = src - TG_TEX0;
        in[0] = r->uv[t][0]; in[1] = r->uv[t][1];
    }
    float c[3];
    if (func == TG_MTX2X4 || func == TG_MTX3X4) {
        unsigned row = r->texmtx[coord] >= 0 ? (unsigned)r->texmtx[coord] : (unsigned)g[1];
        unsigned rows = func == TG_MTX3X4 ? 3 : 2;
        for (unsigned i = 0; i < 3; i++) {
            if (i >= rows || row + i >= 64) { c[i] = 1; continue; }
            const float *m = x->xf_mem[row + i];
            c[i] = m[0]*in[0] + m[1]*in[1] + m[2]*in[2] + m[3]*in[3];
        }
    } else if (func == TG_SRTG)
        c[0] = color[0] / 255.0f, c[1] = color[1] / 255.0f, c[2] = 1;
    else {
        unsigned from = src >= TG_TEXCOORD0 && src <= TG_TEXCOORD0 + 6 ? src - TG_TEXCOORD0 : 0;
        if (from < coord) gen_texcoord(r, x, color, from, c);
        else c[0] = c[1] = 0, c[2] = 1;
    }
    if (g[2]) {
        float len = c[0]*c[0] + c[1]*c[1] + c[2]*c[2];
        if (len > 0) { float inv = 1.0f / sqrtf(len); c[0] *= inv; c[1] *= inv; c[2] *= inv; }
    }
    unsigned pr = (unsigned)g[3];
    for (unsigned i = 0; i < 3; i++) {
        const float *m = x->post_mem[pr + i < 64 ? pr + i : 63];
        o[i] = m[0]*c[0] + m[1]*c[1] + m[2]*c[2] + m[3];
    }
}

void port_gfx_tl_expand(const PortGfxRawVertex *r, PortGfxVertex *v,
                        const PortGfxXform *x)
{
    const float (*m)[4] = &x->xf_mem[r->mtx * 3];
    float pos[3];
    for (unsigned i = 0; i < 3; i++)
        pos[i] = m[i][0]*r->pos[0] + m[i][1]*r->pos[1] + m[i][2]*r->pos[2] + m[i][3];
    for (unsigned i = 0; i < 4; i++)
        v->pos[i] = x->clip[i][0]*pos[0] + x->clip[i][1]*pos[1] + x->clip[i][2]*pos[2] + x->clip[i][3];
    v->pos[0] = v->pos[0] / (x->wide[0] > 0 ? x->wide[0] : 1) + x->wide[1] * v->pos[3];
    v->eye_z = -pos[2];
    v->flags = 0; v->source = r->source;
    float n[3] = {0, 0, 1};
    if (r->flags[0]) for (unsigned i = 0; i < 3; i++)
        n[i] = x->nrm_mtx[r->mtx][i][0]*r->nrm[0] + x->nrm_mtx[r->mtx][i][1]*r->nrm[1] + x->nrm_mtx[r->mtx][i][2]*r->nrm[2];
    memcpy(v->nrm, n, sizeof n);
    float view[3] = {pos[0], pos[1], pos[2]};
    for (unsigned c = 0; c < 2; c++) light_channel(r, x, c, view, n, v->color[c], v->color[0]);
    for (unsigned k = 0; k < PORT_GFX_TEX_COORDS; k++) {
        if (x->used_coords[0] & (1u << k)) gen_texcoord(r, x, v->color[0], k, v->tc[k]);
        else v->tc[k][0] = v->tc[k][1] = 0, v->tc[k][2] = 1;
    }
}
