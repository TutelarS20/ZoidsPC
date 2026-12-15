#include "bug_report.h"
#include "install.h"

namespace {
// Small, uncompressed ZIP32 archives. Fixed names keep user paths out of metadata.
class Zip {
    std::string bytes, directory;
    uint16_t count = 0;

    static void word(std::string &out, uint16_t n) {
        out.push_back(char(n));
        out.push_back(char(n >> 8));
    }
    static void number(std::string &out, uint32_t n) {
        word(out, n);
        word(out, n >> 16);
    }
public:
    void add(const std::string &name, const std::string &data) {
        const uint32_t offset = bytes.size();
        number(bytes, 0x04034b50);
        number(directory, 0x02014b50);
        word(directory, 20);
        const auto crc = SDL_crc32(0, data.data(), data.size());
        for (auto *out : {&bytes, &directory}) {
            word(*out, 20);
            word(*out, 0x800); // UTF-8
            word(*out, 0); // stored
            word(*out, 0);
            word(*out, 0x21); // DOS epoch
            number(*out, crc);
            number(*out, data.size());
            number(*out, data.size());
            word(*out, name.size());
            word(*out, 0);
        }
        directory.append(10, '\0');
        number(directory, offset);
        directory += name;
        bytes += name;
        bytes += data;
        ++count;
    }
    bool attach(const std::string &path, bool screenshot) {
        if (path.empty()) return true;
        const auto dot = path.rfind('.');
        if (dot == std::string::npos) return false;
        auto ext = path.substr(dot);
        SDL_strlwr(ext.data());
        if (screenshot ? ext != ".png" && ext != ".jpg" && ext != ".jpeg" && ext != ".bmp"
                       : ext != ".sav" && ext != ".gci" && ext != ".tea") return false;
        SDL_IOStream *in = SDL_IOFromFile(path.c_str(), "rb");
        if (!in) return false;
        const auto size = SDL_GetIOSize(in);
        std::string data;
        if (size > 0 && size <= 16 * 1024 * 1024) data.resize(size);
        const bool ok = !data.empty() && SDL_ReadIO(in, data.data(), data.size()) == data.size();
        SDL_CloseIO(in);
        if (ok) add((screenshot ? "screenshot" : "save") + ext, data);
        return ok;
    }
    bool finish(const std::string &path, bool replace) {
        const uint32_t start = bytes.size();
        bytes += directory;
        number(bytes, 0x06054b50);
        number(bytes, 0);
        word(bytes, count);
        word(bytes, count);
        number(bytes, directory.size());
        number(bytes, start);
        word(bytes, 0);
        const auto target = wide_path(path);
        const auto temp = target + L"." + std::to_wstring(GetCurrentProcessId()) + L".tmp";
        HANDLE f = CreateFileW(temp.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (f == INVALID_HANDLE_VALUE) return false;
        DWORD written = 0;
        bool ok = WriteFile(f, bytes.data(), DWORD(bytes.size()), &written, nullptr) && written == bytes.size();
        CloseHandle(f);
        if (ok && MoveFileExW(temp.c_str(), target.c_str(), replace ? MOVEFILE_REPLACE_EXISTING : 0)) return true;
        DeleteFileW(temp.c_str());
        return false;
    }
};
}

bool bugs::Report::write_zip(const std::string &path, const std::string &body, bool replace) const {
    Zip zip;
    zip.add("report.txt", std::string(title) + "\n\n" + body);
    if (log && !tail.empty()) zip.add("game.log", tail);
    return zip.attach(image, true) && zip.attach(save, false) && zip.finish(path, replace);
}
