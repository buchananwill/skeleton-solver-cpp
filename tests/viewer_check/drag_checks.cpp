#include "drag_checks.h"

#include "canvas_mapping.h"
#include "frame_driver.h"
#include "style_scale.h"
#include "viewer_layout.h"
#include "viewer_state.h"

#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/strong_value.h>
#include <skeleton_solver/vector2.h>

#include <SDL3/SDL_keycode.h>
#include <bit>
#include <cmath>
#include <cstdint>
#include <optional>
#include <skeleton_solver_demo/canvas_view.h>
#include <skeleton_solver_demo/edit.h>
#include <skeleton_solver_demo/panel_queries.h>
#include <skeleton_solver_demo/pointer.h>
#include <skeleton_solver_demo/selection.h>
#include <skeleton_solver_demo/session.h>
#include <skeleton_solver_demo/source_failure.h>
#include <string>
#include <variant>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::vector2;
using skeleton_solver_demo::camera;
using skeleton_solver_demo::canvas_point;
using skeleton_solver_demo::canvas_view;
using skeleton_solver_demo::session;
using skeleton_solver_demo::source_failure;
using skeleton_solver_demo::viewer_state;
using skeleton_solver_demo::detail::window_position;

// How far the pointer moves while pressed, in Dear ImGui's whole units.
using pointer_travel = skeleton_solver::strong_value<struct pointer_travel_tag, window_position>;

struct drag_path
{
    window_position pressed;
    pointer_travel moved;
};

struct vertex_on_canvas
{
    vector2 from;
    window_position at;
};

using drag_check = std::optional<source_failure> (&)(case_window&, vertex_on_canvas);

// Past the threshold of three points and well within a new hole's half side.
inline constexpr canvas_point dragged_by{.x = 12, .y = 8};
inline constexpr skeleton_solver_demo::loop_vertex first_vertex{.loop = skeleton_solver::loop_index{0},
                                                                .vertex = skeleton_solver::input_vertex_index{0}};

[[nodiscard]] std::optional<source_failure> drive_first_vertex(case_window& window, drag_check driven);
[[nodiscard]] std::optional<vertex_on_canvas> find_first_vertex(viewer_state const& state);
[[nodiscard]] drag_path make_drag_path(window_position pressed);
[[nodiscard]] window_position get_released(drag_path path);
[[nodiscard]] std::optional<vector2> find_dragged_position(viewer_state const& state, vector2 from, drag_path path);
[[nodiscard]] std::optional<source_failure> push_drag_start(case_window& window, drag_path path);
[[nodiscard]] std::optional<source_failure> push_drag_end(case_window& window, drag_path path);
[[nodiscard]] std::optional<source_failure> find_wrong_commit(session const& released, vector2 expected);
[[nodiscard]] std::optional<source_failure> find_wrong_drag(case_window& window, vertex_on_canvas vertex);
[[nodiscard]] std::optional<source_failure> find_interrupted_drag(case_window& window, vertex_on_canvas vertex);
[[nodiscard]] std::optional<source_failure> push_interruptions(case_window& window, drag_path path);
[[nodiscard]] std::optional<source_failure> push_right_pan(case_window& window, drag_path path);
[[nodiscard]] bool is_held_in_view(viewer_state const& state, camera held);

std::optional<source_failure> find_wrong_first_drag(case_window& window)
{
    return drive_first_vertex(window, find_wrong_drag);
}

std::optional<source_failure> find_failed_interrupted_drag(std::string const& case_file)
{
    case_window_result opened = open_case_window(case_file);
    if (std::holds_alternative<source_failure>(opened))
    {
        return std::get<source_failure>(opened);
    }
    auto& window = std::get<case_window>(opened);
    if (std::optional<source_failure> failed = draw_solved_frames(window))
    {
        return failed;
    }
    return drive_first_vertex(window, find_interrupted_drag);
}

