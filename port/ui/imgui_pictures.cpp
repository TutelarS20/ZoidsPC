#ifdef __ANDROID__
#include "android_menu.h"
#endif
#include "imgui_screens.h"
#include "imgui_vs_layout.h"
#include "imgui_picture_labels.h"
#include "imgui_assault.h"
#include "detail_english.h"
#include "hud_palette.h"
#include "../src/port_game.h"
#include "../src/localization.h"
#include "../include/port_host.h"
#include <cmath>
#include <cstdlib>
#include <set>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace {
struct BackgroundSignature {
    const char *owner;
    unsigned long long hash;
    float u0, v0, u1, v1; // atlas texels in 256ths
};
// Verified shop balance backing patch from the label-trace atlas dump.
// Keep this whitelist exact and add entries only after capture verification.
constexpr BackgroundSignature background_signatures[] = {
    {"shop.footer", picture_labels::menu_hash, 23.0f, 204.0f, 25.0f, 205.0f},
    {"shop.balance", picture_labels::menu_hash, 23.0f, 204.0f, 25.0f, 205.0f},
};

bool matches_background(const PortPicture &p)
{
    if (!p.owner[0] || !p.texture || p.extra_texture[0] || p.extra_texture[1] ||
        p.vertices != 4 || p.additive || p.rect.text[0] || p.tev.misc[0] ||
        p.blend_key != 0)
        return false;
    for (const auto &sig : background_signatures) {
        if (sig.hash != p.source_hash || std::string_view(p.owner) != sig.owner)
            continue;
        float u0=1e9f,v0=1e9f,u1=-1e9f,v1=-1e9f;
        for (int i=0;i<p.vertices;++i) {
            u0=std::min(u0,p.mesh[i][2]*256.0f);
            v0=std::min(v0,p.mesh[i][3]*256.0f);
            u1=std::max(u1,p.mesh[i][2]*256.0f);
            v1=std::max(v1,p.mesh[i][3]*256.0f);
        }
        if (std::abs(u0-sig.u0)<0.6f && std::abs(v0-sig.v0)<0.6f &&
            std::abs(u1-sig.u1)<0.6f && std::abs(v1-sig.v1)<0.6f)
            return true;
    }
    return false;
}

ImU32 assault_remap(ImU32 c)
{
    const unsigned r=c&255, g=(c>>8)&255, b=(c>>16)&255, a=c>>24;
    struct Entry { unsigned r,g,b; ImU32 target; };
    const Entry entries[]={
        {255,128,0,imk::AS_CYAN}, {243,140,0,imk::AS_BAR_HI},
        {176,87,0,imk::AS_BAR}, {255,178,28,imk::AS_CYAN_HI},
        {15,235,165,imk::AS_CYAN_HI}, {7,249,173,imk::AS_CYAN_HI},
        {23,142,103,imk::AS_BAR}, {27,147,107,imk::AS_BAR},
        {29,165,126,imk::AS_BAR_HI}
    };
    unsigned best=41;
    ImU32 result=c;
    for (const auto &e:entries) {
        const unsigned d=static_cast<unsigned>(std::abs(static_cast<int>(r)-static_cast<int>(e.r))+
            std::abs(static_cast<int>(g)-static_cast<int>(e.g))+
            std::abs(static_cast<int>(b)-static_cast<int>(e.b)));
        if (d<=40 && d<best) {
            best=d;
            result=(e.target&0x00ffffffu)|(a<<24);
        }
    }
    return result;
}

bool assault_owner(std::string_view owner)
{
    return owner.rfind("shop",0)==0 || owner.rfind("setting",0)==0 ||
           owner.rfind("detail",0)==0;
}

ImU32 assault_emit_color(std::string_view owner, ImU32 color)
{
    if (port_config_hud_palette() == PORT_HUD_PALETTE_DEFAULT) return color;
    const ImU32 mapped=assault_remap(color);
    static const bool trace=std::getenv("ZOIDS_REMAP_TRACE")!=nullptr;
    static std::set<std::pair<std::string,unsigned>> seen;
    if (trace && mapped!=color &&
        seen.emplace(std::string(owner),static_cast<unsigned>(color)).second)
        SDL_Log("assault remap owner=%.*s color=%08x -> %08x",
                static_cast<int>(owner.size()),owner.data(),
                static_cast<unsigned>(color),static_cast<unsigned>(mapped));
    return mapped;
}
}

void imgui_picture_sampler(const ImDrawList *, const ImDrawCmd *);
void imgui_picture_additive(const ImDrawList *, const ImDrawCmd *);
void imgui_picture_material(const ImDrawList *, const ImDrawCmd *);
ImFont *imgui_picture_body_font();

// The square cache includes transparent padding. Keep a little space at
// the nose and bleed the neck into the right edge without stretching it.
void draw_zoid_face(ImDrawList *dl, void *texture, ImVec2 lo, ImVec2 hi)
{
    // Short co-op rows use the same vertical crop as the solo FARM banners.
    constexpr float max_aspect = 1.82f;
    lo.x = std::max(lo.x, hi.x - max_aspect * (hi.y - lo.y));
    constexpr float left = .025f, right = .895f;
    const float half_h = .5f * (right-left) * (hi.y-lo.y) / (hi.x-lo.x);
    dl->AddImage(ImTextureRef((ImTextureID)(intptr_t)texture),lo,hi,
                 {left,.5f-half_h},{right,.5f+half_h});
}

void draw_zoid_thumbnail(ImDrawList *dl, const imk::LayoutTransform &lt, const PortZoidListRow &row,
                         float right, float top, float width, float height)
{
    if (!row.portrait_hash) return;
    if (row.face) {
        if (auto *tex = port_portrait_cache_texture(row.portrait_hash))
            draw_zoid_face(dl, tex, lt.to_px(right-width, top), lt.to_px(right, top+height));
    } else if (auto *tex = port_shop_portrait_texture(row.portrait_hash)) {
        const float left = right - (width + height) / 2;
        dl->AddImage(ImTextureRef((ImTextureID)(intptr_t)tex),
                     lt.to_px(left, top), lt.to_px(left+height, top+height));
    }
}

