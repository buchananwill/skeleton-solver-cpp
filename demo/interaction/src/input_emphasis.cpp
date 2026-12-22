#include "input_emphasis.h"

#include "selection_emphasis.h"
#include "shown_result.h"
#include "solved_elements.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/stepped_solve_result.h>

#include <optional>
#include <skeleton_solver_demo/canvas_drawing.h>
#include <skeleton_solver_demo/selection.h>

namespace skeleton_solver_demo::detail
{
emphasis get_edge_emphasis(std::optional<shown_solve> solve, selection const& selected, loop_edge drawn)
{
    std::optional<skeleton_solver::edge_id> const solved =
        solve ? find_solved_edge(solve->stepped.get().result, drawn) : std::nullopt;
    return get_emphasis(selected, drawn.loop, drawn, solved);
}

// A selected exterior node is shown on its vertex's handle, as it has no dot of its own.
emphasis get_vertex_emphasis(std::optional<shown_solve> solve, selection const& selected, loop_vertex drawn)
{
    std::optional<solved_vertex> const solved =
        solve ? find_solved_vertex(solve->stepped.get().result, drawn) : std::nullopt;
    return get_emphasis(selected, drawn, solved ? solved->node : std::nullopt);
}
}
