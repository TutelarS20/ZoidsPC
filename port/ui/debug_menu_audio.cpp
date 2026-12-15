/* Dear ImGui debug menu: Audio & VFX tab. */
#ifdef ENABLE_DEBUG_MENU

#include <algorithm>

#include "imgui.h"
#include "imgui_layer.h"
#include "debug_menu_internal.h"

void draw_audio_vfx_tab(const PortDbgSnapshot &s)
{
    if (!s.valid) {
        ImGui::TextDisabled("Waiting for first game-thread snapshot...");
        return;
    }

    const int bgm_max = std::max(1, s.bgm_count) - 1;
    g_bgm_id = std::clamp(g_bgm_id, 0, bgm_max);

    /* ---- BGM ---- */
    ImGui::SeparatorText("BGM (TeaBgm)");
    if (s.bgm_no >= 0) {
        ImGui::Text("Playing: #%d%s%s", s.bgm_no,
                    s.bgm_name[0] ? " - " : "", s.bgm_name);
    } else {
        ImGui::TextDisabled("Playing: Stopped (-1)");
    }
    ImGui::SetNextItemWidth(140.0f);
    if (ImGui::InputInt("Track ID##bgm", &g_bgm_id))
        g_bgm_id = std::clamp(g_bgm_id, 0, bgm_max);
    ImGui::SameLine();
    ImGui::TextDisabled("(0..%d)", bgm_max);
    ImGui::SameLine(0.0f, 12.0f);
    if (ImGui::Button("Play BGM"))
        push_cmd(PORT_DBG_CMD_BGM_PLAY, 0, g_bgm_id);
    ImGui::SameLine();
    if (ImGui::Button("Stop BGM"))
        push_cmd(PORT_DBG_CMD_BGM_STOP);

    /* ---- SFX ---- */
    ImGui::SeparatorText("Sound Effects (SeOn)");
    ImGui::SetNextItemWidth(140.0f);
    if (ImGui::InputInt("SFX ID##sfx", &g_sfx_id))
        g_sfx_id = std::clamp(g_sfx_id, 0, 356);
    ImGui::SameLine();
    ImGui::TextDisabled("(0..356)");
    ImGui::SameLine(0.0f, 12.0f);
    if (ImGui::Button("Play SFX"))
        push_cmd(PORT_DBG_CMD_SFX_PLAY, 0, g_sfx_id);
    ImGui::SameLine();
    if (ImGui::Button("Stop All SFX"))
        push_cmd(PORT_DBG_CMD_SFX_STOP);

    /* ---- Voices ---- */
    ImGui::SeparatorText("Voices (TEA_VoiceOn / TEA_VoiceOff)");
    ImGui::SetNextItemWidth(110.0f);
    if (ImGui::InputInt("Character##vc", &g_voice_chara))
        g_voice_chara = std::clamp(g_voice_chara, 0, 255);
    ImGui::SameLine(0.0f, 16.0f);
    ImGui::SetNextItemWidth(110.0f);
    if (ImGui::InputInt("Line##vl", &g_voice_line))
        g_voice_line = std::clamp(g_voice_line, 0, 99);
    ImGui::SameLine(0.0f, 12.0f);
    if (ImGui::Button("Play Voice"))
        push_cmd(PORT_DBG_CMD_VOICE_PLAY, 0, g_voice_chara, g_voice_line);
    ImGui::SameLine();
    if (ImGui::Button("Stop Voice"))
        push_cmd(PORT_DBG_CMD_VOICE_STOP);
    if (s.is_vs3)
        ImGui::TextDisabled("Path (VS3): voice/%03d/%03d_%02d.adp (missing files ignored safely)",
                            g_voice_chara, g_voice_chara, g_voice_line);
    else
        ImGui::TextDisabled("Path (BL): voice/%02d/V%02d_%02d.adp (missing files ignored safely)",
                            g_voice_chara, g_voice_chara, g_voice_line);

    /* ---- Effects (sEffectSet) ---- */
    ImGui::SeparatorText("Visual Effects (sEffectSet)");
    const bool in_battle = s.in_battle != 0 && s.zoids[0].active != 0;
    if (!in_battle) {
        ImGui::TextColored(ImVec4(1.0f, 0.78f, 0.3f, 1.0f),
                           "Enter a battle to spawn effects with sEffectSet.");
    }
    ImGui::Text("Loaded effect archives: %d / 135  |  Active sEffect slots: %d / 100",
                s.loaded_effect_count, s.active_effect_count);

    auto is_loaded = [&](int id) -> bool {
        if (id <= 0 || id >= 136)
            return false;
        return (s.loaded_effect_mask[id >> 5] & (1u << (id & 31))) != 0;
    };

    ImGui::BeginDisabled(!in_battle);
    ImGui::SetNextItemWidth(120.0f);
    if (ImGui::InputInt("Effect ID##eff", &g_effect_id))
        g_effect_id = std::clamp(g_effect_id, 1, 135);
    ImGui::SameLine();
    if (is_loaded(g_effect_id))
        ImGui::TextColored(ImVec4(0.35f, 0.9f, 0.45f, 1.0f), "[LOADED]");
    else
        ImGui::TextDisabled("[empty]");
    ImGui::SameLine(0.0f, 10.0f);
    if (ImGui::SmallButton("Prev Loaded")) {
        for (int step = 1; step < 136; step++) {
            int cand = g_effect_id - step;
            if (cand < 1) cand += 135;
            if (is_loaded(cand)) { g_effect_id = cand; break; }
        }
    }
    ImGui::SameLine();
    if (ImGui::SmallButton("Next Loaded")) {
        for (int step = 1; step < 136; step++) {
            int cand = g_effect_id + step;
            if (cand > 135) cand -= 135;
            if (is_loaded(cand)) { g_effect_id = cand; break; }
        }
    }

    static const char *const kPlaceModes[] = {
        "In Front of Zoid[0]",
        "Attached to Zoid[0]",
        "In Front of Freecam"
    };
    ImGui::SetNextItemWidth(200.0f);
    ImGui::Combo("Placement##eff", &g_effect_mode, kPlaceModes, 3);
    if (g_effect_mode != 1) {
        ImGui::SameLine(0.0f, 12.0f);
        ImGui::SetNextItemWidth(140.0f);
        ImGui::SliderFloat("Dist##eff", &g_effect_dist, 0.0f, 120.0f, "%.0f");
    }

    ImGui::BeginDisabled(!is_loaded(g_effect_id));
    if (ImGui::Button("Spawn Effect (sEffectSet)", ImVec2(200.0f, 0.0f)))
        push_cmd(PORT_DBG_CMD_EFFECT_SPAWN, 0, g_effect_id, g_effect_mode, 0, g_effect_dist);
    ImGui::EndDisabled();
    ImGui::SameLine(0.0f, 10.0f);
    if (ImGui::Button("Clear All VFX", ImVec2(120.0f, 0.0f)))
        push_cmd(PORT_DBG_CMD_EFFECT_CLEAR_ALL);
    ImGui::TextDisabled("Note: sEffectSet spawns the 3D VFX + particles AND its attached SFX (Tea_effectdat[id].se).");

    /* ---- VFX Stress Test ---- */
    ImGui::SeparatorText("VFX Stress Test (Spam sEffectSet)");
    {
        const bool stress_on = s.vfx_stress_active != 0;
        auto send_stress = [&](bool active) {
            int flags = (g_stress_random ? 1 : 0) | (g_stress_mute_sfx ? 2 : 0);
            push_cmd(PORT_DBG_CMD_VFX_STRESS, g_effect_id, active ? 1 : 0, g_stress_rate, flags,
                     g_stress_radius, g_stress_dist, 0.0f);
        };

        if (stress_on) {
            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.75f, 0.18f, 0.18f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.88f, 0.24f, 0.24f, 1.0f));
            if (ImGui::Button("STOP VFX Stress Test", ImVec2(190.0f, 0.0f)))
                send_stress(false);
            ImGui::PopStyleColor(2);
        } else {
            ImGui::BeginDisabled(!g_stress_random && !is_loaded(g_effect_id));
            if (ImGui::Button("Start VFX Stress Test", ImVec2(190.0f, 0.0f)))
                send_stress(true);
            ImGui::EndDisabled();
        }
        ImGui::SameLine(0.0f, 12.0f);
        if (ImGui::Button("Stop + Clear##vfxst", ImVec2(115.0f, 0.0f))) {
            send_stress(false);
            push_cmd(PORT_DBG_CMD_EFFECT_CLEAR_ALL);
        }
        ImGui::SameLine(0.0f, 12.0f);
        if (stress_on) {
            ImGui::TextColored(ImVec4(1.0f, 0.45f, 0.35f, 1.0f),
                               "SPAMMING %d/frame (%d / 100 slots)", g_stress_rate, s.active_effect_count);
        } else {
            ImGui::TextDisabled("Idle (%d / 100 slots)", s.active_effect_count);
        }

        bool st_changed = false;
        st_changed |= ImGui::Checkbox("Random Loaded VFX##st_rnd", &g_stress_random);
        ImGui::SameLine(0.0f, 16.0f);
        st_changed |= ImGui::Checkbox("Mute Stress SFX##st_mute", &g_stress_mute_sfx);
        if (!g_stress_random) {
            ImGui::SameLine(0.0f, 12.0f);
            ImGui::TextDisabled("(Spamming Effect ID #%d)", g_effect_id);
        }

        ImGui::SetNextItemWidth(130.0f);
        st_changed |= ImGui::SliderInt("Rate##st_rate", &g_stress_rate, 1, 20, "%d / frame");
        ImGui::SameLine(0.0f, 12.0f);
        ImGui::SetNextItemWidth(120.0f);
        st_changed |= ImGui::SliderFloat("Spread##st_rad", &g_stress_radius, 5.0f, 140.0f, "%.0f u");
        ImGui::SameLine(0.0f, 12.0f);
        ImGui::SetNextItemWidth(120.0f);
        st_changed |= ImGui::SliderFloat("Dist##st_dist", &g_stress_dist, 0.0f, 140.0f, "%.0f u");

        static int last_stress_eff_id = -1;
        if ((st_changed || (!g_stress_random && last_stress_eff_id != g_effect_id)) && stress_on) {
            send_stress(true);
            last_stress_eff_id = g_effect_id;
        } else if (!stress_on) {
            last_stress_eff_id = g_effect_id;
        }

        /* Live perf readout right here so you can watch FPS / batches under VFX load */
        ImOverlayStats ov = imgui_overlay_snapshot();
        PortDbgRenderStats rs{};
        const bool has_rs = port_dbg_menu_read_render_stats(&rs) != 0;
        if (ov.has_rates || has_rs) {
            ImGui::TextDisabled("Live Perf: %.0f pic / %.0f game fps  |  %.2f ms  |  Batches: %u total (%u ptcl, %u eff)  |  %u verts",
                                ov.has_rates ? ov.pictures_fps : 0.0f,
                                ov.has_rates ? ov.game_fps : 0.0f,
                                has_rs ? rs.frame_ms : 0.0f,
                                has_rs ? rs.batches : 0u,
                                has_rs ? rs.particle_batches : 0u,
                                has_rs ? rs.effect_batches : 0u,
                                has_rs ? rs.vertices : 0u);
        }
    }
    ImGui::EndDisabled();
}

#endif /* ENABLE_DEBUG_MENU */
