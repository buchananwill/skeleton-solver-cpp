#include "canvas_commands.h"
#include "disableable_button.h"
#include "panels.h"
#include "viewer_state.h"

#include <imgui.h>
#include <skeleton_solver_demo/session.h>

namespace skeleton_solver_demo::detail
{
// `add hole` arms or disarms a placement, and each of the others is disabled where it would change nothing (viewer 36
// and 37).
void draw_edit_buttons(viewer_state& state)
{
    if (ImGui::Button("add hole"))
    {
        bool const is_armed = state.placement == hole_placement::armed;
        state.placement = is_armed ? hole_placement::idle : hole_placement::armed;
    }
    ImGui::SameLine();
    if (draw_disableable_button("delete vertex",
                                can_delete_vertex(state.current) ? button_state::enabled : button_state::disabled))
    {
        delete_selected_vertex(state);
    }
    if (draw_disableable_button("undo", state.current.history.is_at_first_state() ? button_state::disabled
                                                                                  : button_state::enabled))
    {
        undo_change(state);
    }
    ImGui::SameLine();
    if (draw_disableable_button("redo", state.current.history.is_at_last_state() ? button_state::disabled
                                                                                 : button_state::enabled))
    {
        redo_change(state);
    }
}
}
