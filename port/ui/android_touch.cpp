// SDL finger events and ImGui run on the window thread. The game only reads
// the combined pad snapshot, never ImGui or the live set of fingers.
#include "android_touch.h"
#include "android_menu.h"
#include "../include/port_host.h"
#include "imgui_kit.h"
#include "../../src/debug/debug_menu.h"
#include <atomic>
#include <cfloat>
#include <mutex>
#include <vector>

namespace {
enum Kind { Button, Stick, Camera, Dpad, Toggle, Debug };
struct Control {
    Kind kind;
    const char *label;
    float x, y, radius; // negative x is measured from the right edge
    unsigned short bits = 0;
};
constexpr Control controls[] = {
    {Toggle, "PAD", 146, 85, 58},
#ifdef ENABLE_DEBUG_MENU
    {Debug, "F3", 330, 85, 58},
#endif
    {Button, "START", -215, 85, 60, 0x1000},
    {Button, "L", 229, 229, 66, 0x40},
    {Button, "Z", -350, 226, 64, 0x10},
    {Button, "R", -142, 226, 64, 0x20},
    {Dpad, "", 231, 465, 136},
    {Stick, "", 245, 819, 179},
    {Camera, "C", -247, 436, 123},
    {Button, "Y", -245, 648, 68, 0x800},
    {Button, "X", -105, 778, 69, 0x400},
    {Button, "B", -387, 813, 71, 0x200},
    {Button, "A", -227, 914, 90, 0x100},
};
struct Finger {
    SDL_FingerID id;
    const Control *control;
    float dx, dy;
};
struct PointerEvent { float x, y; SDL_EventType type; };
std::vector<Finger> fingers;
std::vector<PointerEvent> pointer;
bool visible = true;
std::mutex pad_lock;
PortPad held{};
unsigned short tapped;

// Menu targets are rebuilt with the current layout. Use window pixels for
// hit testing, including the 4:3 picture offset and any ImGui UI scaling.
struct Target {
    ImVec2 lo, hi;
    int bits, count;
    TouchPage page=TouchPage::None;
    int id=0, setting=-1;
    bool detail=false;
};
struct PendingSelection {
    TouchPage page=TouchPage::None;
    int id, direction;
    Uint64 deadline, next;
} pending;
std::vector<Target> targets;
bool battle, mouse_menu, press_start, modal, widget;
struct Gesture {
    SDL_FingerID id;
    float x, y;
    Uint64 time;
    bool active, two;
} gesture;
int repeat_bits, repeat_ticks;
bool farm_hidden;
Uint64 hidden_since;
struct DetailTouch {
    SDL_FingerID finger;
    Uint64 down, last_visible;
    bool tracking;
} detail;
// Z is sampled every game tick, unlike the Y edge that toggles FARM.
std::atomic<bool> detail_down{false};

void release_detail() {
    detail={};
    detail_down=false;
}

void pulse(int bits, int count = 1) {
    std::lock_guard<std::mutex> lock(pad_lock);
    repeat_bits = bits;
    repeat_ticks = 6 * std::clamp(count, 1, 12);
}

void menu_event(const SDL_TouchFingerEvent &e, ImVec2 size) {
    const float x = e.x * size.x, y = e.y * size.y;
    if (e.type == SDL_EVENT_FINGER_CANCELED) {
        gesture={};
        release_detail();
        return;
    }
    if (detail_down) {
        // Own the entire gesture, even when the panel replaces the guide.
        if (detail.tracking && e.fingerID==detail.finger && e.type==SDL_EVENT_FINGER_UP) {
            if (SDL_GetTicks()-detail.down>=350) release_detail();
            else detail.tracking=false; // Short tap pins the panel.
        } else if (!detail.tracking && e.type==SDL_EVENT_FINGER_DOWN) {
            release_detail();
        }
        return;
    }
    if (e.type == SDL_EVENT_FINGER_DOWN) {
        pending={};
        if (!gesture.active && !modal && !farm_hidden) {
            for (auto it=targets.rbegin();it!=targets.rend();++it) {
                if (x<it->lo.x || x>=it->hi.x || y<it->lo.y || y>=it->hi.y) continue;
                if (!it->detail) break;
                const auto now=SDL_GetTicks();
                detail={e.fingerID,now,now,true};
                detail_down=true;
                return;
            }
        }
        if (gesture.active) gesture.two = true;
        else gesture = {e.fingerID, x, y, SDL_GetTicks(), true, false};
        return;
    }
    if (!gesture.active || e.fingerID != gesture.id || e.type != SDL_EVENT_FINGER_UP) return;
    gesture.active = false;
    float dx = x - gesture.x, dy = y - gesture.y;
    if (std::hypot(dx,dy) > size.y * .056f) {
        const bool horiz = std::abs(dx) > std::abs(dy);
        if (gesture.two) pulse(horiz ? (dx < 0 ? 0x40 : 0x20) : (dy < 0 ? 0x400 : 0x800));
        else pulse(horiz ? (dx < 0 ? 1 : 2) : (dy < 0 ? 8 : 4));
        return;
    }
    if (farm_hidden && !modal) {
        pulse(0x800);
        return;
    }
    if (SDL_GetTicks() - gesture.time >= 550) {
        if (!modal) pulse(gesture.two ? 0x10 : 0x1000);
        return;
    }
    if (gesture.two) { pulse(0x200); return; }
    for (auto it = targets.rbegin(); it != targets.rend(); ++it) {
        auto inside = [&](float a, float b) {
            return a >= it->lo.x && a < it->hi.x && b >= it->lo.y && b < it->hi.y;
        };
        if (inside(x,y) && inside(gesture.x, gesture.y)) {
            if (it->setting>=0) {
                android_setting_choose(it->setting);
                return;
            }
            if (it->page!=TouchPage::None && it->bits!=0x100) {
                Uint64 now=SDL_GetTicks();
                pending={it->page,it->id,it->bits,now+1800,now+130};
                pulse(it->bits);
            } else pulse(it->bits,it->count);
            return;
        }
    }
    if (modal) return;
    // Blank space on a touch menu must not activate the highlighted item.
    if (!mouse_menu && !press_start && std::any_of(targets.begin(),targets.end(),
            [](const Target &t){return t.page!=TouchPage::None || t.setting>=0;})) return;
    if (mouse_menu && !press_start) {
        pointer.push_back({e.x,e.y,SDL_EVENT_FINGER_DOWN});
        pointer.push_back({e.x,e.y,SDL_EVENT_FINGER_UP});
    } else {
        pulse(press_start ? 0x1000 : 0x100);
    }
}


bool debug_open() {
#ifdef ENABLE_DEBUG_MENU
    return debug_menu_is_open();
#else
    return false;
#endif
}

float scale(ImVec2 size) { return std::min(size.y / 1080.f, size.x / 1550.f); }
ImVec2 center(const Control &c, ImVec2 size) {
    const float s = scale(size);
    return {(c.x < 0 ? size.x : 0) + c.x * s, c.y * s};
}
bool shown(const Control &c, bool debug) {
    if (!battle) return false;
    return c.kind == Debug || (!debug && (c.kind == Toggle || visible));
}
float width(const Control &c) {
    return c.bits == 0x1000 ? 131.f : c.kind == Toggle ? 87.f : c.radius;
}

void publish(bool cancel = false) {
    PortPad p{};
    for (const Finger &f : fingers) {
        if (!f.control) continue;
        const Control &c = *f.control;
        float x = f.dx, y = f.dy;
        if (c.kind == Button) p.buttons |= c.bits;
        if (c.kind == Dpad) {
            if (x < -.27f) p.buttons |= 1;
            if (x >  .27f) p.buttons |= 2;
            if (y >  .27f) p.buttons |= 4;
            if (y < -.27f) p.buttons |= 8;
        }
        if (c.kind == Stick || c.kind == Camera) {
            float length = std::hypot(x, y);
            if (length < .12f) continue;
            float gain = 100.f * std::min(1.f, (length - .12f) / .66f) / length;
            auto &sx = c.kind == Stick ? p.stick_x : p.substick_x;
            auto &sy = c.kind == Stick ? p.stick_y : p.substick_y;
            sx = (signed char)std::lround(x * gain);
            sy = (signed char)std::lround(-y * gain);
        }
    }
    std::lock_guard<std::mutex> lock(pad_lock);
    // Preserve a quick tap even when down/up arrive in a single SDL pump.
    tapped = cancel ? 0 : tapped | (p.buttons & ~held.buttons);
    if (cancel) repeat_ticks = 0;
    held = p;
}

void clear() {
    release_detail();
    pending={};
    gesture = {};
    fingers.clear();
    pointer.clear();
    pointer.push_back({-1, -1, SDL_EVENT_FINGER_CANCELED});
    publish(true);
}
}

