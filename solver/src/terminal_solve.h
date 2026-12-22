#pragma once

#include "skeleton_solver/element_ids.h"
#include "skeleton_solver/strong_value.h"
#include "skeleton_solver/vector2.h"
#include "tolerances.h"

#include <array>
#include <optional>
#include <span>

// algorithm-termination-cases.ts: the closed-form solve of three offset lines.
namespace skeleton_solver
{
struct graph;

namespace detail
{
using matrix3_rows = std::array<matrix3_row, 3>;
using terminal_offset = strong_value<struct terminal_offset_tag, double>;
using terminal_offset_bound = strong_value<struct terminal_offset_bound_tag, double>;

// TerminalSolution, less its position budget.
struct terminal_solution
{
    vector2 position;
    terminal_offset offset;                      // the wavefront clock at which the three lines meet
    terminal_offset_bound offset_rounding_bound; // offsetRoundingBound
};

[[nodiscard]] double determinant3(matrix3_rows rows); // determinant3
// solveTerminalPoint: absent where the determinant is within its rounding bound.
[[nodiscard]] std::optional<terminal_solution> solve_terminal_point(graph const& solved,
                                                                    std::array<exterior_id, 3> parents);
// solveTerminalTriangle: absent too without exactly three distinct parents, and at a negative offset beyond its bound.
[[nodiscard]] std::optional<terminal_solution> solve_terminal_triangle(graph const& solved,
                                                                       std::span<edge_id const> ids);
}
}
