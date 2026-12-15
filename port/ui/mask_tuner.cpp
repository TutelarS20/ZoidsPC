/* Mask tuner panel. The lens is a trapezoid in the 512x512 reference atlas:
   y spans [y_min, y_max]; t = (y - t_min) / (t_max - t_min) selects the left
   and right x edges, each linearly interpolated between its two texel values.
   Edits go to port/src/lens.c; Save writes masks.ini next to paint.ini. */
#include "mask_tuner.h"
#include "imgui.h"
#include <SDL3/SDL.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <map>

extern "C" {
#include "../src/paint.h"
#include "../src/lens.h"
}

namespace {

constexpr float kAtlas = 512.f;

struct Tuner {
    char model[32];
    float uv[2][4]; /* [0] y_min,y_max,t_min,t_max  [1] xa,xb,xc,xd */
    bool loaded;
    bool enabled;
    float rgb[3] = {1.f, .45f, .08f};
    float zoom = 1.f;
    ImVec2 pan{0, 0};
    int vertex = -1;
    int drag = -1;
    bool pan_drag = false;
    char message[160];
};

Tuner g;
std::map<int, ImTextureData> g_textures;
bool g_focus;

const char *const kLabels[8] = {"Y0", "Y1", "T0", "T1", "XA", "XB", "XC", "XD"};

float *value_at(int i)
{
    return i < 4 ? &g.uv[0][i] : &g.uv[1][i - 4];
}

float clamp_texel(float v) { return std::clamp(v, 0.f, kAtlas); }

float t_at(float y)
{
    const float span = g.uv[0][3] - g.uv[0][2];
    if (std::fabs(span) < 1e-6f) return .5f;
    return std::clamp((y - g.uv[0][2]) / span, 0.f, 1.f);
}

float corner_x(int corner)
{
    const float t = t_at(corner < 2 ? g.uv[0][0] : g.uv[0][1]);
    const bool right = corner == 1 || corner == 3;
    return right ? g.uv[1][2] + (g.uv[1][3] - g.uv[1][2]) * t
                 : g.uv[1][0] + (g.uv[1][1] - g.uv[1][0]) * t;
}

void load_model(const char *model)
{
    std::snprintf(g.model, sizeof g.model, "%s", model ? model : "");
    g.loaded = true;
    g.vertex = -1;
    g.zoom = 1.f;
    g.pan = ImVec2(0, 0);
    g.message[0] = 0;
    float uv[2][4];
    if (port_lens_get(g.model, uv) || port_paint_lens_builtin(g.model, uv)) {
        std::memcpy(g.uv, uv, sizeof uv);
        return;
    }
    /* Neutral starting rectangle: nothing is enabled until the user edits. */
    const float start[2][4] = {{200.f, 300.f, 200.f, 300.f},
                              {200.f, 200.f, 300.f, 300.f}};
    std::memcpy(g.uv, start, sizeof start);
}

void move_corner(int corner, float tx, float ty)
{
    const float old_y = corner < 2 ? g.uv[0][0] : g.uv[0][1];
    const float new_y = clamp_texel(ty);
    if (corner < 2) {
        g.uv[0][0] = new_y;
        if (std::fabs(g.uv[0][2] - old_y) < 0.5f) g.uv[0][2] = new_y;
    } else {
        g.uv[0][1] = new_y;
        if (std::fabs(g.uv[0][3] - old_y) < 0.5f) g.uv[0][3] = new_y;
    }
    const float t = t_at(new_y);
    const float dx = tx - corner_x(corner);
    switch (corner) {
    case 0: g.uv[1][0] = clamp_texel(g.uv[1][0] + dx / std::max(.05f, 1.f - t)); break;
    case 1: g.uv[1][2] = clamp_texel(g.uv[1][2] + dx / std::max(.05f, 1.f - t)); break;
    case 2: g.uv[1][1] = clamp_texel(g.uv[1][1] + dx / std::max(.05f, t)); break;
    default: g.uv[1][3] = clamp_texel(g.uv[1][3] + dx / std::max(.05f, t)); break;
    }
}

void fill_atlas(ImTextureData &tex, int pack)
{
    const unsigned char *base = port_paint_layer(pack, 0);
    const unsigned char *fixed = port_paint_layer(pack, 3);
    const int has_mask = port_paint_pack_visor_mask(pack);
    for (int y = 0; y < 512; ++y)
        for (int x = 0; x < 512; ++x) {
            const int i = y * 512 + x;
            float r = 96, gr = 96, b = 96;
            if (base) {
                r = gr = b = base[i * 4];
                const float a = has_mask ? base[i * 4 + 3] / 255.f * .6f : 0.f;
                r = r * (1 - a) + 40 * a;
                gr = gr * (1 - a) + 210 * a;
                b = b * (1 - a) + 255 * a;
            }
            if (fixed) {
                const float a = fixed[i * 4 + 3] / 255.f;
                r = r * (1 - a) + fixed[i * 4] * a;
                gr = gr * (1 - a) + fixed[i * 4 + 1] * a;
                b = b * (1 - a) + fixed[i * 4 + 2] * a;
            }
            unsigned char *dst = static_cast<unsigned char *>(tex.GetPixelsAt(x, y));
            dst[0] = (unsigned char)std::clamp(r, 0.f, 255.f);
            dst[1] = (unsigned char)std::clamp(gr, 0.f, 255.f);
            dst[2] = (unsigned char)std::clamp(b, 0.f, 255.f);
            dst[3] = 255;
        }
}

ImTextureData &atlas_texture(int pack)
{
    ImTextureData &tex = g_textures[pack];
    if (tex.Width == 0 || tex.Status == ImTextureStatus_Destroyed) {
        tex.Create(ImTextureFormat_RGBA32, 512, 512);
        fill_atlas(tex, pack);
    }
    return tex;
}

bool draw_canvas(int pack)
{
    bool changed = false;
    const float width = std::min(ImGui::GetContentRegionAvail().x, 340.f);
    const ImVec2 p0 = ImGui::GetCursorScreenPos();
    ImGui::InvisibleButton("##lens_canvas", ImVec2(width, width));
    const bool hovered = ImGui::IsItemHovered();
    const bool focused = ImGui::IsItemFocused();
    ImDrawList *dl = ImGui::GetWindowDrawList();
    const ImVec2 p1(p0.x + width, p0.y + width);
    dl->AddRectFilled(p0, p1, IM_COL32(8, 12, 14, 255));
    dl->AddRect(p0, p1, IM_COL32(92, 139, 148, 230));

    if (pack < 0) {
        dl->AddText(ImVec2(p0.x + 10, p0.y + 10), IM_COL32(200, 200, 200, 255),
                    "No paint pack loaded for this model.");
        return false;
    }
    ImTextureData &tex = atlas_texture(pack);
    float scale = width / kAtlas * g.zoom;
    const float visible = width / scale;
    if (visible >= kAtlas) {
        g.pan.x = g.pan.y = (kAtlas - visible) * .5f;
    } else {
        g.pan.x = std::clamp(g.pan.x, 0.f, kAtlas - visible);
        g.pan.y = std::clamp(g.pan.y, 0.f, kAtlas - visible);
    }
    const ImVec2 uv0(g.pan.x / kAtlas, g.pan.y / kAtlas);
    const ImVec2 uv1((g.pan.x + visible) / kAtlas, (g.pan.y + visible) / kAtlas);
    dl->AddImage(tex.GetTexRef(), p0, p1, uv0, uv1);
    dl->PushClipRect(p0, p1, true);

    const ImVec2 mouse = ImGui::GetIO().MousePos;
    if (hovered && ImGui::GetIO().MouseWheel != 0) {
        const float mx = (mouse.x - p0.x) / scale + g.pan.x;
        const float my = (mouse.y - p0.y) / scale + g.pan.y;
        g.zoom = std::clamp(g.zoom * std::pow(1.2f, ImGui::GetIO().MouseWheel), 1.f, 16.f);
        scale = width / kAtlas * g.zoom;
        g.pan.x = mx - (mouse.x - p0.x) / scale;
        g.pan.y = my - (mouse.y - p0.y) / scale;
    }
    auto to_screen = [&](float tx, float ty) {
        return ImVec2(p0.x + (tx - g.pan.x) * scale, p0.y + (ty - g.pan.y) * scale);
    };

    /* t_min / t_max guides (the interpolation range for the x edges). */
    for (int i = 2; i < 4; ++i) {
        const float y = to_screen(0, g.uv[0][i]).y;
        dl->AddLine(ImVec2(p0.x, y), ImVec2(p1.x, y), IM_COL32(80, 180, 255, 140), 1.f);
        dl->AddText(ImVec2(p0.x + 3, y + 1), IM_COL32(120, 200, 255, 220),
                    i == 2 ? "t_min" : "t_max");
    }

    ImVec2 corner[4];
    for (int i = 0; i < 4; ++i) {
        const float y = i < 2 ? g.uv[0][0] : g.uv[0][1];
        corner[i] = to_screen(corner_x(i), y);
    }
    dl->AddQuadFilled(corner[0], corner[1], corner[3], corner[2], IM_COL32(255, 214, 40, 48));
    dl->AddQuad(corner[0], corner[1], corner[3], corner[2], IM_COL32(255, 214, 40, 235), 2.f);

    int hit = -1;
    if (hovered)
        for (int i = 0; i < 4; ++i) {
            const float dx = mouse.x - corner[i].x, dy = mouse.y - corner[i].y;
            if (dx * dx + dy * dy < 144.f) hit = i;
        }
    for (int i = 0; i < 4; ++i)
        dl->AddCircleFilled(corner[i], 6.f, i == g.vertex ? IM_COL32(255, 255, 255, 255)
                                                        : IM_COL32(255, 190, 20, 255));
    dl->PopClipRect();

    if (hovered && ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
        g.vertex = hit;
        g.drag = hit;
        g.pan_drag = hit < 0;
    }
    if (!ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
        g.drag = -1;
        g.pan_drag = false;
    }
    if (g.drag >= 0 && ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
        move_corner(g.drag, (mouse.x - p0.x) / scale + g.pan.x,
                    (mouse.y - p0.y) / scale + g.pan.y);
        changed = true;
    } else if ((g.pan_drag && ImGui::IsMouseDown(ImGuiMouseButton_Left)) ||
               ImGui::IsMouseDown(ImGuiMouseButton_Middle) ||
               ImGui::IsMouseDown(ImGuiMouseButton_Right)) {
        const ImVec2 delta = ImGui::GetIO().MouseDelta;
        g.pan.x -= delta.x / scale;
        g.pan.y -= delta.y / scale;
    }

    if (focused && !ImGui::GetIO().WantTextInput) {
        const float step = ImGui::GetIO().KeyShift ? .25f : 1.f;
        float dx = 0, dy = 0;
        if (ImGui::IsKeyPressed(ImGuiKey_LeftArrow, true)) dx -= step;
        if (ImGui::IsKeyPressed(ImGuiKey_RightArrow, true)) dx += step;
        if (ImGui::IsKeyPressed(ImGuiKey_UpArrow, true)) dy -= step;
        if (ImGui::IsKeyPressed(ImGuiKey_DownArrow, true)) dy += step;
        if (dx != 0 || dy != 0) {
            if (g.vertex >= 0) {
                move_corner(g.vertex, corner_x(g.vertex) + dx,
                            (g.vertex < 2 ? g.uv[0][0] : g.uv[0][1]) + dy);
            } else {
                for (int i = 0; i < 8; ++i) *value_at(i) = clamp_texel(*value_at(i) + (i < 4 ? dy : dx));
            }
            changed = true;
        }
        for (int i = 0; i < 4; ++i) {
            ImGuiKey key = ImGuiKey(ImGuiKey_1 + i);
            if (ImGui::IsKeyPressed(key)) g.vertex = i;
        }
    }
    return changed;
}

bool draw_rows()
{
    bool changed = false;
    const float row = ImGui::GetTextLineHeight() + ImGui::GetStyle().FramePadding.y * 2;
    auto entry = [row, &changed](int i) {
        ImGui::PushID(i);
        if (ImGui::Button("-", ImVec2(20, row))) {
            *value_at(i) = clamp_texel(*value_at(i) - .25f);
            changed = true;
        }
        ImGui::SameLine();
        ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x - 62);
        if (ImGui::DragFloat("##v", value_at(i), .25f, 0.f, kAtlas, "%.2f")) changed = true;
        ImGui::SameLine();
        if (ImGui::Button("+", ImVec2(20, row))) {
            *value_at(i) = clamp_texel(*value_at(i) + .25f);
            changed = true;
        }
        ImGui::SameLine();
        ImGui::TextUnformatted(kLabels[i]);
        ImGui::PopID();
    };
    if (ImGui::BeginTable("##lens_rows", 2, ImGuiTableFlags_SizingStretchSame)) {
        ImGui::TableNextColumn();
        for (int i = 0; i < 4; ++i) entry(i);
        ImGui::TableNextColumn();
        for (int i = 4; i < 8; ++i) entry(i);
        ImGui::EndTable();
    }
    return changed;
}

