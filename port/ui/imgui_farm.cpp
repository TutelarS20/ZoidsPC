#include "imgui_screens.h"
#ifdef __ANDROID__
#include "android_menu.h"
#endif
#include "../src/localization.h"
extern "C" void *port_portrait_cache_texture(unsigned long long hash);
#include "../src/port_main_menu.h"
#include "imgui_assault.h"
#include <algorithm>
#include <cmath>
#include <mutex>
#include <atomic>
#include <cstring>
#include <string>
#include <vector>
void imgui_picture_additive(const ImDrawList *,const ImDrawCmd *);

extern "C" int port_paint_gpu(void);
extern "C" int port_pad_recent(void);

namespace {
std::mutex paint_shop_lock;
PortPaintShopView paint_shop_view{};
PortPaintShopCommand paint_shop_command{};
std::atomic<bool> paint_shop_request{false}, paint_shop_available{false}, paint_shop_active{false};
SDL_Window *paint_shop_window;
bool menu_cursor_visible;

void menu_cursor(bool show) {
    if (show == menu_cursor_visible) return;
    menu_cursor_visible = show;
    if (show) SDL_ShowCursor();
    else SDL_HideCursor();
}
struct MenuInput {
    SDL_EventType type;
    int button = 0;
    float x = 0, y = 0;
    ImGuiKey key = ImGuiKey_None;
    bool down = false;
    SDL_Keymod mods = SDL_KMOD_NONE;
    std::string text;
};
std::vector<MenuInput> menu_input_queue;

void send_shop(const PortPaintShopCommand &command)
{
    std::lock_guard<std::mutex> lock(paint_shop_lock);
    if (paint_shop_command.action != PAINT_SHOP_CLOSE)
        paint_shop_command = command;
}

ImGuiKey shop_key(SDL_Keycode key)
{
    if (key >= SDLK_A && key <= SDLK_Z) return ImGuiKey(ImGuiKey_A + key - SDLK_A);
    switch (key) {
    case SDLK_TAB: return ImGuiKey_Tab;
    case SDLK_LEFT: return ImGuiKey_LeftArrow;
    case SDLK_RIGHT: return ImGuiKey_RightArrow;
    case SDLK_UP: return ImGuiKey_UpArrow;
    case SDLK_DOWN: return ImGuiKey_DownArrow;
    case SDLK_RETURN: case SDLK_KP_ENTER: return ImGuiKey_Enter;
    case SDLK_BACKSPACE: return ImGuiKey_Backspace;
    case SDLK_DELETE: return ImGuiKey_Delete;
    case SDLK_HOME: return ImGuiKey_Home;
    case SDLK_END: return ImGuiKey_End;
    default: return ImGuiKey_None;
    }
}
}

extern "C" int port_ui_paint_shop_requested()
{
    return paint_shop_request.exchange(false);
}

extern "C" int port_ui_paint_shop_take(PortPaintShopCommand *command)
{
    std::lock_guard<std::mutex> lock(paint_shop_lock);
    *command = paint_shop_command;
    paint_shop_command = {};
    return command->action != 0;
}

extern "C" void port_ui_paint_shop_publish(const PortPaintShopView *view)
{
    std::lock_guard<std::mutex> lock(paint_shop_lock);
    paint_shop_view = view ? *view : PortPaintShopView{};
    if (!view) paint_shop_command = {};
    paint_shop_active.store(view != nullptr);
}

#ifdef __ANDROID__
bool android_paint_active() { return paint_shop_active.load(); }
#endif

bool menu_ui_event(SDL_Window *window, const SDL_Event &event)
{
    const bool active = paint_shop_active.load();
    // The title menu and FARM config also use this SDL-to-ImGui pointer queue.
    const bool pointer = event.type == SDL_EVENT_MOUSE_MOTION ||
                         event.type == SDL_EVENT_MOUSE_BUTTON_DOWN || event.type == SDL_EVENT_MOUSE_BUTTON_UP;
    const bool menu_pointer = pointer && (port_menu_scene_active() || port_farm_config_active());
    // Desktop mappings can emit mouse events while a stick is held. Keep them
    // out of both the system cursor and the ImGui hover queue.
    if (!active && menu_pointer) {
        if (event.type == SDL_EVENT_MOUSE_MOTION) {
            if (port_pad_recent() || (!event.motion.xrel && !event.motion.yrel)) return true;
            menu_cursor(true);
        } else if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
            menu_cursor(true);
        }
    }
    if (!active && !paint_shop_available.load() && !menu_pointer) return false;
    if (event.type == SDL_EVENT_KEY_DOWN && !event.key.repeat &&
        (event.key.key == SDLK_F6 || (active && event.key.key == SDLK_ESCAPE))) {
        if (active) {
            PortPaintShopCommand close{};
            close.action = PAINT_SHOP_CLOSE;
            send_shop(close);
        } else paint_shop_request.store(true);
        return true;
    }
    MenuInput input{SDL_EventType(event.type)};
    switch (event.type) {
    case SDL_EVENT_MOUSE_MOTION:
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
    case SDL_EVENT_MOUSE_BUTTON_UP: {
        const bool motion = event.type == SDL_EVENT_MOUSE_MOTION;
        if (!motion && event.button.button != SDL_BUTTON_LEFT) {
            if (!menu_pointer || event.button.button != SDL_BUTTON_RIGHT) return active;
            input.button = 1;
        }
        int w, h;
        SDL_GetWindowSize(window, &w, &h);
        input.x = (motion ? event.motion.x : event.button.x) / std::max(1, w);
        input.y = (motion ? event.motion.y : event.button.y) / std::max(1, h);
        break;
    }
    case SDL_EVENT_MOUSE_WHEEL:
        if (!active) return false;
        input.y = event.wheel.y;
        break;
    case SDL_EVENT_KEY_DOWN: case SDL_EVENT_KEY_UP:
        if (!active) return false;
        if (event.key.repeat) return true;
        input.key = shop_key(event.key.key);
        input.down = event.type == SDL_EVENT_KEY_DOWN;
        input.mods = event.key.mod;
        break;
    case SDL_EVENT_TEXT_INPUT:
        if (!active) return false;
        input.text = event.text.text;
        break;
    default: return false;
    }
    std::lock_guard<std::mutex> lock(paint_shop_lock);
    if (menu_input_queue.size() < 512) menu_input_queue.push_back(std::move(input));
    return active;
}

