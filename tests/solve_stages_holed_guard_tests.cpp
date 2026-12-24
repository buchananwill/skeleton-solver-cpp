#include "boundary_checks.h"
#include "edge_queries.h"
#include "geometry_roles.h"
#include "holed_guard.h"
#include "solve_stages_checks.h"
#include "solve_stages_rows.h"
#include "solver_state.h"
#include "test_registry.h"

#include <skeleton_solver/diagnostic.h>
#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/floor_lengths.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/vector2.h>

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <iterator>
#include <span>
#include <string>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::clockwise_parent_id;
using skeleton_solver::diagnostic;
using skeleton_solver::diagnostic_kind;
using skeleton_solver::edge_id;
using skeleton_solver::node_id;
using skeleton_solver::perceptual_floor_length;
using skeleton_solver::vector2;
using skeleton_solver::widdershins_parent_id;
using skeleton_solver::detail::earlier_wall_reading;
using skeleton_solver::detail::edge_weight;
using skeleton_solver::detail::later_wall_reading;
using skeleton_solver::detail::solver_state;
using skeleton_solver::detail::wall_reading;

inline constexpr perceptual_floor_length guard_floor{1e-6};

// An interior edge from `source` to `target`, between two walls of the holed square.
struct guard_edge
{
    node_id source;
    node_id target;
    clockwise_parent_id clockwise_parent;
    widdershins_parent_id widdershins_parent;
};

[[nodiscard]] guard_edge make_guard_edge(std::array<int, 2> ends, clockwise_parent_id clockwise,
                                         widdershins_parent_id widdershins);
[[nodiscard]] clockwise_parent_id guard_clockwise(int wall);
[[nodiscard]] widdershins_parent_id guard_widdershins(int wall);
[[nodiscard]] std::vector<vector2> make_guard_skeleton_nodes();
[[nodiscard]] std::vector<guard_edge> make_guard_skeleton_edges();
[[nodiscard]] solver_state make_guard_state(std::span<vector2 const> interior_nodes, std::span<guard_edge const> edges);
[[nodiscard]] solver_state make_guard_skeleton_state();
[[nodiscard]] std::vector<guard_edge> join_guard_edges(std::vector<guard_edge> first, std::span<guard_edge const> then);
edge_id add_guard_edge(solver_state& state, guard_edge added);
edge_id add_targetless_guard_edge(solver_state& state, guard_edge added);
void cull_guard_edge(solver_state& state, edge_id culled);
[[nodiscard]] std::vector<diagnostic_kind> find_guard_kinds(solver_state const& state, perceptual_floor_length floor);
[[nodiscard]] std::vector<diagnostic> find_guard_findings(std::span<guard_edge const> extra);
[[nodiscard]] solver_state make_crossing_state();
[[nodiscard]] solver_state make_state_with_node_eight_at(vector2 position, std::span<guard_edge const> edges);
[[nodiscard]] std::vector<guard_edge> make_edges_with_spoke_zero_reversed();
[[nodiscard]] solver_state make_apart_state();
[[nodiscard]] solver_state make_open_state();
[[nodiscard]] later_wall_reading make_later(double distance, edge_weight weight);
[[nodiscard]] earlier_wall_reading make_earlier(double distance, edge_weight weight);

void check_clean_holed_graph_has_no_finding();
void check_unculled_self_loop_is_informational();
void check_culled_edges_are_skipped();
void check_two_components();
void check_cycle_rank_other_than_the_hole_count();
void check_arc_with_two_wall_pairs();
void check_arc_recorded_from_both_ends_with_one_pair();
void check_topology_findings_have_their_own_sentences();
void check_equal_time_off_at_a_node();
void check_source_with_no_target_counts_its_walls();
void check_time_order_edge_runs_backwards();
void check_time_order_reads_each_node_at_its_least_wall();
void check_crossing_arcs(perceptual_floor_length floor, std::vector<diagnostic_kind> const& expected);
void check_equal_time_gap_against(perceptual_floor_length floor, std::vector<diagnostic_kind> const& expected);
void check_time_order_gap_against(perceptual_floor_length floor, std::vector<diagnostic_kind> const& expected);
void check_gaps_at_a_nan_node_report_nothing();
void check_gap(later_wall_reading later, earlier_wall_reading earlier, double expected);
void check_gap_nan();
void check_findings_in_decision_order();

