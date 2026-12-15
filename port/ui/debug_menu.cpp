/* Dear ImGui Debug Menu — Phase 4 (state/zoids/weapons, live queue, freecam & 2D overlays).
 * Compiled into `port_ui` (C++17 + SDL3 + Dear ImGui) only when ENABLE_DEBUG_MENU is ON.
 * Never reads or writes game memory directly: reads double-buffered snapshots and pushes
 * mutations through the SDL_Mutex-protected command queue. */
#ifdef ENABLE_DEBUG_MENU

#include "../../src/debug/debug_menu.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <string>
#include <vector>

#include "imgui.h"
#include "../../port/ui/imgui_layer.h"
#include "../../port/ui/mask_tuner.h"
#include "debug_menu_internal.h"

extern "C" {
#include "../../port/include/port_debug_menu_bridge.h"
#include "../../port/src/port_game.h"
}

namespace {

bool debug_menu_enabled()
{
    const char *value = SDL_getenv("ZOIDS_DEBUG_MENU");
    return !value || SDL_strcasecmp(value, "0") != 0;
}

PortDbgSnapshot g_ui_snap{};
Uint64 g_fc_last_ns = 0;


void SDLCALL update_text_input_main(void *)
{
    std::lock_guard<std::mutex> guard(g_state.lock);
    if (!g_state.open || !g_state.window)
        return;
    if (g_state.want_text && !SDL_TextInputActive(g_state.window))
        g_state.started_text = SDL_StartTextInput(g_state.window);
    else if (!g_state.want_text && g_state.started_text) {
        SDL_StopTextInput(g_state.window);
        g_state.started_text = false;
    }
}

void push_input_locked(QueuedInput in)
{
    if (in.kind == QueuedInput::Motion && !g_state.queue.empty() &&
        g_state.queue.back().kind == QueuedInput::Motion) {
        g_state.queue.back() = in;
        return;
    }
    if (g_state.queue.size() >= 512) {
        g_state.queue.clear();
        g_state.clear_io = true;
    }
    g_state.queue.push_back(std::move(in));
}

ImGuiKey sdl_key_to_imgui(SDL_Keycode k)
{
    switch (k) {
    case SDLK_TAB: return ImGuiKey_Tab;
    case SDLK_LEFT: return ImGuiKey_LeftArrow;
    case SDLK_RIGHT: return ImGuiKey_RightArrow;
    case SDLK_UP: return ImGuiKey_UpArrow;
    case SDLK_DOWN: return ImGuiKey_DownArrow;
    case SDLK_PAGEUP: return ImGuiKey_PageUp;
    case SDLK_PAGEDOWN: return ImGuiKey_PageDown;
    case SDLK_HOME: return ImGuiKey_Home;
    case SDLK_END: return ImGuiKey_End;
    case SDLK_INSERT: return ImGuiKey_Insert;
    case SDLK_DELETE: return ImGuiKey_Delete;
    case SDLK_BACKSPACE: return ImGuiKey_Backspace;
    case SDLK_SPACE: return ImGuiKey_Space;
    case SDLK_RETURN:
    case SDLK_KP_ENTER: return ImGuiKey_Enter;
    case SDLK_ESCAPE: return ImGuiKey_Escape;
    case SDLK_MINUS: return ImGuiKey_Minus;
    case SDLK_PERIOD: return ImGuiKey_Period;
    case SDLK_KP_MINUS: return ImGuiKey_KeypadSubtract;
    case SDLK_KP_PERIOD: return ImGuiKey_KeypadDecimal;
    case SDLK_LCTRL: return ImGuiKey_LeftCtrl;
    case SDLK_RCTRL: return ImGuiKey_RightCtrl;
    case SDLK_LSHIFT: return ImGuiKey_LeftShift;
    case SDLK_RSHIFT: return ImGuiKey_RightShift;
    case SDLK_LALT: return ImGuiKey_LeftAlt;
    case SDLK_RALT: return ImGuiKey_RightAlt;
    default:
        if (k >= SDLK_A && k <= SDLK_Z)
            return static_cast<ImGuiKey>(ImGuiKey_A + (k - SDLK_A));
        if (k >= SDLK_0 && k <= SDLK_9)
            return static_cast<ImGuiKey>(ImGuiKey_0 + (k - SDLK_0));
        return ImGuiKey_None;
    }
}

void close_locked(SDL_Window *win)
{
    if (!g_state.open)
        return;
    g_state.open = false;
    g_state.want_capture_kb = false;
    g_state.want_capture_mouse = false;
    g_state.want_text = false;
    g_state.queue.clear();
    g_state.clear_io = true;
    port_dbg_menu_set_open(0);
    const bool fc = port_dbg_menu_is_freecam_active() != 0;
    port_dbg_menu_set_input_capture(fc ? 1 : 0, (fc && g_state.fc.rmb) ? 1 : 0);
    if (!g_state.prev_cursor_visible && !fc)
        SDL_HideCursor();
    if (g_state.started_text && win)
        SDL_StopTextInput(win);
    g_state.started_text = false;
    g_state.window = nullptr;
}

void open_locked(SDL_Window *win)
{
    if (g_state.open)
        return;
    g_state.open = true;
    g_state.window = win;
    g_state.prev_cursor_visible = SDL_CursorVisible();
    SDL_ShowCursor();
    g_state.clear_io = true;
    g_state.want_capture_kb = true;
    port_dbg_menu_set_open(1);
    port_dbg_menu_set_input_capture(1, 0);
}


void pump_freecam_drive()
{
    const bool fc_active = port_dbg_menu_is_freecam_active() != 0;
    if (!fc_active) {
        g_fc_last_ns = 0;
        return;
    }

    Uint64 now = SDL_GetTicksNS();
    float dt = g_fc_last_ns ? static_cast<float>(now - g_fc_last_ns) / 1e9f : (1.0f / 60.0f);
    g_fc_last_ns = now;
    dt = std::clamp(dt, 0.001f, 0.05f);

    FreecamKeys snap;
    {
        std::lock_guard<std::mutex> guard(g_state.lock);
        if (g_state.want_text) {
            g_state.fc.look_dx = 0.0f;
            g_state.fc.look_dy = 0.0f;
            return;
        }
        snap = g_state.fc;
        g_state.fc.look_dx = 0.0f;
        g_state.fc.look_dy = 0.0f;
    }

    float mult = snap.shift ? 3.0f : (snap.ctrl ? 0.25f : 1.0f);
    float step = g_fc_speed * mult * dt;
    float fwd   = (snap.w ? step : 0.0f) - (snap.s ? step : 0.0f);
    float right = (snap.d ? step : 0.0f) - (snap.a ? step : 0.0f);
    float up    = (snap.e ? step : 0.0f) - (snap.q ? step : 0.0f);
    float dyaw   = -snap.look_dx * g_fc_sens;
    float dpitch = -snap.look_dy * g_fc_sens;

    if (fwd != 0.0f || right != 0.0f || up != 0.0f || dyaw != 0.0f || dpitch != 0.0f) {
        push_cmd(PORT_DBG_CMD_FREECAM_INPUT, 0, 0, 0, 0, fwd, right, up, dyaw, dpitch);
    }
}





} // namespace