void menu_ui_replay()
{
    if (SDL_IsMainThread() && menu_cursor_visible && !paint_shop_active.load() &&
        (port_pad_recent() || (!port_menu_scene_active() && !port_farm_config_active())))
        menu_cursor(false);
    std::lock_guard<std::mutex> lock(paint_shop_lock);
    auto &io = ImGui::GetIO();
    if (paint_shop_active.load()) io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    for (const auto &in : menu_input_queue) {
        if (in.type == SDL_EVENT_TEXT_INPUT) io.AddInputCharactersUTF8(in.text.c_str());
        else if (in.type == SDL_EVENT_MOUSE_WHEEL) io.AddMouseWheelEvent(0, in.y);
        else if (in.type == SDL_EVENT_KEY_DOWN || in.type == SDL_EVENT_KEY_UP) {
            io.AddKeyEvent(ImGuiMod_Ctrl, (in.mods & SDL_KMOD_CTRL) != 0);
            io.AddKeyEvent(ImGuiMod_Shift, (in.mods & SDL_KMOD_SHIFT) != 0);
            if (in.key != ImGuiKey_None) io.AddKeyEvent(in.key, in.down);
        } else {
            io.AddMousePosEvent(in.x * io.DisplaySize.x, in.y * io.DisplaySize.y);
            if (in.type != SDL_EVENT_MOUSE_MOTION)
                io.AddMouseButtonEvent(in.button, in.type == SDL_EVENT_MOUSE_BUTTON_DOWN);
        }
    }
    menu_input_queue.clear();
}

void paint_shop_set_window(SDL_Window *window) { paint_shop_window = window; }

#ifdef __ANDROID__
namespace {
// Use the same preview and save commands as the desktop editor. Keep the
// centre free for the live model and never require a mouse wheel or keyboard.
void touch_paint(const PortPaintShopView &v, float rgb[8][3], float visor[4],
                 unsigned gear[30], int &mount, bool reset, bool &advanced) {
    mobile_ui::Canvas c(ImGui::GetForegroundDrawList());
    static int swatch, drag, tab;
    static bool applied;
    if (reset) { swatch=tab=0; drag=-1; applied=false; }
    if ((tab==1 && !v.has_visor) || (tab==2 && mount>=30)) tab=0;
    PortPaintShopCommand cmd{};
    auto button=[&](float x,float y,float w,const char *label,bool active=false) {
        c.bar(x,y,w,44,active,label,16);
        return c.tap(x,y,w,44);
    };
    auto cycle=[&](float x,float y,float w,const char *label) {
        c.box(x+46,y,w-92,44,c.panel,0);
        c.label(label,x+49,y+22,w-98,17,c.white,true);
        if (button(x,y,44,"<")) return -1;
        if (button(x+w-44,y,44,">")) return 1;
        return 0;
    };
    const float x=c.w-298;
    c.bar(16,12,258,40,true,"PAINT WORKSHOP",18,HudColorRole::Header);
    if (int d=cycle(16,58,258,v.zoids[v.selected])) {
        cmd.action=PAINT_SHOP_SELECT;
        cmd.selected=(v.selected+v.count+d)%v.count;
    }
    if (button(16,354,124,"VOLVER")) cmd.action=PAINT_SHOP_CLOSE;
    if (v.ready) {
        if (v.palette_count) {
            const char *label=v.palette_index<0 ? "Original" : v.palettes[v.palette_index];
            if (int d=cycle(16,108,258,label)) {
                cmd.action=PAINT_SHOP_PALETTE;
                cmd.selected=v.palette_index<0 ? (d<0 ? v.palette_count-1 : 0) :
                    (v.palette_index+v.palette_count+d)%v.palette_count;
            }
            if (v.palette_mode) {
                const char *modes[]={"","DETALLES","CURVAS","8 TINTES"};
                if (button(16,158,258,modes[v.palette_mode])) {
                    cmd.action=PAINT_SHOP_MODE;
                    cmd.selected=v.palette_mode%3+1;
                }
            }
        }
        if (button(146,354,128,"PRESETS")) advanced=true;
        c.box(x-8,6,290,333,c.panel,0);
        if (button(x,12,90,"ZOID",tab==0)) tab=0;
        if (v.has_visor && button(x+92,12,90,"VISOR",tab==1)) tab=1;
        if (mount<30 && button(x+184,12,90,"ARMAS",tab==2)) tab=2;
        float weapon[3];
        float *color=rgb[swatch];
        if (tab==0) {
            for (int i=0;i<8;++i) {
                float a=x+(i%4)*69,b=63+(i/4)*48;
                auto p=rgb[i];
                c.box(a,b,65,44,ImGui::ColorConvertFloat4ToU32({p[0],p[1],p[2],1}),0,c.line);
                if (i==swatch) {
                    c.dl->AddRect(c.p(a+2,b+2),c.p(a+63,b+42),IM_COL32_BLACK,0,0,4*c.scale);
                    c.dl->AddRect(c.p(a+2,b+2),c.p(a+63,b+42),c.gold,0,0,2*c.scale);
                }
                if (c.tap(a,b,65,44)) swatch=i;
            }
            color=rgb[swatch];
        } else if (tab==1) {
            color=visor;
            if (button(x,65,274,visor[3]>.5f ? "TINTE ACTIVO" : "ACTIVAR TINTE",visor[3]>.5f)) {
                visor[3]=visor[3]>.5f ? 0.f : 1.f;
                cmd.action=PAINT_SHOP_COLORS;
            }
        } else {
            if (int d=cycle(x,64,274,v.mounts[mount])) {
                do { mount=(mount+30+d)%30; } while (!v.mounts[mount][0]);
            }
            if (button(x,113,132,"PALETA")) { gear[mount]=0; cmd.action=PAINT_SHOP_COLORS; }
            if (button(x+136,113,138,"A TODAS")) {
                for (int i=0;i<30;++i) if (v.mounts[i][0]) gear[i]=gear[mount];
                cmd.action=PAINT_SHOP_COLORS;
            }
            for (int i=0;i<3;++i)
                weapon[i]=gear[mount] ? ((gear[mount]>>(16-8*i))&255)/255.f : rgb[0][i];
            color=weapon;
        }
        if (!ImGui::IsMouseDown(0)) drag=-1;
        for (int i=0;i<3;++i) {
            float y=167+54*i;
            if (c.tap(x,y,274,50)) drag=i;
            if (drag==i) {
                color[i]=std::clamp((ImGui::GetIO().MousePos.x-c.p(x+26,y).x)/(197*c.scale),0.f,1.f);
                if (tab==1) visor[3]=1;
                if (tab==2) {
                    gear[mount]=0x1000000;
                    for (int j=0;j<3;++j) gear[mount]|=unsigned(weapon[j]*255+.5f)<<(16-8*j);
                }
                cmd.action=PAINT_SHOP_COLORS;
            }
            float a[3]={color[0],color[1],color[2]};
            a[i]=0;
            ImU32 lo=ImGui::ColorConvertFloat4ToU32({a[0],a[1],a[2],1});
            a[i]=1;
            ImU32 hi=ImGui::ColorConvertFloat4ToU32({a[0],a[1],a[2],1});
            c.dl->AddRectFilledMultiColor(c.p(x+26,y+13),c.p(x+223,y+37),lo,hi,hi,lo);
            float cursor=x+26+197*color[i];
            c.box(cursor-4,y+7,8,36,c.white,0,IM_COL32_BLACK);
            c.label(i==0?"R":i==1?"G":"B",x,y+25,24,16,c.white,true);
            char value[8];
            SDL_snprintf(value,sizeof value,"%d",int(color[i]*255+.5f));
            c.label(value,x+228,y+25,46,16,c.white,true);
        }
        if (button(x,354,274,"APLICAR",true)) cmd.action=PAINT_SHOP_SAVE;
    }
    if (cmd.action) {
        applied=cmd.action==PAINT_SHOP_SAVE;
        memcpy(cmd.rgb,rgb,sizeof cmd.rgb);
        memcpy(cmd.gear,gear,sizeof cmd.gear);
        memcpy(cmd.visor,visor,sizeof cmd.visor);
        send_shop(cmd);
    }
    if ((!v.ready || applied) && v.message[0]) {
        c.box(16,299,258,46,c.panel,0);
        c.label(port_tr(v.message),22,322,246,17,c.white,true,true);
    }
}
}
#endif