void add_holed_guard_rows()
{
    add_test("skeleton.solve_stages.holed_guard.clean_holed_graph_has_no_finding",
             check_clean_holed_graph_has_no_finding);
    add_test("skeleton.solve_stages.holed_guard.unculled_self_loop_is_informational",
             check_unculled_self_loop_is_informational);
    add_test("skeleton.solve_stages.holed_guard.culled_edges_are_skipped", check_culled_edges_are_skipped);
    add_test("skeleton.solve_stages.holed_guard.two_components", check_two_components);
    add_test("skeleton.solve_stages.holed_guard.cycle_rank_other_than_the_hole_count",
             check_cycle_rank_other_than_the_hole_count);
    add_test("skeleton.solve_stages.holed_guard.arc_with_two_wall_pairs", check_arc_with_two_wall_pairs);
    add_test("skeleton.solve_stages.holed_guard.arc_recorded_from_both_ends_with_one_pair",
             check_arc_recorded_from_both_ends_with_one_pair);
    add_test("skeleton.solve_stages.holed_guard.topology_findings_have_their_own_sentences",
             check_topology_findings_have_their_own_sentences);
    add_test("skeleton.solve_stages.holed_guard.equal_time_off_at_a_node", check_equal_time_off_at_a_node);
    add_test("skeleton.solve_stages.holed_guard.source_with_no_target_counts_its_walls",
             check_source_with_no_target_counts_its_walls);
    add_test("skeleton.solve_stages.holed_guard.time_order_edge_runs_backwards", check_time_order_edge_runs_backwards);
    add_test("skeleton.solve_stages.holed_guard.time_order_reads_each_node_at_its_least_wall",
             check_time_order_reads_each_node_at_its_least_wall);
    add_test("skeleton.solve_stages.holed_guard.planarity_arcs_cross",
             [] { check_crossing_arcs(guard_floor, {diagnostic_kind::holed_planarity_violation}); });
    add_test("skeleton.solve_stages.holed_guard.planarity_ends_within_the_floor_are_clean",
             [] { check_crossing_arcs(perceptual_floor_length{5}, {}); });
    add_test("skeleton.solve_stages.holed_guard.equal_time_gap_at_the_floor_is_clean",
             [] { check_equal_time_gap_against(perceptual_floor_length{1}, {}); });
    add_test("skeleton.solve_stages.holed_guard.equal_time_gap_beyond_the_floor", [] {
        check_equal_time_gap_against(perceptual_floor_length{std::nextafter(1.0, 0.0)},
                                     {diagnostic_kind::holed_equal_time_violation});
    });
    add_test("skeleton.solve_stages.holed_guard.time_order_gap_at_the_floor_is_clean",
             [] { check_time_order_gap_against(perceptual_floor_length{1}, {}); });
    add_test("skeleton.solve_stages.holed_guard.time_order_gap_beyond_the_floor", [] {
        check_time_order_gap_against(perceptual_floor_length{std::nextafter(1.0, 0.0)},
                                     {diagnostic_kind::holed_time_order_violation});
    });
    add_test("skeleton.solve_stages.holed_guard.gaps_at_a_node_nan", check_gaps_at_a_nan_node_report_nothing);
    add_test("skeleton.solve_stages.holed_guard.gap_worked_example",
             [] { check_gap(make_later(3, edge_weight{1}), make_earlier(1, edge_weight{2}), 5); });
    add_test("skeleton.solve_stages.holed_guard.gap_worked_example_exchanged",
             [] { check_gap(make_later(1, edge_weight{2}), make_earlier(3, edge_weight{1}), -5); });
    add_test("skeleton.solve_stages.holed_guard.gap_stated_on_the_faster_earlier_wall",
             [] { check_gap(make_later(1, edge_weight{2}), make_earlier(1, edge_weight{0.5}), -3); });
    add_test("skeleton.solve_stages.holed_guard.gap_stated_on_the_faster_later_wall",
             [] { check_gap(make_later(1, edge_weight{0.5}), make_earlier(1, edge_weight{2}), 3); });
    add_test("skeleton.solve_stages.holed_guard.gap_nan", check_gap_nan);
    add_test("skeleton.solve_stages.holed_guard.findings_in_decision_order", check_findings_in_decision_order);
}

guard_edge make_guard_edge(std::array<int, 2> ends, clockwise_parent_id clockwise, widdershins_parent_id widdershins)
{
    return guard_edge{.source = node_id{ends[0]},
                      .target = node_id{ends[1]},
                      .clockwise_parent = clockwise,
                      .widdershins_parent = widdershins};
}

