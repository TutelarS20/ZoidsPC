/* Dear ImGui debug menu: Loadout tab. */
#ifdef ENABLE_DEBUG_MENU

#include <cstdio>
#include <cstring>

#include "imgui.h"
#include "debug_menu_internal.h"

namespace {

bool match_filter_ci(const char *name, int id, const char *filter)
{
    if (!filter || !filter[0])
        return true;
    char id_buf[16];
    std::snprintf(id_buf, sizeof id_buf, "%d", id);
    if (std::strstr(id_buf, filter) != nullptr)
        return true;
    if (!name || !name[0])
        return false;
    auto to_low = [](unsigned char c) -> unsigned char {
        return (c >= 'A' && c <= 'Z') ? static_cast<unsigned char>(c + ('a' - 'A')) : c;
    };
    const size_t flen = std::strlen(filter);
    const size_t nlen = std::strlen(name);
    if (flen > nlen)
        return false;
    for (size_t i = 0; i + flen <= nlen; i++) {
        size_t j = 0;
        while (j < flen && to_low(static_cast<unsigned char>(name[i + j])) ==
                               to_low(static_cast<unsigned char>(filter[j])))
            j++;
        if (j == flen)
            return true;
    }
    return false;
}

} // namespace

void draw_loadout_tab(const PortDbgSnapshot &s)
{
    if (!s.valid) {
        ImGui::TextDisabled("Waiting for first game-thread snapshot...");
        return;
    }
    if (!g_ui_cat.ready)
        port_dbg_menu_catalog_read(&g_ui_cat);

    const bool in_battle = s.in_battle != 0;
    if (in_battle) {
        ImGui::TextColored(ImVec4(1.0f, 0.45f, 0.35f, 1.0f),
                           "LOCKED DURING BATTLE — Return to a menu / hangar to change Zoid or equipment.");
        ImGui::Separator();
    }

    ImGui::BeginDisabled(in_battle);

    ImGui::RadioButton("P1 (IveSave[0])", &g_lo_side, 0);
    ImGui::SameLine(0.0f, 16.0f);
    ImGui::RadioButton("P2 / VS Side 2 (IveSave[1])", &g_lo_side, 1);

    const PortDbgLoadoutSnap &lo = s.loadout[g_lo_side & 1];
    ImGui::SameLine(0.0f, 20.0f);
    if (lo.preview_active) {
        ImGui::TextColored(ImVec4(0.4f, 0.95f, 0.5f, 1.0f),
                           "3D Preview: Active (Zoid[%d])", g_lo_side & 1);
    } else {
        ImGui::TextDisabled("3D Preview: None on this screen");
    }

    ImGui::Text("Active Zoid (slot %d): [%d] %s  |  Color: %d",
                lo.zoid_slot, lo.zoid_type, lo.zoid_name[0] ? lo.zoid_name : "?", lo.zoid_color);

    const int lp = g_lo_live_preview ? 1 : 0;
    int col = lo.zoid_color;
    ImGui::SetNextItemWidth(140.0f);
    if (ImGui::SliderInt("Zoid Color##locol", &col, 0, 15))
        push_cmd(PORT_DBG_CMD_LOADOUT_SET_COLOR, g_lo_side & 1, col, 0, lp);
    ImGui::SameLine(0.0f, 14.0f);
    ImGui::Checkbox("Reset weapons on Zoid change", &g_lo_reset_parts);
    ImGui::SameLine(0.0f, 14.0f);
    ImGui::Checkbox("Live 3D Preview", &g_lo_live_preview);
    ImGui::SameLine(0.0f, 10.0f);
    ImGui::BeginDisabled(!lo.preview_active);
    if (ImGui::SmallButton("Sync 3D"))
        push_cmd(PORT_DBG_CMD_LOADOUT_REFRESH_PREVIEW, g_lo_side & 1);
    ImGui::EndDisabled();

    {
        bool split_wp = port_dbg_menu_get_split_weapons() != 0;
        if (ImGui::Checkbox("Individual Fire (Custom Weapons)", &split_wp))
            port_dbg_menu_set_split_weapons(split_wp ? 1 : 0);
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayShort)) {
            ImGui::SetTooltip("Assigns each non-native custom weapon its own selectable weapon group (0..9)\n"
                              "on battle start, instead of merging all custom weapons into group 9.");
        }
    }

    if (!g_ui_cat.ready) {
        ImGui::TextDisabled("Catalog loading (waiting for TEA_defstatusload)...");
        ImGui::EndDisabled();
        return;
    }

    const float half_w = (ImGui::GetContentRegionAvail().x - 10.0f) * 0.5f;

    /* ---- Left pane: Zoid Selector ---- */
    ImGui::BeginChild("LoadoutZoidPane", ImVec2(half_w, 0.0f), ImGuiChildFlags_Borders);
    ImGui::TextUnformatted("Select Zoid (Menu Only)");
    ImGui::SetNextItemWidth(-1.0f);
    ImGui::InputTextWithHint("##ZoidFilter", "Filter by name or ID...", g_lo_zoid_filter, sizeof g_lo_zoid_filter);
    ImGui::BeginChild("ZoidListScroll", ImVec2(0.0f, 0.0f), ImGuiChildFlags_None);
    for (int i = 0; i < g_ui_cat.zoid_count && i < PORT_DBG_CATALOG_MAX_ZOIDS; i++) {
        const PortDbgCatalogZoid &cz = g_ui_cat.zoids[i];
        if (!cz.valid)
            continue;
        if (!match_filter_ci(cz.name, cz.id, g_lo_zoid_filter))
            continue;
        char lbl[80];
        std::snprintf(lbl, sizeof lbl, "[%03d] %s (%s)##z%d",
                      cz.id, cz.name[0] ? cz.name : cz.model, cz.model, cz.id);
        const bool is_cur = (lo.zoid_type == cz.id);
        if (ImGui::Selectable(lbl, is_cur)) {
            push_cmd(PORT_DBG_CMD_LOADOUT_SET_ZOID, g_lo_side & 1, cz.id, g_lo_reset_parts ? 1 : 0, lp);
        }
    }
    ImGui::EndChild();
    ImGui::EndChild();

    ImGui::SameLine();

    /* ---- Right pane: Weapon Slots & Option Part ---- */
    ImGui::BeginChild("LoadoutPartsPane", ImVec2(0.0f, 0.0f), ImGuiChildFlags_Borders);
    ImGui::TextUnformatted("Equipped Slots (click slot, then pick part below)");
    for (int w = 0; w < 8; w++) {
        char slbl[96];
        const int mtp = lo.weapon_mounts[w];
        const bool has_mount = (mtp >= 0);
        if (lo.weapon_parts[w] > 0) {
            if (has_mount)
                std::snprintf(slbl, sizeof slbl, "Slot %d [MTP %d]: [%d] %s##ws%d",
                              w, mtp, lo.weapon_parts[w],
                              lo.weapon_names[w][0] ? lo.weapon_names[w] : "?", w);
            else
                std::snprintf(slbl, sizeof slbl, "Slot %d [no mount]: [%d] %s##ws%d",
                              w, lo.weapon_parts[w],
                              lo.weapon_names[w][0] ? lo.weapon_names[w] : "?", w);
        } else {
            if (has_mount)
                std::snprintf(slbl, sizeof slbl, "Slot %d [MTP %d]: (empty)##ws%d", w, mtp, w);
            else
                std::snprintf(slbl, sizeof slbl, "Slot %d [no mount]: (empty)##ws%d", w, w);
        }
        if (!has_mount)
            ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
        if (ImGui::Selectable(slbl, g_lo_edit_slot == w))
            g_lo_edit_slot = w;
        if (!has_mount)
            ImGui::PopStyleColor();
    }
    {
        char olbl[80];
        if (lo.option_part > 0)
            std::snprintf(olbl, sizeof olbl, "Option: [%d] %s##wopt",
                          lo.option_part, lo.option_name[0] ? lo.option_name : "?");
        else
            std::snprintf(olbl, sizeof olbl, "Option: (none)##wopt");
        if (ImGui::Selectable(olbl, g_lo_edit_slot == 8))
            g_lo_edit_slot = 8;
    }

    ImGui::Separator();
    if (ImGui::SmallButton("Clear Selected Slot")) {
        if (g_lo_edit_slot == 8)
            push_cmd(PORT_DBG_CMD_LOADOUT_SET_OPTION, g_lo_side & 1, 0, 0, lp);
        else
            push_cmd(PORT_DBG_CMD_LOADOUT_SET_PART, g_lo_side & 1, g_lo_edit_slot, -1, lp);
    }
    ImGui::SetNextItemWidth(-1.0f);
    ImGui::InputTextWithHint("##PartFilter", "Filter parts by name or ID...", g_lo_part_filter, sizeof g_lo_part_filter);
    ImGui::BeginChild("PartListScroll", ImVec2(0.0f, 0.0f), ImGuiChildFlags_None);
    for (int i = 1; i < g_ui_cat.part_count && i < PORT_DBG_CATALOG_MAX_PARTS; i++) {
        const PortDbgCatalogPart &cp = g_ui_cat.parts[i];
        if (!cp.valid)
            continue;
        if (!match_filter_ci(cp.name, cp.id, g_lo_part_filter))
            continue;
        char plbl[80];
        std::snprintf(plbl, sizeof plbl, "[%03d] %s (cat %d)##p%d",
                      cp.id, cp.name[0] ? cp.name : "?", cp.category, cp.id);
        const bool is_eq = (g_lo_edit_slot == 8) ? (lo.option_part == cp.id)
                                                 : (lo.weapon_parts[g_lo_edit_slot] == cp.id);
        if (ImGui::Selectable(plbl, is_eq)) {
            if (g_lo_edit_slot == 8)
                push_cmd(PORT_DBG_CMD_LOADOUT_SET_OPTION, g_lo_side & 1, cp.id, 0, lp);
            else
                push_cmd(PORT_DBG_CMD_LOADOUT_SET_PART, g_lo_side & 1, g_lo_edit_slot, cp.id, lp);
        }
    }
    ImGui::EndChild();
    ImGui::EndChild();

    ImGui::EndDisabled();
}

#endif /* ENABLE_DEBUG_MENU */
