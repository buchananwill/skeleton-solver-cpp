#include "edge_queries.h"
#include "exterior_graph.h"
#include "graph_edits.h"
#include "ray.h"
#include "same_bits.h"
#include "solve_stages_rows.h"
#include "solver_state.h"
#include "stage_states.h"
#include "step_failure.h"
#include "test_registry.h"
#include "tolerances.h"
#include "wavefront_member.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/floor_lengths.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/vector2.h>

#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <set>
#include <string>
#include <string_view>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::edge_id;
using skeleton_solver::exterior_id;
using skeleton_solver::graph;
using skeleton_solver::node_id;
using skeleton_solver::vector2;
using skeleton_solver::detail::edge_rank;
using skeleton_solver::detail::prepared_boundary;
using skeleton_solver::detail::solver_state;
using skeleton_solver::detail::step_failure_kind;

struct expected_ring
{
    std::vector<vector2> positions;
    std::vector<vector2> bases; // of edge i, from node i
    std::vector<int> targets;   // of edge i
};

void check_exterior_graph(graph const& built, expected_ring const& expected);
void check_copied_tables(graph const& built, prepared_boundary const& boundary);
void check_square_graph();
void check_l_graph();
void check_two_loops();
void check_tolerances();
void check_fresh_state();
void check_edge_ranks();
void check_merged_birth_rank();
void check_l_vertex_reflex();
void check_square_vertex_not_reflex();
void check_weighted_defect_reflex();
void check_zero_dot_not_reflex();
void check_readers();
void check_failure_sentences();
[[nodiscard]] hand_bisector make_bisector(int source, int clockwise_wall, int widdershins_wall, vector2 basis);

void add_state_rows()
{
    add_test("skeleton.solve_stages.state.exterior_graph_square", check_square_graph);
    add_test("skeleton.solve_stages.state.exterior_graph_l", check_l_graph);
    add_test("skeleton.solve_stages.state.two_loops_wrap_per_loop", check_two_loops);
    add_test("skeleton.solve_stages.state.tolerances_derived_once", check_tolerances);
    add_test("skeleton.solve_stages.state.fresh_state", check_fresh_state);
    add_test("skeleton.solve_stages.state.edge_ranks", check_edge_ranks);
    add_test("skeleton.solve_stages.state.edge_rank_of_merged_birth_is_primary", check_merged_birth_rank);
    add_test("skeleton.solve_stages.state.is_reflex.l_vertex_3", check_l_vertex_reflex);
    add_test("skeleton.solve_stages.state.is_reflex.square_vertex_0", check_square_vertex_not_reflex);
    add_test("skeleton.solve_stages.state.is_reflex.weighted_defect", check_weighted_defect_reflex);
    add_test("skeleton.solve_stages.state.is_reflex.zero_dot", check_zero_dot_not_reflex);
    add_test("skeleton.solve_stages.state.readers", check_readers);
    add_test("skeleton.solve_stages.state.failure_sentences_distinct", check_failure_sentences);
}

void check_exterior_node(graph const& built, expected_ring const& expected, std::size_t index);

void check_exterior_graph(graph const& built, expected_ring const& expected)
{
    ASSERT_EQ(built.nodes.size(), expected.positions.size());
    ASSERT_EQ(built.edges.size(), expected.positions.size());
    EXPECT_TRUE(built.interior_edges.empty());
    EXPECT_EQ(built.num_exterior_nodes, static_cast<int>(expected.positions.size()));
    for (std::size_t index = 0; index < expected.positions.size(); ++index)
    {
        check_exterior_node(built, expected, index);
    }
}

