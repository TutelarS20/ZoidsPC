#ifdef __ANDROID__
#include "android_touch.h"
#include "../src/port_main_menu.h"
#endif
#include "imgui_screens.h"
#include "imgui_squad.h"
#include "imgui_assault.h"
#include "imgui_online_result.h"
#include "../src/port_online_result.h"
#include <atomic>
#include "imgui_theme.h"
#include "hud_palette.h"
#include "imgui_tweak.h"
#include "imgui_impl_gfx.h"
#ifdef ENABLE_DEBUG_MENU
#include "../../src/debug/debug_menu.h"
#endif
#include "imgui_impl_sdlgpu3_shaders.h"
#include "menu_frag.h"
#include "mission_frag.h"
extern "C" {
int port_menu_scene_active(void);
#include "../src/port.h"
#include "../src/port_debug.h"
#include "../src/port_game.h"
#include "../src/mod/mod_api.h"
}

using namespace imk;
void imgui_setup_additive(ImDrawData *, GfxPipeline *, GfxCmd *, GfxPass *);
static std::atomic<float> map_offsets[2]{};
extern "C" float port_ui_map_offset_dp(int group) {
    return map_offsets[group > 0].load(std::memory_order_relaxed);
}
namespace {
// Keep the screen effect alive while menu snapshots disappear or change hands.
struct MenuOverlay {
    float from = 0, target = 0;
    Uint32 changed = 0;

    float opacity(Uint32 now) const {
        return from + (target - from) * farm_ease(now - changed, 240.f);
    }

    void update(float next, Uint32 now) {
        if (next == target) return;
        from = opacity(now);
        target = next;
        changed = now;
    }
};

bool map_visible(const ImSnapshot<PortFarm> &farm, const ImSnapshot<PortMapInfo> &map, Uint32 now) {
    return farm.value.screen == 4 && fresh(farm.tick, now) && fresh(map.tick, now) && map.value.on;
}

float menu_overlay_target(const ImBattleSnapshots &battle, bool occluded, Uint32 now) {
    // ENTRY replaces the garage text layer, but keeps the FARM screen effect.
    if (port_frame_entry_hud() || fresh(battle.battle_entry.tick, now)) return 1.f;
    if (occluded) return 0.f;
    if (map_visible(battle.farm, battle.mapinfo, now)) return 1.f;
    if (fresh(battle.saveload.tick, now) && battle.saveload.value.on) return .45f;
    if (!fresh(battle.farm.tick, now)) return 0.f;
    switch (battle.farm.value.screen) {
    case 0: case 6: return 1.f;
    case 1: case 2: return .45f;
    default: return 0.f;
    }
}

struct Layer {
    bool initialized = false;
    ImGuiContext *ctx = nullptr;
    ImGuiContext *mid = nullptr; // RGBA disp pipeline; swapchain format may instead be BGRA.
    ImGuiContext *ordered = nullptr;
    ImFont *mid_body = nullptr, *mid_stats = nullptr;
    ImFont *ordered_display = nullptr, *ordered_body = nullptr, *ordered_stats = nullptr;
    GfxDevice *gpu = nullptr;
    GfxPipeline *mid_pipeline = nullptr;
    GfxPipeline *add_mid = nullptr, *add_window = nullptr;
    GfxPass *pass = nullptr;
    GfxCmd *cmd = nullptr;
    ImDrawData *data = nullptr;
    GfxTextureFormat window_format{};
    GfxPipeline *add_current = nullptr;
    GfxPipeline *menu_pipeline[2][2][66]{}; /* target, mission material, blend */
    bool mid_drawn = false;
    LayoutTransform mid_space;
    ImVec2 fallback_pos, fallback_size, fallback_scale;
    ImTitleMenu title{};
    ImTitleFooter footer{};
    ImOptions options{};
    ImOverlayStats overlay{};
    MenuOverlay menu_overlay{};
    ImBattleSnapshots battle{};
    ImGarageFrame garage{};
    SDL_Mutex *mutex = nullptr;
    Uint64 last_frame_ns = 0;
    ImDrawList *background = nullptr;
    ImDrawList *picture = nullptr;
    ImFont *editor_font = nullptr;
} layer;

// RenderDrawData accepts a pipeline override and still binds the draw command's
// atlas texture, sampler and unmodified ImGui projection.
GfxPipeline *create_mid_pipeline(GfxDevice *gpu,GfxTextureFormat format=GFX_TEXTUREFORMAT_R8G8B8A8_UNORM,bool additive=false,int menu=-1,bool mission=false) {
    GfxShaderInfo vs{}, fs{};
    vs.stage = GFX_SHADERSTAGE_VERTEX;
    vs.num_uniform_buffers = 1;
    fs.stage = GFX_SHADERSTAGE_FRAGMENT;
    fs.num_samplers = 1;
    vs.format = fs.format = GFX_SHADERFORMAT_SPIRV;
    vs.entrypoint = fs.entrypoint = "main";
    vs.code = spirv_vertex;
    vs.code_size = sizeof(spirv_vertex);
    fs.code = spirv_fragment;
    fs.code_size = sizeof(spirv_fragment);

    GfxVertexBufferDescription buffer{};
    buffer.pitch = sizeof(ImDrawVert);
    buffer.input_rate = GFX_VERTEXINPUTRATE_VERTEX;
    GfxVertexAttribute attrs[] = {
        {0, 0, GFX_VERTEXELEMENTFORMAT_FLOAT2, offsetof(ImDrawVert, pos)},
        {1, 0, GFX_VERTEXELEMENTFORMAT_FLOAT2, offsetof(ImDrawVert, uv)},
        {2, 0, GFX_VERTEXELEMENTFORMAT_UBYTE4_NORM, offsetof(ImDrawVert, col)},
    };
    GfxColorTargetDescription target{};
    target.format = format;
    auto &blend = target.blend_state;
    blend.enable_blend = blend.enable_color_write_mask = true;
    blend.color_write_mask = GFX_COLORCOMPONENT_R | GFX_COLORCOMPONENT_G | GFX_COLORCOMPONENT_B;
    blend.color_blend_op = blend.alpha_blend_op = GFX_BLENDOP_ADD;
    blend.src_color_blendfactor = GFX_BLENDFACTOR_SRC_ALPHA;
    blend.dst_color_blendfactor = additive?GFX_BLENDFACTOR_ONE:GFX_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
    blend.src_alpha_blendfactor = additive ? GFX_BLENDFACTOR_ONE : GFX_BLENDFACTOR_ZERO;
    blend.dst_alpha_blendfactor = GFX_BLENDFACTOR_ONE;
    if(menu>=0) {
        fs.code=reinterpret_cast<const Uint8 *>(menu_frag);
        fs.code_size=sizeof menu_frag;
        fs.num_uniform_buffers=2;
        if(mission) {
            fs.code=reinterpret_cast<const Uint8 *>(mission_frag);
            fs.code_size=sizeof mission_frag;
            fs.num_samplers=fs.num_uniform_buffers=3;
        }
        blend.enable_blend=menu!=0;
        auto factor=[](int n,bool dst) {
            constexpr GfxBlendFactor f[]={GFX_BLENDFACTOR_ZERO,GFX_BLENDFACTOR_ONE,
                GFX_BLENDFACTOR_DST_COLOR,GFX_BLENDFACTOR_ONE_MINUS_DST_COLOR,
                GFX_BLENDFACTOR_SRC_ALPHA,GFX_BLENDFACTOR_ONE_MINUS_SRC_ALPHA,
                GFX_BLENDFACTOR_DST_ALPHA,GFX_BLENDFACTOR_ONE_MINUS_DST_ALPHA};
            return dst && n==2 ? GFX_BLENDFACTOR_SRC_COLOR :
                   dst && n==3 ? GFX_BLENDFACTOR_ONE_MINUS_SRC_COLOR : f[n];
        };
        if(menu==65) {
            blend.color_blend_op=GFX_BLENDOP_REVERSE_SUBTRACT;
            blend.src_color_blendfactor=blend.dst_color_blendfactor=GFX_BLENDFACTOR_ONE;
        } else if(menu) {
            blend.src_color_blendfactor=factor((menu-1)/8,false);
            blend.dst_color_blendfactor=factor((menu-1)%8,true);
        }
    }

    GfxPipelineInfo info{};
    info.primitive_type = GFX_PRIMITIVETYPE_TRIANGLELIST;
    info.multisample_state.sample_count = GFX_SAMPLECOUNT_1;
    info.vertex_input_state.vertex_buffer_descriptions = &buffer;
    info.vertex_input_state.num_vertex_buffers = 1;
    info.vertex_input_state.vertex_attributes = attrs;
    info.vertex_input_state.num_vertex_attributes = 3;
    info.target_info.color_target_descriptions = &target;
    info.target_info.num_color_targets = 1;
    auto *vertex = gfx_gpu_create_shader(gpu, &vs);
    if (!vertex) return nullptr;
    auto *fragment = gfx_gpu_create_shader(gpu, &fs);
    gfx_pipeline_shaders(&info, vertex, fragment);
    auto *pipeline = fragment ? gfx_gpu_create_pipeline(gpu, &info) : nullptr;
    if (fragment) gfx_gpu_release_shader(gpu, fragment);
    gfx_gpu_release_shader(gpu, vertex);
    return pipeline;
}
}

