#include "boundary.h"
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
#include <skeleton_solver/hole.h>
#include <skeleton_solver/solve_result.h>
#include <skeleton_solver/solve_skeleton_stepped.h>
#include <skeleton_solver/stepped_solve_result.h>
#include <skeleton_solver/vector2.h>

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <iterator>
#include <span>
#include <variant>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::clockwise_parent_id;
using skeleton_solver::diagnostic;
using skeleton_solver::diagnostic_kind;
using skeleton_solver::edge_id;
using skeleton_solver::exterior_id;
using skeleton_solver::node_id;
using skeleton_solver::perceptual_floor_length;
using skeleton_solver::vector2;
using skeleton_solver::widdershins_parent_id;
using skeleton_solver::detail::earlier_wall_reading;
using skeleton_solver::detail::edge_weight;
using skeleton_solver::detail::later_wall_reading;
using skeleton_solver::detail::prepared_boundary;
using skeleton_solver::detail::solver_state;
using skeleton_solver::detail::wall_reading;

inline constexpr perceptual_floor_length guard_floor{1e-6};
// Each diagonal's ends lie this far from the other's line, 3 * sqrt(2) as the guard computes it.
inline constexpr double crossing_across = 4.242640687119285;
// Just above the short arc of the thin crossing, which is 5.003707553108402e-17 long.
inline constexpr perceptual_floor_length thin_floor{5.25e-17};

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
[[nodiscard]] solver_state make_guard_state(prepared_boundary const& boundary, std::span<vector2 const> interior_nodes,
                                            std::span<guard_edge const> edges);
[[nodiscard]] solver_state make_guard_state(std::span<vector2 const> interior_nodes, std::span<guard_edge const> edges);
[[nodiscard]] solver_state make_guard_skeleton_state();
[[nodiscard]] std::vector<guard_edge> join_guard_edges(std::vector<guard_edge> first, std::span<guard_edge const> then);
edge_id add_guard_edge(solver_state& state, guard_edge added);
edge_id add_targetless_guard_edge(solver_state& state, guard_edge added);
void cull_guard_edge(solver_state& state, edge_id culled);
[[nodiscard]] std::vector<diagnostic_kind> find_guard_kinds(solver_state const& state, perceptual_floor_length floor);
[[nodiscard]] std::vector<diagnostic> find_guard_findings(std::span<guard_edge const> extra);
[[nodiscard]] std::array<std::vector<diagnostic>, 3> find_lone_topology_findings();
[[nodiscard]] guard_edge make_doubled_arc_edge();
[[nodiscard]] guard_edge make_self_loop_edge();
[[nodiscard]] std::vector<guard_edge> drop_side_from_ten_to_eleven(std::vector<guard_edge> edges);
[[nodiscard]] prepared_boundary make_holed_boundary_with_weight(exterior_id wall, double weight);
[[nodiscard]] prepared_boundary make_two_hole_boundary();
[[nodiscard]] std::vector<guard_edge> make_crossing_diagonal_edges();
[[nodiscard]] solver_state make_crossing_diagonals_state();
[[nodiscard]] solver_state make_one_loop_crossing_state();
[[nodiscard]] solver_state make_no_loop_crossing_state();
[[nodiscard]] solver_state make_thin_crossing_state();
[[nodiscard]] solver_state make_two_hole_state();
[[nodiscard]] solver_state make_node_eight_off_state();
[[nodiscard]] solver_state make_weighted_state();
[[nodiscard]] solver_state make_nan_weight_off_state();
[[nodiscard]] solver_state make_arcless_state();
[[nodiscard]] std::vector<vector2> make_nodes_with_node_eight_at(vector2 position);
[[nodiscard]] solver_state make_state_with_node_eight_at(vector2 position, std::span<guard_edge const> edges);
[[nodiscard]] std::vector<guard_edge> make_edges_with_spoke_zero_reversed();
[[nodiscard]] solver_state make_apart_state();
[[nodiscard]] solver_state make_open_state();
[[nodiscard]] solver_state make_reversed_spoke_state();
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
void check_guard_kinds(solver_state const& state, perceptual_floor_length floor,
                       std::vector<diagnostic_kind> const& expected);
