#pragma once

#include "imgui.h"
#include <string>

namespace imk {
struct FontFiles {
    std::string orbitron, noto, wdxl, zen;

    explicit FontFiles(const std::string &ui_dir)
        : orbitron(ui_dir + "fonts/Orbitron-Variable.ttf"),
          noto(ui_dir + "fonts/NotoSans-Variable.ttf"),
          wdxl(ui_dir + "fonts/WDXLLubrifontTC-Regular.ttf"),
          zen(ui_dir + "fonts/ZenDots-Regular.ttf") {}

    ImFont *display(ImFontAtlas *atlas) const {
        ImFontConfig cfg{};
        cfg.OversampleH = cfg.OversampleV = 2;
        return atlas->AddFontFromFileTTF(orbitron.c_str(), 32.0f, &cfg);
    }

    ImFont *display_fallback(ImFontAtlas *atlas) const {
        ImFontConfig cfg{};
        cfg.MergeMode = true;
        cfg.OversampleH = cfg.OversampleV = 2;
        return atlas->AddFontFromFileTTF(noto.c_str(), 32.0f, &cfg);
    }

    ImFont *body(ImFontAtlas *atlas, float size) const {
        const auto *ranges = atlas->GetGlyphRangesDefault();
        ImFont *font = atlas->AddFontFromFileTTF(wdxl.c_str(), size);
        if (font) {
            ImFontConfig cfg{};
            cfg.MergeMode = true;
            atlas->AddFontFromFileTTF(noto.c_str(), size, &cfg, ranges);
        }
        return font;
    }

    ImFont *stats(ImFontAtlas *atlas) const {
        ImFontConfig cfg{};
        cfg.GlyphRanges = atlas->GetGlyphRangesDefault();
        return atlas->AddFontFromFileTTF(zen.c_str(), 32.0f, &cfg);
    }
};

inline void apply_widget_style() {
    ImGui::StyleColorsDark();
}
}
