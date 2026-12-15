#pragma once

#ifdef ENABLE_DEBUG_MENU

#include <SDL3/SDL.h>

struct ImDrawList;

/* Modular Dear ImGui Debug Menu (runs on the main/window thread inside port_ui). */
bool debug_menu_is_open();
bool debug_menu_needs_frame();
bool debug_menu_event(SDL_Window *window, const SDL_Event &ev);
void debug_menu_replay();
void debug_menu_sync_input();
void debug_menu_draw();
void debug_menu_draw_overlay(ImDrawList *dl, float x0, float y0, float scale);
void debug_menu_shutdown();

#endif /* ENABLE_DEBUG_MENU */