// An edge arrives at the node its target names, and each node's in-edges are those, ascending.
void check_exterior_node(graph const& built, expected_ring const& expected, std::size_t index)
{
    std::string const name = "edge " + std::to_string(index);
    expect_same_vector(built.nodes[index].position, expected.positions[index], "node " + std::to_string(index));
    EXPECT_EQ(built.edges[index].source.value, static_cast<int>(index)) << name;
    EXPECT_EQ(target_of(built, index), expected.targets[index]) << name;
    expect_same_vector(built.edges[index].basis, expected.bases[index], name);
    EXPECT_EQ(list_ids(built.nodes[index].out_edges.value), std::vector<int>{static_cast<int>(index)}) << name;
    std::vector<int> arriving;
    for (std::size_t other = 0; other < expected.targets.size(); ++other)
    {
        if (expected.targets[other] == static_cast<int>(index))
        {
            arriving.push_back(static_cast<int>(other));
        }
    }
    EXPECT_EQ(list_ids(built.nodes[index].in_edges.value), arriving) << "in-edges of node " << index;
}

void check_copied_tables(graph const& built, prepared_boundary const& boundary);
void check_square_graph();
void check_l_graph();
void check_two_loops();
void check_tolerances();
void check_fresh_state();
void check_edge_ranks();
void check_merged_birth_rank();
void check_l_vertex_reflex();
void check_square_vertex_not_reflex();
void check_weighted_defect_reflex();
void check_zero_dot_not_reflex();
void check_readers();
void check_failure_sentences();
[[nodiscard]] hand_bisector make_bisector(int source, int clockwise_wall, int widdershins_wall, vector2 basis);

void add_state_rows()
{
    add_test("skeleton.solve_stages.state.exterior_graph_square", check_square_graph);
    add_test("skeleton.solve_stages.state.exterior_graph_l", check_l_graph);
    add_test("skeleton.solve_stages.state.two_loops_wrap_per_loop", check_two_loops);
    add_test("skeleton.solve_stages.state.tolerances_derived_once", check_tolerances);
    add_test("skeleton.solve_stages.state.fresh_state", check_fresh_state);
    add_test("skeleton.solve_stages.state.edge_ranks", check_edge_ranks);
    add_test("skeleton.solve_stages.state.edge_rank_of_merged_birth_is_primary", check_merged_birth_rank);
    add_test("skeleton.solve_stages.state.is_reflex.l_vertex_3", check_l_vertex_reflex);
    add_test("skeleton.solve_stages.state.is_reflex.square_vertex_0", check_square_vertex_not_reflex);
    add_test("skeleton.solve_stages.state.is_reflex.weighted_defect", check_weighted_defect_reflex);
    add_test("skeleton.solve_stages.state.is_reflex.zero_dot", check_zero_dot_not_reflex);
    add_test("skeleton.solve_stages.state.readers", check_readers);
    add_test("skeleton.solve_stages.state.failure_sentences_distinct", check_failure_sentences);
}

// An edge arrives at the node its target names, and each node's in-edges are those ascending.
void check_exterior_graph(graph const& built, expected_ring const& expected)
{
    ASSERT_EQ(built.nodes.size(), expected.positions.size());
    ASSERT_EQ(built.edges.size(), expected.positions.size());
    EXPECT_TRUE(built.interior_edges.empty());
    EXPECT_EQ(built.num_exterior_nodes, static_cast<int>(expected.positions.size()));
    for (std::size_t index = 0; index < expected.positions.size(); ++index)
    {
        std::string const name = "edge " + std::to_string(index);
        expect_same_vector(built.nodes[index].position, expected.positions[index], "node " + std::to_string(index));
        EXPECT_EQ(built.edges[index].source.value, static_cast<int>(index)) << name;
        ASSERT_TRUE(built.edges[index].target.has_value()) << name;
        EXPECT_EQ(built.edges[index].target->value, expected.targets[index]) << name;
        expect_same_vector(built.edges[index].basis, expected.bases[index], name);
        EXPECT_EQ(list_ids(built.nodes[index].out_edges.value), std::vector<int>{static_cast<int>(index)}) << name;
        std::vector<int> arriving;
        for (std::size_t other = 0; other < expected.targets.size(); ++other)
        {
            if (expected.targets[other] == static_cast<int>(index))
            {
                arriving.push_back(static_cast<int>(other));
            }
        }
        EXPECT_EQ(list_ids(built.nodes[index].in_edges.value), arriving) << "in-edges of node " << index;
    }
}

