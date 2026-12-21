#include "solve_stages_checks.h"

#include "same_bits.h"
#include "solver_state.h"
#include "step_failure.h"
#include "tolerance_constants.h"
#include "wavefront_link_types.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/floor_lengths.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/vector2.h>

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::detail::prepared_boundary;

[[nodiscard]] prepared_boundary make_boundary(std::vector<skeleton_solver::vector2> vertices,
                                              std::vector<skeleton_solver::loop> loops);

prepared_boundary make_square_boundary()
{
    return make_boundary({point(0, 0), point(0, 2), point(2, 2), point(2, 0)},
                         {{.start = skeleton_solver::exterior_id{0}, .count = 4}});
}

prepared_boundary make_l_boundary()
{
    return make_boundary({point(0, 0), point(0, 4), point(2, 4), point(2, 2), point(4, 2), point(4, 0)},
                         {{.start = skeleton_solver::exterior_id{0}, .count = 6}});
}

prepared_boundary make_weighted_boundary()
{
    prepared_boundary boundary = make_boundary({point(0, 0), point(0, 2), point(4, 2), point(4, -3)},
                                               {{.start = skeleton_solver::exterior_id{0}, .count = 4}});
    boundary.weights = {1, 1, 1, 0.2};
    return boundary;
}

prepared_boundary make_holed_boundary()
{
    return make_boundary(
        {point(0, 0), point(0, 6), point(6, 6), point(6, 0), point(2, 2), point(4, 2), point(4, 4), point(2, 4)},
        {{.start = skeleton_solver::exterior_id{0}, .count = 4},
         {.start = skeleton_solver::exterior_id{4}, .count = 4}});
}

skeleton_solver::edge_id add_hand_bisector(skeleton_solver::detail::solver_state& state, hand_bisector born)
{
    skeleton_solver::edge_id const id{static_cast<int>(state.graph.edges.size())};
    state.graph.edges.push_back(
        skeleton_solver::edge{.source = born.source, .target = std::nullopt, .basis = born.basis});
    state.graph.interior_edges.push_back(skeleton_solver::interior_edge{
        .edge_id = id,
        .clockwise_parent = born.clockwise_parent,
        .widdershins_parent = born.widdershins_parent,
        .length = skeleton_solver::length{skeleton_solver::detail::largest_finite_double},
        .max_offset = std::nullopt,
        .culled = false});
    state.accepted.push_back(false);
    state.wavefront.push_back(skeleton_solver::detail::wavefront_links{});
    return id;
}

skeleton_solver::detail::solver_state make_square_state_with_bisectors(int count)
{
    return make_square_state_with_bisectors(
        std::vector<skeleton_solver::vector2>(static_cast<std::size_t>(count), point(0.5, 0.5)));
}

skeleton_solver::detail::solver_state
make_square_state_with_bisectors(std::vector<skeleton_solver::vector2> const& bases)
{
    skeleton_solver::detail::solver_state state = skeleton_solver::detail::make_solver_state(make_square_boundary());
    for (skeleton_solver::vector2 const basis : bases)
    {
        add_hand_bisector(
            state,
            hand_bisector{.source = skeleton_solver::node_id{0},
                          .clockwise_parent = skeleton_solver::clockwise_parent_id{skeleton_solver::edge_id{0}},
                          .widdershins_parent = skeleton_solver::widdershins_parent_id{skeleton_solver::edge_id{3}},
                          .basis = basis});
    }
    return state;
}

skeleton_solver::node_id add_hand_node(skeleton_solver::graph& solved, skeleton_solver::vector2 position)
{
    skeleton_solver::node_id const id{static_cast<int>(solved.nodes.size())};
    solved.nodes.push_back(skeleton_solver::node{.position = position, .in_edges = {}, .out_edges = {}});
    return id;
}

void connect_hand_edge(skeleton_solver::graph& solved, skeleton_solver::edge_id id, skeleton_solver::node_id target)
{
    auto const index = static_cast<std::size_t>(id.value);
    solved.edges[index].target = target;
    auto const source = static_cast<std::size_t>(solved.edges[index].source.value);
    solved.nodes[source].out_edges.value.push_back(id);
    solved.nodes[static_cast<std::size_t>(target.value)].in_edges.value.push_back(id);
}

