#pragma once
#include <SDL3/SDL.h>
#include <string>

class Updater {
    enum class State { Idle, Checking, Current, Available, Downloading, Offline, Failed, Updated };
    State state = State::Idle;
    SDL_Process *process = nullptr;
    std::string version, output, ready;
    int progress = 0;
    bool canceling = false;
    std::string ini;

    void start(bool download);
    void read_output();
    bool apply();
public:
    ~Updater();
    void initialize(int result, const std::string &config);
    void cancel();
    bool busy() const { return state == State::Downloading; }
    bool poll();
    void draw_button();
    void draw_progress();
};