extern "C" int port_menu_renderer_ready(void) { return layer.initialized; }

ImFont *imgui_picture_body_font() {
    auto *ctx = ImGui::GetCurrentContext();
    return ctx==layer.mid ? layer.mid_body : ctx==layer.ordered ? layer.ordered_body : font_message;
}

ImFont *imgui_current_stats_font() {
    auto *ctx=ImGui::GetCurrentContext();
    return ctx==layer.mid?layer.mid_stats:ctx==layer.ordered?layer.ordered_stats:font_stats;
}

void imgui_picture_material(const ImDrawList *,const ImDrawCmd *cmd) {
    const auto &p=*static_cast<const PortPicture *>(cmd->UserCallbackData);
    bool mid=layer.add_current==layer.add_mid;
    bool mission=p.extra_texture[0]!=nullptr;
    auto &pipeline=layer.menu_pipeline[mid][mission][p.blend_key];
    if(!pipeline) pipeline=create_mid_pipeline(layer.gpu,mid?GFX_TEXTUREFORMAT_R8G8B8A8_UNORM:layer.window_format,false,p.blend_key,mission);
    if(!pipeline) return;
    imgui_setup_additive(layer.data,pipeline,layer.cmd,layer.pass);
    gfx_gpu_push_fragment_uniform(layer.cmd,0,&p.tev,sizeof p.tev);
    unsigned raster[4] = {p.raster[0], p.raster[1], p.raster[2], 0};
    if ((p.group == PIC_DETAIL || std::string_view(p.owner) == "detail") && bl_palette::active())
        raster[2] = 1;
    gfx_gpu_push_fragment_uniform(layer.cmd,1,raster,sizeof raster);
    if(mission) {
        GfxTextureSamplerBinding extra[2];
        for(int i=0;i<2;i++)
            extra[i]={static_cast<GfxTexture *>(p.extra_texture[i]),static_cast<GfxSampler *>(p.extra_sampler[i])};
        gfx_gpu_bind_fragment_samplers(layer.pass,1,extra,2);
        gfx_gpu_push_fragment_uniform(layer.cmd,2,p.mission_uv,sizeof p.mission_uv);
    }
}

void imgui_picture_additive(const ImDrawList *,const ImDrawCmd *) {
    static bool logged = false;
    if (!logged) {
        SDL_Log("ImGui additive: pass=%p pipeline=%p target_format=%d", (void *)layer.pass,
                (void *)layer.add_current, layer.add_current == layer.add_mid ?
                GFX_TEXTUREFORMAT_R8G8B8A8_UNORM : layer.window_format);
        SDL_ClearError();
    }
    imgui_setup_additive(layer.data, layer.add_current, layer.cmd, layer.pass);
    if (!logged && *SDL_GetError()) SDL_Log("ImGui additive setup: %s", SDL_GetError());
    logged = true;
}

