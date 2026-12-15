/*
 * Runtime helpers for the debug menu's loadout / preview editing.
 * Moved literally out of ttl_main.cpp.
 */

#include "ttl_internal.h"
#include "../../port/src/port_game.h"

extern "C" {
#pragma readonly_strings on
#pragma dont_inline on
#pragma bool off

#pragma force_active on
#if defined(ENABLE_DEBUG_MENU) || defined(PORT_GAME_API)
#include "../../port/include/port_debug_menu_bridge.h"

static s16 ttl_rt_active_slot(int side)
{
    s16 slot = IveSave[side].zoid_slot;
    if (slot < 0 || slot >= 30) {
        slot = 0;
        IveSave[side].zoid_slot = 0;
    }
    return slot;
}

static void ttl_rt_sync_preview_weapons(int side, s16 zslot)
{
    int parts[10];
    int mounts[10];
    int colors[10];
    s16 ztype;
    int i;

    if (!zoid_rt_preview_is_active(side))
        return;
    ztype = (s16)zoid_rt_preview_type(side);
    if (ztype < 0 || ztype >= 300)
        ztype = IveSave[side].field_15F4;
    if (ztype < 0 || ztype >= 300)
        return;

    for (i = 0; i < 10; i++) {
        s16 m = ttl_GetMountNo(ztype, (s16)i);
        parts[i] = (int)IveSave[side].zoid_parts[zslot][i];
        mounts[i] = (int)m;
        colors[i] = (m >= 0 && m < 28) ? (int)IveSave[side].part_colors[zslot][m] : 0;
    }
    zoid_rt_preview_remount_weapons(side, parts, mounts, colors,
                                    (int)IveSave[side].zoid_field_119E[zslot]);
}

void ttl_rt_fill_loadout(PortDbgSnapshot *snap)
{
    int side;
    if (!snap)
        return;
    for (side = 0; side < 2; side++) {
        PortDbgLoadoutSnap *lo = &snap->loadout[side];
        s16 slot = IveSave[side].zoid_slot;
        s16 ztype;
        s16 mount_ztype;
        int w;
        if (slot < 0 || slot >= 30)
            slot = 0;
        ztype = IveSave[side].field_15F4;
        if (ztype < 0 || ztype >= 300)
            ztype = IveSave[side].owned_zoids[slot];
        lo->zoid_slot = (int)slot;
        lo->zoid_type = (int)ztype;
        lo->zoid_color = (int)IveSave[side].zoid_color[slot];
        lo->preview_active = zoid_rt_preview_is_active(side);
        lo->preview_zoid_type = zoid_rt_preview_type(side);
        zoid_rt_copy_name((int)ztype, 0, lo->zoid_name, PORT_DBG_NAME_LEN);
        lo->option_part = (int)IveSave[side].zoid_field_119E[slot];
        if (lo->option_part > 0)
            part_rt_copy_name(lo->option_part, lo->option_name, PORT_DBG_NAME_LEN);
        else
            lo->option_name[0] = '\0';
        mount_ztype = (lo->preview_active && lo->preview_zoid_type >= 0 && lo->preview_zoid_type < 300)
                          ? (s16)lo->preview_zoid_type
                          : ztype;
        for (w = 0; w < 8; w++) {
            int pid = (int)IveSave[side].zoid_parts[slot][w];
            int mount = (mount_ztype >= 0 && mount_ztype < 300)
                            ? (int)Tea_zoiddat[mount_ztype].default_parts[w + 10]
                            : -1;
            lo->weapon_parts[w] = pid;
            lo->weapon_mounts[w] = mount;
            lo->weapon_has_joint[w] = (lo->preview_active && mount >= 0 && mount < 28)
                                          ? zoid_rt_preview_has_mount_joint(side, mount)
                                          : 0;
            if (pid > 0)
                part_rt_copy_name(pid, lo->weapon_names[w], PORT_DBG_NAME_LEN);
            else
                lo->weapon_names[w][0] = '\0';
        }
    }
}

void ttl_rt_set_loadout_zoid(int side, int zoid_id, int reset_parts, int live_preview)
{
    int max_zoids = PORT_IS_VS3 ? 300 : 151;
    s16 slot;
    if (side < 0 || side > 1 || zoid_id < 0 || zoid_id >= max_zoids)
        return;
    if ((unsigned char)Tea_zoiddat[zoid_id].file[0] < 0x20 ||
        (unsigned char)Tea_zoiddat[zoid_id].file[0] > 0x7E)
        return;
    slot = ttl_rt_active_slot(side);
    if (IveSave[side].owned_zoid_count <= (u8)slot)
        IveSave[side].owned_zoid_count = (u8)(slot + 1);
    if (reset_parts) {
        ttl_IveSaveSetZoidDefParts((s16)side, slot, (s16)zoid_id);
        ttl_GameZoidSetZoidDefParts((s16)side, (s16)zoid_id);
    } else {
        int i;
        IveSave[side].owned_zoids[slot] = (s16)zoid_id;
        IveSave[side].zoid_color[slot] = (s8)Tea_zoiddat[zoid_id].default_color;
        GameZoid[side].type = (s16)zoid_id;
        GameZoid[side].color = IveSave[side].zoid_color[slot];
        for (i = 0; i < 28; i++)
            GameZoid[side].mounts[i] = -1;
        for (i = 0; i < 8; i++) {
            s16 m = Tea_zoiddat[zoid_id].default_parts[i + 10];
            if (m >= 0 && m < 28)
                GameZoid[side].mounts[m] = IveSave[side].zoid_parts[slot][i];
        }
    }
    IveSave[side].field_15F4 = (s16)zoid_id;
    IveSave[side].zoid_got[zoid_id] = 1;
    if (live_preview && zoid_rt_preview_is_active(side)) {
        if (zoid_rt_preview_reload_zoid(side, zoid_id, (int)IveSave[side].zoid_color[slot]))
            ttl_rt_sync_preview_weapons(side, slot);
    }
}

void ttl_rt_set_loadout_part(int side, int slot_idx, int part_id, int live_preview)
{
    s16 zslot;
    s16 ztype;
    s16 mount;
    if (side < 0 || side > 1 || slot_idx < 0 || slot_idx >= 8)
        return;
    if (part_id < -1 || part_id >= 451)
        return;
    zslot = ttl_rt_active_slot(side);
    IveSave[side].zoid_parts[zslot][slot_idx] = (s16)part_id;
    ztype = IveSave[side].field_15F4;
    if (ztype >= 0 && ztype < 300) {
        mount = Tea_zoiddat[ztype].default_parts[slot_idx + 10];
        if (mount >= 0 && mount < 28)
            GameZoid[side].mounts[mount] = (s16)part_id;
    }
    if (live_preview && zoid_rt_preview_is_active(side))
        ttl_rt_sync_preview_weapons(side, zslot);
}

void ttl_rt_set_loadout_option(int side, int part_id, int live_preview)
{
    s16 zslot;
    if (side < 0 || side > 1 || part_id < 0 || part_id >= 451)
        return;
    zslot = ttl_rt_active_slot(side);
    IveSave[side].zoid_field_119E[zslot] = (s16)part_id;
    GameZoid[side].field_5E = (s16)part_id;
    if (live_preview && zoid_rt_preview_is_active(side))
        ttl_rt_sync_preview_weapons(side, zslot);
}

void ttl_rt_set_loadout_color(int side, int color, int live_preview)
{
    s16 zslot;
    if (side < 0 || side > 1)
        return;
    if (color < 0) color = 0;
    if (color > 15) color = 15;
    zslot = ttl_rt_active_slot(side);
    IveSave[side].zoid_color[zslot] = (s8)color;
    GameZoid[side].color = (s8)color;
    if (live_preview && zoid_rt_preview_is_active(side))
        zoid_rt_preview_apply_color(side, color);
}

void ttl_rt_refresh_loadout_preview(int side)
{
    s16 slot;
    s16 ztype;
    int max_zoids = PORT_IS_VS3 ? 300 : 151;
    if (side < 0 || side > 1 || !zoid_rt_preview_is_active(side))
        return;
    slot = ttl_rt_active_slot(side);
    ztype = IveSave[side].field_15F4;
    if (ztype < 0 || ztype >= max_zoids)
        ztype = IveSave[side].owned_zoids[slot];
    if (ztype < 0 || ztype >= max_zoids)
        return;
    if (zoid_rt_preview_type(side) != (int)ztype)
        zoid_rt_preview_reload_zoid(side, (int)ztype, (int)IveSave[side].zoid_color[slot]);
    else
        zoid_rt_preview_apply_color(side, (int)IveSave[side].zoid_color[slot]);
    ttl_rt_sync_preview_weapons(side, slot);
}
#endif

#pragma force_active off
}