void check_gaps_at_a_nan_node_report_nothing();
void check_gap(later_wall_reading later, earlier_wall_reading earlier, double expected);
void check_gap_nan();
void check_findings_in_decision_order();
void check_no_guard_under_two_loops(solver_state const& state);
void check_gated_kinds(solver_state const& state, perceptual_floor_length floor,
                       std::vector<diagnostic_kind> const& expected);
void check_guard_leaves_the_graph_unchanged();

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
    add_test("skeleton.solve_stages.holed_guard.planarity_arcs_cross", [] {
        check_guard_kinds(make_crossing_diagonals_state(), guard_floor, {diagnostic_kind::holed_planarity_violation});
    });
    add_test("skeleton.solve_stages.holed_guard.planarity_ends_at_the_floor_are_clean",
             [] { check_guard_kinds(make_crossing_diagonals_state(), perceptual_floor_length{crossing_across}, {}); });
    add_test("skeleton.solve_stages.holed_guard.planarity_ends_beyond_the_floor_cross", [] {
        check_guard_kinds(make_crossing_diagonals_state(),
                          perceptual_floor_length{std::nextafter(crossing_across, 0.0)},
                          {diagnostic_kind::holed_planarity_violation});
    });
    add_test("skeleton.solve_stages.holed_guard.planarity_skips_an_arc_no_longer_than_the_floor", [] {
        check_guard_kinds(make_thin_crossing_state(), thin_floor,
                          {diagnostic_kind::holed_topology_violation, diagnostic_kind::holed_topology_violation});
    });
    add_test("skeleton.solve_stages.holed_guard.equal_time_gap_at_the_floor_is_clean",
             [] { check_guard_kinds(make_node_eight_off_state(), perceptual_floor_length{1}, {}); });
    add_test("skeleton.solve_stages.holed_guard.equal_time_gap_beyond_the_floor", [] {
        check_guard_kinds(make_node_eight_off_state(), perceptual_floor_length{std::nextafter(1.0, 0.0)},
                          {diagnostic_kind::holed_equal_time_violation});
    });
    add_test("skeleton.solve_stages.holed_guard.equal_time_reads_a_wall_weight", [] {
        check_guard_kinds(make_weighted_state(), guard_floor,
                          {diagnostic_kind::holed_equal_time_violation, diagnostic_kind::holed_equal_time_violation});
    });
    add_test("skeleton.solve_stages.holed_guard.equal_time_gap_after_nan_gaps", [] {
        check_guard_kinds(make_nan_weight_off_state(), guard_floor, {diagnostic_kind::holed_equal_time_violation});
    });
    add_test("skeleton.solve_stages.holed_guard.time_order_gap_at_the_floor_is_clean",
             [] { check_guard_kinds(make_reversed_spoke_state(), perceptual_floor_length{1}, {}); });
    add_test("skeleton.solve_stages.holed_guard.time_order_gap_beyond_the_floor", [] {
        check_guard_kinds(make_reversed_spoke_state(), perceptual_floor_length{std::nextafter(1.0, 0.0)},
                          {diagnostic_kind::holed_time_order_violation});
    });
    add_test("skeleton.solve_stages.holed_guard.no_arc_has_both_topology_findings", [] {
        check_guard_kinds(make_arcless_state(), guard_floor,
                          {diagnostic_kind::holed_topology_violation, diagnostic_kind::holed_topology_violation});
    });
    add_test("skeleton.solve_stages.holed_guard.two_holes_with_cycle_rank_two_are_clean",
             [] { check_guard_kinds(make_two_hole_state(), guard_floor, {}); });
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
    add_test("skeleton.solve_stages.holed_guard.no_guard_on_one_loop",
             [] { check_no_guard_under_two_loops(make_one_loop_crossing_state()); });
    add_test("skeleton.solve_stages.holed_guard.no_guard_on_no_loop",
             [] { check_no_guard_under_two_loops(make_no_loop_crossing_state()); });
    add_test("skeleton.solve_stages.holed_guard.guard_reads_more_than_one_loop", [] {
        check_gated_kinds(make_crossing_diagonals_state(), guard_floor, {diagnostic_kind::holed_planarity_violation});
    });
    add_test("skeleton.solve_stages.holed_guard.guard_reads_the_given_floor",
             [] { check_gated_kinds(make_crossing_diagonals_state(), perceptual_floor_length{crossing_across}, {}); });
    add_test("skeleton.solve_stages.holed_guard.guard_leaves_the_graph_unchanged",
             check_guard_leaves_the_graph_unchanged);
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