bool imgui_layer_init(GfxDevice *gpu, GfxTextureFormat target_format, const std::string &ui_dir) {
    if (layer.initialized) {
        return true;
    }
    if (!gpu) {
        SDL_Log("imgui_layer_init: null GfxDevice");
        return false;
    }

    layer.mutex = SDL_CreateMutex();
    if (!layer.mutex) {
        SDL_Log("imgui_layer_init: SDL_CreateMutex failed: %s", SDL_GetError());
        return false;
    }

    IMGUI_CHECKVERSION();
    layer.ctx = ImGui::CreateContext();
    if (!layer.ctx) {
        SDL_Log("imgui_layer_init: ImGui::CreateContext failed");
        SDL_DestroyMutex(layer.mutex);
        layer.mutex = nullptr;
        return false;
    }
    ImGui::SetCurrentContext(layer.ctx);

    ImGuiIO &io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.LogFilename = nullptr;
    io.ConfigFlags |= ImGuiConfigFlags_NoMouseCursorChange;
    io.MouseDrawCursor = false;
    io.Fonts->Flags |= ImFontAtlasFlags_NoPowerOfTwoHeight;

    // Load Orbitron as primary HUD font (dynamically scalable in ImGui 1.92+)
    const FontFiles fonts(ui_dir);
    font_main = fonts.display(io.Fonts);
    if (!font_main) {
        SDL_Log("imgui_layer_init: failed to load %s", fonts.orbitron.c_str());
        ImGui::DestroyContext(layer.ctx);
        layer.ctx = nullptr;
        SDL_DestroyMutex(layer.mutex);
        layer.mutex = nullptr;
        return false;
    }

    // Merge NotoSans as fallback for extended glyphs
    if (!fonts.display_fallback(io.Fonts)) {
        SDL_Log("imgui_layer_init: warning - failed to load fallback font %s", fonts.noto.c_str());
    } else {
        // Body copy uses WDXL for the supported Latin ranges; Noto supplies missing glyphs.
        font_message = fonts.body(io.Fonts, 36.0f);
    }
    font_stats = fonts.stats(io.Fonts);

    layer.editor_font = io.Fonts->AddFontDefault();
    apply_widget_style();

    ImGui_ImplGfx_InitInfo init_info{};
    init_info.Device = gpu;
    init_info.ColorTargetFormat = target_format;

    if (!ImGui_ImplGfx_Init(&init_info)) {
        SDL_Log("imgui_layer_init: ImGui_ImplGfx_Init failed");
        ImGui::DestroyContext(layer.ctx);
        layer.ctx = nullptr;
        font_main = nullptr;
        font_message = nullptr;
        SDL_DestroyMutex(layer.mutex);
        layer.mutex = nullptr;
        return false;
    }

    layer.last_frame_ns = SDL_GetTicksNS();
    layer.mid = ImGui::CreateContext();
    ImGui::SetCurrentContext(layer.mid);
    ImGui::GetIO().IniFilename = nullptr;
    auto *mid_atlas = ImGui::GetIO().Fonts;
    fonts.display(mid_atlas);
    layer.mid_stats = fonts.stats(mid_atlas);
    layer.mid_body = fonts.body(mid_atlas, 32.0f);
    ImGui::GetIO().LogFilename = nullptr;
    init_info.ColorTargetFormat = GFX_TEXTUREFORMAT_R8G8B8A8_UNORM;
    layer.gpu = gpu;
    layer.window_format = target_format;
    layer.mid_pipeline = create_mid_pipeline(gpu);
    layer.add_mid=create_mid_pipeline(gpu,init_info.ColorTargetFormat,true);
    layer.add_window=create_mid_pipeline(gpu,target_format,true);
    if (!layer.mid_pipeline || !layer.add_mid || !layer.add_window || !ImGui_ImplGfx_Init(&init_info)) {
        SDL_Log("imgui_layer_init: underlay renderer failed: %s", SDL_GetError());
        if (layer.mid_pipeline) gfx_gpu_release_pipeline(gpu, layer.mid_pipeline);
        if(layer.add_mid) gfx_gpu_release_pipeline(gpu,layer.add_mid);
        if(layer.add_window) gfx_gpu_release_pipeline(gpu,layer.add_window);
        ImGui::DestroyContext(layer.mid);
        ImGui::SetCurrentContext(layer.ctx);
        ImGui_ImplGfx_Shutdown();
        ImGui::DestroyContext(layer.ctx);
        SDL_DestroyMutex(layer.mutex);
        layer = {};
        return false;
    }
    layer.ordered=ImGui::CreateContext();
    ImGui::SetCurrentContext(layer.ordered);
    ImGui::GetIO().IniFilename=nullptr;
    ImGui::GetIO().LogFilename=nullptr;
    auto *ordered_atlas = ImGui::GetIO().Fonts;
    layer.ordered_display = fonts.display(ordered_atlas);
    layer.ordered_stats = fonts.stats(ordered_atlas);
    layer.ordered_body = fonts.body(ordered_atlas, 32.0f);
    if (!layer.ordered_display || !ImGui_ImplGfx_Init(&init_info)) {
        ImGui::DestroyContext(layer.ordered);
        layer.ordered=nullptr;
    }
    ImGui::SetCurrentContext(layer.ctx);
    layer.battle = {};
    layer.menu_overlay = {};
    layer.title = {};
    layer.options = {};
    layer.overlay = {};
    reset_title_animation();
    tw::init(ui_dir);
    layer.initialized = true;
    return true;
}

bool imgui_layer_set_target_format(GfxTextureFormat format) {
    if (format == layer.window_format) return true;
    auto *previous = ImGui::GetCurrentContext();
    ImGui::SetCurrentContext(layer.ctx);
    auto *bd = ImGui_ImplGfx_GetBackendData();
    auto *pipeline = ImGui_ImplGfx_CreatePipeline(format);
    auto *additive = create_mid_pipeline(layer.gpu, format, true);
    ImGui::SetCurrentContext(previous);
    if (!pipeline || !additive) {
        gfx_gpu_release_pipeline(layer.gpu, pipeline);
        gfx_gpu_release_pipeline(layer.gpu, additive);
        return false;
    }
    gfx_gpu_release_pipeline(layer.gpu, bd->Pipeline);
    gfx_gpu_release_pipeline(layer.gpu, layer.add_window);
    bd->Pipeline = pipeline;
    bd->InitInfo.ColorTargetFormat = layer.window_format = format;
    layer.add_window = additive;
    // EFB pipelines are still RGBA8; only the swapchain material variants change.
    for (auto &material : layer.menu_pipeline[0])
        for (auto &p : material) {
            gfx_gpu_release_pipeline(layer.gpu, p);
            p = nullptr;
        }
    return true;
}