DebugMenuState g_state;
PortDbgOverlay2D g_ui_ov{};
PortDbgCatalog g_ui_cat{};
bool g_show_inactive_zoids = false;
int g_selected_zoid = -1;
int g_weapon_owner_filter = -2; /* -2 = All, -1 = Unowned, 0..15 = Zoid #i */
float g_tp_pos[3] = {0.0f, 0.0f, 0.0f};
bool g_tp_snap_ground = true;
bool g_tp_initialized = false;
float g_fc_speed = 120.0f;
float g_fc_sens = 0.0045f;
int g_bgm_id = 0;
int g_sfx_id = 16;
int g_voice_chara = 0;
int g_voice_line = 0;
int g_effect_id = 1;
int g_effect_mode = 0;
float g_effect_dist = 25.0f;
int g_stress_rate = 4;
bool g_stress_random = true;
bool g_stress_mute_sfx = true;
float g_stress_radius = 45.0f;
float g_stress_dist = 55.0f;
int g_lo_side = 0;
bool g_lo_reset_parts = true;
bool g_lo_live_preview = true;
char g_lo_zoid_filter[48] = {};
char g_lo_part_filter[48] = {};
int g_lo_edit_slot = 0; /* 0..7 = weapon slots, 8 = option part */

void push_cmd(int kind, int zoid_idx, int i0, int i1, int i2,
              float fx, float fy, float fz, float f2x, float f2y)
{
    PortDbgCmd cmd{};
    cmd.kind = kind;
    cmd.zoid_idx = zoid_idx;
    cmd.i0 = i0;
    cmd.i1 = i1;
    cmd.i2 = i2;
    cmd.f[0] = fx;
    cmd.f[1] = fy;
    cmd.f[2] = fz;
    cmd.f2[0] = f2x;
    cmd.f2[1] = f2y;
    port_dbg_menu_cmd_push(&cmd);
}