void draw_paint_shop(bool setting,
                     ImVec2 origin, ImVec2 extent)
{
    SDL_Window *window = paint_shop_window;
    static unsigned revision;
    static Uint32 opened;
    static bool was_active, had_cursor, started_text;
    static char name[32];
    static float rgb[8][3];
    static float visor[4];
    static unsigned gear[30];
    static int mount, last_zoid;
    PortPaintShopView view;
    {
        std::lock_guard<std::mutex> lock(paint_shop_lock);
        view = paint_shop_view;
    }
    paint_shop_available.store(setting && window);
    const Uint32 now = Uint32(SDL_GetTicks());
    if (view.active && !was_active) {
        opened = now;
        revision = 0;
        last_zoid = -1;
        name[0] = 0;
        if (window) {
            had_cursor = SDL_CursorVisible();
            SDL_ShowCursor();
        }
    } else if (!view.active && was_active && window) {
        if (!had_cursor) SDL_HideCursor();
        if (started_text) SDL_StopTextInput(window);
        started_text = false;
    }
    was_active = view.active != 0;
    if (!view.active) return;
    const float scale = std::clamp(extent.y / 900.f, .7f, 1.5f);
    const float margin = 22 * scale;
    const float right = origin.x + extent.x - margin;
    const ImGuiWindowFlags fixed = ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoMove |
                                   ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse |
                                   ImGuiWindowFlags_NoTitleBar;
#ifdef __ANDROID__
    static bool advanced;
    const bool reset_touch=last_zoid!=view.selected;
    if (reset_touch) advanced=false;
#endif
    if (revision != view.revision) {
        revision = view.revision;
        std::memcpy(gear, view.gear, sizeof gear);
        if (view.selected != last_zoid) {
            last_zoid = view.selected;
            mount = 0;
            while (mount < 30 && !view.mounts[mount][0]) ++mount;
        }
        std::memcpy(rgb, view.rgb, sizeof rgb);
        std::memcpy(visor, view.visor, sizeof visor);
    }
#ifdef __ANDROID__
    if (!advanced) {
        if (started_text && window) {
            SDL_StopTextInput(window);
            started_text=false;
        }
        touch_paint(view,rgb,visor,gear,mount,reset_touch,advanced);
        return;
    }
#endif
    const float reveal = farm_ease(now - opened, 220.f);
    ImGui::SetNextWindowPos(ImVec2(right + 48.f * scale * (1.f - reveal), origin.y + margin),
                            ImGuiCond_Always, ImVec2(1, 0));
    ImGui::SetNextWindowSize(ImVec2(std::min(extent.x * .49f, 418 * scale), extent.y - 2 * margin));
    const bool battle_legends = port_config_hud_palette() == PORT_HUD_PALETTE_BATTLE_LEGENDS;
    const auto action_ramp = hud_battle_legends_ramp(HudColorRole::Action);
    const auto title_ramp = hud_battle_legends_ramp(HudColorRole::Header);
    const ImVec4 action = ImGui::ColorConvertU32ToFloat4(battle_legends ? action_ramp.dark : imk::AS_PANEL);
    const ImVec4 highlight = ImGui::ColorConvertU32ToFloat4(battle_legends ? action_ramp.light : imk::AS_CYAN_DK);
    const ImVec4 border = ImGui::ColorConvertU32ToFloat4(battle_legends ? title_ramp.dark : imk::AS_CYAN_DK);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(16 * scale, 16 * scale));
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(8 * scale, 4 * scale));
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 0.f);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 1.f);
    const ImVec4 background = battle_legends ? ImVec4(.09f, .055f, .026f, .96f)
                                            : ImVec4(.035f, .08f, .10f, .96f);
    ImGui::PushStyleVar(ImGuiStyleVar_Alpha, reveal);
    ImGui::PushStyleColor(ImGuiCol_WindowBg, background);
    ImGui::PushStyleColor(ImGuiCol_PopupBg, background);
    ImGui::PushStyleColor(ImGuiCol_CheckMark, border);
    ImGui::PushStyleColor(ImGuiCol_HeaderActive, highlight);
    ImGui::PushStyleColor(ImGuiCol_NavCursor, border);
    ImGui::PushStyleColor(ImGuiCol_Border, border);
    ImGui::PushStyleColor(ImGuiCol_FrameBg, action);
    ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, highlight);
    ImGui::PushStyleColor(ImGuiCol_FrameBgActive, highlight);
    ImGui::PushStyleColor(ImGuiCol_Header, action);
    ImGui::PushStyleColor(ImGuiCol_HeaderHovered, highlight);
    ImGui::PushStyleColor(ImGuiCol_Button, action);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, highlight);
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, highlight);
    ImGui::PushFont(imk::font_message ? imk::font_message : ImGui::GetFont(), 20.f * scale);
    PortPaintShopCommand command{};
    if (ImGui::Begin("##paint_shop", nullptr, fixed)) {
        auto section = [scale, reveal](const char *label, float height, HudColorRole role) {
            const ImVec2 pos = ImGui::GetCursorScreenPos();
            const float width = ImGui::GetContentRegionAvail().x;
            imk::LayoutTransform local{scale, pos.x, pos.y};
            ImGui::PushFont(imk::font_main ? imk::font_main : ImGui::GetFont(), height * .58f * scale);
            imk::as_bar(ImGui::GetWindowDrawList(), local, 0, 0, width / scale, height, label,
                        imk::AsState::Normal, imk::AlignH::Left, height * .55f, reveal, role);
            ImGui::PopFont();
            ImGui::Dummy(ImVec2(width, height * scale));
        };
#ifdef __ANDROID__
        if (ImGui::Button("<  PAINT WORKSHOP",ImVec2(-1,66*scale))) advanced=false;
        if (!view.ready) ImGui::BeginDisabled();
#else
        section("PAINT WORKSHOP", 44.f, HudColorRole::Header);
        ImGui::Spacing();
        ImGui::SetNextItemWidth(-1);
        const auto paint_label = [&](int index) {
            std::string name(view.zoids[index]);
            int total = 0, copy = 0;
            for (int i = 0; i < view.count; ++i) {
                if (name != view.zoids[i]) continue;
                ++total;
                if (i <= index) ++copy;
            }
            if (total > 1) name += " #" + std::to_string(copy);
            return name;
        };
        if (ImGui::BeginCombo("##zoid", paint_label(view.selected).c_str())) {
            for (int i = 0; i < view.count; ++i) {
                ImGui::PushID(i);
                if (ImGui::Selectable(paint_label(i).c_str(), i == view.selected)) {
                    command.action = PAINT_SHOP_SELECT;
                    command.selected = i;
                }
                ImGui::PopID();
            }
            ImGui::EndCombo();
        }
        // ImGui color widgets use DisabledAlphaBackup even in BeginDisabled(false).
        if (!view.ready) ImGui::BeginDisabled();
        ImGui::Spacing();
        section("PALETTE", 30.f, HudColorRole::Action);
        if (view.palette_count) {
            const bool es = SDL_strcasecmp(port_locale_code(), "es") == 0;
            const char *modes[] = {es ? "Clásico" : "Classic", es ? "Con detalles" : "Full detail",
                                   es ? "Solo curvas" : "Curves only", es ? "8 tintes" : "8 tints"};
            ImGui::SetNextItemWidth(-1);
            if (ImGui::BeginCombo("##palette", view.palette_index >= 0 ?
                                  view.palettes[view.palette_index] : modes[0], ImGuiComboFlags_HeightLargest)) {
                for (int i=0; i<view.palette_count; ++i) {
                    if (ImGui::Selectable(view.palettes[i], i == view.palette_index)) {
                        command.action = PAINT_SHOP_PALETTE;
                        command.selected = i;
                    }
                }
                ImGui::EndCombo();
            }
            if (ImGui::ArrowButton("##prev_palette", ImGuiDir_Left)) {
                command.action = PAINT_SHOP_PALETTE;
                command.selected = (view.palette_index <= 0 ? view.palette_count : view.palette_index) - 1;
            }
            ImGui::SameLine();
            if (view.palette_index >= 0)
                ImGui::Text("%d / %d", view.palette_index + 1, view.palette_count);
            else
                ImGui::Text(es ? "%d paletas" : "%d palettes", view.palette_count);
            ImGui::SameLine();
            if (ImGui::Button(es ? "Siguiente [X / R]" : "Next [X / R]") ||
                (!ImGui::GetIO().WantTextInput && ImGui::IsKeyPressed(ImGuiKey_R, false))) {
                command.action = PAINT_SHOP_PALETTE;
                command.selected = (view.palette_index + 1) % view.palette_count;
            }
            if (view.palette_mode) {
                ImGui::SetNextItemWidth(-1);
                if (ImGui::BeginCombo("##detail", modes[view.palette_mode])) {
                    for (int i=1; i<=3; ++i) {
                        if (ImGui::Selectable(modes[i], i == view.palette_mode)) {
                            command.action = PAINT_SHOP_MODE;
                            command.selected = i;
                        }
                    }
                    ImGui::EndCombo();
                }
            }
        }
        for (int i = 0; i < 8; ++i) {
            if (i % 4 != 0)
                ImGui::SameLine();
            ImGui::BeginGroup();
            ImGui::PushID(i);
            ImGui::ColorButton("##color", ImVec4(rgb[i][0], rgb[i][1], rgb[i][2], 1.f),
                               ImGuiColorEditFlags_NoTooltip, ImVec2(34.f * scale, 34.f * scale));
            if (ImGui::IsItemActivated())
                ImGui::OpenPopup("##picker");
            if (ImGui::BeginPopup("##picker")) {
                if (ImGui::ColorPicker3("##rgb", rgb[i], ImGuiColorEditFlags_NoInputs |
                                        ImGuiColorEditFlags_NoLabel | ImGuiColorEditFlags_NoTooltip))
                    command.action = PAINT_SHOP_COLORS;
                ImGui::EndPopup();
            }
            ImGui::PushFont(imk::font_stats ? imk::font_stats : ImGui::GetFont(), 12.f * scale);
            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 8.f * scale);
            ImGui::Text("%02d", i + 1);
            ImGui::PopFont();
            ImGui::PopID();
            ImGui::EndGroup();
        }
        if (view.has_visor) {
            bool tint = visor[3] > .5f;
            if (ImGui::Checkbox(port_tr("Tint visor"), &tint)) {
                visor[3] = tint ? 1.f : 0.f;
                command.action = PAINT_SHOP_COLORS;
            }
            if (!tint) ImGui::BeginDisabled();
            ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x * .72f);
            if (ImGui::ColorEdit3("Visor", visor, ImGuiColorEditFlags_DisplayHex))
                command.action = PAINT_SHOP_COLORS;
            if (!tint) ImGui::EndDisabled();
        }
        ImGui::Spacing();
        if (mount < 30 && view.mounts[mount][0]) {
            const bool es = SDL_strcasecmp(port_locale_code(), "es") == 0;
            section(es ? "ARMAS" : "WEAPONS", 30.f, HudColorRole::Action);
            ImGui::SetNextItemWidth(-1);
            if (ImGui::BeginCombo("##mount", view.mounts[mount])) {
                for (int i = 0; i < 30; ++i)
                    if (view.mounts[i][0] && ImGui::Selectable(view.mounts[i], mount == i))
                        mount = i;
                ImGui::EndCombo();
            }
            unsigned &value = gear[mount];
            float color[3];
            for (int i=0; i<3; ++i)
                color[i] = value ? ((value >> (16-8*i)) & 255) / 255.f : rgb[0][i];
            ImGui::SetNextItemWidth(-1);
            if (ImGui::ColorEdit3("##weapon_color", color, ImGuiColorEditFlags_DisplayHex |
                                   ImGuiColorEditFlags_NoOptions)) {
                value = 0x1000000;
                for (int i=0; i<3; ++i)
                    value |= unsigned(std::clamp(color[i],0.f,1.f)*255.f+.5f) << (16-8*i);
                command.action = PAINT_SHOP_COLORS;
            }
            if (ImGui::Button(es ? "Usar paleta" : "Follow palette")) {
                value = 0;
                command.action = PAINT_SHOP_COLORS;
            }
            ImGui::SameLine();
            if (ImGui::Button(es ? "Copiar a todas" : "Copy to all")) {
                for (int i=0; i<30; ++i)
                    if (view.mounts[i][0]) gear[i] = value;
                command.action = PAINT_SHOP_COLORS;
            }
            ImGui::TextDisabled("%s", value ? (es ? "Personalizado" : "Custom color") :
                                               (es ? "Paleta del Zoid" : "Zoid palette"));
            ImGui::Spacing();
        }