void imgui_publish_hud(const PortHud &value, Uint32 tick) {
    if (!layer.initialized) return;
    SDL_LockMutex(layer.mutex);
    layer.battle.hud = {value, tick ? tick : 1u};
    SDL_UnlockMutex(layer.mutex);
}

void imgui_publish_threat(int direction, Uint32 tick) {
    if (!layer.initialized) return;
    SDL_LockMutex(layer.mutex);
    layer.battle.threat = {direction, tick ? tick : 1u};
    SDL_UnlockMutex(layer.mutex);
}

void imgui_publish_pause(const PortPause &value, Uint32 tick) {
    if (!layer.initialized) return;
    SDL_LockMutex(layer.mutex);
    layer.battle.pause = {value, tick};
    SDL_UnlockMutex(layer.mutex);
}

void imgui_publish_result(const PortResult &value, Uint32 tick) {
    if (!layer.initialized) return;
    SDL_LockMutex(layer.mutex);
    layer.battle.result = {value, tick ? tick : 1u};
    SDL_UnlockMutex(layer.mutex);
}

ImBattleSnapshots imgui_battle_snapshots() {
    if (!layer.initialized) return {};
    SDL_LockMutex(layer.mutex);
    auto snapshots = layer.battle;
    SDL_UnlockMutex(layer.mutex);
    return snapshots;
}

void imgui_publish_message(const PortMessage &m, Uint32 tick) {
    if (!layer.initialized) return;
    SDL_LockMutex(layer.mutex);
    auto &snapshot = layer.battle.message;
    const Uint32 first = fresh(snapshot.tick, tick) ? snapshot.first_tick : tick;
    snapshot = {m, tick ? tick : 1u, first};
    snapshot.value.text[sizeof m.text - 1] = 0;
    SDL_UnlockMutex(layer.mutex);
}

void imgui_publish_title_footer(Uint32 tick) {
    if (!layer.initialized) return;
    SDL_LockMutex(layer.mutex);
    layer.footer.legal_tick = tick ? tick : 1u;
    SDL_UnlockMutex(layer.mutex);
}

void imgui_publish_title(const ImTitleMenu &m) {
    if (!layer.initialized) return;
    SDL_LockMutex(layer.mutex);
    layer.title = m;
    SDL_UnlockMutex(layer.mutex);
}

void imgui_publish_options(const ImOptions &o) {
    if (!layer.initialized) return;
    SDL_LockMutex(layer.mutex);
    layer.options = o;
    SDL_UnlockMutex(layer.mutex);
}

void imgui_publish_overlay(const ImOverlayStats &s) {
    if (!layer.initialized) return;
    SDL_LockMutex(layer.mutex);
    layer.overlay = s;
    SDL_UnlockMutex(layer.mutex);
}

ImOverlayStats imgui_overlay_snapshot() {
    if (!layer.initialized) return {};
    SDL_LockMutex(layer.mutex);
    auto s = layer.overlay;
    SDL_UnlockMutex(layer.mutex);
    return s;
}

void imgui_publish_battle_entry(const PortBattleEntry &entry, Uint32 tick) {
    if (!layer.initialized) return;
    SDL_LockMutex(layer.mutex);
    auto &snapshot = layer.battle.battle_entry;
    tick = tick ? tick : 1u;
    const Uint32 first_tick = fresh(snapshot.tick, tick) ? snapshot.first_tick : tick;
    snapshot = {entry, tick, first_tick};
    for (auto &name : snapshot.value.name) name[sizeof name - 1] = 0;
    for (auto &name : snapshot.value.list) name[sizeof name - 1] = 0;
    SDL_UnlockMutex(layer.mutex);
}

void imgui_publish_farm(const PortFarm &f, Uint32 tick) {
    if (!layer.initialized) return;
    SDL_LockMutex(layer.mutex);
    auto &snapshot = layer.battle.farm;
    tick = tick ? tick : 1u;
    const bool continuous = fresh(snapshot.tick, tick);
    const auto &previous = snapshot.value;
    PortFarm next = f;
    if (continuous && next.system_open == previous.system_open) {
        next.system_from = previous.system_from;
        next.system_tick = previous.system_tick;
    } else {
        next.system_from = continuous ? farm_system_reveal(previous, tick) : 0.0f;
        next.system_tick = tick;
    }
    if (continuous && next.title_on == previous.title_on) {
        next.plate_tick = previous.plate_tick;
        next.plate_from = previous.plate_from;
    } else {
        next.plate_tick = tick;
        next.plate_from = continuous ? farm_plate_reveal(previous, tick) : 0.0f;
    }
    if (continuous && next.title == previous.title) {
        next.title_tick = previous.title_tick;
        next.previous_title = previous.previous_title;
    } else {
        next.title_tick = tick;
        next.previous_title = continuous && farm_plate_reveal(previous, tick) > 0.0f
            ? previous.title : next.title;
    }
    for (int i = 0; i < 6; ++i) {
        const bool same = continuous && next.guide[i] == previous.guide[i];
        next.guide_tick[i] = same ? previous.guide_tick[i] : tick;
        next.previous_guide[i] = same ? previous.previous_guide[i]
                                    : continuous ? previous.guide[i] : next.guide[i];
    }
    snapshot = {next, tick, continuous ? snapshot.first_tick : tick};
    for (auto &name : snapshot.value.name) name[sizeof name - 1] = 0;
    SDL_UnlockMutex(layer.mutex);
}

void imgui_publish_mapinfo(const PortMapInfo &m, Uint32 tick) {
    if (!layer.initialized) return;
    SDL_LockMutex(layer.mutex);
    layer.battle.mapinfo = {m, tick ? tick : 1u};
    SDL_UnlockMutex(layer.mutex);
}

void imgui_publish_vs_menu(const PortVsMenu &m, Uint32 tick) {
    if (!layer.initialized) return;
    SDL_LockMutex(layer.mutex);
    layer.battle.vs_menu = {m, tick ? tick : 1u};
    auto &v = layer.battle.vs_menu.value;
    for (auto &side : v.side) {
        side.pilot_name[sizeof side.pilot_name - 1] = 0;
        side.zoid_name[sizeof side.zoid_name - 1] = 0;
        for (auto &row : side.list.row) row.name[sizeof row.name - 1] = 0;
    }
    v.stage_name[sizeof v.stage_name - 1] = 0;
    v.stage_description[sizeof v.stage_description - 1] = 0;
    SDL_UnlockMutex(layer.mutex);
}

