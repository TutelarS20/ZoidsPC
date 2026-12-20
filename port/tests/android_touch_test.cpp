// Standalone arm64 gesture regression test. Link with section GC to discard
// rendering, and drive the same finger events and pad samples used in game.
#include "../ui/android_touch.cpp"
#include <cassert>
#include <cstdio>

static Uint64 clock_ms=1000;
extern "C" Uint64 SDL_GetTicks() { return clock_ms; }
void android_setting_choose(int) { assert(false); }

static void finger(SDL_EventType type, float x=.5f) {
    SDL_TouchFingerEvent event{};
    event.type=type;
    event.fingerID=1;
    event.x=x;
    event.y=.5f;
    menu_event(event,ImVec2(100,100));
}

static int buttons() {
    PortPad pad{};
    android_touch_merge(&pad);
    return pad.buttons;
}

static void frame(bool hidden=false, bool panel=false) {
    clock_ms+=16;
    android_touch_replay(false,false,false,false,hidden,panel);
}

int main() {
    ImGui::CreateContext();
    frame();
    android_touch_detail({40,40},{60,60});
    finger(SDL_EVENT_FINGER_DOWN);
    assert(buttons()==0x10);
    targets.clear();
    for (int i=0;i<120;++i) {
        frame(false,true);
        finger(SDL_EVENT_FINGER_MOTION,.8f);
        assert(buttons()==0x10);
    }
    finger(SDL_EVENT_FINGER_UP,.8f);
    assert(buttons()==0 && !android_detail_pinned());

    frame();
    android_touch_detail({40,40},{60,60});
    finger(SDL_EVENT_FINGER_DOWN);
    clock_ms+=90;
    finger(SDL_EVENT_FINGER_UP);
    assert(android_detail_pinned());
    for (int i=0;i<180;++i) {
        frame(false,true);
        assert(buttons()==0x10);
    }
    finger(SDL_EVENT_FINGER_DOWN,.1f);
    finger(SDL_EVENT_FINGER_UP,.1f);
    assert(buttons()==0 && !android_detail_pinned());
    frame();
    android_touch_detail({40,40},{60,60});
    finger(SDL_EVENT_FINGER_DOWN);
    assert(buttons()==0x10);
    finger(SDL_EVENT_FINGER_CANCELED);
    assert(buttons()==0);
    finger(SDL_EVENT_FINGER_DOWN);
    clear();
    assert(buttons()==0);

    // An unavailable detail panel cannot leak Z into another scene.
    frame();
    android_touch_detail({40,40},{60,60});
    finger(SDL_EVENT_FINGER_DOWN);
    finger(SDL_EVENT_FINGER_UP);
    for (int i=0;i<60;++i) frame();
    assert(buttons()==0);

    // MENU OFF removes all targets. Wait well past the hint lifetime.
    android_touch_area({40,40},{60,60},0x800);
    finger(SDL_EVENT_FINGER_DOWN);
    finger(SDL_EVENT_FINGER_UP);
    assert(buttons()==0x800);
    for (int i=0;i<300;++i) { frame(true); buttons(); }
    finger(SDL_EVENT_FINGER_DOWN,.25f);
    finger(SDL_EVENT_FINGER_UP,.25f);
    assert(buttons()==0x800 && buttons()==0x800 && buttons()==0);
    frame();
    finger(SDL_EVENT_FINGER_DOWN,.25f);
    finger(SDL_EVENT_FINGER_UP,.25f);
    assert(buttons()==0x100);
    ImGui::DestroyContext();
    puts("PASS: hold, tap, dismiss, cancel, focus, FARM restore, normal confirm");
}
