cmake_minimum_required(VERSION 3.24)

# The root project is C++ alone, and SDL is C.
enable_language(C)
include(FetchContent)

set(SDL_STATIC ON)
# SDL_SYSTEM_ICONV is off so SDL converts text itself, as a toolchain's iconv.h can name a library nothing links; in
# SDL 3.4.18, the Linux preset's SDL, this also skips the HAVE_SA_SIGACTION and HAVE_ST_MTIM checks, which the viewer
# does not reach.
foreach(sdl_option IN ITEMS SDL_SHARED SDL_TEST_LIBRARY SDL_TESTS SDL_EXAMPLES SDL_INSTALL SDL_AUDIO SDL_CAMERA
        SDL_GPU SDL_HAPTIC SDL_HIDAPI SDL_JOYSTICK SDL_POWER SDL_SENSOR SDL_SYSTEM_ICONV)
    set(${sdl_option} OFF)
endforeach()

set(downloads "${CMAKE_SOURCE_DIR}/build/downloads")
# Scripts/lint_tidy.py reads the two source directories that FetchContent names after these.
FetchContent_Declare(sdl3
    URL https://github.com/libsdl-org/SDL/releases/download/release-3.4.22/SDL3-3.4.22.tar.gz
    URL_HASH SHA256=60311d7eb782ba4db8dcf29c01c25e04071973a464a31dd96016dcdbe3ec9427
    DOWNLOAD_DIR "${downloads}")
FetchContent_Declare(imgui
    URL https://github.com/ocornut/imgui/archive/refs/tags/v1.93.1.tar.gz
    URL_HASH SHA256=ab054563b427b32d3096a1bd975813d355aaabecfeb537f13cfda9d1dedfe2af
    DOWNLOAD_NAME imgui-1.93.1.tar.gz
    DOWNLOAD_DIR "${downloads}")
FetchContent_MakeAvailable(sdl3 imgui)

# FetchContent's SYSTEM argument needs CMake 3.25; the property is what it sets. SDL3-static takes its public include
# directories from SDL3_Headers.
get_target_property(sdl_include_directories SDL3_Headers INTERFACE_INCLUDE_DIRECTORIES)
if(NOT sdl_include_directories)
    message(FATAL_ERROR "SDL3_Headers names no include directory to mark as a system one")
endif()
set_property(TARGET SDL3_Headers APPEND PROPERTY INTERFACE_SYSTEM_INCLUDE_DIRECTORIES ${sdl_include_directories})

# Dear ImGui is built with exceptions and RTTI off, and none of the repository's warnings or mode header. MSVC's
# defaults for the two leave the flags only here, after SDL is added, so SDL keeps its own.
skeleton_solver_read_build_mode(off imgui_mode_options imgui_mode_definitions)

add_library(skeleton_solver_imgui STATIC
    "${imgui_SOURCE_DIR}/imgui.cpp"
    "${imgui_SOURCE_DIR}/imgui_draw.cpp"
    "${imgui_SOURCE_DIR}/imgui_tables.cpp"
    "${imgui_SOURCE_DIR}/imgui_widgets.cpp"
    "${imgui_SOURCE_DIR}/backends/imgui_impl_sdl3.cpp"
    "${imgui_SOURCE_DIR}/backends/imgui_impl_sdlrenderer3.cpp")
target_include_directories(skeleton_solver_imgui SYSTEM PUBLIC "${imgui_SOURCE_DIR}" "${imgui_SOURCE_DIR}/backends")
target_compile_definitions(skeleton_solver_imgui PUBLIC IMGUI_DISABLE_OBSOLETE_FUNCTIONS
    IMGUI_DISABLE_DEFAULT_FONT_BITMAP)
target_compile_options(skeleton_solver_imgui PRIVATE ${imgui_mode_options})
target_compile_definitions(skeleton_solver_imgui PRIVATE ${imgui_mode_definitions})
target_link_libraries(skeleton_solver_imgui PUBLIC SDL3::SDL3-static)