void imgui_publish_saveload(const PortSaveLoad &s, Uint32 tick) {
    if (!layer.initialized) return;
    SDL_LockMutex(layer.mutex);
    layer.battle.saveload = {s, tick ? tick : 1u};
    SDL_UnlockMutex(layer.mutex);
}

void imgui_publish_text(const ImGarageFrame &frame) {
    if (!layer.initialized) return;
    SDL_LockMutex(layer.mutex);
    layer.garage = frame;
    SDL_UnlockMutex(layer.mutex);
}

ImGarageFrame imgui_text_snapshot() {
    if (!layer.initialized) return {};
    SDL_LockMutex(layer.mutex);
    auto frame = layer.garage;
    SDL_UnlockMutex(layer.mutex);
    return frame;
}

static void submit(ImDrawData *draw_data, GfxCmd *cmd, GfxTexture *target,
                   GfxPipeline *pipeline = nullptr);

// Both passes share the frame's projection and font atlas, but only upload
// their own geometry. The renderer cycles its vertex and index buffers.
static void submit_partition(bool background, GfxCmd *cmd, GfxTexture *target) {
    ImDrawData *frame = ImGui::GetDrawData();
    ImDrawData part;
    part.DisplayPos = frame->DisplayPos;
    part.DisplaySize = frame->DisplaySize;
    part.FramebufferScale = frame->FramebufferScale;
    part.Textures = frame->Textures;
    // Game and picking outlines share the foreground list. Place the editor's
    // normal windows (including colour popups) above it in the overlay pass.
    if (!background && layer.picture)
        for (auto *list : frame->CmdLists)
            if (list == layer.picture) part.AddDrawList(list);
    for (auto *list : frame->CmdLists)
        if (list != layer.picture && (list == layer.background) == background) part.AddDrawList(list);
    submit(&part, cmd, target);
}

static LayoutTransform disp_layout(unsigned w, unsigned visible_h) {
    // Only the first 480 of the EFB's 528 lines are presented.
    LayoutTransform disp;
    disp.scale = visible_h / 1080.f;
    disp.x0 = (w - 1440.f * disp.scale) * .5f;
    disp.edge_shift = disp.x0 / disp.scale;
    return disp;
}

extern "C" int port_ordered_text_ready(void) { return layer.ordered!=nullptr; }

extern "C" void port_ui_ordered_text(GfxCmd *cmd, GfxTexture *target,
                                      unsigned w, unsigned h, unsigned visible,
                                      const PortTextRect *runs, unsigned count) {
    if (!layer.ordered) return;
    auto *previous=ImGui::GetCurrentContext();
    ImGui::SetCurrentContext(layer.ordered);
    auto &io=ImGui::GetIO();
    io.DisplaySize={float(w),float(h)};
    io.DeltaTime=1.f/60.f;
    ImGui_ImplGfx_NewFrame();
    ImGui::NewFrame();
    auto *dl=ImGui::GetBackgroundDrawList();
    auto base=disp_layout(w,visible);
    for (unsigned i=0;i<count;++i) {
        auto lt=base;
        lt.x0+=runs[i].anchor*lt.edge_shift*lt.scale;
        draw_rect_text(dl,lt,runs[i],layer.ordered_display,layer.ordered_body);
    }
    hud_palette_apply(dl, port_config_hud_palette());
    ImGui::Render();
    submit(ImGui::GetDrawData(),cmd,target,layer.mid_pipeline);
    ImGui::SetCurrentContext(previous);
}

static void build_mid(unsigned dw, unsigned dh, unsigned visible_h, const LayoutTransform &panel,
                      const LayoutTransform &basis,
                      const ImSnapshot<PortFarm> &snapshot, const ImSnapshot<PortMapInfo> &mapinfo,
                      const ImSnapshot<PortVsMenu> &vs,
                       Uint32 now, float dt, bool occluded, bool capture=false) {
    layer.mid_space = disp_layout(dw, visible_h);
    static bool logged_mapinfo = false;
    const bool active = !occluded && map_visible(snapshot, mapinfo, now);
    if (active && !logged_mapinfo) {
        auto window = ImGui::GetIO().DisplaySize;
        port_log("mapinfo: o1=(%.2f,%.2f) dp, panel=(%.2f,%.2f) scale=%.5f, disp=%ux%u visible=%u, window=%.0fx%.0f\n",
                 mapinfo.value.o1[0], mapinfo.value.o1[1], basis.x0, basis.y0,
                 basis.scale, dw, dh, visible_h, window.x, window.y);
    }
    logged_mapinfo = active;
    ImGui::SetCurrentContext(layer.mid);
    auto &io = ImGui::GetIO();
    io.DisplaySize = {float(dw),float(dh)};
    io.DeltaTime = dt;
    ImGui_ImplGfx_NewFrame();
    ImGui::NewFrame();
    auto *mid = ImGui::GetBackgroundDrawList();
    mid->PushClipRect({0,0},{float(dw),float(visible_h)});
    tw::space(basis);
    draw_pictures(mid,basis,PIC_BACKGROUND,occluded);
    if (!occluded) {
        if (fresh(vs.tick,now) && vs.value.screen != PORT_VS_MENU_NONE && !port_dbg_int("native_text")) {
            auto columns = tw::root("vs_menu",basis);
            draw_vs_menu(mid,columns,vs,now);
            draw_pictures(mid,columns,PIC_UNDERLAY,false,&basis);
        } else {
            // Composite the grid before FARM's black help strip, name plates and portrait.
            if (!capture && !active && fresh(snapshot.tick, now) && snapshot.value.screen == 0)
                as_overlay(mid, basis, now, layer.menu_overlay.opacity(now), true);
            draw_farm_panels(mid,panel,snapshot,now);
            draw_pictures(mid,panel,PIC_UNDERLAY,false,&basis);
        }
        tw::space(basis);
        if (active) {
            const auto map = tw::root("mapinfo",basis);
            // Map graphics belong below the native labels in the mid pass.
            as_overlay(mid, map, now, capture ? 1.f : layer.menu_overlay.opacity(now));
            draw_mapinfo(mid,map,mapinfo,now);
        }
    }
    if (capture) {
        if (!draw_game_terminal(mid,basis) && !draw_entry_hud(mid,basis))
            draw_pictures(mid,tw::root(nullptr,basis),PIC_OVERLAY);
        draw_detail_hud(mid,basis);
    }
    hud_palette_apply(mid, port_config_hud_palette());
    mid->PopClipRect();
    ImGui::Render();
    ImGui::SetCurrentContext(layer.ctx);
}

