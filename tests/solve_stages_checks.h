#pragma once

#include "boundary.h"
#include "solver_state.h"
#include "step_failure.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/vector2.h>

#include <cstddef>
#include <string_view>
#include <variant>
#include <vector>

// The hand-written states and checks of the stage rows of skeleton.solve_stages.
namespace skeleton_solver_tests::detail
{
// The prepared boundaries are tables written out by hand, with the perceptual floor 1e-6.
[[nodiscard]] skeleton_solver::detail::prepared_boundary make_square_boundary(); // (0, 0), (0, 2), (2, 2), (2, 0)
[[nodiscard]] skeleton_solver::detail::prepared_boundary
make_l_boundary(); // (0, 0), (0, 4), (2, 4), (2, 2), (4, 2), (4, 0)
// An outline (0, 0), (0, 6), (6, 6), (6, 0), then a hole (2, 2), (4, 2), (4, 4), (2, 4): loops 0..3 and 4..7.
[[nodiscard]] skeleton_solver::detail::prepared_boundary make_holed_boundary();
// A convex quadrilateral (0, 0), (0, 2), (4, 2), (4, -3) whose last wall has the weight 0.2 and the others 1.
[[nodiscard]] skeleton_solver::detail::prepared_boundary make_weighted_boundary();

[[nodiscard]] skeleton_solver::detail::prepared_boundary make_boundary(std::vector<skeleton_solver::vector2> vertices,
                                                                       std::vector<skeleton_solver::loop> loops);

struct hand_bisector
{
    skeleton_solver::node_id source;
    skeleton_solver::clockwise_parent_id clockwise_parent;
    skeleton_solver::widdershins_parent_id widdershins_parent;
    skeleton_solver::vector2 basis;
};

// Appends one interior edge, its slots and its acceptance by hand, and gives its id.
skeleton_solver::edge_id add_hand_bisector(skeleton_solver::detail::solver_state& state, hand_bisector born);
// The square's state with `count` bisectors of ids 4 on, each from node 0 between walls 0 and 3.
[[nodiscard]] skeleton_solver::detail::solver_state make_square_state_with_bisectors(int count);
// Appends a node at `position` by hand and gives its id.
skeleton_solver::node_id add_hand_node(skeleton_solver::graph& solved, skeleton_solver::vector2 position);

// Gives an added edge its target, and so the target's in-edges and the source's out-edges.
void connect_hand_edge(skeleton_solver::graph& solved, skeleton_solver::edge_id id, skeleton_solver::node_id target);

// Fails the row, naming what the step result held instead.
void fail_wrong_alternative(std::string_view what);
void expect_failure_kind(skeleton_solver::detail::step_failure_kind actual,
                         skeleton_solver::detail::step_failure_kind expected);

// The value a step result holds; where it holds a failure, the row fails and `failed` comes back.
template <typename Value>
[[nodiscard]] Value expect_value(skeleton_solver::detail::step_result<Value> const& result, Value failed)
{
    if (!std::holds_alternative<Value>(result))
    {
        fail_wrong_alternative("a failure where a value was expected");
        return failed;
    }
    return std::get<Value>(result);
}

template <typename Value>
void expect_failure(skeleton_solver::detail::step_result<Value> const& result,
                    skeleton_solver::detail::step_failure_kind expected)
{
    if (!std::holds_alternative<skeleton_solver::detail::step_failure_kind>(result))
    {
        fail_wrong_alternative("a value where a failure was expected");
        return;
    }
    expect_failure_kind(std::get<skeleton_solver::detail::step_failure_kind>(result), expected);
}

// The node an edge runs to, or -1 where it has none yet.
[[nodiscard]] int target_of(skeleton_solver::graph const& solved, std::size_t index);
[[nodiscard]] skeleton_solver::vector2 point(double x, double y);
[[nodiscard]] std::vector<int> list_ids(std::vector<skeleton_solver::edge_id> const& ids);
[[nodiscard]] std::vector<skeleton_solver::edge_id> make_edge_ids(std::vector<int> const& numbers);
void expect_bits(double actual, double expected, std::string_view what);
void expect_same_vector(skeleton_solver::vector2 actual, skeleton_solver::vector2 expected, std::string_view what);
// Every edge's source, target and basis.
void expect_same_edges(skeleton_solver::graph const& actual, skeleton_solver::graph const& expected);
void expect_same_graph(skeleton_solver::graph const& actual, skeleton_solver::graph const& expected);
}
