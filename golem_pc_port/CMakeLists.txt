cmake_minimum_required(VERSION 3.24)
project(BodyHarvestPort LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

get_filename_component(GOLEM_TOOLCHAIN_ROOT "${CMAKE_SOURCE_DIR}/../../toolchain" ABSOLUTE)
set(N64MODERNRUNTIME_DIR "${GOLEM_TOOLCHAIN_ROOT}/n64/n64modernruntime")
set(N64MODERNRUNTIME_BUILD "${N64MODERNRUNTIME_DIR}/build_check")
set(RT64_DIR "${GOLEM_TOOLCHAIN_ROOT}/n64/rt64")
set(RT64_BUILD "${RT64_DIR}/build_check")
set(SDL2_DIR "${GOLEM_TOOLCHAIN_ROOT}/shared/sdl2/x86_64-w64-mingw32")

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/out")

file(GLOB RECOMP_FUNC_SRCS CONFIGURE_DEPENDS
    "${CMAKE_SOURCE_DIR}/recomp/generated/funcs_*.c"
)

add_library(cjson STATIC
    "${CMAKE_SOURCE_DIR}/third_party/cjson/cJSON.c"
)
target_include_directories(cjson PUBLIC
    "${CMAKE_SOURCE_DIR}/third_party/cjson"
)
set_target_properties(cjson PROPERTIES C_STANDARD 99 C_STANDARD_REQUIRED ON)

# Core imgui objects already reside inside rt64.a; compile only the SDL2 + SDLRenderer2 backends here
add_library(imgui STATIC
    "${RT64_DIR}/src/contrib/imgui/backends/imgui_impl_sdl2.cpp"
    "${RT64_DIR}/src/contrib/imgui/backends/imgui_impl_sdlrenderer2.cpp"
)
target_include_directories(imgui PUBLIC
    "${RT64_DIR}/src/contrib/imgui"
    "${RT64_DIR}/src/contrib/imgui/backends"
    "${SDL2_DIR}/include"
    "${SDL2_DIR}/include/SDL2"
)

set(GOLEM_OVERLAY_BUILD_IMGUI OFF CACHE BOOL "" FORCE)
set(GOLEM_OVERLAY_BUILD_PREVIEW OFF CACHE BOOL "" FORCE)
set(GOLEM_IMGUI_DIR "${RT64_DIR}/src/contrib/imgui" CACHE PATH "" FORCE)
set(GOLEM_SDL2_ROOT "${SDL2_DIR}" CACHE PATH "" FORCE)
add_subdirectory("${GOLEM_TOOLCHAIN_ROOT}/bundled/golem-overlay" "${CMAKE_CURRENT_BINARY_DIR}/golem_overlay")

# Keep recomp func files compiled cleanly with N64Recomp flags
set_source_files_properties(${RECOMP_FUNC_SRCS} PROPERTIES
    COMPILE_OPTIONS "-O2;-fno-strict-aliasing;-Wno-unused-variable;-Wno-unused-but-set-variable;-Wno-parentheses;-Wno-shift-count-overflow"
)
set_source_files_properties("${CMAKE_SOURCE_DIR}/recomp/generated/rsp_aspmain.cpp" PROPERTIES
    COMPILE_OPTIONS "-O2;-mssse3;-msse4.1"
)

add_executable(BhPort
    # Host / Port runtime & UI
    "${CMAKE_SOURCE_DIR}/port/main.cpp"
    "${CMAKE_SOURCE_DIR}/port/rt64_context.cpp"
    "${CMAKE_SOURCE_DIR}/port/audio_sdl.cpp"
    "${CMAKE_SOURCE_DIR}/port/input_bridge.cpp"
    "${CMAKE_SOURCE_DIR}/port/menu_mouse.cpp"
    "${CMAKE_SOURCE_DIR}/port/cursor.cpp"
    "${CMAKE_SOURCE_DIR}/port/hotkeys.cpp"
    "${CMAKE_SOURCE_DIR}/port/bh_overlays.cpp"
    "${CMAKE_SOURCE_DIR}/port/bh_modern_camera.cpp"
    "${CMAKE_SOURCE_DIR}/port/bh_libultra_shims.cpp"
    "${CMAKE_SOURCE_DIR}/port/input/controls.c"
    "${CMAKE_SOURCE_DIR}/port/overlay/settings.c"
    "${CMAKE_SOURCE_DIR}/port/overlay/bug_media.c"
    "${CMAKE_SOURCE_DIR}/port/overlay/bug_report.c"
    "${CMAKE_SOURCE_DIR}/port/overlay/overlay.cpp"
    "${CMAKE_SOURCE_DIR}/port/overlay/savestate.cpp"

    # Recompiled RSP & CPU
    "${CMAKE_SOURCE_DIR}/recomp/generated/rsp_aspmain.cpp"
    "${CMAKE_SOURCE_DIR}/recomp/generated/lookup.cpp"
    ${RECOMP_FUNC_SRCS}
)

target_compile_definitions(BhPort PRIVATE
    NOMINMAX
    _CRT_SECURE_NO_WARNINGS
    SDL_MAIN_HANDLED
    HLSL_CPU
    FFX_GCC
    IMGUI_IMPL_VULKAN_NO_PROTOTYPES
    HLSLPP_FEATURE_TRANSFORM
)

target_include_directories(BhPort PRIVATE
    "${CMAKE_SOURCE_DIR}/port/include"
    "${CMAKE_SOURCE_DIR}/port"
    "${CMAKE_SOURCE_DIR}/recomp/generated"
    "${CMAKE_SOURCE_DIR}/third_party/cjson"
    "${RT64_DIR}/src/contrib/imgui"
    "${RT64_DIR}/src/contrib/imgui/backends"
    "${N64MODERNRUNTIME_DIR}/ultramodern/include"
    "${N64MODERNRUNTIME_DIR}/librecomp/include"
    "${N64MODERNRUNTIME_DIR}/N64Recomp/include"
    "${N64MODERNRUNTIME_DIR}/thirdparty"
    "${N64MODERNRUNTIME_DIR}/thirdparty/concurrentqueue"
    "${N64MODERNRUNTIME_DIR}/thirdparty/json"
    "${N64MODERNRUNTIME_DIR}/thirdparty/miniz"
    "${N64MODERNRUNTIME_BUILD}/librecomp/miniz"
    "${RT64_DIR}/src"
    "${RT64_DIR}/src/contrib"
    "${RT64_DIR}/src/contrib/hlslpp/include"
    "${RT64_DIR}/src/contrib/json/single_include"
    "${RT64_DIR}/src/contrib/plume"
    "${RT64_DIR}/src/contrib/nativefiledialog-extended/src/include"
    "${SDL2_DIR}/include"
    "${SDL2_DIR}/include/SDL2"
)

target_link_libraries(BhPort PRIVATE
    cjson
    imgui
    golem_overlay
    "${N64MODERNRUNTIME_BUILD}/librecomp/liblibrecomp.a"
    "${N64MODERNRUNTIME_BUILD}/ultramodern/libultramodern.a"
    "${N64MODERNRUNTIME_BUILD}/librecomp/miniz/libminiz.a"
    "${N64MODERNRUNTIME_BUILD}/librecomp/N64Recomp/libN64Recomp.a"
    "${N64MODERNRUNTIME_BUILD}/librecomp/N64Recomp/libLiveRecomp.a"
    "${N64MODERNRUNTIME_BUILD}/librecomp/N64Recomp/librabbitizer.a"
    "${N64MODERNRUNTIME_BUILD}/librecomp/N64Recomp/libSymbolLists.a"
    "${N64MODERNRUNTIME_BUILD}/librecomp/N64Recomp/lib/fmt/libfmt.a"
    "${RT64_BUILD}/rt64.a"
    "${RT64_BUILD}/src/contrib/plume/libplume.a"
    "${RT64_BUILD}/src/contrib/re-spirv/libre-spirv.a"
    "${RT64_BUILD}/src/contrib/nativefiledialog-extended/src/libnfd.a"
    "${RT64_BUILD}/src/contrib/zstd/build/cmake/lib/libzstd.a"
    "${SDL2_DIR}/lib/libSDL2.dll.a"
    d3d12
    dxgi
    dxguid
    winmm
    setupapi
    version
    imm32
    ole32
    oleaut32
    shell32
    uuid
    advapi32
    user32
    gdi32
    shlwapi
    dbghelp
    ws2_32
    bcrypt
    shcore
    dwmapi
)

target_link_options(BhPort PRIVATE
    -static-libstdc++
    -static-libgcc
    -Wl,-Bstatic
    -lc++
    -lunwind
    -Wl,-Bdynamic
)

add_custom_command(TARGET BhPort POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${SDL2_DIR}/bin/SDL2.dll"
        "${CMAKE_SOURCE_DIR}/out/SDL2.dll"
)

add_executable(test_controls
    "${CMAKE_SOURCE_DIR}/tests/test_controls.c"
    "${CMAKE_SOURCE_DIR}/port/input/controls.c"
    "${CMAKE_SOURCE_DIR}/port/overlay/settings.c"
)
set_target_properties(test_controls PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}"
    C_STANDARD 99
    C_STANDARD_REQUIRED ON
)
target_compile_definitions(test_controls PRIVATE BH_CONTROLS_NO_SDL)
target_include_directories(test_controls PRIVATE "${CMAKE_SOURCE_DIR}/port/include")
target_compile_options(test_controls PRIVATE -Wall -Wextra -Werror)
target_link_libraries(test_controls PRIVATE cjson m)
