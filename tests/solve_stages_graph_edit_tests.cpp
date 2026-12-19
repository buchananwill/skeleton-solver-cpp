#include "collision_event.h"
#include "edge_queries.h"
#include "graph_edits.h"
#include "solve_stages_checks.h"
#include "solve_stages_rows.h"
#include "solver_state.h"
#include "step_failure.h"
#include "test_registry.h"
#include "wavefront_member.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/vector2.h>

#include <gtest/gtest.h>

#include <array>
#include <limits>
#include <string>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::edge_id;
using skeleton_solver::graph;
using skeleton_solver::node_id;
using skeleton_solver::vector2;
using skeleton_solver::detail::solver_state;
using skeleton_solver::detail::step_failure_kind;

struct non_finite_row
{
    std::string name;
    vector2 position;
};

void check_lowest_id_in_box();
void check_exterior_node_found();
void check_node_added_at_exact_position();
void check_non_finite_changes_nothing(vector2 position);
void check_in_edges_resort_keeps_duplicates();
void check_add_in_edges_ascending();
void check_cross_wire_swaps_targets();
void check_cross_wire_shared_source();
void check_accept_edges();
void check_live_bisectors();
void check_terminate_over_own_in_edges();
[[nodiscard]] skeleton_solver::detail::colliding_edges
make_colliding_pair(skeleton_solver::detail::instigator_id instigator,
                    skeleton_solver::detail::collision_target_id target);

void add_graph_edit_rows()
{
    add_test("skeleton.solve_stages.graph_edits.terminate_finds_lowest_id_in_box", check_lowest_id_in_box);
    add_test("skeleton.solve_stages.graph_edits.terminate_finds_exterior_node", check_exterior_node_found);
    add_test("skeleton.solve_stages.graph_edits.terminate_adds_node_at_exact_position",
             check_node_added_at_exact_position);
    constexpr double not_a_number = std::numeric_limits<double>::quiet_NaN();
    constexpr double infinity = std::numeric_limits<double>::infinity();
    std::vector<non_finite_row> const rows{{.name = "nan_x", .position = point(not_a_number, 1)},
                                           {.name = "nan_y", .position = point(1, not_a_number)},
                                           {.name = "infinite_x", .position = point(infinity, 1)},
                                           {.name = "negative_infinite_y", .position = point(1, -infinity)}};
    for (non_finite_row const& row : rows)
    {
        add_test("skeleton.solve_stages.graph_edits.non_finite_node." + row.name,
                 [position = row.position] { check_non_finite_changes_nothing(position); });
    }
    add_test("skeleton.solve_stages.graph_edits.terminate_resorts_in_edges_and_keeps_duplicates",
             check_in_edges_resort_keeps_duplicates);
    add_test("skeleton.solve_stages.graph_edits.terminate_over_own_in_edges", check_terminate_over_own_in_edges);
    add_test("skeleton.solve_stages.graph_edits.add_in_edges_ascending", check_add_in_edges_ascending);
    add_test("skeleton.solve_stages.graph_edits.cross_wire_swaps_targets", check_cross_wire_swaps_targets);
    add_test("skeleton.solve_stages.graph_edits.cross_wire_shared_source", check_cross_wire_shared_source);
    add_test("skeleton.solve_stages.graph_edits.accept_edges", check_accept_edges);
    add_test("skeleton.solve_stages.graph_edits.is_live_bisector", check_live_bisectors);
}

skeleton_solver::detail::colliding_edges make_colliding_pair(skeleton_solver::detail::instigator_id instigator,
                                                             skeleton_solver::detail::collision_target_id target)
{
    return skeleton_solver::detail::colliding_edges{.instigator = instigator, .target = target};
}