// Capture the requested slot without advancing the window editor or consuming its input.
void imgui_layer_build_capture(unsigned dw, unsigned dh, unsigned visible_h) {
    if (!layer.initialized || !dw || !dh || !visible_h) return;
    SDL_LockMutex(layer.mutex);
    auto snapshot = layer.battle.farm;
    auto mapinfo = layer.battle.mapinfo;
    auto vs = layer.battle.vs_menu;
    SDL_UnlockMutex(layer.mutex);
    auto tweaks = tw::lock_store();
    auto disp = disp_layout(dw,visible_h);
    tw::frame(disp);
    build_mid(dw,dh,visible_h,tw::root("farm",disp),disp,
              snapshot,mapinfo,vs,(Uint32)SDL_GetTicks(),1.f/60,false,true);
}

void imgui_layer_build(unsigned w, unsigned h, int ox, int oy, int pw, int ph,
                       unsigned dw, unsigned dh, unsigned visible_h) {
    if (!layer.initialized || w == 0 || h == 0) {
        return;
    }

    ImGui::SetCurrentContext(layer.ctx);
    ImGuiIO &io = ImGui::GetIO();
    layer.mid_drawn = false;
    io.DisplaySize = ImVec2(static_cast<float>(w), static_cast<float>(h));
    io.DisplayFramebufferScale = ImVec2(1.0f, 1.0f);

    Uint64 now_ns = SDL_GetTicksNS();
    float dt = (layer.last_frame_ns > 0 && now_ns > layer.last_frame_ns)
                   ? static_cast<float>(now_ns - layer.last_frame_ns) * 1e-9f
                   : (1.0f / 60.0f);
    layer.last_frame_ns = now_ns;
    io.DeltaTime = std::clamp(dt, 1e-5f, 0.25f);

    SDL_LockMutex(layer.mutex);
    auto battle = layer.battle;
    auto title = layer.title;
    auto footer = layer.footer;
    auto options = layer.options;
    auto overlay = layer.overlay;
    auto garage = layer.garage;
    SDL_UnlockMutex(layer.mutex);
    Uint32 now = static_cast<Uint32>(SDL_GetTicks());
    const bool native_text=!PORT_IS_VS3 && port_dbg_int("native_text");

    auto tweaks=tw::lock_store();
    ImGui_ImplGfx_NewFrame();
    tw::replay();
    menu_ui_replay();
#ifdef __ANDROID__
    const bool hud_active = PORT_IS_VS3 ? port_frame_native_hud()
        : fresh(battle.hud.tick, now) && !battle.hud.value.paused;
    const bool playing = port_frame_is_battle() && hud_active && !fresh(battle.pause.tick, now) &&
        !fresh(battle.result.tick, now) && !port_frame_is_loading() &&
        port_battle_loading_state() == PORT_LOAD_HIDDEN && !port_menu_scene_active();
    android_touch_replay(playing, port_menu_scene_active() || port_farm_config_active(),
                         fresh(title.press_tick, now), tw::editing() || android_paint_active(),
                         fresh(battle.farm.tick,now) && battle.farm.value.screen==PORT_FARM_HIDDEN,
                         port_frame_detail_hud()!=nullptr);
#endif
#ifdef ENABLE_DEBUG_MENU
    if (!tw::editing()) debug_menu_replay();
#endif
    ImGui::NewFrame();
    tw::sync_input();
#ifdef ENABLE_DEBUG_MENU
    if (!tw::editing()) debug_menu_sync_input();
#endif
    layer.background = ImGui::GetBackgroundDrawList();
    layer.picture = tw::editing() ? ImGui::GetForegroundDrawList() : nullptr;

    LayoutTransform lt;
    if (pw > 0 && ph > 0 && dw && dh && visible_h && valid_text_size(32.f * ph / 1080.f)) {
        lt.scale = static_cast<float>(ph) / 1080.0f;
        lt.x0 = static_cast<float>(ox) + (static_cast<float>(pw) - 1440.0f * lt.scale) * 0.5f;
        lt.y0 = static_cast<float>(oy);
        lt.edge_shift = std::max(0.0f, (static_cast<float>(pw) / lt.scale - 1440.0f) * 0.5f);

        tw::frame(lt);
        for (int group : {-1, 1})
            map_offsets[group > 0].store(lt.edge_shift * tw::map_anchor(group), std::memory_order_relaxed);
        ImDrawList *dl = ImGui::GetForegroundDrawList();
        ImVec2 clip_min(static_cast<float>(ox), static_cast<float>(oy));
        ImVec2 clip_max(static_cast<float>(ox + pw), static_cast<float>(oy + ph));
        dl->PushClipRect(clip_min, clip_max, true);

        ImGui::PushFont(font_main, 32.0f * lt.scale);
        layer.background->PushClipRect(clip_min, clip_max, true);
        auto farm = tw::root("farm",lt);
        auto disp = disp_layout(dw,visible_h);
        auto panel = disp;
        float ratio = disp.scale / lt.scale;
        panel.scale = farm.scale * ratio;
        panel.x0 += (farm.x0 - lt.x0) * ratio;
        panel.y0 += (farm.y0 - lt.y0) * ratio;
        disp.edge_shift = lt.edge_shift;
        panel.edge_shift = disp.edge_shift;
        float sx = float(pw)/dw, sy = float(ph)/visible_h;
        layer.fallback_scale = {sx,sy};
        layer.fallback_pos = {-ox/sx,-oy/sy};
        layer.fallback_size = {w/sx,h/sy};

        if (port_menu_scene_active())
            layer.menu_overlay.update(0.f, now);
        else if (port_frame_is_battle())
            layer.menu_overlay = {};
        else
            layer.menu_overlay.update(menu_overlay_target(battle, garage.occluded, now), now);
        const float opacity = layer.menu_overlay.opacity(now);
        const bool farm_grid = !garage.occluded && fresh(battle.farm.tick, now) && battle.farm.value.screen == 0;
        if (!farm_grid && opacity > 0.f && (garage.occluded || !map_visible(battle.farm, battle.mapinfo, now)))
            as_overlay(layer.background, lt, now, opacity);
        if (!garage.occluded) {
            draw_farm(layer.background, farm, battle.farm, now);
            draw_online_farm(layer.background, farm, battle.farm, now);
        }
        tw::space(disp);
        build_mid(dw,dh,visible_h,panel,disp,battle.farm,battle.mapinfo,battle.vs_menu,now,io.DeltaTime,garage.occluded);
        tw::space(lt);
        draw_saveload(layer.background, tw::root("saveload",lt), battle.saveload, now);
        layer.background->PopClipRect();
        const auto online_result = port_online_result_view();
        const bool online_pause = fresh(battle.pause.tick, now) && battle.pause.value.online;
        if (online_pause || online_result.visible) battle.hud.value.timer = -1;
        if (online_pause) battle.hud.value.paused = 1;
        if (native_text && online_pause) draw_pause(dl, tw::root("pause",lt), battle.pause, now);
        // CONFIG supplies its own neutral grays. Keep the amber HUD tint off its vertices.
        int config_begin = 0, config_end = 0;
        if (!native_text) {
            if (port_menu_scene_active()) {
                config_begin = dl->VtxBuffer.Size;
                if (draw_main_menu(dl, tw::root("title",lt), now))
                    config_end = dl->VtxBuffer.Size;
            } else {
                draw_hud(dl, tw::root("hud",lt), battle.hud, now);
                draw_title(dl, tw::root("title",lt), title, now);
            }
        }
        if (!port_menu_scene_active())
            draw_threat(dl, lt, battle.threat, now);
        draw_footer(dl, tw::root("footer",lt), footer, now);
        draw_battle_entry(dl, tw::root("battle_entry",lt), battle.battle_entry, now);
        auto text = tw::root(nullptr,lt);
        const auto *slots = fresh(battle.saveload.tick,now) && battle.saveload.value.on
                           ? &battle.saveload.value : nullptr;
        const int farm_begin = dl->VtxBuffer.Size;
        const bool farm_config = draw_farm_config(dl,lt,now);
        if (farm_config) {
            config_begin = farm_begin;
            config_end = dl->VtxBuffer.Size;
        }
        const bool terminal = farm_config || draw_game_terminal(dl,lt);
        if (!terminal && !draw_entry_hud(dl,lt)) {
            draw_pictures(dl,text,PIC_OVERLAY,garage.occluded,nullptr,slots);
            if (!garage.occluded)
                draw_text(dl,text,garage,now,slots);
        }
        if (!terminal && !garage.occluded)
            draw_farm_slot(dl, lt, battle.farm, now);
        draw_detail_hud(dl,lt);
        if (!online_result.visible) draw_squad_hud(dl,lt);
        if (!native_text) {
            if (!online_result.visible)
                draw_result(dl, tw::root("result",lt), battle.result, now);
            draw_pause(dl, tw::root("pause",lt), battle.pause, now);
            if (!terminal)
                draw_message(dl, tw::root("message",lt), battle.message, now);
            draw_options(dl, lt, options, now);
        }
#ifdef __ANDROID__
        if (!terminal && !garage.occluded && !fresh(battle.message.tick,now)) {
            const auto &f=battle.farm.value;
            bool map=map_visible(battle.farm,battle.mapinfo,now);
            bool garage_menu=fresh(battle.farm.tick,now) &&
                ((f.screen==1 && !f.paint_shop_entry) || f.screen==4 || f.title==PORT_TITLE_GALLERY || f.overlay);
            bool vs=fresh(battle.vs_menu.tick,now) && battle.vs_menu.value.screen!=PORT_VS_MENU_NONE;
            if (map || garage_menu || vs) android_touch_navigation(map);
        }
#endif
        // Composite once above the menu bars. The same opacity fades out
        // when entering the workshop and is cleared on battle frames.
        if (opacity > 0.f)
            as_scan_lines(dl,lt,-lt.edge_shift,0,1440+2*lt.edge_shift,1080,
                          opacity*.13f,4,IM_COL32_BLACK);
        const int preset = port_config_hud_palette();
        hud_palette_apply(layer.background, preset);
        hud_palette_apply(dl, preset, config_begin, config_end);
        // Draw after the HUD palette transform to preserve the actual paint RGB.
        const auto &paint = battle.farm.value;
        if (!terminal && !garage.occluded && fresh(battle.farm.tick, now) &&
            paint.screen == 1 && paint.palette_label[0]) {
            const float x = 74.f - lt.edge_shift, y = 627.f;
            dl->AddRectFilled(lt.to_px(x,y), lt.to_px(x+392,y+92), IM_COL32(6,18,30,218));
            dl->AddText(ImGui::GetFont(), lt.len_px(26.f), lt.to_px(x+12,y+7),
                        IM_COL32_WHITE, paint.palette_label);
            for (int i=0; i<8; ++i) {
                const auto *c = paint.palette_rgb[i];
                float left = x+12+i*46;
                dl->AddRectFilled(lt.to_px(left,y+42), lt.to_px(left+42,y+80),
                                  IM_COL32(c[0],c[1],c[2],255));
                dl->AddRect(lt.to_px(left,y+42), lt.to_px(left+42,y+80), IM_COL32(255,255,255,96));
            }
        }
        const auto loading = port_battle_loading_state();
        if (loading != PORT_LOAD_HIDDEN || port_frame_is_loading())
            as_battle_loading(dl, lt, now, loading == PORT_LOAD_HIDDEN ? PORT_LOAD_SOLO : loading, preset);
        // BP uses the original result archive colors, independent of HUD themes.
        if (online_result.visible) draw_online_result(dl, lt, online_result);
        {
            char notice[128];
            if (port_mod_save_notice_active(now, notice, (int)sizeof notice)) {
                ImFont *body = font_message ? font_message : font_main;
                dl->AddRectFilled(lt.to_px(720 - 360, 28), lt.to_px(720 + 360, 74),
                                  IM_COL32(18, 12, 4, 224), lt.len_px(6.0f));
                dl->AddRect(lt.to_px(720 - 360, 28), lt.to_px(720 + 360, 74),
                            IM_COL32(255, 173, 16, 255), lt.len_px(6.0f), 0,
                            std::max(1.0f, lt.len_px(2.0f)));
                draw_box_text_outlined(dl, body, 26.0f, notice, lt,
                                       720 - 350, 28, 700, 46, AlignH::Center,
                                       IM_COL32(255, 224, 130, 255),
                                       IM_COL32(10, 10, 10, 255), 2.0f);
            }
        }
        draw_overlay(dl, lt, overlay);
#ifdef ENABLE_DEBUG_MENU
        debug_menu_draw_overlay(dl, lt.x0, lt.y0, lt.scale);
#endif
        ImGui::PopFont();

        dl->PopClipRect();
    } else tw::frame(lt);
    farm_icon_publish();
    ImGui::PushFont(layer.editor_font,16);
    const auto &farm = battle.farm.value;
    draw_paint_shop(!garage.occluded && fresh(battle.farm.tick, now) &&
                    farm.paint_shop_entry && !farm.system_open && !tw::editing(),
                    ImVec2(float(ox), float(oy)), ImVec2(float(pw), float(ph)));
    tw::editor();
#ifdef ENABLE_DEBUG_MENU
    debug_menu_draw();
#endif
    ImGui::PopFont();
    tweaks.unlock();

    // Foreground is after native game 2D, title UI, and debug/editor windows.
    float scene_alpha = port_scene_fade_alpha();
    if (scene_alpha > 0)
        ImGui::GetForegroundDrawList()->AddRectFilled(
            ImVec2(0, 0), io.DisplaySize,
            IM_COL32(0, 0, 0, (int)(scene_alpha * 255.f + .5f)));
#ifdef __ANDROID__
    android_touch_draw();
#endif
    ImGui::Render();
}

