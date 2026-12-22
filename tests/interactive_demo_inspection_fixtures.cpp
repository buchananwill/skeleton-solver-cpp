#include "interactive_demo_inspection_fixtures.h"

#include "interactive_demo_edit_rows.h"
#include "replay_source.h"

#include <skeleton_solver/diagnostic.h>
#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/loop_map.h>
#include <skeleton_solver/normalisation.h>
#include <skeleton_solver/solve_result.h>
#include <skeleton_solver/stepped_solve_result.h>
#include <skeleton_solver/vector2.h>
#include <skeleton_solver/winding_policy.h>

#include <gtest/gtest.h>

#include <cstddef>
#include <optional>
#include <skeleton_solver_demo/edit.h>
#include <skeleton_solver_demo/session.h>
#include <skeleton_solver_demo/solve_input.h>
#include <skeleton_solver_oracle/case_record.h>
#include <utility>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::edge_id;
using skeleton_solver::node_id;

[[nodiscard]] skeleton_solver_oracle::case_input make_record_input();
[[nodiscard]] skeleton_solver_demo::session make_edited_session();
[[nodiscard]] skeleton_solver_demo::session make_restored_session();
[[nodiscard]] skeleton_solver_demo::session
make_input_only_session(std::vector<skeleton_solver_demo::input_loop> loops);
[[nodiscard]] skeleton_solver::node make_node(skeleton_solver::vector2 position, std::vector<edge_id> in_edges,
                                              std::vector<edge_id> out_edges);
[[nodiscard]] skeleton_solver::graph make_full_graph();
[[nodiscard]] skeleton_solver::graph make_first_step();
[[nodiscard]] skeleton_solver::solve_result
make_inspection_result(std::vector<skeleton_solver::loop_map> maps,
                       std::vector<skeleton_solver::diagnostic> diagnostics);
[[nodiscard]] std::vector<skeleton_solver::loop_map> make_removal_maps();
[[nodiscard]] std::vector<skeleton_solver::loop_map> make_intact_maps();
[[nodiscard]] std::vector<skeleton_solver::diagnostic> make_inspection_diagnostics();
[[nodiscard]] skeleton_solver_oracle::case_record
make_inspection_record(skeleton_solver::stepped_solve_outcome outcome);
[[nodiscard]] skeleton_solver::stepped_solve_outcome make_solved(std::vector<skeleton_solver::loop_map> maps,
                                                                 std::vector<skeleton_solver::diagnostic> diagnostics);

skeleton_solver_demo::session make_inspected_session(inspected_case which)
{
    switch (which)
    {
    case inspected_case::removals:
        return skeleton_solver_demo::make_replay_session(
            make_inspection_record(make_solved(make_removal_maps(), make_inspection_diagnostics())));
    case inspected_case::intact:
        return skeleton_solver_demo::make_replay_session(make_inspection_record(make_solved(make_intact_maps(), {})));
    case inspected_case::mapless:
        return skeleton_solver_demo::make_replay_session(make_inspection_record(make_solved({}, {})));
    case inspected_case::refused:
        return skeleton_solver_demo::make_replay_session(
            make_inspection_record(skeleton_solver::input_refusal{.kind = skeleton_solver::refusal_kind::weight_count,
                                                                  .loop = skeleton_solver::loop_index{1},
                                                                  .index = skeleton_solver::input_edge_index{2},
                                                                  .detail = "planted"}));
    case inspected_case::edited:
        return make_edited_session();
    case inspected_case::restored:
        return make_restored_session();
    case inspected_case::unsolved:
        return skeleton_solver_demo::make_session(skeleton_solver_demo::make_solve_input(make_record_input()));
    case inspected_case::short_weights:
        return make_input_only_session({make_square_loop({1.5, 2})});
    case inspected_case::long_weights:
        return make_input_only_session({make_square_loop({1.5, 2, 3, 4, 5})});
    case inspected_case::no_loops:
        return make_input_only_session({});
    case inspected_case::empty_loop:
        return make_input_only_session({{.vertices = {}, .weights = {}}});
    }
    ADD_FAILURE() << "an inspected case that the fixtures do not name";
    return skeleton_solver_demo::make_session(skeleton_solver_demo::make_solve_input(make_record_input()));
}