extern "C" void android_touch_merge(PortPad *pad) {
    std::lock_guard<std::mutex> lock(pad_lock);
    unsigned bits = held.buttons | tapped;
    if (detail_down) bits |= 0x10;
    tapped = 0;
    // Separate repeated menu steps with released frames for edge detection.
    if (repeat_ticks > 0 && --repeat_ticks % 6 >= 4) bits |= repeat_bits;
    pad->buttons |= bits;
    if (bits & 0x40) pad->trigger_l = 255;
    if (bits & 0x20) pad->trigger_r = 255;
    if (held.stick_x || held.stick_y) {
        pad->stick_x = held.stick_x;
        pad->stick_y = held.stick_y;
    }
    if (held.substick_x || held.substick_y) {
        pad->substick_x = held.substick_x;
        pad->substick_y = held.substick_y;
    }
}

bool android_touch_event(SDL_Window *window, const SDL_Event &ev) {
    if (ev.type == SDL_EVENT_WINDOW_FOCUS_LOST || ev.type == SDL_EVENT_WILL_ENTER_BACKGROUND ||
        ev.type == SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED) clear();
    if (ev.type < SDL_EVENT_FINGER_DOWN || ev.type > SDL_EVENT_FINGER_CANCELED) return false;
    const auto &t = ev.tfinger;
    auto it = std::find_if(fingers.begin(), fingers.end(), [&](const Finger &f) { return f.id == t.fingerID; });
    int w, h;
    if (!SDL_GetWindowSizeInPixels(window, &w, &h) || w <= 0 || h <= 0) { clear(); return true; }
    ImVec2 size{float(w), float(h)};
    if (!battle && !widget && !debug_open()) {
        menu_event(t, size);
        return true;
    }
    if (ev.type == SDL_EVENT_FINGER_DOWN) {
        if (it != fingers.end()) return true;
        const Control *hit = nullptr;
        const bool debug = debug_open();
        for (const auto &c : controls) {
            if (!shown(c, debug)) continue;
            auto pos = center(c, size);
            float x = (t.x * w - pos.x) / (width(c) * scale(size));
            float y = (t.y * h - pos.y) / (c.radius * scale(size));
            if (x*x + y*y <= 1.14f) { hit = &c; break; }
        }
        if (hit && hit->kind == Toggle) {
            visible = !visible;
            clear();
            return true;
        }
#ifdef ENABLE_DEBUG_MENU
        if (hit && hit->kind == Debug) {
            clear();
            SDL_Event key{};
            key.type = SDL_EVENT_KEY_DOWN;
            key.key.key = SDLK_F3;
            debug_menu_event(window, key);
            return true;
        }
#endif
        // One finger owns each control until release, including the ImGui pointer.
        for (auto &f : fingers) if (f.control == hit) return true;
        fingers.push_back({t.fingerID, hit, 0, 0});
        it = fingers.end() - 1;
    }
    if (it == fingers.end()) return true;
    if (it->control) {
        auto pos = center(*it->control, size);
        float r = it->control->radius * scale(size);
        it->dx = (t.x * w - pos.x) / r;
        it->dy = (t.y * h - pos.y) / r;
    } else {
        pointer.push_back({t.x, t.y, SDL_EventType(ev.type)});
    }
    if (ev.type == SDL_EVENT_FINGER_UP || ev.type == SDL_EVENT_FINGER_CANCELED)
        fingers.erase(it);
    publish(ev.type == SDL_EVENT_FINGER_CANCELED);
    return true;
}

