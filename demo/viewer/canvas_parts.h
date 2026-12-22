#pragma once

#include "viewer_layout.h"
#include "viewer_state.h"

#include <skeleton_solver/strong_value.h>

#include <optional>
#include <skeleton_solver_demo/canvas_view.h>
#include <skeleton_solver_demo/edit.h>
#include <skeleton_solver_demo/session.h>

namespace skeleton_solver_demo
{
struct canvas_drawing;
}

namespace skeleton_solver_demo::detail
{
// A position in Dear ImGui's units, which the display's scale turns into canvas points (viewer 25).
using window_position = skeleton_solver::strong_value<struct window_position_tag, canvas_point>;

[[nodiscard]] canvas_point get_canvas_point(window_position at, screen_origin origin, display_scale scale);
// Nothing until a camera is framed.
[[nodiscard]] std::optional<canvas_view> get_canvas_view(viewer_state const& state);

// The pointer's and the keys' work on the canvas, whose item is the one last submitted.
void handle_canvas_input(viewer_state& state);
void paint_canvas(canvas_drawing const& drawing, screen_origin origin, canvas_size size, display_scale scale);

// Cancels a drag in progress, so that a command from a key or a button works on the committed input.
void end_drag(viewer_state& state);
// The deletion that Delete and its button make, or nothing where the selection is no input vertex.
[[nodiscard]] std::optional<delete_vertex> find_vertex_deletion(session const& shown);
[[nodiscard]] bool can_delete_vertex(session const& shown);
void delete_selected_vertex(viewer_state& state);
void delete_selected_hole(viewer_state& state);
void undo_change(viewer_state& state);
void redo_change(viewer_state& state);
void fit_shape(viewer_state& state);
void show_unit_size(viewer_state& state);
}