skeleton_solver_demo::session make_edited_session()
{
    skeleton_solver_demo::session edited = skeleton_solver_demo::make_replay_session(
        make_inspection_record(make_solved(make_removal_maps(), make_inspection_diagnostics())));
    skeleton_solver_demo::make_edit(
        edited, skeleton_solver_demo::move_vertex{.vertex = {.loop = skeleton_solver::loop_index{0},
                                                             .vertex = skeleton_solver::input_vertex_index{0}},
                                                  .position = {.x = 0, .y = 1}});
    return edited;
}

skeleton_solver_demo::session make_restored_session()
{
    skeleton_solver_demo::session restored = make_edited_session();
    skeleton_solver_demo::undo_edit(restored);
    return restored;
}

skeleton_solver_demo::session make_input_only_session(std::vector<skeleton_solver_demo::input_loop> loops)
{
    return skeleton_solver_demo::make_session({.loops = std::move(loops),
                                               .perceptual_floor = std::nullopt,
                                               .noise_floor = std::nullopt,
                                               .winding = skeleton_solver::winding_policy::normalise});
}

skeleton_solver_oracle::case_record make_inspection_record(skeleton_solver::stepped_solve_outcome outcome)
{
    return {.input = make_record_input(), .outcome = std::move(outcome)};
}

skeleton_solver_oracle::case_input make_record_input()
{
    return {
        .loops = {{.vertices = {corner_a, corner_b, corner_c, corner_d}, .weights = std::vector<double>{1.5, 2, 3, 4}},
                  {.vertices = {{.x = 1, .y = 1}, {.x = 2, .y = 1}, {.x = 1, .y = 2}}, .weights = std::nullopt}},
        .perceptual_floor = std::nullopt,
        .noise_floor = std::nullopt,
        .winding = skeleton_solver::winding_policy::normalise};
}

skeleton_solver::stepped_solve_outcome make_solved(std::vector<skeleton_solver::loop_map> maps,
                                                   std::vector<skeleton_solver::diagnostic> diagnostics)
{
    return skeleton_solver::stepped_solve_result{.snapshots = {make_first_step()},
                                                 .result =
                                                     make_inspection_result(std::move(maps), std::move(diagnostics)),
                                                 .first_failed_snapshot = std::nullopt};
}

skeleton_solver::solve_result make_inspection_result(std::vector<skeleton_solver::loop_map> maps,
                                                     std::vector<skeleton_solver::diagnostic> diagnostics)
{
    bool const is_clean = diagnostics.empty();
    return {.graph = make_full_graph(),
            .diagnostics = std::move(diagnostics),
            .loop_maps = std::move(maps),
            .normalisation = {.centre = {.x = 2, .y = 2},
                              .to_unit_scale = skeleton_solver::to_unit_factor{0.25},
                              .from_unit_scale = skeleton_solver::from_unit_factor{4},
                              .degenerate_extent = false},
            .complete = is_clean};
}

std::vector<skeleton_solver::loop_map> make_removal_maps()
{
    return {{.vertex_to_node = {node_id{0}, std::nullopt, node_id{1}, node_id{2}},
             .edge_to_edge = {edge_id{0}, edge_id{0}, edge_id{1}, edge_id{2}},
             .reversed = true},
            {.vertex_to_node = {node_id{3}, node_id{4}, std::nullopt},
             .edge_to_edge = {edge_id{3}, edge_id{4}, edge_id{5}},
             .reversed = false}};
}

std::vector<skeleton_solver::loop_map> make_intact_maps()
{
    return {{.vertex_to_node = {node_id{0}, node_id{1}, node_id{2}, node_id{2}},
             .edge_to_edge = {edge_id{0}, edge_id{0}, edge_id{1}, edge_id{2}},
             .reversed = true},
            {.vertex_to_node = {node_id{3}, node_id{4}, node_id{5}},
             .edge_to_edge = {edge_id{3}, edge_id{4}, edge_id{5}},
             .reversed = false}};
}

