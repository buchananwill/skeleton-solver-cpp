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
// the corners a and b, a node 5 points right of corner a, and interior edges 4 to 7 as the rows name them.
[[nodiscard]] skeleton_solver::graph make_picking_graph();
[[nodiscard]] skeleton_solver::node make_pick_node(skeleton_solver::vector2 position);
[[nodiscard]] skeleton_solver::interior_edge make_pick_record(int edge);
[[nodiscard]] skeleton_solver::interior_edge make_culled_pick_record(int edge);
[[nodiscard]] skeleton_solver_demo::session make_graph_session();
[[nodiscard]] skeleton_solver_demo::session make_solved_origin_session();

std::vector<picking_row> make_graph_picking_rows()
{
    skeleton_solver_demo::session const solved = make_graph_session();
    return {
        {.name = "node", .shown = solved, .pointer = {.x = 2.05, .y = 2}, .expected = "node 4"},
        {.name = "node_beats_the_edge_that_is_nearer",
         .shown = solved,
         .pointer = {.x = 1.95, .y = 1.95},
         .expected = "node 4"},
        {.name = "tie_of_a_vertex_and_a_node_goes_to_the_vertex",
         .shown = solved,
         .pointer = corner_a,
         .expected = "vertex 0 0"},
        {.name = "node_nearer_than_the_vertex", .shown = solved, .pointer = {.x = 0.04, .y = 0}, .expected = "node 7"},
        {.name = "exterior_node_is_not_picked", .shown = solved, .pointer = {.x = 1, .y = 2}, .expected = "none"},
        {.name = "graph_edge", .shown = solved, .pointer = {.x = 1, .y = 1.03}, .expected = "graph edge 4"},
        {.name = "tie_of_an_input_edge_and_a_graph_edge_goes_to_the_input",
         .shown = solved,
         .pointer = {.x = 0.02, .y = 1},
         .expected = "edge 0 0"},
        {.name = "stub_of_an_edge_without_a_target",
         .shown = solved,
         .pointer = {.x = 0.12, .y = 3.88},
         .expected = "graph edge 5"},
        {.name = "nothing_past_the_end_of_a_stub",
         .shown = solved,
         .pointer = {.x = 0.29, .y = 3.71},
         .expected = "none"},
        {.name = "culled_edge_without_a_target_is_not_drawn",
         .shown = solved,
         .pointer = {.x = 3.88, .y = 3.88},
         .expected = "none"},
        {.name = "culled_edge_with_a_target", .shown = solved, .pointer = {.x = 3, .y = 2}, .expected = "graph edge 7"},
        {.name = "no_graph_is_picked_where_none_is_shown",
         .shown = make_solved_origin_session(),
         .pointer = {.x = 2, .y = 2},
         .expected = "none"},
    };
}

skeleton_solver::node make_pick_node(skeleton_solver::vector2 position)
{
    return {.position = position, .in_edges = {}, .out_edges = {}};
}

skeleton_solver::interior_edge make_pick_record(int edge)
{
    return {.edge_id = skeleton_solver::edge_id{edge},
            .clockwise_parent = {},
            .widdershins_parent = {},
            .length = {},
            .max_offset = std::nullopt,
            .culled = false};
}

skeleton_solver::interior_edge make_culled_pick_record(int edge)
{
    return {.edge_id = skeleton_solver::edge_id{edge},
            .clockwise_parent = {},
            .widdershins_parent = {},
            .length = {},
            .max_offset = std::nullopt,
            .culled = true};
}

skeleton_solver::graph make_picking_graph()
{
    using skeleton_solver::node_id;
    return {.nodes = {make_pick_node(corner_a), make_pick_node({.x = 1, .y = 2}), make_pick_node(corner_c),
                      make_pick_node(corner_d), make_pick_node({.x = 2, .y = 2}), make_pick_node(corner_a),
                      make_pick_node(corner_b), make_pick_node({.x = 0.05, .y = 0}), make_pick_node({.x = 4, .y = 2})},
            .edges = {{.source = node_id{0}, .target = node_id{1}, .basis = {}},
                      {.source = node_id{1}, .target = node_id{2}, .basis = {}},
                      {.source = node_id{2}, .target = node_id{3}, .basis = {}},
                      {.source = node_id{3}, .target = node_id{0}, .basis = {}},
                      {.source = node_id{5}, .target = node_id{4}, .basis = {}},
                      {.source = node_id{6}, .target = std::nullopt, .basis = {.x = 2, .y = -2}},
                      {.source = node_id{2}, .target = std::nullopt, .basis = {.x = -1, .y = -1}},
                      {.source = node_id{4}, .target = node_id{8}, .basis = {}},
                      {.source = node_id{5}, .target = node_id{6}, .basis = {}}},
            .interior_edges = {make_pick_record(4), make_pick_record(5), make_culled_pick_record(6),
                               make_culled_pick_record(7), make_pick_record(8)},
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
