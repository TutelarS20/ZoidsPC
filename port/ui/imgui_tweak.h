#pragma once
#include "imgui_kit.h"
#include <mutex>
#include <string_view>

namespace tw {
struct Box { float x,y,w,h; };
struct Glow { bool enabled=true; ImU32 color=0; float radius=16, rings=4, intensity=1, period=1.6f; };
Glow glow();
float size(const char *id,float s);
// Associate a glyph run and its horizontal layout interval (pixels) with the current element.
void text_run(ImDrawList *dl,int first,float left,float right,std::string_view text);

// A logical element can contain arbitrary kit primitives, gradients or shaped text.
// Measure the submitted vertices, then apply a single delta to that instance.
class Elements {
    ImDrawList *dl;
    const char *id = nullptr;
    bool scaled_font = false;
    int group_anchor = 2;
    bool inherited = false;
    std::string owner_key;
    int first = 0, geometry_first = 0, cmd = 0;
    ImVec4 clip{};
public:
    explicit Elements(ImDrawList *list) : dl(list) {}
    // Infer the caption from text runs unless supplied; "" gives composite shapes an index.
    void begin(const char *name,std::string_view caption={},int map_group=2);
    void begin_child(const char *name,std::string_view caption,const char *owner,int instance,int side=0);
    // Transform preceding decoration without counting it in layout or picking bounds.
    void include_decoration(int vertex) { geometry_first = vertex; }
    void begin_picture(const char *name,const char *owner,int instance,int side);
    float font(float base) { scaled_font=true; return size(id,base); }
    void end();
    ~Elements() { end(); }
};
// Continuations (e.g. overlay contents) reuse the dedicated drawer's root instance.
imk::LayoutTransform root(const char *id,const imk::LayoutTransform &lt,bool continuation=false);
int map_anchor(int group);
void init(const std::string &dir);
// Hold for the complete render transaction: replay, reload, record, edit, save.
std::unique_lock<std::mutex> lock_store();
void frame(const imk::LayoutTransform &lt);
void space(const imk::LayoutTransform &lt); // Current list's pixel basis; hits stay in dp.
void editor();
bool event(SDL_Window *window,const SDL_Event &event);
void replay();
void sync_input();
void capture_individual(bool shortcut);
bool editing();
void close();
}