// Node 4 is within the box of the point and the later node 5 sits on it, and the lowest id answers.
void check_lowest_id_in_box()
{
    solver_state state = make_square_state_with_bisectors(2);
    constexpr double wanted_x = 1.0 + 4e-9;
    node_id const lower = add_hand_node(state.graph, point(1, 1));
    node_id const on_point = add_hand_node(state.graph, point(wanted_x, 1));
    std::array<edge_id, 2> const ids{edge_id{4}, edge_id{5}};
    node_id const found =
        expect_value(skeleton_solver::detail::terminate_edges_at_point(state, ids, point(wanted_x, 1)), node_id{-1});
    EXPECT_EQ(lower.value, 4);
    EXPECT_EQ(on_point.value, 5);
    EXPECT_EQ(found.value, 4);
    EXPECT_EQ(state.graph.nodes.size(), 6U);
    EXPECT_EQ(list_ids(state.graph.nodes[4].in_edges.value), (std::vector<int>{4, 5}));
    EXPECT_TRUE(state.graph.nodes[5].in_edges.value.empty());
    EXPECT_EQ(target_of(state.graph, 4), 4);
    EXPECT_EQ(target_of(state.graph, 5), 4);
}

void check_exterior_node_found()
{
    solver_state state = make_square_state_with_bisectors(2);
    std::array<edge_id, 2> const ids{edge_id{4}, edge_id{5}};
    node_id const found =
        expect_value(skeleton_solver::detail::terminate_edges_at_point(state, ids, point(2e-9, -3e-9)), node_id{-1});
    EXPECT_EQ(found.value, 0);
    EXPECT_EQ(state.graph.nodes.size(), 4U);
    EXPECT_EQ(list_ids(state.graph.nodes[0].in_edges.value), (std::vector<int>{3, 4, 5}));
}

void check_node_added_at_exact_position()
{
    solver_state state = make_square_state_with_bisectors(1);
    std::array<edge_id, 1> const ids{edge_id{4}};
    vector2 const position = point(1.3, 0.7);
    node_id const added =
        expect_value(skeleton_solver::detail::terminate_edges_at_point(state, ids, position), node_id{-1});
    EXPECT_EQ(added.value, 4);
    ASSERT_EQ(state.graph.nodes.size(), 5U);
    expect_same_vector(state.graph.nodes[4].position, position, "the added node");
    EXPECT_EQ(list_ids(state.graph.nodes[4].in_edges.value), (std::vector<int>{4}));
    EXPECT_EQ(target_of(state.graph, 4), 4);
}

// The failure is the first act: the graph, the acceptances and the diagnostics are as they were.
void check_non_finite_changes_nothing(vector2 position)
{
    solver_state state = make_square_state_with_bisectors(2);
    graph const graph_before = state.graph;
    std::vector<bool> const accepted_before = state.accepted;
    std::array<edge_id, 2> const ids{edge_id{4}, edge_id{5}};
    expect_failure(skeleton_solver::detail::terminate_edges_at_point(state, ids, position),
                   step_failure_kind::non_finite_node);
    expect_same_graph(state.graph, graph_before);
    EXPECT_EQ(state.accepted, accepted_before);
    EXPECT_TRUE(state.diagnostics.empty());
}

void check_in_edges_resort_keeps_duplicates()
{
    solver_state state = make_square_state_with_bisectors(5);
    vector2 const position = point(1, 1);
    std::array<edge_id, 2> const first_ids{edge_id{7}, edge_id{5}};
    node_id const placed =
        expect_value(skeleton_solver::detail::terminate_edges_at_point(state, first_ids, position), node_id{-1});
    EXPECT_EQ(list_ids(state.graph.nodes[4].in_edges.value), (std::vector<int>{5, 7}));
    std::array<edge_id, 2> const second_ids{edge_id{6}, edge_id{5}};
    node_id const again =
        expect_value(skeleton_solver::detail::terminate_edges_at_point(state, second_ids, position), node_id{-1});
    EXPECT_EQ(placed.value, again.value);
    EXPECT_EQ(list_ids(state.graph.nodes[4].in_edges.value), (std::vector<int>{5, 5, 6, 7}));
}

// The ids span the in-edges of the very node the call adds to, which grows and re-sorts.
void check_terminate_over_own_in_edges()
{
    solver_state state = make_square_state_with_bisectors(2);
    vector2 const position = point(1, 1);
    std::array<edge_id, 2> const first_ids{edge_id{5}, edge_id{4}};
    node_id const placed =
        expect_value(skeleton_solver::detail::terminate_edges_at_point(state, first_ids, position), node_id{-1});
    std::vector<edge_id> const& own = state.graph.nodes[4].in_edges.value;
    node_id const again =
        expect_value(skeleton_solver::detail::terminate_edges_at_point(state, own, position), node_id{-1});
    EXPECT_EQ(placed.value, again.value);
    EXPECT_EQ(list_ids(state.graph.nodes[4].in_edges.value), (std::vector<int>{4, 4, 5, 5}));
    EXPECT_EQ(target_of(state.graph, 4), 4);
    EXPECT_EQ(target_of(state.graph, 5), 4);
}

