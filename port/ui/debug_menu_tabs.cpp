/* Dear ImGui debug menu: State / Live / Camera / Zoids / Weapons tabs. */
#ifdef ENABLE_DEBUG_MENU

#include <algorithm>
#include <cstdio>
#include <string>

#include "imgui.h"
#include "debug_menu_internal.h"

namespace {

const char *game_type_label(int game_type)
{
    switch (game_type) {
    case 0: return "Menu / Idle";
    case 1: return "Mission / Story";
    case 2: return "VS 2P";
    case 3: return "VS CPU";
    case 4: return "Battle / Training";
    case 5: return "VS 4P";
    case 9: return "Demo / Attract";
    default: return "Other";
    }
}

const char *win_flag_label(int win_f)
{
    switch (win_f) {
    case 0: return "Ongoing";
    case 1: return "Win (P1)";
    case 2: return "Draw";
    case 3: return "Lose / P2 Win";
    default: return "Other";
    }
}

} // namespace

void draw_state_tab(const PortDbgSnapshot &s)
{
    if (!s.valid) {
        ImGui::TextDisabled("Waiting for first game-thread snapshot...");
        return;
    }

    ImGui::Text("Snapshot #%u  |  In Battle: %s", s.seq, s.in_battle ? "YES" : "NO");
    ImGui::Separator();

    if (ImGui::BeginTable("StateTable", 2, ImGuiTableFlags_BordersInnerV | ImGuiTableFlags_RowBg)) {
        ImGui::TableSetupColumn("Field", ImGuiTableColumnFlags_WidthFixed, 175.0f);
        ImGui::TableSetupColumn("Value", ImGuiTableColumnFlags_WidthStretch);

        auto row = [](const char *label, const char *fmt, ...) {
            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);
            ImGui::TextUnformatted(label);
            ImGui::TableSetColumnIndex(1);
            va_list args;
            va_start(args, fmt);
            ImGui::TextV(fmt, args);
            va_end(args);
        };

        row("Game Mode (game_type)", "%d (%s)", s.game_type, game_type_label(s.game_type));
        if (s.map_name[0] && s.map_label[0]) {
            row("Map (GameMode.map)", "%d - %s [%s]", s.map, s.map_name, s.map_label);
        } else if (s.map_name[0]) {
            row("Map (GameMode.map)", "%d - %s", s.map, s.map_name);
        } else {
            row("Map (GameMode.map)", "%d", s.map);
        }
        if (s.stage_id >= 0)
            row("Loaded Stage (nowStage)", "st%02d (%d)", s.stage_id, s.stage_id);
        else
            row("Loaded Stage (nowStage)", "None (-1)");

        row("Mission Sub (f24)", "%d", s.mission_sub);
        row("GameMode.win", "%d", s.win_mode);
        row("GameMode.f38 / f44", "%d / %d", s.mode_f38, s.mode_f44);
        if (s.is_vs3)
            row("VS3 Mode (+0x0C/+0x14)", "%d / %d", s.vs3_mode_c, s.vs3_mode_14);

        if (s.game_time < 0) {
            row("Timer (gameTime)", "Unlimited (%d)%s", s.game_time,
                s.freeze_time ? " [FROZEN]" : "");
        } else {
            int total_sec = s.game_time / 60;
            row("Timer (gameTime)", "%02d:%02d (%d frames)%s",
                total_sec / 60, total_sec % 60, s.game_time,
                s.freeze_time ? " [FROZEN]" : "");
        }
        row("Elapsed (gametime)", "%.1fs (%d frames)", s.elapsed_time / 60.0f, s.elapsed_time);

        row("Start Flag (gameStartF)", "%d  (timer: %d)", s.game_start_f, s.game_start_tm);
        row("End Flag (gameEndF)", "%d  (timer: %d)", s.game_end_f, s.game_end_tm);
        row("Win Flag (winF)", "%d (%s)", s.win_f, win_flag_label(s.win_f));
        row("Pause (native / debug)", "%s (%d) / %s",
            s.pause_f ? "YES" : "NO", s.pause_f,
            s.debug_paused ? "PAUSED" : "Running");
        row("Active Entities", "Zoids: %d / %d  |  Weapons: %d / %d",
            s.active_zoid_count, PORT_DBG_MAX_ZOIDS,
            s.active_weapon_count, PORT_DBG_MAX_WEAPONS);

        ImGui::EndTable();
    }
}

