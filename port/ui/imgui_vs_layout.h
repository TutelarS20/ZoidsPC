#pragma once

// Native BL VS layout in the shared 1440 x 1080 design space.
namespace vs_layout {
inline constexpr const char *column[] = {"vs_menu.player1", "vs_menu.player2"};
inline constexpr float left[] = {74, 992};
inline constexpr float picture_x(int side) { return left[side] + 7; }
inline constexpr float picture_y(bool zoid) { return zoid ? 540 : 252; }
inline constexpr float picture_w = 360, picture_h = 288;
}
