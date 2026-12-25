#pragma once

#include "canvas_mapping.h"
#include "sdl_host.h"
#include "viewer_state.h"

#include <SDL3/SDL_keycode.h>
#include <SDL3/SDL_mouse.h>
#include <cstddef>
#include <optional>
#include <skeleton_solver_demo/selection.h>
#include <skeleton_solver_demo/source_failure.h>
#include <string>
#include <variant>

namespace skeleton_solver_tests::detail
{
// An opened case in a software window, whose host is destroyed before the state it draws.
struct case_window
{
    skeleton_solver_demo::viewer_state state;
    skeleton_solver_demo::sdl_host host;
};

// Its own type, so that a modifier cannot stand where a key belongs.
enum class held_modifier : SDL_Keymod { none = SDL_KMOD_NONE, shift = SDL_KMOD_LSHIFT, control = SDL_KMOD_LCTRL };

struct key_press
{
    SDL_Keycode key;
    held_modifier held;
};

inline constexpr key_press escape_key{.key = SDLK_ESCAPE, .held = held_modifier::none};
inline constexpr key_press delete_key{.key = SDLK_DELETE, .held = held_modifier::none};
// The outline's first vertex.
inline constexpr skeleton_solver_demo::loop_vertex first_vertex{.loop = skeleton_solver::loop_index{0},
                                                                .vertex = skeleton_solver::input_vertex_index{0}};
// The outline's first edge.
inline constexpr skeleton_solver_demo::loop_edge first_edge{.loop = skeleton_solver::loop_index{0},
                                                            .edge = skeleton_solver::input_edge_index{0}};

enum class mouse_button { left = SDL_BUTTON_LEFT, right = SDL_BUTTON_RIGHT };
enum class button_change { pressed, released };

using case_window_result = std::variant<case_window, skeleton_solver_demo::source_failure>;
using window_check = std::optional<skeleton_solver_demo::source_failure>(case_window&);

// Dear ImGui lays its first windows out over the frames after they appear, so anything is read after several.
inline constexpr int settling_frames = 4;

[[nodiscard]] case_window_result open_case_window(std::string const& case_file);
// Opens the case and draws its solved frames.
[[nodiscard]] case_window_result open_solved_window(std::string const& case_file);
// What the check finds in the case's solved window, or why the window could not open.
[[nodiscard]] std::optional<skeleton_solver_demo::source_failure> check_solved_window(std::string const& case_file,
                                                                                      window_check& driven);
// Each push draws the frame that takes the event.
[[nodiscard]] std::optional<skeleton_solver_demo::source_failure> draw_frame(case_window& window);
[[nodiscard]] std::optional<skeleton_solver_demo::source_failure> draw_settled_frames(case_window& window);
// Presents frames until the shown input's own solve is current, and then draws settled frames, so that the last one was
// not drawn while solving (exit 6). Fails where the window does not show the solved origin, at the solve's deadline, or
// where the solve gives no outcome or the worker's environment was refused.
[[nodiscard]] std::optional<skeleton_solver_demo::source_failure> draw_solved_frames(case_window& window);
[[nodiscard]] std::optional<skeleton_solver_demo::source_failure>
push_motion(case_window& window, skeleton_solver_demo::detail::window_position at);
[[nodiscard]] std::optional<skeleton_solver_demo::source_failure> push_button(case_window& window, mouse_button button,
                                                                              button_change change);
[[nodiscard]] std::optional<skeleton_solver_demo::source_failure>
push_click(case_window& window, skeleton_solver_demo::detail::window_position at);
[[nodiscard]] std::size_t count_outline(skeleton_solver_demo::viewer_state const& state);
// Down and up again.
[[nodiscard]] std::optional<skeleton_solver_demo::source_failure> push_key(case_window& window, key_press pressed);
// One notch in, at the pointer.
[[nodiscard]] std::optional<skeleton_solver_demo::source_failure> push_wheel(case_window& window);
}
