#include "imgui_kit.h"
#include "hud_palette.h"
#include "imgui_tweak.h"
#include <cmath>

ImFont *imgui_picture_body_font();

namespace imk {
ImFont *text_font(ImFont *preferred, const char *text) {
    for (auto *p = text; p && *p;) {
        const auto ch = SDL_StepUTF8(&p, nullptr);
        if (ch >= 128 && (!preferred || !preferred->IsGlyphInFont(ch))) {
            if (auto *body = imgui_picture_body_font()) return body;
            break;
        }
    }
    return preferred;
}

ImFont *font_main, *font_message, *font_stats;

static bool finite_pos(ImVec2 pos) {
    return std::isfinite(pos.x) && std::isfinite(pos.y);
}

void scrolling_stripes(ImDrawList *dl, const LayoutTransform &lt, float x, float y, float w, float h,
                       float period, ImU32 base, ImU32 stripe, float speed, Uint64 now,
                       const ImU32 *stops, int stop_count) {
    if (period <= 0 || w <= 0 || h <= 0) return;
    dl->PushClipRect(lt.to_px(x,y), lt.to_px(x+w,y+h), true);
    rect(dl,lt,x,y,w,h,base);
    float phase = float(std::fmod(now * .001 * speed, double(period)));
    if (phase < 0) phase += period;
    for (float dy = phase - period; dy < h; dy += period) {
        if (!stops || stop_count < 2) rect(dl,lt,x,y+dy,w,period*.5f,stripe);
        else for (int i = 0; i+1 < stop_count; ++i) {
            float step = period / (stop_count-1);
            dl->AddRectFilledMultiColor(lt.to_px(x,y+dy+i*step),lt.to_px(x+w,y+dy+(i+1)*step),
                stops[i],stops[i],stops[i+1],stops[i+1]);
        }
    }
    dl->PopClipRect();
}

void plate_screw(ImDrawList *dl, const LayoutTransform &lt, float x, float y) {
    dl->AddCircleFilled(lt.to_px(x,y),lt.len_px(12),IM_COL32(10,7,5,255));
    for (int r = 11; r > 0; --r) {
        float t = (11-r)/10.f;
        float mid = std::min(t/.55f,1.f), hi = std::max((t-.55f)/.45f,0.f);
        ImU32 metal = IM_COL32(int(18+41*mid+79*hi),int(13+35*mid+74*hi),int(9+30*mid+63*hi),255);
        dl->AddCircleFilled(lt.to_px(x-3*t,y-4*t),lt.len_px(r),metal);
    }
    dl->AddLine(lt.to_px(x-6,y+8),lt.to_px(x+8,y-6),IM_COL32(200,122,40,255),lt.len_px(4));
    dl->AddLine(lt.to_px(x-7,y+7),lt.to_px(x+7,y-7),IM_COL32(8,5,4,255),lt.len_px(3));
}

// Multiply a packed ImU32 color's alpha channel by alpha_mul (0..1)
ImU32 scale_alpha(ImU32 col, float alpha_mul) {
    alpha_mul = std::clamp(alpha_mul, 0.0f, 1.0f);
    Uint32 a = (col >> IM_COL32_A_SHIFT) & 0xFFu;
    Uint32 new_a = static_cast<Uint32>(std::lround(static_cast<float>(a) * alpha_mul));
    return (col & ~(0xFFu << IM_COL32_A_SHIFT)) | (new_a << IM_COL32_A_SHIFT);
}

// Triangle wave oscillating between 0.35 and 1.0 every 0.5 seconds (1.0s full period)
float blink_alpha(Uint64 now_ms) {
    Uint64 phase_ms = now_ms % 1000u;
    float t = (phase_ms < 500u)
                  ? (static_cast<float>(phase_ms) / 500.0f)
                  : (static_cast<float>(1000u - phase_ms) / 500.0f);
    return 0.35f + (1.0f - 0.35f) * t;
}

float cosine_pulse(Uint32 now, Uint32 period) {
    return std::cos((now % period) * (6.2831853f / period));
}

// Draw a slanted parallelogram in design units: top edge shifted right by `skew` relative to bottom
void draw_slanted_box(ImDrawList *dl, const LayoutTransform &lt,
                      float ux, float uy, float uw, float uh, float skew,
                      ImU32 fill_col, ImU32 border_col, float border_units,
                      float anchor_dir) {
    // Clockwise quad: top-left, top-right, bottom-right, bottom-left
    ImVec2 p0 = lt.to_px(ux + skew, uy, anchor_dir);
    ImVec2 p1 = lt.to_px(ux + uw + skew, uy, anchor_dir);
    ImVec2 p2 = lt.to_px(ux + uw, uy + uh, anchor_dir);
    ImVec2 p3 = lt.to_px(ux, uy + uh, anchor_dir);

    if ((fill_col >> IM_COL32_A_SHIFT) != 0) {
        dl->AddQuadFilled(p0, p1, p2, p3, fill_col);
    }
    if (border_units > 0.0f && (border_col >> IM_COL32_A_SHIFT) != 0) {
        float thickness = std::max(1.0f, lt.len_px(border_units));
        dl->AddQuad(p0, p1, p2, p3, border_col, thickness);
    }
}

// Compute aligned text position inside a design-unit box
static bool calc_text_pos_in_box(ImFont *font, float font_px, const char *text,
                            const LayoutTransform &lt,
                            float ux, float uy, float uw, float uh,
                            AlignH align, float anchor_dir, ImVec2 &pos) {
    if (!valid_text_size(font_px) || !std::isfinite(ux) || !std::isfinite(uy)) return false;
    ImVec2 box_tl = lt.to_px(ux, uy, anchor_dir);
    float box_w = lt.len_px(uw);
    float box_h = lt.len_px(uh);
    if (!finite_pos(box_tl) || !std::isfinite(box_w) || !std::isfinite(box_h)) return false;
    ImVec2 text_sz = font->CalcTextSizeA(font_px, FLT_MAX, 0.0f, text);

    float px = box_tl.x;
    if (align == AlignH::Center) {
        px = box_tl.x + (box_w - text_sz.x) * 0.5f;
    } else if (align == AlignH::Right) {
        px = box_tl.x + (box_w - text_sz.x);
    }
    float py = box_tl.y + (box_h - text_sz.y) * 0.5f;
    pos = ImVec2(px, py);
    return finite_pos(pos);
}

void draw_box_text(ImDrawList *dl, ImFont *font, float size_units, const char *text,
                   const LayoutTransform &lt,
                   float ux, float uy, float uw, float uh,
                   AlignH align, ImU32 color, float anchor_dir) {
    text = port_tr(text);
    font = text_font(font, text);
    if (!font || !text || !text[0] || !valid_text_size(size_units)) {
        return;
    }
    float font_px = lt.len_px(size_units);
    if (!valid_text_size(font_px)) return;
    font_px = std::max(1.0f, font_px);
    ImVec2 pos;
    if (!calc_text_pos_in_box(font, font_px, text, lt, ux, uy, uw, uh, align, anchor_dir, pos)) return;
    int first=dl->VtxBuffer.Size;
    dl->AddText(font, font_px, pos, color, text);
    float left=lt.to_px(ux,uy,anchor_dir).x;
    tw::text_run(dl,first,left,left+lt.len_px(uw),text);
}

void draw_box_text_outlined(ImDrawList *dl, ImFont *font, float size_units, const char *text,
                             const LayoutTransform &lt,
                            float ux, float uy, float uw, float uh,
                            AlignH align, ImU32 fill_color, ImU32 outline_color,
                            float outline_units, float anchor_dir) {
    text = port_tr(text);
    font = text_font(font, text);
    if (!font || !text || !text[0] || !valid_text_size(size_units)) {
        return;
    }
    float font_px = lt.len_px(size_units), off = lt.len_px(outline_units);
    if (!valid_text_size(font_px) || !std::isfinite(off)) return;
    font_px = std::max(1.0f, font_px);
    off = std::max(1.0f, off);
    ImVec2 pos;
    if (!calc_text_pos_in_box(font, font_px, text, lt, ux, uy, uw, uh, align, anchor_dir, pos)) return;

    int first=dl->VtxBuffer.Size;
    static constexpr float kDirs[8][2] = {
        {-1.0f, -1.0f}, {0.0f, -1.0f}, {1.0f, -1.0f},
        {-1.0f,  0.0f},                {1.0f,  0.0f},
        {-1.0f,  1.0f}, {0.0f,  1.0f}, {1.0f,  1.0f}
    };
    for (const auto &d : kDirs) {
        ImVec2 p(pos.x + d[0] * off, pos.y + d[1] * off);
        if (finite_pos(p)) dl->AddText(font, font_px, p, outline_color, text);
    }
    dl->AddText(font, font_px, pos, fill_color, text);
    float left=lt.to_px(ux,uy,anchor_dir).x;
    tw::text_run(dl,first,left,left+lt.len_px(uw),text);
}

void draw_label(ImDrawList *dl, const LayoutTransform &lt, const char *text,
                float x, AlignH align, float center_y, float size, float spacing,
                ImU32 ink, ImU32 glow, float opacity, float radius, bool outline, float max_width) {
    text = port_tr(text);
    ImFont *font = text_font(font_main, text);
    if (!font || !text || !text[0] || !valid_text_size(size) ||
        !std::isfinite(x) || !std::isfinite(center_y) || !std::isfinite(spacing)) return;
    float px = lt.len_px(size);
    float spacing_px = lt.len_px(spacing);
    ImVec2 origin = lt.to_px(x, center_y - size / 2);
    if (!valid_text_size(px) || !std::isfinite(spacing_px) || !finite_pos(origin)) return;
    if (!std::isfinite(max_width)) max_width = FLT_MAX;
    struct Glyph { const char *begin, *end; float x; };
    Glyph local[32];
    ImVector<Glyph> overflow;
    size_t bytes = SDL_strlen(text);
    if (bytes > 32) overflow.resize(static_cast<int>(bytes));
    Glyph *glyphs = bytes > 32 ? overflow.Data : local;
    int count = 0;
    float width = 0;
    auto *baked=font->GetFontBaked(px);
    float digit=0;
    for (int c='0';c<='9';++c) digit=std::max(digit,baked->GetCharAdvance(c));
    for (const char *p = text; *p;) {
        const char *begin = p;
        SDL_StepUTF8(&p, nullptr);
        if (count) width += spacing_px;
        if (*begin>='0' && *begin<='9') {
            glyphs[count++] = {begin,p,width+(digit-baked->GetCharAdvance(*begin))*.5f};
            width+=digit;
        } else {
            glyphs[count++] = {begin, p, width};
            width += font->CalcTextSizeA(px, FLT_MAX, 0, begin, p).x;
        }
    }
    width += lt.len_px(1); // second ink pass
    if (!std::isfinite(width)) return;
    float sx = max_width == FLT_MAX ? 1.f : std::min(1.f, lt.len_px(max_width) / width);
    if (sx <= 0) return;
    if (align == AlignH::Center) origin.x -= width * sx / 2;
    else if (align == AlignH::Right) origin.x -= width * sx;
    int run_start=dl->VtxBuffer.Size;
    auto pass = [&](float dx, float dy, ImU32 color) {
        for (int i = 0; i < count; ++i) {
            const Glyph &g = glyphs[i];
            float gx = origin.x + (g.x + lt.len_px(dx)) * sx;
            ImVec2 pos(gx, origin.y + lt.len_px(dy));
            if (!finite_pos(pos)) continue;
            int first = dl->VtxBuffer.Size;
            dl->AddText(font, px, pos, color, g.begin, g.end);
            if (sx < 1) {
                for (int v = first; v < dl->VtxBuffer.Size; ++v) {
                    float &x = dl->VtxBuffer[v].pos.x;
                    x = gx + (x - gx) * sx;
                }
            }
        }
    };
    for (int i = 0; i < 8; ++i) {
        float angle = i * 0.78539816f;
        pass(radius * std::cos(angle), radius * std::sin(angle), scale_alpha(glow, opacity * (outline ? 1.f : 0.18f)));
    }
    pass(0, 0, scale_alpha(ink, opacity));
    pass(1, 0, scale_alpha(ink, opacity));
    float available=max_width==FLT_MAX ? width*sx : lt.len_px(max_width);
    float left=lt.to_px(x,center_y).x-available*(align==AlignH::Left?0:align==AlignH::Center?.5f:1);
    tw::text_run(dl,run_start,left,left+available,text);
}

void pad_icon(ImDrawList *dl, const LayoutTransform &lt, float cx, float cy, float size,
              const std::string &style, const std::string &name, float alpha) {
    bool gc = style == "gc", ps = style == "ps", sw = style == "switch";
    ImU32 white = scale_alpha(COL_WHITE,alpha), dark = scale_alpha(IM_COL32(35,39,45,255),alpha);
    auto p = [&](float x, float y) { return lt.to_px(cx+x*size,cy+y*size); };
    auto len = [&](float v) { return lt.len_px(size*v); };
    auto text = [&](const char *label, float em, float width) {
        ImFont *font = font_message ? font_message : font_main;
        float size_units = size * em, px = len(em), max_width = len(width);
        if (!font || !valid_text_size(size_units) || !valid_text_size(px) ||
            !std::isfinite(cx) || !std::isfinite(cy) || !finite_pos(p(0,0))) return;
        float w = font->CalcTextSizeA(px,FLT_MAX,0,label).x;
        if (std::isfinite(max_width) && w > max_width) px *= max_width/w;
        draw_box_text(dl,font,px/lt.scale,label,lt,cx-size,cy-size/2,2*size,size,AlignH::Center,white);
    };
    const auto face = std::string("sewn").find(name);
    if (!style.empty() && name.size() == 1 && face < 4) {
        static constexpr ImU32 colors[] = {IM_COL32(33,151,68,255),IM_COL32(202,47,45,255),
            HUD_XBOX_X,IM_COL32(199,150,18,255)};
        float r = gc && face != 0 ? .4f : .49f;
        ImU32 fill = gc && face >= 2 ? scale_alpha(IM_COL32(111,114,119,255),alpha)
                   : ps || sw ? dark : scale_alpha(colors[face],alpha);
        dl->AddCircleFilled(p(0,0),len(r),fill);
        dl->AddCircle(p(0,0),len(r),white,0,len(.045f));
        if (ps) {
            float t = len(.09f);
            if (face == 0) {
                dl->AddLine(p(-.2f,-.2f),p(.2f,.2f),white,t);
                dl->AddLine(p(.2f,-.2f),p(-.2f,.2f),white,t);
            } else if (face == 1) dl->AddCircle(p(0,0),len(.23f),white,0,t);
            else if (face == 2) dl->AddQuad(p(-.21f,-.21f),p(.21f,-.21f),p(.21f,.21f),p(-.21f,.21f),white,t);
            else dl->AddTriangle(p(0,-.26f),p(.25f,.19f),p(-.25f,.19f),white,t);
        } else {
            char label[] = {(sw ? "BAYX" : "ABXY")[face],0};
            text(label,1.65f*r,.7f);
        }
    } else if (!style.empty() && name.compare(0,2,"dp") == 0) {
        for (int i = 0; i < 4; ++i) {
            static const char *const arms[] = {"dpup","dpdown","dpleft","dpright"};
            float x = i == 2 ? -.32f : i == 3 ? .32f : 0;
            float y = i == 0 ? -.32f : i == 1 ? .32f : 0;
            dl->AddRectFilled(p(x-.17f,y-.17f),p(x+.17f,y+.17f),
                name == arms[i] ? white : scale_alpha(IM_COL32(99,103,109,255),alpha));
        }
        dl->AddRectFilled(p(-.16f,-.16f),p(.16f,.16f),dark);
    } else if (!style.empty() && (name == "leftstick" || name == "rightstick")) {
        dl->AddCircleFilled(p(0,0),len(.45f),dark);
        dl->AddCircle(p(0,0),len(.45f),white,0,len(.08f));
        text(name == "leftstick" ? "L" : "R",.78f,.75f);
    } else {
        const char *label = name.c_str();
        bool pill = false;
        if (!style.empty()) {
            if (name == "leftshoulder") label = ps ? "L1" : sw || gc ? "L" : "LB";
            if (name == "rightshoulder") label = ps ? "R1" : gc ? "Z" : sw ? "R" : "RB";
            if (name == "lefttrigger") label = ps ? "L2" : gc ? "L" : sw ? "ZL" : "LT";
            if (name == "righttrigger") label = ps ? "R2" : gc ? "R" : sw ? "ZR" : "RT";
            pill = name == "start" || name == "back";
            if (pill) label = name == "start" ? "START" : "BACK";
        }
        float half = style.empty() ? std::clamp(float(name.size())*.22f+.14f,.43f,1.06f) : pill ? .8f : .58f;
        float h = pill ? .30f : .42f, rounding = len(pill ? h : .12f);
        dl->AddRectFilled(p(-half,-h),p(half,h),white,rounding);
        dl->AddRectFilled(p(.055f-half,.055f-h),p(half-.055f,h-.055f),dark,rounding);
        text(label,.74f,2*half-.16f);
    }
}

void fade_plate(ImDrawList *dl, const LayoutTransform &lt, float x, float y, float w, float h, ImU32 color) {
    const float stops[] = {x, x + w * .18f, x + w * .82f, x + w};
    const ImU32 colors[] = {0, color, color, 0};
    for (int i = 0; i < 3; ++i)
        dl->AddRectFilledMultiColor(lt.to_px(stops[i], y), lt.to_px(stops[i+1], y+h),
                                    colors[i], colors[i+1], colors[i+1], colors[i]);
}
} // namespace imk