bool draw_menu_picture(ImDrawList *dl, const imk::LayoutTransform &lt, std::string_view owner,
                              float left, float top, float width, float height)
{
    int count;
    const PortPicture *pics = port_frame_pictures(&count);
    float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f;
    for (int i = 0; i < count; ++i) {
        const auto &p = pics[i];
        if (!p.texture || std::string_view(p.owner) != owner)
            continue;
        for (int j = 0; j < 4; ++j) {
            x0 = std::min(x0, p.xy[j][0]);
            y0 = std::min(y0, p.xy[j][1]);
            x1 = std::max(x1, p.xy[j][0]);
            y1 = std::max(y1, p.xy[j][1]);
        }
    }
    if (x1 <= x0 || y1 <= y0)
        return false;
    const float scale = std::min(width / (x1 - x0), height / (y1 - y0));
    const float x = left + (width - (x1 - x0) * scale) * .5f;
    const float y = top + (height - (y1 - y0) * scale) * .5f;
    for (int i = 0; i < count; ++i) {
        const auto &p = pics[i];
        if (!p.texture || std::string_view(p.owner) != owner)
            continue;
        dl->AddCallback(imgui_picture_sampler, p.sampler);
        const ImTextureRef texture((ImTextureID)(intptr_t)p.texture);
        if (p.vertices) {
            dl->PushTexture(texture);
            picture_labels::triangles(p, [&](int a, int b, int c, unsigned) {
                dl->PrimReserve(3, 3);
                for (int index : {a, b, c}) {
                    const auto &v = p.mesh[index];
                    dl->PrimVtx(lt.to_px(x + (v[0] - x0) * scale, y + (v[1] - y0) * scale),
                                {v[2], v[3]}, IM_COL32_WHITE);
                }
            });
            dl->PopTexture();
        } else {
            ImVec2 pos[4], uv[4];
            for (int j = 0; j < 4; ++j) {
                pos[j] = lt.to_px(x + (p.xy[j][0] - x0) * scale, y + (p.xy[j][1] - y0) * scale);
                uv[j] = {p.uv[j][0], p.uv[j][1]};
            }
            dl->AddImageQuad(texture, pos[0], pos[1], pos[2], pos[3], uv[0], uv[1], uv[2], uv[3]);
        }
        dl->AddCallback(ImGui::GetPlatformIO().DrawCallback_ResetRenderState, nullptr);
    }
    return true;
}

namespace {
using namespace imk;

struct TerminalLayout {
    float screen_l, screen_r, screen_h;
    float left, right, bottom, width, footer_y;
    static constexpr float top = 30, header_h = 78, inner_y = top + header_h + 18;

