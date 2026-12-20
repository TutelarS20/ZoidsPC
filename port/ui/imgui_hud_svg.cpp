#include "../src/config_file.h"
#include "imgui_screens.h"
#include "imgui_impl_gfx.h"
#include "imgui_kit.h"
#include "hud_palette.h"
#include <imgui_internal.h>
#include <lunasvg.h>
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

namespace {
struct Layer {
    std::vector<std::unique_ptr<ImTextureData>> textures;
    ImTextureData *texture = nullptr;
    int width = 0, height = 0;
};
Layer health[PORT_HUD_PALETTE_COUNT], timer[PORT_HUD_PALETTE_COUNT], weapons[PORT_HUD_PALETTE_COUNT];
std::unique_ptr<lunasvg::Document> document;
bool loaded;

void ensure_document()
{
    if (loaded) return;
    loaded = true;
    const char *base = port_resource_base();
    if (base) {
        document = lunasvg::Document::loadFromFile(std::string(base) + "ui/hud/hud.svg");
    }
#ifdef ZOIDS_UI_SOURCE_DIR
    if (!document) document = lunasvg::Document::loadFromFile(std::string(ZOIDS_UI_SOURCE_DIR) + "hud/hud.svg");
#endif
    if (!document) return;
    // Dynamic values are drawn with ImGui fonts, never the SVG's outlined glyphs.
    for (const char *id : {"HP", "01:00", "Texto de arma", "Arma equipada",
                           "Weapon(Este se clona encima si hay mas armas)"}) {
        auto element = document->getElementById(id);
        if (element) element.setAttribute("display", "none");
    }
}

bool raster_layer(Layer &layer, const char *id, int width, int height, int preset)
{
    ensure_document();
    if (!document || (layer.width == width && layer.height == height &&
                      layer.texture && layer.texture->GetTexID() != ImTextureID_Invalid))
        return document != nullptr;
    auto element = document->getElementById(id);
    if (!element) return false;
    lunasvg::Bitmap bitmap(width, height);
    if (bitmap.isNull()) return false;
    bitmap.clear(0x00000000);
    const float sx = float(width) / document->width();
    const float sy = float(height) / document->height();
    element.render(bitmap, lunasvg::Matrix(sx, 0, 0, sy, 0, 0) * element.getGlobalMatrix());
    bitmap.convertToRGBA();
    auto texture = std::make_unique<ImTextureData>();
    texture->Create(ImTextureFormat_RGBA32, width, height);
    for (int y = 0; y < height; ++y) {
        auto *pixels = static_cast<unsigned char *>(texture->GetPixelsAt(0, y));
        std::memcpy(pixels, bitmap.data() + y * bitmap.stride(), size_t(width) * 4);
        if (preset == PORT_HUD_PALETTE_DEFAULT)
            continue;
        for (int x = 0; x < width; ++x) {
            auto *pixel = pixels + x * 4;
            const auto ink = hud_palette_color(IM_COL32(pixel[0], pixel[1], pixel[2], pixel[3]), preset);
            pixel[0] = (ink >> IM_COL32_R_SHIFT) & 255;
            pixel[1] = (ink >> IM_COL32_G_SHIFT) & 255;
            pixel[2] = (ink >> IM_COL32_B_SHIFT) & 255;
        }
    }
    ImGui_ImplGfx_UpdateTexture(texture.get());
    layer.texture = texture.get();
    layer.textures.push_back(std::move(texture));
    layer.width = width;
    layer.height = height;
    return layer.texture->GetTexID() != ImTextureID_Invalid;
}

void image(ImDrawList *dl, Layer &layer, const char *id, ImVec2 a, ImVec2 b,
           int width, int height, int preset)
{
    if (raster_layer(layer, id, width, height, preset))
        dl->AddImage(layer.texture->GetTexRef(), a, b);
}

ImU32 part_color(float hp)
{
    // Keep the transition continuous: cyan -> yellow -> red -> near-black.
    const ImVec4 stops[] = {{0.0f, .90f, .96f, 1.0f}, {1.0f, .86f, .05f, 1.0f},
                            {1.0f, .12f, .04f, 1.0f}, {.12f, .02f, .02f, 1.0f}};
    const float t = std::clamp(hp, 0.0f, 1.0f) * 3.0f;
    const int i = std::min(2, int(t));
    const float f = t - i;
    return ImGui::ColorConvertFloat4ToU32({
        stops[i].x + (stops[i + 1].x - stops[i].x) * f,
        stops[i].y + (stops[i + 1].y - stops[i].y) * f,
        stops[i].z + (stops[i + 1].z - stops[i].z) * f, 1.0f});
}

void draw_damage(ImDrawList *dl, const PortHud &hud, float side, float s)
{
    // SVG child order maps to CoDamage native order 0,1,3,2,5,4.
    static constexpr int map[] = {0, 1, 3, 2, 5, 4};
    static constexpr ImVec2 pieces[][6] = {
        {{66,64},{78,52},{95,52},{107,64},{95,76},{78,76}},
        {{66,89},{78,77},{95,77},{107,89},{95,101},{78,101}},
        {{45,65},{64,65},{76,77},{64,89},{45,76}},
        {{109,65},{128,65},{128,76},{109,89},{97,77}},
        {{45,102},{64,89},{76,101},{64,114},{45,114}},
        {{109,89},{128,102},{128,114},{109,114},{97,101}}
    };
    static constexpr int counts[] = {6,6,5,5,5,5};
    for (int i = 0; i < 6; ++i) {
        const int part = map[i];
        const float ratio = hud.part_hp_max[part] > 0
            ? std::clamp(float(hud.part_hp[part]) / hud.part_hp_max[part], 0.0f, 1.0f) : 0.0f;
        const ImU32 left = part_color(ratio);
        const ImU32 right = part_color(std::max(0.0f, ratio - .16f));
        const int first = dl->VtxBuffer.Size;
        ImVec2 points[6];
        for (int j = 0; j < counts[i]; ++j)
            points[j] = {side + pieces[i][j].x * s, pieces[i][j].y * s};
        dl->AddConvexPolyFilled(points, counts[i], left);
        ImGui::ShadeVertsLinearColorGradientKeepAlpha(dl, first, dl->VtxBuffer.Size,
            points[0], points[3], left, right);
        dl->AddPolyline(points, counts[i], IM_COL32(7,62,81,255), ImDrawFlags_Closed, 2*s);
    }
}

void draw_weapon_boxes(ImDrawList *dl, const PortHud &hud, float side, float s)
{
    const int count = std::clamp(hud.weapon_count, 0, 5);
    for (int i = 0; i < count; ++i) {
        const float y = 663.0f - float(i) * 33.0f;
        const bool equipped = i == hud.weapon_index;
        const ImU32 fill = equipped ? IM_COL32(0,230,177,230) : IM_COL32(7,53,45,235);
        const ImU32 edge = equipped ? IM_COL32(0,230,177,255) : IM_COL32(0,120,100,255);
        const ImVec2 a{side + 1160*s, y*s}, b{side + 1248*s, (y+30)*s};
        dl->AddRectFilled(a, b, fill, 2*s);
        dl->AddRect(a, b, edge, 2*s, 0, 2*s);
        char label[8];
        std::snprintf(label, sizeof(label), "%d", i + 1);
        dl->AddText(imk::font_stats, 14*s, {a.x + 8*s, a.y + 6*s},
                    equipped ? IM_COL32(0,25,27,255) : IM_COL32_WHITE, label);
    }
}
}