void draw_live_tab(const PortDbgSnapshot &s)
{
    if (!s.valid) {
        ImGui::TextDisabled("Waiting for first game-thread snapshot...");
        return;
    }

    const bool in_battle = s.in_battle != 0;
    const PortDbgZoidSnap &p1 = s.zoids[0];
    const bool p1_active = in_battle && p1.active != 0;

    if (!in_battle) {
        ImGui::TextColored(ImVec4(1.0f, 0.78f, 0.3f, 1.0f),
                           "Not in battle — live Zoid / Pause controls unlock during battle.");
        ImGui::Separator();
    }

    ImGui::SeparatorText("Cheats & Timer");
    bool inv = s.invincible != 0;
    if (ImGui::Checkbox("Invincible (Zoid[0])", &inv))
        push_cmd(PORT_DBG_CMD_SET_INVINCIBLE, 0, inv ? 1 : 0);

    ImGui::SameLine(0.0f, 24.0f);
    bool freeze = s.freeze_time != 0;
    if (ImGui::Checkbox("Freeze Timer", &freeze))
        push_cmd(PORT_DBG_CMD_SET_FREEZE_TIME, 0, freeze ? 1 : 0);

    ImGui::SameLine(0.0f, 24.0f);
    bool ai_off = s.ai_disabled != 0;
    if (ImGui::Checkbox("Disable AI", &ai_off))
        push_cmd(PORT_DBG_CMD_SET_AI_DISABLED, 0, ai_off ? 1 : 0);

    ImGui::SeparatorText("Simulation Pause & Frame Step");
    ImGui::BeginDisabled(!in_battle);
    if (s.debug_paused) {
        if (ImGui::Button("Resume Battle", ImVec2(140.0f, 0.0f)))
            push_cmd(PORT_DBG_CMD_SET_PAUSE, 0, 0);
    } else {
        if (ImGui::Button("Pause Battle", ImVec2(140.0f, 0.0f)))
            push_cmd(PORT_DBG_CMD_SET_PAUSE, 0, 1);
    }
    ImGui::SameLine();
    if (ImGui::Button("Step +1 Frame", ImVec2(120.0f, 0.0f)))
        push_cmd(PORT_DBG_CMD_STEP_FRAME, 0, 1);
    ImGui::SameLine();
    if (ImGui::Button("Step +5 Frames", ImVec2(120.0f, 0.0f)))
        push_cmd(PORT_DBG_CMD_STEP_FRAME, 0, 5);
    ImGui::SameLine();
    if (s.debug_paused)
        ImGui::TextColored(ImVec4(1.0f, 0.65f, 0.2f, 1.0f), "PAUSED (elapsed=%d)", s.elapsed_time);
    else
        ImGui::TextDisabled("Running (elapsed=%d)", s.elapsed_time);
    ImGui::EndDisabled();

    ImGui::SeparatorText("Zoid[0] Health & Option Energy");
    ImGui::BeginDisabled(!p1_active);
    if (p1_active) {
        ImGui::Text("Zoid[0]: %s (type=%d, dead=%d)",
                    p1.name[0] ? p1.name : "?", p1.type, p1.death_started);

        int hp = p1.health;
        int max_hp = std::max(1, p1.max_health);
        ImGui::SetNextItemWidth(220.0f);
        if (ImGui::SliderInt("HP##p1hp", &hp, 0, max_hp))
            push_cmd(PORT_DBG_CMD_SET_HEALTH, 0, hp);
        ImGui::SameLine();
        if (ImGui::Button("Full##p1hp"))
            push_cmd(PORT_DBG_CMD_SET_HEALTH, 0, max_hp);
        ImGui::SameLine();
        if (ImGui::Button("50%##p1hp"))
            push_cmd(PORT_DBG_CMD_SET_HEALTH, 0, max_hp / 2);
        ImGui::SameLine();
        if (ImGui::Button("1 HP##p1hp"))
            push_cmd(PORT_DBG_CMD_SET_HEALTH, 0, 1);

        const bool has_energy = p1.option_energy_max > 0;
        ImGui::BeginDisabled(!has_energy);
        int en = p1.option_energy;
        int max_en = std::max(1, p1.option_energy_max);
        ImGui::SetNextItemWidth(220.0f);
        if (ImGui::SliderInt("Energy##p1en", &en, 0, max_en))
            push_cmd(PORT_DBG_CMD_SET_ENERGY, 0, en);
        ImGui::SameLine();
        if (ImGui::Button("Full##p1en"))
            push_cmd(PORT_DBG_CMD_SET_ENERGY, 0, max_en);
        ImGui::SameLine();
        if (ImGui::Button("0##p1en"))
            push_cmd(PORT_DBG_CMD_SET_ENERGY, 0, 0);
        if (!has_energy) {
            ImGui::SameLine();
            ImGui::TextDisabled("(no option part)");
        }
        ImGui::EndDisabled();
    } else {
        ImGui::TextDisabled("Zoid[0] is not active.");
    }
    ImGui::EndDisabled();

    ImGui::SeparatorText("Teleport Zoid[0]");
    ImGui::BeginDisabled(!p1_active);
    if (p1_active) {
        if (!g_tp_initialized) {
            g_tp_pos[0] = p1.pos[0];
            g_tp_pos[1] = p1.pos[1];
            g_tp_pos[2] = p1.pos[2];
            g_tp_initialized = true;
        }
        ImGui::Text("Current Pos: (%.2f, %.2f, %.2f)", p1.pos[0], p1.pos[1], p1.pos[2]);
        ImGui::SetNextItemWidth(300.0f);
        ImGui::InputFloat3("Target (X, Y, Z)", g_tp_pos, "%.1f");
        ImGui::SameLine();
        ImGui::Checkbox("Snap to ground", &g_tp_snap_ground);

        if (ImGui::Button("Teleport", ImVec2(110.0f, 0.0f)))
            push_cmd(PORT_DBG_CMD_TELEPORT_P1, 0, g_tp_snap_ground ? 1 : 0, 0, 0,
                     g_tp_pos[0], g_tp_pos[1], g_tp_pos[2]);
        ImGui::SameLine();
        if (ImGui::Button("Copy Current Pos")) {
            g_tp_pos[0] = p1.pos[0];
            g_tp_pos[1] = p1.pos[1];
            g_tp_pos[2] = p1.pos[2];
        }
        ImGui::SameLine();
        if (ImGui::Button("Up +50 Y"))
            push_cmd(PORT_DBG_CMD_TELEPORT_P1, 0, 0, 0, 0, p1.pos[0], p1.pos[1] + 50.0f, p1.pos[2]);
        ImGui::SameLine();
        if (ImGui::Button("Origin (0, 0, 0)")) {
            g_tp_pos[0] = 0.0f;
            g_tp_pos[1] = 0.0f;
            g_tp_pos[2] = 0.0f;
            push_cmd(PORT_DBG_CMD_TELEPORT_P1, 0, 1, 0, 0, 0.0f, 0.0f, 0.0f);
        }
    } else {
        g_tp_initialized = false;
        ImGui::TextDisabled("Zoid[0] is not active.");
    }
    ImGui::EndDisabled();
}

