#ifndef ZOIDS_LAUNCHER_LAUNCH_ARGS_H
#define ZOIDS_LAUNCHER_LAUNCH_ARGS_H

#include <string>
#include <utility>
#include <vector>

// Splits a launch options line into arguments, grouping text inside double quotes.
inline std::vector<std::string> split_arguments(const std::string &line)
{
    std::vector<std::string> args;
    std::string arg;
    bool quoted = false, started = false;
    for (const char c : line) {
        if (c == '"') {
            quoted = !quoted;
            started = true;
        } else if (!quoted && (c == ' ' || c == '\t')) {
            if (started)
                args.push_back(arg);
            arg.clear();
            started = false;
        } else {
            arg += c;
            started = true;
        }
    }
    if (started)
        args.push_back(std::move(arg));
    return args;
}

#endif