clockwise_parent_id guard_clockwise(int wall)
{
    return clockwise_parent_id{edge_id{wall}};
}

widdershins_parent_id guard_widdershins(int wall)
{
    return widdershins_parent_id{edge_id{wall}};
}

// Nodes 8 to 11: the corners of the midline square of the band between the outline and the hole, each 1 from its walls.
std::vector<vector2> make_guard_skeleton_nodes()
{
    return {point(1, 1), point(1, 5), point(5, 5), point(5, 1)};
}

// The holed square's skeleton: a spoke from each corner to the midline square, then that square's four sides.
std::vector<guard_edge> make_guard_skeleton_edges()
{
    return {
        make_guard_edge({0, 8}, guard_clockwise(0), guard_widdershins(3)),
        make_guard_edge({1, 9}, guard_clockwise(1), guard_widdershins(0)),
        make_guard_edge({2, 10}, guard_clockwise(2), guard_widdershins(1)),
        make_guard_edge({3, 11}, guard_clockwise(3), guard_widdershins(2)),
        make_guard_edge({4, 8}, guard_clockwise(4), guard_widdershins(7)),
        make_guard_edge({5, 11}, guard_clockwise(5), guard_widdershins(4)),
        make_guard_edge({6, 10}, guard_clockwise(6), guard_widdershins(5)),
        make_guard_edge({7, 9}, guard_clockwise(7), guard_widdershins(6)),
        make_guard_edge({8, 9}, guard_clockwise(0), guard_widdershins(7)),
        make_guard_edge({9, 10}, guard_clockwise(1), guard_widdershins(6)),
        make_guard_edge({10, 11}, guard_clockwise(2), guard_widdershins(5)),
        make_guard_edge({11, 8}, guard_clockwise(3), guard_widdershins(4)),
    };
}

solver_state make_guard_state(std::span<vector2 const> interior_nodes, std::span<guard_edge const> edges)
{
    solver_state state = skeleton_solver::detail::make_solver_state(make_holed_boundary());
    for (vector2 const position : interior_nodes)
    {
        add_hand_node(state.graph, position);
    }
    for (guard_edge const added : edges)
    {
        add_guard_edge(state, added);
    }
    return state;
}

solver_state make_guard_skeleton_state()
{
    return make_guard_state(make_guard_skeleton_nodes(), make_guard_skeleton_edges());
}

std::vector<guard_edge> join_guard_edges(std::vector<guard_edge> first, std::span<guard_edge const> then)
{
    std::ranges::copy(then, std::back_inserter(first));
    return first;
}

edge_id add_guard_edge(solver_state& state, guard_edge added)
{
    edge_id const id = add_targetless_guard_edge(state, added);
    connect_hand_edge(state.graph, id, added.target);
    return id;
}

// Adds the edge from `added.source` alone, leaving it no target.
edge_id add_targetless_guard_edge(solver_state& state, guard_edge added)
{
    return add_hand_bisector(state, hand_bisector{.source = added.source,
                                                  .clockwise_parent = added.clockwise_parent,
                                                  .widdershins_parent = added.widdershins_parent,
                                                  .basis = point(1, 0)});
}

void cull_guard_edge(solver_state& state, edge_id culled)
{
    skeleton_solver::detail::get_interior_edge(state.graph, culled).culled = true;
}

std::vector<diagnostic_kind> find_guard_kinds(solver_state const& state, perceptual_floor_length floor)
{
    return list_kinds(skeleton_solver::detail::find_holed_violations(state.graph, floor));
}

// The skeleton with `extra` after its own edges.
std::vector<diagnostic> find_guard_findings(std::span<guard_edge const> extra)
{
    solver_state const state =
        make_guard_state(make_guard_skeleton_nodes(), join_guard_edges(make_guard_skeleton_edges(), extra));
    return skeleton_solver::detail::find_holed_violations(state.graph, guard_floor);
}

// Outline corners joined by both diagonals, which cross at (3, 3), and by two sides: one cycle, and no interior node.
solver_state make_crossing_state()
{
    std::vector<guard_edge> const edges{
        make_guard_edge({0, 2}, guard_clockwise(0), guard_widdershins(2)),
        make_guard_edge({1, 3}, guard_clockwise(1), guard_widdershins(3)),
        make_guard_edge({1, 2}, guard_clockwise(1), guard_widdershins(2)),
        make_guard_edge({0, 3}, guard_clockwise(0), guard_widdershins(3)),
    };
    return make_guard_state({}, edges);
}

