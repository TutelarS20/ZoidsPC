#include "hud_palette.h"
#include <algorithm>
#include <vector>

namespace {
struct Swatch {
    int level, r, g, b;
};

// Amber plates and borders over near-black panels.
constexpr Swatch amber[] = {
    {0, 0, 0, 0},
    {32, 4, 2, 0},
    {72, 34, 17, 0},
    {140, 127, 64, 0},
    {208, 255, 128, 0},
    {240, 255, 174, 17},
    {255, 255, 190, 48},
};

int mix(int a, int b, int weight, int range)
{
    return (a * (range - weight) + b * weight + range / 2) / range;
}
}

HudColorRamp hud_battle_legends_ramp(HudColorRole role)
{
    switch (role) {
        case HudColorRole::Header: return {bl_palette::gold, bl_palette::orange};
        case HudColorRole::Battle: return {IM_COL32(206, 0, 0, 255), bl_palette::battle};
        default: return {bl_palette::mint, bl_palette::green};
    }
}

HudColorRamp hud_menu_ramp(HudColorRole role)
{
    if (port_config_hud_palette() == PORT_HUD_PALETTE_BATTLE_LEGENDS)
        return hud_battle_legends_ramp(role);
    switch (role) {
        case HudColorRole::Header: return {IM_COL32(255, 218, 60, 255), VS3_GOLD};
        case HudColorRole::Battle: return {IM_COL32(208, 0, 0, 255), IM_COL32(126, 14, 14, 255)};
        default: return {VS3_BLUE, VS3_NAVY};
    }
}

ImU32 hud_palette_color(ImU32 color, int preset)
{
    if (preset != PORT_HUD_PALETTE_BATTLE_LEGENDS || (color & IM_COL32_A_MASK) == 0)
        return color;
    if ((color | IM_COL32_A_MASK) == HUD_XBOX_X) return color;
    const int r = (color >> IM_COL32_R_SHIFT) & 255;
    const int g = (color >> IM_COL32_G_SHIFT) & 255;
    const int b = (color >> IM_COL32_B_SHIFT) & 255;
    const int a = color >> IM_COL32_A_SHIFT;
    const int high = std::max({r, g, b}), low = std::min({r, g, b});
    const int saturation = high - low;
    // Preserve vivid reds, yellows and greens used for warnings and statuses.
    const bool cool = b == high && b > r;
    if ((!cool && saturation > 16) || high == 0 || (low >= 225 && saturation <= 16))
        return color;

    const int tone = (r + g + b + 1) / 3;
    const int warmth = std::min({17, tone / 2, (255 - tone) / 2});
    const int warm_r = tone + warmth, warm_g = tone + warmth / 4, warm_b = tone - warmth;
    if (!cool)
        return IM_COL32(warm_r, warm_g, warm_b, a);

    const auto *upper = std::lower_bound(amber + 1, amber + IM_ARRAYSIZE(amber), high,
                                         [](const Swatch &stop, int value) { return stop.level < value; });
    const auto &lower = *(upper - 1);
    const int t = high - lower.level, span = upper->level - lower.level;
    const int accent = std::clamp((saturation - 6) * 2, 0, 100);
    return IM_COL32(mix(warm_r, mix(lower.r, upper->r, t, span), accent, 100),
                    mix(warm_g, mix(lower.g, upper->g, t, span), accent, 100),
                    mix(warm_b, mix(lower.b, upper->b, t, span), accent, 100), a);
}

void hud_palette_apply(ImDrawList *draw, int preset, unsigned skip_begin, unsigned skip_end)
{
    if (preset == PORT_HUD_PALETTE_DEFAULT || draw->VtxBuffer.empty())
        return;
    const auto *atlas = ImGui::GetIO().Fonts->TexData;
    std::vector<bool> colored(draw->VtxBuffer.Size);
    // Shapes and glyphs use the font atlas. Model previews, portraits and input
    // glyph images have their own textures and keep their original colors.
    for (const auto &cmd : draw->CmdBuffer) {
        if (cmd.UserCallback || cmd.TexRef._TexData != atlas)
            continue;
        for (unsigned i = 0; i < cmd.ElemCount; ++i) {
            const unsigned vertex = cmd.VtxOffset + draw->IdxBuffer[cmd.IdxOffset + i];
            if (colored[vertex] || (vertex >= skip_begin && vertex < skip_end)) continue;
            colored[vertex] = true;
            auto &ink = draw->VtxBuffer[vertex].col;
            ink = hud_palette_color(ink, preset);
        }
    }
}
