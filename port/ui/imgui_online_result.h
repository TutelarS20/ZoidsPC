#pragma once

#include "imgui_kit.h"

struct PortOnlineResult;
void draw_zoids_tally(ImDrawList *, const imk::LayoutTransform &, const PortOnlineResult &);
void draw_zoids_choices(ImDrawList *, const imk::LayoutTransform &, const PortOnlineResult &);
void draw_online_result(ImDrawList *, const imk::LayoutTransform &, const PortOnlineResult &);
