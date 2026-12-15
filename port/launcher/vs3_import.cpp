#include "vs3_import.h"
#include <algorithm>
#include <array>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <numeric>
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

namespace {
namespace fs = std::filesystem;
constexpr int block = 0x2000, record = 0x1cb0;

// GameSaveRecord (game_save.h). Its checksum is a byte sum, unchanged by swaps.
void unpack(unsigned char *p)
{
    auto swap = [p](int first, int end, int width) {
        for (int i = first; i < end; i += width)
            std::reverse(p + i, p + i + width);
    };
    swap(0, 4, 4);
    swap(4, 0x40, 2);
    swap(0x42, 0x128e, 2);
    swap(0x15f4, 0x1608, 2);
    swap(0x168a, 0x18e2, 2);
    swap(0x1c4c, 0x1c4e, 2);
    swap(0x1c80, 0x1c84, 4);
    swap(0x1c84, 0x1c86, 2);
    swap(0x1c92, 0x1c94, 2);
    swap(0x1c9c, 0x1ca0, 4);
}
}

std::string Vs3Import::read(const std::string &source)
{
    *this = {};
    std::ifstream in(fs::u8path(source), std::ios::binary);
    if (!in) return "Cannot open the selected file.";
    unsigned char header[64];
    std::vector<unsigned char> raw(10 * block);
    if (!in.read(reinterpret_cast<char *>(header), sizeof header) ||
        std::memcmp(header, "GZVJDA", 6) || std::memcmp(header + 8, "ZOIDSVS3.TEA", 13) ||
        header[56] || header[57] != 10 ||
        !in.read(reinterpret_cast<char *>(raw.data()), raw.size()) || in.peek() != EOF ||
        std::memcmp(raw.data() + 0x640, "\0\0\x1c\xb0", 4))
        return "Choose a Japanese Zoids VS III .gci file (GZVJ, 10 blocks).";

    std::reverse(raw.begin() + 0x640, raw.begin() + 0x644);
    unpack(raw.data() + 0x644);
    for (int i = 1; i < 10; ++i) {
        auto p = raw.data() + i * block;
        if (i > 1 && std::all_of(p, p + record, [](unsigned char c) { return !c; })) continue;
        if (std::memcmp(p + record - 5, "Tears", 5) ||
            p[record - 6] != (std::accumulate(p, p + record - 10, 0u) & 255))
            return "Invalid signature or checksum.";
        unpack(p);
        if (i == 1 || !std::memcmp(p, "\0\0\0\0", 4)) continue;
        if (std::memcmp(p, "\1\0\0\0", 4) || p[0x40] > 30)
            return "Invalid slot data.";
        auto &slots = i < 6 ? mission : battle;
        if (!slots.empty()) slots += ", ";
        slots += std::to_string(i < 6 ? i - 1 : i - 5);
    }
    data = std::move(raw);
    return {};
}

std::string Vs3Import::install(const std::string &root) const
{
    if (data.size() != 10 * block || root.empty()) return "No valid save selected.";
    const auto card = fs::u8path(root) / "card_a";
    const auto target = card / "ZOIDSVS2.TEA.dat";
    const auto meta = card / "ZOIDSVS2.TEA.stat";
    std::error_code ec;
    fs::create_directories(card, ec);
    if (ec) return "Cannot create the card A folder.";
    // Stage on the same volume so a failed write cannot truncate the current save.
    const auto tmp = card / ("vs3-import-" + std::to_string(GetCurrentProcessId()) + ".tmp");
    auto write = [](const fs::path &file, const unsigned char *bytes, DWORD length) {
        HANDLE h = CreateFileW(file.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, 0, nullptr);
        if (h == INVALID_HANDLE_VALUE) return false;
        DWORD written = 0;
        bool ok = WriteFile(h, bytes, length, &written, nullptr) && written == length && FlushFileBuffers(h);
        CloseHandle(h);
        if (!ok) DeleteFileW(file.c_str());
        return ok;
    };
    if (!write(tmp, data.data(), static_cast<DWORD>(data.size())))
        return "Cannot write to the card A folder.";
    // CARDStat uses the port's legacy game ID even for VS III.
    bool created = false;
    if (!fs::exists(meta, ec)) {
        std::array<unsigned char, 108> stat{};
        std::memcpy(stat.data(), "ZOIDSVS2.TEA", 12);
        stat[33] = 0x40;
        stat[34] = 1;
        std::memcpy(stat.data() + 40, "GZSE70", 6);
        stat[48] = 0x40;
        stat[52] = 1;
        stat[54] = 3;
        created = write(meta, stat.data(), static_cast<DWORD>(stat.size()));
        if (!created) {
            DeleteFileW(tmp.c_str());
            return "Cannot create the card metadata.";
        }
    }
    if (!MoveFileExW(tmp.c_str(), target.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        DeleteFileW(tmp.c_str());
        if (created) DeleteFileW(meta.c_str());
        return "Cannot replace the save. Close the game and check folder permissions.";
    }
    return {};
}
