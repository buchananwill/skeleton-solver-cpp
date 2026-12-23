#include "gesture_checks.h"

#include "canvas_mapping.h"
#include "frame_driver.h"
#include "style_scale.h"
#include "viewer_state.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/loop_map.h>
#include <skeleton_solver/stepped_solve_result.h>
#include <skeleton_solver/vector2.h>

#include <SDL3/SDL_keycode.h>
#include <array>
#include <cmath>
#include <cstddef>
#include <functional>
#include <imgui.h>
#include <optional>
#include <skeleton_solver_demo/canvas_drawing.h>
#include <skeleton_solver_demo/canvas_view.h>
#include <skeleton_solver_demo/pointer.h>
#include <skeleton_solver_demo/selection.h>
#include <skeleton_solver_demo/session.h>
#include <skeleton_solver_demo/solve_input.h>
#include <skeleton_solver_demo/source_failure.h>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver_demo::camera;
using skeleton_solver_demo::canvas_point;
using skeleton_solver_demo::canvas_view;
using skeleton_solver_demo::selection;
using skeleton_solver_demo::snapshot_index;
using skeleton_solver_demo::solve_input;
using skeleton_solver_demo::source_failure;
using skeleton_solver_demo::viewer_state;
using skeleton_solver_demo::detail::window_position;

using gesture_check = std::optional<source_failure>(case_window&);

struct gesture_row
{
    std::string_view name;
    std::reference_wrapper<gesture_check> driven;
};

// How a selected part of the first hole is named.
enum class hole_part { vertex, exterior_node, exterior_edge };

inline constexpr double searched_every = 10; // canvas points between the places tried for a new hole
// Canvas points: where the left column is clicked in search of a text field, and how far apart.
inline constexpr double field_searched_across = 30;
inline constexpr double field_searched_every = 8;
inline constexpr key_press hole_key{.key = SDLK_H, .held = held_modifier::none};
inline constexpr key_press fit_key{.key = SDLK_F, .held = held_modifier::none};
inline constexpr key_press labels_key{.key = SDLK_I, .held = held_modifier::none};
inline constexpr key_press escape_key{.key = SDLK_ESCAPE, .held = held_modifier::none};
inline constexpr key_press delete_key{.key = SDLK_DELETE, .held = held_modifier::none};
inline constexpr key_press delete_hole_key{.key = SDLK_DELETE, .held = held_modifier::shift};
inline constexpr key_press undo_key{.key = SDLK_Z, .held = held_modifier::control};
inline constexpr key_press redo_key{.key = SDLK_Y, .held = held_modifier::control};
inline constexpr key_press left_key{.key = SDLK_LEFT, .held = held_modifier::none};
inline constexpr key_press end_key{.key = SDLK_END, .held = held_modifier::none};
inline constexpr key_press home_key{.key = SDLK_HOME, .held = held_modifier::none};

[[nodiscard]] std::optional<source_failure> check_gesture(std::string const& case_file, gesture_row const& row);
[[nodiscard]] std::size_t count_loops(viewer_state const& state);
[[nodiscard]] std::size_t count_outline(viewer_state const& state);
[[nodiscard]] window_position get_whole_position(viewer_state const& state, canvas_point point);
[[nodiscard]] canvas_point get_pointed(viewer_state const& state, window_position at);
[[nodiscard]] std::optional<window_position> find_hole_position(viewer_state const& state);
[[nodiscard]] std::optional<window_position> find_vertex_window_position(viewer_state const& state);
[[nodiscard]] std::optional<window_position> find_insert_position(viewer_state const& state);
[[nodiscard]] std::optional<selection> find_hole_selection(viewer_state const& state, hole_part part);
[[nodiscard]] std::optional<source_failure> find_unplaced_click(case_window& window);
[[nodiscard]] std::optional<source_failure> find_unplaced_key(case_window& window);
[[nodiscard]] std::optional<source_failure> find_uninserted_vertex(case_window& window);
[[nodiscard]] std::optional<source_failure> find_kept_hole(case_window& window, hole_part part);
[[nodiscard]] std::optional<source_failure> find_kept_hole_by_vertex(case_window& window);
[[nodiscard]] std::optional<source_failure> find_kept_hole_by_node(case_window& window);
[[nodiscard]] std::optional<source_failure> find_kept_hole_by_edge(case_window& window);
[[nodiscard]] std::optional<source_failure> find_kept_exterior_vertex(case_window& window);
[[nodiscard]] std::optional<source_failure> find_dead_view_key(case_window& window);
[[nodiscard]] std::optional<source_failure> find_dead_step_key(case_window& window);
[[nodiscard]] std::optional<source_failure> find_lost_step(case_window& window);
[[nodiscard]] std::optional<source_failure> focus_text_field(case_window& window);
[[nodiscard]] std::optional<source_failure> find_acting_key_in_field(case_window& window);

