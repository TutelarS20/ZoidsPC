#pragma once
#include <string>
#include <string_view>

struct JoinAddress {
    std::string text = "127.0.0.1";
    bool selected = true;
    const char *error = nullptr;

    static bool valid(std::string_view ip) {
        if (ip.empty() || ip.size() > 15 || ip == "0.0.0.0" || ip == "255.255.255.255") return false;
        for (int part = 0; part < 4; ++part) {
            auto dot = ip.find('.');
            if ((dot == ip.npos) != (part == 3)) return false;
            auto octet = ip.substr(0, dot);
            if (octet.empty() || octet.size() > 3 || (octet.size() > 1 && octet[0] == '0')) return false;
            int value = 0;
            for (char c : octet) {
                if (c < '0' || c > '9') return false;
                value = value * 10 + c - '0';
            }
            if (value > 255) return false;
            if (part < 3) ip.remove_prefix(dot + 1);
        }
        return true;
    }

    void clear() {
        text.clear();
        selected = false;
        error = nullptr;
    }
    void erase() {
        if (selected) clear();
        else if (!text.empty()) text.pop_back();
        error = nullptr;
    }
    void append(char c) {
        if (selected) clear();
        if (text.size() == 15) { error = "ADDRESS TOO LONG"; return; }
        text += c;
        error = nullptr;
    }
    void paste(std::string_view ip) {
        const auto first = ip.find_first_not_of(" \t\r\n");
        if (first != ip.npos) ip = ip.substr(first, ip.find_last_not_of(" \t\r\n") - first + 1);
        if (!valid(ip)) { error = "CLIPBOARD NEEDS AN IPV4 ADDRESS"; return; }
        text = ip;
        selected = true;
        error = nullptr;
    }
};
