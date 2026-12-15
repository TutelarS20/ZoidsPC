/* Dear ImGui debug menu: Renderer and Paint tabs. */
#ifdef ENABLE_DEBUG_MENU

#include "imgui.h"
#include "imgui_layer.h"
#include "mask_tuner.h"
#include "debug_menu_internal.h"

void draw_renderer_tab()
{
    ImOverlayStats ov = imgui_overlay_snapshot();
    PortDbgRenderStats rs{};
    const bool has_rs = port_dbg_menu_read_render_stats(&rs) != 0;

    ImGui::SeparatorText("Display & Overlay");
    if (port_config_dlss_enabled()) {
        int model = port_config_dlss_model();
        if (ImGui::BeginCombo("DLSS model", port_config_dlss_model_name(model))) {
            for (int i = 0; const char *name = port_config_dlss_model_name(i); ++i)
                if (ImGui::Selectable(name, model == i)) port_config_set_dlss_model(i);
            ImGui::EndCombo();
        }
    }
    if (ov.has_rates) {
        ImGui::Text("Pictures: %.0f fps  |  Game: %.0f fps%s",
                    ov.pictures_fps, ov.game_fps,
                    has_rs ? "" : "");
    } else {
        ImGui::Text("Pictures: - fps  |  Game: - fps");
    }
    if (has_rs && rs.frame_ms > 0.0f) {
        ImGui::SameLine(0.0f, 16.0f);
        ImGui::Text("Game frame: %.2f ms", rs.frame_ms);
    }
    ImGui::Text("Window: %d x %d", ov.window_w, ov.window_h);
    if (ov.aspect > 1.34f) {
        ImGui::Text("Render: %.0f lines  |  Aspect: %.2f:1",
                    ov.render_lines, ov.aspect);
    } else {
        ImGui::Text("Render: %.0f lines  |  Aspect: 4:3",
                    ov.render_lines);
    }
    ImGui::Text("Interpolation: %s  |  Vsync: %s",
                ov.interpolate ? "on" : "off",
                ov.vsync ? "on" : "off");

    ImGui::SeparatorText("GX / TEV Debug Toggles");
    int flags = port_dbg_menu_get_render_flags();
    bool wf = (flags & PORT_DBG_RFLAG_WIREFRAME) != 0;
    bool nt = (flags & PORT_DBG_RFLAG_NO_TEXTURES) != 0;
    bool ns = (flags & PORT_DBG_RFLAG_NO_SHADOWS) != 0;
    bool nf = (flags & PORT_DBG_RFLAG_NO_FOG) != 0;
    bool changed = false;
    changed |= ImGui::Checkbox("Wireframe (3D World)", &wf);
    ImGui::SameLine(0.0f, 20.0f);
    changed |= ImGui::Checkbox("No Textures (3D World)", &nt);
    changed |= ImGui::Checkbox("No Shadows", &ns);
    ImGui::SameLine(0.0f, 20.0f);
    changed |= ImGui::Checkbox("No Fog", &nf);
    if (changed) {
        int nf_bits = (wf ? PORT_DBG_RFLAG_WIREFRAME : 0)
                    | (nt ? PORT_DBG_RFLAG_NO_TEXTURES : 0)
                    | (ns ? PORT_DBG_RFLAG_NO_SHADOWS : 0)
                    | (nf ? PORT_DBG_RFLAG_NO_FOG : 0);
        port_dbg_menu_set_render_flags(nf_bits);
    }
    ImGui::SameLine(0.0f, 24.0f);
    ImGui::BeginDisabled(flags == 0);
    if (ImGui::SmallButton("Reset All"))
        port_dbg_menu_set_render_flags(0);
    ImGui::EndDisabled();

    ImGui::SeparatorText("Post-processing");
    {
        int post_view = port_dbg_menu_get_post_view();
        const char *views[] = {"Normal", "Depth", "Velocity", "Shadow atlas", "CSM cascades", "Fog transmittance", "Fog in-scatter", "GTAO", "Env cubemap"};
        if (ImGui::Combo("Post view", &post_view, views, IM_ARRAYSIZE(views)))
            port_dbg_menu_set_post_view(post_view);
        bool env_cube = port_dbg_menu_get_env_cubemap() != 0;
        if (ImGui::Checkbox("Env Cubemap", &env_cube))
            port_dbg_menu_set_env_cubemap(env_cube);
        bool gtao = port_dbg_menu_get_gtao() != 0;
        if (ImGui::Checkbox("GTAO", &gtao))
            port_dbg_menu_set_gtao(gtao);
        float ao_strength = port_dbg_menu_get_ao_strength();
        if (ImGui::SliderFloat("AO Strength", &ao_strength, 0.0f, 2.0f, "%.2f"))
            port_dbg_menu_set_ao_strength(ao_strength);
        float ao_radius = port_dbg_menu_get_ao_radius();
        if (ImGui::SliderFloat("AO Radius", &ao_radius, 0.5f, 10.0f, "%.2f"))
            port_dbg_menu_set_ao_radius(ao_radius);
        float ssgi_strength = port_dbg_menu_get_ssgi_strength();
        if (ImGui::SliderFloat("SSGI Strength", &ssgi_strength, 0.0f, 4.0f, "%.2fx"))
            port_dbg_menu_set_ssgi_strength(ssgi_strength);
        float ambient_light = port_dbg_menu_get_ambient_light();
        if (ImGui::SliderFloat("Ambient Light", &ambient_light, 0.0f, 2.0f, "%.2fx"))
            port_dbg_menu_set_ambient_light(ambient_light);
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("Soft glow around bright areas. 0 turns it off.");
        const auto post_strength = [](const char *label, PortDbgPostEffect effect, bool enabled) {
            ImGui::BeginDisabled(!enabled);
            float strength = port_dbg_menu_get_post_strength(effect);
            if (ImGui::SliderFloat(label, &strength, 0.0f, 4.0f, "%.2fx", ImGuiSliderFlags_AlwaysClamp))
                port_dbg_menu_set_post_strength(effect, strength);
            ImGui::EndDisabled();
        };
        bool godrays = port_config_fog_godrays() != 0;
        if (ImGui::Checkbox("Godrays", &godrays))
            port_config_debug_set_fog_godrays(godrays);
        post_strength("Godrays Strength", PORT_DBG_POST_GODRAYS, godrays);
        int glare = port_config_light_glare();
        if (ImGui::Combo("Glare Mode", &glare, "Off\0Low\0High\0Solar Anime\0"))
            port_config_debug_set_light_glare(glare);
        post_strength("Glare Strength", PORT_DBG_POST_GLARE, glare != 0);
        bool bloom = port_config_bloom() != 0;
        if (ImGui::Checkbox("Bloom", &bloom))
            port_config_debug_set_bloom(bloom);
        post_strength("Bloom Strength", PORT_DBG_POST_BLOOM, bloom);
        int visor_glow = port_config_emissive_glow();
        if (ImGui::Combo("Visor Glow", &visor_glow, "Off\0Low\0Medium\0High\0"))
            port_config_debug_set_emissive_glow(visor_glow);
        post_strength("Visor Glow Strength", PORT_DBG_POST_VISOR_GLOW, visor_glow != 0);
        bool volumetric_fog = port_dbg_menu_get_volumetric_fog() != 0;
        if (ImGui::Checkbox("Volumetric Fog", &volumetric_fog))
            port_dbg_menu_set_volumetric_fog(volumetric_fog);
        float fog_density = port_dbg_menu_get_fog_density();
        if (ImGui::SliderFloat("Fog Density x", &fog_density, 0.2f, 3.0f, "%.2fx"))
            port_dbg_menu_set_fog_density(fog_density);
        float fog_falloff = port_dbg_menu_get_fog_height_falloff();
        if (ImGui::SliderFloat("Height Falloff", &fog_falloff, 0.0f, 0.1f, "%.3f"))
            port_dbg_menu_set_fog_height_falloff(fog_falloff);
    }

    ImGui::SeparatorText("Procedural Sky (GLSL 450 / Vulkan SPIR-V)");
    {
        static const char *const kSkyPresets[PORT_DBG_SKY_PRESET_COUNT] = {
            "Auto (Per-Map)",
            "Clear Day",
            "Golden Sunset",
            "Starry Night",
            "Desert Mirage",
            "Volcanic Storm",
            "Arctic Overcast",
            "Planet Zi Twilight",
            "Rain Overcast",
            "Desert Dusk"
        };
        PortDbgSkyConfig sc{};
        port_dbg_menu_get_sky_config(&sc);
        PortDbgSkyFrame sf{};
        const bool sky_live = port_dbg_menu_read_sky_frame(&sf) != 0;

        bool sky_changed = false;
        bool sky_on = sc.enabled != 0;
        if (ImGui::Checkbox("Enable Procedural Sky (Battle 1P)", &sky_on)) {
            sc.enabled = sky_on ? 1 : 0;
            sky_changed = true;
        }
        ImGui::SameLine(0.0f, 16.0f);
        if (sky_live && sf.resolved_preset > 0 && sf.resolved_preset < PORT_DBG_SKY_PRESET_COUNT) {
            ImGui::TextColored(ImVec4(0.45f, 0.92f, 1.0f, 1.0f),
                               "Stage #%02d -> %s", sf.stage_id, kSkyPresets[sf.resolved_preset]);
        } else if (sky_on) {
            ImGui::TextDisabled("(Active in 1P battles)");
        }

        {
            static const char *const rain_modes[] = {"Vanilla", "Replaced", "Off"};
            int rain_mode = port_config_rain_mode();
            ImGui::SetNextItemWidth(190.0f);
            if (ImGui::Combo("Rain##rainmode", &rain_mode, rain_modes, 3)) {
                port_config_set_rain_mode(rain_mode);
                port_config_save();
            }
            float rain_override = port_dbg_menu_get_rain_override();
            ImGui::SetNextItemWidth(190.0f);
            if (ImGui::SliderFloat("Rain Override##rainoverride", &rain_override, -1.0f, 1.0f,
                                   rain_override < 0.0f ? "Auto" : "%.2f"))
                port_dbg_menu_set_rain_override(rain_override);
            float snow_override = port_dbg_menu_get_snow_override();
            ImGui::SetNextItemWidth(190.0f);
            if (ImGui::SliderFloat("Snow Override##snowoverride", &snow_override, -1.0f, 1.0f,
                                   snow_override < 0.0f ? "Auto" : "%.2f"))
                port_dbg_menu_set_snow_override(snow_override);
        }

        if (sky_on) {
            ImGui::SetNextItemWidth(190.0f);
            if (ImGui::Combo("Atmosphere Preset##skyp", &sc.preset, kSkyPresets, PORT_DBG_SKY_PRESET_COUNT))
                sky_changed = true;
            ImGui::SameLine(0.0f, 12.0f);
            if (ImGui::SmallButton("Reset Sky")) {
                sc.preset = PORT_DBG_SKY_AUTO;
                sc.custom_sun = 0;
                sc.sync_lighting = 1;
                sc.sun_elev_deg = 28.0f;
                sc.sun_azim_deg = 135.0f;
                sc.cloud_coverage = -1.0f;
                sc.cloud_speed = 1.0f;
                sc.dynamic_weather = 0;
                sc.weather_period = 120.0f;
                sc.haze_strength = 0.55f;
                sc.star_strength = -1.0f;
                sc.fog_blend = 0.30f;
                sc.light_strength = 1.0f;
                sky_changed = true;
            }

            bool sync_l = sc.sync_lighting != 0;
            if (ImGui::Checkbox("Sync Env Lighting & Fog with Sky##skyls", &sync_l)) {
                sc.sync_lighting = sync_l ? 1 : 0;
                sky_changed = true;
            }
            if (sync_l) {
                ImGui::SameLine(0.0f, 14.0f);
                ImGui::SetNextItemWidth(120.0f);
                sky_changed |= ImGui::SliderFloat("Light Mult##skyli", &sc.light_strength, 0.3f, 1.6f, "%.2fx");
            }

            bool csun = sc.custom_sun != 0;
            if (ImGui::Checkbox("Custom Sun Angle##skycs", &csun)) {
                sc.custom_sun = csun ? 1 : 0;
                sky_changed = true;
            }
            if (csun) {
                ImGui::SameLine(0.0f, 12.0f);
                ImGui::SetNextItemWidth(120.0f);
                sky_changed |= ImGui::SliderFloat("Elev##skye", &sc.sun_elev_deg, -10.0f, 80.0f, "%.0f deg");
                ImGui::SameLine(0.0f, 10.0f);
                ImGui::SetNextItemWidth(120.0f);
                sky_changed |= ImGui::SliderFloat("Azim##skya", &sc.sun_azim_deg, 0.0f, 360.0f, "%.0f deg");
            }

            bool weather = sc.dynamic_weather != 0;
            if (ImGui::Checkbox("Dynamic Weather##skyweather", &weather)) {
                sc.dynamic_weather = weather ? 1 : 0;
                sky_changed = true;
            }
            if (weather) {
                sky_changed |= ImGui::SliderFloat("Weather Cycle (s)##skyperiod", &sc.weather_period, 20.0f, 300.0f, "%.0f");
            }

            bool auto_cl = sc.cloud_coverage < 0.0f;
            if (ImGui::Checkbox("Auto Clouds##skyac", &auto_cl)) {
                sc.cloud_coverage = auto_cl ? -1.0f : 0.48f;
                sky_changed = true;
            }
            if (!auto_cl) {
                ImGui::SameLine(0.0f, 10.0f);
                ImGui::SetNextItemWidth(130.0f);
                sky_changed |= ImGui::SliderFloat("Coverage##skycc", &sc.cloud_coverage, 0.0f, 1.0f, "%.2f");
            }
            ImGui::SameLine(0.0f, 14.0f);
            ImGui::SetNextItemWidth(110.0f);
            sky_changed |= ImGui::SliderFloat("Wind##skyws", &sc.cloud_speed, 0.0f, 3.0f, "%.2fx");

            ImGui::SetNextItemWidth(130.0f);
            sky_changed |= ImGui::SliderFloat("Haze##skyhz", &sc.haze_strength, 0.0f, 1.5f, "%.2f");
            ImGui::SameLine(0.0f, 14.0f);
            ImGui::SetNextItemWidth(130.0f);
            sky_changed |= ImGui::SliderFloat("Map Fog Blend##skyfb", &sc.fog_blend, 0.0f, 1.0f, "%.2f");

            bool auto_st = sc.star_strength < 0.0f;
            if (ImGui::Checkbox("Auto Stars##skyas", &auto_st)) {
                sc.star_strength = auto_st ? -1.0f : 0.85f;
                sky_changed = true;
            }
            if (!auto_st) {
                ImGui::SameLine(0.0f, 10.0f);
                ImGui::SetNextItemWidth(130.0f);
                sky_changed |= ImGui::SliderFloat("Stars##skyst", &sc.star_strength, 0.0f, 1.0f, "%.2f");
            }
        }

        ImGui::SeparatorText("Shadow Map Override (Battle)");
        static const char *const kShadowModes[] = {
            "Vanilla (GameCube CoObj)",
            "Off (Kill Vanilla)",
            "HD Sun Shadow Map (Full Zoid + Weapons + Soft PCF)",
            "CSM (Single Camera, Atlas Preview)"
        };
        ImGui::SetNextItemWidth(340.0f);
        if (ImGui::Combo("Shadow Mode##shmode", &sc.shadow_mode, kShadowModes, IM_ARRAYSIZE(kShadowModes)))
            sky_changed = true;

        if (sc.shadow_mode == PORT_DBG_SHADOW_HD_SUN) {
            bool swp = sc.shadow_weapons != 0;
            if (ImGui::Checkbox("Cast Mounted Weapon Shadows##shwp", &swp)) {
                sc.shadow_weapons = swp ? 1 : 0;
                sky_changed = true;
            }
            ImGui::SameLine(0.0f, 14.0f);
            if (ImGui::SmallButton("Reset Shadow")) {
                sc.shadow_weapons = 1;
                sc.shadow_radius = 46.0f;
                sc.shadow_darkness = 0.58f;
                sc.shadow_softness = 1.75f;
                sky_changed = true;
            }
            ImGui::SetNextItemWidth(130.0f);
            sky_changed |= ImGui::SliderFloat("Radius##shrad", &sc.shadow_radius, 20.0f, 120.0f, "%.0f u");
            ImGui::SameLine(0.0f, 12.0f);
            ImGui::SetNextItemWidth(120.0f);
            sky_changed |= ImGui::SliderFloat("Darkness##shdk", &sc.shadow_darkness, 0.10f, 0.90f, "%.2f");
            ImGui::SameLine(0.0f, 12.0f);
            ImGui::SetNextItemWidth(120.0f);
            sky_changed |= ImGui::SliderFloat("Softness##shsf", &sc.shadow_softness, 0.0f, 4.0f, "%.2f px");
        }

        if (sky_changed)
            port_dbg_menu_set_sky_config(&sc);
    }

    ImGui::SeparatorText("Per-Frame GX / TEV Statistics");
    if (!has_rs) {
        ImGui::TextDisabled("Waiting for first rendered frame...");
        return;
    }
    if (ImGui::BeginTable("RenderStatsTable", 2, ImGuiTableFlags_BordersInnerV | ImGuiTableFlags_RowBg)) {
        ImGui::TableSetupColumn("Metric", ImGuiTableColumnFlags_WidthFixed, 185.0f);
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

        row("Total Batches / Vertices", "%u batches  |  %u vertices (~%u tris)",
            rs.batches, rs.vertices, rs.vertices / 3u);
        row("World (3D) Layer", "%u batches  |  %u vertices",
            rs.world_batches, rs.world_vertices);
        row("2D / UI Layer", "%u batches  |  %u vertices",
            rs.ui2d_batches, rs.ui2d_vertices);
        row("Particles / Effects", "%u particle batches  |  %u effect batches",
            rs.particle_batches, rs.effect_batches);
        row("EFB Copies (frame)", "%u", rs.copies);
        row("Cached Pipelines", "%d / 512", rs.pipelines);
        row("Texture Cache", "%u textures  (%u KB)", rs.tex_count, rs.tex_kb);

        ImGui::EndTable();
    }
}