std::optional<source_failure> find_failed_gesture(std::string const& case_file)
{
    std::array<gesture_row, 11> const rows{{
        {.name = "armed click", .driven = find_unplaced_click},
        {.name = "H", .driven = find_unplaced_key},
        {.name = "double click", .driven = find_uninserted_vertex},
        {.name = "hole by vertex", .driven = find_kept_hole_by_vertex},
        {.name = "hole by node", .driven = find_kept_hole_by_node},
        {.name = "hole by edge", .driven = find_kept_hole_by_edge},
        {.name = "exterior node", .driven = find_kept_exterior_vertex},
        {.name = "view keys", .driven = find_dead_view_key},
        {.name = "step keys", .driven = find_dead_step_key},
        {.name = "step keys without a snapshot", .driven = find_lost_step},
        {.name = "key in a text field", .driven = find_acting_key_in_field},
    }};
    for (gesture_row const& row : rows)
    {
        if (std::optional<source_failure> failed = check_gesture(case_file, row))
        {
            return failed;
        }
    }
    return std::nullopt;
}

std::optional<source_failure> check_gesture(std::string const& case_file, gesture_row const& row)
{
    case_window_result opened = open_solved_window(case_file);
    std::optional<source_failure> const failed = std::holds_alternative<source_failure>(opened)
                                                     ? std::optional{std::get<source_failure>(opened)}
                                                     : row.driven(std::get<case_window>(opened));
    if (!failed)
    {
        return std::nullopt;
    }
    return source_failure{.message = "gesture \"" + std::string{row.name} + "\": " + failed->message};
}

std::size_t count_loops(viewer_state const& state)
{
    return skeleton_solver_demo::get_input(state.current).loops.size();
}

std::size_t count_outline(viewer_state const& state)
{
    solve_input const& input = skeleton_solver_demo::get_input(state.current);
    return input.loops.empty() ? 0 : input.loops.front().vertices.size();
}

// Dear ImGui floors the pointer's position, so whole units go in and are what the window reads back.
window_position get_whole_position(viewer_state const& state, canvas_point point)
{
    window_position const at = skeleton_solver_demo::detail::get_window_position(
        point, state.origin, skeleton_solver_demo::detail::get_style_scale());
    return window_position{.x = std::floor(at.x), .y = std::floor(at.y)};
}

canvas_point get_pointed(viewer_state const& state, window_position at)
{
    return skeleton_solver_demo::detail::get_canvas_point(at, state.origin,
                                                          skeleton_solver_demo::detail::get_style_scale());
}

std::optional<window_position> find_hole_position(viewer_state const& state)
{
    std::optional<canvas_view> const view = skeleton_solver_demo::detail::get_canvas_view(state);
    if (!view)
    {
        return std::nullopt;
    }
    auto const columns = static_cast<int>(view->size.width.value / searched_every);
    auto const rows = static_cast<int>(view->size.height.value / searched_every);
    for (int place = 0; place < columns * rows; ++place)
    {
        int const column = place % columns;
        int const row = place / columns;
        window_position const at = get_whole_position(state, {.x = column * searched_every, .y = row * searched_every});
        if (skeleton_solver_demo::make_hole_edit(skeleton_solver_demo::get_input(state.current), *view,
                                                 get_pointed(state, at)))
        {
            return at;
        }
    }
    return std::nullopt;
}

std::optional<window_position> find_vertex_window_position(viewer_state const& state)
{
    std::optional<canvas_view> const view = skeleton_solver_demo::detail::get_canvas_view(state);
    bool const has_outline = count_outline(state) > 0;
    if (!view || !has_outline)
    {
        return std::nullopt;
    }
    std::optional<canvas_point> const mapped = skeleton_solver_demo::map_to_canvas(
        *view, skeleton_solver_demo::get_input(state.current).loops.front().vertices.front());
    return mapped ? std::optional{get_whole_position(state, *mapped)} : std::nullopt;
}

