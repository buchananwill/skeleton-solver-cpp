#pragma once

#include <skeleton_solver/strong_value.h>

#include <cstdint>
#include <memory>
#include <skeleton_solver_demo/source_failure.h>
#include <variant>

struct SDL_Window;
struct SDL_Renderer;
struct ImGuiContext;

namespace skeleton_solver_demo
{
struct viewer_state;

enum class renderer_choice { preferred, software };
enum class window_status { open, closed };
enum class window_visibility { hidden, shown };

using frame_count = skeleton_solver::strong_value<struct frame_count_tag, std::uint64_t>;

struct window_shutdown // ends SDL with the window, as open_host started it
{
    void operator()(SDL_Window* window) const;
};

struct renderer_shutdown
{
    void operator()(SDL_Renderer* renderer) const;
};

struct imgui_shutdown
{
    void operator()(ImGuiContext* context) const;
};

struct sdl_host // destroyed from the last member up
{
    std::unique_ptr<SDL_Window, window_shutdown> window;
    std::unique_ptr<SDL_Renderer, renderer_shutdown> renderer;
    std::unique_ptr<ImGuiContext, imgui_shutdown> imgui;
    frame_count presented_frames;
};

[[nodiscard]] std::variant<sdl_host, source_failure> open_host(renderer_choice choice); // the window still hidden
[[nodiscard]] window_status poll_events(sdl_host& host);
void render_frame(sdl_host& host, viewer_state& state);
void present_frame(sdl_host& host);
[[nodiscard]] bool should_show_window(frame_count presented, window_visibility visibility);
[[nodiscard]] window_status run_frame(sdl_host& host, viewer_state& state); // shows the window after the first
}