#endif
        section("PRESETS", 30.f, HudColorRole::Action);
        ImGui::SetNextItemWidth(-1);
        if (ImGui::BeginCombo("##preset", port_tr("Load saved preset"))) {
            for (int i = 0; i < view.preset_count; ++i) {
                ImGui::PushID(i);
                if (ImGui::Selectable(view.presets[i])) {
                    command.action = PAINT_SHOP_PRESET;
                    SDL_strlcpy(command.name, view.presets[i], sizeof command.name);
                    SDL_strlcpy(name, command.name, sizeof name);
                }
                ImGui::PopID();
            }
            if (!view.preset_count) ImGui::TextDisabled("%s", port_tr("No presets saved yet"));
            ImGui::EndCombo();
        }
        ImGui::SetNextItemWidth(-1);
        ImGui::InputTextWithHint("##name", port_tr("Preset name"), name, sizeof name);
        bool existing = false;
        for (int i = 0; i < view.preset_count; ++i)
            existing |= std::strcmp(name, view.presets[i]) == 0;
        const char *apply = SDL_strcasecmp(port_locale_code(), "es") == 0 ? "Aplicar" : "Apply";
        if (ImGui::Button(name[0] ? port_tr(existing ? "Replace and apply" : "Save and apply") : apply)) {
            command.action = PAINT_SHOP_SAVE;
            SDL_strlcpy(command.name, name, sizeof command.name);
        }
        if (!view.ready) ImGui::EndDisabled();
        ImGui::SameLine();
