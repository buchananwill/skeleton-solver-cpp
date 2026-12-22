#include "canvas_parts.h"
#include "panels.h"
#include "viewer_state.h"

#include <skeleton_solver/vector2.h>

#include <cstddef>
#include <imgui.h>
#include <optional>
#include <skeleton_solver_demo/canvas_drawing.h>
#include <skeleton_solver_demo/canvas_view.h>
#include <skeleton_solver_demo/edit.h>
#include <skeleton_solver_demo/index_lookup.h>
#include <skeleton_solver_demo/pointer.h>
#include <skeleton_solver_demo/selection.h>
#include <skeleton_solver_demo/session.h>
#include <skeleton_solver_demo/solve_input.h>
#include <variant>
#include <vector>

namespace skeleton_solver_demo::detail
{
[[nodiscard]] std::optional<vertex_drag> make_vertex_drag(solve_input const& input, selection const& picked,
                                                          canvas_point pressed);
void handle_press(viewer_state& state, canvas_point pointer);
void press_canvas(viewer_state& state, canvas_view view, canvas_point pointer);
void handle_drag(viewer_state& state, canvas_point pointer);
void preview_drag(viewer_state& state, canvas_view view, canvas_point pointer);
void handle_pan(viewer_state& state);
void handle_wheel(viewer_state& state, canvas_point pointer);
void handle_keys(viewer_state& state, canvas_point pointer);
void handle_edit_keys(viewer_state& state);
void handle_view_keys(viewer_state& state);
void handle_hole_key(viewer_state& state, canvas_point pointer);
void cancel_pending(viewer_state& state);

void handle_canvas_input(viewer_state& state)
{
    ImVec2 const mouse = ImGui::GetIO().MousePos;
    canvas_point const pointer =
        get_canvas_point(window_position{canvas_point{.x = mouse.x, .y = mouse.y}}, state.origin, get_style_scale());
    handle_press(state, pointer);
    handle_drag(state, pointer);
    handle_pan(state);
    handle_wheel(state, pointer);
    handle_keys(state, pointer);
}

std::optional<vertex_drag> make_vertex_drag(solve_input const& input, selection const& picked, canvas_point pressed)
{
    if (!std::holds_alternative<loop_vertex>(picked))
    {
        return std::nullopt;
    }
    loop_vertex const vertex = std::get<loop_vertex>(picked);
    std::optional<std::size_t> const loop = find_index(vertex.loop.value, input.loops.size());
    if (!loop)
    {
        return std::nullopt;
    }
    std::vector<skeleton_solver::vector2> const& vertices = input.loops[*loop].vertices;
    std::optional<std::size_t> const at = find_index(vertex.vertex.value, vertices.size());
    if (!at)
    {
        return std::nullopt;
    }
    return vertex_drag{.vertex = vertex, .from = vertices[*at], .pressed = pressed};
}

void handle_press(viewer_state& state, canvas_point pointer)
{
    std::optional<canvas_view> const view = get_canvas_view(state);
    if (view && ImGui::IsItemClicked(ImGuiMouseButton_Left))
    {
        press_canvas(state, *view, pointer);
    }
}

// An armed placement takes the click (viewer 36), then a double click inserts on an edge (canvas 18), and else the
// press selects and starts a drag of a vertex.
void press_canvas(viewer_state& state, canvas_view view, canvas_point pointer)
{
    if (state.placement == hole_placement::armed)
    {
        if (std::optional<add_hole> const hole = make_hole_edit(get_input(state.current), view, pointer))
        {
            make_edit(state.current, *hole);
            state.placement = hole_placement::idle;
        }
        return;
    }
    std::optional<insert_vertex> const inserted = ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)
                                                      ? make_insert_edit(get_input(state.current), view, pointer)
                                                      : std::nullopt;
    if (inserted)
    {
        make_edit(state.current, *inserted);
        return;
    }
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
    if (view && ImGui::IsMousePosValid())
    {
        preview_drag(state, *view, pointer);
    }
    if (!ImGui::IsMouseDown(ImGuiMouseButton_Left))
    {
        commit_preview(state.current);
        state.drag.reset();
    }
}

