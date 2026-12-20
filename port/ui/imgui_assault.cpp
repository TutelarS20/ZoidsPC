#include "../src/localization.h"
#include "imgui_assault.h"
#include "../src/port_ui_game.h"

#include <algorithm>
#include <cmath>

namespace imk {
namespace {

float opacity(float alpha) {
    return std::clamp(alpha, 0.0f, 1.0f);
}

float selected_pulse() {
    return (cosine_pulse(SDL_GetTicks(), 1100u) + 1.0f) * 0.5f;
}

ImU32 lerp_color(ImU32 a, ImU32 b, float t) {
    t = std::clamp(t, 0.0f, 1.0f);
    const auto channel = [t](ImU32 from, ImU32 to, int shift) {
        const float x = static_cast<float>((from >> shift) & 0xffu);
        const float y = static_cast<float>((to >> shift) & 0xffu);
        return static_cast<ImU32>(std::lround(x + (y - x) * t));
    };
    return IM_COL32(channel(a, b, IM_COL32_R_SHIFT),
                    channel(a, b, IM_COL32_G_SHIFT),
                    channel(a, b, IM_COL32_B_SHIFT),
                    channel(a, b, IM_COL32_A_SHIFT));
}

void as_icon(ImDrawList *dl, const LayoutTransform &lt, float cx, float cy,
             float size, AsIcon icon, ImU32 color, ImU32 dark) {
    const float u = size / 10.0f;
    const auto p = [&](float x, float y) { return lt.to_px(cx + (x - 5) * u, cy + (y - 5) * u); };
    const float t = lt.len_px(std::max(1.0f, u * 1.5f));
    const auto quad = [&](float x0, float y0, float x1, float y1, ImU32 c) {
        dl->AddRectFilled(p(x0, y0), p(x1, y1), c);
    };
    switch (icon) {
    case AsIcon::Entry:
        for (int i = 0; i < 3; ++i) {
            const float y = 2.3f + i * 2.7f;
            quad(1.0f, y, 2.5f, y + 1.5f, color);
            quad(3.3f, y + 0.25f, 9.0f, y + 1.25f, color);
        }
        break;
    case AsIcon::Paint:
        // Paint roller with a bent handle.
        quad(.5f,.8f,8.f,4.4f,color);
        quad(8.f,2.f,9.6f,3.f,color);
        quad(8.7f,2.f,9.6f,6.f,color);
        quad(4.2f,5.1f,9.6f,6.f,color);
        quad(3.6f,6.f,5.7f,9.8f,color);
        break;
    case AsIcon::Setting:
        dl->AddCircleFilled(p(5, 5), lt.len_px(size * 0.37f), color, 8);
        for (int i = 0; i < 8; ++i) {
            const float a = i * 3.14159265f / 4.0f;
            const ImVec2 c = p(5 + std::cos(a) * 3.9f, 5 + std::sin(a) * 3.9f);
            const ImVec2 axis(std::cos(a), std::sin(a));
            const ImVec2 side(-std::sin(a), std::cos(a));
            const float r = lt.len_px(u * 0.85f), w = lt.len_px(u * 0.7f);
            dl->AddQuadFilled(ImVec2(c.x-axis.x*r-side.x*w,c.y-axis.y*r-side.y*w),
                              ImVec2(c.x+axis.x*r-side.x*w,c.y+axis.y*r-side.y*w),
                              ImVec2(c.x+axis.x*r+side.x*w,c.y+axis.y*r+side.y*w),
                              ImVec2(c.x-axis.x*r+side.x*w,c.y-axis.y*r+side.y*w), color);
        }
        dl->AddCircleFilled(p(5, 5), lt.len_px(size * 0.14f), dark, 8);
        break;
    case AsIcon::Shop: {
        ImVec2 pts[] = {p(1.5f,4),p(8.5f,4),p(7.7f,9),p(2.3f,9)};
        dl->AddConvexPolyFilled(pts, 4, color);
        dl->AddCircle(p(5,3.6f),lt.len_px(u*1.45f),color,16,t);
        break;
    }
    case AsIcon::Map:
        for(int r=0;r<3;++r) for(int c=0;c<3;++c)
            quad(1+c*3.1f,1+r*3.1f,3.55f+c*3.1f,3.55f+r*3.1f,color);
        break;
    case AsIcon::System:
        quad(1.5f,3,8.5f,9,color); quad(2.5f,1,7.5f,3.4f,color); quad(4,5,6,5.7f,dark);
        break;
    case AsIcon::Battle: {
        dl->AddLine(p(2,1),p(2,9),color,t);
        ImVec2 pts[] = {p(2.4f,1.5f),p(8.5f,2.6f),p(6.7f,4.2f),p(2.4f,4.6f)};
        dl->AddConvexPolyFilled(pts,4,color);
        break;
    }
    case AsIcon::Zoid:
        quad(2.5f,3,7.5f,6.5f,color); quad(6.5f,2,9,4.2f,color);
        quad(3,6,4.3f,9,color); quad(6.2f,6,7.5f,9,color);
        break;
    case AsIcon::Save:
    case AsIcon::Load:
        quad(1.5f,1,8.5f,9,color); quad(6,1,8.5f,3.2f,dark); quad(3,6,7,8,color);
        if(icon==AsIcon::Load) {
            dl->AddLine(p(5,6),p(5,2.1f),dark,t);
            ImVec2 pts[] = {p(3.6f,3.5f),p(5,1.8f),p(6.4f,3.5f)};
            dl->AddConvexPolyFilled(pts,3,dark);
        }
        break;
    case AsIcon::Title: {
        quad(1.5f,1,8.5f,6,color);
        ImVec2 pts[] = {p(2.5f,8.5f),p(5,6.2f),p(7.5f,8.5f)};
        dl->AddConvexPolyFilled(pts,3,color);
        break;
    }
    }
}

} // namespace

static void loading_sweep(ImDrawList *dl, const LayoutTransform &lt, Uint32 now, ImU32 ink, ImU32 light) {
    constexpr float start = 250, end = 990, y = 468;
    const float x = start - 90 + (1182 - start + 180 + 64) * (now % 1500u) / 1500.f;
    dl->AddRectFilled(lt.to_px(start, y - 8), lt.to_px(end, y + 8), ink);
    dl->PushClipRect(lt.to_px(start, y - 36), lt.to_px(end, y + 36), true);
    auto flare = [&](float width, float height, float alpha) {
        const ImU32 peak = scale_alpha(light, alpha), clear = scale_alpha(light, 0);
        dl->AddRectFilledMultiColor(lt.to_px(x - width, y - height), lt.to_px(x, y + height),
                                    clear, peak, peak, clear);
        dl->AddRectFilledMultiColor(lt.to_px(x, y - height), lt.to_px(x + width, y + height),
                                    peak, clear, clear, peak);
    };
    flare(108, 8, 1.f);
    for (int i = 1; i <= 8; ++i)
        flare(24 + 7 * i, 8 + 3 * i, .10f - .01f * i);
    dl->PopClipRect();

    for (int i = 0; i < 3; ++i) {
        const float top = y + 36 * i;
        const float pulse = x - 32 * i;
        auto height = [&](float u) { return top + 64 - std::abs(u) * (u < 0 ? 64 : 68); };
        // Sample both arms so the highlight can pass through the bend.
        ImVec2 v[25];
        for (int j = -12; j <= 12; ++j) {
            const float u = j / 12.f;
            v[j + 12] = lt.to_px(1084 + 98 * u, height(u));
        }
        const int first = dl->VtxBuffer.Size;
        dl->AddPolyline(v, 25, ink, 0, lt.len_px(18));
        if (pulse < end - 120 || pulse > 1290) continue;
        const float center = lt.to_px(pulse, top).x;
        for (int j = first; j < dl->VtxBuffer.Size; ++j) {
            ImDrawVert &vertex = dl->VtxBuffer[j];
            const float intensity = 1.f - std::abs(vertex.pos.x - center) / lt.len_px(108);
            vertex.col = (vertex.col & IM_COL32_A_MASK) |
                         (lerp_color(ink, light, intensity) & ~IM_COL32_A_MASK);
        }
        const float u = std::clamp((pulse - 1084) / 98, -1.f, 1.f);
        const float cx = 1084 + 98 * u;
        const float fade = opacity(1.f - std::abs(cx - pulse) / 64);
        for (int ring = 1; ring <= 8; ++ring)
            dl->AddCircleFilled(lt.to_px(cx, height(u)), lt.len_px(10 + 4 * ring),
                                scale_alpha(light, fade * (.10f - .01f * ring)), 24);
    }
}

void as_battle_loading(ImDrawList *dl, const LayoutTransform &lt, Uint32 now,
                       PortBattleLoad state, int preset) {
    const bool bl = preset == PORT_HUD_PALETTE_BATTLE_LEGENDS;
    const float left = -lt.edge_shift, right = 1440.f + lt.edge_shift;
    const ImU32 dark = bl ? IM_COL32(1, 12, 7, 255) : IM_COL32(2, 8, 14, 255);
    const ImU32 mid = bl ? IM_COL32(3, 52, 30, 255) : IM_COL32(7, 48, 64, 255);
    const ImU32 ink = bl ? IM_COL32(49, 222, 132, 255) : AS_CYAN_HI;
    const ImU32 light = bl ? IM_COL32(178, 255, 188, 255) : IM_COL32(174, 247, 255, 255);
    dl->AddRectFilledMultiColor(lt.to_px(left, 0), lt.to_px(right, 540), dark, dark, mid, mid);
    dl->AddRectFilledMultiColor(lt.to_px(left, 540), lt.to_px(right, 1080), mid, mid, dark, dark);
    as_overlay(dl, lt, now, 1.f);
    loading_sweep(dl, lt, now, ink, light);
    draw_box_text(dl, font_main, 78, "NOW LOADING", lt, 250, 480, 714, 88, AlignH::Left, AS_TEXT);
    const char *status = state == PORT_LOAD_LOCAL ? "LOADING ARENA" :
                         state == PORT_LOAD_WAIT_PEER ? "YOU'RE READY  /  WAITING FOR PARTNER" :
                         "BOTH PLAYERS READY";
    const auto boot = port_frame_boot_progress();
    if (boot.phase == PORT_BOOT_STORY) {
        const char *message = boot.done < 0 ? "READY  /  WAITING FOR PARTNER" :
            !boot.done ? "MISSION MODE  /  WAITING FOR HOST" :
            boot.done == 1 ? "MISSION CLEAR  /  WAITING FOR HOST" : "MISSION FAILED  /  WAITING FOR HOST";
        draw_box_text(dl, font_main, 32, message, lt, 252, 572, 940, 48, AlignH::Left, ink);
    } else if (boot.phase != PORT_BOOT_NONE) {
        const float part = boot.total > 0 ? opacity(float(boot.done) / boot.total) : 0.f;
        const float progress = boot.phase == PORT_BOOT_PAINT ? .45f * part :
                               boot.phase == PORT_BOOT_DATA ? .45f + .05f * part : .5f + .5f * part;
        const char *label = boot.phase == PORT_BOOT_PAINT ? "PAINT" :
                            boot.phase == PORT_BOOT_DATA ? "DATA" : "PORTRAITS";
        char percent[12];
        SDL_snprintf(percent, sizeof percent, "%d%%", int(progress * 100));
        const float tip = 252 + 930 * progress;
        dl->AddRectFilled(lt.to_px(252, 634), lt.to_px(1182, 642), scale_alpha(ink, .24f));
        dl->AddRectFilledMultiColor(lt.to_px(252, 634), lt.to_px(tip, 642), ink, light, light, ink);
        draw_box_text(dl, font_main, 28, port_tr(label), lt, 252, 650, 700, 40, AlignH::Left, light);
        draw_box_text(dl, font_main, 28, percent, lt, 982, 650, 200, 40, AlignH::Right, light);
    } else if (state != PORT_LOAD_SOLO)
        draw_box_text(dl, font_main, 34, status, lt, 252, 572, 716, 48, AlignH::Left, ink);
    as_scan_lines(dl, lt, left, 0, right - left, 1080, .24f, 4, IM_COL32_BLACK);
}

void as_scan_lines(ImDrawList *dl, const LayoutTransform &lt, float x, float y,
                float w, float h, float alpha, float spacing, ImU32 color) {
    if (port_frame_is_battle()) return;
    for (float sy = y; sy < y + h; sy += spacing)
        dl->AddLine(lt.to_px(x, sy), lt.to_px(x + w, sy),
                    scale_alpha(color, alpha), lt.len_px(1));
}

void as_overlay(ImDrawList *dl, const LayoutTransform &lt, Uint32 now_ms, float alpha, bool farm) {
    if (!dl || port_frame_is_battle()) return;
    const bool is_default = port_config_hud_palette() == PORT_HUD_PALETTE_DEFAULT;
    alpha = opacity(alpha);
    const float left = -lt.edge_shift;
    const float right = 1440.0f + lt.edge_shift;
    if (!is_default) {
        dl->AddRectFilledMultiColor(
            lt.to_px(left, 0), lt.to_px(right, 1080),
            scale_alpha(IM_COL32(0, 40, 55, 70), alpha),
            scale_alpha(IM_COL32(0, 40, 55, 70), alpha),
            scale_alpha(IM_COL32(0, 20, 30, 40), alpha),
            scale_alpha(IM_COL32(0, 20, 30, 40), alpha));
    }
    const ImU32 tint = hud_menu_ramp(HudColorRole::Action).light;
    const ImU32 grid = scale_alpha(tint, alpha * (21.f / 255.f));
    const float first_x = std::floor(left / 90.0f) * 90.0f;
    const int first_ix = static_cast<int>(std::floor(first_x / 90.0f));
    const Uint32 blink_tick = now_ms % 2500u;
    const float blink_phase = static_cast<float>(blink_tick) * (6.2831853f / 2500.0f);
    int ix = first_ix;
    for (float x = first_x; x <= right; x += 90.0f) {
        dl->AddLine(lt.to_px(x, 0), lt.to_px(x, 1080), grid, lt.len_px(1));
        int iy = 0;
        for (float y = 0; y <= 1080; y += 90.0f) {
            const Uint32 hash = static_cast<Uint32>(ix) * 0x9e3779b9u ^
                                static_cast<Uint32>(iy) * 0x85ebca6bu;
            const float phase = blink_phase + static_cast<float>(hash & 0xffffu) *
                                               (6.2831853f / 65536.0f);
            const float blink_alpha = (53.0f + 15.0f * std::sin(phase)) / 255.0f;
            const ImU32 cross = scale_alpha(tint, alpha * blink_alpha);
            dl->AddLine(lt.to_px(x - 8, y), lt.to_px(x + 8, y), cross, lt.len_px(1));
            dl->AddLine(lt.to_px(x, y - 8), lt.to_px(x, y + 8), cross, lt.len_px(1));
            ++iy;
        }
        ++ix;
    }
    for (float y = 0; y <= 1080; y += 90.0f)
        dl->AddLine(lt.to_px(left, y), lt.to_px(right, y), grid, lt.len_px(1));


    if (is_default && !farm) return;
    const ImU32 radar = is_default ? tint : IM_COL32(120, 220, 255, 255);
    const float screen_width = right - left;
    const float seconds = static_cast<float>(now_ms % 31000u) * 0.001f;
    const float base_x[] = {0.12f, 0.38f, 0.66f, 0.9f};
    const float base_y[] = {0.2f, 0.72f, 0.34f, 0.82f};
    const float periods[] = {14.0f, 19.0f, 25.0f, 31.0f};
    const float radii[] = {156.0f, 184.0f, 220.0f, 250.0f};
    for (int i = 0; i < 4; ++i) {
        const float phase = seconds * (6.2831853f / periods[i]) + i * 1.7f;
        const float cx = left + screen_width * base_x[i] + 120.0f * std::sin(phase);
        const float cy = 540.0f + (base_y[i] - 0.5f) * 720.0f +
                         120.0f * std::cos(phase * 0.83f);
        for (int ring = 0; ring < 6; ++ring) {
            const float fraction = static_cast<float>(ring + 1) / 6.0f;
            const ImU32 glow = scale_alpha(is_default && (i & 1) ? VS3_GOLD : radar,
                                           alpha * ((6 - ring) / 255.f));
            dl->AddCircleFilled(lt.to_px(cx, cy), lt.len_px(radii[i] * fraction), glow, 24);
        }
    }

    const Uint32 scan_cycle = now_ms % 7200u;
    if (scan_cycle < 3200u) {
        const float scan_y = -35.0f + 1150.0f * (static_cast<float>(scan_cycle) / 3200.0f);
        const ImU32 clear = scale_alpha(radar, alpha * (0.f / 255.f));
        const ImU32 peak = scale_alpha(radar, alpha * (22.f / 255.f));
        const ImVec2 top = lt.to_px(left, scan_y);
        const ImVec2 middle = lt.to_px(right, scan_y + 35.0f);
        const ImVec2 bottom = lt.to_px(right, scan_y + 70.0f);
        dl->AddRectFilledMultiColor(top, middle, clear, clear, peak, peak);
        dl->AddRectFilledMultiColor(middle, bottom, peak, peak, clear, clear);
    }

    const Uint32 border_tick = now_ms % 4000u;
    const float border_breath = 0.8f + 0.2f * std::sin(
        static_cast<float>(border_tick) * (6.2831853f / 4000.0f));
    dl->AddRect(lt.to_px(left, 0), lt.to_px(right, 1080),
                scale_alpha(radar, alpha * (30.f / 255.f) * border_breath),
                0.0f, 0, 1.0f);
}

void as_header(ImDrawList *dl, const LayoutTransform &lt, const char *text,
               float y, float h, float right, float alpha) {
    if (!dl) return;
    alpha = opacity(alpha);
    const float left = -lt.edge_shift;
    const bool battle_legends = port_config_hud_palette() == PORT_HUD_PALETTE_BATTLE_LEGENDS;
    const auto ramp = hud_menu_ramp(battle_legends ? HudColorRole::Header : HudColorRole::Action);
    const ImU32 light = ramp.light;
    const ImU32 dark = ramp.dark;
    dl->AddRectFilledMultiColor(
        lt.to_px(left, y), lt.to_px(right, y + h),
        scale_alpha(light, alpha), scale_alpha(dark, alpha),
        scale_alpha(dark, alpha), scale_alpha(light, alpha));
    dl->AddRectFilledMultiColor(
        lt.to_px(left, y), lt.to_px(right, y + h * 0.4f),
        scale_alpha(IM_COL32(255, 255, 255, 40), alpha),
        scale_alpha(IM_COL32(255, 255, 255, 40), alpha),
        scale_alpha(IM_COL32(255, 255, 255, 0), alpha),
        scale_alpha(IM_COL32(255, 255, 255, 0), alpha));
    rect(dl, lt, left, y + h - 2, right - left, 2,
         scale_alpha(battle_legends ? IM_COL32(133, 67, 7, 255) : AS_CYAN_DK, alpha));
    if (!font_main || !text) return;
    ImVec2 shadow = lt.to_px(106, y + 4);
    dl->AddText(font_main, lt.len_px(h * 0.62f), shadow,
                scale_alpha(AS_BORDER, alpha * (160.0f / 255.0f)), text);
    draw_box_text(dl, font_main, h * 0.62f, text, lt, 104, y + 2,
                  right - 104, h - 4, AlignH::Left, scale_alpha(AS_TEXT, alpha));
}

void as_bar(ImDrawList *dl, const LayoutTransform &lt, float x, float y,
            float w, float h, const char *label, AsState state, AlignH align,
            float size, float alpha, HudColorRole role) {
    if (!dl) return;
    alpha = opacity(alpha);
    const bool battle_legends = port_config_hud_palette() == PORT_HUD_PALETTE_BATTLE_LEGENDS;
    const auto ramp = hud_menu_ramp(role);
    if (battle_legends) {
        const float fade = alpha * (state == AsState::Disabled ? .55f : 1.f);
        const ImU32 fill = state == AsState::Selected ? ramp.light : ramp.dark;
        rect(dl,lt,x,y,w,h,scale_alpha(fill,fade));
        if (font_main && label) {
            const float tx = align == AlignH::Center ? x+w/2 : align == AlignH::Right ? x+w-20 : x+20;
            draw_label(dl,lt,label,tx,align,y+h/2,size,1,AS_TEXT,IM_COL32_BLACK,fade,2,true,w-40);
        }
        return;
    }
    const ImU32 glow_ink = ramp.light;
    const float pulse = state == AsState::Selected ? selected_pulse() : 0.0f;
    if (state == AsState::Selected) {
        const float glow = 0.45f + 0.55f * pulse;
        const float outer = 6.0f + 2.0f * pulse;
        const float inner = 3.0f + 2.0f * pulse;
        dl->AddRect(lt.to_px(x - inner, y - inner), lt.to_px(x + w + inner, y + h + inner),
                    scale_alpha(glow_ink, alpha * glow * (70.0f / 255.0f)), lt.len_px(2));
        dl->AddRect(lt.to_px(x - outer, y - outer), lt.to_px(x + w + outer, y + h + outer),
                    scale_alpha(glow_ink, alpha * glow * (30.0f / 255.0f)), lt.len_px(2));
    }
    rect(dl, lt, x, y, w, h, scale_alpha(AS_BORDER, alpha));
    const ImU32 top = state == AsState::Selected ? lerp_color(glow_ink, AS_TEXT, 0.18f * pulse)
                     : ramp.dark;
    const ImU32 bottom = ramp.dark;
    const float fill_alpha = alpha * (state == AsState::Disabled ? 0.55f : 1.0f);
    dl->AddRectFilledMultiColor(lt.to_px(x + 2, y + 2), lt.to_px(x + w - 2, y + h - 2),
                                scale_alpha(top, fill_alpha), scale_alpha(top, fill_alpha),
                                scale_alpha(bottom, fill_alpha), scale_alpha(bottom, fill_alpha));
    as_scan_lines(dl, lt, x + 2, y + 3, w - 4, h - 5,
               fill_alpha * (26.0f / 255.0f), 3, IM_COL32(0, 0, 0, 255));
    dl->AddLine(lt.to_px(x + 2, y + 2), lt.to_px(x + w - 2, y + 2),
                scale_alpha(AS_TEXT, alpha * ((state == AsState::Selected ? 90.0f + 100.0f * pulse : 90.0f) / 255.0f)), lt.len_px(1));

    if (!font_main || !label) return;
    float tx = x + 20;
    float tw = w - 40;
    if (align == AlignH::Right) tx = x + 20;
    draw_box_text(dl, font_main, size, label, lt, tx, y + 2, tw, h - 4,
                  align, scale_alpha(role == HudColorRole::Header ? AS_TEXT_DK : AS_TEXT,
                                     alpha * (state == AsState::Disabled ? 0.5f : 1.0f)));
}

void as_tile(ImDrawList *dl, const LayoutTransform &lt, float x, float y,
             float s, AsIcon icon, AsState state, float alpha) {
    if (!dl || s <= 0) return;
    alpha = opacity(alpha);
    const auto ramp = hud_menu_ramp(icon == AsIcon::Battle ? HudColorRole::Battle : HudColorRole::Action);
    const ImU32 bright = ramp.light;
    const ImU32 idle = ramp.dark;
    const float fade = state == AsState::Disabled ? 0.55f : 1.0f;
    const float a = alpha * fade;
    const float pulse = state == AsState::Selected ? selected_pulse() : 0.0f;
    if (state == AsState::Selected) {
        const float glow = 0.45f + 0.55f * pulse;
        const float outer = 6.0f + 2.0f * pulse;
        const float inner = 3.0f + 2.0f * pulse;
        dl->AddRect(lt.to_px(x-inner,y-inner),lt.to_px(x+s+inner,y+s+inner),
                    scale_alpha(bright,alpha*glow*(70.0f/255.0f)),lt.len_px(2));
        dl->AddRect(lt.to_px(x-outer,y-outer),lt.to_px(x+s+outer,y+s+outer),
                    scale_alpha(bright,alpha*glow*(30.0f/255.0f)),lt.len_px(2));
    }
    const ImU32 top = state == AsState::Selected ? lerp_color(bright, AS_TEXT, 0.18f * pulse) : idle;
    const ImU32 bottom = state == AsState::Selected ? lerp_color(idle, AS_TEXT, 0.08f * pulse) : idle;
    const ImU32 shade = IM_COL32((((bottom >> IM_COL32_R_SHIFT) & 0xff) * 7) / 10,
                                 (((bottom >> IM_COL32_G_SHIFT) & 0xff) * 7) / 10,
                                 (((bottom >> IM_COL32_B_SHIFT) & 0xff) * 7) / 10,
                                 (bottom >> IM_COL32_A_SHIFT) & 0xff);
    const ImVec2 tl=lt.to_px(x,y), br=lt.to_px(x+s,y+s);
    dl->AddRectFilled(tl,br,scale_alpha(AS_BORDER,a));
    dl->AddRectFilledMultiColor(lt.to_px(x+2,y+2),lt.to_px(x+s-2,y+s-2),
        scale_alpha(top,a),scale_alpha(top,a),
        scale_alpha(shade,a),scale_alpha(shade,a));
    if (state == AsState::Selected)
        dl->AddLine(lt.to_px(x+2,y+2),lt.to_px(x+s-2,y+2),
                    scale_alpha(AS_TEXT,alpha*((90.0f+100.0f*pulse)/255.0f)),lt.len_px(1));
    dl->AddRect(lt.to_px(x+4,y+4),lt.to_px(x+s-4,y+s-4),
                scale_alpha(bright,a*(160.0f/255.0f)),lt.len_px(2));
    const ImU32 dark = scale_alpha(idle,a);
    as_icon(dl,lt,x+s*0.5f,y+s*0.5f,s*0.55f,icon,scale_alpha(AS_TEXT,a),dark);
}

void as_stair_item(ImDrawList *dl, const LayoutTransform &lt, float x, float y,
                   const char *label, AsIcon icon, AsState state, float alpha, StairStyle style) {
    if (!dl) return;
    as_tile(dl,lt,x,y,style.icon,icon,state,alpha);
    as_bar(dl,lt,x+style.icon+10,y,style.width,style.height,label,state,AlignH::Left,style.font,alpha,
           icon == AsIcon::Battle ? HudColorRole::Battle : HudColorRole::Action);
}

void as_footer(ImDrawList *dl, const LayoutTransform &lt, const char *text, float alpha) {
    if (!dl) return;
    alpha = opacity(alpha);
    const float left = -lt.edge_shift;
    const float right = 1440.0f + lt.edge_shift;
    dl->AddRectFilledMultiColor(
        lt.to_px(left, 944), lt.to_px(right, 1000),
        scale_alpha(IM_COL32(0x0a, 0x2a, 0x33, 150), alpha),
        scale_alpha(IM_COL32(0x0a, 0x2a, 0x33, 150), alpha),
        scale_alpha(IM_COL32(0x06, 0x6a, 0x8c, 150), alpha),
        scale_alpha(IM_COL32(0x06, 0x6a, 0x8c, 150), alpha));
    rect(dl, lt, left, 944, right - left, 2, scale_alpha(AS_CYAN, alpha * (200.0f / 255.0f)));
    rect(dl, lt, left, 998, right - left, 2, scale_alpha(AS_CYAN, alpha * (200.0f / 255.0f)));
    as_scan_lines(dl, lt, left, 946, right - left, 52, alpha * (26.0f / 255.0f),
               3, IM_COL32(0, 0, 0, 255));
    if (font_message && text)
        draw_box_text(dl, font_message, 30, text, lt, 96, 944, right - 112, 56,
                      AlignH::Left, scale_alpha(AS_TEXT, alpha));
}

} // namespace imk
