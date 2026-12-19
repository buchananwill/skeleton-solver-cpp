#pragma once

#include <skeleton_solver/geometry_error.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/solve_result.h>

#include <optional>
#include <string_view>

// The hand-built graphs, results and expectations of the rows of skeleton.geometry.
namespace skeleton_solver_tests::detail
{
enum class completeness { complete, incomplete };

// The exterior graph of the square (0, 0), (0, 2), (2, 2), (2, 0): nodes and edges 0 to 3, one loop.
[[nodiscard]] skeleton_solver::graph make_exterior_square_graph();
// An outline of four walls and a hole of four: exterior ids 0 to 7 in the loops {0, 4} and {4, 4}.
[[nodiscard]] skeleton_solver::graph make_exterior_holed_graph();
[[nodiscard]] skeleton_solver::solve_result make_result(skeleton_solver::graph solved, completeness state);

// The sentence each kind must carry, written out as a literal.
[[nodiscard]] std::string_view expected_sentence(skeleton_solver::geometry_error_kind kind);
// Fails the row unless the result is an error of the kind expected, with that kind's sentence, or no error where none
// is expected.
void expect_geometry_outcome(std::optional<skeleton_solver::geometry_error> const& actual,
                             std::optional<skeleton_solver::geometry_error_kind> expected);
}