bool android_detail_pinned() { return detail_down && !detail.tracking; }

void android_touch_detail(ImVec2 lo, ImVec2 hi) {
    if (!battle && !modal) targets.push_back({lo,hi,0x10,1,TouchPage::None,0,-1,true});
}

void android_touch_replay(bool playing, bool scene, bool start, bool widgets,
                          bool hidden_farm, bool detail_visible) {
    const auto now=SDL_GetTicks();
    if (hidden_farm && !farm_hidden) hidden_since=now;
    farm_hidden=hidden_farm && !playing && !scene && !widgets;
    if (detail_down) {
        if (detail_visible) detail.last_visible=now;
        // Don't carry Z into another screen if a panel never opened or was dismissed.
        if (farm_hidden || now-detail.last_visible>600) release_detail();
    }
    if (battle != playing || widget != widgets || mouse_menu != scene) clear();
    battle = playing;
    mouse_menu = scene;
    press_start = start;
    widget = widgets;
    targets.clear();
    modal = false;
    ImGuiIO &io = ImGui::GetIO();
    for (auto &e : pointer) {
        io.AddMouseSourceEvent(ImGuiMouseSource_TouchScreen);
        if (e.type == SDL_EVENT_FINGER_CANCELED)
            io.AddMousePosEvent(-FLT_MAX, -FLT_MAX);
        else
            io.AddMousePosEvent(e.x * io.DisplaySize.x, e.y * io.DisplaySize.y);
        if (e.type != SDL_EVENT_FINGER_MOTION)
            io.AddMouseButtonEvent(0, e.type == SDL_EVENT_FINGER_DOWN);
    }
    pointer.clear();
}

