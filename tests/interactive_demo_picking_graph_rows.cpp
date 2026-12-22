#include "graph_fixtures.h"
#include "interactive_demo_edit_rows.h"
#include "interactive_demo_picking_rows.h"
#include "interactive_demo_session_rows.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/stepped_solve_result.h>
#include <skeleton_solver/vector2.h>

#include <optional>
#include <skeleton_solver_demo/session.h>
#include <skeleton_solver_oracle/case_record.h>
#include <vector>

namespace skeleton_solver_tests::detail
{
// Over the square: four exterior nodes of which node 1 stands away from its vertex, the node 4 in the middle, nodes on
// the corners a and b, a node 5 points right of corner a, a node right of the middle, the interior edges the rows name,
// and records and ends naming ids that the graph does not hold.
[[nodiscard]] skeleton_solver::graph make_picking_graph();
[[nodiscard]] skeleton_solver_demo::session make_graph_session();
[[nodiscard]] skeleton_solver_demo::session make_solved_origin_session();

std::vector<picking_row> make_graph_picking_rows()
{
    skeleton_solver_demo::session const solved = make_graph_session();
    return {
        {.name = "node", .shown = solved, .pointer = {.x = 2.05, .y = 2}, .expected = skeleton_solver::node_id{4}},
        {.name = "node_beats_the_edge_that_is_nearer",
         .shown = solved,
         .pointer = {.x = 1.95, .y = 1.95},
         .expected = skeleton_solver::node_id{4}},
        {.name = "tie_of_a_vertex_and_a_node_goes_to_the_vertex",
         .shown = solved,
         .pointer = corner_a,
         .expected = select_vertex(0)},
        {.name = "node_nearer_than_the_vertex",
         .shown = solved,
         .pointer = {.x = 0.04, .y = 0},
         .expected = skeleton_solver::node_id{7}},
        // Node 1 would win as a point, so the pick falls to the dot that edge 9's stub from it makes.
        {.name = "exterior_node_is_not_picked",
         .shown = solved,
         .pointer = {.x = 1, .y = 2},
         .expected = skeleton_solver::edge_id{9}},
        {.name = "graph_edge",
         .shown = solved,
         .pointer = {.x = 1, .y = 1.03},
         .expected = skeleton_solver::edge_id{4}},
        {.name = "tie_of_an_input_edge_and_a_graph_edge_goes_to_the_input",
         .shown = solved,
         .pointer = {.x = 0.02, .y = 1},
         .expected = select_edge(0)},
        {.name = "stub_of_an_edge_without_a_target",
         .shown = solved,
         .pointer = {.x = 0.12, .y = 3.88},
         .expected = skeleton_solver::edge_id{5}},
        {.name = "stub_is_24_points_times_the_basis_unnormalised",
         .shown = solved,
         .pointer = {.x = 0.4, .y = 3.6},
         .expected = skeleton_solver::edge_id{5}},
        {.name = "nothing_past_the_end_of_a_stub", .shown = solved, .pointer = {.x = 0.54, .y = 3.46}, .expected = {}},
        {.name = "stub_without_a_direction_is_picked_at_its_source",
         .shown = solved,
         .pointer = {.x = 1, .y = 2.05},
         .expected = skeleton_solver::edge_id{9}},
        {.name = "no_stub_along_a_basis_beyond_two", .shown = solved, .pointer = {.x = 1.3, .y = 2}, .expected = {}},
        {.name = "culled_edge_without_a_target_is_not_drawn",
         .shown = solved,
         .pointer = {.x = 3.88, .y = 3.88},
         .expected = {}},
        {.name = "culled_edge_with_a_target",
         .shown = solved,
         .pointer = {.x = 3, .y = 2},
         .expected = skeleton_solver::edge_id{7}},
        {.name = "no_graph_is_picked_where_none_is_shown",
         .shown = make_solved_origin_session(),
         .pointer = {.x = 2, .y = 2},
         .expected = {}},
    };
}

skeleton_solver::graph make_picking_graph()
{
    using skeleton_solver::node_id;
    return {.nodes = {make_node(corner_a), make_node({.x = 1, .y = 2}), make_node(corner_c), make_node(corner_d),
                      make_node({.x = 2, .y = 2}), make_node(corner_a), make_node(corner_b),
                      make_node({.x = 0.05, .y = 0}), make_node({.x = 4, .y = 2})},
            .edges = {{.source = node_id{0}, .target = node_id{1}, .basis = {}},
                      {.source = node_id{1}, .target = node_id{2}, .basis = {}},
                      {.source = node_id{2}, .target = node_id{3}, .basis = {}},
                      {.source = node_id{3}, .target = node_id{0}, .basis = {}},
                      {.source = node_id{5}, .target = node_id{4}, .basis = {}},
                      {.source = node_id{6}, .target = std::nullopt, .basis = {.x = 2, .y = -2}},
                      {.source = node_id{2}, .target = std::nullopt, .basis = {.x = -1, .y = -1}},
                      {.source = node_id{4}, .target = node_id{8}, .basis = {}},
                      {.source = node_id{5}, .target = node_id{6}, .basis = {}},
                      {.source = node_id{1}, .target = std::nullopt, .basis = {.x = 3, .y = 0}},
                      {.source = node_id{99}, .target = node_id{-1}, .basis = {}}},
            .interior_edges = {make_record(4, culling::live), make_record(5, culling::live),
                               make_record(6, culling::culled), make_record(7, culling::culled),
                               make_record(8, culling::live), make_record(9, culling::live),
                               make_record(10, culling::live), make_record(99, culling::live),
                               make_record(-1, culling::live)},
            .exterior_weights = {},
            .loops = {},
            .num_exterior_nodes = 4};
}

skeleton_solver_demo::session make_graph_session()
{
    skeleton_solver_oracle::case_record record = make_solved_record();
    record.outcome = skeleton_solver::stepped_solve_result{.snapshots = {},
                                                           .result = {.graph = make_picking_graph(),
                                                                      .diagnostics = {},
                                                                      .loop_maps = {},
                                                                      .normalisation = {},
                                                                      .complete = false},
                                                           .first_failed_snapshot = std::nullopt};
    return skeleton_solver_demo::make_replay_session(record);
}

skeleton_solver_demo::session make_solved_origin_session()
{
    skeleton_solver_demo::session shown = make_graph_session();
    skeleton_solver_demo::show_origin(shown, skeleton_solver_demo::shown_origin::solved);
    return shown;
}
}
