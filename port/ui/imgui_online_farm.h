#pragma once

#include "imgui_layer.h"
#include "imgui_kit.h"

void draw_online_farm(ImDrawList *draw_list, const imk::LayoutTransform &layout,
                      const ImSnapshot<PortFarm> &snapshot, Uint32 now);