void imgui_layer_mid(GfxCmd *cmd, const PortUiTarget &target) {
    if (!layer.initialized) return;
    ImGui::SetCurrentContext(layer.mid);
    auto *data = ImGui::GetDrawData();
    float scale = target.visible_height / 1080.f;
    if (data && scale > 0 && layer.mid_space.scale > 0) {
        // Vertices already include the disp-space 4:3 origin and visible-line scale.
        // Map that origin to the target's, leaving vertices and clip rects in disp space.
        float ratio = scale / layer.mid_space.scale;
        float xoff = float(target.x) + (float(target.picture_width) - 1440.f * scale) * .5f;
        data->DisplayPos = ImVec2(layer.mid_space.x0 - xoff / ratio,
                                  layer.mid_space.y0 - float(target.y) / ratio);
        data->DisplaySize = ImVec2(target.width / ratio, target.height / ratio);
        data->FramebufferScale = ImVec2(ratio, ratio);
        submit(data, cmd, target.texture, layer.mid_pipeline);
    }
    ImGui::SetCurrentContext(layer.ctx);
    layer.mid_drawn = true;
}

void imgui_layer_background(GfxCmd *cmd, GfxTexture *target) {
    if (!layer.initialized || !layer.background) return;
    if (!layer.mid_drawn) {
        // Project the disp-space list into the window's picture rectangle.
        ImGui::SetCurrentContext(layer.mid);
        auto *data = ImGui::GetDrawData();
        ImGui::SetCurrentContext(layer.ctx); // target uses the swapchain pipeline
        if (data) {
            data->DisplayPos = layer.fallback_pos;
            data->DisplaySize = layer.fallback_size;
            data->FramebufferScale = layer.fallback_scale;
            submit(data,cmd,target);
        }
    }
    if (layer.background->IdxBuffer.Size) submit_partition(true, cmd, target);
}