    TerminalLayout(ImDrawList *dl, const LayoutTransform &lt)
    {
        const auto lo = dl->GetClipRectMin(), hi = dl->GetClipRectMax();
        screen_l = (lo.x - lt.x0) / lt.scale;
        screen_r = (hi.x - lt.x0) / lt.scale;
        screen_h = (hi.y - lt.y0) / lt.scale;
        left = screen_l + 32;
        right = screen_r - 32;
        bottom = screen_h - 30;
        width = right - left;
        footer_y = bottom - 78;
    }
};

void terminal_shell(ImDrawList *dl, const LayoutTransform &lt, const TerminalLayout &p,
                    const char *title, const char *status)
{
    const bool bl = bl_palette::active();
    rect(dl, lt, p.screen_l, 0, p.screen_r - p.screen_l, p.screen_h, bl ? IM_COL32_BLACK : IM_COL32(3, 12, 18, 255));
    rect(dl, lt, p.left, p.top, p.width, p.bottom - p.top, bl ? IM_COL32_BLACK : IM_COL32(12, 30, 39, 255));
    border(dl, lt, p.left, p.top, p.width, p.bottom - p.top, 3, AS_CYAN_DK);
    as_bar(dl, lt, p.left + 3, p.top + 3, p.width - 6, p.header_h - 3, nullptr,
           bl ? AsState::Normal : AsState::Selected, AlignH::Left, 0, 1, HudColorRole::Header);
    draw_box_text(dl, ImGui::GetFont(), 36, title, lt, p.left + 28, p.top,
                  p.width - 360, p.header_h, AlignH::Left, AS_TEXT_DK);
    draw_box_text(dl, ImGui::GetFont(), 26, status, lt, p.right - 340, p.top,
                  310, p.header_h, AlignH::Right, AS_TEXT_DK);
}

void terminal_footer(ImDrawList *dl, const LayoutTransform &lt, const TerminalLayout &p, int guides)
{
#ifdef __ANDROID__
    {
        mobile_ui::Canvas ui(dl);
        constexpr int types[]={0,1,2,5};
        constexpr int bits[]={0x100,0x200,0x10,0x20};
        float step=(p.width-24)/std::max(guides,1);
        for (int i=0;i<guides && i<4;++i) {
            float x=p.left+12+i*step, y=p.footer_y+3;
            auto lo=lt.to_px(x,y), hi=lt.to_px(x+step-10,p.bottom);
            as_bar(dl,lt,x,y,step-10,p.bottom-y,nullptr,i==0 ? AsState::Selected : AsState::Normal,
                   AlignH::Center,32,1);
            draw_box_text(dl,font_stats,32,port_tr(guide_caption(types[i])),lt,x,y,
                          step-10,p.bottom-y,AlignH::Center,ui.white);
            android_touch_area(lo,hi,bits[i]);
        }
        return;
    }
#endif
    rect(dl, lt, p.left + 3, p.footer_y + 3, p.width - 6, p.bottom - p.footer_y - 6,
         IM_COL32(14, 41, 52, 255));
    as_scan_lines(dl, lt, p.left + 4, p.footer_y + 6, p.width - 8, p.bottom - p.footer_y - 10,
                  .15f, 4.f, AS_TILE);
    rect(dl, lt, p.left + 3, p.footer_y + 3, p.width - 6, 2, AS_CYAN_DK);
    constexpr int guide[] = {0, 1, 2, 5};
    for (int i = 0; i < guides; ++i) {
        const float x = p.left + 31 + i * ((p.width - 62) / 4);
        guide_icon(dl, lt, x + 32, p.footer_y + 40, guide[i]);
        draw_box_text(dl, ImGui::GetFont(), 23, guide_caption(guide[i]), lt, x + 70, p.footer_y + 4,
                      194, 72, AlignH::Left, AS_TEXT);
    }
}

void terminal_card(ImDrawList *dl, const LayoutTransform &lt, float x, float y, float w, float h, bool active)
{
    const bool battle_legends = port_config_hud_palette() == PORT_HUD_PALETTE_BATTLE_LEGENDS;
#ifdef __ANDROID__
    mobile_ui::Canvas ui(dl);
    auto radius=lt.len_px(std::min(21.f,h*.2f));
    dl->AddRectFilled(lt.to_px(x,y),lt.to_px(x+w,y+h),active ? ui.tile : ui.panel,radius);
    dl->AddRect(lt.to_px(x,y),lt.to_px(x+w,y+h),active ? ui.accent : ui.line,radius,0,lt.len_px(active?4:2));
    return;
#endif
    const ImU32 select = battle_legends ? bl_palette::mint : AS_CYAN_HI;
    const ImU32 fill = battle_legends ? IM_COL32(5, 67, 56, 255) : IM_COL32(14, 58, 72, 255);
    rect(dl, lt, x, y, w, h, active ? fill : battle_legends ? IM_COL32_BLACK : IM_COL32(10, 27, 36, 255));
    border(dl, lt, x, y, w, h, active ? 3 : 1, active ? select : AS_CYAN_DK);
    if (!battle_legends) as_scan_lines(dl, lt, x + 4, y + 4, w - 8, h - 8, .18f, 4.f, AS_TILE);
    if (active)
        rect(dl, lt, x, y, 7, h, select);
}

void terminal_prompt(ImDrawList *dl, const LayoutTransform &lt, const PortTerminalPrompt &prompt,
                     bool preview = false)
{
    if (prompt.on)
        draw_prompt(dl, tw::root("message", lt), prompt.text, prompt.buttons, prompt.yes, preview, 1.f);
}

void terminal_inventory(ImDrawList *dl, const LayoutTransform &lt, const TerminalLayout &p,
                        const PortShopInventory &inventory)
{
    const float w = std::min(p.width - 72, 1160.0f), h = 578;
    const float x = (p.left + p.right - w) * .5f, y = (p.screen_h - h) * .5f;
    terminal_card(dl, lt, x, y, w, h, false);
    as_bar(dl, lt, x + 2, y + 2, w - 4, 54, nullptr, AsState::Selected, AlignH::Left, 0, 1);
    auto *font = ImGui::GetFont();
    draw_box_text(dl, font, 28, "PARTS LIST", lt, x + 24, y + 2,
                  w - 230, 52, AlignH::Left, AS_TEXT_DK);
    if (!inventory.count) {
        draw_box_text(dl, font, 32, "NO PARTS IN INVENTORY", lt, x + 24, y + 66,
                      w - 48, h - 90, AlignH::Center, AS_BAR_HI);
        return;
    }
    char page[24];
    SDL_snprintf(page, sizeof page, "%02d / %02d", inventory.page, inventory.pages);
    draw_box_text(dl, font, 25, page, lt, x + w - 174, y + 2, 150, 52,
                  AlignH::Right, AS_TEXT_DK);
    const float cw = (w - 62) * .5f;
    for (int i = 0; i < inventory.count; ++i) {
        const float cx = x + 22 + (i / 7) * (cw + 18), cy = y + 72 + (i % 7) * 69;
        terminal_card(dl, lt, cx, cy, cw, 58, false);
        draw_label(dl, lt, inventory.rows[i].name, cx + 14, AlignH::Left, cy + 29,
                   25, 0, AS_TEXT, AS_TEXT_DK, 1, 0, false, cw - 90);
        char quantity[16];
        SDL_snprintf(quantity, sizeof quantity, "x%d", inventory.rows[i].quantity);
        draw_box_text(dl, font, 25, quantity, lt, cx + cw - 73, cy, 60, 58,
                      AlignH::Right, AS_CYAN_HI);
    }
}

void draw_shop_buy(ImDrawList *dl, const LayoutTransform &lt, const PortShopBuy *shop)
{
    const TerminalLayout p(dl,lt);
    const float screen_l = p.screen_l, screen_r = p.screen_r, screen_h = p.screen_h;
    const float left = p.left, right = p.right, width = p.width, footer_y = p.footer_y;
    const float inner_y = p.inner_y;
    const float nav_x = left + 18, nav_w = std::clamp(width * .31f, 368.0f, 548.0f);
    const float view_x = nav_x + nav_w + 18, view_w = right - 18 - view_x;
    const float view_h = footer_y - inner_y - 10;
    const float row_y = inner_y + 60;
    const bool menu = shop->home || shop->categories;
    const bool parts = !menu && shop->category != PORT_SHOP_ZOIDS && !shop->choose_zoid;
    const float row_h = (footer_y - 10 - row_y) / (shop->home ? 3 : parts ? 5 : 4);
    const int selected = std::clamp(shop->selected, 0, shop->count - 1);
    ImFont *font = ImGui::GetFont();

    float reveal_top = 0.0f, reveal_bottom = screen_h;
    const bool animating = shop->home && shop->reveal < 1.0f;
    if (animating) {
        const float t = std::clamp(shop->reveal, 0.0f, 1.0f);
        const float eased = t * t * (3.0f - 2.0f * t);
        const float half = std::max(2.0f, screen_h * .5f * eased);
        reveal_top = screen_h * .5f - half;
        reveal_bottom = screen_h * .5f + half;
        dl->PushClipRect(lt.to_px(screen_l, reveal_top), lt.to_px(screen_r, reveal_bottom), true);
    }

    static constexpr const char *categories[] = {
        "ZOIDS", "WEAPON", "OPTION", "SUB PARTS"
    };
    char title[96];
    const char *action = port_tr(shop->selling ? "SELL" : "BUY");
    if (shop->home)
        SDL_strlcpy(title, "SHOP", sizeof title);
    else if (shop->categories)
        SDL_snprintf(title, sizeof title, "%s  /  %s", port_tr("SHOP"), action);
    else
        SDL_snprintf(title, sizeof title, "%s  /  %s %s",
                     port_tr("SHOP"), action, port_tr(categories[shop->category]));
    char balance[40];
    SDL_snprintf(balance, sizeof balance, "%s  %d BP", port_tr("BALANCE"), shop->balance);
    terminal_shell(dl, lt, p, title, balance);

    const bool bl = bl_palette::active();
    rect(dl, lt, nav_x, inner_y, nav_w, view_h, bl ? IM_COL32_BLACK : IM_COL32(5, 18, 25, 255));
    as_bar(dl, lt, nav_x, inner_y, nav_w, 48, nullptr,
           AsState::Normal, AlignH::Left, 0, 1);
    draw_box_text(dl, font, 27, shop->home ? "MENU" : shop->categories ? "CATEGORY" : shop->choose_zoid ? "CHOOSE ZOID" : "LIST",
                  lt, nav_x + 16, inner_y, nav_w - 140, 48, AlignH::Left, AS_TEXT);
    if (!menu && !shop->empty) {
        char page[32];
        SDL_snprintf(page, sizeof page, "%02d / %02d", shop->start + selected + 1, shop->total);
        draw_box_text(dl, font, 24, page, lt, nav_x + 154, inner_y,
                      nav_w - 170, 48, AlignH::Right, AS_TEXT);
    }
    border(dl, lt, nav_x, inner_y, nav_w, view_h, 2, AS_CYAN_DK);

    void *current = parts ? nullptr : port_shop_portrait_texture(
        menu ? shop->featured_hash : shop->rows[selected].portrait_hash);
    for (int row = 0; row < shop->count; ++row) {
        const float y = row_y + row_h * row;
        const bool active = row == selected;
        const float card_w = nav_w - 20;
        const float card_h = row_h - 10;
#ifdef __ANDROID__
        if (menu) android_touch_select(lt.to_px(nav_x+10,y),lt.to_px(nav_x+10+card_w,y+card_h),
                                       TouchPage::Shop,row,active ? 0 : row>selected ? 4 : 8);
        else android_touch_row(lt.to_px(nav_x+10,y),lt.to_px(nav_x+10+card_w,y+card_h),row-selected);
#endif
        const float icon_size = std::min(116.0f, card_h - 8);
        if (bl && menu)
            as_bar(dl, lt, nav_x + 10, y, card_w, card_h, nullptr,
                   active ? AsState::Selected : AsState::Normal, AlignH::Left, 0, 1);
        else
            terminal_card(dl, lt, nav_x + 10, y, card_w, card_h, active);
        const float name_x = nav_x + 31;
        const float name_w = nav_w - (parts || menu ? 0 : icon_size) - 52;
        draw_label(dl, lt, shop->rows[row].name, name_x, AlignH::Left, y + card_h * .5f,
                   menu ? 40 : 28, 0, AS_TEXT, AS_TEXT_DK, 1, bl ? 2 : 0, bl, name_w);

        void *portrait = menu ? nullptr :
            active ? current : port_shop_portrait_texture(shop->rows[row].portrait_hash);
        if (portrait) {
            const float ix = nav_x + nav_w - icon_size - 17;
            const float iy = y + (card_h - icon_size) * .5f;
            dl->AddImage(ImTextureRef((ImTextureID)(intptr_t)portrait),
                         lt.to_px(ix, iy), lt.to_px(ix + icon_size, iy + icon_size));
        }
    }

    rect(dl, lt, view_x, inner_y, view_w, view_h, bl ? IM_COL32_BLACK : IM_COL32(7, 23, 33, 255));
    const float caption_y = inner_y + view_h - 81;
    const float image_y = inner_y + 14;
    dl->PushClipRect(lt.to_px(view_x + 2, image_y),
                     lt.to_px(view_x + view_w - 2, caption_y), true);
    for (float gx = view_x + 44; gx < view_x + view_w; gx += 64)
        rect(dl, lt, gx, image_y, 1, caption_y - image_y, IM_COL32(38, 96, 112, 70));
    for (float gy = image_y + 30; gy < caption_y; gy += 64)
        rect(dl, lt, view_x + 2, gy, view_w - 4, 1, IM_COL32(38, 96, 112, 70));
    if (current) {
        const float size = std::min(view_w - 30, caption_y - image_y);
        const float ix = view_x + (view_w - size) * .5f;
        const float iy = image_y + (caption_y - image_y - size) * .5f;
        dl->AddImage(ImTextureRef((ImTextureID)(intptr_t)current),
                     lt.to_px(ix, iy), lt.to_px(ix + size, iy + size));
    } else if (parts && !shop->empty) {
        draw_menu_picture(dl, lt, "shop.terminal_part", view_x + 48, image_y + 54, view_w - 96,
                       caption_y - image_y - 112);
        if (shop->compatible_zoid[0])
            draw_box_text(dl, font, 24, shop->compatible_zoid, lt, view_x + 24, image_y + 12,
                          view_w - 48, 40, AlignH::Left, AS_CYAN_HI);
        char stock[64];
        SDL_snprintf(stock, sizeof stock, "%s  %d     %s  %d", port_tr("OWNED"), shop->owned, port_tr("EQUIPPED"), shop->equipped);
        draw_box_text(dl, font, 23, stock, lt, view_x + 24, caption_y - 51,
                      view_w - 48, 40, AlignH::Right, AS_TEXT);
    }
    as_scan_lines(dl, lt, view_x + 2, image_y, view_w - 4, caption_y - image_y,
                  .23f, 4.f, AS_BORDER);
    as_scan_lines(dl, lt, view_x + 2, image_y + 2, view_w - 4, caption_y - image_y - 2,
                  .13f, 4.f, AS_TILE);
    dl->PopClipRect();
    rect(dl, lt, view_x, caption_y, view_w, 81, IM_COL32(10, 37, 49, 255));
    as_scan_lines(dl, lt, view_x + 2, caption_y + 4, view_w - 4, 73,
                  .15f, 4.f, AS_TILE);
    rect(dl, lt, view_x, caption_y, view_w, 2, AS_CYAN_DK);
    border(dl, lt, view_x, inner_y, view_w, view_h, 2, AS_CYAN_DK);
    rect(dl, lt, view_x, inner_y, view_w, 4, AS_CYAN);
    if (menu) {
        static constexpr const char *actions[] = {
            "Browse Zoids and parts", "Sell Zoids and parts", "Return to FARM"
        };
        if (shop->featured_zoid[0])
            draw_label(dl, lt, shop->featured_zoid, view_x + 22, AlignH::Left, caption_y + 25,
                       32, 0, AS_TEXT, AS_TEXT_DK, 1, 0, false, view_w - 44);
        static constexpr const char *category_help[] = {
            "Complete Zoids", "Weapons", "Optional equipment", "Sub parts"
        };
        draw_box_text(dl, font, 22, shop->home ? actions[selected] : category_help[selected],
                      lt, view_x + 22, caption_y + 44,
                      view_w - 44, 31, AlignH::Left, AS_CYAN_HI);
    } else {
        draw_label(dl, lt, shop->rows[selected].name, view_x + 22, AlignH::Left, caption_y + 40,
                   34, 0, AS_TEXT, AS_TEXT_DK, 1, 0, false, view_w - (shop->choose_zoid ? 45 : 240));
    }
    char price[32];
    if (!parts && !shop->selling && shop->owned)
        SDL_strlcpy(price, "OWNED", sizeof price);
    else
        SDL_snprintf(price, sizeof price, "%d BP", shop->price);
    if (!menu && !shop->choose_zoid && !shop->empty)
        draw_box_text(dl, font, 30, price, lt, view_x + view_w - 206, caption_y,
                      184, 81, AlignH::Right, AS_CYAN_HI);

    terminal_footer(dl, lt, p, shop->home ? 2 : 4);
    if (animating) {
        dl->PopClipRect();
        rect(dl, lt, left, reveal_top, width, 2, AS_CYAN_HI);
        rect(dl, lt, left, reveal_bottom - 2, width, 2, AS_CYAN_HI);
    }
    if (shop->inventory.page) {
        rect(dl, lt, screen_l, 0, screen_r - screen_l, screen_h, IM_COL32(0, 7, 12, 132));
        terminal_inventory(dl, lt, p, shop->inventory);
    }
    terminal_prompt(dl, lt, shop->prompt);
}

void draw_save_terminal(ImDrawList *dl, const LayoutTransform &lt, const PortSaveTerminal &save)
{
    const TerminalLayout p(dl,lt);
    const char *card = save.card == 1 ? "MEMORY CARD B" : "MEMORY CARD A";
    const auto secondary = bl_palette::active() ? IM_COL32(210,210,210,255) : AS_BAR_HI;
    terminal_shell(dl, lt, p, save.loading ? "SYSTEM  /  LOAD" : "SYSTEM  /  SAVE", card);
    const char *instruction = save.loading ? "SELECT DATA TO LOAD" : "SELECT A SAVE SLOT";
    const char *campaign = save.bl_campaign ? "BATTLE LEGENDS" : "VS III STORY";
    auto *font = ImGui::GetFont();
    const float x = p.left + 18, w = p.width - 36;
    const float row_y = p.inner_y + 58, step = (p.footer_y - row_y - 10) / 4;
    as_bar(dl, lt, x, p.inner_y, w, 46, nullptr, AsState::Normal, AlignH::Left, 0, 1);
    draw_box_text(dl, font, 26, instruction, lt, x + 20, p.inner_y,
                  save.mission ? w * .62f : w - 40, 46, AlignH::Left, AS_TEXT);
    if (save.mission)
        draw_box_text(dl, font, 22, campaign, lt, x + w * .65f, p.inner_y,
                      w * .35f - 20, 46, AlignH::Right, AS_TEXT);
    for (int i = 0; i < 4; ++i) {
        const auto &row = save.rows[i];
        const float y = row_y + step * i, h = step - 10;
        const bool active = save.selected == i;
#ifdef __ANDROID__
        android_touch_row(lt.to_px(x,y),lt.to_px(x+w,y+h),i-save.selected);
#endif
        terminal_card(dl, lt, x, y, w, h, active);
        const float inset = 24, divider = w * .24f;
        const float info_x = x + divider + inset, info_w = w - divider - 2 * inset;
        rect(dl, lt, x + divider, y + 12, 2, h - 24, AS_CYAN_DK);
        char label[32];
        SDL_snprintf(label, sizeof label, "DATA %02d", row.number);
        draw_box_text(dl, font, 35, label, lt, x + inset, y + 12,
                      divider - 2 * inset, h - 24, AlignH::Left, AS_TEXT);
        if (!row.occupied) {
            draw_box_text(dl, font, 28, "NO DATA", lt, info_x, y + 12,
                          info_w, h - 24, AlignH::Left, secondary);
            continue;
        }
        char detail[115];
        if (row.partner[0])
            SDL_snprintf(detail, sizeof detail, "%s  /  %s", row.pilot, row.partner);
        else
            SDL_strlcpy(detail, row.pilot, sizeof detail);
        const float date_w = std::min(224.0f, info_w * .27f);
        draw_box_text(dl, font, 32, detail, lt, info_x, y + 10,
                      info_w - date_w - 12, h * .46f, AlignH::Left, AS_TEXT);
        const int year = row.year >= 100 ? row.year : row.year + 2000;
        SDL_snprintf(detail, sizeof detail, "%04d/%02d/%02d", year, row.month, row.day);
        if (row.year > 0 && row.month > 0 && row.day > 0)
            draw_box_text(dl, font, 25, detail, lt, info_x + info_w - date_w, y + 10,
                          date_w, h * .46f, AlignH::Right, secondary);
        const int seconds = row.seconds;
        SDL_snprintf(detail, sizeof detail, "%s %02d     %s  %02d:%02d:%02d",
                     port_tr(save.mission ? "STAGE" : row.farm ? "FARM" : "BATTLE"), row.stage, port_tr("PLAY TIME"),
                     seconds / 3600, seconds / 60 % 60, seconds % 60);
        const float stats_w = info_w * .34f;
        draw_box_text(dl, font, 26, detail, lt, info_x, y + h * .53f,
                      save.mission ? info_w : info_w - stats_w - 12, h * .35f, AlignH::Left, AS_CYAN_HI);
        if (!save.mission) {
            SDL_snprintf(detail, sizeof detail, "%d ZOIDS     %d BP", row.zoids, row.balance);
            draw_box_text(dl, font, 26, detail, lt, info_x + info_w - stats_w, y + h * .53f,
                          stats_w, h * .35f, AlignH::Right, AS_CYAN_HI);
        }
    }
    terminal_footer(dl, lt, p, 2);
    terminal_prompt(dl, lt, save.prompt);
}

void draw_setting_zoid_list(ImDrawList *dl, const LayoutTransform &lt, const PortSettingZoids &list)
{
    constexpr float width = 394, heading = 40, row_h = 72, icon_size = 64;
    const float x = list.museum ? 1440 + lt.edge_shift - width - 72 : 72 - lt.edge_shift;
    const float y = list.museum ? 232 : 344;
    const float h = heading + list.count * row_h + 6;
    const bool bl = bl_palette::active();
    rect(dl, lt, x, y, width, h, bl ? IM_COL32_BLACK : AS_PANEL);
    border(dl, lt, x, y, width, h, 2, bl ? bl_palette::mint : AS_CYAN_DK);
    as_bar(dl, lt, x, y, width, heading, nullptr, AsState::Normal,
           AlignH::Left, 24, 1.0f, bl ? HudColorRole::Action : HudColorRole::Header);
    auto *font = ImGui::GetFont();
    draw_box_text(dl, font, 24, list.museum ? "ZOID LIST" : "LIST", lt, x + 16, y, 204, heading, AlignH::Left, AS_TEXT);
    char page[32];
    SDL_snprintf(page, sizeof page, "%02d / %02d", list.first + list.selected + 1, list.total);
    draw_box_text(dl, font, 22, page, lt, x + 240, y, 134, heading,
                  AlignH::Right, AS_TEXT);
    for (int i = 0; i < list.count; ++i) {
        const float top = y + heading + 3 + i * row_h;
#ifdef __ANDROID__
        if (list.museum) android_touch_select(lt.to_px(x,top),lt.to_px(x+width,top+row_h),
            TouchPage::Museum,list.first+i,i==list.selected ? 0 : i>list.selected ? 4 : 8);
        else android_touch_row(lt.to_px(x,top),lt.to_px(x+width,top+row_h),i-list.selected);
        terminal_card(dl,lt,x+4,top,width-8,row_h-4,i==list.selected);
#else
        rect(dl, lt, x + 4, top, width - 8, row_h - 4, bl ? IM_COL32_BLACK : IM_COL32(5, 19, 27, 232));
        border(dl, lt, x + 4, top, width - 8, row_h - 4, i == list.selected ? 3 : 1,
               i == list.selected ? (bl ? bl_palette::gold : AS_CYAN_HI) : AS_CYAN_DK);
#endif
        const int owner = list.rows[i].owner;
        const float available = width - icon_size - 31;
        draw_box_text(dl, font, 23, list.rows[i].name, lt, x + 16, top, available - (owner ? 60 : 0),
                      row_h - 4, AlignH::Left, owner ? IM_COL32(160,160,160,255) : AS_TEXT);
        if (owner) {
            char seat[12];
            SDL_snprintf(seat, sizeof seat, "P%d", owner);
            draw_box_text(dl, font, 22, seat, lt, x + 16, top, available, row_h - 4, AlignH::Right, VS3_GOLD);
        }
        draw_zoid_thumbnail(dl, lt, list.rows[i], x + width - 8, top + 2, icon_size, icon_size);
    }
}

const char *detail_parameter(int kind, int row)
{
    static constexpr const char *labels[][9] = {
        {},
        {"DURABILITY (HP)", "MOBILITY (SP)", "DEFENSE (DP)", "COMBAT MOD.", "ARMS MOD.",
         "TURNING", "SENSOR RANGE", "RADAR RANGE", "WEIGHT"},
        {"DURABILITY (HP)", "MOBILITY (SP)", "DEFENSE (DP)", "COMBAT MOD.", "ARMS MOD.",
         "TURNING", "SENSOR RANGE", "RADAR RANGE", "WEIGHT"},
        {"ATTACK (AP)", "MOBILITY (SP)", "ATTACK RANGE", "AMMO", "LOCK-ON COUNT", "WEIGHT"},
        {"ATTACK (AP)", "MOBILITY (SP)", "DEFENSE (DP)", "WEIGHT"},
        {"ARMS", "MOBILITY (SP)", "DEFENSE (DP)", "COMBAT", "TURNING", "SENSOR RANGE",
         "RADAR RANGE", "WEIGHT"},
        {"TURNING", "ARMS", "COMBAT"},
    };
    return row >= 0 && row < 9 && kind >= 1 && kind < 7 ? labels[kind][row] : nullptr;
}

const char *translated_detail(int kind, int id)
{
    if (const char *line = port_detail_translation(kind, id)) return line;
    using namespace detail_english;
    const char *english = kind == 6 ? find(pilots, id) :
                          kind <= 2 ? find(zoids, id) : find(parts, id);
    return english ? english : "No English description is available.";
}

std::string detail_comment(const PortDetailComment &comment, int kind)
{
    if (!SDL_strcmp(port_locale_code(), "ja")) {
        char original[1200];
        port_disc_text(original, sizeof original, comment.text, sizeof comment.text);
        if (*original) return original;
    }
#ifdef _WIN32
    wchar_t wide[400];
    const int length = MultiByteToWideChar(932, 0, comment.text, -1, wide, 400);
    if (length <= 0) return {};
    const std::wstring_view original(wide, length - 1);
    const bool needs_translation = (kind == 6 && comment.source_id == 15) ||
        std::any_of(original.begin(), original.end(), [](wchar_t c) {
            return (c >= 0x3040 && c <= 0x30ff) || (c >= 0x3400 && c <= 0x9fff) ||
                   (c >= 0xff66 && c <= 0xff9f) || c == L'\u2161' ||
                   c == L'\u03b1' || c == L'\u03b2' || c == L'\ufffd';
        });
    if (needs_translation) return translated_detail(kind, comment.source_id);

    const auto padding = [](wchar_t c) {
        return c == L' ' || c == L'\u3000' || c == L'\t' || c == L'\r';
    };
    std::wstring text;
    for (auto input = original; !input.empty();) {
        const auto end = input.find(L'\n');
        auto line = input.substr(0, end);
        while (!line.empty() && padding(line.back())) line.remove_suffix(1);
        while (!line.empty() && padding(line.front())) line.remove_prefix(1);
        if (!line.empty()) {
            if (!text.empty()) text += L'\n';
            for (wchar_t c : line)
                text += c == L'\u3002' ? L'.' : c == L'\u3001' ? L',' : c;
        }
        if (end == input.npos) break;
        input.remove_prefix(end + 1);
    }
    char utf8[1200];
    const int n = WideCharToMultiByte(CP_UTF8, 0, text.data(), static_cast<int>(text.size()),
                                     utf8, sizeof utf8, nullptr, nullptr);
    return std::string(utf8, n);
#else
    // Disc strings are CP932. Patched English records can still contain
    // full-width spaces and punctuation. Never pass CP932 bytes to ImGui.
    if (kind == 6 && comment.source_id == 15)
        return translated_detail(kind, comment.source_id);
    std::string text;
    for (auto p = reinterpret_cast<const unsigned char *>(comment.text); *p; ++p) {
        if (*p < 0x80) text += static_cast<char>(*p);
        else if (*p == 0x81 && p[1] >= 0x40 && p[1] <= 0x42)
            text += " ,."[*++p - 0x40];
        else return translated_detail(kind, comment.source_id);
    }
    return text;
#endif
}

void draw_detail_panel(ImDrawList *dl, const LayoutTransform &lt, const PortDetailHud &detail)
{
    const auto lo = dl->GetClipRectMin(), hi = dl->GetClipRectMax();
    const float left = (lo.x - lt.x0) / lt.scale, right = (hi.x - lt.x0) / lt.scale;
    const float top = (lo.y - lt.y0) / lt.scale, bottom = (hi.y - lt.y0) / lt.scale;
    const bool pilot = detail.kind == 6;
    const float source_x = pilot ? 177.0f : 66.0f, source_y = pilot ? 208.0f : 66.0f;
    const float source_w = 1440 - 2 * source_x, source_h = pilot ? 606.0f : 948.0f;
    const float scale = std::min({1.0f, (right - left - 108) / source_w, (bottom - top - 168) / source_h});
    const float w = source_w * scale, h = source_h * scale;
    const float x = (left + right - w) * .5f, y = (top + bottom - h) * .5f + 18;
    rect(dl, lt, left, top, right - left, bottom - top, IM_COL32(0, 10, 18, 98));
    rect(dl, lt, x, y, w, h, IM_COL32(6, 30, 40, 240));
    as_bar(dl, lt, x, y - 46, w, 46, nullptr, AsState::Normal, AlignH::Left, 0, 1);
    draw_box_text(dl, ImGui::GetFont(), 27, "DETAIL", lt, x + 18, y - 46,
                  w - 240, 46, AlignH::Left, AS_TEXT);
#ifdef __ANDROID__
    draw_box_text(dl, ImGui::GetFont(), 25,
                  android_detail_pinned() ? "TOCA PARA VOLVER" : "SUELTA PARA VOLVER",
                  lt, x + w - 430, y - 46, 410, 46, AlignH::Right, AS_TEXT);
#else
    guide_icon(dl, lt, x + w - 290, y - 23, 2);
    draw_box_text(dl, ImGui::GetFont(), 21, "RELEASE TO RETURN", lt, x + w - 246, y - 46,
                  229, 46, AlignH::Right, AS_TEXT);
#endif
    const auto origin = lt.to_px(x - source_x * scale, y - source_y * scale);
    const LayoutTransform content{lt.len_px(scale), origin.x, origin.y};
    dl->PushClipRect(lt.to_px(x,y), lt.to_px(x + w,y + h), true);
    tw::space(content);
    draw_pictures(dl, tw::root(nullptr,content), PIC_OVERLAY, false, nullptr, nullptr, true);
    rect(dl, lt, x, y, w, h, IM_COL32(40, 165, 200, 24));
    for (int i = 0; i < detail.parameters_count; ++i) {
        const auto &p = detail.parameters[i];
        if (const char *label = detail_parameter(detail.kind, p.row))
            draw_box_text(dl, ImGui::GetFont(), 28, label, content, p.x, p.y - 23,
                          p.width, 46, AlignH::Left, AS_TEXT);
    }
    if (auto *font = imgui_picture_body_font()) {
        for (int i = 0; i < detail.count; ++i) {
            const auto &comment = detail.comments[i];
            const auto text = detail_comment(comment, detail.kind);
            const auto lo = content.to_px(comment.x0, comment.y0);
            const auto hi = content.to_px(comment.x1, comment.y1);
            const float width = hi.x - lo.x, height = hi.y - lo.y;
            if (text.empty() || width <= 0 || height <= 0) continue;
            float size = std::min(content.len_px(34), height);
            while (size > content.len_px(18) &&
                   font->CalcTextSizeA(size, FLT_MAX, width, text.c_str()).y > height)
                size -= content.len_px(1);
            dl->PushClipRect(lo, hi, true);
            dl->AddText(font, size, lo, AS_TEXT, text.c_str(), nullptr, width);
            dl->PopClipRect();
        }
    }
    tw::space(lt);
    dl->PopClipRect();
    border(dl, lt, x, y, w, h, 2, AS_CYAN_DK);
}
}

