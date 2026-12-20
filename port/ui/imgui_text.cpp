#ifdef __ANDROID__
#include "android_menu.h"
#endif
#include "imgui_screens.h"
#include <atomic>
#include "imgui_assault.h"
#include "../src/port_game.h"

using namespace imk;
namespace {
// Orbitron hhea ascent - descent, in ems (stb_truetype sizes by line height).
constexpr float orbitron_em = 1.254f;

bool valid_position(float x, float y) {
    return std::isfinite(x) && std::isfinite(y) &&
           std::fabs(x) <= 100000.f && std::fabs(y) <= 100000.f;
}

// RmlUi's nowrap collapses internal whitespace; its uppercase transform is visual only.
std::string caption(const std::string &s) {
    std::string out;
    bool space = false;
    for (char c : s) {
        if (c == ' ' || c == '\t' || c == '\n' || c == '\r') {
            space = !out.empty();
        } else {
            if (space) out += ' ';
            space = false;
            out += c >= 'a' && c <= 'z' ? char(c - 'a' + 'A') : c;
        }
    }
    return out;
}

void button(ImDrawList *dl, const LayoutTransform &lt, const PortButton &b, const char *label,
            bool unframed_tab) {
    float size = b.fs * orbitron_em;
    if (!valid_position(b.x, b.y) || !std::isfinite(b.w) || !std::isfinite(b.h) ||
        !valid_text_size(size)) return;
    bool bare = b.style == 1, tab = b.style == 2;
    float x = b.x, cy = b.y - 2, available = FLT_MAX;
    float left = b.x - b.w/2, top = b.y - b.h/2;
    float edge = tab ? 1.f : 2.f;
    AlignH align = AlignH::Left;
    if (!bare) {
        float inset = edge + (tab ? 0.f : 26.f);
        cy += edge; // line-height h-4 starts inside the border
        available = b.w - 2*inset;
        align = b.align == 1 ? AlignH::Center : b.align == 2 ? AlignH::Right : AlignH::Left;
        if (align == AlignH::Left) x = left + inset;
        if (align == AlignH::Right) x = left + b.w - inset;
    }
    if (!std::isfinite(x) || !std::isfinite(cy) || !std::isfinite(available)) return;
    if (b.style == 0) {
        const int r = (b.rgba >> 24) & 255;
        const int g = (b.rgba >> 16) & 255;
        const int bl = (b.rgba >> 8) & 255;
        const auto state = r + g + bl >= 400 ? AsState::Selected : AsState::Normal;
        imk::as_bar(dl, lt, left, top, b.w, b.h, label, state, align, size,
                    (b.rgba & 255) / 255.0f);
        return;
    }
    if (!bare) {
        ImU32 fill = IM_COL32(b.rgba >> 24, (b.rgba >> 16) & 255, (b.rgba >> 8) & 255, b.rgba & 255);
        rect(dl, lt, left, top, b.w, b.h, fill);
        if (!unframed_tab)
            border(dl, lt, left, top, b.w, b.h, edge, IM_COL32(12,10,10,255));
    }
    draw_label(dl, lt, label, x, align, cy, size, 4,
               COL_WHITE, bare ? IM_COL32(58,22,0,255) : IM_COL32(4,28,20,255), 1, 3, true, available);
}
}

// The game thread owns navigation and confirm, including the workshop row.
static std::atomic<int> setting_pointer{-1};
extern "C" int port_setting_take_pointer(int *confirm) {
    const int event = setting_pointer.exchange(-1);
    *confirm = event >= 0 && (event & 1);
    return event < 0 ? -1 : event / 2;
}

#ifdef __ANDROID__
void android_setting_choose(int row) {
    setting_pointer.store(row*2+1);
}

static void mobile_setting_row(ImDrawList *dl, const PortButton &b, int row) {
    mobile_ui::Canvas ui(dl);
    // The model name and its live stats occupy the gap below ZOIDS.
    bool side=row>=5;
    float x=side ? ui.w-164 : 18, y=side ? 222+(row-5)*52 : row ? 130+(row-1)*50 : 57;
    float w=side ? 148 : 194, h=row ? 46 : 33;
    unsigned rgb=b.rgba>>8;
    bool selected=((rgb>>16)&255)+((rgb>>8)&255)+(rgb&255)>=400;
    ui.bar(x,y,w,h,selected,port_tr(b.label),17);
    android_touch_setting(ui.p(x,y),ui.p(x+w,y+h),row);
}
#endif

static void setting_pointer_input(const LayoutTransform &lt, const PortButton &b, int index) {
    const auto &io = ImGui::GetIO();
    const bool click = ImGui::IsMouseClicked(0);
    if (tw::editing() || (!click && !io.MouseDelta.x && !io.MouseDelta.y)) return;
    const auto lo = lt.to_px(b.x-b.w/2,b.y-b.h/2,-1);
    const auto hi = lt.to_px(b.x+b.w/2,b.y+b.h/2,-1);
    if (ImGui::IsMouseHoveringRect(lo,hi,false))
        setting_pointer.store(index*2 + int(click));
}