void clear_freecam_keys_locked()
{
    g_state.fc = {};
}

bool debug_menu_is_open()
{
    std::lock_guard<std::mutex> guard(g_state.lock);
    return g_state.open;
}

bool debug_menu_needs_frame()
{
    if (!debug_menu_enabled())
        return false;
    if (port_dbg_menu_is_open() || port_dbg_menu_is_freecam_active() || port_dbg_menu_is_overlay_active())
        return true;
    return false;
}

bool debug_menu_event(SDL_Window *window, const SDL_Event &ev)
{
    if (!debug_menu_enabled())
        return false;
    std::lock_guard<std::mutex> guard(g_state.lock);
    const bool is_down = ev.type == SDL_EVENT_KEY_DOWN;
    if ((is_down || ev.type == SDL_EVENT_KEY_UP) && ev.key.key == SDLK_F3) {
        if (is_down && !ev.key.repeat) {
            if (g_state.open)
                close_locked(window);
            else
                open_locked(window);
        }
        return true;
    }

    const bool fc_active = port_dbg_menu_is_freecam_active() != 0;
    if (!g_state.open && !fc_active)
        return false;

    /* Handle freecam keys and RMB mouse-look (works both with menu open or hidden,
     * paused whenever user is typing into an ImGui text field). */
    if (fc_active && !g_state.want_text) {
        if (ev.type == SDL_EVENT_KEY_DOWN || ev.type == SDL_EVENT_KEY_UP) {
            switch (ev.key.key) {
            case SDLK_W: g_state.fc.w = is_down; return true;
            case SDLK_S: g_state.fc.s = is_down; return true;
            case SDLK_A: g_state.fc.a = is_down; return true;
            case SDLK_D: g_state.fc.d = is_down; return true;
            case SDLK_Q: g_state.fc.q = is_down; return true;
            case SDLK_E: g_state.fc.e = is_down; return true;
            case SDLK_LSHIFT:
            case SDLK_RSHIFT: g_state.fc.shift = is_down; break;
            case SDLK_LCTRL:
            case SDLK_RCTRL: g_state.fc.ctrl = is_down; break;
            default: break;
            }
        } else if (ev.type == SDL_EVENT_MOUSE_BUTTON_DOWN && ev.button.button == SDL_BUTTON_RIGHT) {
            if (!g_state.open || !g_state.want_capture_mouse) {
                g_state.fc.rmb = true;
                return true;
            }
        } else if (ev.type == SDL_EVENT_MOUSE_BUTTON_UP && ev.button.button == SDL_BUTTON_RIGHT) {
            if (g_state.fc.rmb) {
                g_state.fc.rmb = false;
                return true;
            }
        } else if (ev.type == SDL_EVENT_MOUSE_MOTION && g_state.fc.rmb) {
            g_state.fc.look_dx += ev.motion.xrel;
            g_state.fc.look_dy += ev.motion.yrel;
            return true;
        } else if (ev.type == SDL_EVENT_WINDOW_FOCUS_LOST) {
            clear_freecam_keys_locked();
        }
    }

    if (!g_state.open)
        return false;

    auto push_motion = [&](float x, float y) {
        int w = 0, h = 0;
        if (window)
            SDL_GetWindowSize(window, &w, &h);
        push_input_locked({QueuedInput::Motion,
                           x / static_cast<float>(std::max(1, w)),
                           y / static_cast<float>(std::max(1, h))});
    };

    switch (ev.type) {
    case SDL_EVENT_MOUSE_MOTION:
        push_motion(ev.motion.x, ev.motion.y);
        return g_state.want_capture_mouse;

    case SDL_EVENT_MOUSE_BUTTON_DOWN:
    case SDL_EVENT_MOUSE_BUTTON_UP: {
        push_motion(ev.button.x, ev.button.y);
        int b = ev.button.button == SDL_BUTTON_LEFT   ? 0
              : ev.button.button == SDL_BUTTON_RIGHT  ? 1
              : ev.button.button == SDL_BUTTON_MIDDLE ? 2
                                                      : -1;
        if (b >= 0)
            push_input_locked({QueuedInput::Button, 0.0f, 0.0f, b,
                               ev.type == SDL_EVENT_MOUSE_BUTTON_DOWN});
        return g_state.want_capture_mouse;
    }

    case SDL_EVENT_MOUSE_WHEEL: {
        push_motion(ev.wheel.mouse_x, ev.wheel.mouse_y);
        float sign = ev.wheel.direction == SDL_MOUSEWHEEL_FLIPPED ? -1.0f : 1.0f;
        push_input_locked({QueuedInput::Wheel, ev.wheel.x * sign, ev.wheel.y * sign});
        return g_state.want_capture_mouse;
    }

    case SDL_EVENT_TEXT_INPUT: {
        QueuedInput in{QueuedInput::Text};
        in.text = ev.text.text;
        push_input_locked(std::move(in));
        return g_state.want_capture_kb;
    }

    case SDL_EVENT_KEY_DOWN:
    case SDL_EVENT_KEY_UP: {
        ImGuiKey k = sdl_key_to_imgui(ev.key.key);
        if (k != ImGuiKey_None)
            push_input_locked({QueuedInput::Key, 0.0f, 0.0f, k, is_down, ev.key.mod});
        return g_state.want_capture_kb;
    }

    case SDL_EVENT_WINDOW_FOCUS_GAINED:
    case SDL_EVENT_WINDOW_FOCUS_LOST:
        push_input_locked({QueuedInput::Focus, 0.0f, 0.0f, 0,
                           ev.type == SDL_EVENT_WINDOW_FOCUS_GAINED});
        return false;

    case SDL_EVENT_WINDOW_MOUSE_LEAVE:
        push_input_locked({QueuedInput::Motion, -1.0f, -1.0f});
        return false;

    default:
        return false;
    }
}