solver_state make_guard_state(prepared_boundary const& boundary, std::span<vector2 const> interior_nodes,
                              std::span<guard_edge const> edges)
{
    solver_state state = skeleton_solver::detail::make_solver_state(boundary);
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

solver_state make_guard_state(std::span<vector2 const> interior_nodes, std::span<guard_edge const> edges)
{
    return make_guard_state(make_holed_boundary(), interior_nodes, edges);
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

// The findings of the states with one topology finding each: two components, cycle rank 0, an arc with two pairs.
std::array<std::vector<diagnostic>, 3> find_lone_topology_findings()
{
    return {skeleton_solver::detail::find_holed_violations(make_apart_state().graph, guard_floor),
            skeleton_solver::detail::find_holed_violations(make_open_state().graph, guard_floor),
            find_guard_findings(std::vector<guard_edge>{make_doubled_arc_edge()})};
}

// The arc from node 8 to node 9 recorded back from node 9 between wall 0 and itself: a second pair, one arc.
guard_edge make_doubled_arc_edge()
{
    return make_guard_edge({9, 8}, guard_clockwise(0), guard_widdershins(0));
}

// A self-loop at node 9 between walls that already meet there.
guard_edge make_self_loop_edge()
{
    return make_guard_edge({9, 9}, guard_clockwise(0), guard_widdershins(7));
}

std::vector<guard_edge> drop_side_from_ten_to_eleven(std::vector<guard_edge> edges)
{
    edges.erase(edges.begin() + 10);
    return edges;
}

prepared_boundary make_holed_boundary_with_weight(exterior_id wall, double weight)
{
    prepared_boundary boundary = make_holed_boundary();
    boundary.weights[static_cast<std::size_t>(wall.value)] = weight;
    return boundary;
}

// The holed square's outline, then holes (1, 1) to (2, 2) and (4, 4) to (5, 5): loops 0..3, 4..7 and 8..11.
prepared_boundary make_two_hole_boundary()
{
    return make_boundary({point(0, 0), point(0, 6), point(6, 6), point(6, 0), point(1, 1), point(2, 1), point(2, 2),
                          point(1, 2), point(4, 4), point(5, 4), point(5, 5), point(4, 5)},
                         {{.start = exterior_id{0}, .count = 4},
                          {.start = exterior_id{4}, .count = 4},
                          {.start = exterior_id{8}, .count = 4}});
}

// Outline corners joined by both diagonals and by two sides: one cycle, and no interior node.
std::vector<guard_edge> make_crossing_diagonal_edges()
{
    return {
        make_guard_edge({0, 2}, guard_clockwise(0), guard_widdershins(2)),
        make_guard_edge({1, 3}, guard_clockwise(1), guard_widdershins(3)),
        make_guard_edge({1, 2}, guard_clockwise(1), guard_widdershins(2)),
        make_guard_edge({0, 3}, guard_clockwise(0), guard_widdershins(3)),
    };
}

// The diagonals cross at (3, 3).
solver_state make_crossing_diagonals_state()
{
    return make_guard_state({}, make_crossing_diagonal_edges());
}

// The same edges on the lone square, where the diagonals cross at (1, 1) and the one cycle is one more than its holes.
solver_state make_one_loop_crossing_state()
{
    return make_guard_state(make_square_boundary(), {}, make_crossing_diagonal_edges());
}

// The same graph with no loop recorded, which the guard reads as -1 holes.
solver_state make_no_loop_crossing_state()
{
    solver_state state = make_one_loop_crossing_state();
    state.graph.loops.clear();
    return state;
}

// Outline corners 0 and 2 end a long arc, and corners 1 and 3 an arc 5.0e-17 long, whose ends lie 5.55e-17 from the
// long arc's line on opposite sides: compared at the thin floor, the two would cross. Two arcs apart, with no cycle.
solver_state make_thin_crossing_state()
{
    std::vector<guard_edge> const edges{
        make_guard_edge({0, 2}, guard_clockwise(0), guard_widdershins(1)),
        make_guard_edge({1, 3}, guard_clockwise(2), guard_widdershins(3)),
    };
    return make_guard_state(make_holed_quad_boundary({
                                point(0.2282548365782564, 0.5071474922809758),
                                point(-0.1050650580590003, 0.09772784298988513),
                                point(-0.27486113962019054, -0.11083412190404474),
                                point(-0.10506505805900032, 0.09772784298988517),
                                point(2, 2),
                                point(4, 2),
                                point(4, 4),
                                point(2, 4),
                            }),
                            {}, edges);
}

// The outline's four sides and one diagonal, which meets each side at a corner: cycle rank 2, the hole count.
solver_state make_two_hole_state()
{
    std::vector<guard_edge> const edges{
        make_guard_edge({0, 1}, guard_clockwise(0), guard_widdershins(1)),
        make_guard_edge({1, 2}, guard_clockwise(1), guard_widdershins(2)),
        make_guard_edge({2, 3}, guard_clockwise(2), guard_widdershins(3)),
        make_guard_edge({3, 0}, guard_clockwise(3), guard_widdershins(0)),
        make_guard_edge({1, 3}, guard_clockwise(1), guard_widdershins(3)),
    };
    return make_guard_state(make_two_hole_boundary(), {}, edges);
}

// Node 8 at (1, 1.5) is 1 from walls 0 and 7, 1.5 from wall 3 and 0.5 from wall 4: wall 3 at time 1.5 against wall 4
// at time 0.5 is the largest gap, exactly 1.
solver_state make_node_eight_off_state()
{
    return make_state_with_node_eight_at(point(1, 1.5), make_guard_skeleton_edges());
}

// Wall 3, of weight 2, reaches nodes 8 and 11 at time 0.5, where their other walls reach them at time 1.
solver_state make_weighted_state()
{
    return make_guard_state(make_holed_boundary_with_weight(exterior_id{3}, 2), make_guard_skeleton_nodes(),
                            make_guard_skeleton_edges());
}

// Node 8 off as above, and wall 0, its lowest, of weight NaN: each gap against wall 0 is NaN and read first.
solver_state make_nan_weight_off_state()
{
    return make_guard_state(make_holed_boundary_with_weight(exterior_id{0}, not_a_number),
                            make_nodes_with_node_eight_at(point(1, 1.5)), make_guard_skeleton_edges());
}

// No interior edge: no arc, so no component and cycle rank 0.
solver_state make_arcless_state()
{
    return make_guard_state({}, {});
}

std::vector<vector2> make_nodes_with_node_eight_at(vector2 position)
{
    std::vector<vector2> nodes = make_guard_skeleton_nodes();
    nodes[0] = position;
    return nodes;
}

solver_state make_state_with_node_eight_at(vector2 position, std::span<guard_edge const> edges)
{
    return make_guard_state(make_nodes_with_node_eight_at(position), edges);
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
    return make_guard_state(make_guard_skeleton_nodes(), drop_side_from_ten_to_eleven(make_guard_skeleton_edges()));
}

// The reversed spoke's gap is exactly 1.
solver_state make_reversed_spoke_state()
{
    return make_guard_state(make_guard_skeleton_nodes(), make_edges_with_spoke_zero_reversed());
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

void check_unculled_self_loop_is_informational()
{
    std::vector<guard_edge> const extra{make_self_loop_edge()};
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
        add_guard_edge(state, make_self_loop_edge()),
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

void check_arc_with_two_wall_pairs()
{
    std::vector<guard_edge> const extra{make_doubled_arc_edge()};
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
    std::array<std::vector<diagnostic>, 3> const lone = find_lone_topology_findings();
    for (std::vector<diagnostic> const& findings : lone)
    {
        ASSERT_EQ(findings.size(), 1U);
    }
    EXPECT_NE(lone[0][0].detail, lone[1][0].detail);
    EXPECT_NE(lone[0][0].detail, lone[2][0].detail);
    EXPECT_NE(lone[1][0].detail, lone[2][0].detail);
}

void check_equal_time_off_at_a_node()
{
    EXPECT_EQ(find_guard_kinds(make_node_eight_off_state(), guard_floor),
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
    EXPECT_EQ(find_guard_kinds(make_reversed_spoke_state(), guard_floor),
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

void check_guard_kinds(solver_state const& state, perceptual_floor_length floor,
                       std::vector<diagnostic_kind> const& expected)
{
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
        make_self_loop_edge(),
        make_guard_edge({12, 13}, guard_clockwise(0), guard_widdershins(3)),
        make_doubled_arc_edge(),
    };
    edges = join_guard_edges(edges, drop_side_from_ten_to_eleven(make_edges_with_spoke_zero_reversed()));
    solver_state const state = make_guard_state(nodes, edges);
    std::vector<diagnostic> const found = skeleton_solver::detail::find_holed_violations(state.graph, guard_floor);
    std::vector<diagnostic> const again = skeleton_solver::detail::find_holed_violations(state.graph, guard_floor);
    ASSERT_EQ(list_kinds(found),
              (std::vector<diagnostic_kind>{
                  diagnostic_kind::holed_unculled_self_loop, diagnostic_kind::holed_topology_violation,
                  diagnostic_kind::holed_topology_violation, diagnostic_kind::holed_topology_violation,
                  diagnostic_kind::holed_equal_time_violation, diagnostic_kind::holed_time_order_violation,
                  diagnostic_kind::holed_planarity_violation}));
    std::array<std::vector<diagnostic>, 3> const lone = find_lone_topology_findings();
    for (std::size_t index = 0; index < lone.size(); ++index)
    {
        ASSERT_EQ(lone[index].size(), 1U);
        EXPECT_EQ(found[index + 1].detail, lone[index][0].detail);
    }
    ASSERT_EQ(again.size(), found.size());
    for (std::size_t index = 0; index < found.size(); ++index)
    {
        EXPECT_EQ(again[index].kind, found[index].kind);
        EXPECT_EQ(again[index].detail, found[index].detail);
    }
}

// The guard itself has findings on this graph, so only the count of loops keeps them out.
void check_no_guard_under_two_loops(solver_state const& state)
{
    EXPECT_EQ(find_guard_kinds(state, guard_floor),
              (std::vector<diagnostic_kind>{diagnostic_kind::holed_topology_violation,
                                            diagnostic_kind::holed_planarity_violation}));
    check_gated_kinds(state, guard_floor, {});
}

void check_gated_kinds(solver_state const& state, perceptual_floor_length floor,
                       std::vector<diagnostic_kind> const& expected)
{
    EXPECT_EQ(list_kinds(skeleton_solver::detail::find_violations_if_holed(state.graph, floor)), expected);
}

// The solve's last snapshot is taken before the guard reads its two loops, so a guard that wrote to the graph shows.
void check_guard_leaves_the_graph_unchanged()
{
    std::vector<vector2> const inner = make_square_hole();
    std::array<skeleton_solver::hole, 1> const holes{{{.vertices = inner, .weights = {}}}};
    skeleton_solver::stepped_solve_outcome const outcome =
        skeleton_solver::solve_skeleton_stepped(make_holed_square_outline(), make_holed_options(holes));
    ASSERT_TRUE(std::holds_alternative<skeleton_solver::stepped_solve_result>(outcome));
    skeleton_solver::stepped_solve_result const& solved = std::get<skeleton_solver::stepped_solve_result>(outcome);
    ASSERT_FALSE(solved.snapshots.empty());
    expect_same_graph(solved.snapshots.back(), solved.result.graph);
}
}
