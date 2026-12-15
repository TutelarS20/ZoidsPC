#include "ttl_battle_preview_names.h"
#include "battle_preview_labels.h"
extern "C" {
#include "types.h"
#include "joint.h"
#include "dobj.h"
#include "tobj.h"
#include "../src/port_ui_game.h"

void jobjDispAll(HSD_JObj *);
void HSD_JObjDispDObj(HSD_JObj *, float (*)[4], u32, u32);
}

namespace {
constexpr unsigned Hidden = 1;
// Recognize a shared name sheet by its role in the intro and the final card.
// Other textures (including the BATTLE digits) remain in the original pass.
const HSD_ImageDesc *sheet(HSD_JObj *j)
{
    if (!j || (j->flags & (0x20 | 0x4000))) return nullptr;
    auto *d = static_cast<HSD_DObj *>(j->display_object);
    auto *t = d && d->mobj ? d->mobj->tobj : nullptr;
    return t ? t->imagedesc : nullptr;
}

struct NameSurfaces {
    HSD_JObj *nodes[3]{};
    unsigned count = 0;
    const HSD_ImageDesc *atlas = nullptr;

    void find(HSD_JObj *j)
    {
        for (; j && count <= 3; j = j->next) {
            const auto *image = sheet(j);
            if (image && image->format == 2 && image->width == 2 * image->height) {
                if (!atlas) atlas = image;
                if (atlas->image_ptr == image->image_ptr) {
                    if (count < 3) nodes[count] = j;
                    ++count;
                }
            }
            if (!(j->flags & 0x1000)) find(j->child);
        }
    }
};

// Only the name atlas is replaced. Portraits, stripes and the BATTLE number
// use different surfaces, including on the same joint as the combined label.
struct Caption {
    HSD_JObj *joint;
    const char *text;
    bool summary = false;
    HSD_DObj *surface = nullptr;

    void hide()
    {
        if (!joint || !text[0]) return;
        auto *d = static_cast<HSD_DObj *>(joint->display_object);
        if (!d || (d->flags & Hidden)) return;
        surface = d;
        surface->flags |= Hidden;
    }

    void draw()
    {
        if (!surface) return;
        surface->flags &= ~Hidden;
        // Probe the animated mesh in the same GX camera as the illustration.
        auto *next = surface->next;
        surface->next = nullptr;
        PortTextRect rect{};
        rect.x0 = rect.y0 = 1e30f;
        rect.x1 = rect.y1 = -1e30f;
        port_gx_text_state(&rect, 0);
        port_gx_text_probe(&rect);
        HSD_JObjDispDObj(joint, nullptr, 7, 0);
        port_gx_text_probe(nullptr);
        const auto *mat = surface->mobj->mat;
        const float alpha = mat ? mat->alpha : 1.f;
        if (rect.x1 > rect.x0 && rect.y1 > rect.y0 && alpha > 0) {
            // Atlas quads contain padding. Center the cap height in the
            // stripe and leave the portrait clear on the summary card.
            const float h = rect.y1 - rect.y0;
            rect.height = rect.leading = h * .68f;
            rect.y0 += (h - rect.height) * .5f;
            rect.y1 = rect.y0 + rect.height;
            if (summary) {
                rect.x0 += h;
                rect.x1 += h * 1.6f;
            }
            rect.font = PORT_FONT_LABEL;
            rect.mode = 1;
            rect.shadow_rgba = alpha >= 1 ? 255 : unsigned(alpha * 255);
            rect.rgba = 0xffffff00u | rect.shadow_rgba;
            if (!port_text_collect(&rect, text)) HSD_JObjDispDObj(joint, nullptr, 7, 0);
        }
        surface->next = next;
    }
};
}

void draw_battle_preview_names(HSD_JObj *root, const BattlePreviewLabels &labels)
{
    NameSurfaces surfaces;
    if (port_text_enabled() && labels.combined[0]) surfaces.find(root);
    const bool duo = labels.second[0] != 0;
    if (surfaces.count != (duo ? 3u : 2u)) {
        jobjDispAll(root);
        return;
    }
    Caption captions[] = {{surfaces.nodes[0], labels.first},
                          {duo ? surfaces.nodes[1] : nullptr, labels.second},
                          {surfaces.nodes[surfaces.count - 1], labels.combined, true}};
    for (auto &caption : captions) caption.hide();
    jobjDispAll(root);
    for (auto &caption : captions) caption.draw();
}