void android_touch_area(ImVec2 lo, ImVec2 hi, int bits, int count) {
    if (!battle && !modal) targets.push_back({lo,hi,bits,count});
}

void android_touch_select(ImVec2 lo, ImVec2 hi, TouchPage page, int id, int direction) {
    if (!battle && !modal)
        targets.push_back({lo,hi,direction ? direction : 0x100,1,page,id});
}

// A new screen, prompt, gesture or focus change invalidates the pending tap.
// Advance one pad edge at a time and re-read the actual cursor after each step.
static void finish_selection() {
    if (pending.page==TouchPage::None) return;
    Uint64 now=SDL_GetTicks();
    if (!modal && !battle && now<pending.deadline) {
        for (const auto &t : targets) {
            if (t.page!=pending.page || t.id!=pending.id) continue;
            if (now<pending.next) return;
            if (t.bits==0x100) {
                pulse(0x100);
                break;
            }
            if ((pending.direction==4 && t.bits==8) || (pending.direction==8 && t.bits==4)) break;
            pulse(t.bits);
            pending.direction=t.bits;
            pending.next=now+140;
            return;
        }
    }
    pending={};
}

void android_touch_row(ImVec2 lo, ImVec2 hi, int delta) {
    android_touch_area(lo,hi,delta == 0 ? 0x100 : delta > 0 ? 4 : 8, std::abs(delta));
}

void android_touch_prompt(ImVec2 lo, ImVec2 hi, bool selected, bool left) {
    if (!modal) targets.clear();
    modal = true;
    // Selecting an option never implicitly confirms a save.
    targets.push_back({lo,hi,selected ? 0x100 : left ? 1 : 2,1});
}

void android_touch_setting(ImVec2 lo, ImVec2 hi, int row) {
    if (!battle && !modal)
        targets.push_back({lo,hi,0,1,TouchPage::None,0,row});
}