void draw_paint_tab()
{
    struct Tune { const char *label; float min, max; };
    static const Tune tune[PORT_DBG_PAINT_TUNE_COUNT] = {
        {"Normal strength",0,3}, {"Specular strength",0,2},
        {"Clearcoat (rain)",0,2}, {"Wet reflection",0,1.5f},
        {"Wet darken",0,0.6f}, {"Wet roughness x",0,1},
        {"Bare metal roughness",0,1}, {"Scratch depth",0,2},
        {"Metal reflection",0,2}, {"Bare metal brightness",0.5f,1.5f},
        {"Clearcoat exponent",8,256}, {"Wet preview (0 = real rain)",0,1},
        {"Edge sensitivity",0,3}, {"Chip noise",0,1},
        {"Scratches off edges",0,1}, {"Show edge mask",0,1}
    };
    static const char *const groups[] = {"Surface", "Bare metal / wear", "Rain / wet"};
    static const int group_indices[][6] = {{0,1,7,8,-1,-1}, {6,9,12,13,14,-1},
                                           {2,3,4,5,10,11}};
    static const int group_counts[] = {4,5,6};
    float values[PORT_DBG_PAINT_TUNE_COUNT];
    port_dbg_menu_get_paint_tune(values);
    ImGui::TextDisabled("Zoid paint shader (geom.frag). Live; not saved.");
    for (int group = 0; group < 3; ++group) {
        ImGui::SeparatorText(groups[group]);
        for (int item = 0; item < group_counts[group]; ++item) {
            const int i = group_indices[group][item];
            if (ImGui::SliderFloat(tune[i].label, &values[i], tune[i].min, tune[i].max,
                                   i == 10 ? "%.0f" : "%.2f"))
                port_dbg_menu_set_paint_tune(i, values[i]);
        }
    }
    bool show_edges = values[15] > 0.5f;
    if (ImGui::Checkbox("Show edge mask (white = edge, red = bare metal)", &show_edges))
        port_dbg_menu_set_paint_tune(15, show_edges ? 1.0f : 0.0f);
    if (ImGui::Button("Reset to defaults"))
        port_dbg_menu_reset_paint_tune();
    mask_tuner_debug_draw();
}

#endif /* ENABLE_DEBUG_MENU */
