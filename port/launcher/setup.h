#pragma once
#include "install.h"
#include "settings.h"
#include <memory>
#include <vector>

// The UI owns the plan. Only one InstallJob runs at a time.
struct SetupWizard {
    enum class Page { Closed, Language, Discs, Startup, Graphics, Review, Running, Finished };
    enum class Pick { None, VS3, BL, Patch, Folder, Existing, Dolphin };
    Page page = Page::Closed;
    Settings original, startup;
    Pick input = Pick::None;
    std::string base, folder, image[2], patch, dolphin, error, result, last_log;
    bool existing = false;
    DiscImage disc_info[2];
    bool selected[3]{}, paint = false;
    struct Task { int game; const char *runtime, *title; };
    std::vector<Task> tasks;
    size_t current = 0;

    void open(const std::string &exe, const std::string &location, const Settings &settings);
    void picked(const std::string &path, const std::string &failure);
    Pick draw(bool pending, InstallJob *job, const std::string &ini);
    std::unique_ptr<InstallJob> next();
    void completed(bool success, const std::string &message, const std::string &log);
    bool active() const { return page != Page::Closed; }
private:
    bool requires_converter() const;
    bool plan();
    void discs();
    void graphics();
};

void draw_patch_source();
void draw_install_progress(InstallJob *job);