solver_state make_state_with_node_eight_at(vector2 position, std::span<guard_edge const> edges)
{
    std::vector<vector2> nodes = make_guard_skeleton_nodes();
    nodes[0] = position;
    return make_guard_state(nodes, edges);
}

// The spoke of corner 0 runs from node 8, at time 1, back to the corner, at time 0.
std::vector<guard_edge> make_edges_with_spoke_zero_reversed()
{
    std::vector<guard_edge> edges = make_guard_skeleton_edges();
    edges[0] = make_guard_edge({8, 0}, guard_clockwise(0), guard_widdershins(3));
    return edges;
}

// An arc from node 12 to node 13 on the diagonal of corner 0, apart from the rest: 13 arcs, 14 nodes, 2 components.
solver_state make_apart_state()
{
    std::vector<vector2> nodes = make_guard_skeleton_nodes();
    nodes.push_back(point(0.25, 0.25));
    nodes.push_back(point(0.5, 0.5));
    std::vector<guard_edge> const apart{make_guard_edge({12, 13}, guard_clockwise(0), guard_widdershins(3))};
    return make_guard_state(nodes, join_guard_edges(make_guard_skeleton_edges(), apart));
}

// Without the side from node 10 to node 11: 11 arcs over 12 nodes in one component, so cycle rank 0 for one hole.
solver_state make_open_state()
{
    std::vector<guard_edge> edges = make_guard_skeleton_edges();
    edges.erase(edges.begin() + 10);
    return make_guard_state(make_guard_skeleton_nodes(), edges);
}

later_wall_reading make_later(double distance, edge_weight weight)
{
    return later_wall_reading{wall_reading{.distance = distance, .weight = weight}};
}

earlier_wall_reading make_earlier(double distance, edge_weight weight)
{
    return earlier_wall_reading{wall_reading{.distance = distance, .weight = weight}};
}

void check_clean_holed_graph_has_no_finding()
{
    EXPECT_TRUE(find_guard_kinds(make_guard_skeleton_state(), guard_floor).empty());
}

// Node 9's self-loop names walls that already meet there, so it adds no other finding.
void check_unculled_self_loop_is_informational()
{
    std::vector<guard_edge> const extra{make_guard_edge({9, 9}, guard_clockwise(0), guard_widdershins(7))};
    EXPECT_EQ(list_kinds(find_guard_findings(extra)),
              (std::vector<diagnostic_kind>{diagnostic_kind::holed_unculled_self_loop}));
}

// Each culled edge would make a finding: two crossing diagonals, a backwards edge, a self-loop and far walls at node 8.
void check_culled_edges_are_skipped()
{
    solver_state state = make_guard_skeleton_state();
    std::vector<edge_id> const culled{
        add_guard_edge(state, make_guard_edge({0, 2}, guard_clockwise(0), guard_widdershins(3))),
        add_guard_edge(state, make_guard_edge({1, 3}, guard_clockwise(1), guard_widdershins(2))),
        add_guard_edge(state, make_guard_edge({8, 0}, guard_clockwise(0), guard_widdershins(3))),
        add_guard_edge(state, make_guard_edge({9, 9}, guard_clockwise(0), guard_widdershins(7))),
        add_targetless_guard_edge(state, make_guard_edge({8, 8}, guard_clockwise(1), guard_widdershins(2))),
    };
    for (edge_id const id : culled)
    {
        cull_guard_edge(state, id);
    }
    EXPECT_TRUE(find_guard_kinds(state, guard_floor).empty());
}

void check_two_components()
{
    EXPECT_EQ(find_guard_kinds(make_apart_state(), guard_floor),
              (std::vector<diagnostic_kind>{diagnostic_kind::holed_topology_violation}));
}

void check_cycle_rank_other_than_the_hole_count()
{
    EXPECT_EQ(find_guard_kinds(make_open_state(), guard_floor),
              (std::vector<diagnostic_kind>{diagnostic_kind::holed_topology_violation}));
}

// The arc from node 8 to node 9 is recorded back from node 9 between wall 0 and itself: a second pair, one arc.
void check_arc_with_two_wall_pairs()
{
    std::vector<guard_edge> const extra{make_guard_edge({9, 8}, guard_clockwise(0), guard_widdershins(0))};
    EXPECT_EQ(list_kinds(find_guard_findings(extra)),
              (std::vector<diagnostic_kind>{diagnostic_kind::holed_topology_violation}));
}

