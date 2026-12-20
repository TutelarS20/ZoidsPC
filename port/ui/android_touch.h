#pragma once
struct PortPad;
#include <SDL3/SDL.h>

#ifdef __cplusplus
struct ImVec2;
bool android_touch_event(SDL_Window *window, const SDL_Event &event);
void android_touch_replay(bool playing, bool scene, bool start, bool widgets,
                          bool hidden_farm, bool detail_visible);
void android_touch_detail(ImVec2 lo, ImVec2 hi);
bool android_detail_pinned();
void android_touch_area(ImVec2 lo, ImVec2 hi, int bits, int count = 1);
// Focus an item, then activate only once its own highlighted state is observed.
enum class TouchPage { None, Hangar, Entry, Pilots, Roster, RosterList, System, Shop, Museum };
void android_touch_select(ImVec2 lo, ImVec2 hi, TouchPage page, int id, int direction);
void android_touch_row(ImVec2 lo, ImVec2 hi, int delta);
bool android_paint_active();
void android_touch_setting(ImVec2 lo, ImVec2 hi, int row);
void android_setting_choose(int row);
void android_touch_navigation(bool map);
void android_touch_draw();
void android_touch_prompt(ImVec2 lo, ImVec2 hi, bool selected, bool left);
extern "C"
#endif
void android_touch_merge(struct PortPad *pad);