#ifdef __ANDROID__
        if (ImGui::Button("Volver")) advanced=false;
#else
        if (ImGui::Button(port_tr("Back [B / Esc]"))) command.action = PAINT_SHOP_CLOSE;
#endif
        if (existing) ImGui::TextWrapped("%s", port_tr("Only this Zoid will change."));
        if (view.message[0]) ImGui::TextWrapped("%s", port_tr(view.message));
    }
    ImGui::End();
    ImGui::PopFont();
    ImGui::PopStyleColor(14);
    ImGui::PopStyleVar(5);
    if (command.action) {
        std::memcpy(command.gear, gear, sizeof gear);
        std::memcpy(command.rgb, rgb, sizeof rgb);
        std::memcpy(command.visor, visor, sizeof visor);
        send_shop(command);
    }
    if (window) {
        if (ImGui::GetIO().WantTextInput && !SDL_TextInputActive(window))
            started_text = SDL_StartTextInput(window);
        else if (started_text && !ImGui::GetIO().WantTextInput) {
            SDL_StopTextInput(window);
            started_text = false;
        }
    }
}

extern "C" {
#define _Noreturn [[noreturn]]
#include "../src/port.h"
#undef _Noreturn
}

using namespace imk;
namespace {
void plate(ImDrawList *dl, const LayoutTransform &lt, const PortFarm &f, Uint32 now) {
    static const char *const titles[] = {"FARM","ENTRY","SETTING","SHOP","MAP INFO","SYSTEM",
        "ZOIDS SAVE","ZOIDS LOAD","ZOIDS SAVE","ZOIDS LOAD","FARM","SETUP","ZOIDS MUSEUM"};
    auto title = [](int id) { return id >= 0 && id < IM_ARRAYSIZE(titles) ? titles[id] : "FARM"; };
    const float blend = f.title == f.previous_title ? 1.f : farm_ease(now - f.title_tick, 180.f);
    menu_title(dl,lt,now,title(f.title),title(f.previous_title),blend);
}

struct Item { const char *text; };
constexpr AlignH left = AlignH::Left;
constexpr Item items[] = {
    {"ENTRY"},{"SETTING"},{"SHOP"},{"MAP INFO"},{"SYSTEM"},{"BATTLE !"},
    {"CHANGE"},{"PLAYER"},{"PARTNER"},{"SAVE"},{"LOAD"},{"TITLE"}
};
void item(ImDrawList *dl, const LayoutTransform &lt, int joint, int state, float reveal = 1.0f,
          bool mission = false, const char *caption_override = nullptr, bool online = false) {
    static const char *const buttons[]={"farm.entry","farm.setting","farm.shop","farm.map_info","farm.system","farm.battle",
        "farm.change","farm.player","farm.partner","farm.save","farm.load","farm.title","farm.config","farm.room"};
    tw::Elements e(dl);
    e.begin(buttons[joint-1],{},joint >= 10 ? 3 : 2);
    int decoration = dl->VtxBuffer.Size;
    e.include_decoration(decoration);
    const char *caption = caption_override ? caption_override :
                          joint == 6 && mission ? "MISSION !" : items[joint-1].text;
    const bool highlighted = joint >= 10 ? state == 3 :
                             (joint == 8 || joint == 9) ? state == 4 :
                             state == 4 || state == 5;
    const AsState as_state = highlighted ? AsState::Selected : AsState::Normal;
    if (joint >= 10) {
        static const AsIcon icons[] = {AsIcon::Save,AsIcon::Load,AsIcon::Title,AsIcon::Setting,AsIcon::Battle};
        const int i = joint - 10;
        // The editor applies the right-edge anchor after the row is built.
        const float right = (dl->GetClipRectMax().x - lt.x0)/lt.scale - lt.edge_shift - 24;
        const float base_x = std::min(960.0f,right-380);
        const float x = base_x + 104.0f * (1.0f - reveal);
        const float y = 390.0f;
        as_tile(dl,lt,x,y,61,icons[i],as_state,reveal);
        as_bar(dl,lt,x+65,y,315,61,caption,as_state,AlignH::Left,31,reveal);
    } else if (joint >= 2 && joint <= 6) {
        static const AsIcon icons[] = {AsIcon::Setting,AsIcon::Shop,AsIcon::Map,AsIcon::System,AsIcon::Battle};
        const int i = joint - 2;
        const int row = i - (mission && joint >= 4 ? 1 : 0);
#ifdef __ANDROID__
        constexpr StairStyle style{108,404,86,43};
        const float x = 708 + 38*row, y = 235 + 122*row;
#else
        constexpr StairStyle style{};
        const float x = 820 + 40*i - (mission && joint==6 ? 40 : 0), y = 290 + 100*row;
#endif
        as_stair_item(dl,lt,x,y,caption,icons[i],as_state,1.f,style);
    } else if (joint == 1) {
        as_bar(dl,lt,72,(mission || online) ? 344 : 306,394,52,caption,as_state,AlignH::Left,32,1.0f);
    } else if (joint == 7) {
        as_bar(dl,lt,72,358,394,38,caption,as_state,AlignH::Right,24,1.0f);
    } else {
        const float y = joint == 8 ? 396 : 576;
        as_bar(dl,lt,72,y,394,36,caption,as_state,AlignH::Left,24,1.0f,HudColorRole::Header);
    }
}
}