std::optional<source_failure> drive_first_vertex(case_window& window, drag_check driven)
{
    std::optional<vertex_on_canvas> const vertex = find_first_vertex(window.state);
    if (!vertex)
    {
        return source_failure{.message = "the case has no vertex on a framed canvas to drag"};
    }
    return driven(window, *vertex);
}

// Dear ImGui floors the pointer's position, so whole units go in and are what the window reads back.
std::optional<vertex_on_canvas> find_first_vertex(viewer_state const& state)
{
    std::optional<canvas_view> const view = skeleton_solver_demo::detail::get_canvas_view(state);
    std::optional<vector2> const from =
        skeleton_solver_demo::find_vertex_position(skeleton_solver_demo::get_input(state.current), first_vertex);
    if (!view || !from)
    {
        return std::nullopt;
    }
    std::optional<canvas_point> const mapped = skeleton_solver_demo::map_to_canvas(*view, *from);
    if (!mapped)
    {
        return std::nullopt;
    }
    window_position const at = skeleton_solver_demo::detail::get_window_position(
        *mapped, state.origin, skeleton_solver_demo::detail::get_style_scale());
    return vertex_on_canvas{.from = *from, .at = window_position{.x = std::floor(at.x), .y = std::floor(at.y)}};
}

drag_path make_drag_path(window_position pressed)
{
    auto const per_point = static_cast<double>(skeleton_solver_demo::detail::get_style_scale().value);
    return drag_path{
        .pressed = pressed,
        .moved = pointer_travel{window_position{.x = std::floor(dragged_by.x * per_point),
                                                .y = std::floor(dragged_by.y * per_point)}},
    };
}

window_position get_released(drag_path path)
{
    return window_position{.x = path.pressed.x + path.moved.value.x, .y = path.pressed.y + path.moved.value.y};
}

std::optional<vector2> find_dragged_position(viewer_state const& state, vector2 from, drag_path path)
{
    std::optional<canvas_view> const view = skeleton_solver_demo::detail::get_canvas_view(state);
    if (!view)
    {
        return std::nullopt;
    }
    skeleton_solver_demo::detail::display_scale const scale = skeleton_solver_demo::detail::get_style_scale();
    std::optional<skeleton_solver_demo::move_vertex> const moved = skeleton_solver_demo::make_drag_edit(
        skeleton_solver_demo::vertex_drag{
            .vertex = first_vertex,
            .from = from,
            .pressed = skeleton_solver_demo::detail::get_canvas_point(path.pressed, state.origin, scale)},
        *view, skeleton_solver_demo::detail::get_canvas_point(get_released(path), state.origin, scale));
    return moved ? std::optional{moved->position} : std::nullopt;
}

std::optional<source_failure> push_drag_start(case_window& window, drag_path path)
{
    if (std::optional<source_failure> failed = push_motion(window, path.pressed))
    {
        return failed;
    }
    if (std::optional<source_failure> failed = push_button(window, mouse_button::left, button_change::pressed))
    {
        return failed;
    }
    return push_motion(window, get_released(path));
}

std::optional<source_failure> push_drag_end(case_window& window, drag_path path)
{
    if (std::optional<source_failure> failed = push_motion(window, get_released(path)))
    {
        return failed;
    }
    if (std::optional<source_failure> failed = push_button(window, mouse_button::left, button_change::released))
    {
        return failed;
    }
    return draw_frame(window);
}

std::optional<source_failure> find_wrong_commit(session const& released, vector2 expected)
{
    std::optional<vector2> const moved =
        skeleton_solver_demo::find_vertex_position(skeleton_solver_demo::get_input(released), first_vertex);
    bool const is_as_dragged = moved
                               && std::bit_cast<std::uint64_t>(moved->x) == std::bit_cast<std::uint64_t>(expected.x)
                               && std::bit_cast<std::uint64_t>(moved->y) == std::bit_cast<std::uint64_t>(expected.y);
    if (!is_as_dragged)
    {
        return source_failure{.message = "the dragged vertex is not at make_drag_edit's position"};
    }
    skeleton_solver_demo::edit_history undone = released.history;
    undone.undo();
    if (!undone.is_at_first_state())
    {
        return source_failure{.message = "the drag committed more than one state"};
    }
    return std::nullopt;
}

