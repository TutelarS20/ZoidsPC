# Native 64-bit build of Zoids: Battle Legends.
# Based on the Zoids VS. II decompilation by Jumar Macato: https://github.com/jmacato/ZoidsVSTwo
#
# Configure (Windows, llvm-mingw):
#   cmake -S port -B build-pc -G Ninja -DCMAKE_C_COMPILER=x86_64-w64-mingw32-clang
#         -DCMAKE_CXX_COMPILER=x86_64-w64-mingw32-clang++ -DCMAKE_BUILD_TYPE=Debug
#   cmake --build build-pc
#
# Three parts:
#   zoids_game  game code (src/ minus sdk/runtime/thp) + the HAL sysdolphin library (HSD),
#               compiled with the decomp's own headers (-nostdinc) and include/pc_compat.h
#   port        the port layer (port/src): replaces the Dolphin SDK (OS, VI, GX, PAD, DVD,
#               CARD, AI, ...) and the MSL runtime, compiled against the host C library
#   zoids_bl    the executable
cmake_minimum_required(VERSION 3.24)
project(zoids_bl C CXX)

set(REPO "${CMAKE_CURRENT_SOURCE_DIR}/..")
cmake_path(NORMAL_PATH REPO)
set(ZOIDS_DEPS_DIR "${REPO}/../deps" CACHE PATH "Root of the PC build dependencies")

option(ENABLE_DEBUG_MENU "Enable the Dear ImGui debug menu" OFF)
option(ENABLE_ENHANCED_SKY "Build procedural sky and cloud rendering without the debug menu" ON)

# ---- game + HSD -------------------------------------------------------------------------
file(GLOB_RECURSE GAME_SRC CONFIGURE_DEPENDS "${REPO}/src/*.c" "${REPO}/src/*.cpp")
list(FILTER GAME_SRC EXCLUDE REGEX "/src/(sdk|runtime|debug)/")
# the THP decoder's IDCT and Huffman decoding are paired-single asm: port/game/thp_decompress.c
list(FILTER GAME_SRC EXCLUDE REGEX "/src/thp/thp_decompress\.c$")

# HSD (sysdolphin) directories under src/sdk: portable C, kept as is
set(HSD_DIRS
    animation archive audio bytecode camera class constraint controller debug display_object
    fog hash id initialize joint light list material math memory object particle performance
    polygon random render_state shadow texture texture_expression util video world
    musyx)
set(HSD_SRC "")
foreach(d IN LISTS HSD_DIRS)
    file(GLOB_RECURSE s CONFIGURE_DEPENDS "${REPO}/src/sdk/${d}/*.c" "${REPO}/src/sdk/${d}/*.cpp")
    list(APPEND HSD_SRC ${s})
endforeach()
# paired-single matrix code (PowerPC asm): replaced by port/game/mtx.c
list(FILTER HSD_SRC EXCLUDE REGEX "_ps\\.c$")
# Metrowerks asm functions: HSD_ByteCodeEval (anim bytecode interpreter, to be rewritten in C
# in port/src) and HSD_SaveContext (debug register dump, not needed)
list(FILTER HSD_SRC EXCLUDE REGEX "/(HSD_ByteCodeEval|HSD_SaveContext)\\.c$")

