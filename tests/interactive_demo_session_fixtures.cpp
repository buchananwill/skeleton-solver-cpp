#include "interactive_demo_edit_rows.h"
#include "interactive_demo_session_rows.h"

#include <skeleton_solver/diagnostic.h>
#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/stepped_solve_result.h>
#include <skeleton_solver/vector2.h>
#include <skeleton_solver/winding_policy.h>

#include <cstddef>
#include <functional>
#include <optional>
#include <skeleton_solver_demo/edit.h>
#include <skeleton_solver_demo/selection.h>
#include <skeleton_solver_demo/session.h>
#include <skeleton_solver_demo/solve_input.h>
#include <skeleton_solver_oracle/case_record.h>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace skeleton_solver_tests::detail
{
[[nodiscard]] skeleton_solver::graph make_marked_graph(int mark);
[[nodiscard]] skeleton_solver_oracle::case_input make_square_case_input();
[[nodiscard]] std::vector<skeleton_solver::diagnostic> make_session_diagnostics();

skeleton_solver_oracle::case_record make_solved_record()
{
    return make_solved_record_of(3);
}

skeleton_solver_oracle::case_record make_solved_record_of(std::size_t snapshot_count)
{
    std::vector<skeleton_solver::graph> snapshots;
    for (std::size_t place = 0; place < snapshot_count; ++place)
    {
        snapshots.push_back(make_marked_graph(get_snapshot_mark(static_cast<int>(place))));
    }
    return {.input = make_square_case_input(),
            .outcome = skeleton_solver::stepped_solve_result{.snapshots = std::move(snapshots),
                                                             .result = {.graph = make_marked_graph(result_mark),
                                                                        .diagnostics = make_session_diagnostics(),
                                                                        .loop_maps = {},
                                                                        .normalisation = {},
                                                                        .complete = true},
                                                             .first_failed_snapshot = std::size_t{9}}};
}

skeleton_solver_oracle::case_record make_refused_record(skeleton_solver::input_refusal refusal)
{
    return {.input = make_square_case_input(), .outcome = std::move(refusal)};
}

skeleton_solver_oracle::case_record make_too_few_vertices_record()
{
    return make_refused_record({.kind = skeleton_solver::refusal_kind::too_few_vertices,
                                .loop = skeleton_solver::loop_index{0},
                                .index = std::nullopt,
                                .detail = "refused"});
}

skeleton_solver_demo::session make_recorded_session(skeleton_solver_oracle::case_record const& record)
{
    skeleton_solver_demo::session opened = skeleton_solver_demo::make_replay_session(record);
    skeleton_solver_demo::show_origin(opened, skeleton_solver_demo::shown_origin::recorded);
    return opened;
}

skeleton_solver_demo::edit make_move(int vertex, skeleton_solver::vector2 position)
{
    return skeleton_solver_demo::move_vertex{
        .vertex = {.loop = skeleton_solver::loop_index{0}, .vertex = skeleton_solver::input_vertex_index{vertex}},
        .position = position};
}

skeleton_solver_demo::solve_input make_square_moved(int vertex, skeleton_solver::vector2 position)
{
    std::vector<skeleton_solver::vector2> corners{corner_a, corner_b, corner_c, corner_d};
    corners[static_cast<std::size_t>(vertex)] = position;
    return make_loops_input({{.vertices = std::move(corners), .weights = {}}});
}

std::size_t count_undoable_edits(skeleton_solver_demo::edit_history history)
{
    std::size_t count = 0;
    while (history.undo())
    {
        ++count;
    }
    return count;
}

std::size_t count_states(skeleton_solver_demo::edit_history history)
{
    while (history.undo())
    {
    }
    std::size_t count = 1;
    while (history.redo())
    {
        ++count;
    }
    return count;
}

skeleton_solver_demo::solve_input get_state(skeleton_solver_demo::edit_history history, std::size_t place)
{
    while (history.undo())
    {
    }
    for (std::size_t step = 0; step < place; ++step)
    {
        history.redo();
    }
    return history.get_current();
}

std::optional<std::size_t> find_result_snapshot_count(skeleton_solver_demo::session const& shown)
{
    std::optional<std::reference_wrapper<skeleton_solver::stepped_solve_outcome const>> const outcome =
        skeleton_solver_demo::get_shown_outcome(shown);
    if (!outcome || !std::holds_alternative<skeleton_solver::stepped_solve_result>(outcome->get()))
    {
        return std::nullopt;
    }
    return std::get<skeleton_solver::stepped_solve_result>(outcome->get()).snapshots.size();
}

std::optional<int> get_shown_mark(skeleton_solver_demo::session const& shown)
{
    std::optional<std::reference_wrapper<skeleton_solver::graph const>> const graph =
        skeleton_solver_demo::get_shown_graph(shown);
    if (!graph)
    {
        return std::nullopt;
    }
    return graph->get().num_exterior_nodes;
}

std::string describe_selection(skeleton_solver_demo::selection const& chosen)
{
    if (std::holds_alternative<skeleton_solver::loop_index>(chosen))
    {
        return "loop " + std::to_string(std::get<skeleton_solver::loop_index>(chosen).value);
    }
    if (std::holds_alternative<skeleton_solver_demo::loop_vertex>(chosen))
    {
        auto const vertex = std::get<skeleton_solver_demo::loop_vertex>(chosen);
        return "vertex " + std::to_string(vertex.loop.value) + " " + std::to_string(vertex.vertex.value);
    }
    if (std::holds_alternative<skeleton_solver_demo::loop_edge>(chosen))
    {
        auto const edge = std::get<skeleton_solver_demo::loop_edge>(chosen);
        return "edge " + std::to_string(edge.loop.value) + " " + std::to_string(edge.edge.value);
    }
    if (std::holds_alternative<skeleton_solver::node_id>(chosen))
    {
        return "node " + std::to_string(std::get<skeleton_solver::node_id>(chosen).value);
    }
    if (std::holds_alternative<skeleton_solver::edge_id>(chosen))
    {
        return "graph edge " + std::to_string(std::get<skeleton_solver::edge_id>(chosen).value);
    }
    return "none";
}

skeleton_solver::graph make_marked_graph(int mark)
{
    return {.nodes = {},
            .edges = {},
            .interior_edges = {},
            .exterior_weights = {},
            .loops = {},
            .num_exterior_nodes = mark};
}

skeleton_solver_oracle::case_input make_square_case_input()
{
    return {.loops = {{.vertices = {corner_a, corner_b, corner_c, corner_d}, .weights = std::nullopt}},
            .perceptual_floor = std::nullopt,
            .noise_floor = std::nullopt,
            .winding = skeleton_solver::winding_policy::normalise};
}

std::vector<skeleton_solver::diagnostic> make_session_diagnostics()
{
    return {
        {.kind = skeleton_solver::diagnostic_kind::causality_violation,
         .detail = "at a node",
         .causality = skeleton_solver::causality_detail{.oracle = skeleton_solver::causality_oracle::clearance,
                                                        .element_id = skeleton_solver::node_id{7},
                                                        .magnitude = 0.5}},
        {.kind = skeleton_solver::diagnostic_kind::causality_violation,
         .detail = "at an edge",
         .causality = skeleton_solver::causality_detail{.oracle = skeleton_solver::causality_oracle::offset,
                                                        .element_id = skeleton_solver::edge_id{5},
                                                        .magnitude = 1.5}},
        {.kind = skeleton_solver::diagnostic_kind::winding_normalised, .detail = "at none", .causality = std::nullopt}};
}
}
