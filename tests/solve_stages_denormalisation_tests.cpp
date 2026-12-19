#include "graph_denormalisation.h"
#include "same_bits.h"
#include "solve_stages_checks.h"
#include "solve_stages_rows.h"
#include "solver_state.h"
#include "test_registry.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/normalisation.h>
#include <skeleton_solver/vector2.h>

#include <gtest/gtest.h>

#include <cstddef>
#include <utility>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::clockwise_parent_id;
using skeleton_solver::edge_id;
using skeleton_solver::graph;
using skeleton_solver::node_id;
using skeleton_solver::normalisation;
using skeleton_solver::widdershins_parent_id;

void check_denormalisation_moves_positions_and_max_offsets();
void check_denormalisation_moves_nothing_else();
void check_denormalisation_keeps_an_absent_max_offset();
void check_denormalisation_by_identity_changes_nothing();
void expect_max_offset(skeleton_solver::interior_edge const& edge, double expected);
// The square and a node at (0.5, 0.25); edge 4 has a max offset of 0.5 and edge 5 none, and the weights are 1 to 4.
[[nodiscard]] graph make_denormalisation_scene();
// Centre (10, -4) and a factor of 4 out of unit space, and 0.25 into it.
[[nodiscard]] normalisation make_denormalisation_shift_and_scale();

void add_denormalisation_rows()
{
    add_test("skeleton.solve_stages.denormalisation.positions_and_max_offsets_move",
             check_denormalisation_moves_positions_and_max_offsets);
    add_test("skeleton.solve_stages.denormalisation.bases_weights_lengths_and_ids_stay",
             check_denormalisation_moves_nothing_else);
    add_test("skeleton.solve_stages.denormalisation.absent_max_offset_stays_absent",
             check_denormalisation_keeps_an_absent_max_offset);
    add_test("skeleton.solve_stages.denormalisation.identity_changes_nothing",
             check_denormalisation_by_identity_changes_nothing);
}

graph make_denormalisation_scene()
{
    skeleton_solver::detail::solver_state state = skeleton_solver::detail::make_solver_state(make_square_boundary());
    state.graph.exterior_weights = {1, 2, 3, 4};
    node_id const inside = add_hand_node(state.graph, point(0.5, 0.25));
    add_hand_bisector(state, hand_bisector{.source = node_id{0},
                                           .clockwise_parent = clockwise_parent_id{edge_id{0}},
                                           .widdershins_parent = widdershins_parent_id{edge_id{3}},
                                           .basis = point(0.6, 0.8)});
    add_hand_bisector(state, hand_bisector{.source = inside,
                                           .clockwise_parent = clockwise_parent_id{edge_id{1}},
                                           .widdershins_parent = widdershins_parent_id{edge_id{2}},
                                           .basis = point(0, 1)});
    state.graph.interior_edges[0].max_offset = skeleton_solver::offset_time{0.5};
    return std::move(state.graph);
}

normalisation make_denormalisation_shift_and_scale()
{
    return normalisation{.centre = point(10, -4),
                         .to_unit_scale = skeleton_solver::to_unit_factor{0.25},
                         .from_unit_scale = skeleton_solver::from_unit_factor{4},
                         .degenerate_extent = false};
}

void expect_max_offset(skeleton_solver::interior_edge const& edge, double expected)
{
    if (!edge.max_offset)
    {
        ADD_FAILURE() << "no max offset where " << expected << " was expected";
        return;
    }
    EXPECT_TRUE(have_same_bits("max offset", "expected", edge.max_offset->value, expected));
}

void check_denormalisation_moves_positions_and_max_offsets()
{
    graph scene = make_denormalisation_scene();
    skeleton_solver::detail::denormalise_graph(scene, make_denormalisation_shift_and_scale());
    expect_same_vector(scene.nodes[0].position, point(10, -4), "node 0");
    expect_same_vector(scene.nodes[1].position, point(10, 4), "node 1");
    expect_same_vector(scene.nodes[2].position, point(18, 4), "node 2");
    expect_same_vector(scene.nodes[3].position, point(18, -4), "node 3");
    expect_same_vector(scene.nodes[4].position, point(12, -3), "node 4");
    expect_max_offset(scene.interior_edges[0], 2.0);
}

void check_denormalisation_keeps_an_absent_max_offset()
{
    graph scene = make_denormalisation_scene();
    skeleton_solver::detail::denormalise_graph(scene, make_denormalisation_shift_and_scale());
    EXPECT_FALSE(scene.interior_edges[1].max_offset.has_value());
}

// Bases are unit directions and the length is the largest-double sentinel; neither is a length to scale.
void check_denormalisation_moves_nothing_else()
{
    graph const before = make_denormalisation_scene();
    graph after = before;
    skeleton_solver::detail::denormalise_graph(after, make_denormalisation_shift_and_scale());
    EXPECT_EQ(after.exterior_weights, before.exterior_weights);
    EXPECT_EQ(after.num_exterior_nodes, before.num_exterior_nodes);
    expect_same_edges(after, before);
    ASSERT_EQ(after.interior_edges.size(), before.interior_edges.size());
    for (std::size_t index = 0; index < before.interior_edges.size(); ++index)
    {
        skeleton_solver::interior_edge const& kept = after.interior_edges[index];
        skeleton_solver::interior_edge const& original = before.interior_edges[index];
        EXPECT_TRUE(have_same_bits("length", "expected", kept.length.value, original.length.value));
        EXPECT_EQ(kept.clockwise_parent.value.value, original.clockwise_parent.value.value);
        EXPECT_EQ(kept.widdershins_parent.value.value, original.widdershins_parent.value.value);
        EXPECT_EQ(kept.edge_id.value, original.edge_id.value);
        EXPECT_EQ(kept.culled, original.culled);
    }
}

void check_denormalisation_by_identity_changes_nothing()
{
    graph const before = make_denormalisation_scene();
    graph after = before;
    skeleton_solver::detail::denormalise_graph(after, normalisation{});
    expect_same_graph(after, before);
    expect_max_offset(after.interior_edges[0], 0.5);
}
}