// The middle of the first outline edge that a double click there would take.
std::optional<window_position> find_insert_position(viewer_state const& state)
{
    std::optional<canvas_view> const view = skeleton_solver_demo::detail::get_canvas_view(state);
    bool const has_outline = count_outline(state) > 0;
    if (!view || !has_outline)
    {
        return std::nullopt;
    }
    solve_input const& input = skeleton_solver_demo::get_input(state.current);
    std::vector<skeleton_solver::vector2> const& outline = input.loops.front().vertices;
    for (std::size_t at = 0; at < outline.size(); ++at)
    {
        skeleton_solver::vector2 const next = outline[(at + 1) % outline.size()];
        std::optional<canvas_point> const middle = skeleton_solver_demo::map_to_canvas(
            *view, {.x = (outline[at].x + next.x) / 2, .y = (outline[at].y + next.y) / 2});
        if (!middle)
        {
            continue;
        }
        window_position const pointed = get_whole_position(state, *middle);
        if (skeleton_solver_demo::make_insert_edit(input, *view, get_pointed(state, pointed)))
        {
            return pointed;
        }
    }
    return std::nullopt;
}

std::optional<selection> find_hole_selection(viewer_state const& state, hole_part part)
{
    skeleton_solver_demo::shown_outcome const outcome = skeleton_solver_demo::get_shown_outcome(state.current);
    if (!outcome || !std::holds_alternative<skeleton_solver::stepped_solve_result>(outcome->get()))
    {
        return std::nullopt;
    }
    std::vector<skeleton_solver::loop_map> const& maps =
        std::get<skeleton_solver::stepped_solve_result>(outcome->get()).result.loop_maps;
    bool const has_hole = maps.size() > 1 && !maps[1].vertex_to_node.empty() && !maps[1].edge_to_edge.empty();
    if (!has_hole)
    {
        return std::nullopt;
    }
    switch (part)
    {
    case hole_part::vertex:
        return selection{skeleton_solver_demo::loop_vertex{.loop = skeleton_solver::loop_index{1},
                                                           .vertex = skeleton_solver::input_vertex_index{0}}};
    case hole_part::exterior_node:
    {
        std::optional<skeleton_solver::node_id> const node = maps[1].vertex_to_node.front();
        return node ? std::optional{selection{*node}} : std::nullopt;
    }
    case hole_part::exterior_edge:
        return selection{maps[1].edge_to_edge.front()};
    }
    return std::nullopt;
}

// A click where no hole lands leaves the placement armed, and one where a hole lands places it (viewer 37).
std::optional<source_failure> find_unplaced_click(case_window& window)
{
    std::optional<window_position> const landing = find_hole_position(window.state);
    std::optional<window_position> const vertex = find_vertex_window_position(window.state);
    if (!landing || !vertex)
    {
        return source_failure{.message = "no place on the canvas for a hole or no vertex"};
    }
    std::size_t const loops = count_loops(window.state);
    window.state.placement = skeleton_solver_demo::hole_placement::armed;
    if (std::optional<source_failure> failed = push_click(window, *vertex))
    {
        return failed;
    }
    bool const is_still_armed =
        window.state.placement == skeleton_solver_demo::hole_placement::armed && count_loops(window.state) == loops;
    if (!is_still_armed)
    {
        return source_failure{.message = "a click on a vertex did not leave the placement armed"};
    }
    if (std::optional<source_failure> failed = push_click(window, *landing))
    {
        return failed;
    }
    bool const is_placed =
        window.state.placement == skeleton_solver_demo::hole_placement::idle && count_loops(window.state) == loops + 1;
    if (!is_placed)
    {
        return source_failure{.message = "the armed click placed no hole"};
    }
    return std::nullopt;
}

std::optional<source_failure> find_unplaced_key(case_window& window)
{
    std::optional<window_position> const landing = find_hole_position(window.state);
    if (!landing)
    {
        return source_failure{.message = "no place on the canvas for a hole"};
    }
    std::size_t const loops = count_loops(window.state);
    if (std::optional<source_failure> failed = push_motion(window, *landing))
    {
        return failed;
    }
    if (std::optional<source_failure> failed = push_key(window, hole_key))
    {
        return failed;
    }
    if (count_loops(window.state) != loops + 1)
    {
        return source_failure{.message = "H added no hole"};
    }
    return std::nullopt;
}