void copy_c_row()
{
    char text[256];
    std::snprintf(text, sizeof text,
                  "    {\"%s\", {{%.2ff, %.2ff, %.2ff, %.2ff},\n"
                  "             {%.2ff, %.2ff, %.2ff, %.2ff}}},",
                  g.model, g.uv[0][0], g.uv[0][1], g.uv[0][2], g.uv[0][3],
                  g.uv[1][0], g.uv[1][1], g.uv[1][2], g.uv[1][3]);
    if (SDL_SetClipboardText(text))
        std::snprintf(g.message, sizeof g.message, "C row copied to the clipboard.");
    else
        std::snprintf(g.message, sizeof g.message, "Clipboard unavailable.");
}

void body(const char *model, MaskTunerLensCallback lens)
{
    if (model && *model) {
        if (!g.loaded || std::strcmp(model, g.model)) load_model(model);
    } else if (!g.loaded) {
        load_model(g.model[0] ? g.model : "a08");
    }

    const int pack = model && *model ? port_paint_preview_pack()
                                     : port_paint_loaded_pack(g.model);
    bool uv_changed = draw_canvas(pack);
    if (pack >= 0 && port_paint_pack_visor_mask(pack))
        ImGui::TextColored(ImVec4(1.f, .8f, .2f, 1.f),
                           "This pack has visor.png; its mask wins over the UV trapezoid.");
    ImGui::TextDisabled("Wheel zoom - middle/right drag pans - drag a corner - arrows 1 texel (Shift 0.25) - 1..4 select");
    uv_changed |= draw_rows();
    if (uv_changed && g.model[0]) port_lens_set(g.model, g.uv);

    if (lens) {
        float rgba[4];
        if (port_paint_preview_get_visor(rgba)) {
            g.enabled = rgba[3] > .5f;
            if (g.enabled) std::memcpy(g.rgb, rgba, sizeof g.rgb);
        } else {
            g.enabled = false;
        }
        bool enabled = g.enabled;
        if (ImGui::Checkbox("Enable test lens", &enabled)) {
            g.enabled = enabled;
            if (enabled && g.model[0] &&
                !port_paint_pack_visor_mask(pack) &&
                !port_lens_get(g.model, nullptr) &&
                !port_paint_lens_builtin(g.model, nullptr)) {
                port_lens_set(g.model, g.uv);
            }
            lens(enabled ? 1 : 0, g.rgb);
        }
        ImGui::SameLine();
        if (ImGui::ColorEdit3("##lens_color", g.rgb, ImGuiColorEditFlags_DisplayHex |
                              ImGuiColorEditFlags_NoInputs)) {
            if (g.enabled) lens(1, g.rgb);
        }
        ImGui::SameLine();
        ImGui::TextUnformatted("Test colour");
    } else {
        ImGui::TextDisabled("Enable the lens from the paint workshop, or with a ;visor=#rrggbb paint rule.");
    }

    const bool has_builtin = port_paint_lens_builtin(g.model, nullptr) != 0;
    if (ImGui::Button("Save")) {
        if (g.model[0]) port_lens_set(g.model, g.uv);
        if (port_lens_save()) std::snprintf(g.message, sizeof g.message, "Saved masks.ini.");
        else std::snprintf(g.message, sizeof g.message, "Could not save masks.ini.");
    }
    ImGui::SameLine();
    if (ImGui::Button("Revert")) {
        port_lens_load();
        load_model(g.model);
        std::snprintf(g.message, sizeof g.message, "Reloaded masks.ini.");
    }
    ImGui::SameLine();
    ImGui::BeginDisabled(!has_builtin);
    if (ImGui::Button("Reset to built-in")) {
        port_lens_clear(g.model);
        load_model(g.model);
        std::snprintf(g.message, sizeof g.message, "Cleared; using the built-in table.");
    }
    ImGui::EndDisabled();
    ImGui::SameLine();
    if (ImGui::Button("Copy as C table row")) copy_c_row();

    char path[2048];
    port_lens_path(path, sizeof path);
    ImGui::TextDisabled("File: %s", path);
    if (g.message[0]) ImGui::TextWrapped("%s", g.message);
}

} // namespace

void mask_tuner_draw(const char *model, MaskTunerLensCallback lens)
{
    if (g_focus) {
        ImGui::SetNextItemOpen(true, ImGuiCond_Always);
        g_focus = false;
    }
    if (!ImGui::CollapsingHeader("MASK TUNER", ImGuiTreeNodeFlags_DefaultOpen)) return;
    body(model, lens);
}

void mask_tuner_debug_draw(void)
{
    ImGui::Separator();
    if (g_focus) {
        ImGui::SetNextItemOpen(true, ImGuiCond_Always);
        g_focus = false;
    }
    if (!ImGui::CollapsingHeader("MASK TUNER", ImGuiTreeNodeFlags_DefaultOpen)) return;
    ImGui::SetNextItemWidth(120);
    if (ImGui::InputText("Model", g.model, sizeof g.model, ImGuiInputTextFlags_CharsNoBlank))
        g.loaded = false;
    body(nullptr, nullptr);
}

void mask_tuner_focus(void) { g_focus = true; }