void debug_menu_replay()
{
    ImGuiIO &io = ImGui::GetIO();
    std::lock_guard<std::mutex> guard(g_state.lock);
    if (g_state.clear_io) {
        io.ClearEventsQueue();
        io.ClearInputKeys();
        io.ClearInputMouse();
        g_state.clear_io = false;
    }
    if (g_state.open)
        io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    else
        io.ConfigFlags &= ~ImGuiConfigFlags_NavEnableKeyboard;

    for (const auto &e : g_state.queue) {
        switch (e.kind) {
        case QueuedInput::Motion:
            if (e.x < 0.0f || e.y < 0.0f)
                io.AddMousePosEvent(-FLT_MAX, -FLT_MAX);
            else
                io.AddMousePosEvent(e.x * io.DisplaySize.x, e.y * io.DisplaySize.y);
            break;
        case QueuedInput::Button:
            io.AddMouseButtonEvent(e.code, e.down);
            break;
        case QueuedInput::Wheel:
            io.AddMouseWheelEvent(e.x, e.y);
            break;
        case QueuedInput::Text:
            io.AddInputCharactersUTF8(e.text.c_str());
            break;
        case QueuedInput::Focus:
            io.AddFocusEvent(e.down);
            break;
        case QueuedInput::Key:
            io.AddKeyEvent(ImGuiMod_Ctrl, (e.mods & SDL_KMOD_CTRL) != 0);
            io.AddKeyEvent(ImGuiMod_Shift, (e.mods & SDL_KMOD_SHIFT) != 0);
            io.AddKeyEvent(ImGuiMod_Alt, (e.mods & SDL_KMOD_ALT) != 0);
            io.AddKeyEvent(static_cast<ImGuiKey>(e.code), e.down);
            break;
        }
    }
    g_state.queue.clear();
}

