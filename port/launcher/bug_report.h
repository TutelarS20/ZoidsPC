#pragma once
#include "game_run.h"
#include <SDL3/SDL.h>

namespace bugs {
enum class Action { None, Back, Image, Save, Export };
struct Report {
    char title[160]{}, details[4096]{};
    int category = 0;
    bool system = true, graphics = true, log = true, preview = false;
    std::string status, exit_info, video, tail, image, save;
    void begin(const std::string &base, const std::string &ini, const GameExit *failure, bool have_log);
    std::string summary(const CheckLine &windows, const std::vector<CheckLine> &gpus) const;
    std::string issue_url(const std::string &body) const;
    bool write_zip(const std::string &path, const std::string &body, bool replace = true) const;
    Action draw(const CheckLine &windows, const std::vector<CheckLine> *gpus);
    void selected(Action action, const std::string &file, const std::string &error,
                  const CheckLine &windows, const std::vector<CheckLine> &gpus);
};
void rotate_logs(const std::string &base);
}
