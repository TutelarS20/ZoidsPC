#pragma once
#include <memory>
#include <string>

class Workshop {
    struct State;
    std::shared_ptr<State> state;
public:
    bool active() const { return !!state; }
    void open(const std::string &base, const std::string &ini);
    void draw();
    static int validate(const char *ini, const char *output);
    static int test(const char *scratch, bool online);
};