std::vector<skeleton_solver::diagnostic> make_inspection_diagnostics()
{
    return {{.kind = skeleton_solver::diagnostic_kind::winding_normalised,
             .detail = "outline wound again",
             .causality = std::nullopt},
            {.kind = skeleton_solver::diagnostic_kind::step_failure, .detail = "", .causality = std::nullopt},
            {.kind = skeleton_solver::diagnostic_kind::causality_violation,
             .detail = "late",
             .causality = skeleton_solver::causality_detail{
                 .oracle = skeleton_solver::causality_oracle::offset, .element_id = edge_id{6}, .magnitude = 2}}};
}

skeleton_solver::node make_node(skeleton_solver::vector2 position, std::vector<edge_id> in_edges,
                                std::vector<edge_id> out_edges)
{
    return {.position = position,
            .in_edges = skeleton_solver::incoming_edge_ids{std::move(in_edges)},
            .out_edges = skeleton_solver::outgoing_edge_ids{std::move(out_edges)}};
}

// Seven nodes, the six exterior ones of the outline and the hole and one interior; eight edges, two interior.
skeleton_solver::graph make_full_graph()
{
    return {.nodes = {make_node({.x = 0, .y = 0}, {edge_id{2}}, {edge_id{0}, edge_id{6}, edge_id{7}}),
                      make_node({.x = 4, .y = 4}, {edge_id{0}}, {edge_id{1}}),
                      make_node({.x = 4, .y = 0}, {edge_id{1}}, {edge_id{2}}),
                      make_node({.x = 1, .y = 1}, {edge_id{5}}, {edge_id{3}}),
                      make_node({.x = 2, .y = 1}, {edge_id{3}}, {edge_id{4}}),
                      make_node({.x = 1, .y = 2}, {edge_id{4}}, {edge_id{5}}),
                      make_node({.x = 2, .y = 2}, {edge_id{6}}, {})},
            .edges = {{.source = node_id{0}, .target = node_id{1}, .basis = {.x = 1, .y = 0}},
                      {.source = node_id{1}, .target = node_id{2}, .basis = {.x = 0, .y = -1}},
                      {.source = node_id{2}, .target = node_id{0}, .basis = {.x = -1, .y = 1}},
                      {.source = node_id{3}, .target = node_id{4}, .basis = {.x = 0, .y = 1}},
                      {.source = node_id{4}, .target = node_id{5}, .basis = {.x = 1, .y = 0}},
                      {.source = node_id{5}, .target = node_id{3}, .basis = {.x = -1, .y = -1}},
                      {.source = node_id{0}, .target = node_id{6}, .basis = {.x = 1, .y = 1}},
                      {.source = node_id{0}, .target = std::nullopt, .basis = {.x = 0.5, .y = 0}}},
            .interior_edges = {{.edge_id = edge_id{6},
                                .clockwise_parent = skeleton_solver::clockwise_parent_id{edge_id{0}},
                                .widdershins_parent = skeleton_solver::widdershins_parent_id{edge_id{2}},
                                .length = skeleton_solver::length{2.5},
                                .max_offset = skeleton_solver::offset_time{0.25},
                                .culled = false},
                               {.edge_id = edge_id{7},
                                .clockwise_parent = skeleton_solver::clockwise_parent_id{edge_id{6}},
                                .widdershins_parent = skeleton_solver::widdershins_parent_id{edge_id{6}},
                                .length = skeleton_solver::length{1},
                                .max_offset = std::nullopt,
                                .culled = true}},
            .exterior_weights = {1.5, 3, 4, 1, 1, 1},
            .loops = {{.start = skeleton_solver::exterior_id{0}, .count = 3},
                      {.start = skeleton_solver::exterior_id{3}, .count = 3}},
            .num_exterior_nodes = 6};
}

// The step that holds the exterior nodes and edges alone.
skeleton_solver::graph make_first_step()
{
    skeleton_solver::graph first = make_full_graph();
    auto const exterior_count = static_cast<std::size_t>(first.num_exterior_nodes);
    first.nodes.resize(exterior_count);
    first.edges.resize(exterior_count);
    first.interior_edges.clear();
    return first;
}
}