void draw_text(ImDrawList *dl, const LayoutTransform &base, const ImGarageFrame &g, Uint32 now,
               const PortSaveLoad *saveload) {
    if (!fresh(g.tick, now)) return;
    tw::Elements e(dl);
    auto space=[&](const char *owner) {
        e.end();
        if (std::string_view(owner)=="mapinfo.info_panel") return tw::root("mapinfo",base,true);
        return tw::root(*owner?owner:nullptr,base);
    };
    bool draw[ImGarageFrame::button_cap] = {};
    bool visited[ImGarageFrame::button_cap] = {};
    for (int i = 0; i < g.button_count; ++i) draw[i] = true;
    for (int i = 0; i < g.button_count; ++i) {
        if (visited[i] || g.buttons[i].style != 2) continue;
        int group[ImGarageFrame::button_cap], count = 0;
        group[count++] = i;
        visited[i] = true;
        for (int j = 0; j < count; ++j) {
            const auto &a = g.buttons[group[j]];
            for (int k = 0; k < g.button_count; ++k) {
                if (visited[k] || g.buttons[k].style != 2) continue;
                const auto &b = g.buttons[k];
                float dx = a.x - b.x, dy = a.y - b.y;
                if (dx*dx + dy*dy <= 4.f) {
                    visited[k] = true;
                    group[count++] = k;
                }
            }
        }
        int winner = group[0];
        for (int j = 1; j < count; ++j) {
            int candidate = group[j];
            if ((g.buttons[candidate].rgba & 0xff) >= (g.buttons[winner].rgba & 0xff))
                winner = candidate;
        }
        for (int j = 0; j < count; ++j)
            if (group[j] != winner) draw[group[j]] = false;
    }
    for (int i = 0; i < g.button_count; ++i) {
        if (!draw[i]) continue;
        const auto &b=g.buttons[i];
        auto lt=space(b.owner);
#ifdef __ANDROID__
        if (g.setting_end-g.setting_first==5 && i>=g.setting_first && i<g.setting_end+2) {
            mobile_setting_row(dl,b,i-g.setting_first);
            continue;
        }
#endif
        if (i>=g.setting_first && i<g.setting_end)
            setting_pointer_input(lt,b,i-g.setting_first);
        auto label=caption(b.label);
        if (std::string_view(b.owner)=="mapinfo.info_panel")
            e.begin_child("button",label,b.owner,0,tw::map_anchor(1));
        else
            e.begin("button",label,b.group);
        button(dl, lt, b, label.c_str(),
               !PORT_IS_VS3 && b.style==2 && std::string_view(b.owner)!="mapinfo.info_panel");
    }
    for (int i = 0; i < g.rect_count; ++i) {
        auto r = g.rects[i];
        const int slot=*r.owner?-1:saveload_slot_at(saveload,(r.y0+r.y1)*.5f);
        auto lt=space(r.owner);
        const char *kind=r.font>=0?"text":"rtext";
        if (slot>=0) {
            const auto &row=saveload->s[slot];
            const float left=row.x+4;
            const bool pilot=r.x0>=left+866;
            if (pilot && r.mode==0) r.x1=std::min(r.x1,left+1222-5);
            r.y0=std::max(r.y0,row.y+25+16+3);
            lt=tw::root("saveload",base,true);
            e.begin_child(kind,r.text,pilot?"saveload.panel_pilot":"saveload.panel_data",slot);
        } else if (std::string_view(r.owner)=="mapinfo.info_panel") {
            e.begin_child(kind,r.text,r.owner,0,tw::map_anchor(1));
        } else {
            e.begin(kind,r.text,r.group==PIC_STRETCH?0:r.group);
        }
        if(r.group==PIC_STRETCH) {
            r.x0+=(r.x0/720.f-1)*lt.edge_shift;
            r.x1+=(r.x1/720.f-1)*lt.edge_shift;
        }
        r.height=e.font(r.height);
        draw_rect_text(dl,lt,r,font_main,font_message);
    }
}

