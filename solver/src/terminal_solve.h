#pragma once

#include "skeleton_solver/element_ids.h"
#include "skeleton_solver/graph.h"
#include "skeleton_solver/strong_value.h"
#include "skeleton_solver/vector2.h"

#include <optional>
#include <span>

// algorithm-termination-cases.ts: the closed-form solve of three offset lines.
namespace skeleton_solver::detail
{
using terminal_offset_bound = strong_value<struct terminal_offset_bound_tag, double>;

// TerminalSolution, less its position budget.
struct terminal_solution
{
    vector2 position;
    offset_time offset;                          // the wavefront clock at which the three lines meet
    terminal_offset_bound offset_rounding_bound; // offsetRoundingBound
};

// solveTerminalTriangle: absent without exactly three distinct parents, where the determinant is within its rounding
// bound, and at a negative offset beyond its own.
[[nodiscard]] std::optional<terminal_solution> solve_terminal_triangle(graph const& solved,
                                                                       std::span<edge_id const> ids);
}