void debug_menu_sync_input()
{
    ImGuiIO &io = ImGui::GetIO();
    const bool fc_active = port_dbg_menu_is_freecam_active() != 0;
    bool need_text_update = false;
    {
        std::lock_guard<std::mutex> guard(g_state.lock);
        if (!g_state.open) {
            g_state.want_capture_kb = false;
            g_state.want_capture_mouse = false;
            port_dbg_menu_set_input_capture(fc_active ? 1 : 0,
                                            (fc_active && g_state.fc.rmb) ? 1 : 0);
            return;
        }
        g_state.want_capture_kb = io.WantCaptureKeyboard;
        g_state.want_capture_mouse = io.WantCaptureMouse;
        port_dbg_menu_set_input_capture((g_state.want_capture_kb || fc_active) ? 1 : 0,
                                        (g_state.want_capture_mouse || (fc_active && g_state.fc.rmb)) ? 1 : 0);
        if (g_state.want_text != io.WantTextInput) {
            g_state.want_text = io.WantTextInput;
            need_text_update = true;
        }
    }
    if (need_text_update)
        SDL_RunOnMainThread(update_text_input_main, nullptr, false);
}

void debug_menu_draw_overlay(ImDrawList *dl, float x0, float y0, float scale)
{
    if (!debug_menu_enabled() || !dl || !port_dbg_menu_is_overlay_active())
        return;

    port_dbg_menu_overlay_read(&g_ui_ov);
    if (!g_ui_ov.valid)
        return;

    const float s = 2.25f * scale;
    for (int i = 0; i < g_ui_ov.line_count && i < PORT_DBG_MAX_LINES; i++) {
        const PortDbgLine2D &ln = g_ui_ov.lines[i];
        ImVec2 p0(x0 + ln.x0 * s, y0 + ln.y0 * s);
        ImVec2 p1(x0 + ln.x1 * s, y0 + ln.y1 * s);
        dl->AddLine(p0, p1, ln.color, std::max(1.0f, ln.thickness * scale));
    }

    for (int i = 0; i < g_ui_ov.marker_count && i < PORT_DBG_MAX_MARKERS; i++) {
        const PortDbgMarker2D &mk = g_ui_ov.markers[i];
        ImVec2 p(x0 + mk.x * s, y0 + mk.y * s);
        dl->AddCircle(p, 5.0f * scale, mk.color, 12, std::max(1.0f, 1.5f * scale));
        if (mk.label[0]) {
            ImVec2 tp(p.x + 8.0f * scale, p.y - 8.0f * scale);
            dl->AddText(nullptr, 15.0f * scale, ImVec2(tp.x + 1.0f, tp.y + 1.0f), 0xCC000000u, mk.label);
            dl->AddText(nullptr, 15.0f * scale, tp, mk.color, mk.label);
        }
    }
}