int target_of(skeleton_solver::graph const& solved, std::size_t index)
{
    return solved.edges[index].target.value_or(skeleton_solver::node_id{-1}).value;
}

skeleton_solver::vector2 point(double x, double y)
{
    return skeleton_solver::vector2{.x = x, .y = y};
}

skeleton_solver::node_id expect_node(skeleton_solver::detail::step_result<skeleton_solver::node_id> const& result)
{
    bool const is_node = std::holds_alternative<skeleton_solver::node_id>(result);
    EXPECT_TRUE(is_node) << "a failure where a node was expected";
    return is_node ? std::get<skeleton_solver::node_id>(result) : skeleton_solver::node_id{-1};
}

void expect_failure(skeleton_solver::detail::step_result<skeleton_solver::node_id> const& result,
                    skeleton_solver::detail::step_failure_kind expected)
{
    ASSERT_TRUE(std::holds_alternative<skeleton_solver::detail::step_failure_kind>(result))
        << "a node where a failure was expected";
    EXPECT_EQ(std::get<skeleton_solver::detail::step_failure_kind>(result), expected);
}

std::vector<int> list_ids(std::vector<skeleton_solver::edge_id> const& ids)
{
    std::vector<int> listed;
    for (skeleton_solver::edge_id const& id : ids)
    {
        listed.push_back(id.value);
    }
    return listed;
}

std::vector<skeleton_solver::edge_id> make_edge_ids(std::vector<int> const& numbers)
{
    std::vector<skeleton_solver::edge_id> ids;
    ids.reserve(numbers.size());
    std::ranges::transform(numbers, std::back_inserter(ids),
                           [](int number) { return skeleton_solver::edge_id{number}; });
    return ids;
}

void expect_bits(double actual, double expected, std::string_view what)
{
    EXPECT_TRUE(have_same_bits(what, "expected", actual, expected));
}

void expect_same_vector(skeleton_solver::vector2 actual, skeleton_solver::vector2 expected, std::string_view what)
{
    std::string const name{what};
    expect_bits(actual.x, expected.x, name + ".x");
    expect_bits(actual.y, expected.y, name + ".y");
}

void expect_same_edges(skeleton_solver::graph const& actual, skeleton_solver::graph const& expected)
{
    ASSERT_EQ(actual.edges.size(), expected.edges.size());
    for (std::size_t index = 0; index < actual.edges.size(); ++index)
    {
        EXPECT_EQ(actual.edges[index].source.value, expected.edges[index].source.value) << "source of edge " << index;
        EXPECT_EQ(target_of(actual, index), target_of(expected, index)) << "target of edge " << index;
        expect_same_vector(actual.edges[index].basis, expected.edges[index].basis, "edge " + std::to_string(index));
    }
}

void expect_same_graph(skeleton_solver::graph const& actual, skeleton_solver::graph const& expected)
{
    ASSERT_EQ(actual.nodes.size(), expected.nodes.size());
    EXPECT_EQ(actual.interior_edges.size(), expected.interior_edges.size());
    EXPECT_EQ(actual.num_exterior_nodes, expected.num_exterior_nodes);
    for (std::size_t index = 0; index < actual.nodes.size(); ++index)
    {
        expect_same_vector(actual.nodes[index].position, expected.nodes[index].position,
                           "node " + std::to_string(index));
        EXPECT_EQ(list_ids(actual.nodes[index].in_edges.value), list_ids(expected.nodes[index].in_edges.value))
            << "in-edges of node " << index;
        EXPECT_EQ(list_ids(actual.nodes[index].out_edges.value), list_ids(expected.nodes[index].out_edges.value))
            << "out-edges of node " << index;
    }
    expect_same_edges(actual, expected);
}

prepared_boundary make_boundary(std::vector<skeleton_solver::vector2> vertices,
                                std::vector<skeleton_solver::loop> loops)
{
    std::vector<double> const weights(vertices.size(), 1.0);
    return prepared_boundary{.normalisation = {},
                             .loops = std::move(loops),
                             .loop_maps = {},
                             .vertices = std::move(vertices),
                             .weights = weights,
                             .diagnostics = {},
                             .perceptual_floor = skeleton_solver::perceptual_floor_length{1e-6}};
}
}