# port/game: code compiled like the game (its headers), e.g. data the decomp leaves out
file(GLOB PORT_GAME_SRC CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/game/*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/game/*.cpp")
add_library(zoids_game OBJECT ${GAME_SRC} ${HSD_SRC} ${PORT_GAME_SRC})
target_include_directories(zoids_game PRIVATE "${REPO}/include")
# game symbols that clash with the host C library get a prefix (found with llvm-nm against the
# mingw libraries; "free" is the game's own heap free in src/file/free.c)
target_compile_definitions(zoids_game PRIVATE main=zoids_main free=zoids_free)
target_compile_definitions(zoids_game PRIVATE PORT_GAME_API=1)
if(ENABLE_DEBUG_MENU)
    target_compile_definitions(zoids_game PRIVATE ENABLE_DEBUG_MENU=1)
endif()
if(ENABLE_ENHANCED_SKY)
    target_compile_definitions(zoids_game PRIVATE ENABLE_ENHANCED_SKY=1)
endif()
target_compile_options(zoids_game PRIVATE
    -nostdinc -include "${REPO}/include/pc_compat.h"
    -fsigned-char -fno-strict-aliasing -fwrapv -fno-delete-null-pointer-checks
    -ffreestanding -fno-builtin -fno-common -w
    -Wno-error=implicit-function-declaration -Wno-error=implicit-int -Wno-error=int-conversion
    -Wno-error=incompatible-pointer-types -Wno-error=incompatible-function-pointer-types
    -Wno-error=return-type
    $<$<COMPILE_LANGUAGE:C>:-std=gnu11>
    $<$<COMPILE_LANGUAGE:CXX>:-std=gnu++14 -fno-exceptions -fno-rtti -Wno-register -Wno-c++11-narrowing
    # functions declared non-void that fall off the end: Metrowerks returned whatever was in
    # r3; clang would trap there (ud2)
    -fno-strict-return>)

# ---- port layer -------------------------------------------------------------------------
file(GLOB PORT_SRC CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.c")
list(APPEND PORT_SRC
    "${CMAKE_CURRENT_SOURCE_DIR}/src/mod/port_game_cmd.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/mod/mod_loader.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/mod/mod_api.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/mod/mod_lua.c")
file(GLOB LUA54_SRC CONFIGURE_DEPENDS "${ZOIDS_DEPS_DIR}/lua-5.4.7/src/*.c")
list(FILTER LUA54_SRC EXCLUDE REGEX "/(lua|luac)\\.c$")
add_library(lua54 STATIC ${LUA54_SRC})
target_include_directories(lua54 PUBLIC "${ZOIDS_DEPS_DIR}/lua-5.4.7/src")
target_compile_options(lua54 PRIVATE -std=gnu99 -w)
list(APPEND PORT_SRC "${CMAKE_CURRENT_SOURCE_DIR}/src/gfx_tl_ref.c")
list(APPEND PORT_SRC "${CMAKE_CURRENT_SOURCE_DIR}/src/gfx_gpu_sdl.c" "${CMAKE_CURRENT_SOURCE_DIR}/src/gfx_gpu.c")
list(REMOVE_DUPLICATES PORT_SRC)
add_library(port OBJECT ${PORT_SRC})
target_sources(port PRIVATE src/portrait_bc7.cpp third_party/bc7enc/bc7enc.cpp)
target_include_directories(port PRIVATE third_party/bc7enc)
set_source_files_properties(third_party/bc7enc/bc7enc.cpp PROPERTIES COMPILE_OPTIONS "-w")
target_include_directories(port PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_include_directories(port PRIVATE "${ZOIDS_DEPS_DIR}/lua-5.4.7/src")
if(ENABLE_DEBUG_MENU)
    target_compile_definitions(port PRIVATE ENABLE_DEBUG_MENU=1)
endif()
if(ENABLE_ENHANCED_SKY)
    target_compile_definitions(port PRIVATE ENABLE_ENHANCED_SKY=1)
endif()

# SDL3 (window, GPU, input). Windows: the mingw development package from
# https://github.com/libsdl-org/SDL/releases (SDL3-devel-<version>-mingw.zip), unpacked next to
# the repository by default, or anywhere with -DZOIDS_SDL3_DIR=<package>/x86_64-w64-mingw32
if(ANDROID)
    set(ZOIDS_SDL3_DIR "${ZOIDS_DEPS_DIR}/sdl-android-arm64" CACHE PATH "SDL3 install prefix")
else()
    set(ZOIDS_SDL3_DIR "${ZOIDS_DEPS_DIR}/SDL3-3.4.20/x86_64-w64-mingw32" CACHE PATH "SDL3 install prefix")
endif()
list(APPEND CMAKE_PREFIX_PATH "${ZOIDS_SDL3_DIR}")
find_package(SDL3 CONFIG REQUIRED)
target_link_libraries(port PRIVATE SDL3::SDL3)

# Native Vulkan dependencies are loaded at runtime by volk, not linked to vulkan-1.
set(ZOIDS_VULKAN_HEADERS "${ZOIDS_DEPS_DIR}/Vulkan-Headers-vulkan-sdk-1.4.363.0/include" CACHE PATH "Vulkan headers include directory")
set(ZOIDS_VOLK_SRC "${ZOIDS_DEPS_DIR}/volk-vulkan-sdk-1.4.363.0" CACHE PATH "volk source tree")
set(ZOIDS_VMA_SRC "${ZOIDS_DEPS_DIR}/VulkanMemoryAllocator-3.5.0/include" CACHE PATH "Vulkan Memory Allocator include directory")
target_sources(port PRIVATE "${ZOIDS_VOLK_SRC}/volk.c" src/vk/vk_mem.cpp src/vk/vk_core.c src/vk/vk.c src/vk/vk_graph.c src/vk/vk_resource.c src/vk/vk_pipeline.c
    src/vk/vk_swapchain.c src/vk/vk_frame.c src/vk/vk_fsr.c src/vk/vk_upscale.c src/vk/vk_dlss.cpp)
target_include_directories(port SYSTEM PRIVATE "${ZOIDS_VULKAN_HEADERS}" "${ZOIDS_VOLK_SRC}" "${ZOIDS_VMA_SRC}"
    "$<$<PLATFORM_ID:Windows>:${CMAKE_CURRENT_SOURCE_DIR}/third_party/streamline/include>")
target_compile_definitions(port PRIVATE VK_NO_PROTOTYPES $<$<PLATFORM_ID:Windows>:VK_USE_PLATFORM_WIN32_KHR>)

# shaders: GLSL compiled to SPIR-V at build time by glslang (Khronos release binaries,
# https://github.com/KhronosGroup/glslang/releases), embedded as C arrays (port/shaders/*.h)
find_program(ZOIDS_GLSLANG glslang HINTS "${ZOIDS_DEPS_DIR}/glslang-16.6.0/bin" REQUIRED)
set(SHADER_OUT "${CMAKE_CURRENT_BINARY_DIR}/shaders")
file(MAKE_DIRECTORY "${SHADER_OUT}")
set(SHADER_HEADERS)
if(ENABLE_DEBUG_MENU)
    set(SHADER_DEFS -DENABLE_DEBUG_MENU=1)
else()
    set(SHADER_DEFS)
endif()
foreach(stage vert frag)
    file(GLOB stage_src CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/shaders/*.${stage}")
    if(NOT ENABLE_DEBUG_MENU AND NOT ENABLE_ENHANCED_SKY)
        list(FILTER stage_src EXCLUDE REGEX "/shaders/sky(_bake|_cached|_cache_resolve|_glare_probe)?\\.(vert|frag)$")
    endif()
    foreach(src ${stage_src})
        get_filename_component(name "${src}" NAME_WE)
        set(out "${SHADER_OUT}/${name}_${stage}.h")
        set(shader_deps "${src}")
        if(stage STREQUAL "frag" AND
           (name STREQUAL "sky" OR name STREQUAL "sky_bake" OR name STREQUAL "sky_glare_probe"))
            list(APPEND shader_deps
                "${CMAKE_CURRENT_SOURCE_DIR}/shaders/sky_impl.glsl"
                "${CMAKE_CURRENT_SOURCE_DIR}/shaders/sky_cache_map.glsl"
                "${CMAKE_CURRENT_SOURCE_DIR}/shaders/sky_stars.glsl"
                "${CMAKE_CURRENT_SOURCE_DIR}/shaders/sky_tonemap.glsl"
                "${CMAKE_CURRENT_SOURCE_DIR}/shaders/sky_zi.glsl")
        elseif(stage STREQUAL "frag" AND name STREQUAL "sky_cached")
            list(APPEND shader_deps
                "${CMAKE_CURRENT_SOURCE_DIR}/shaders/sky_cache_map.glsl"
                "${CMAKE_CURRENT_SOURCE_DIR}/shaders/sky_stars.glsl"
                "${CMAKE_CURRENT_SOURCE_DIR}/shaders/sky_tonemap.glsl"
                "${CMAKE_CURRENT_SOURCE_DIR}/shaders/sky_zi.glsl")
        elseif(stage STREQUAL "frag" AND
               (name STREQUAL "sky_cache_resolve" OR name STREQUAL "solar_glare" OR
                name STREQUAL "sun_shafts"))
            list(APPEND shader_deps
                "${CMAKE_CURRENT_SOURCE_DIR}/shaders/sky_cache_map.glsl")
        endif()
        if(stage STREQUAL "frag" AND
           (name STREQUAL "post" OR name STREQUAL "gtao" OR name STREQUAL "ssgi" OR
            name STREQUAL "fog_temporal"))
            list(APPEND shader_deps "${CMAKE_CURRENT_SOURCE_DIR}/shaders/post_depth.glsl")
        endif()
        if(stage STREQUAL "frag" AND name STREQUAL "post")
            list(APPEND shader_deps "${CMAKE_CURRENT_SOURCE_DIR}/shaders/blast.glsl")
        endif()
        add_custom_command(OUTPUT "${out}" DEPENDS ${shader_deps}
            COMMAND "${ZOIDS_GLSLANG}" -V --quiet ${SHADER_DEFS} --vn ${name}_${stage} -o "${out}" "${src}"
            COMMENT "glslang ${name}.${stage}")
        list(APPEND SHADER_HEADERS "${out}")
    endforeach()
endforeach()
set(menu_frag "${SHADER_OUT}/menu_frag.h")
add_custom_command(OUTPUT "${menu_frag}" DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/shaders/geom.frag"
    COMMAND "${ZOIDS_GLSLANG}" -V --quiet -DIMGUI_MENU=1 --vn menu_frag -o "${menu_frag}"
            "${CMAKE_CURRENT_SOURCE_DIR}/shaders/geom.frag")
set(mission_frag "${SHADER_OUT}/mission_frag.h")
add_custom_command(OUTPUT "${mission_frag}" DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/shaders/geom.frag"
    COMMAND "${ZOIDS_GLSLANG}" -V --quiet -DIMGUI_MENU=3 --vn mission_frag -o "${mission_frag}"
            "${CMAKE_CURRENT_SOURCE_DIR}/shaders/geom.frag")
set(paint_frag "${SHADER_OUT}/paint_frag.h")
add_custom_command(OUTPUT "${paint_frag}" DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/shaders/geom.frag"
    COMMAND "${ZOIDS_GLSLANG}" -V --quiet ${SHADER_DEFS} -DZOID_PAINT=1 --vn paint_frag -o "${paint_frag}"
            "${CMAKE_CURRENT_SOURCE_DIR}/shaders/geom.frag")
add_custom_target(zoids_shaders DEPENDS ${SHADER_HEADERS} "${menu_frag}" "${mission_frag}" "${paint_frag}")
add_dependencies(port zoids_shaders)
target_include_directories(port PRIVATE "${SHADER_OUT}")
target_compile_options(port PRIVATE $<$<COMPILE_LANGUAGE:C>:-std=gnu11> $<$<COMPILE_LANGUAGE:CXX>:-std=c++17> -Wall -Wno-unused-parameter)

# ---- interface (Dear ImGui) -------------------------------------------------------------
# Dear ImGui 1.93.0 (MIT) compiled from source in deps/imgui-1.93.0; no external font
# library is required (stb_truetype is bundled). The fonts and assets in port/assets/ui are
# copied next to the executable (ui/).
set(ZOIDS_IMGUI_SRC "${ZOIDS_DEPS_DIR}/imgui-1.93.0" CACHE PATH "Dear ImGui source tree")
set(ZOIDS_LUNASVG_SRC "${ZOIDS_DEPS_DIR}/lunasvg-3.5.0" CACHE PATH "lunasvg source tree")
set(BUILD_SHARED_LIBS OFF)
set(LUNASVG_BUILD_EXAMPLES OFF CACHE BOOL "Disable lunasvg examples" FORCE)
add_subdirectory("${ZOIDS_LUNASVG_SRC}" "${CMAKE_CURRENT_BINARY_DIR}/lunasvg")
set(IMGUI_CORE_SRC
    "${ZOIDS_IMGUI_SRC}/imgui.cpp"
    "${ZOIDS_IMGUI_SRC}/imgui_draw.cpp"
    "${ZOIDS_IMGUI_SRC}/imgui_tables.cpp"
    "${ZOIDS_IMGUI_SRC}/imgui_widgets.cpp")
set(UI_SRC
    ui/ui.cpp
    ui/imgui_kit.cpp ui/imgui_layer.cpp ui/imgui_tweak.cpp ui/imgui_tweak.h ui/imgui_editor_input.cpp
    ui/imgui_pictures.cpp ui/hud_palette.cpp ui/imgui_sdlgpu.cpp ui/imgui_impl_gfx.cpp
     ui/imgui_hud.cpp ui/imgui_hud_svg.cpp ui/imgui_title.cpp ui/imgui_main_menu.cpp ui/imgui_squad.cpp ui/imgui_pause.cpp ui/imgui_result.cpp
    ui/imgui_message.cpp ui/imgui_footer.cpp ui/imgui_options.cpp ui/imgui_overlay.cpp
      ui/imgui_menu_hud.cpp ui/imgui_battle_entry.cpp ui/imgui_farm_entry.cpp ui/imgui_vs.cpp ui/imgui_farm.cpp ui/imgui_online_farm.cpp ui/imgui_online_result.cpp ui/imgui_zoids_tally.cpp ui/imgui_mapinfo.cpp ui/imgui_saveload.cpp ui/imgui_assault.cpp ui/imgui_text.cpp ui/mask_tuner.cpp)
if(ENABLE_DEBUG_MENU)
    list(APPEND UI_SRC ui/debug_menu.cpp ui/debug_menu_tabs.cpp ui/debug_menu_render.cpp
        ui/debug_menu_audio.cpp ui/debug_menu_loadout.cpp)
endif()
add_library(port_ui OBJECT ${UI_SRC} ${IMGUI_CORE_SRC})
target_include_directories(port_ui PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
    "${ZOIDS_IMGUI_SRC}" "${ZOIDS_IMGUI_SRC}/backends")
if(NOT ANDROID AND NOT CMAKE_BUILD_TYPE STREQUAL "Release")
    target_compile_definitions(port_ui PRIVATE ZOIDS_UI_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets/ui/")
endif()
target_compile_definitions(port_ui PRIVATE IMGUI_DISABLE_DEMO_WINDOWS IMGUI_DISABLE_DEBUG_TOOLS)
if(ENABLE_DEBUG_MENU)
    target_compile_definitions(port_ui PRIVATE ENABLE_DEBUG_MENU=1)
endif()
if(ENABLE_ENHANCED_SKY)
    target_compile_definitions(port_ui PRIVATE ENABLE_ENHANCED_SKY=1)
endif()
target_compile_options(port_ui PRIVATE -std=c++17 -Wall -Wno-unused-parameter)
target_link_libraries(port_ui PRIVATE SDL3::SDL3)
target_link_libraries(port_ui PRIVATE lunasvg::lunasvg)
add_dependencies(port_ui zoids_shaders)
target_include_directories(port_ui PRIVATE "${SHADER_OUT}")

# ---- executable -------------------------------------------------------------------------
set(ZOIDS_OBJECTS $<TARGET_OBJECTS:zoids_game> $<TARGET_OBJECTS:port> $<TARGET_OBJECTS:port_ui>)
if(ANDROID)
    if(ZOIDS_ALLOW_UNDEFINED)
        message(FATAL_ERROR "Android requires strict linkage")
    endif()
    add_library(zoids_import SHARED extract/extract_main.c extract/gcm_unpack.c
        extract/raw_convert.c extract/hsd_convert.c)
    set_target_properties(zoids_import PROPERTIES C_VISIBILITY_PRESET hidden)
    target_compile_options(zoids_import PRIVATE -Wall -Wno-unused-parameter)
    target_sources(port_ui PRIVATE ui/android_touch.cpp)
    add_library(zoids_bl SHARED ${ZOIDS_OBJECTS})
    set_target_properties(zoids_bl PROPERTIES OUTPUT_NAME main LINKER_LANGUAGE CXX)
    set_target_properties(zoids_game port port_ui lua54 PROPERTIES
        C_VISIBILITY_PRESET hidden CXX_VISIBILITY_PRESET hidden VISIBILITY_INLINES_HIDDEN YES)
    set(exports "${CMAKE_CURRENT_SOURCE_DIR}/android.map")
    target_link_options(zoids_bl PRIVATE -Wl,-z,defs "-Wl,--version-script=${exports}")
    set_property(TARGET zoids_bl APPEND PROPERTY LINK_DEPENDS "${exports}")
    target_link_libraries(zoids_bl PRIVATE SDL3::SDL3 lunasvg::lunasvg lua54 log android)
    return()
endif()
add_executable(zoids_bl ${ZOIDS_OBJECTS})
set_target_properties(zoids_bl PROPERTIES LINKER_LANGUAGE CXX)
# no C++ runtime DLLs next to the game
target_link_options(zoids_bl PRIVATE -static-libstdc++ -static-libgcc)
# on every build: keep <exe>/ui strictly in sync with port/assets/ui
add_custom_target(zoids_ui_assets ALL
    COMMAND ${CMAKE_COMMAND} -E remove_directory "$<TARGET_FILE_DIR:zoids_bl>/ui"
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/assets/ui" "$<TARGET_FILE_DIR:zoids_bl>/ui")
add_dependencies(zoids_bl zoids_ui_assets)
# Keep the default title-scene pose beside the executable, like UI assets.
add_custom_target(zoids_scene_assets ALL
    COMMAND ${CMAKE_COMMAND} -E remove_directory "$<TARGET_FILE_DIR:zoids_bl>/scene"
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/assets/scene" "$<TARGET_FILE_DIR:zoids_bl>/scene")
add_dependencies(zoids_bl zoids_scene_assets)
# keep going on undefined symbols only when generating stubs (see port/tools/gen_stubs.py)
option(ZOIDS_ALLOW_UNDEFINED "link with unresolved symbols reported, not fatal" OFF)
if(ZOIDS_ALLOW_UNDEFINED)
    target_link_options(zoids_bl PRIVATE -Wl,--unresolved-symbols=ignore-all)
endif()
target_link_options(zoids_bl PRIVATE -Wl,--error-limit=0)
target_link_libraries(zoids_bl PRIVATE SDL3::SDL3 lunasvg::lunasvg lua54)
if(WIN32)
    # SDL3.dll next to both executables.
    add_custom_target(zoids_sdl_runtime
        COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:zoids_bl>"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "$<TARGET_FILE:SDL3::SDL3>" "$<TARGET_FILE_DIR:zoids_bl>")
    add_dependencies(zoids_bl zoids_sdl_runtime)
    set(ZOIDS_STREAMLINE_RUNTIME_DIR "${REPO}/build-rel" CACHE PATH
        "Directory containing signed Streamline 2.14.16 runtime DLLs")
    set(_zoids_streamline_dlls sl.interposer.dll sl.common.dll sl.dlss.dll nvngx_dlss.dll)
    foreach(_dll IN LISTS _zoids_streamline_dlls)
        if(EXISTS "${ZOIDS_STREAMLINE_RUNTIME_DIR}/${_dll}" AND
           NOT "${ZOIDS_STREAMLINE_RUNTIME_DIR}" STREQUAL "${CMAKE_BINARY_DIR}")
            add_custom_command(TARGET zoids_bl POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy_if_different
                    "${ZOIDS_STREAMLINE_RUNTIME_DIR}/${_dll}" "$<TARGET_FILE_DIR:zoids_bl>/${_dll}"
                VERBATIM)
        endif()
    endforeach()
    target_link_libraries(zoids_bl PRIVATE winmm ws2_32 gdi32 user32 advapi32 ole32 uuid wintrust crypt32)
    # fixed image base: watchdog addresses can be symbolized directly
    target_link_options(zoids_bl PRIVATE -Wl,--disable-dynamicbase)
endif()

# ---- standalone launcher (SDL_Renderer; only the optional hardware check loads Vulkan) ----
if(WIN32)
    add_executable(zoids_launcher WIN32 launcher/main.cpp launcher/workshop.cpp launcher/setup.cpp launcher/install.cpp launcher/system_check.cpp
        src/localization.c
        launcher/dolphin_tool.cpp launcher/settings.cpp launcher/game_run.cpp launcher/bug_report.cpp
        launcher/report_zip.cpp launcher/updater.cpp launcher/vs3_import.cpp deps/vcdiff/vcdiff.c
        src/config_file.c ${IMGUI_CORE_SRC} "${ZOIDS_VOLK_SRC}/volk.c"
        "${ZOIDS_IMGUI_SRC}/backends/imgui_impl_sdl3.cpp"
        "${ZOIDS_IMGUI_SRC}/backends/imgui_impl_sdlrenderer3.cpp"
        "${ZOIDS_IMGUI_SRC}/misc/cpp/imgui_stdlib.cpp")
    target_include_directories(zoids_launcher PRIVATE src ui deps/vcdiff
        "${ZOIDS_IMGUI_SRC}" "${ZOIDS_IMGUI_SRC}/backends")
    target_include_directories(zoids_launcher SYSTEM PRIVATE "${ZOIDS_VULKAN_HEADERS}" "${ZOIDS_VOLK_SRC}")
    target_compile_definitions(zoids_launcher PRIVATE IMGUI_DISABLE_DEMO_WINDOWS IMGUI_DISABLE_DEBUG_TOOLS VK_NO_PROTOTYPES)
    target_compile_definitions(zoids_launcher PRIVATE ZOIDS_WORKSHOP_I18N ZOIDS_LAUNCHER_VERSION="0.1.23-alpha")
    if(ENABLE_DEBUG_MENU)
        target_compile_definitions(zoids_launcher PRIVATE ZOIDS_LAUNCHER_DEBUG_MENU=1)
    endif()
    target_compile_options(zoids_launcher PRIVATE
        $<$<COMPILE_LANGUAGE:C>:-std=gnu11> $<$<COMPILE_LANGUAGE:CXX>:-std=c++17> -Wall)
    target_link_options(zoids_launcher PRIVATE -static-libstdc++ -static-libgcc)
    target_link_libraries(zoids_launcher PRIVATE SDL3::SDL3 winhttp bcrypt shell32 ole32 uuid advapi32)
    add_dependencies(zoids_launcher zoids_ui_assets zoids_sdl_runtime)
endif()

# ---- data extractor -----------------------------------------------------------------------
# converts the user's disc files into the port's data directory (HSD archives to the 64-bit
# little-endian layout). Plain host C: the struct layouts come from port/extract/hsd_schema.inc,
# generated from the HSD headers by port/tools/gen_hsd_schema.py and checked against them by
# port/game/hsd_schema_check.c in the game build.
file(GLOB EXTRACT_SRC CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/extract/*.c")
add_executable(zoids_extract ${EXTRACT_SRC})
target_compile_options(zoids_extract PRIVATE -std=gnu11 -Wall -Wno-unused-parameter -O2)
if(WIN32)
    target_link_options(zoids_extract PRIVATE -municode)
    find_program(ZOIDS_CSC csc.exe PATHS "$ENV{SystemRoot}/Microsoft.NET/Framework64/v4.0.30319" REQUIRED)
    set(UPDATE_EXE "${CMAKE_CURRENT_BINARY_DIR}/zoids_update.exe")
    file(TO_NATIVE_PATH "${UPDATE_EXE}" UPDATE_OUT)
    add_custom_command(OUTPUT "${UPDATE_EXE}"
        COMMAND "${ZOIDS_CSC}" /nologo /target:winexe /optimize+ /platform:x64
            /reference:System.IO.Compression.dll,System.IO.Compression.FileSystem.dll,System.Web.Extensions.dll
            "/out:${UPDATE_OUT}" Update.cs
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/launcher"
        DEPENDS launcher/Update.cs VERBATIM)
    add_custom_target(zoids_updater DEPENDS "${UPDATE_EXE}")
    add_dependencies(zoids_launcher zoids_extract zoids_updater)
    install(FILES "${UPDATE_EXE}" DESTINATION . COMPONENT Alpha)

    # Package only the files needed for a fresh install. The launcher extracts
    # game data from the player's disc after the package has been unzipped.
    install(TARGETS zoids_bl zoids_launcher zoids_extract RUNTIME DESTINATION . COMPONENT Alpha)
    install(FILES "$<TARGET_FILE:SDL3::SDL3>" DESTINATION . COMPONENT Alpha)
    install(DIRECTORY assets/ui assets/scene DESTINATION . COMPONENT Alpha)
    install(FILES "${REPO}/LICENSE.upstream-mit" package/LEEME.txt "${REPO}/LICENSE"
        "${REPO}/NOTICE" "${REPO}/CREDITS.md" DESTINATION . COMPONENT Alpha)
    install(FILES third_party/streamline/LICENSE.txt DESTINATION licenses RENAME Streamline-LICENSE.txt COMPONENT Alpha)
    install(FILES deps/vcdiff/LICENSE-vcdiff.txt DESTINATION licenses COMPONENT Alpha)
    install(FILES assets/font_western-LICENSE.txt DESTINATION licenses COMPONENT Alpha)
    install(FILES third_party/bc7enc/LICENSE DESTINATION licenses RENAME bc7enc-LICENSE COMPONENT Alpha)
    install(FILES third_party/fidelityfx/LICENSE.txt DESTINATION licenses RENAME FidelityFX-LICENSE.txt COMPONENT Alpha)
    install(FILES third_party/xess/LICENSE.txt DESTINATION licenses RENAME XeSS-LICENSE.txt COMPONENT Alpha)
    install(FILES "${ZOIDS_DEPS_DIR}/SDL3-3.4.20/LICENSE.txt" DESTINATION licenses RENAME SDL3-LICENSE.txt COMPONENT Alpha)
    install(FILES "${ZOIDS_IMGUI_SRC}/LICENSE.txt" DESTINATION licenses RENAME ImGui-LICENSE.txt COMPONENT Alpha)
    install(FILES "${ZOIDS_LUNASVG_SRC}/LICENSE" DESTINATION licenses RENAME LunaSVG-LICENSE COMPONENT Alpha)
    install(FILES "${ZOIDS_LUNASVG_SRC}/plutovg/LICENSE" DESTINATION licenses RENAME PlutoVG-LICENSE COMPONENT Alpha)
    install(FILES "${ZOIDS_DEPS_DIR}/lua-5.4.7/doc/readme.html" DESTINATION licenses RENAME Lua-readme.html COMPONENT Alpha)
    install(FILES "${ZOIDS_VOLK_SRC}/LICENSE.md" DESTINATION licenses RENAME Volk-LICENSE.md COMPONENT Alpha)
    install(FILES "${ZOIDS_VMA_SRC}/../LICENSE.txt" DESTINATION licenses RENAME VMA-LICENSE.txt COMPONENT Alpha)
    install(DIRECTORY "${ZOIDS_VULKAN_HEADERS}/../LICENSES/" DESTINATION licenses/Vulkan-Headers COMPONENT Alpha)
endif()

# ---- tests --------------------------------------------------------------------------------

add_executable(zoids_battle_spec_test tests/zoids_battle_spec_test.c
    src/zoids_battle_spec.c src/net_zoids_config.c src/net_zoids_endrule.c)
target_include_directories(zoids_battle_spec_test PRIVATE "${REPO}/include")
target_compile_options(zoids_battle_spec_test PRIVATE -std=gnu11 -UNDEBUG)

add_executable(zoids_squad_stock_test tests/zoids_squad_stock_test.c src/net_squad_stock.c src/net_squad_campaign.c)
target_compile_options(zoids_squad_stock_test PRIVATE -std=gnu11 -UNDEBUG)

add_executable(zoids_shots_test tests/zoids_shots_test.cpp)
target_compile_options(zoids_shots_test PRIVATE -UNDEBUG)

add_executable(zoids_party_test tests/zoids_party_test.c src/net_menu_session.c src/net_udp.c)
target_link_libraries(zoids_party_test PRIVATE SDL3::SDL3 $<$<PLATFORM_ID:Windows>:ws2_32>)
target_compile_options(zoids_party_test PRIVATE -std=gnu11 -UNDEBUG)

add_executable(zoids_pause_test tests/zoids_pause_test.c)
target_compile_options(zoids_pause_test PRIVATE -UNDEBUG)

add_executable(zoids_preview_labels_test tests/zoids_preview_labels_test.cpp game/battle_preview_labels.cpp)
target_compile_options(zoids_preview_labels_test PRIVATE -UNDEBUG)
if(MINGW)
    target_link_options(zoids_preview_labels_test PRIVATE -static-libstdc++ -static-libgcc)
endif()

add_executable(zoids_tally_test tests/zoids_tally_test.cpp game/net_zoids_tally.cpp)
target_include_directories(zoids_tally_test PRIVATE "${REPO}/include" include)
target_compile_options(zoids_tally_test PRIVATE -UNDEBUG)

add_executable(zoids_pilots_test tests/zoids_pilots_test.c src/net_zoids_pilots.c)
target_include_directories(zoids_pilots_test PRIVATE "${REPO}/include" include)
target_compile_options(zoids_pilots_test PRIVATE -std=gnu11 -UNDEBUG)

add_executable(zoids_battle_progress_test tests/zoids_battle_progress_test.c
    src/net_zoids_bp.c src/net_zoids_progress.c src/net_zoids_result.c)
target_include_directories(zoids_battle_progress_test PRIVATE "${REPO}/include" include)
target_compile_options(zoids_battle_progress_test PRIVATE -std=gnu11 -UNDEBUG)

add_executable(zoids_battle_loadout_test tests/zoids_battle_loadout_test.cpp
    "${REPO}/src/ui/ttl_battle_loadout.cpp")
target_include_directories(zoids_battle_loadout_test PRIVATE "${REPO}/include")
target_compile_options(zoids_battle_loadout_test PRIVATE -UNDEBUG)
# GX texture decoder: synthetic textures for every format, XXH64 vectors and, given a
# directory dumped by the game (ZOIDS_TEX_DUMP=<dir>), every real texture it used:
#   build-pc\zoids_textest.exe [<dump dir>]
add_executable(zoids_textest "${CMAKE_CURRENT_SOURCE_DIR}/tests/textest.c" "${CMAKE_CURRENT_SOURCE_DIR}/src/gx_texdecode.c")
target_include_directories(zoids_textest PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_options(zoids_textest PRIVATE -std=gnu11 -Wall -Wno-unused-parameter -O2)

# Ground queries against synthetic wall and floor data (no disc required).
add_executable(zoids_stage_surface_test tests/stage_surface_test.c)
target_compile_options(zoids_stage_surface_test PRIVATE -std=gnu11 -O2 -UNDEBUG)

add_executable(zoids_collision_test
    tests/collision_test.c
    ../src/collision/ground_segment.c
    ../src/collision/sColGetPolyY.c
    ../src/collision/sColPosAndY.c
    ../src/collision/sColPosPolygonON.c
    ../src/collision/sColPt00.c
    ../src/collision/sColPt01.c
    ../src/collision/sColPtAll.c
    ../src/collision/sColPtJobj.c
    ../src/collision/sColRealPt.c
    ../src/collision/sColRealPt01.c
    ../src/collision/sLineSurface.c
    ../src/collision/sLineSurface00.c
    ../src/math/sLineRotYX.c
    ../src/math/sLiner.c
    ../src/math/sRotVecYX.c
    ../src/math/sRotX.c
    ../src/math/sRotY.c)
target_include_directories(zoids_collision_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../include")
target_compile_definitions(zoids_collision_test PRIVATE ZOIDS_PORT64)
target_compile_options(zoids_collision_test PRIVATE -std=gnu11 -fno-strict-aliasing -O2 -UNDEBUG)

# DTK stream decoder check: decodes a voice/*.adp file to WAV and prints its levels
#   build-pc\zoids_dtk2wav.exe <in.adp> [out.wav]
add_executable(zoids_dtk2wav "${CMAKE_CURRENT_SOURCE_DIR}/tests/dtk2wav.c" "${CMAKE_CURRENT_SOURCE_DIR}/src/dtk.c")
target_include_directories(zoids_dtk2wav PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_options(zoids_dtk2wav PRIVATE -std=gnu11 -Wall -O2)

enable_testing()
add_executable(zoids_simulation_test tests/zoids_simulation_test.cpp game/net_remote_pad_timeout.cpp)
target_compile_options(zoids_simulation_test PRIVATE -UNDEBUG)
foreach(test IN ITEMS battle_spec squad_stock shots party pause preview_labels tally pilots
                      battle_progress battle_loadout stage_surface collision simulation)
    add_test(NAME zoids_${test} COMMAND zoids_${test}_test)
endforeach()
