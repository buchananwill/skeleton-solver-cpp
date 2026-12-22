#include "canvas_keys.h"

#include "canvas_commands.h"
#include "canvas_mapping.h"
#include "key_focus.h"
#include "viewer_state.h"

#include <imgui.h>
#include <optional>
#include <skeleton_solver_demo/canvas_drawing.h>
#include <skeleton_solver_demo/canvas_view.h>
#include <skeleton_solver_demo/selection.h>
#include <skeleton_solver_demo/session.h>

namespace skeleton_solver_demo::detail
{
void handle_edit_keys(viewer_state& state);
void handle_delete_key(viewer_state& state);
void handle_view_keys(viewer_state& state);
void handle_hole_key(viewer_state& state, canvas_point pointer);
void cancel_pending(viewer_state& state);

void handle_canvas_keys(viewer_state& state, canvas_point pointer)
{
    if (!may_keys_act())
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
        handle_delete_key(state);
    }
    bool const is_undo = ImGui::GetIO().KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_Z);
    if (is_undo)
    {
        undo_change(state);
    }
    bool const is_redo = ImGui::GetIO().KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_Y);
    if (is_redo)
    {
        redo_change(state);
    }
}

void handle_delete_key(viewer_state& state)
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
    bool const is_asked = ImGui::IsItemHovered() && ImGui::IsKeyPressed(ImGuiKey_H, false);
    if (view && is_asked)
    {
        place_hole(state, *view, pointer);
    }
}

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
