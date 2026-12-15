#pragma once

#include "imgui_assault.h"

namespace imk::menu_style {
// The join form, mode selector and in-game menus share the same glass and cursor.
constexpr ImU32 glass = IM_COL32(6, 16, 22, 214);
constexpr ImU32 inset = IM_COL32(5, 19, 28, 215);
constexpr ImU32 muted = IM_COL32(205, 225, 234, 235);

inline void panel(ImDrawList *dl, const LayoutTransform &lt, float x, float y,
                  float w, float h, float alpha) {
    rect(dl, lt, x, y, w, h, scale_alpha(glass, alpha));
    rect(dl, lt, x, y, w, 3, scale_alpha(AS_CYAN_HI, alpha));
}

inline void focus(ImDrawList *dl, const LayoutTransform &lt, float x, float y,
                  float w, float h, float alpha) {
    const auto fill = scale_alpha(AS_CYAN_DK, .54f * alpha);
    const auto line = scale_alpha(AS_CYAN_HI, alpha);
    rect(dl, lt, x, y, w, h, scale_alpha(inset, alpha));
    dl->AddRectFilledMultiColor(lt.to_px(x,y), lt.to_px(x+w,y+h),
                                fill, scale_alpha(fill,.32f), scale_alpha(fill,.32f), fill);
    rect(dl, lt, x, y, 3, h, line);
    rect(dl, lt, x, y+h-1, w, 1, scale_alpha(line,.65f));
}
} // namespace imk::menu_style