namespace {
void farm_team_entry(ImDrawList *, const LayoutTransform &, const PortOnlineFarmState &, bool);
}

void draw_farm(ImDrawList *dl, const LayoutTransform &lt, const ImSnapshot<PortFarm> &snapshot, Uint32 now) {
    static Uint32 opened;
    static ImVec2 offset[14];
    static constexpr float rest[][2] = {{0,0},{270.1f,333},{1169.9f,333},{1169.9f,396},
        {1169.9f,459},{1169.9f,522},{1169.9f,765},{270.1f,378},{270.1f,414},{270.1f,594},
        {1174.4f,567},{1174.4f,603},{1174.4f,638.9f},{396.1f,108.1f}};
    if (!fresh(snapshot.tick,now) || snapshot.value.screen==PORT_FARM_HIDDEN) return;
    // A headless capture may be the first draw long after the menu opened.
    if (opened != snapshot.first_tick) {
        opened = snapshot.first_tick;
        for (auto &d : offset) d = ImVec2();
    }
    const auto &f = snapshot.value;
    if (f.screen == 6 && port_frame_entry_hud()) return;
    // Retain the last valid projection until the hub disappears, as the document did.
    for (int i = 1; i <= 13; ++i) if (f.pos_ok[i]) {
        offset[i].x = std::round(10*(f.pos[i][0]-rest[i][0]))*.1f;
        offset[i].y = std::round(10*(f.pos[i][1]-rest[i][1]))*.1f;
    }
    auto joint = [&](int i) {
        auto shifted = lt;
        shifted.x0 += lt.len_px(offset[i].x);
        shifted.y0 += lt.len_px(offset[i].y);
        return shifted;
    };
    int first = dl->VtxBuffer.Size;
    Uint32 elapsed = now-opened;
    const float plate_reveal = farm_plate_reveal(f, now);
    if (plate_reveal > 0.0f) {
        auto title = lt;
        title.x0 -= lt.len_px(136.0f * (1.0f - plate_reveal));
        const int title_start = dl->VtxBuffer.Size;
        plate(dl,title,f,now);
        for (int i = title_start; i < dl->VtxBuffer.Size; ++i)
            dl->VtxBuffer[i].col = scale_alpha(dl->VtxBuffer[i].col,plate_reveal);
    }
    if (plate_reveal > 0.0f) {
        auto controls = lt;
        controls.x0 += lt.len_px(96.0f * (1.0f - plate_reveal));
        for (int slot = 0; slot < 6; ++slot) {
            const float blend = f.guide[slot] == f.previous_guide[slot]
                ? 1.0f : farm_ease(now - f.guide_tick[slot], 180.0f);
            auto draw_guide = [&](int kind, float y, float opacity) {
                if (kind < 0 || opacity <= 0.0f) return;
                auto row = controls;
                row.y0 += lt.len_px(y);
                const int start = dl->VtxBuffer.Size;
                const bool inspecting = f.title == PORT_TITLE_GALLERY && !port_frame_setting_zoids();
                const char *caption = inspecting && kind == 0 ? "ZOID LIST" :
                                      inspecting && kind == 1 ? "BACK" : nullptr;
                menu_guide(dl, row, slot, kind, caption);
                for (int i = start; i < dl->VtxBuffer.Size; ++i)
                    dl->VtxBuffer[i].col = scale_alpha(dl->VtxBuffer[i].col, opacity * plate_reveal);
            };
            draw_guide(f.previous_guide[slot], -6.0f * blend, 1.0f - blend);
            draw_guide(f.guide[slot], 6.0f * (1.0f - blend), blend);
        }
    }
    if (f.online) farm_team_entry(dl,lt,f.online_state,f.entry_focus);
    if (f.screen == 0) {
        const float reveal = farm_system_reveal(f, now);
        for (int i = 1; i <= 9; ++i) {
            if (f.item[i] == 7 || (i == 9 && !f.has_partner)) continue;
            if (i >= 2 && i <= 6 && (f.overlay || f.system_open || reveal > 0)) continue;
            const char *caption = nullptr;
            if (f.online && i == 6) caption = f.online_state.local_ready ? "UNREADY" : "READY";
            auto row = f.mission && i <= 6 ? lt : joint(i);
#ifdef __ANDROID__
            int first_vertex = dl->VtxBuffer.Size;
#endif
            item(dl,row,i,f.item[i],1.0f,f.mission,caption,f.online);
#ifdef __ANDROID__
            if (!f.overlay && !f.system_open && reveal == 0 && i <= 6 && dl->VtxBuffer.Size > first_vertex) {
                // Use the final vertices, including widescreen anchor and animation.
                ImVec2 lo = dl->VtxBuffer[first_vertex].pos, hi = lo;
                for (int v=first_vertex+1; v<dl->VtxBuffer.Size; ++v) {
                    auto p = dl->VtxBuffer[v].pos;
                    lo.x = std::min(lo.x,p.x); lo.y = std::min(lo.y,p.y);
                    hi.x = std::max(hi.x,p.x); hi.y = std::max(hi.y,p.y);
                }
                int selected = 0;
                for (int j=1; j<=6; ++j)
                    if (f.item[j]==4 || f.item[j]==5) selected=j;
                if (selected) {
                    // ENTRY and CHANGE share the left column. Follow the live cursor
                    // across columns before confirming a tap on the staircase.
                    if (i==1 && !f.mission && !f.online) hi.y += lt.len_px(38);
                    if (i>=2) {
                        // Include the gap below the label without overlapping the next row.
                        lo.x-=lt.len_px(12);
                        hi.x+=lt.len_px(12);
                        hi.y=std::max(hi.y,lo.y+lt.len_px(120));
                    }
                    int direction = selected==i ? 0 : i==1 ? 1 : selected==1 ? 2 : selected<i ? 4 : 8;
                    android_touch_select(lo,hi,TouchPage::Hangar,i,direction);
                }
            }
#endif
        }
        const int names = f.online ? 0 : f.has_partner ? 4 : 2;
        for (int i = 0; i < names; ++i) {
            std::string name(f.name[i]);
            tw::Elements e(dl); e.begin("farm.name",{},-3);
            for (char &c : name) if (c >= 'a' && c <= 'z') c -= 'a'-'A';
            draw_label(dl,lt,name.c_str(),95,left,467+180*(i/2)+70*(i%2),
                       e.font(22)*1.254f,3,COL_WHITE,IM_COL32_BLACK,1,2,true,225);
        }
        if (!f.overlay && f.room_message[0]) {
            rect(dl,lt,340,258,680,62,IM_COL32(10,18,27,245));
            draw_label(dl,lt,f.room_message,364,AlignH::Left,275,24,3,COL_WHITE,IM_COL32_BLACK,1,2,true,630);
        }
        if (!f.overlay && reveal > 0.0f) {
            const int rows = port_system_count(f.online, f.mission);
            for (int row = 0; row < rows; ++row) {
                const int action = port_system_action(row,f.online);
                const char *label = action == PORT_SYSTEM_ROOM ? (f.online ? "CLOSE ROOM" : "HOST ROOM") :
                                    f.native_room && action == 1 ? "CLOSE ROOM" :
                                    f.native_room && action == 0 ? "CLOSE & SAVE" :
                                    action == PORT_SYSTEM_CONFIG ? "CONFIG" :
                                    f.online && action == 1 ? "LEAVE" : nullptr;
#ifdef __ANDROID__
                mobile_ui::Canvas ui(dl);
                const float sx=ui.w-278, sy=75+row*47;
                bool current=action==f.system_action;
                static const AsIcon icons[] = {AsIcon::Save,AsIcon::Load,AsIcon::Title,AsIcon::Setting,AsIcon::Battle};
                ui.icon(sx,sy,42,icons[action],current,reveal);
                ui.bar(sx+46,sy,212,42,current,port_tr(label ? label : items[9+action].text));
                for (int j=0;j<rows;++j) if (port_system_action(j,f.online)==f.system_action) {
                    if (action==PORT_SYSTEM_CONFIG)
                        android_touch_select(ui.p(sx,sy),ui.p(sx+258,sy+45),TouchPage::System,row,
                                             row==j ? 0 : row>j ? 4 : 8);
                    else android_touch_row(ui.p(sx,sy),ui.p(sx+258,sy+45),row-j);
                }
#else
                auto system = lt;
                system.y0 += lt.len_px(70.0f * row - (rows == 5 ? 40.0f : 0.0f));
                item(dl,system,10+action,action == f.system_action ? 3 : 2,reveal,false,label);
#endif
            }
        }
    }
    if (elapsed < 150) for (int i = first; i < dl->VtxBuffer.Size; ++i)
        dl->VtxBuffer[i].col = scale_alpha(dl->VtxBuffer[i].col,elapsed/150.f);
}
namespace {
void farm_name_box(ImDrawList *dl, const LayoutTransform &lt, float x, float y, float width, float height)
{
    const bool bl = port_config_hud_palette() == PORT_HUD_PALETTE_BATTLE_LEGENDS;
    rect(dl,lt,x,y,width,height,IM_COL32(0,0,0,bl ? 255 : 245));
    border(dl,lt,x,y,width,height,3,bl ? bl_palette::gold : VS3_GOLD);
}

void farm_team_header(ImDrawList *dl, const LayoutTransform &lt, float y,
                      const PortSquadMember &member, int seat, bool local)
{
    tw::Elements header(dl);
    header.begin(seat ? "farm.partner" : "farm.player", {}, -3);
    const auto state = local ? AsState::Selected : AsState::Normal;
    as_bar(dl,lt,72,y,394,36,nullptr,state,left,24,1,HudColorRole::Header);
    char name[48], status[48];
    SDL_snprintf(name,sizeof name,"P%d  %s",seat+1,member.name);
    const char *ready = port_tr(member.ready ? "READY" : "EDITING");
    if (member.ping > 0) SDL_snprintf(status,sizeof status,"%s   %d ms",ready,member.ping);
    else SDL_strlcpy(status,ready,sizeof status);
    const bool bl = bl_palette::active();
    const auto ink = bl ? COL_WHITE : IM_COL32(0,20,30,255);
    const auto shadow = bl ? IM_COL32_BLACK : 0;
    draw_label(dl,lt,name,90,left,y+18,22,1,ink,shadow,1,2,bl,190);
    draw_label(dl,lt,status,448,AlignH::Right,y+18,18,1,ink,shadow,1,2,bl,160);
}

void farm_team_entry(ImDrawList *dl, const LayoutTransform &lt, const PortOnlineFarmState &view, bool focused)
{
    constexpr float stride = 138, height = 48;
    const float first = 218 + (4 - view.player_count) * stride / 2;
    auto entry = lt;
    entry.y0 += lt.len_px(first - 396);
    item(dl,entry,1,focused ? 4 : 2,1,false,nullptr,true);
    for (int i = 0; i < view.player_count; ++i) {
        const auto &member = view.members[i];
        const auto &pilot = view.pilots[i];
        const float y = first + stride*i;
        farm_team_header(dl,lt,y,member,i,i == view.player);
        for (int line = 0; line < 2; ++line) {
            const float top = y + 37 + line*(height+1);
            tw::Elements row(dl);
            row.begin("farm.name_box",{},-3);
            farm_name_box(dl,lt,78,top,384,height);
            if (line == 0 && pilot.art[0])
                draw_menu_picture(dl,lt,pilot.art,360,top+3,99,height-6);
            if (line == 1 && member.portrait) {
                if (void *texture = port_portrait_cache_texture(member.portrait))
                    draw_zoid_face(dl,texture,lt.to_px(337,top+3),lt.to_px(459,top+height-3));
            }
            draw_label(dl,lt,line ? member.model : pilot.name,95,left,top+height/2,
                       24,3,COL_WHITE,IM_COL32_BLACK,1,2,true,225);
        }
    }
}
}

