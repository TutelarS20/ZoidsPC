#include "imgui_tweak.h"
#include <mutex>
#include <vector>

namespace tw {
namespace {
struct Input {
    enum Kind { Motion, Button, Wheel, Key, Text, Focus } kind;
    float x=0,y=0;
    int code=0;
    bool down=false;
    SDL_Keymod mods=SDL_KMOD_NONE;
    std::string text;
};
std::mutex lock;
std::vector<Input> queue;
bool enabled, capture, clear, previous_cursor, started_text;
bool want_text=false;
bool individual_shortcut=false;
SDL_Window *window=nullptr;
void SDLCALL update_text(void *) {
    std::lock_guard<std::mutex> g(lock);
    if(!enabled || !window) return;
    if(want_text && !SDL_TextInputActive(window)) started_text=SDL_StartTextInput(window);
    if(!want_text && started_text) { SDL_StopTextInput(window); started_text=false; }
}
void push(Input in) {
    if(in.kind==Input::Motion && !queue.empty() && queue.back().kind==Input::Motion) queue.back()=in;
    else {
        if(queue.size()>=512) {queue.clear(); clear=true;}
        queue.push_back(std::move(in));
    }
}
ImGuiKey key(SDL_Keycode k) {
    switch(k) {
    case SDLK_TAB:return ImGuiKey_Tab;
    case SDLK_LEFT:return ImGuiKey_LeftArrow;
    case SDLK_RIGHT:return ImGuiKey_RightArrow;
    case SDLK_UP:return ImGuiKey_UpArrow;
    case SDLK_DOWN:return ImGuiKey_DownArrow;
    case SDLK_RETURN:case SDLK_KP_ENTER:return ImGuiKey_Enter;
    case SDLK_ESCAPE:return ImGuiKey_Escape;
    case SDLK_BACKSPACE:return ImGuiKey_Backspace;
    case SDLK_DELETE:return ImGuiKey_Delete;
    case SDLK_LCTRL:return ImGuiKey_LeftCtrl;
    case SDLK_RCTRL:return ImGuiKey_RightCtrl;
    case SDLK_LSHIFT:return ImGuiKey_LeftShift;
    case SDLK_RSHIFT:return ImGuiKey_RightShift;
    case SDLK_LALT:return ImGuiKey_LeftAlt;
    case SDLK_RALT:return ImGuiKey_RightAlt;
    default:return k>=SDLK_A && k<=SDLK_Z?ImGuiKey(ImGuiKey_A+(k-SDLK_A)):ImGuiKey_None;
    }
}
void disable(SDL_Window *w) {
    if(!enabled) return;
    enabled=false; capture=false; individual_shortcut=false; queue.clear(); clear=true; want_text=false;
    if(!previous_cursor) SDL_HideCursor();
    if(started_text) SDL_StopTextInput(w);
    started_text=false; window=nullptr;
}
}
void close() { std::lock_guard<std::mutex> g(lock); disable(window); }
bool editing() { std::lock_guard<std::mutex> g(lock); return enabled; }
void capture_individual(bool shortcut) { std::lock_guard<std::mutex> g(lock); individual_shortcut=shortcut; }
bool event(SDL_Window *w,const SDL_Event &e) {
    std::lock_guard<std::mutex> g(lock);
    bool down=e.type==SDL_EVENT_KEY_DOWN;
    if((down || e.type==SDL_EVENT_KEY_UP) && e.key.key==SDLK_F2) {
        if(down && !e.key.repeat) {
            if(enabled) disable(w);
            else {
                enabled=true; previous_cursor=SDL_CursorVisible(); SDL_ShowCursor();
                window=w;
                clear=true;
            }
        }
        return true;
    }
    if(!enabled) return false;
    auto motion=[&](float x,float y) {
        int width=0,height=0;
        SDL_GetWindowSize(w,&width,&height);
        push({Input::Motion,x/std::max(1,width),y/std::max(1,height)});
    };
    switch(e.type) {
    case SDL_EVENT_MOUSE_MOTION: motion(e.motion.x,e.motion.y); return true;
    case SDL_EVENT_MOUSE_BUTTON_UP: case SDL_EVENT_MOUSE_BUTTON_DOWN: {
        motion(e.button.x,e.button.y);
        int b=e.button.button==SDL_BUTTON_LEFT?0:e.button.button==SDL_BUTTON_RIGHT?1:e.button.button==SDL_BUTTON_MIDDLE?2:-1;
        if(b>=0) push({Input::Button,0,0,b,e.type==SDL_EVENT_MOUSE_BUTTON_DOWN});
        return true;
    }
    case SDL_EVENT_MOUSE_WHEEL: {
        motion(e.wheel.mouse_x,e.wheel.mouse_y);
        float sign=e.wheel.direction==SDL_MOUSEWHEEL_FLIPPED?-1.f:1.f;
        push({Input::Wheel,e.wheel.x*sign,e.wheel.y*sign}); return true;
    }
    case SDL_EVENT_TEXT_INPUT: {
        Input in{Input::Text}; in.text=e.text.text; push(std::move(in)); return capture;
    }
    case SDL_EVENT_KEY_DOWN: case SDL_EVENT_KEY_UP: {
        auto k=key(e.key.key);
        if(k!=ImGuiKey_None && !e.key.repeat) push({Input::Key,0,0,k,down,e.key.mod});
        return capture || (k==ImGuiKey_I && individual_shortcut) || k==ImGuiKey_Escape || (k==ImGuiKey_S && (e.key.mod&SDL_KMOD_CTRL)) ||
            (k>=ImGuiKey_LeftArrow && k<=ImGuiKey_DownArrow && (e.key.mod&SDL_KMOD_SHIFT));
    }
    case SDL_EVENT_WINDOW_FOCUS_GAINED: case SDL_EVENT_WINDOW_FOCUS_LOST:
        push({Input::Focus,0,0,0,e.type==SDL_EVENT_WINDOW_FOCUS_GAINED}); break;
    case SDL_EVENT_WINDOW_MOUSE_LEAVE: push({Input::Motion,-1,-1}); return true;
    }
    return false;
}
void replay() {
    auto &io=ImGui::GetIO();
    std::lock_guard<std::mutex> g(lock);
    if(clear) { io.ClearEventsQueue(); io.ClearInputKeys(); io.ClearInputMouse(); clear=false; }
    if(enabled) io.ConfigFlags|=ImGuiConfigFlags_NavEnableKeyboard;
    else io.ConfigFlags&=~ImGuiConfigFlags_NavEnableKeyboard;
    for(auto &e:queue) switch(e.kind) {
    case Input::Motion: io.AddMousePosEvent(e.x*io.DisplaySize.x,e.y*io.DisplaySize.y); break;
    case Input::Button: io.AddMouseButtonEvent(e.code,e.down); break;
    case Input::Wheel: io.AddMouseWheelEvent(e.x,e.y); break;
    case Input::Text: io.AddInputCharactersUTF8(e.text.c_str()); break;
    case Input::Focus: io.AddFocusEvent(e.down); break;
    case Input::Key:
        io.AddKeyEvent(ImGuiMod_Ctrl,e.mods&SDL_KMOD_CTRL);
        io.AddKeyEvent(ImGuiMod_Shift,e.mods&SDL_KMOD_SHIFT);
        io.AddKeyEvent(ImGuiMod_Alt,e.mods&SDL_KMOD_ALT);
        io.AddKeyEvent(ImGuiKey(e.code),e.down); break;
    }
    queue.clear();
}
void sync_input() {
    auto &io=ImGui::GetIO();
    {
        std::lock_guard<std::mutex> g(lock);
        capture=enabled && io.WantCaptureKeyboard;
        if(!enabled || want_text==io.WantTextInput) return;
        want_text=io.WantTextInput;
    }
    SDL_RunOnMainThread(update_text,nullptr,false);
}
}