void draw_camera_tab(const PortDbgSnapshot &s)
{
    if (!s.valid) {
        ImGui::TextDisabled("Waiting for first game-thread snapshot...");
        return;
    }

    const bool in_battle = s.in_battle != 0;
    const bool fc_on = s.freecam_active != 0;

    if (!in_battle) {
        ImGui::TextColored(ImVec4(1.0f, 0.78f, 0.3f, 1.0f),
                           "Not in battle — Freecam and 2D overlays unlock during battle.");
        ImGui::Separator();
    }

    ImGui::SeparatorText("Freecam (saves & restores original battle camera)");
    ImGui::BeginDisabled(!in_battle);
    bool fc_toggle = fc_on;
    if (ImGui::Checkbox("Enable Freecam", &fc_toggle)) {
        {
            std::lock_guard<std::mutex> guard(g_state.lock);
            clear_freecam_keys_locked();
        }
        push_cmd(PORT_DBG_CMD_FREECAM_ENABLE, 0, fc_toggle ? 1 : 0);
    }
    ImGui::SameLine(0.0f, 18.0f);
    ImGui::BeginDisabled(!fc_on || !s.zoids[0].active);
    if (ImGui::Button("Teleport Zoid[0] to Freecam")) {
        push_cmd(PORT_DBG_CMD_TELEPORT_P1, 0, 1, 0, 0,
                 s.freecam_eye[0], s.freecam_eye[1], s.freecam_eye[2]);
    }
    ImGui::EndDisabled();

    ImGui::Text("Camera Eye: (%.1f, %.1f, %.1f)",
                s.freecam_eye[0], s.freecam_eye[1], s.freecam_eye[2]);
    if (fc_on) {
        const float r2d = 180.0f / 3.14159265f;
        ImGui::SameLine(0.0f, 18.0f);
        ImGui::Text("Yaw: %.1f deg  Pitch: %.1f deg", s.freecam_yaw * r2d, s.freecam_pitch * r2d);
    }

    ImGui::SetNextItemWidth(220.0f);
    ImGui::SliderFloat("Move Speed", &g_fc_speed, 10.0f, 800.0f, "%.0f u/s");
    ImGui::SetNextItemWidth(220.0f);
    ImGui::SliderFloat("Mouse Sensitivity", &g_fc_sens, 0.001f, 0.015f, "%.4f");
    ImGui::BeginDisabled(!fc_on);
    float fov = s.freecam_fov >= 20.0f ? s.freecam_fov : 60.0f;
    ImGui::SetNextItemWidth(220.0f);
    if (ImGui::SliderFloat("Freecam FOV", &fov, 25.0f, 110.0f, "%.0f deg"))
        push_cmd(PORT_DBG_CMD_FREECAM_FOV, 0, 0, 0, 0, fov);
    ImGui::EndDisabled();
    ImGui::TextDisabled("Controls: W/A/S/D move, Q/E down/up, Hold RMB + drag look, Shift 3x, Ctrl 0.25x.");
    ImGui::TextDisabled("Tip: Works even while battle is paused, and stays active if you hide this window (F3).");
    ImGui::EndDisabled();

    ImGui::SeparatorText("2D Debug Overlays (projected with sCameraPt2d)");
    ImGui::BeginDisabled(!in_battle);
    bool hb = s.show_hitboxes != 0;
    bool hb_parts = s.show_part_hitboxes != 0;
    bool tgt = s.show_target_lines != 0;
    bool ov_changed = false;
    ov_changed |= ImGui::Checkbox("Draw Zoid Hitboxes (CoObj wireframe boxes)", &hb);
    ImGui::SameLine(0.0f, 16.0f);
    ImGui::BeginDisabled(!hb);
    ov_changed |= ImGui::Checkbox("Include Head / Limb Parts", &hb_parts);
    ImGui::EndDisabled();
    ov_changed |= ImGui::Checkbox("Draw Targeting Lines & Lock Markers", &tgt);
    if (ov_changed)
        push_cmd(PORT_DBG_CMD_SET_OVERLAY, 0, hb ? 1 : 0, hb_parts ? 1 : 0, tgt ? 1 : 0);

    ImGui::TextDisabled("Overlay geometry: %d / %d lines  |  %d / %d markers",
                        g_ui_ov.valid ? g_ui_ov.line_count : 0, PORT_DBG_MAX_LINES,
                        g_ui_ov.valid ? g_ui_ov.marker_count : 0, PORT_DBG_MAX_MARKERS);
    ImGui::TextDisabled("Legend: Cyan=P1, Green=Ally, Red=Enemy, Yellow=Melee Hitbox / In-Range, Magenta=Enemy Lock");
    ImGui::EndDisabled();
}

