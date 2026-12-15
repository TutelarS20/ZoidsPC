#include "../src/port_menu_scope.h"
extern "C" {
#include "types.h"
#include "../../src/ui/ttl_main_vs3_internal.h"
#include "game_save.h"
#include "../../src/ui/ttl_internal.h"
#include "joint.h"
#include "../src/port_ui_game.h"
#include "../src/port_game.h"
#include "../../src/zoid/zoid_vs3.h"
#include "../../src/ui/ttl_main_internal.h"
#include "../src/net_squad_garage.h"
#include "ttl_main_garage_world_internal.h"
#include "ttl_main_garage_portraits_internal.h"
static struct {
    struct Face {
        unsigned long long hash;
        unsigned retries;
        bool ready;
    } faces[ZOIDS_PARTY_CAPACITY];
    unsigned frame;
} hangar;

static void release_preview(ZoidState *z)
{
    if (z->joint) {
        ZoidWeaponPurge(z);
        ZoidPurge(z);
    }
}

static void load_preview(ZoidState *z, const ZoidsNetLoadout &model)
{
    release_preview(z);
    const int old_loading = dspLoadF;
    dspLoadF = 0; // Background portrait reads must not present a loading frame.
    ZoidInitC(z, model.zoid_id, model.color);
    if (z->joint) {
        GameSaveRecord preview = {};
        preview.owned_zoids[0] = model.zoid_id;
        preview.zoid_field_119E[0] = model.option_id;
        for (int point = 0; point < 10; ++point) {
            const int mount = ttl_GetMountNo(model.zoid_id, point);
            if (mount < 0 || mount >= model.mount_count) continue;
            preview.zoid_parts[0][point] = model.mounts[mount].part_id;
            preview.part_colors[0][mount] = model.mounts[mount].color_id;
        }
        mount_owned_portrait(z, preview, 0);
    }
    dspLoadF = old_loading;
}

// The renderer accepts one precache request per frame. Only load a missing
// face after selection settles. Slot 0 belongs to Farm and 15 to Workshop.
void squad_capture_faces(void)
{
    if (!menu_back1p || ++hangar.frame % 6) return;
    constexpr int slot = 14;
    auto *temp = zoid_rt_at(slot);
    if (temp->joint) return;
    for (unsigned i = 0; i < zoids_lobby_player_count(); ++i) {
        ZoidsNetLoadout model = {};
        const auto hash = squad_face(i, &model);
        auto &face = hangar.faces[i];
        if (!hash) continue;
        if (face.hash != hash) face = {hash, 0, false};
        if (face.ready || face.retries >= 5) continue;
        if (port_portrait_cache_exists(hash)) {
            face.ready = true;
            continue;
        }
        ++face.retries;
        const auto saved = GameZoid[slot];
        load_preview(temp, model);
        if (temp->joint) {
            HSD_StartRender(0);
            garage_capture_portrait(static_cast<MenuArchive *>(menu_back1p), slot, PAINT_OWNER_REMOTE + i, true, hash);
            HSD_EndRender();
            release_preview(temp);
        }
        GameZoid[slot] = saved;
        break;
    }
}

}
