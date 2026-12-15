#ifndef ZOIDS_LAUNCHER_GAME_RUN_H
#define ZOIDS_LAUNCHER_GAME_RUN_H

#include "system_check.h"

#include <SDL3/SDL_stdinc.h>
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

struct GameExit {
    DWORD code = 0;
    DWORD error = ERROR_SUCCESS;
    bool new_hang = false;
    bool crashed() const { return code != 0 || error != ERROR_SUCCESS || new_hang; }
};

class GameRun {
    HANDLE process = nullptr;
    SDL_Time started_at = 0;
    bool have_launch_time = false, captured_log = false;
    std::string folder, video;

public:
    GameRun() = default;
    GameRun(const GameRun &) = delete;
    GameRun &operator=(const GameRun &) = delete;
    ~GameRun();

    bool running() const { return process != nullptr; }
    DWORD start(const std::string &base, const std::string &exe, const std::vector<std::string> &args,
                const std::string &ini, bool debug_menu);
    bool finish(GameExit &result, DWORD timeout = 0);
    std::string report(const GameExit &result, const CheckLine &windows, const std::vector<CheckLine> &gpus) const;
};

#endif