void check_copied_tables(graph const& built, prepared_boundary const& boundary)
{
    EXPECT_EQ(built.exterior_weights, boundary.weights);
    ASSERT_EQ(built.loops.size(), boundary.loops.size());
    for (std::size_t index = 0; index < built.loops.size(); ++index)
    {
        EXPECT_EQ(built.loops[index].start.value, boundary.loops[index].start.value) << "loop " << index;
        EXPECT_EQ(built.loops[index].count, boundary.loops[index].count) << "loop " << index;
    }
}

void check_square_graph()
{
    prepared_boundary const boundary = make_square_boundary();
    graph const built = skeleton_solver::detail::make_exterior_graph(boundary);
    check_exterior_graph(built, expected_ring{.positions = {point(0, 0), point(0, 2), point(2, 2), point(2, 0)},
                                              .bases = {point(0, 1), point(1, 0), point(0, -1), point(-1, 0)},
                                              .targets = {1, 2, 3, 0}});
    check_copied_tables(built, boundary);
    EXPECT_EQ(built.exterior_weights, (std::vector<double>{1, 1, 1, 1}));
    ASSERT_EQ(built.loops.size(), 1U);
    EXPECT_EQ(built.loops[0].start.value, 0);
    EXPECT_EQ(built.loops[0].count, 4);
}

void check_l_graph()
{
    prepared_boundary boundary = make_l_boundary();
    boundary.weights = {1, 2, 3, 4, 5, 6};
    graph const built = skeleton_solver::detail::make_exterior_graph(boundary);
    check_exterior_graph(
        built,
        expected_ring{.positions = {point(0, 0), point(0, 4), point(2, 4), point(2, 2), point(4, 2), point(4, 0)},
                      .bases = {point(0, 1), point(1, 0), point(0, -1), point(1, 0), point(0, -1), point(-1, 0)},
                      .targets = {1, 2, 3, 4, 5, 0}});
    check_copied_tables(built, boundary);
    EXPECT_EQ(built.exterior_weights, (std::vector<double>{1, 2, 3, 4, 5, 6}));
}

// Node 7 5 and 13: a hole's last edge is followed by its own first, never by the next loop's.
void check_two_loops()
{
    prepared_boundary const boundary = make_holed_boundary();
    graph const built = skeleton_solver::detail::make_exterior_graph(boundary);
    check_exterior_graph(built, expected_ring{.positions = {point(0, 0), point(0, 6), point(6, 6), point(6, 0),
                                                            point(2, 2), point(4, 2), point(4, 4), point(2, 4)},
                                              .bases = {point(0, 1), point(1, 0), point(0, -1), point(-1, 0),
                                                        point(1, 0), point(0, 1), point(-1, 0), point(0, -1)},
                                              .targets = {1, 2, 3, 0, 5, 6, 7, 4}});
    check_copied_tables(built, boundary);
    std::vector<int> const loop_of_wall{0, 0, 0, 0, 1, 1, 1, 1};
    std::vector<int> const clockwise_of_wall{1, 2, 3, 0, 5, 6, 7, 4};
    std::vector<int> const widdershins_of_wall{3, 0, 1, 2, 7, 4, 5, 6};
    for (int wall = 0; wall < 8; ++wall)
    {
        auto const index = static_cast<std::size_t>(wall);
        EXPECT_EQ(skeleton_solver::detail::find_loop(built, exterior_id{wall}).value, loop_of_wall[index])
            << "wall " << wall;
        EXPECT_EQ(skeleton_solver::detail::get_adjacent_exterior_edge(
                      built, exterior_id{wall}, skeleton_solver::detail::ring_direction::clockwise)
                      .value,
                  clockwise_of_wall[index])
            << "clockwise of wall " << wall;
        EXPECT_EQ(skeleton_solver::detail::get_adjacent_exterior_edge(
                      built, exterior_id{wall}, skeleton_solver::detail::ring_direction::widdershins)
                      .value,
                  widdershins_of_wall[index])
            << "widdershins of wall " << wall;
    }
}