void draw_rect_text(ImDrawList *dl,const LayoutTransform &lt,const PortTextRect &r,
                    ImFont *display,ImFont *body,bool baked_date_separators) {
    ImFont *font = r.font==PORT_FONT_BODY && body ? body : display;
    font = text_font(font, r.text);
    const size_t text_len = std::strlen(r.text);
    bool stat_value = r.font >= 0 && r.font != PORT_FONT_LABEL && text_len > 0 && text_len <= 4;
    for (size_t i=0; stat_value && i<text_len; ++i)
        stat_value = r.text[i]>='0' && r.text[i]<='9';
    if (stat_value) if (auto *stats=imgui_current_stats_font()) font=stats;
    if (!font || !std::isfinite(lt.scale) || lt.scale <= 0 ||
        !valid_position(r.x0,r.y0) || !valid_position(r.x1,r.y1) || r.x1<=r.x0) return;
    const float height=lt.len_px(r.height), w=lt.len_px(r.x1-r.x0);
    const bool model=r.font>=0;
    // Joint glyphs are measured in ink height; OS font sheets in cell height.
    float px=height;
    if (model) {
        auto *h=font->GetFontBaked(48.f)->FindGlyph('H');
        if (h && h->Y1>h->Y0) px=height*.86f*48.f/(h->Y1-h->Y0);
    }
    if (!valid_text_size(px)) return;
    auto *baked=font->GetFontBaked(px);
    float tabular=0;
    for (int c='0';c<='9';++c) tabular=std::max(tabular,baked->GetCharAdvance(c));
    auto advance=[&](unsigned int c) {
        if (baked_date_separators) return c=='/'?w/14.f:w/7.f;
        return c>='0' && c<='9'?tabular:baked->GetCharAdvance(c);
    };
    ImU32 fg=IM_COL32((r.rgba>>24)&255,(r.rgba>>16)&255,(r.rgba>>8)&255,r.rgba&255);
    ImU32 sh=IM_COL32((r.shadow_rgba>>24)&255,(r.shadow_rgba>>16)&255,
                       (r.shadow_rgba>>8)&255,r.shadow_rgba&255);
    ImVec2 pos=lt.to_px(r.x0,r.y0);
    float y=pos.y;
    if (model) {
        if (auto *h=baked->FindGlyph('H')) y+=(height-(h->Y1-h->Y0))*.5f-h->Y0;
    }
    const float shadow=std::clamp(height*.07f,.75f,2.f);
    const bool full=r.clip[0]<=0.1f && r.clip[2]>=1439.9f;
    dl->PushClipRect(lt.to_px(full?-2*lt.edge_shift:r.clip[0],r.clip[1]),
                     lt.to_px(full?1440+2*lt.edge_shift:r.clip[2],r.clip[3]),true);
    if (r.mode == PORT_TEXT_STORY) {
        // Keep the right edge clear of the advance marker. Grow into the
        // empty left margin before wrapping, preserving authored newlines.
        const float margin = lt.to_px(48.f, 0).x;
        const float natural = font->CalcTextSizeA(px, FLT_MAX, 0, r.text).x;
        const float extra = std::clamp(natural + 2.f - w, 0.f, std::max(0.f, pos.x - margin));
        const float wrap = w + extra;
        const float available = height + 3.f * lt.len_px(r.leading);
        while (px > 1.f && font->CalcTextSizeA(px, FLT_MAX, wrap, r.text).y > available + 1.f)
            px = std::max(1.f, px * .95f);
        pos.x -= extra;
        if (sh & IM_COL32_A_MASK)
            dl->AddText(font, px, {pos.x + shadow, pos.y + shadow}, sh, r.text, nullptr, wrap);
        dl->AddText(font, px, pos, fg, r.text, nullptr, wrap);
        dl->PopClipRect();
        return;
    }
    float block_width=0;
    if (r.mode==3) {
        float width=0;
        for (const char *p=r.text; *p;) {
            const auto ch=SDL_StepUTF8(&p,nullptr);
            if (ch=='\n') width=0;
            else block_width=std::max(block_width,width+=advance(ch));
        }
    }
    for (const char *start=r.text; *start;) {
        const char *end=start;
        float width=0;
        while (*end && *end!='\n') width+=advance(SDL_StepUTF8(&end,nullptr));
        const float fit_width=r.mode==3?block_width:width;
        const float sx=fit_width>0?std::min(1.f,w/fit_width):1.f;
        const float align=r.mode==1?.5f:r.mode==2?1.f:0.f;
        float x=pos.x+(w-width*sx)*align;
        if (r.mode==3) x+=(w-block_width*sx)*.5f;
        const int first=dl->VtxBuffer.Size;
        for (const char *next=start; next<end;) {
            const char *p=next;
            const auto ch=SDL_StepUTF8(&next,nullptr);
            const float cell=advance(ch);
            if (baked_date_separators && *p=='/') { x+=cell*sx; continue; }
            const float gx=x+(cell-baked->GetCharAdvance(ch))*sx*.5f;
            const int begin=dl->VtxBuffer.Size;
            if (sh>>24) {
                if (model) {
                    dl->AddText(font,px,{gx-shadow,y},sh,p,next);
                    dl->AddText(font,px,{gx+shadow,y},sh,p,next);
                    dl->AddText(font,px,{gx,y-shadow},sh,p,next);
                }
                dl->AddText(font,px,{gx+shadow,y+shadow},sh,p,next);
            }
            dl->AddText(font,px,{gx,y},fg,p,next);
            for (int i=begin; sx!=1 && i<dl->VtxBuffer.Size; ++i) {
                auto &v=dl->VtxBuffer[i].pos;
                v.x=gx+(v.x-gx)*sx;
            }
            x+=cell*sx;
        }
        tw::text_run(dl,first,pos.x,pos.x+w,std::string_view(start,end-start));
        if (!*end) break;
        start=end+1;
        y+=lt.len_px(r.leading);
    }
    dl->PopClipRect();
}
