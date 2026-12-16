#include "paint_style.h"
#include "paint_internal.h"
#include <string.h>

_Static_assert(sizeof(PaintStyle) == 143, "paint wire layout");

static unsigned char channel(float value)
{
    return (unsigned char)(value * 255.f + .5f);
}

void port_paint_export(const char *model, PaintStyle *style)
{
    const PortPaintParams *params = paint_personal_params(model, 0);
    paint_encode_style(params, style);
    if (!params) return;
    char key[32];
    copy_model_name(key, sizeof key, model);
    const PaintRule *rule = rule_find(env_rules, 0, key);
    if (!rule) rule = rule_find(rules, 0, key);
    if (!rule) return;
    for (unsigned i = 0; i < 30; ++i) {
        unsigned color = rule->gear[i];
        if (!color) continue;
        style->mounted[i / 8] |= 1u << (i % 8);
        for (int c = 0; c < 3; ++c)
            style->rgb[i][c] = (unsigned char)(color >> (16 - 8*c));
    }
}

void paint_encode_style(const PortPaintParams *p, PaintStyle *style)
{
    memset(style, 0, sizeof *style);
    if (!p) return;
    style->enabled = 1;
    if (p->palette_mode > 0) {
        style->palette = (unsigned char)(1 + (int)p->palette_row / 9);
        style->mode = (unsigned char)p->palette_mode;
    }
    for (int i = 0; i < 8; ++i) {
        for (int j = 0; j < 4; ++j) style->color[i][j] = channel(p->color[i][j]);
        style->rough[i] = channel(p->rough[i / 4][i % 4]);
    }
    style->wear = channel(p->control[0]);
    style->logo = channel(p->control[1]);
    style->visor_mode = p->visor[3] < 0 ? 2 : p->visor[3] > 0;
    for (int j = 0; j < 3; ++j) style->visor[j] = channel(p->visor[j]);
}

void paint_decode_style(const PaintStyle *style, PortPaintParams *p)
{
    memset(p, 0, sizeof *p);
    for (int i = 0; i < 8; ++i) {
        for (int j = 0; j < 4; ++j) p->color[i][j] = style->color[i][j] / 255.f;
        p->rough[i / 4][i % 4] = style->rough[i] / 255.f;
    }
    p->control[0] = style->wear / 255.f;
    p->control[1] = style->logo / 255.f;
    p->visor[3] = style->visor_mode == 2 ? -1.f : style->visor_mode == 1;
    for (int j = 0; j < 3; ++j) p->visor[j] = style->visor[j] / 255.f;
}

/* Hash resolved uniforms, never the alias or the order packs were loaded.
   Keep existing unpainted thumbnails and catalogue entries usable. */
unsigned long long port_paint_personal_hash(unsigned long long hash, const char *model)
{
    return port_paint_owner_hash(hash, model, 0);
}

unsigned long long port_paint_owner_hash(unsigned long long hash, const char *model, int owner)
{
    const PortPaintParams *p = paint_personal_params(model, owner);
    if (!p) return hash;
    hash = (hash ^ 1u) * 1099511628211ULL; /* painted thumbnail version */
    const unsigned char *bytes = (const unsigned char *)p;
    for (unsigned i = 0; i < sizeof *p; ++i)
        hash = (hash ^ bytes[i]) * 1099511628211ULL;
    return port_paint_gear_hash(hash, model, owner);
}
