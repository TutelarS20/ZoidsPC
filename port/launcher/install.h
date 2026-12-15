#ifndef ZOIDS_LAUNCHER_INSTALL_H
#define ZOIDS_LAUNCHER_INSTALL_H

#include <atomic>
#include <cstdint>
#include <string>

struct InstallGame {
    const char *title;
    const char *arg;
    const char *folder;
    const char *disc_id;
    const wchar_t *shortcut;
    int id;
    const char *alt_disc_id; // another accepted disc (same data layout), or nullptr
    const char *disc_ids;    // for messages, e.g. "GZSE or GZSJ"
};

extern const InstallGame install_games[2];
constexpr uint64_t install_space = 2ull * 1024 * 1024 * 1024;
constexpr uint64_t gamecube_iso_size = 1459978240;
std::wstring wide_path(const std::string &path);

struct DiscImage {
    const InstallGame *game = nullptr;
    uint64_t size = 0;
    std::string error;
    bool needs_conversion = false, ciso = false;
};

DiscImage inspect_disc(const std::string &image);
bool installed_data(const std::string &dir);
bool installed_game(const InstallGame &game, const std::string &dir);
bool free_install_space(const std::string &base, uint64_t &bytes);
bool can_write_install_folder(const std::string &base);

enum class Destination { Missing, Directory, Blocked };
Destination install_destination(const std::string &path);

struct InstallJob {
    enum Phase { Extracting, CancelRequested, Finishing, Painting, SkipPaint, Done };
    enum Step { Preparing, Converting, ReadingPatch, Patching, Unpacking, ConvertingData };
    std::atomic<Phase> phase{Extracting};
    std::atomic<bool> skip_paint{false};
    std::atomic<Step> step{Preparing};
    std::atomic<float> progress{0.f};
    std::string base, extractor, image, log, message, dolphin, patch;
    const InstallGame *game = nullptr;
    bool replace = false, desktop = false, start_menu = false;
    bool success = false, prepare_models = false;
    std::string runtime;

    void cancel();
    void run();
};

#endif
