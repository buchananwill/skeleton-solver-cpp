#pragma once

#include <skeleton_solver/geometry_error.h>

#include <optional>
#include <string_view>
#include <variant>

namespace skeleton_solver
{
struct graph;
struct solve_result;
}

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
[[nodiscard]] std::string_view get_expected_sentence(skeleton_solver::geometry_error_kind kind);
// Fails the row unless the result is an error of the kind expected, with that kind's sentence, or no error where none
// is expected.
void expect_geometry_outcome(std::optional<skeleton_solver::geometry_error> const& actual,
                             std::optional<skeleton_solver::geometry_error_kind> expected);

// The error an entry's outcome holds, or none where it holds its value.
template <typename Outcome>
[[nodiscard]] std::optional<skeleton_solver::geometry_error> read_error(Outcome const& outcome)
{
    if (!std::holds_alternative<skeleton_solver::geometry_error>(outcome))
    {
        return std::nullopt;
    }
    return std::get<skeleton_solver::geometry_error>(outcome);
}
}