void draw_zoids_tab(const PortDbgSnapshot &s)
{
    if (!s.valid) {
        ImGui::TextDisabled("Waiting for first game-thread snapshot...");
        return;
    }

    ImGui::Text("Active Zoids: %d / %d", s.active_zoid_count, PORT_DBG_MAX_ZOIDS);
    ImGui::SameLine(0.0f, 16.0f);
    ImGui::Checkbox("Show inactive slots (all 16)", &g_show_inactive_zoids);
    ImGui::SameLine(0.0f, 16.0f);
    bool z_ai_off = s.ai_disabled != 0;
    if (ImGui::Checkbox("Disable AI##zai", &z_ai_off))
        push_cmd(PORT_DBG_CMD_SET_AI_DISABLED, 0, z_ai_off ? 1 : 0);

    const float detail_h = (g_selected_zoid >= 0 && g_selected_zoid < PORT_DBG_MAX_ZOIDS &&
                            s.zoids[g_selected_zoid].active) ? 165.0f : 0.0f;
    const float table_h = std::max(140.0f, ImGui::GetContentRegionAvail().y - detail_h - (detail_h > 0.0f ? 8.0f : 0.0f));

    const ImGuiTableFlags flags = ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg |
                                  ImGuiTableFlags_ScrollY | ImGuiTableFlags_ScrollX |
                                  ImGuiTableFlags_Resizable | ImGuiTableFlags_SizingFixedFit;

    if (ImGui::BeginTable("ZoidsTable", 8, flags, ImVec2(0.0f, table_h))) {
        ImGui::TableSetupScrollFreeze(1, 1);
        ImGui::TableSetupColumn("#", ImGuiTableColumnFlags_WidthFixed, 28.0f);
        ImGui::TableSetupColumn("Zoid", ImGuiTableColumnFlags_WidthFixed, 145.0f);
        ImGui::TableSetupColumn("Team", ImGuiTableColumnFlags_WidthFixed, 42.0f);
        ImGui::TableSetupColumn("HP / Max", ImGuiTableColumnFlags_WidthFixed, 120.0f);
        ImGui::TableSetupColumn("Position (X, Y, Z)", ImGuiTableColumnFlags_WidthFixed, 165.0f);
        ImGui::TableSetupColumn("Anim", ImGuiTableColumnFlags_WidthFixed, 56.0f);
        ImGui::TableSetupColumn("AI", ImGuiTableColumnFlags_WidthFixed, 48.0f);
        ImGui::TableSetupColumn("Mounted Weapons", ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableHeadersRow();

        for (int i = 0; i < PORT_DBG_MAX_ZOIDS; i++) {
            const PortDbgZoidSnap &z = s.zoids[i];
            if (!z.active && !g_show_inactive_zoids)
                continue;

            ImGui::TableNextRow();
            ImGui::PushID(i);

            ImGui::TableSetColumnIndex(0);
            char idx_label[16];
            std::snprintf(idx_label, sizeof idx_label, "%2d", i);
            const bool is_sel = (g_selected_zoid == i);
            if (ImGui::Selectable(idx_label, is_sel,
                                  ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_AllowOverlap)) {
                g_selected_zoid = is_sel ? -1 : i;
            }

            if (!z.active) {
                ImGui::TableSetColumnIndex(1);
                ImGui::TextDisabled("(inactive)");
                ImGui::PopID();
                continue;
            }

            ImGui::TableSetColumnIndex(1);
            const char *disp_name = z.name[0] ? z.name : (z.model_name[0] ? z.model_name : "?");
            if (z.death_started)
                ImGui::TextColored(ImVec4(1.0f, 0.4f, 0.4f, 1.0f), "%s [%d] (DEAD)", disp_name, z.type);
            else
                ImGui::Text("%s [%d]", disp_name, z.type);

            ImGui::TableSetColumnIndex(2);
            ImGui::Text("%d", z.team_slot);

            ImGui::TableSetColumnIndex(3);
            float frac = z.max_health > 0
                ? std::clamp(static_cast<float>(z.health) / static_cast<float>(z.max_health), 0.0f, 1.0f)
                : 0.0f;
            char hp_buf[32];
            std::snprintf(hp_buf, sizeof hp_buf, "%d / %d", z.health, z.max_health);
            ImVec4 bar_col = frac > 0.5f ? ImVec4(0.22f, 0.65f, 0.28f, 1.0f)
                           : frac > 0.25f ? ImVec4(0.78f, 0.62f, 0.14f, 1.0f)
                                          : ImVec4(0.78f, 0.22f, 0.22f, 1.0f);
            ImGui::PushStyleColor(ImGuiCol_PlotHistogram, bar_col);
            ImGui::ProgressBar(frac, ImVec2(-FLT_MIN, 0.0f), hp_buf);
            ImGui::PopStyleColor();

            ImGui::TableSetColumnIndex(4);
            ImGui::Text("%.1f, %.1f, %.1f", z.pos[0], z.pos[1], z.pos[2]);

            ImGui::TableSetColumnIndex(5);
            ImGui::Text("%d", z.current_animation);
            if (ImGui::IsItemHovered()) {
                ImGui::SetTooltip("Anim: %d  |  Action: %d  |  Frame: %d",
                                  z.current_animation, z.action, z.animation_frame);
            }

            ImGui::TableSetColumnIndex(6);
            if (z.ai_active)
                ImGui::TextColored(ImVec4(0.45f, 0.85f, 1.0f, 1.0f), "ON");
            else if (z.has_ai)
                ImGui::TextDisabled("OFF*");
            else
                ImGui::TextDisabled("OFF");

            ImGui::TableSetColumnIndex(7);
            if (z.mounted_count == 0) {
                ImGui::TextDisabled("-");
            } else {
                std::string summary;
                for (int m = 0; m < z.mounted_count; m++) {
                    const PortDbgMountedWeapon &mw = z.mounted[m];
                    if (m > 0)
                        summary += ", ";
                    char part[80];
                    const char *wname = mw.name[0] ? mw.name : "?";
                    std::snprintf(part, sizeof part, "%sM%d:%s(%d)",
                                  mw.is_selected ? "*" : "", mw.mount_index, wname, mw.ammo);
                    summary += part;
                }
                ImGui::TextUnformatted(summary.c_str());
                if (ImGui::IsItemHovered())
                    ImGui::SetTooltip("%s", summary.c_str());
            }

            ImGui::PopID();
        }
        ImGui::EndTable();
    }

    if (g_selected_zoid >= 0 && g_selected_zoid < PORT_DBG_MAX_ZOIDS &&
        s.zoids[g_selected_zoid].active) {
        const PortDbgZoidSnap &z = s.zoids[g_selected_zoid];
        ImGui::Separator();
        ImGui::BeginChild("ZoidDetail", ImVec2(0.0f, 0.0f), ImGuiChildFlags_None);
        float deg = z.heading * (180.0f / 3.14159265f);
        ImGui::Text("Zoid #%d: %s (type=%d, model=%s, pilot=%d, team=%d, dead=%d)",
                    z.index, z.name[0] ? z.name : "?", z.type,
                    z.model_name[0] ? z.model_name : "-", z.person, z.team_slot, z.death_started);
        ImGui::Text("HP: %d/%d  |  Option Energy: %d/%d  |  Heading: %.1f deg  |  Action: %d  |  Anim: %d (frame %d)",
                    z.health, z.max_health, z.option_energy, z.option_energy_max,
                    deg, z.action, z.current_animation, z.animation_frame);

        ImGui::BeginDisabled(!s.in_battle);
        if (ImGui::SmallButton("Full HP"))
            push_cmd(PORT_DBG_CMD_SET_HEALTH, z.index, std::max(1, z.max_health));
        ImGui::SameLine();
        if (ImGui::SmallButton("50% HP"))
            push_cmd(PORT_DBG_CMD_SET_HEALTH, z.index, std::max(1, z.max_health / 2));
        ImGui::SameLine();
        if (ImGui::SmallButton("1 HP"))
            push_cmd(PORT_DBG_CMD_SET_HEALTH, z.index, 1);
        if (z.option_energy_max > 0) {
            ImGui::SameLine(0.0f, 12.0f);
            if (ImGui::SmallButton("Full Energy"))
                push_cmd(PORT_DBG_CMD_SET_ENERGY, z.index, z.option_energy_max);
            ImGui::SameLine();
            if (ImGui::SmallButton("0 Energy"))
                push_cmd(PORT_DBG_CMD_SET_ENERGY, z.index, 0);
        }
        ImGui::EndDisabled();

        ImGui::Text("AI: %s (ptr=%s)  |  Selected Mount: %d  |  Active Mounts: %d",
                    z.ai_active ? "ACTIVE" : "OFF", z.has_ai ? "yes" : "no",
                    z.selected_weapon_mount, z.mounted_count);
        for (int m = 0; m < z.mounted_count; m++) {
            const PortDbgMountedWeapon &mw = z.mounted[m];
            ImGui::BulletText("%sMount %d: [%d] %s  |  Ammo: %d  |  sWeapon slots: %d",
                              mw.is_selected ? "[SEL] " : "",
                              mw.mount_index, mw.weapon_type,
                              mw.name[0] ? mw.name : "?",
                              mw.ammo, mw.sub_count);
        }
        ImGui::EndChild();
    }
}

void draw_weapons_tab(const PortDbgSnapshot &s)
{
    if (!s.valid) {
        ImGui::TextDisabled("Waiting for first game-thread snapshot...");
        return;
    }

    ImGui::Text("Active Weapons: %d / %d", s.active_weapon_count, PORT_DBG_MAX_WEAPONS);
    ImGui::SameLine(0.0f, 16.0f);
    ImGui::SetNextItemWidth(160.0f);
    char preview[48];
    if (g_weapon_owner_filter == -2)
        std::snprintf(preview, sizeof preview, "Owner: All");
    else if (g_weapon_owner_filter == -1)
        std::snprintf(preview, sizeof preview, "Owner: Unowned");
    else
        std::snprintf(preview, sizeof preview, "Owner: Zoid #%d", g_weapon_owner_filter);

    if (ImGui::BeginCombo("##WeaponOwnerFilter", preview)) {
        if (ImGui::Selectable("All", g_weapon_owner_filter == -2))
            g_weapon_owner_filter = -2;
        if (ImGui::Selectable("Unowned (-1)", g_weapon_owner_filter == -1))
            g_weapon_owner_filter = -1;
        for (int i = 0; i < PORT_DBG_MAX_ZOIDS; i++) {
            if (!s.zoids[i].active)
                continue;
            char item[64];
            std::snprintf(item, sizeof item, "Zoid #%d (%s)", i,
                          s.zoids[i].name[0] ? s.zoids[i].name : "?");
            if (ImGui::Selectable(item, g_weapon_owner_filter == i))
                g_weapon_owner_filter = i;
        }
        ImGui::EndCombo();
    }

    const ImGuiTableFlags flags = ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg |
                                  ImGuiTableFlags_ScrollY | ImGuiTableFlags_ScrollX |
                                  ImGuiTableFlags_Resizable | ImGuiTableFlags_SizingFixedFit;

    if (ImGui::BeginTable("WeaponsTable", 9, flags, ImVec2(0.0f, 0.0f))) {
        ImGui::TableSetupScrollFreeze(1, 1);
        ImGui::TableSetupColumn("Slot", ImGuiTableColumnFlags_WidthFixed, 38.0f);
        ImGui::TableSetupColumn("Type / Name", ImGuiTableColumnFlags_WidthFixed, 175.0f);
        ImGui::TableSetupColumn("Owner", ImGuiTableColumnFlags_WidthFixed, 110.0f);
        ImGui::TableSetupColumn("Ammo", ImGuiTableColumnFlags_WidthFixed, 50.0f);
        ImGui::TableSetupColumn("Anim", ImGuiTableColumnFlags_WidthFixed, 44.0f);
        ImGui::TableSetupColumn("Bullet", ImGuiTableColumnFlags_WidthFixed, 48.0f);
        ImGui::TableSetupColumn("Range", ImGuiTableColumnFlags_WidthFixed, 60.0f);
        ImGui::TableSetupColumn("Rate", ImGuiTableColumnFlags_WidthFixed, 54.0f);
        ImGui::TableSetupColumn("Flags / State / Lock", ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableHeadersRow();

        for (int i = 0; i < s.active_weapon_count && i < PORT_DBG_MAX_WEAPONS; i++) {
            const PortDbgWeaponSnap &w = s.weapons[i];
            if (g_weapon_owner_filter != -2 && w.owner_zoid != g_weapon_owner_filter)
                continue;

            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);
            ImGui::Text("%d", w.slot_index);

            ImGui::TableSetColumnIndex(1);
            ImGui::Text("[%d] %s", w.type, w.name[0] ? w.name : "?");

            ImGui::TableSetColumnIndex(2);
            if (w.owner_zoid >= 0 && w.owner_zoid < PORT_DBG_MAX_ZOIDS) {
                const char *oname = s.zoids[w.owner_zoid].name[0] ? s.zoids[w.owner_zoid].name : "?";
                ImGui::Text("#%d %s", w.owner_zoid, oname);
            } else {
                ImGui::TextDisabled("-");
            }

            ImGui::TableSetColumnIndex(3);
            ImGui::Text("%d", w.ammo);

            ImGui::TableSetColumnIndex(4);
            ImGui::Text("%d", w.animation);

            ImGui::TableSetColumnIndex(5);
            ImGui::Text("%d", w.bullet_kind);

            ImGui::TableSetColumnIndex(6);
            ImGui::Text("%.0f", w.range);

            ImGui::TableSetColumnIndex(7);
            ImGui::Text("%.2f", w.rate);

            ImGui::TableSetColumnIndex(8);
            ImGui::Text("0x%X / 0x%X (mk=%d)", w.flags, w.state_flags, w.marker_count);
        }
        ImGui::EndTable();
    }
}

#endif /* ENABLE_DEBUG_MENU */
