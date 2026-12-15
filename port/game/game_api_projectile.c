#include "types.h"
#include "lobj.h"
#include "joint.h"
#include "jobj.h"
#include "tobj.h"
#include "../src/port_game.h"
#include "../src/port_debug.h"
#include "../include/port_debug_menu_bridge.h"
#include "game_api_internal.h"

extern s32 nowStage;
extern s32 SkyAmbient;
extern f32 fmaxf(f32 a, f32 b);

typedef struct ProjectileLightState {
    HSD_LObj *light;
    GXColor color;
    u16 flags;
    HSD_LightAttn attenuation;
} ProjectileLightState;

/* One battle camera submits at most two missile and 100 effect lights. */
static ProjectileLightState projectile_lights[102];
static unsigned projectile_light_count;

static void projectile_model_color(HSD_JObj *joint, float best_rgb[3], float *best)
{
    for (; joint; joint = joint->next) {
        for (HSD_DObj *draw = HSD_JObjGetDObj(joint); draw; draw = draw->next) {
            const HSD_MObj *material = draw->mobj;
            if (!material || !material->mat)
                continue;
            const GXColor diffuse = material->mat->diffuse;
            if (!material->tobj && *best < 0.05f && (diffuse.r || diffuse.g || diffuse.b)) {
                best_rgb[0] = diffuse.r;
                best_rgb[1] = diffuse.g;
                best_rgb[2] = diffuse.b;
                *best = 0.05f;
            }
            for (const HSD_TObj *texture = material->tobj; texture; texture = texture->next) {
                float rgb[3] = {0};
                const HSD_ImageDesc *image = texture->imagedesc;
                if (!image)
                    continue;
                const HSD_Tlut *palette = texture->tlut;
                float score = port_game_projectile_texture_rgb(image->format, image->image_ptr, image->width,
                    image->height, palette ? palette->lut : 0, palette ? palette->fmt : 0,
                    palette ? palette->n_entries : 0, rgb);
                if (score <= *best)
                    continue;
                GXColor tint = diffuse;
                const HSD_TObjTev *tev = texture->tev;
                if (tev && (tev->color_a == TOBJ_TEV_CC_KONST_RGB ||
                            tev->color_b == TOBJ_TEV_CC_KONST_RGB ||
                            tev->color_c == TOBJ_TEV_CC_KONST_RGB ||
                            tev->color_d == TOBJ_TEV_CC_KONST_RGB))
                    tint = tev->konst;
                rgb[0] *= tint.r / 255.0f;
                rgb[1] *= tint.g / 255.0f;
                rgb[2] *= tint.b / 255.0f;
                if (fmaxf(rgb[0], fmaxf(rgb[1], rgb[2])) < 16.0f)
                    continue;
                memcpy(best_rgb, rgb, sizeof rgb);
                *best = score;
            }
        }
        projectile_model_color(joint->child, best_rgb, best);
    }
}

unsigned int port_game_projectile_rgb(HSD_JObj *model)
{
    float rgb[3] = {0}, score = 0.0f;
    projectile_model_color(model, rgb, &score);
    const float peak = fmaxf(rgb[0], fmaxf(rgb[1], rgb[2]));
    if (peak < 16.0f)
        return 0;
    unsigned int packed = 0;
    for (int c = 0; c < 3; ++c)
        packed |= (unsigned int)(255.0f * rgb[c] / peak + 0.5f) << (8 * c);
    return packed;
}

void port_game_add_projectile_light(HSD_LObj *light, int missile, unsigned int source_rgb)
{
    PortDbgSkyFrame sky;
    const u16 type = light->flags & LOBJ_TYPE_MASK;
    if (g_battle_visual_active && !port_dbg_int("original_projectile_lights") &&
        (type == LOBJ_POINT || type == LOBJ_SPOT) &&
        projectile_light_count < sizeof(projectile_lights) / sizeof(projectile_lights[0]) &&
        port_dbg_menu_read_sky_frame(&sky) && sky.active && sky.stage_id == nowStage) {
        ProjectileLightState *saved = &projectile_lights[projectile_light_count++];
        saved->light = light;
        saved->color = light->color;
        saved->flags = light->flags;
        memcpy(&saved->attenuation, &light->u, sizeof saved->attenuation);

        /* The sky changes exposure, while the projectile sets the hue. */
        const unsigned char *ambient = (const unsigned char *)&SkyAmbient;
        const float lum = (0.2126f * ambient[0] + 0.7152f * ambient[1] + 0.0722f * ambient[2]) / 255.0f;
        const float gain = (missile ? 0.52f : 0.66f) * (1.0f - 0.60f * lum);
        const u8 original[3] = {light->color.r, light->color.g, light->color.b};
        const float peak = original[0] > original[1] ? original[0] : original[1];
        const float max_rgb = peak > original[2] ? peak : original[2];
        u8 rgb[3];
        for (int c = 0; c < 3; ++c)
            rgb[c] = (u8)(gain * (source_rgb ? max_rgb * ((source_rgb >> (8 * c)) & 255u) / 255.0f
                                             : original[c]) + 0.5f);
        light->color = (GXColor){rgb[0], rgb[1], rgb[2], saved->color.a};
        light->flags &= ~LOBJ_SPECULAR;
        light->flags |= LOBJ_DIFF_DIRTY;
        if (type == LOBJ_POINT) {
            /* GX's unit is the stage's world unit. Half energy at 18/25 units. */
            const float radius = missile ? 18.0f : 25.0f;
            light->flags |= LOBJ_RAW_PARAM;
            light->u.attn = (HSD_LightAttn){1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f / (radius * radius)};
        }
    }
    HSD_LObjAddCurrent(light);
}

void port_game_restore_projectile_lights(void)
{
    while (projectile_light_count) {
        const ProjectileLightState *saved = &projectile_lights[--projectile_light_count];
        saved->light->color = saved->color;
        saved->light->flags = saved->flags | LOBJ_DIFF_DIRTY | LOBJ_SPEC_DIRTY;
        memcpy(&saved->light->u, &saved->attenuation, sizeof saved->attenuation);
    }
}
