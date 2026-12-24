#pragma once

#include "boundary.h"
#include "solver_state.h"
#include "step_failure.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/vector2.h>

#include <algorithm>
#include <concepts>
#include <cstddef>
#include <iterator>
#include <limits>
#include <optional>
#include <string_view>
#include <variant>
#include <vector>

namespace skeleton_solver::detail
{
struct bisection;
}

// The hand-written states and checks of the stage rows of skeleton.solve_stages.
namespace skeleton_solver_tests::detail
{
inline constexpr double not_a_number = std::numeric_limits<double>::quiet_NaN();
inline constexpr double positive_infinity = std::numeric_limits<double>::infinity();
// The component of a unit vector along a diagonal, as the unit-length bases of a right-angled corner have it.
inline constexpr double diagonal_unit = 0.7071067811865476;

[[nodiscard]] std::vector<skeleton_solver::vector2> make_square_outline(); // (0, 0), (0, 2), (2, 2), (2, 0)
[[nodiscard]] std::vector<skeleton_solver::vector2> make_l_outline(); // (0, 0), (0, 4), (2, 4), (2, 2), (4, 2), (4, 0)
[[nodiscard]] std::vector<skeleton_solver::vector2> make_quadrilateral_outline(); // (0, 0), (0, 2), (4, 2), (4, -3)
[[nodiscard]] std::vector<skeleton_solver::vector2> make_holed_square_outline();  // (0, 0), (0, 6), (6, 6), (6, 0)
[[nodiscard]] std::vector<skeleton_solver::vector2> make_square_hole();           // (2, 2), (4, 2), (4, 4), (2, 4)

// The prepared boundaries are tables written out by hand, with the perceptual floor 1e-6.
[[nodiscard]] skeleton_solver::detail::prepared_boundary make_square_boundary();
[[nodiscard]] skeleton_solver::detail::prepared_boundary make_l_boundary();
// An outline (0, 0), (0, 6), (6, 6), (6, 0), then a hole (2, 2), (4, 2), (4, 4), (2, 4): loops 0..3 and 4..7.
[[nodiscard]] skeleton_solver::detail::prepared_boundary make_holed_boundary();
// The convex quadrilateral, whose last wall has the weight 0.2 and the others 1.
[[nodiscard]] skeleton_solver::detail::prepared_boundary make_weighted_boundary();

[[nodiscard]] skeleton_solver::detail::prepared_boundary make_boundary(std::vector<skeleton_solver::vector2> vertices,
                                                                       std::vector<skeleton_solver::loop> loops);
// The same with a weight for each wall, in place of 1 for them all.
[[nodiscard]] skeleton_solver::detail::prepared_boundary make_boundary(std::vector<skeleton_solver::vector2> vertices,
                                                                       std::vector<skeleton_solver::loop> loops,
                                                                       std::vector<double> weights);
// Eight vertices: an outline of four, loops 0..3, then a hole of four, loops 4..7.
[[nodiscard]] skeleton_solver::detail::prepared_boundary
make_holed_quad_boundary(std::vector<skeleton_solver::vector2> vertices);

[[nodiscard]] skeleton_solver::graph make_scene_with_wall_basis(skeleton_solver::graph scene,
                                                                skeleton_solver::exterior_id wall,
                                                                skeleton_solver::vector2 basis);

// A bisector born at the square's node 0 between walls 0 and 3.
[[nodiscard]] skeleton_solver::detail::bisection make_corner_bisection();

struct hand_bisector
{
    skeleton_solver::node_id source;
    skeleton_solver::clockwise_parent_id clockwise_parent;
    skeleton_solver::widdershins_parent_id widdershins_parent;
    skeleton_solver::vector2 basis;
};

// Appends one interior edge, its slots and its acceptance by hand, and gives its id.
skeleton_solver::edge_id add_hand_bisector(skeleton_solver::detail::solver_state& state, hand_bisector born);
// A bisector from node 0 between walls 0 and 3.
[[nodiscard]] hand_bisector make_vertex_zero_bisector(skeleton_solver::vector2 basis);
// The square's state with `count` bisectors of ids 4 on, each from node 0 between walls 0 and 3.
[[nodiscard]] skeleton_solver::detail::solver_state make_square_state_with_bisectors(int count);
// The same, with one bisector for each basis.
[[nodiscard]] skeleton_solver::detail::solver_state
make_square_state_with_bisectors(std::vector<skeleton_solver::vector2> const& bases);
// Appends a node at `position` by hand and gives its id.
skeleton_solver::node_id add_hand_node(skeleton_solver::graph& solved, skeleton_solver::vector2 position);

// Marks an edge accepted by hand.
void accept_hand_edge(skeleton_solver::detail::solver_state& state, skeleton_solver::edge_id id);

// Gives an added edge its target, and so the target's in-edges and the source's out-edges.
void connect_hand_edge(skeleton_solver::graph& solved, skeleton_solver::edge_id id, skeleton_solver::node_id target);

void fail_wrong_alternative(std::string_view what);
void expect_failure_kind(skeleton_solver::detail::step_failure_kind actual,
                         skeleton_solver::detail::step_failure_kind expected);

// The value a step result holds; where it holds a failure, the row fails and the value is -1.
template <typename Value>
[[nodiscard]] Value expect_value(skeleton_solver::detail::step_result<Value> const& result)
{
    if (!std::holds_alternative<Value>(result))
    {
        fail_wrong_alternative("a failure where a value was expected");
        return Value{-1};
    }
    return std::get<Value>(result);
}

// The values a step result of a vector holds; where it holds a failure, the row fails and the vector is empty.
template <typename Element>
[[nodiscard]] std::vector<Element>
expect_values(skeleton_solver::detail::step_result<std::vector<Element>> const& result)
{
    if (!std::holds_alternative<std::vector<Element>>(result))
    {
        fail_wrong_alternative("a failure where values were expected");
        return {};
    }
    return std::get<std::vector<Element>>(result);
}

// The value a step result holds, or nothing where it holds a failure, which fails the row.
template <typename Value>
[[nodiscard]] std::optional<Value> expect_some(skeleton_solver::detail::step_result<Value> const& result)
{
    if (!std::holds_alternative<Value>(result))
    {
        fail_wrong_alternative("a failure where a value was expected");
        return std::nullopt;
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

// Each group's ids as numbers, the ids of a group being what `read_ids` gives for it.
template <typename Group, typename ReadIds>
    requires std::invocable<ReadIds, Group const&>
[[nodiscard]] std::vector<std::vector<int>> list_id_groups(std::vector<Group> const& groups, ReadIds read_ids)
{
    std::vector<std::vector<int>> listed;
    std::ranges::transform(groups, std::back_inserter(listed),
                           [&read_ids](Group const& group) { return list_ids(read_ids(group)); });
    return listed;
}
void expect_bits(double actual, double expected, std::string_view what);
void expect_same_vector(skeleton_solver::vector2 actual, skeleton_solver::vector2 expected, std::string_view what);
void expect_vector_near(skeleton_solver::vector2 actual, skeleton_solver::vector2 expected, double tolerance,
                        std::string_view what);
// Every edge's source, target and basis.
void expect_same_edges(skeleton_solver::graph const& actual, skeleton_solver::graph const& expected);
// Every field of every interior edge but the max offset, which denormalisation moves.
void expect_same_interior_edges(skeleton_solver::graph const& actual, skeleton_solver::graph const& expected);
void expect_same_graph(skeleton_solver::graph const& actual, skeleton_solver::graph const& expected);
[[nodiscard]] skeleton_solver::detail::solver_state
make_state_with_wall_basis(skeleton_solver::detail::solver_state scene, skeleton_solver::exterior_id wall,
                           skeleton_solver::vector2 basis);
// The holed boundary with a weight for each wall, in place of 1 for them all.
[[nodiscard]] skeleton_solver::detail::prepared_boundary make_holed_boundary(std::vector<double> weights);
// A refusal of the expected kind, or none where none is expected.
void expect_optional_failure_kind(std::optional<skeleton_solver::detail::step_failure_kind> actual,
                                  std::optional<skeleton_solver::detail::step_failure_kind> expected);
}