// Coming back to within the drag's threshold restores the committed state (demo 26).
void preview_drag(viewer_state& state, canvas_view view, canvas_point pointer)
{
    if (!state.drag)
    {
        return;
    }
    std::optional<move_vertex> const moved = make_drag_edit(*state.drag, view, pointer);
    if (moved)
    {
        preview_edit(state.current, *moved);
    }
    else
    {
        cancel_preview(state.current);
    }
}

void handle_pan(viewer_state& state)
{
    bool const is_pan_button =
        ImGui::IsMouseDown(ImGuiMouseButton_Middle) || ImGui::IsMouseDown(ImGuiMouseButton_Right);
    std::optional<canvas_view> const view = get_canvas_view(state);
    if (!view || !ImGui::IsItemActive() || !is_pan_button)
    {
        return;
    }
    ImVec2 const moved = ImGui::GetIO().MouseDelta;
    double const scale = get_style_scale().value;
    canvas_offset const offset{canvas_point{.x = moved.x / scale, .y = moved.y / scale}};
    if (std::optional<camera> const panned = pan_camera(*view, offset))
    {
        state.camera = *panned;
    }
}

void handle_wheel(viewer_state& state, canvas_point pointer)
{
    float const turned = ImGui::GetIO().MouseWheel;
    std::optional<canvas_view> const view = get_canvas_view(state);
    if (!view || !ImGui::IsItemHovered() || turned == 0)
    {
        return;
    }
    std::optional<camera> const zoomed = zoom_by_wheel(get_input(state.current), *view, pointer, wheel_notches{turned});
    if (zoomed)
    {
        state.camera = *zoomed;
    }
}

void handle_keys(viewer_state& state, canvas_point pointer)
{
    if (ImGui::GetIO().WantTextInput)
    {
        return;
    }
    handle_edit_keys(state);
    handle_view_keys(state);
    handle_hole_key(state, pointer);
}

void handle_edit_keys(viewer_state& state)
{
    if (ImGui::IsKeyPressed(ImGuiKey_Escape, false))
    {
        cancel_pending(state);
    }
    if (ImGui::IsKeyPressed(ImGuiKey_Delete, false))
    {
        if (ImGui::GetIO().KeyShift)
        {
            delete_selected_hole(state);
        }
        else
        {
            delete_selected_vertex(state);
        }
    }
    if (ImGui::GetIO().KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_Z))
    {
        undo_change(state);
    }
    if (ImGui::GetIO().KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_Y))
    {
        redo_change(state);
    }
}

void handle_view_keys(viewer_state& state)
{
    if (ImGui::IsKeyPressed(ImGuiKey_F, false))
    {
        fit_shape(state);
    }
    if (ImGui::IsKeyPressed(ImGuiKey_I, false))
    {
        state.labels = state.labels == id_labels::hidden ? id_labels::shown : id_labels::hidden;
    }
}

void handle_hole_key(viewer_state& state, canvas_point pointer)
{
    std::optional<canvas_view> const view = get_canvas_view(state);
    if (!view || !ImGui::IsItemHovered() || !ImGui::IsKeyPressed(ImGuiKey_H, false))
    {
        return;
    }
    end_drag(state);
    if (std::optional<add_hole> const hole = make_hole_edit(get_input(state.current), *view, pointer))
    {
        make_edit(state.current, *hole);
    }
}

// Escape cancels a drag or an armed placement, else clears the selection (viewer 22).
void cancel_pending(viewer_state& state)
{
    if (state.drag)
    {
        end_drag(state);
    }
    else if (state.placement == hole_placement::armed)
    {
        state.placement = hole_placement::idle;
    }
    else
    {
        select_element(state.current, selection{});
    }
}
}
