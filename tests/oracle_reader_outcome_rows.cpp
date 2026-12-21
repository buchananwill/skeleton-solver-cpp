#include "oracle_reader_outcome_rows.h"

#include <skeleton_solver/diagnostic.h>
#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/stepped_solve_result.h>

#include <cmath>
#include <optional>
#include <vector>

namespace skeleton_solver_tests::detail
{
skeleton_solver::diagnostic make_causality()
{
    return skeleton_solver::diagnostic{
        .kind = skeleton_solver::diagnostic_kind::causality_violation,
        .detail = "",
        .causality = skeleton_solver::causality_detail{.oracle = skeleton_solver::causality_oracle::clearance,
                                                       .element_id = skeleton_solver::node_id{1},
                                                       .magnitude = 0.5}};
}

std::vector<changed_result_row> make_changed_rows()
{
    using skeleton_solver::stepped_solve_result;
    return {
        {.name = "node_position_by_one_bit",
         .lines = {{.place = difference_place{"snapshot 0 node 0 position x"}}},
         .change =
             [](stepped_solve_result& changed) {
                 changed.snapshots[0].nodes[0].position.x =
                     std::nextafter(changed.snapshots[0].nodes[0].position.x, 1.0);
             }},
        {.name = "node_of_a_later_snapshot",
         .lines = {{.place = difference_place{"snapshot 1 node 3 position y"}}},
         .change =
             [](stepped_solve_result& changed) {
                 changed.snapshots[1].nodes[3].position.y =
                     std::nextafter(changed.snapshots[1].nodes[3].position.y, 9.0);
             }},
        {.name = "signed_zero",
         .lines = {{.place = difference_place{"snapshot 0 node 0 position x"}}},
         .change = [](stepped_solve_result& changed) { changed.snapshots[0].nodes[0].position.x = -0.0; }},
        {.name = "in_edge_id",
         .lines = {{.place = difference_place{"snapshot 1 node 3 in_edges item 0"}}},
         .change = [](stepped_solve_result& changed) { changed.snapshots[1].nodes[3].in_edges.value[0].value = 7; }},
        {.name = "in_edge_added",
         .lines = {{.place = difference_place{"snapshot 0 node 0 in_edges count"}}},
         .change =
             [](stepped_solve_result& changed) {
                 changed.snapshots[0].nodes[0].in_edges.value.push_back(skeleton_solver::edge_id{0});
             }},
        {.name = "out_edge_added",
         .lines = {{.place = difference_place{"snapshot 0 node 0 out_edges count"}}},
         .change =
             [](stepped_solve_result& changed) {
                 changed.snapshots[0].nodes[0].out_edges.value.push_back(skeleton_solver::edge_id{0});
             }},
        {.name = "node_dropped",
         .lines = {{.place = difference_place{"snapshot 0 node count"}}},
         .change = [](stepped_solve_result& changed) { changed.snapshots[0].nodes.pop_back(); }},
        {.name = "edge_dropped",
         .lines = {{.place = difference_place{"snapshot 0 edge count"}}},
         .change = [](stepped_solve_result& changed) { changed.snapshots[0].edges.pop_back(); }},
        {.name = "edge_source",
         .lines = {{.place = difference_place{"snapshot 0 edge 0 source"}}},
         .change =
             [](stepped_solve_result& changed) {
                 changed.snapshots[0].edges[0].source =
                     skeleton_solver::node_id{changed.snapshots[0].edges[0].source.value + 1};
             }},
        {.name = "edge_target_removed",
         .lines = {{.place = difference_place{"snapshot 1 edge 3 target"}}},
         .change = [](stepped_solve_result& changed) { changed.snapshots[1].edges[3].target = std::nullopt; }},
        {.name = "edge_target",
         .lines = {{.place = difference_place{"snapshot 0 edge 0 target"}}},
         .change =
             [](stepped_solve_result& changed) { changed.snapshots[0].edges[0].target = skeleton_solver::node_id{2}; }},
        {.name = "edge_basis",
         .lines = {{.place = difference_place{"snapshot 0 edge 0 basis y"}}},
         .change = [](stepped_solve_result& changed) { changed.snapshots[0].edges[0].basis.y *= -1; }},
        {.name = "edge_basis_x",
         .lines = {{.place = difference_place{"snapshot 0 edge 0 basis x"}}},
         .change =
             [](stepped_solve_result& changed) {
                 changed.snapshots[0].edges[0].basis.x = std::nextafter(changed.snapshots[0].edges[0].basis.x, 99.0);
             }},
        {.name = "interior_edge_dropped",
         .lines = {{.place = difference_place{"snapshot 0 interior edge count"}}},
         .change = [](stepped_solve_result& changed) { changed.snapshots[0].interior_edges.pop_back(); }},
        {.name = "interior_edge_id",
         .lines = {{.place = difference_place{"snapshot 0 interior edge 0 edge_id"}}},
         .change = [](stepped_solve_result& changed) { changed.snapshots[0].interior_edges[0].edge_id.value += 1; }},
        {.name = "interior_edge_clockwise_parent",
         .lines = {{.place = difference_place{"snapshot 0 interior edge 0 clockwise_parent"}}},
         .change =
             [](stepped_solve_result& changed) {
                 changed.snapshots[0].interior_edges[0].clockwise_parent.value.value += 1;
             }},
        {.name = "interior_edge_widdershins_parent",
         .lines = {{.place = difference_place{"snapshot 0 interior edge 0 widdershins_parent"}}},
         .change =
             [](stepped_solve_result& changed) {
                 changed.snapshots[0].interior_edges[0].widdershins_parent.value.value += 1;
             }},
        {.name = "interior_edge_length",
         .lines = {{.place = difference_place{"snapshot 0 interior edge 0 length"}}},
         .change =
             [](stepped_solve_result& changed) {
                 changed.snapshots[0].interior_edges[0].length = skeleton_solver::length{1.0};
             }},
        {.name = "interior_edge_culled",
         .lines = {{.place = difference_place{"snapshot 0 interior edge 0 culled"}}},
         .change = [](stepped_solve_result& changed) { changed.snapshots[0].interior_edges[0].culled = true; }},
        {.name = "interior_edge_max_offset_removed",
         .lines = {{.place = difference_place{"snapshot 0 interior edge 0 max_offset"}}},
         .change =
             [](stepped_solve_result& changed) { changed.snapshots[0].interior_edges[0].max_offset = std::nullopt; }},
        {.name = "snapshot_dropped",
         .lines = {{.place = difference_place{"snapshot count"}}},
         .change = [](stepped_solve_result& changed) { changed.snapshots.pop_back(); }},
        {.name = "result_graph_exterior_node_count",
         .lines = {{.place = difference_place{"result graph num_exterior_nodes"}}},
         .change = [](stepped_solve_result& changed) { changed.result.graph.num_exterior_nodes += 1; }},
        {.name = "result_graph_exterior_weight",
         .lines = {{.place = difference_place{"result graph exterior_weights item 0"}}},
         .change = [](stepped_solve_result& changed) { changed.result.graph.exterior_weights[0] = 2; }},
        {.name = "result_graph_exterior_weight_added",
         .lines = {{.place = difference_place{"result graph exterior_weights count"}}},
         .change = [](stepped_solve_result& changed) { changed.result.graph.exterior_weights.push_back(1); }},
        {.name = "result_graph_loop_dropped",
         .lines = {{.place = difference_place{"result graph loop count"}}},
         .change = [](stepped_solve_result& changed) { changed.result.graph.loops.pop_back(); }},
        {.name = "result_graph_loop_start",
         .lines = {{.place = difference_place{"result graph loop 0 start"}}},
         .change = [](stepped_solve_result& changed) { changed.result.graph.loops[0].start.value += 1; }},
        {.name = "result_graph_loop_count",
         .lines = {{.place = difference_place{"result graph loop 0 count"}}},
         .change = [](stepped_solve_result& changed) { changed.result.graph.loops[0].count += 1; }},
        {.name = "completeness",
         .lines = {{.place = difference_place{"complete"}}},
         .change = [](stepped_solve_result& changed) { changed.result.complete = false; }},
        {.name = "normalisation_centre",
         .lines = {{.place = difference_place{"normalisation centre x"}}},
         .change = [](stepped_solve_result& changed) { changed.result.normalisation.centre.x += 1; }},
        {.name = "normalisation_centre_y",
         .lines = {{.place = difference_place{"normalisation centre y"}}},
         .change = [](stepped_solve_result& changed) { changed.result.normalisation.centre.y += 1; }},
        {.name = "normalisation_to_unit_scale",
         .lines = {{.place = difference_place{"normalisation to_unit_scale"}}},
         .change = [](stepped_solve_result& changed) { changed.result.normalisation.to_unit_scale.value += 1; }},
        {.name = "normalisation_from_unit_scale",
         .lines = {{.place = difference_place{"normalisation from_unit_scale"}}},
         .change = [](stepped_solve_result& changed) { changed.result.normalisation.from_unit_scale.value += 1; }},
        {.name = "normalisation_degenerate_extent",
         .lines = {{.place = difference_place{"normalisation degenerate_extent"}}},
         .change =
             [](stepped_solve_result& changed) {
                 changed.result.normalisation.degenerate_extent = !changed.result.normalisation.degenerate_extent;
             }},
        {.name = "loop_map_dropped",
         .lines = {{.place = difference_place{"loop map count"}}},
         .change = [](stepped_solve_result& changed) { changed.result.loop_maps.pop_back(); }},
        {.name = "loop_map_reversed",
         .lines = {{.place = difference_place{"loop map 0 reversed"}}},
         .change = [](stepped_solve_result& changed) { changed.result.loop_maps[0].reversed = true; }},
        {.name = "loop_map_vertex_removed",
         .lines = {{.place = difference_place{"loop map 0 vertex_to_node item 0"}}},
         .change = [](stepped_solve_result& changed) { changed.result.loop_maps[0].vertex_to_node[0] = std::nullopt; }},
        {.name = "loop_map_vertex_dropped",
         .lines = {{.place = difference_place{"loop map 0 vertex_to_node count"}}},
         .change = [](stepped_solve_result& changed) { changed.result.loop_maps[0].vertex_to_node.pop_back(); }},
        {.name = "loop_map_edge",
         .lines = {{.place = difference_place{"loop map 0 edge_to_edge item 0"}}},
         .change = [](stepped_solve_result& changed) { changed.result.loop_maps[0].edge_to_edge[0].value += 1; }},
        {.name = "loop_map_edge_dropped",
         .lines = {{.place = difference_place{"loop map 0 edge_to_edge count"}}},
         .change = [](stepped_solve_result& changed) { changed.result.loop_maps[0].edge_to_edge.pop_back(); }},
        {.name = "first_failed_snapshot",
         .lines = {{.place = difference_place{"first failed snapshot"}}},
         .change = [](stepped_solve_result& changed) { changed.first_failed_snapshot = 0U; }},
        {.name = "diagnostic_added",
         .lines = {{.place = difference_place{"diagnostic count"}}},
         .change = [](stepped_solve_result& changed) { changed.result.diagnostics.push_back(make_causality()); }},
        {.name = "diagnostic_removed",
         .lines = {{.place = difference_place{"diagnostic count"}}},
         .change = [](stepped_solve_result& changed) { changed.result.diagnostics.clear(); }},
        {.name = "diagnostic_kind",
         .lines = {{.place = difference_place{"diagnostic 0 kind"},
                    .whole = difference_line{"diagnostic 0 kind: actual step_failure, expected causality_violation"}}},
         .change =
             [](stepped_solve_result& changed) {
                 changed.result.diagnostics[0].kind = skeleton_solver::diagnostic_kind::step_failure;
             }},
        {.name = "diagnostic_oracle",
         .lines = {{.place = difference_place{"diagnostic 0 oracle"},
                    .whole = difference_line{"diagnostic 0 oracle: actual offset, expected clearance"}}},
         .change =
             [](stepped_solve_result& changed) {
                 changed.result.diagnostics[0].causality->oracle = skeleton_solver::causality_oracle::offset;
             }},
        {.name = "diagnostic_element_kind",
         .lines = {{.place = difference_place{"diagnostic 0 element kind"},
                    .whole = difference_line{"diagnostic 0 element kind: actual edge, expected node"}}},
         .change =
             [](stepped_solve_result& changed) {
                 changed.result.diagnostics[0].causality->element_id = skeleton_solver::edge_id{1};
             }},
        {.name = "diagnostic_element",
         .lines = {{.place = difference_place{"diagnostic 0 element"}}},
         .change =
             [](stepped_solve_result& changed) {
                 changed.result.diagnostics[0].causality->element_id = skeleton_solver::node_id{2};
             }},
        {.name = "diagnostic_magnitude",
         .lines = {{.place = difference_place{"diagnostic 0 magnitude"}}},
         .change = [](stepped_solve_result& changed) { changed.result.diagnostics[0].causality->magnitude = 0.25; }},
        {.name = "diagnostic_causality_removed",
         .lines = {{.place = difference_place{"diagnostic 0 causality"}}},
         .change = [](stepped_solve_result& changed) { changed.result.diagnostics[0].causality = std::nullopt; }},
    };
}

std::vector<changed_refusal_row> make_changed_refusal_rows()
{
    using skeleton_solver::input_refusal;
    return {
        {.name = "kind",
         .lines = {{.place = difference_place{"refusal kind"},
                    .whole = difference_line{"refusal kind: actual weight_ratio, expected weight_count"}}},
         .change = [](input_refusal& changed) { changed.kind = skeleton_solver::refusal_kind::weight_ratio; }},
        {.name = "loop",
         .lines = {{.place = difference_place{"refusal loop"}}},
         .change = [](input_refusal& changed) { changed.loop = skeleton_solver::loop_index{0}; }},
        {.name = "loop_removed",
         .lines = {{.place = difference_place{"refusal loop"}}},
         .change = [](input_refusal& changed) { changed.loop = std::nullopt; }},
        {.name = "index_kind",
         .lines = {{.place = difference_place{"refusal index kind"},
                    .whole = difference_line{"refusal index kind: actual vertex, expected edge"}}},
         .change = [](input_refusal& changed) { changed.index = skeleton_solver::input_vertex_index{2}; }},
        {.name = "index",
         .lines = {{.place = difference_place{"refusal index"}}},
         .change = [](input_refusal& changed) { changed.index = skeleton_solver::input_edge_index{3}; }},
        {.name = "index_removed",
         .lines = {{.place = difference_place{"refusal index kind"}}, {.place = difference_place{"refusal index"}}},
         .change = [](input_refusal& changed) { changed.index = std::nullopt; }},
    };
}
}
