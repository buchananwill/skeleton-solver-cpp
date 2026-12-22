#include "canvas_input.h"

#include "canvas_commands.h"
#include "canvas_keys.h"
#include "canvas_mapping.h"
#include "style_scale.h"
#include "viewer_layout.h"
#include "viewer_state.h"

#include <skeleton_solver/vector2.h>

#include <imgui.h>
#include <optional>
#include <skeleton_solver_demo/canvas_view.h>
#include <skeleton_solver_demo/edit.h>
#include <skeleton_solver_demo/panel_queries.h>
#include <skeleton_solver_demo/pointer.h>
#include <skeleton_solver_demo/selection.h>
#include <skeleton_solver_demo/session.h>
#include <skeleton_solver_demo/solve_input.h>
#include <variant>

namespace skeleton_solver_demo::detail
{
[[nodiscard]] std::optional<vertex_drag> make_vertex_drag(solve_input const& input, selection picked,
                                                          canvas_point pressed);
void handle_press(viewer_state& state, canvas_point pointer);
void press_canvas(viewer_state& state, canvas_view view, canvas_point pointer);
void place_armed_hole(viewer_state& state, canvas_view view, canvas_point pointer);
[[nodiscard]] bool insert_on_double_click(viewer_state& state, canvas_view view, canvas_point pointer);
void select_and_hold(viewer_state& state, canvas_view view, canvas_point pointer);
void handle_drag(viewer_state& state, canvas_point pointer);
void preview_drag(viewer_state& state, vertex_drag drag, canvas_view view, canvas_point pointer);
void handle_pan(viewer_state& state);
void handle_wheel(viewer_state& state, canvas_point pointer);

void handle_canvas_input(viewer_state& state)
{
    ImVec2 const mouse = ImGui::GetIO().MousePos;
    canvas_point const pointer =
        get_canvas_point(window_position{.x = static_cast<double>(mouse.x), .y = static_cast<double>(mouse.y)},
                         state.origin, get_style_scale());
    handle_press(state, pointer);
    handle_drag(state, pointer);
    handle_pan(state);
    handle_wheel(state, pointer);
    handle_canvas_keys(state, pointer);
}

std::optional<vertex_drag> make_vertex_drag(solve_input const& input, selection picked, canvas_point pressed)
{
    if (!std::holds_alternative<loop_vertex>(picked))
    {
        return std::nullopt;
    }
    auto const vertex = std::get<loop_vertex>(picked);
    std::optional<skeleton_solver::vector2> const from = find_vertex_position(input, vertex);
    if (!from)
    {
        return std::nullopt;
    }
    return vertex_drag{.vertex = vertex, .from = *from, .pressed = pressed};
}

void handle_press(viewer_state& state, canvas_point pointer)
{
    std::optional<canvas_view> const view = get_canvas_view(state);
    bool const is_clicked = ImGui::IsItemClicked(ImGuiMouseButton_Left);
    if (view && is_clicked)
    {
        press_canvas(state, *view, pointer);
    }
}

// An armed placement takes the click (viewer 36), and a double click that inserts does not select (canvas 18).
void press_canvas(viewer_state& state, canvas_view view, canvas_point pointer)
{
    if (state.placement == hole_placement::armed)
    {
        place_armed_hole(state, view, pointer);
        return;
    }
    if (!insert_on_double_click(state, view, pointer))
    {
        select_and_hold(state, view, pointer);
    }
}

void place_armed_hole(viewer_state& state, canvas_view view, canvas_point pointer)
{
    if (place_hole(state, view, pointer))
    {
        state.placement = hole_placement::idle;
    }
}

bool insert_on_double_click(viewer_state& state, canvas_view view, canvas_point pointer)
{
    if (!ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left))
    {
        return false;
    }
    std::optional<insert_vertex> const inserted = make_insert_edit(get_input(state.current), view, pointer);
    if (inserted)
    {
        make_edit(state.current, *inserted);
    }
    return inserted.has_value();
}

void select_and_hold(viewer_state& state, canvas_view view, canvas_point pointer)
{
    select_element(state.current, pick_element(state.current, view, pointer));
    state.drag = make_vertex_drag(get_input(state.current), state.current.selected, pointer);
}

void handle_drag(viewer_state& state, canvas_point pointer)
{
    if (!state.drag)
    {
        return;
    }
    std::optional<canvas_view> const view = get_canvas_view(state);
    bool const is_pointed = ImGui::IsMousePosValid();
    if (view && is_pointed)
    {
        preview_drag(state, *state.drag, *view, pointer);
    }
    if (!ImGui::IsMouseDown(ImGuiMouseButton_Left))
    {
        commit_preview(state.current);
        state.drag.reset();
    }
}

// Coming back to within the drag's threshold restores the committed state (demo 26).
void preview_drag(viewer_state& state, vertex_drag drag, canvas_view view, canvas_point pointer)
{
    std::optional<move_vertex> const moved = make_drag_edit(drag, view, pointer);
    if (moved)
    {
        preview_edit(state.current, *moved);
    }
    else
    {
        cancel_preview(state.current);
    }
}

// The view holds still under a drag, whose movement is measured at the scale it was pressed at.
void handle_pan(viewer_state& state)
{
    std::optional<canvas_view> const view = get_canvas_view(state);
    bool const is_pan_button =
        ImGui::IsMouseDown(ImGuiMouseButton_Middle) || ImGui::IsMouseDown(ImGuiMouseButton_Right);
    bool const is_panning = !state.drag && ImGui::IsItemActive() && is_pan_button;
    if (!view || !is_panning)
    {
        return;
    }
    ImVec2 const moved = ImGui::GetIO().MouseDelta;
    display_scale const scale = get_style_scale();
    canvas_offset const offset{canvas_point{.x = get_points(static_cast<double>(moved.x), scale),
                                            .y = get_points(static_cast<double>(moved.y), scale)}};
    adopt_camera(state, pan_camera(*view, offset));
}

void handle_wheel(viewer_state& state, canvas_point pointer)
{
    float const turned = ImGui::GetIO().MouseWheel;
    std::optional<canvas_view> const view = get_canvas_view(state);
    bool const is_zooming = !state.drag && ImGui::IsItemHovered() && turned != 0;
    if (!view || !is_zooming)
    {
        return;
    }
    adopt_camera(state,
                 zoom_by_wheel(get_input(state.current), *view, pointer, wheel_notches{static_cast<double>(turned)}));
}
}
