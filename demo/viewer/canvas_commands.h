#pragma once

#include <optional>
#include <skeleton_solver_demo/canvas_view.h>

namespace skeleton_solver_demo
{
struct session;
struct viewer_state;
}

namespace skeleton_solver_demo::detail
{
void adopt_camera(viewer_state& state, std::optional<camera> found);
// Cancels a drag in progress.
void end_drag(viewer_state& state);
[[nodiscard]] bool can_delete_vertex(session const& shown);
// Each edit and each move in the history ends a drag first, and one that would change nothing leaves the drag as it is.
void delete_selected_vertex(viewer_state& state);
void delete_selected_hole(viewer_state& state);
// Whether a hole landed at the pointer.
bool place_hole(viewer_state& state, canvas_view view, canvas_point pointer);
void undo_change(viewer_state& state);
void redo_change(viewer_state& state);
// Nothing during a drag.
void fit_shape(viewer_state& state);
void show_unit_size(viewer_state& state);
}
