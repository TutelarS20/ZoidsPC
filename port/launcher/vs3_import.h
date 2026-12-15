#pragma once
#include <string>
#include <vector>

struct Vs3Import {
    std::vector<unsigned char> data;
    std::string mission, battle;

    std::string read(const std::string &source);
    std::string install(const std::string &root) const;
};