void draw_farm_slot(ImDrawList *dl, const LayoutTransform &lt,
                    const ImSnapshot<PortFarm> &snapshot, Uint32 now) {
    if (!fresh(snapshot.tick, now) || snapshot.value.screen != 1 || !snapshot.value.slot_on)
        return;
    const float x = snapshot.value.slot[0], y = snapshot.value.slot[1];
    const auto min = dl->GetClipRectMin(), max = dl->GetClipRectMax();
    const ImVec2 anchor = lt.to_px(x, y);
    if (anchor.x < min.x || anchor.x > max.x || anchor.y < min.y || anchor.y > max.y)
        return;

    const ImU32 ink = IM_COL32(25, 14, 6, 255), accent = IM_COL32(255, 155, 43, 255);
    const float right = (max.x - lt.x0) / lt.scale;
    const float left = (min.x - lt.x0) / lt.scale;
    const float top = (min.y - lt.y0) / lt.scale;
    const bool named = snapshot.value.socket_label[0] != 0;
    const char *label = named ? port_tr(snapshot.value.socket_label) : "SLOT";
    const float badge_w = named ? 218.0f : 94.0f, badge_h = 34.0f;
    const float badge_x = std::clamp(x + 32.0f <= right - badge_w - 6.0f
        ? x + 32.0f : x - 32.0f - badge_w, left + 6.0f, right - badge_w - 6.0f);
    const float badge_y = std::max(y - 67.0f, top + 6.0f);
    const ImVec2 tail = lt.to_px(badge_x > x ? badge_x : badge_x + badge_w, badge_y + badge_h / 2);
    dl->AddLine(anchor, tail, ink, lt.len_px(6.0f));
    dl->AddLine(anchor, tail, accent, lt.len_px(2.0f));
    dl->AddCircleFilled(anchor, lt.len_px(11.0f), ink);
    dl->AddCircle(anchor, lt.len_px(8.0f), accent, 16, lt.len_px(2.0f));
    rect(dl, lt, badge_x, badge_y, badge_w, badge_h, accent);
    border(dl, lt, badge_x, badge_y, badge_w, badge_h, 2, ink);
    auto *font = ImGui::GetFont();
    draw_box_text(dl, font, named ? 20 : 23, label, lt, badge_x, badge_y, badge_w, badge_h, AlignH::Center, ink);
}
bool farm_glow_debug(float out[5]) {
    (void)out;
    return false;
}