void draw_hud_svg(ImDrawList *dl, const PortHud &hud)
{
    const ImVec2 screen = ImGui::GetIO().DisplaySize;
    if (screen.y <= 0) return;
    const float s = screen.y / 768.0f;
    const float design_w = 1366.0f * s;
    const float side = (screen.x - design_w) * 0.5f;
    const int w = std::max(1, int(design_w + .5f));
    const int h = std::max(1, int(screen.y + .5f));
    const int preset = port_config_hud_palette();
    image(dl, health[preset], "health", {side, 0}, {side + design_w, screen.y}, w, h, preset);
    if (hud.timer >= 0)
        image(dl, timer[preset], "timer", {side, 0}, {side + design_w, screen.y}, w, h, preset);
    image(dl, weapons[preset], "Modulo de armas, usa los iconos originales del juego",
          {side, 0}, {side + design_w, screen.y}, w, h, preset);
    draw_damage(dl, hud, side, s);
    draw_weapon_boxes(dl, hud, side, s);
    auto text = [&](ImFont *font, float size, const char *str, float x, float y, ImU32 col, bool right = false) {
        const float px = side + x * s + (right ? screen.x - (side + design_w) : 0);
        dl->AddText(font ? font : imk::font_main, size * s, {px, y * s}, col, str);
    };
    char value[32];
    float ratio = hud.hp_max > 0 ? std::clamp(float(hud.hp) / hud.hp_max, 0.0f, 1.0f) : 0.0f;
    dl->PushClipRect({side + 196*s, 81*s}, {side + (196 + 310*ratio)*s, 97*s}, true);
    dl->AddRectFilled({side + 196*s, 81*s}, {side + 506*s, 97*s}, IM_COL32(0,230,245,255));
    dl->PopClipRect();
    const float option = hud.option_energy_max > 0
        ? std::clamp(float(hud.option_energy) / hud.option_energy_max, 0.0f, 1.0f) : 0.0f;
    const ImU32 option_col = hud.option_ready ? IM_COL32(0,230,177,255) : IM_COL32(220,24,24,255);
    dl->PushClipRect({side + 968*s, 678*s},
                     {side + (968 + 105*option)*s, 698*s}, true);
    dl->AddRectFilled({side + 968*s, 678*s}, {side + 1073*s, 698*s}, option_col);
    dl->PopClipRect();
    if (hud.timer >= 0) {
        std::snprintf(value, sizeof(value), "%02d:%02d", hud.timer / 60, hud.timer % 60);
        text(imk::font_stats, 24, value, 660, 67, IM_COL32(0,230,245,255));
    }
    if (hud.weapon) {
        std::snprintf(value, sizeof(value), "%03d", std::clamp(hud.ammo,0,999));
        text(imk::font_stats,20,value,1170,665,IM_COL32_WHITE,true);
        std::snprintf(value,sizeof(value),"%02d",std::clamp(hud.lock,0,99));
        text(imk::font_stats,14,value,1270,694,IM_COL32_WHITE,true);
        text(imk::font_main,12,hud.weapon_name,1180,715,IM_COL32_WHITE,true);
    }
}
