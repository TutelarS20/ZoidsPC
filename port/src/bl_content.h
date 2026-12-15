#pragma once
#include <SDL3/SDL.h>

// The content-only installer does not require a standalone BL n_Zoid.dat.
static inline int port_bl_content_installed(const char *directory)
{
    static const char *const required[] = {
        "zoid/all_tex/a03_E.tpl",
        "menu/picture/sz048.dat",
        "menu/picture/sz069.dat",
        "menu/demo/demosell00.dat",
        "menu/demo/demosell01.dat",
        "menu/demo/demosell02.dat",
        "zoids_data.txt",
    };
    char path[4096];
    for (size_t i = 0; i < SDL_arraysize(required); ++i) {
        SDL_PathInfo info;
        const int n = SDL_snprintf(path, sizeof path, "%s/%s", directory, required[i]);
        if (n < 0 || (size_t)n >= sizeof path || !SDL_GetPathInfo(path, &info) ||
            info.type != SDL_PATHTYPE_FILE || !info.size) return 0;
    }
    return 1;
}
