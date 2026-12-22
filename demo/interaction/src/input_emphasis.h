#pragma once

#include "shown_result.h"

#include <optional>
#include <skeleton_solver_demo/canvas_drawing.h>
#include <skeleton_solver_demo/selection.h>

namespace skeleton_solver_demo::detail
{
// The halo of an input element (canvas 10): selected by itself, by its loop for an edge, or by the node or edge that
// the shown solve gives it.
[[nodiscard]] emphasis get_edge_emphasis(std::optional<shown_solve> solve, selection const& selected, loop_edge drawn);
[[nodiscard]] emphasis get_vertex_emphasis(std::optional<shown_solve> solve, selection const& selected,
                                           loop_vertex drawn);
}