// Recorded back with its walls exchanged, the arc keeps one pair and is counted once, so the cycle rank stays 1.
void check_arc_recorded_from_both_ends_with_one_pair()
{
    std::vector<guard_edge> const extra{make_guard_edge({9, 8}, guard_clockwise(7), guard_widdershins(0))};
    EXPECT_TRUE(find_guard_findings(extra).empty());
}

void check_topology_findings_have_their_own_sentences()
{
    std::vector<guard_edge> const doubled{make_guard_edge({9, 8}, guard_clockwise(0), guard_widdershins(0))};
    std::vector<diagnostic> const components =
        skeleton_solver::detail::find_holed_violations(make_apart_state().graph, guard_floor);
    std::vector<diagnostic> const cycle_rank =
        skeleton_solver::detail::find_holed_violations(make_open_state().graph, guard_floor);
    std::vector<diagnostic> const wall_pairs = find_guard_findings(doubled);
    ASSERT_EQ(components.size(), 1U);
    ASSERT_EQ(cycle_rank.size(), 1U);
    ASSERT_EQ(wall_pairs.size(), 1U);
    EXPECT_NE(components[0].detail, cycle_rank[0].detail);
    EXPECT_NE(components[0].detail, wall_pairs[0].detail);
    EXPECT_NE(cycle_rank[0].detail, wall_pairs[0].detail);
}

// Node 8 at (1, 1.5) is 1 from walls 0 and 7, 1.5 from wall 3 and 0.5 from wall 4.
void check_equal_time_off_at_a_node()
{
    solver_state const state = make_state_with_node_eight_at(point(1, 1.5), make_guard_skeleton_edges());
    EXPECT_EQ(find_guard_kinds(state, guard_floor),
              (std::vector<diagnostic_kind>{diagnostic_kind::holed_equal_time_violation}));
}

// An edge from node 8 with no target brings walls 1 and 2, each 5 away, which its source still counts (DIFF-32).
void check_source_with_no_target_counts_its_walls()
{
    solver_state state = make_guard_skeleton_state();
    add_targetless_guard_edge(state, make_guard_edge({8, 8}, guard_clockwise(1), guard_widdershins(2)));
    EXPECT_EQ(find_guard_kinds(state, guard_floor),
              (std::vector<diagnostic_kind>{diagnostic_kind::holed_equal_time_violation}));
}

void check_time_order_edge_runs_backwards()
{
    solver_state const state = make_guard_state(make_guard_skeleton_nodes(), make_edges_with_spoke_zero_reversed());
    EXPECT_EQ(find_guard_kinds(state, guard_floor),
              (std::vector<diagnostic_kind>{diagnostic_kind::holed_time_order_violation}));
}

// Node 8 at (1.5, 1) is 1.5 from its least wall 0 and 0.5 from wall 7, and node 9 is at time 1, so the side from node 8
// to node 9 runs backwards at the least wall alone; the spoke from corner 4 comes first, so wall 4 is met first.
void check_time_order_reads_each_node_at_its_least_wall()
{
    std::vector<guard_edge> edges = make_guard_skeleton_edges();
    std::ranges::rotate(edges.begin(), edges.begin() + 4, edges.begin() + 5);
    solver_state const state = make_state_with_node_eight_at(point(1.5, 1), edges);
    EXPECT_EQ(find_guard_kinds(state, guard_floor),
              (std::vector<diagnostic_kind>{diagnostic_kind::holed_equal_time_violation,
                                            diagnostic_kind::holed_time_order_violation}));
}

// Each diagonal's ends lie 3 * sqrt(2), about 4.24, from the other's line.
void check_crossing_arcs(perceptual_floor_length floor, std::vector<diagnostic_kind> const& expected)
{
    EXPECT_EQ(find_guard_kinds(make_crossing_state(), floor), expected);
}

// Node 8 at (1, 1.5): wall 3 at time 1.5 against wall 4 at time 0.5 is the largest gap, exactly 1.
void check_equal_time_gap_against(perceptual_floor_length floor, std::vector<diagnostic_kind> const& expected)
{
    solver_state const state = make_state_with_node_eight_at(point(1, 1.5), make_guard_skeleton_edges());
    EXPECT_EQ(find_guard_kinds(state, floor), expected);
}