void debug_menu_draw()
{
    if (!debug_menu_enabled())
        return;
    pump_freecam_drive();

    const bool fc_active = port_dbg_menu_is_freecam_active() != 0;
    bool is_open = false;
    {
        std::lock_guard<std::mutex> guard(g_state.lock);
        is_open = g_state.open;
    }

    if (!is_open) {
        if (fc_active) {
            ImGui::SetNextWindowPos(ImVec2(14.0f, 14.0f), ImGuiCond_Always);
            ImGui::SetNextWindowBgAlpha(0.65f);
            ImGuiWindowFlags wflags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize |
                                      ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoFocusOnAppearing |
                                      ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoInputs;
            if (ImGui::Begin("##FreecamBanner", nullptr, wflags)) {
                ImGui::TextColored(ImVec4(0.45f, 0.92f, 1.0f, 1.0f),
                                   "FREECAM ON | WASD+QE move, Hold RMB look, Shift 3x, F3 menu");
            }
            ImGui::End();
        }
        return;
    }

    port_dbg_menu_snapshot_read(&g_ui_snap);

    ImGui::SetNextWindowSize(ImVec2(780.0f, 520.0f), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowPos(ImVec2(24.0f, 24.0f), ImGuiCond_FirstUseEver);

    bool keep_open = true;
    if (ImGui::Begin("Zoids Debug Menu", &keep_open)) {
        ImGui::Text("Game: %s", PORT_IS_VS3 ? "Zoids VS III" : "Zoids: Battle Legends");
        ImGui::SameLine();
        ImGui::TextDisabled("(F3 to toggle)");
        if (g_ui_snap.valid && g_ui_snap.debug_paused) {
            ImGui::SameLine(0.0f, 16.0f);
            ImGui::TextColored(ImVec4(1.0f, 0.65f, 0.2f, 1.0f), "[PAUSED]");
        }
        if (g_ui_snap.valid && g_ui_snap.freecam_active) {
            ImGui::SameLine(0.0f, 12.0f);
            ImGui::TextColored(ImVec4(0.45f, 0.92f, 1.0f, 1.0f), "[FREECAM]");
        }
        ImGui::Separator();

        if (ImGui::BeginTabBar("DebugMenuTabs")) {
            if (ImGui::BeginTabItem("State")) {
                draw_state_tab(g_ui_snap);
                ImGui::EndTabItem();
            }
            if (ImGui::BeginTabItem("Live")) {
                draw_live_tab(g_ui_snap);
                ImGui::EndTabItem();
            }
            if (ImGui::BeginTabItem("Camera")) {
                draw_camera_tab(g_ui_snap);
                ImGui::EndTabItem();
            }
            char zoids_tab[40];
            std::snprintf(zoids_tab, sizeof zoids_tab, "Zoids (%d/%d)###ZoidsTab",
                          g_ui_snap.valid ? g_ui_snap.active_zoid_count : 0, PORT_DBG_MAX_ZOIDS);
            if (ImGui::BeginTabItem(zoids_tab)) {
                draw_zoids_tab(g_ui_snap);
                ImGui::EndTabItem();
            }
            char weapons_tab[40];
            std::snprintf(weapons_tab, sizeof weapons_tab, "Weapons (%d/%d)###WeaponsTab",
                          g_ui_snap.valid ? g_ui_snap.active_weapon_count : 0, PORT_DBG_MAX_WEAPONS);
            if (ImGui::BeginTabItem(weapons_tab)) {
                draw_weapons_tab(g_ui_snap);
                ImGui::EndTabItem();
            }
            if (ImGui::BeginTabItem("Renderer")) {
                draw_renderer_tab();
                ImGui::EndTabItem();
            }
            if (ImGui::BeginTabItem("Paint")) {
                draw_paint_tab();
                ImGui::EndTabItem();
            }
            if (ImGui::BeginTabItem("Audio & VFX")) {
                draw_audio_vfx_tab(g_ui_snap);
                ImGui::EndTabItem();
            }
            if (ImGui::BeginTabItem("Loadout")) {
                draw_loadout_tab(g_ui_snap);
                ImGui::EndTabItem();
            }
            ImGui::EndTabBar();
        }
    }
    ImGui::End();

    if (!keep_open) {
        std::lock_guard<std::mutex> guard(g_state.lock);
        close_locked(g_state.window);
    }
}

void debug_menu_shutdown()
{
    std::lock_guard<std::mutex> guard(g_state.lock);
    clear_freecam_keys_locked();
    close_locked(g_state.window);
}

#endif /* ENABLE_DEBUG_MENU */