void check_tolerances()
{
    for (double const floor_length : {1e-6, 1e-3})
    {
        prepared_boundary boundary = make_square_boundary();
        boundary.perceptual_floor = skeleton_solver::perceptual_floor_length{floor_length};
        solver_state const state = skeleton_solver::detail::make_solver_state(boundary);
        EXPECT_TRUE(have_same_bits("floor", "expected", state.tolerances.floor.value, floor_length));
        EXPECT_TRUE(have_same_bits("lane", "expected", state.tolerances.lane.value, floor_length));
        EXPECT_TRUE(have_same_bits(
            "resolution", "expected", state.tolerances.resolution.value,
            skeleton_solver::detail::compute_angular_resolution(skeleton_solver::perceptual_floor_length{floor_length})
                .value));
    }
}

void check_fresh_state()
{
    solver_state const state = skeleton_solver::detail::make_solver_state(make_square_boundary());
    EXPECT_EQ(state.graph.edges.size(), 4U);
    EXPECT_EQ(state.accepted, std::vector<bool>(4, false));
    ASSERT_EQ(state.wavefront.size(), 4U);
    for (skeleton_solver::detail::wavefront_links const& links : state.wavefront)
    {
        EXPECT_FALSE(links.clockwise.value.has_value());
        EXPECT_FALSE(links.widdershins.value.has_value());
    }
    EXPECT_TRUE(state.memo.events.empty());
    EXPECT_TRUE(state.step_members.empty());
    EXPECT_TRUE(state.diagnostics.empty());
}

hand_bisector make_bisector(int source, int clockwise_wall, int widdershins_wall, vector2 basis)
{
    return hand_bisector{.source = node_id{source},
                         .clockwise_parent = skeleton_solver::clockwise_parent_id{edge_id{clockwise_wall}},
                         .widdershins_parent = skeleton_solver::widdershins_parent_id{edge_id{widdershins_wall}},
                         .basis = basis};
}

void check_edge_ranks()
{
    solver_state state = make_square_state_with_bisectors(1);
    node_id const interior_node = add_hand_node(state.graph, vector2{.x = 1, .y = 1});
    edge_id const secondary =
        add_hand_bisector(state, make_bisector(interior_node.value, 1, 0, vector2{.x = 1, .y = 0}));
    for (int wall = 0; wall < 4; ++wall)
    {
        EXPECT_EQ(skeleton_solver::detail::get_edge_rank(state.graph, edge_id{wall}), edge_rank::exterior)
            << "edge " << wall;
    }
    EXPECT_EQ(skeleton_solver::detail::get_edge_rank(state.graph, edge_id{4}), edge_rank::primary);
    EXPECT_EQ(skeleton_solver::detail::get_edge_rank(state.graph, secondary), edge_rank::secondary);
}

// A birth at a point that merged into an exterior node is primary, as upstream's is.
void check_merged_birth_rank()
{
    solver_state state = make_square_state_with_bisectors(1);
    std::array<edge_id, 1> const ids{edge_id{4}};
    node_id const merged =
        expect_node(skeleton_solver::detail::terminate_edges_at_point(state, ids, vector2{.x = 2.0 + 1e-9, .y = 2.0}));
    EXPECT_EQ(merged.value, 2);
    EXPECT_EQ(state.graph.nodes.size(), 4U);
    edge_id const born = add_hand_bisector(state, make_bisector(merged.value, 2, 1, vector2{.x = 0.5, .y = -0.5}));
    EXPECT_EQ(skeleton_solver::detail::get_edge_rank(state.graph, born), edge_rank::primary);
}

void check_l_vertex_reflex()
{
    solver_state state = skeleton_solver::detail::make_solver_state(make_l_boundary());
    constexpr double inward = -0.7071067811865476;
    edge_id const born = add_hand_bisector(state, make_bisector(3, 3, 2, vector2{.x = inward, .y = inward}));
    EXPECT_TRUE(skeleton_solver::detail::is_reflex(state.graph, born));
}

void check_square_vertex_not_reflex()
{
    solver_state state = skeleton_solver::detail::make_solver_state(make_square_boundary());
    constexpr double inward = 0.7071067811865476;
    edge_id const born = add_hand_bisector(state, make_bisector(0, 0, 3, vector2{.x = inward, .y = inward}));
    EXPECT_FALSE(skeleton_solver::detail::is_reflex(state.graph, born));
}

