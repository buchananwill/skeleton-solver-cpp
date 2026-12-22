#include "canvas_parts.h"
#include "panels.h"
#include "viewer_state.h"

#include <imgui.h>
#include <skeleton_solver_demo/session.h>

namespace skeleton_solver_demo::detail
{
// Each is disabled where it would change nothing, and `add hole` arms or disarms a placement (viewer 36 and 37).
void draw_edit_buttons(viewer_state& state)
{
    if (ImGui::Button("add hole"))
    {
        bool const is_armed = state.placement == hole_placement::armed;
        state.placement = is_armed ? hole_placement::idle : hole_placement::armed;
    }
    ImGui::SameLine();
    ImGui::BeginDisabled(!can_delete_vertex(state.current));
    if (ImGui::Button("delete vertex"))
    {
        delete_selected_vertex(state);
    }
    ImGui::EndDisabled();
    ImGui::BeginDisabled(state.current.history.is_at_first_state());
    if (ImGui::Button("undo"))
    {
        undo_change(state);
    }
    ImGui::EndDisabled();
    ImGui::SameLine();
    ImGui::BeginDisabled(state.current.history.is_at_last_state());
    if (ImGui::Button("redo"))
    {
        redo_change(state);
    }
    ImGui::EndDisabled();
}

void draw_view_buttons(viewer_state& state)
{
    if (ImGui::Button("show unit size"))
    {
        show_unit_size(state);
    }
    ImGui::SameLine();
    if (ImGui::Button("fit shape"))
    {
        fit_shape(state);
    }
}
}