void android_touch_navigation(bool map) {
    if (battle || widget || mouse_menu || modal || debug_open()) return;
    mobile_ui::Canvas c(ImGui::GetForegroundDrawList());
    // The legacy menus have directional actions even when no list is visible.
    const float x=c.w/2-112, y=362;
    for (int i=0;i<4;++i) {
        const float a=x+i*57;
        c.bar(a,y,52,43,false);
        float dx=i==0 ? -1 : i==3 ? 1 : 0;
        float dy=i==1 ? -1 : i==2 ? 1 : 0;
        for (int d : {-1,1})
            c.dl->AddLine(c.p(a+26+5*dx,y+22+5*dy),
                c.p(a+26-4*dx+9*d*dy,y+22-4*dy+9*d*dx),c.accent,2.5f*c.scale);
        constexpr int bits[]={1,8,4,2};
        android_touch_area(c.p(a,y),c.p(a+52,y+43),bits[i]);
    }
    if (map) {
        // MapInfo processes B (return cursor to EXIT) before A (accept).
        android_touch_area(c.p(c.w-196,327),c.p(c.w-12,362),0x300);
        android_touch_area(c.p(c.w-315,4),c.p(c.w,74),0x300);
    }
}

void android_touch_draw() {
    finish_selection();
    const bool legends=bl_palette::active();
    auto *dl = ImGui::GetForegroundDrawList();
    auto size = ImGui::GetIO().DisplaySize;
    const float s = scale(size);
    const bool debug = debug_open();
    if (farm_hidden && !modal && !debug && SDL_GetTicks()-hidden_since<1800) {
        mobile_ui::Canvas ui(dl);
        ui.box(ui.w/2-146,347,292,42,ui.panel,0);
        ui.label("Toca para mostrar el menú",ui.w/2-140,368,280,20,ui.white,true,true);
    }
    for (auto &c : controls) {
        if (!shown(c, debug)) continue;
        auto p = center(c, size);
        float r = c.radius * s;
        const Finger *press = nullptr;
        for (auto &f : fingers) if (f.control == &c) press = &f;
        bool active = press || (c.kind == Debug && debug);
        ImU32 ink = active ? IM_COL32(6,28,39,255) : IM_COL32(228,249,255,214);
        ImU32 fill = active ? IM_COL32(67,220,248,215) : IM_COL32(5,26,39,128);
        ImU32 line = active ? IM_COL32(215,253,255,255) : IM_COL32(113,217,239,160);
        if (legends) {
            ink=active ? IM_COL32_BLACK : IM_COL32(255,241,222,224);
            fill=active ? bl_palette::orange : IM_COL32(28,21,13,147);
            line=IM_COL32(255,165,50,192);
        }
        float thickness = std::max(1.f, 3.f*s);
        if (c.kind == Toggle || c.kind == Debug || c.bits == 0x1000 || (c.bits && c.bits <= 0x40)) {
            float hw = width(c)*s;
            ImVec2 a(p.x-hw,p.y-r*.74f), b(p.x+hw,p.y+r*.74f);
            dl->AddRectFilled(a,b,fill,r*.45f);
            dl->AddRect(a,b,line,r*.45f,0,thickness);
        } else {
            dl->AddCircleFilled(p,r,fill);
            dl->AddCircle(p,r,line,0,thickness);
        }
        if (c.kind == Stick || c.kind == Camera) {
            float dx = press ? press->dx : 0, dy = press ? press->dy : 0;
            float d = r*.59f / std::max(.8f, std::hypot(dx,dy));
            p = {p.x+dx*d,p.y+dy*d};
            dl->AddCircleFilled(p,r*.39f,legends ? IM_COL32(255,152,49,158) : IM_COL32(105,204,226,134));
            dl->AddCircle(p,r*.39f,line,0,thickness);
        } else if (c.kind == Dpad) {
            for (int k=0; k<4; ++k) {
                float x = k==0 ? -1 : k==1 ? 1 : 0;
                float y = k==2 ? 1 : k==3 ? -1 : 0;
                dl->AddTriangleFilled({p.x+x*r*.84f,p.y+y*r*.84f},
                    {p.x+(x*.4f+y*.2f)*r,p.y+(y*.4f-x*.2f)*r},
                    {p.x+(x*.4f-y*.2f)*r,p.y+(y*.4f+x*.2f)*r},ink);
            }
        }
        if (*c.label) {
            auto *font = imk::font_main;
            float fs = (c.label[1] ? 33.f : 48.f)*s;
            auto dim = font->CalcTextSizeA(fs, FLT_MAX, 0, c.label);
            dl->AddText(font, fs, {p.x-dim.x*.5f,p.y-dim.y*.5f}, ink, c.label);
        }
    }
}