std::optional<source_failure> find_uninserted_vertex(case_window& window)
{
    std::optional<window_position> const edge = find_insert_position(window.state);
    if (!edge)
    {
        return source_failure{.message = "no outline edge takes a double click"};
    }
    std::size_t const vertices = count_outline(window.state);
    if (std::optional<source_failure> failed = push_click(window, *edge))
    {
        return failed;
    }
    if (std::optional<source_failure> failed = push_click(window, *edge))
    {
        return failed;
    }
    if (count_outline(window.state) != vertices + 1)
    {
        return source_failure{.message = "the double click inserted no vertex"};
    }
    return std::nullopt;
}

// Shift+Delete takes the hole, and Ctrl+Z and Ctrl+Y bring it back and take it again.
std::optional<source_failure> find_kept_hole(case_window& window, hole_part part)
{
    std::optional<selection> const chosen = find_hole_selection(window.state, part);
    if (!chosen)
    {
        return source_failure{.message = "the case shows no solve with a hole"};
    }
    std::size_t const loops = count_loops(window.state);
    skeleton_solver_demo::select_element(window.state.current, *chosen);
    if (std::optional<source_failure> failed = push_key(window, delete_hole_key))
    {
        return failed;
    }
    if (count_loops(window.state) != loops - 1)
    {
        return source_failure{.message = "Shift+Delete kept the hole"};
    }
    if (std::optional<source_failure> failed = push_key(window, undo_key))
    {
        return failed;
    }
    if (count_loops(window.state) != loops)
    {
        return source_failure{.message = "Ctrl+Z did not bring the hole back"};
    }
    if (std::optional<source_failure> failed = push_key(window, redo_key))
    {
        return failed;
    }
    if (count_loops(window.state) != loops - 1)
    {
        return source_failure{.message = "Ctrl+Y did not take the hole again"};
    }
    return std::nullopt;
}

std::optional<source_failure> find_kept_hole_by_vertex(case_window& window)
{
    return find_kept_hole(window, hole_part::vertex);
}

std::optional<source_failure> find_kept_hole_by_node(case_window& window)
{
    return find_kept_hole(window, hole_part::exterior_node);
}

std::optional<source_failure> find_kept_hole_by_edge(case_window& window)
{
    return find_kept_hole(window, hole_part::exterior_edge);
}

std::optional<source_failure> find_kept_exterior_vertex(case_window& window)
{
    skeleton_solver_demo::shown_outcome const outcome = skeleton_solver_demo::get_shown_outcome(window.state.current);
    if (!outcome || !std::holds_alternative<skeleton_solver::stepped_solve_result>(outcome->get()))
    {
        return source_failure{.message = "the case shows no solve"};
    }
    std::vector<skeleton_solver::loop_map> const& maps =
        std::get<skeleton_solver::stepped_solve_result>(outcome->get()).result.loop_maps;
    bool const has_vertex = !maps.empty() && !maps.front().vertex_to_node.empty();
    std::optional<skeleton_solver::node_id> const node =
        has_vertex ? maps.front().vertex_to_node.front() : std::nullopt;
    if (!node)
    {
        return source_failure{.message = "the outline's first vertex has no node"};
    }
    std::size_t const vertices = count_outline(window.state);
    skeleton_solver_demo::select_element(window.state.current, *node);
    if (std::optional<source_failure> failed = push_key(window, delete_key))
    {
        return failed;
    }
    if (count_outline(window.state) != vertices - 1)
    {
        return source_failure{.message = "Delete kept the vertex of the selected exterior node"};
    }
    return std::nullopt;
}