void draw_detail_hud(ImDrawList *dl, const imk::LayoutTransform &lt)
{
    if (const auto *detail = port_frame_detail_hud())
        draw_detail_panel(dl, lt, *detail);
}

bool draw_game_terminal(ImDrawList *dl, const imk::LayoutTransform &lt)
{
    if (const auto *shop = port_frame_shop_buy()) {
        if (shop->preview)
            terminal_prompt(dl, lt, shop->prompt, true);
        else
            draw_shop_buy(dl, lt, shop);
        return true;
    }
    if (const auto *save = port_frame_save_terminal()) {
        draw_save_terminal(dl, lt, *save);
        return true;
    }
    return false;
}

void draw_pictures(ImDrawList *dl, const imk::LayoutTransform &base, int layer, bool occluded,
                   const imk::LayoutTransform *basis, const PortSaveLoad *saveload, bool detail_only)
{
    int count;
    const PortPicture *pics = port_frame_pictures(&count);
    const bool labels=!PORT_IS_VS3 && port_text_enabled();
    tw::Elements element(dl);
    imk::LayoutTransform lt;
    std::string_view panel_root;
    int previous_group=0;
    int stage_start=-1;
    picture_labels::Group labels_in_group;
    int label_first=0, label_end=0;
    auto finish_stage=[&] {
        if (stage_start<0 || stage_start==dl->VtxBuffer.Size) return;
        ImVec2 lo=dl->VtxBuffer[stage_start].pos, hi=lo;
        for (int j=stage_start+1; j<dl->VtxBuffer.Size; ++j) {
            const auto pos=dl->VtxBuffer[j].pos;
            lo={std::min(lo.x,pos.x),std::min(lo.y,pos.y)};
            hi={std::max(hi.x,pos.x),std::max(hi.y,pos.y)};
        }
        // Submit inside the picture element: its frame takes the same editor
        // and panel transform. Portraits already have a border in their GX art.
        imk::border(dl,lt,(lo.x-lt.x0)/lt.scale,(lo.y-lt.y0)/lt.scale,
                    (hi.x-lo.x)/lt.scale,(hi.y-lo.y)/lt.scale,2,IM_COL32(60,200,240,255));
    };
    for (int i=0; i<count; ++i) {
        const auto &p = pics[i];
        const bool detail_art = p.group == PIC_DETAIL || std::string_view(p.owner) == "detail";
        if (detail_only ? !detail_art : detail_art && port_frame_detail_hud())
            continue;
        const std::string_view remap_owner=p.owner[0]?std::string_view(p.owner):std::string_view(p.name);
        const bool remap_art=assault_owner(remap_owner);
        if (p.layer != layer) continue;
        if (occluded && p.group != PIC_DETAIL && !p.generic) continue;
        if (labels && i>=label_end) {
            label_first=i;
            label_end=i+1;
            if (p.generic) while (label_end<count && pics[label_end].generic==p.generic &&
                                 pics[label_end].layer==layer) ++label_end;
            else if (p.tev.misc[0]) {
                auto path=[](std::string_view name) { return name.substr(0,name.rfind('/')); };
                while (label_end<count && !pics[label_end].generic &&
                       pics[label_end].layer==layer && path(pics[label_end].name)==path(p.name))
                    ++label_end;
            }
            labels_in_group=picture_labels::collect(pics,label_first,label_end);
        }
        std::string_view id(p.owner);
        if (id.find("farm.pilot.") == 0 || id == "shop.terminal_part" || id == "entry.pilot_preview" ||
            id == "entry.player_face" || id == "entry.partner_face" ||
            id == "entry.player_preview" || id == "entry.partner_preview" || id == "mapinfo.stage_preview") continue;
        bool vs = p.group==PIC_SUBTREE && (id=="vs_menu.pilot.0" || id=="vs_menu.pilot.1" ||
                                           id=="vs_menu.zoid.0" || id=="vs_menu.zoid.1");
        const bool stage=p.generic && id=="mapinfo.stage";
        const bool info=stage || (p.generic && id=="mapinfo.info_panel");
        const bool map_text=p.generic && id=="mapinfo.text";
        const bool slot=p.generic && id=="saveload.slot";
        const int slot_row=slot?saveload_slot_at(saveload,(p.xy[0][1]+p.xy[2][1])*.5f):-1;
        const bool slot_pilot=slot_row>=0 && p.rect.text[0] &&
                              p.rect.x0>=saveload->s[slot_row].x+870;
        const bool mission_slots=p.generic && id=="saveload.mission_slots";
        const bool detail=p.generic && id=="detail";
        // Keep GX draw order but don't apply per-transaction anchors or
        // ordinal editor overrides to pieces of a rigid panel.
        const int panel_anchor=p.generic?port_menu_panel_anchor(p.owner):PORT_MENU_SCREEN_PASS;
        const bool rigid=panel_anchor!=PORT_MENU_SCREEN_PASS;
        const bool start_panel=rigid && panel_root!=id;
        const bool first=!p.generic || previous_group!=p.generic;
        previous_group=p.generic;
        if(rigid ? start_panel : first) {
            finish_stage();
            stage_start=stage?dl->VtxBuffer.Size:-1;
            element.end();
            if (info || map_text || slot || mission_slots)
                lt=tw::root(info || map_text?"mapinfo":"saveload",basis?*basis:base,true);
            else
                lt=p.group==PIC_SUBTREE && !vs?tw::root(p.owner,basis?*basis:base):base;
            panel_root=rigid?id:std::string_view{};
        }
        ImVec2 xy[4], uv[4];
        auto project=[&](float x,float y) {
            if(p.side==PIC_STRETCH) x+=(x/720.f-1)*lt.edge_shift;
            return lt.to_px(x,y);
        };
        for (int j=0;j<4;++j) {
            xy[j]=project(p.xy[j][0],p.xy[j][1]);
            uv[j]=p.texture?ImVec2{p.uv[j][0],p.uv[j][1]}:ImGui::GetFontTexUvWhitePixel();
        }
        static constexpr const char *owner[]={"farm.name_box","farm.help_frame","setting.inventory",
                                               "setting.equipment","detail"};
        const char *parent = vs ? vs_layout::column[p.side>0] : p.group==PIC_SUBTREE?p.owner:owner[p.group];
        if (start_panel) {
            std::string key=detail?"detail/modal":mission_slots?"saveload/mission_slots":p.owner;
            std::replace(key.begin(),key.end(),'.','/');
            element.begin_picture(key.c_str(),mission_slots?"saveload":p.owner,0,panel_anchor);
        } else if (first && !rigid) {
            if (info) element.begin_picture(p.name,"mapinfo.info_panel",0,tw::map_anchor(1));
            else if (map_text) element.begin_picture(p.name,"mapinfo",0,tw::map_anchor(p.side));
            else if (slot_row>=0)
                element.begin_picture(p.name,slot_pilot?"saveload.panel_pilot":"saveload.panel_data",slot_row,0);
            else element.begin_picture(p.name,parent,vs?0:std::max(0,p.row),
                                       slot || id=="saveload" || p.side==PIC_STRETCH?0:p.side);
        }
        if(p.rect.text[0]) {
            auto run=p.rect;
            if (slot_row>=0) {
                const auto &row=saveload->s[slot_row];
                run.y0=std::max(run.y0,row.y+44);
                if (slot_pilot && run.mode==0) run.x1=std::min(run.x1,row.x+1221);
            }
            // Mission slot art already contains both date slashes. Keep them
            // visible and put the six dynamic digits in their native cells.
            const bool date=mission_slots && run.font==4 && SDL_strlen(run.text)==8 &&
                            run.text[2]=='/' && run.text[5]=='/';
            draw_rect_text(dl,lt,run,ImGui::GetFont(),imgui_picture_body_font(),date);
            continue;
        }
        if (p.portrait_hash) {
            const bool shop = id.find("shop.zoid_icon/") == 0;
            void *portrait = shop ? port_shop_portrait_texture(p.portrait_hash)
                                  : port_portrait_cache_texture(p.portrait_hash);
            if (portrait) {
                bool first_piece = true;
                for (int j = 0; j < i; ++j)
                    if (pics[j].portrait_hash == p.portrait_hash &&
                        pics[j].layer == p.layer &&
                        std::string_view(pics[j].owner) == p.owner) {
                        first_piece = false;
                        break;
                    }
                if (first_piece) {
                    float x0=1e9f,y0=1e9f,x1=-1e9f,y1=-1e9f;
                    for (int j = i; j < count; ++j) {
                        const auto &q = pics[j];
                        if (q.portrait_hash != p.portrait_hash ||
                            q.layer != p.layer ||
                            std::string_view(q.owner) != p.owner)
                            continue;
                        for (int k=0;k<4;++k) {
                            x0=std::min(x0,q.xy[k][0]); y0=std::min(y0,q.xy[k][1]);
                            x1=std::max(x1,q.xy[k][0]); y1=std::max(y1,q.xy[k][1]);
                        }
                    }
                    const float width=x1-x0, height=y1-y0;
                    const float size = std::min(width, height);
                    if (std::isfinite(size) && size > 1.0f) {
                        const bool banner = p.group == PIC_ENTRY && width > height;
                        const float w = banner ? width : size;
                        const float h = banner ? height : size;
                        x0 += (width - w) * (banner ? 1.f : .5f);
                        y0 += (height - h) * 0.5f;
                        dl->PushClipRect(project(p.clip[0],p.clip[1]),
                                         project(p.clip[2],p.clip[3]),true);
                        const ImVec2 lo=project(x0,y0), hi=project(x0+w,y0+h);
                        if (banner) draw_zoid_face(dl,portrait,lo,hi);
                        else dl->AddImage(ImTextureRef((ImTextureID)(intptr_t)portrait),lo,hi);
                        dl->AddCallback(ImGui::GetPlatformIO().DrawCallback_ResetRenderState,nullptr);
                        dl->PopClipRect();
                    }
                }
                continue;
            }
        }
        float x=p.clip[0], y=p.clip[1], r=p.clip[2], b=p.clip[3];
        if (detail && x<=0 && r>=1440) {
            // Full-frame scissor: the modal's translucent backing extends
            // beyond the 1440 dp design canvas in the native 16:9 view.
            x=-lt.edge_shift;
            r=1440+lt.edge_shift;
        }
        if (vs) {
            float px=vs_layout::picture_x(p.side>0), py=vs_layout::picture_y(id.find(".zoid.")!=id.npos);
            x=std::max(x,px); y=std::max(y,py);
            r=std::min(r,px+vs_layout::picture_w); b=std::min(b,py+vs_layout::picture_h);
        }
        dl->PushClipRect(project(x,y),project(r,b),true);
        if (matches_background(p)) {
            float x0=p.xy[0][0], y0=p.xy[0][1], x1=x0, y1=y0;
            for (int j=1;j<4;++j) {
                x0=std::min(x0,p.xy[j][0]); y0=std::min(y0,p.xy[j][1]);
                x1=std::max(x1,p.xy[j][0]); y1=std::max(y1,p.xy[j][1]);
            }
            static const bool trace=std::getenv("ZOIDS_LABEL_TRACE")!=nullptr;
            if (trace)
                SDL_Log("assault background signature owner=%s hash=%016llx uv=23,204-25,205",
                        p.owner,p.source_hash);
            imk::as_bar(dl,lt,x0,y0,x1-x0,y1-y0,nullptr,imk::AsState::Normal,
                        imk::AlignH::Left,0,1.0f);
            dl->PopClipRect();
            continue;
        }
        const auto mask=labels_in_group.mask.empty()?picture_labels::Group::Mask{}:labels_in_group.mask[i-label_first];
        auto artwork_color = [&](ImU32 ink) {
            if (!remap_art) return ink;
            ink = assault_emit_color(remap_owner, ink);
            // Solid geometry is handled with the rest of the HUD draw list.
            return p.texture ? hud_palette_color(ink, port_config_hud_palette()) : ink;
        };
        if(p.texture) dl->AddCallback(imgui_picture_sampler,p.sampler);
        if(p.tev.misc[0]) dl->AddCallback(imgui_picture_material,(void *)&p);
        else if(p.additive) dl->AddCallback(imgui_picture_additive,nullptr);
        if (p.vertices) {
            dl->PushTexture(p.texture?ImTextureRef((ImTextureID)(intptr_t)p.texture):ImGui::GetIO().Fonts->TexRef);
            picture_labels::triangles(p,[&](int a,int b,int c,unsigned bit) {
                if (mask.omit&bit) return;
                dl->PrimReserve(3,3);
                for (int k:{a,b,c}) {
                    const float *v=p.mesh[k];
                    const ImVec2 texel=(mask.fill&bit)?picture_labels::clean_texel(p.source_hash):
                        p.texture?ImVec2{v[2],v[3]}:ImGui::GetFontTexUvWhitePixel();
                    dl->PrimVtx(project(v[0],v[1]),texel,artwork_color(p.mesh_color[k]));
                }
            });
            dl->PopTexture();
        } else {
            int first=dl->VtxBuffer.Size;
            ImTextureRef tex=p.texture?ImTextureRef((ImTextureID)(intptr_t)p.texture):ImGui::GetIO().Fonts->TexRef;
            dl->AddImageQuad(tex,xy[0],xy[1],xy[2],xy[3],uv[0],uv[1],uv[2],uv[3]);
            for(int j=0;j<4;j++)
                dl->VtxBuffer[first+j].col=artwork_color(p.corner[j]);
        }
        if(p.additive || p.tev.misc[0]) dl->AddCallback(ImGui::GetPlatformIO().DrawCallback_ResetRenderState,nullptr);
        if(p.texture) dl->AddCallback(ImGui::GetPlatformIO().DrawCallback_SetSamplerLinear,nullptr);
        for (const auto &caption:labels_in_group.runs) if (caption.picture==i) {
            auto run=caption.rect;
            if (p.side==PIC_STRETCH) {
                run.x0+=(run.x0/720.f-1)*lt.edge_shift;
                run.x1+=(run.x1/720.f-1)*lt.edge_shift;
            }
            draw_rect_text(dl,lt,run,ImGui::GetFont(),nullptr);
        }
        dl->PopClipRect();
    }
    finish_stage();
    if (layer == PIC_UNDERLAY && !occluded)
        if (const auto *list = port_frame_setting_zoids())
            draw_setting_zoid_list(dl, base, *list);
}