void check_add_in_edges_ascending()
{
    skeleton_solver::node receiving{.position = point(0, 0),
                                    .in_edges = skeleton_solver::incoming_edge_ids{{edge_id{9}, edge_id{3}}},
                                    .out_edges = {}};
    std::array<edge_id, 3> const added{edge_id{5}, edge_id{3}, edge_id{9}};
    skeleton_solver::detail::add_in_edges(receiving, added);
    EXPECT_EQ(list_ids(receiving.in_edges.value), (std::vector<int>{3, 3, 5, 9, 9}));
}

// Each edge's target is the other's source, and the second joins the first's source, then the first the second's.
void check_cross_wire_swaps_targets()
{
    solver_state state = make_square_state_with_bisectors(2);
    state.graph.edges[5].source = node_id{1};
    skeleton_solver::detail::cross_wire(state.graph,
                                        make_colliding_pair(skeleton_solver::detail::instigator_id{edge_id{4}},
                                                            skeleton_solver::detail::collision_target_id{edge_id{5}}));
    EXPECT_EQ(target_of(state.graph, 4), 1);
    EXPECT_EQ(target_of(state.graph, 5), 0);
    EXPECT_EQ(list_ids(state.graph.nodes[0].in_edges.value), (std::vector<int>{3, 5}));
    EXPECT_EQ(list_ids(state.graph.nodes[1].in_edges.value), (std::vector<int>{0, 4}));
}

void check_cross_wire_shared_source()
{
    solver_state state = make_square_state_with_bisectors(2);
    skeleton_solver::detail::cross_wire(state.graph,
                                        make_colliding_pair(skeleton_solver::detail::instigator_id{edge_id{5}},
                                                            skeleton_solver::detail::collision_target_id{edge_id{4}}));
    EXPECT_EQ(target_of(state.graph, 4), 0);
    EXPECT_EQ(target_of(state.graph, 5), 0);
    EXPECT_EQ(list_ids(state.graph.nodes[0].in_edges.value), (std::vector<int>{3, 4, 5}));
}

void check_accept_edges()
{
    solver_state state = make_square_state_with_bisectors(3);
    std::array<edge_id, 2> const accepted{edge_id{4}, edge_id{6}};
    skeleton_solver::detail::accept_edges(state, accepted);
    EXPECT_EQ(state.accepted.size(), 7U);
    for (int id = 0; id < 4; ++id)
    {
        EXPECT_FALSE(skeleton_solver::detail::is_accepted(state, edge_id{id})) << "edge " << id;
    }
    EXPECT_TRUE(skeleton_solver::detail::is_accepted(state, edge_id{4}));
    EXPECT_FALSE(skeleton_solver::detail::is_accepted(state, edge_id{5}));
    EXPECT_TRUE(skeleton_solver::detail::is_accepted(state, edge_id{6}));
    EXPECT_FALSE(skeleton_solver::detail::is_accepted(state, edge_id{99}));
    skeleton_solver::detail::accept_edges(state, std::array<edge_id, 0>{});
    EXPECT_EQ(state.accepted.size(), 7U);
    EXPECT_FALSE(skeleton_solver::detail::is_accepted(state, edge_id{5}));
}

void check_live_bisectors()
{
    solver_state state = make_square_state_with_bisectors(2);
    std::array<edge_id, 1> const accepted{edge_id{4}};
    skeleton_solver::detail::accept_edges(state, accepted);
    for (int id = 0; id < 4; ++id)
    {
        EXPECT_FALSE(skeleton_solver::detail::is_live_bisector(state, edge_id{id})) << "wall " << id;
    }
    EXPECT_FALSE(skeleton_solver::detail::is_live_bisector(state, edge_id{4}));
    EXPECT_TRUE(skeleton_solver::detail::is_live_bisector(state, edge_id{5}));
    EXPECT_FALSE(skeleton_solver::detail::is_live_bisector(state, edge_id{6}));
    EXPECT_FALSE(skeleton_solver::detail::is_live_bisector(state, edge_id{99}));
}
}