// The test reads only the dot of the clockwise parent's basis and the bisector's, so a convex vertex whose walls have
// very different speeds reads as reflex, which upstream does.
void check_weighted_defect_reflex()
{
    solver_state state = skeleton_solver::detail::make_solver_state(make_square_boundary());
    edge_id const born = add_hand_bisector(state, make_bisector(0, 0, 3, vector2{.x = 0.96, .y = -0.28}));
    EXPECT_TRUE(skeleton_solver::detail::is_reflex(state.graph, born));
}

void check_zero_dot_not_reflex()
{
    solver_state state = skeleton_solver::detail::make_solver_state(make_square_boundary());
    edge_id const born = add_hand_bisector(state, make_bisector(0, 0, 3, vector2{.x = 1, .y = 0}));
    EXPECT_FALSE(skeleton_solver::detail::is_reflex(state.graph, born));
}

void check_readers()
{
    prepared_boundary boundary = make_square_boundary();
    boundary.weights = {1, 2, 3, 4};
    solver_state state = skeleton_solver::detail::make_solver_state(boundary);
    edge_id const born = add_hand_bisector(state, make_bisector(1, 1, 0, vector2{.x = 0.5, .y = 0.25}));
    EXPECT_EQ(born.value, 4);
    EXPECT_EQ(skeleton_solver::detail::to_edge_id(exterior_id{3}).value, 3);
    EXPECT_EQ(skeleton_solver::detail::get_clockwise_parent(state.graph, born).value, 1);
    EXPECT_EQ(skeleton_solver::detail::get_widdershins_parent(state.graph, born).value, 0);
    for (int wall = 0; wall < 4; ++wall)
    {
        EXPECT_TRUE(have_same_bits("weight", "expected",
                                   skeleton_solver::detail::get_weight(state.graph, exterior_id{wall}),
                                   static_cast<double>(wall + 1)))
            << "wall " << wall;
    }
    EXPECT_EQ(&skeleton_solver::detail::get_interior_edge(state.graph, born), &state.graph.interior_edges[0]);
    expect_same_vector(skeleton_solver::detail::get_source_position(state.graph, born), vector2{.x = 0, .y = 2},
                       "source of the bisector");
    expect_same_vector(skeleton_solver::detail::get_source_position(state.graph, edge_id{2}), vector2{.x = 2, .y = 2},
                       "source of wall 2");
    skeleton_solver::detail::ray const bisector_ray = skeleton_solver::detail::make_edge_ray(state.graph, born);
    expect_same_vector(bisector_ray.source.value, vector2{.x = 0, .y = 2}, "bisector ray source");
    expect_same_vector(bisector_ray.basis.value, vector2{.x = 0.5, .y = 0.25}, "bisector ray basis");
    skeleton_solver::detail::ray const wall_ray = skeleton_solver::detail::make_edge_ray(state.graph, edge_id{1});
    expect_same_vector(wall_ray.source.value, vector2{.x = 0, .y = 2}, "wall ray source");
    expect_same_vector(wall_ray.basis.value, vector2{.x = 1, .y = 0}, "wall ray basis");
}

void check_failure_sentences()
{
    std::array<step_failure_kind, 11> const kinds{
        step_failure_kind::several_rings,     step_failure_kind::broken_wavefront_link,
        step_failure_kind::accepted_parent,   step_failure_kind::non_finite_node,
        step_failure_kind::unanchored_merge,  step_failure_kind::non_adjacent_collapse,
        step_failure_kind::no_pair_event,     step_failure_kind::no_triangle_event,
        step_failure_kind::no_layer_event,    step_failure_kind::one_bisector_child,
        step_failure_kind::step_limit_reached};
    std::set<std::string_view> sentences;
    for (step_failure_kind const kind : kinds)
    {
        std::string_view const sentence = skeleton_solver::detail::describe_step_failure(kind);
        EXPECT_FALSE(sentence.empty());
        sentences.insert(sentence);
    }
    EXPECT_EQ(sentences.size(), kinds.size());
}
}