std::optional<source_failure> find_dead_view_key(case_window& window)
{
    std::optional<window_position> const vertex = find_vertex_window_position(window.state);
    if (!vertex)
    {
        return source_failure{.message = "no vertex to point at"};
    }
    double const fitted = std::get<camera>(window.state.camera).scale.value;
    if (std::optional<source_failure> failed = push_click(window, *vertex))
    {
        return failed;
    }
    skeleton_solver_demo::selection const clicked{skeleton_solver_demo::loop_vertex{
        .loop = skeleton_solver::loop_index{0}, .vertex = skeleton_solver::input_vertex_index{0}}};
    if (window.state.current.selected != clicked)
    {
        return source_failure{.message = "the click did not select the vertex"};
    }
    if (std::optional<source_failure> failed = push_wheel(window))
    {
        return failed;
    }
    if (std::get<camera>(window.state.camera).scale.value == fitted)
    {
        return source_failure{.message = "the wheel did not zoom"};
    }
    if (std::optional<source_failure> failed = push_key(window, fit_key))
    {
        return failed;
    }
    if (std::get<camera>(window.state.camera).scale.value != fitted)
    {
        return source_failure{.message = "F did not fit the shape"};
    }
    if (std::optional<source_failure> failed = push_key(window, labels_key))
    {
        return failed;
    }
    if (window.state.labels != skeleton_solver_demo::id_labels::shown)
    {
        return source_failure{.message = "I did not show the labels"};
    }
    if (std::optional<source_failure> failed = push_key(window, escape_key))
    {
        return failed;
    }
    if (!std::holds_alternative<std::monostate>(window.state.current.selected))
    {
        return source_failure{.message = "Escape did not clear the selection"};
    }
    return std::nullopt;
}

std::optional<source_failure> find_dead_step_key(case_window& window)
{
    if (std::optional<source_failure> failed = push_key(window, home_key))
    {
        return failed;
    }
    std::optional<snapshot_index> const first = window.state.current.step;
    if (first != std::optional{snapshot_index{0}})
    {
        return source_failure{.message = "Home did not show snapshot 0"};
    }
    if (std::optional<source_failure> failed = push_key(window, end_key))
    {
        return failed;
    }
    if (window.state.current.step)
    {
        return source_failure{.message = "End did not show the result"};
    }
    return std::nullopt;
}

// A session that has had no solve shows no snapshot, and the step it holds stays.
std::optional<source_failure> find_lost_step(case_window& window)
{
    window.state.current = skeleton_solver_demo::make_session(skeleton_solver_demo::get_input(window.state.current));
    skeleton_solver_demo::show_step(window.state.current, snapshot_index{0});
    if (std::optional<source_failure> failed = push_key(window, left_key))
    {
        return failed;
    }
    if (window.state.current.step != std::optional{snapshot_index{0}})
    {
        return source_failure{.message = "an arrow key erased the step of a session that shows no snapshot"};
    }
    return std::nullopt;
}

// Clicks down the left column until a text field takes the focus.
std::optional<source_failure> focus_text_field(case_window& window)
{
    auto const scale = static_cast<double>(skeleton_solver_demo::detail::get_style_scale().value);
    auto const height = static_cast<double>(ImGui::GetIO().DisplaySize.y);
    for (int place = 0; place * field_searched_every * scale < height; ++place)
    {
        window_position const at{.x = field_searched_across * scale, .y = place * field_searched_every * scale};
        if (std::optional<source_failure> failed = push_click(window, at))
        {
            return failed;
        }
        // Dear ImGui says that a field wants text one frame after it takes the focus.
        if (std::optional<source_failure> failed = draw_frame(window))
        {
            return failed;
        }
        if (ImGui::GetIO().WantTextInput)
        {
            return std::nullopt;
        }
    }
    return source_failure{.message = "no click on the left column focused a text field"};
}

// Delete takes no vertex while a text field has the focus, and takes it once Escape has let the field go (viewer 23).
std::optional<source_failure> find_acting_key_in_field(case_window& window)
{
    if (std::optional<source_failure> failed = focus_text_field(window))
    {
        return failed;
    }
    std::size_t const vertices = count_outline(window.state);
    skeleton_solver_demo::select_element(
        window.state.current, skeleton_solver_demo::loop_vertex{.loop = skeleton_solver::loop_index{0},
                                                                .vertex = skeleton_solver::input_vertex_index{0}});
    if (std::optional<source_failure> failed = push_key(window, delete_key))
    {
        return failed;
    }
    if (count_outline(window.state) != vertices)
    {
        return source_failure{.message = "Delete took a vertex while a text field had the focus"};
    }
    if (std::optional<source_failure> failed = push_key(window, escape_key))
    {
        return failed;
    }
    if (std::optional<source_failure> failed = push_key(window, delete_key))
    {
        return failed;
    }
    if (count_outline(window.state) != vertices - 1)
    {
        return source_failure{.message = "Delete took no vertex once the text field let go"};
    }
    return std::nullopt;
}
}