void imgui_layer_render_overlay(GfxCmd *cmd, GfxTexture *target) {
    if (!layer.initialized || !layer.background) return;
    if (layer.picture || layer.background->IdxBuffer.Size) submit_partition(false, cmd, target);
    else submit(ImGui::GetDrawData(), cmd, target);
    layer.background = nullptr;
}

static void submit(ImDrawData *draw_data, GfxCmd *cmd, GfxTexture *target,
                   GfxPipeline *pipeline) {
    if (draw_data && !draw_data->CmdLists.empty()) {
        ImGui_ImplGfx_PrepareDrawData(draw_data, cmd);

        GfxColorTarget color_target{};
        gfx_color_target_texture(&color_target, target);
        color_target.load_op = GFX_LOADOP_LOAD;
        color_target.store_op = GFX_STOREOP_STORE;

        GfxPass *pass = gfx_gpu_begin_render(cmd, &color_target, 1, nullptr);
        if (pass) {
            layer.pass=pass; layer.add_current=pipeline==layer.mid_pipeline?layer.add_mid:layer.add_window;
            layer.cmd = cmd;
            layer.data = draw_data;
            ImGui_ImplGfx_RenderDrawData(draw_data, cmd, pass, pipeline);
            layer.pass=nullptr;
            layer.cmd = nullptr;
            layer.data = nullptr;
            layer.add_current = nullptr;
            gfx_gpu_end_render(pass);
        } else SDL_Log("ImGui render pass failed: %s", SDL_GetError());
    }
}

void imgui_layer_shutdown() {
    if (!layer.initialized) {
        return;
    }

    tw::close();
#ifdef ENABLE_DEBUG_MENU
    debug_menu_shutdown();
#endif
    if (layer.ordered) {
        ImGui::SetCurrentContext(layer.ordered);
        ImGui_ImplGfx_Shutdown();
        ImGui::DestroyContext(layer.ordered);
    }
    for(auto &target:layer.menu_pipeline) for(auto &material:target) for(auto pipeline:material)
        if(pipeline) gfx_gpu_release_pipeline(layer.gpu,pipeline);
    gfx_gpu_release_pipeline(layer.gpu, layer.mid_pipeline);
    gfx_gpu_release_pipeline(layer.gpu,layer.add_mid);
    gfx_gpu_release_pipeline(layer.gpu,layer.add_window);
    ImGui::SetCurrentContext(layer.mid);
    ImGui_ImplGfx_Shutdown();
    ImGui::DestroyContext(layer.mid);
    ImGui::SetCurrentContext(layer.ctx);
    farm_icon_shutdown();
    ImGui_ImplGfx_Shutdown();
    ImGui::DestroyContext(layer.ctx);

    if (layer.mutex) {
        SDL_DestroyMutex(layer.mutex);
        layer.mutex = nullptr;
    }

        font_main = font_message = font_stats = nullptr;
    layer = {};
}
