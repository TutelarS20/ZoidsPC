#pragma once
struct HSD_JObj;
struct BattlePreviewLabels;
extern "C++" void draw_battle_preview_names(HSD_JObj *root, const BattlePreviewLabels &labels);
extern "C" void port_battle_preview_draw(HSD_JObj *root, int leader, int partner);