void draw_farm_panels(ImDrawList *dl, const LayoutTransform &lt, const ImSnapshot<PortFarm> &snapshot, Uint32 now) {
    const auto &f = snapshot.value;
    if (!fresh(snapshot.tick,now) || f.screen != 0) return;
    if (f.help_on) {
        // Finish the help frame's vertex range before the independently anchored name boxes.
        tw::Elements e(dl);
        const bool battle_legends = port_config_hud_palette() == PORT_HUD_PALETTE_BATTLE_LEGENDS;
        float x = f.help[0], y = f.help[1];
        float alpha = std::clamp(f.help_alpha,0.f,1.f);
        e.begin("farm.help_bar",{},-3);
        const float left = x-224.9f;
        const float visible_right = 1440.f + 2.f*lt.edge_shift;
        float width = std::max(0.f, visible_right-left);
        rect(dl,lt,left,y-54,width,161,IM_COL32(0,0,0,(int)(170*alpha)));
        e.begin("farm.help_frame",{},-3);
        // Country quad: 12 x 9.6 world units at 22.5 dp per unit.
        border(dl,lt,x-138,y-111,276,222,3,scale_alpha(battle_legends ? bl_palette::gold : VS3_GOLD,alpha));
    }
    for (int i = 0; i < 4; ++i) if (f.box_on[i]) {
        tw::Elements row(dl);
        row.begin("farm.name_box",{},-3);
        farm_name_box(dl,lt,f.box[i][0]+6,f.box[i][1]-35,384,70);
    }
}