std::optional<source_failure> find_wrong_drag(case_window& window, vertex_on_canvas vertex)
{
    drag_path const path = make_drag_path(vertex.at);
    std::optional<vector2> const expected = find_dragged_position(window.state, vertex.from, path);
    if (!expected)
    {
        return source_failure{.message = "make_drag_edit gives no edit for the drag"};
    }
    if (std::optional<source_failure> failed = push_drag_start(window, path))
    {
        return failed;
    }
    if (std::optional<source_failure> failed = push_drag_end(window, path))
    {
        return failed;
    }
    bool const is_in_progress = window.state.drag || window.state.current.preview;
    if (is_in_progress)
    {
        return source_failure{.message = "the released drag is still in progress"};
    }
    return find_wrong_commit(window.state.current, *expected);
}

// The wheel first zooms about the vertex, so that a fit during the drag would show.
std::optional<source_failure> find_interrupted_drag(case_window& window, vertex_on_canvas vertex)
{
    auto const fitted = std::get<camera>(window.state.camera);
    if (std::optional<source_failure> failed = push_motion(window, vertex.at))
    {
        return failed;
    }
    if (std::optional<source_failure> failed = push_wheel(window))
    {
        return failed;
    }
    auto const zoomed = std::get<camera>(window.state.camera);
    if (zoomed.scale.value == fitted.scale.value)
    {
        return source_failure{.message = "the wheel did not zoom"};
    }
    drag_path const path = make_drag_path(vertex.at);
    std::optional<vector2> const expected = find_dragged_position(window.state, vertex.from, path);
    if (!expected)
    {
        return source_failure{.message = "make_drag_edit gives no edit for the zoomed drag"};
    }
    if (std::optional<source_failure> failed = push_drag_start(window, path))
    {
        return failed;
    }
    if (std::optional<source_failure> failed = push_interruptions(window, path))
    {
        return failed;
    }
    if (!is_held_in_view(window.state, zoomed))
    {
        return source_failure{.message = "the drag ended or the view moved under it"};
    }
    if (std::optional<source_failure> failed = push_drag_end(window, path))
    {
        return failed;
    }
    return find_wrong_commit(window.state.current, *expected);
}

std::optional<source_failure> push_interruptions(case_window& window, drag_path path)
{
    if (std::optional<source_failure> failed = push_wheel(window))
    {
        return failed;
    }
    if (std::optional<source_failure> failed = push_key(window, {.key = SDLK_F, .held = held_modifier::none}))
    {
        return failed;
    }
    if (std::optional<source_failure> failed = push_key(window, {.key = SDLK_Y, .held = held_modifier::control}))
    {
        return failed;
    }
    if (std::optional<source_failure> failed = push_key(window, {.key = SDLK_H, .held = held_modifier::none}))
    {
        return failed;
    }
    return push_right_pan(window, path);
}

std::optional<source_failure> push_right_pan(case_window& window, drag_path path)
{
    if (std::optional<source_failure> failed = push_button(window, mouse_button::right, button_change::pressed))
    {
        return failed;
    }
    if (std::optional<source_failure> failed = push_motion(window, path.pressed))
    {
        return failed;
    }
    return push_button(window, mouse_button::right, button_change::released);
}

bool is_held_in_view(viewer_state const& state, camera held)
{
    auto const now = std::get<camera>(state.camera);
    bool const is_same_view =
        now.scale.value == held.scale.value && now.centre.x == held.centre.x && now.centre.y == held.centre.y;
    return state.drag.has_value() && is_same_view;
}
}
