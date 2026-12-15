#include "ttl_battle_preview_names.h"
#include "battle_preview_labels.h"
extern "C" {
#include "../src/port_ui_game.h"
#include "../../src/ui/ttl_main_vs3_internal.h"
extern PersonDataEntry Tea_persondat[121];
}

namespace {
PreviewPilot native_pilot(int id)
{
    const int count = sizeof Tea_persondat / sizeof *Tea_persondat;
    return {PilotBank::VS3, id, id >= 0 && id < count ? Tea_persondat[id].name : nullptr};
}
}

extern "C" void port_battle_preview_draw(HSD_JObj *root, int leader, int partner)
{
    draw_battle_preview_names(root, battle_preview_labels(native_pilot(leader), native_pilot(partner)));
}