// The reversed spoke's gap is exactly 1.
void check_time_order_gap_against(perceptual_floor_length floor, std::vector<diagnostic_kind> const& expected)
{
    solver_state const state = make_guard_state(make_guard_skeleton_nodes(), make_edges_with_spoke_zero_reversed());
    EXPECT_EQ(find_guard_kinds(state, floor), expected);
}

// Every gap read at node 8 is NaN, and NaN is beyond no floor; its arcs, of NaN length, are compared with none.
void check_gaps_at_a_nan_node_report_nothing()
{
    solver_state const state =
        make_state_with_node_eight_at(point(not_a_number, not_a_number), make_edges_with_spoke_zero_reversed());
    EXPECT_TRUE(find_guard_kinds(state, guard_floor).empty());
}

void check_gap(later_wall_reading later, earlier_wall_reading earlier, double expected)
{
    expect_bits(skeleton_solver::detail::measure_gap_on_faster_wall(later, earlier), expected,
                "gap on the faster wall");
}

void check_gap_nan()
{
    EXPECT_TRUE(std::isnan(skeleton_solver::detail::measure_gap_on_faster_wall(make_later(not_a_number, edge_weight{1}),
                                                                               make_earlier(1, edge_weight{1}))));
    EXPECT_TRUE(std::isnan(skeleton_solver::detail::measure_gap_on_faster_wall(
        make_later(1, edge_weight{1}), make_earlier(1, edge_weight{not_a_number}))));
}

// One graph with every finding, its extra edges given before the skeleton's; each finding is the one its own row shows.
void check_findings_in_decision_order()
{
    std::vector<vector2> nodes = make_guard_skeleton_nodes();
    nodes.push_back(point(0.25, 0.25));
    nodes.push_back(point(0.5, 0.75));
    std::vector<guard_edge> edges{
        make_guard_edge({0, 2}, guard_clockwise(0), guard_widdershins(2)),
        make_guard_edge({1, 3}, guard_clockwise(1), guard_widdershins(3)),
        make_guard_edge({9, 9}, guard_clockwise(0), guard_widdershins(7)),
        make_guard_edge({12, 13}, guard_clockwise(0), guard_widdershins(3)),
        make_guard_edge({9, 8}, guard_clockwise(0), guard_widdershins(0)),
    };
    std::vector<guard_edge> skeleton = make_edges_with_spoke_zero_reversed();
    skeleton.erase(skeleton.begin() + 10);
    edges = join_guard_edges(edges, skeleton);
    solver_state const state = make_guard_state(nodes, edges);
    std::vector<diagnostic> const found = skeleton_solver::detail::find_holed_violations(state.graph, guard_floor);
    std::vector<diagnostic> const again = skeleton_solver::detail::find_holed_violations(state.graph, guard_floor);
    ASSERT_EQ(list_kinds(found),
              (std::vector<diagnostic_kind>{
                  diagnostic_kind::holed_unculled_self_loop, diagnostic_kind::holed_topology_violation,
                  diagnostic_kind::holed_topology_violation, diagnostic_kind::holed_topology_violation,
                  diagnostic_kind::holed_equal_time_violation, diagnostic_kind::holed_time_order_violation,
                  diagnostic_kind::holed_planarity_violation}));
    std::vector<diagnostic> const components =
        skeleton_solver::detail::find_holed_violations(make_apart_state().graph, guard_floor);
    std::vector<diagnostic> const cycle_rank =
        skeleton_solver::detail::find_holed_violations(make_open_state().graph, guard_floor);
    std::vector<diagnostic> const wall_pairs =
        find_guard_findings(std::vector<guard_edge>{make_guard_edge({9, 8}, guard_clockwise(0), guard_widdershins(0))});
    ASSERT_EQ(components.size(), 1U);
    ASSERT_EQ(cycle_rank.size(), 1U);
    ASSERT_EQ(wall_pairs.size(), 1U);
    EXPECT_EQ(found[1].detail, components[0].detail);
    EXPECT_EQ(found[2].detail, cycle_rank[0].detail);
    EXPECT_EQ(found[3].detail, wall_pairs[0].detail);
    ASSERT_EQ(again.size(), found.size());
    for (std::size_t index = 0; index < found.size(); ++index)
    {
        EXPECT_EQ(again[index].kind, found[index].kind);
        EXPECT_EQ(again[index].detail, found[index].detail);
    }
}
}
