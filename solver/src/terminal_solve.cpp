#include "fp_guard.h"

#include "terminal_solve.h"

#include "edge_queries.h"
#include "fusion_probe.h"
#include "fusion_probe_definition.h"
#include "geometry_roles.h"
#include "skeleton_solver/element_ids.h"
#include "skeleton_solver/graph.h"
#include "skeleton_solver/strong_value.h"
#include "skeleton_solver/vector2.h"
#include "terminal_ladder.h"
#include "tolerances.h"
#include "vector_math.h"

#include <array>
#include <cmath>
#include <cstddef>
#include <optional>
#include <span>
#include <vector>

namespace skeleton_solver::detail
{
using wall_offset = strong_value<struct wall_offset_tag, double>; // n . A
using matrix3_rows = std::array<matrix3_row, 3>;

// One supporting line, n . P - w * t = n . A.
struct wall_line
{
    matrix3_row row{};
    wall_offset offset;
};

using wall_lines = std::array<wall_line, 3>;

[[nodiscard]] double determinant3(matrix3_row row0, matrix3_row row1, matrix3_row row2);
// solveTerminalPoint: absent where the determinant is within its rounding bound.
[[nodiscard]] std::optional<terminal_solution> solve_terminal_point(graph const& solved,
                                                                    std::array<exterior_id, 3> parents);
[[nodiscard]] wall_line make_wall_line(graph const& solved, exterior_id parent);
[[nodiscard]] matrix3_rows read_rows(wall_lines const& lines);
// The three equations with the column replaced by the right-hand sides, as Cramer's rule has it.
[[nodiscard]] matrix3_rows replace_column(wall_lines const& lines, std::size_t column);
[[nodiscard]] double solve_column(wall_lines const& lines, std::size_t column, double determinant);
[[nodiscard]] terminal_offset_bound compute_offset_rounding_bound(matrix3_rows offset_rows,
                                                                  denominator_triple_sum denominator,
                                                                  offset_time offset, cramer_determinant determinant);

SKELETON_SOLVER_DEFINE_FUSION_PROBE(terminal_solve_avoids_fusion)

double determinant3(matrix3_row row0, matrix3_row row1, matrix3_row row2)
{
    return row0[0] * (row1[1] * row2[2] - row1[2] * row2[1]) - row0[1] * (row1[0] * row2[2] - row1[2] * row2[0])
           + row0[2] * (row1[0] * row2[1] - row1[1] * row2[0]);
}

std::optional<terminal_solution> solve_terminal_point(graph const& solved, std::array<exterior_id, 3> parents)
{
    wall_lines const lines{make_wall_line(solved, parents[0]), make_wall_line(solved, parents[1]),
                           make_wall_line(solved, parents[2])};
    matrix3_rows const rows = read_rows(lines);
    double const determinant = determinant3(rows[0], rows[1], rows[2]);
    double const denominator_sum = compute_determinant3_triple_sum(rows[0], rows[1], rows[2]);
    if (std::fabs(determinant) <= compute_determinant3_rounding_bound(denominator_sum))
    {
        return std::nullopt;
    }
    vector2 const position{.x = solve_column(lines, 0, determinant), .y = solve_column(lines, 1, determinant)};
    offset_time const offset{solve_column(lines, 2, determinant)};
    return terminal_solution{.position = position,
                             .offset = offset,
                             .offset_rounding_bound = compute_offset_rounding_bound(
                                 replace_column(lines, 2), denominator_triple_sum{denominator_sum}, offset,
                                 cramer_determinant{determinant})};
}

std::optional<terminal_solution> solve_terminal_triangle(graph const& solved, std::span<edge_id const> ids)
{
    std::vector<exterior_id> const parents = find_distinct_parents(solved, ids);
    if (parents.size() != 3)
    {
        return std::nullopt;
    }
    std::optional<terminal_solution> const solution =
        solve_terminal_point(solved, std::array<exterior_id, 3>{parents[0], parents[1], parents[2]});
    if (!solution.has_value())
    {
        return std::nullopt;
    }
    // A sign detector and not a division guard: only an offset negative beyond its own rounding means outward normals.
    bool const is_negative_beyond_noise =
        solution->offset.value < 0 && -solution->offset.value > solution->offset_rounding_bound.value;
    if (is_negative_beyond_noise)
    {
        return std::nullopt;
    }
    return solution;
}

wall_line make_wall_line(graph const& solved, exterior_id parent)
{
    vector2 const normal = rotate_clockwise_90(get_wall_basis(solved, parent).value);
    return wall_line{.row = {normal.x, normal.y, -get_weight(solved, parent)},
                     .offset = wall_offset{dot(normal, get_source_position(solved, to_edge_id(parent)))}};
}

matrix3_rows read_rows(wall_lines const& lines)
{
    return matrix3_rows{lines[0].row, lines[1].row, lines[2].row};
}

matrix3_rows replace_column(wall_lines const& lines, std::size_t column)
{
    matrix3_rows replaced = read_rows(lines);
    for (std::size_t index = 0; index < replaced.size(); ++index)
    {
        replaced[index][column] = lines[index].offset.value;
    }
    return replaced;
}

double solve_column(wall_lines const& lines, std::size_t column, double determinant)
{
    matrix3_rows const replaced = replace_column(lines, column);
    return determinant3(replaced[0], replaced[1], replaced[2]) / determinant;
}

terminal_offset_bound compute_offset_rounding_bound(matrix3_rows offset_rows, denominator_triple_sum denominator,
                                                    offset_time offset, cramer_determinant determinant)
{
    return terminal_offset_bound{compute_cramer_quotient_rounding_bound(
        numerator_triple_sum{compute_determinant3_triple_sum(offset_rows[0], offset_rows[1], offset_rows[2])},
        denominator, cramer_quotient{offset.value}, determinant)};
}
}

#include "fp_guard_end.h"
