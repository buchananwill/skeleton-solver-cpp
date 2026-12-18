#include "demo_scenes.h"

#include <skeleton_solver/diagnostic.h>
#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/stepped_solve_result.h>
#include <skeleton_solver/vector2.h>

#include <optional>
#include <skeleton_solver_demo/scene.h>
#include <utility>
#include <vector>

namespace skeleton_solver_tests::detail
{
[[nodiscard]] skeleton_solver::graph make_square_graph();
[[nodiscard]] skeleton_solver::edge make_square_edge(int source, std::optional<int> target,
                                                     skeleton_solver::vector2 basis);
[[nodiscard]] std::vector<skeleton_solver::diagnostic> make_square_diagnostics();
void change_nodes(skeleton_solver::graph& graph, point_change const& change);

skeleton_solver_demo::scene make_square_scene()
{
    skeleton_solver::graph const last_step = make_square_graph();
    skeleton_solver::graph first_step = last_step;
    first_step.edges[5].target = std::nullopt;
    first_step.edges[7].target = std::nullopt;
    return skeleton_solver_demo::scene{
        .loops = {{{.x = 0, .y = 0}, {.x = 4, .y = 0}, {.x = 4, .y = 4}, {.x = 0, .y = 4}}},
        .outcome = skeleton_solver::stepped_solve_result{.snapshots = {first_step, last_step},
                                                         .result = {.graph = last_step,
                                                                    .diagnostics = make_square_diagnostics(),
                                                                    .loop_maps = {},
                                                                    .normalisation = {},
                                                                    .complete = false},
                                                         .first_failed_snapshot = 1U}};
}

skeleton_solver_demo::scene make_refused_scene(std::vector<std::vector<skeleton_solver::vector2>> loops,
                                               skeleton_solver::input_refusal refusal)
{
    return skeleton_solver_demo::scene{.loops = std::move(loops), .outcome = std::move(refusal)};
}

skeleton_solver::stepped_solve_result& get_stepped(skeleton_solver_demo::scene& drawn)
{
    return std::get<skeleton_solver::stepped_solve_result>(drawn.outcome);
}

void change_points(skeleton_solver_demo::scene& drawn, point_change const& change)
{
    for (auto& loop : drawn.loops)
    {
        for (auto& vertex : loop)
        {
            vertex = change(vertex);
        }
    }
    skeleton_solver::stepped_solve_result& stepped = get_stepped(drawn);
    change_nodes(stepped.result.graph, change);
    for (auto& snapshot : stepped.snapshots)
    {
        change_nodes(snapshot, change);
    }
}

skeleton_solver::graph make_square_graph()
{
    std::vector<skeleton_solver::vector2> const positions{
        {.x = 0, .y = 0}, {.x = 4, .y = 0}, {.x = 4, .y = 4}, {.x = 0, .y = 4}, {.x = 2, .y = 2}};
    skeleton_solver::graph graph;
    for (auto const& position : positions)
    {
        graph.nodes.push_back(skeleton_solver::node{.position = position, .in_edges = {}, .out_edges = {}});
    }
    graph.edges = {make_square_edge(0, 1, {.x = 1, .y = 0}),
                   make_square_edge(1, 2, {.x = 0, .y = 1}),
                   make_square_edge(2, 3, {.x = -1, .y = 0}),
                   make_square_edge(3, 0, {.x = 0, .y = -1}),
                   make_square_edge(0, 4, {.x = 0.5, .y = 0.5}),
                   make_square_edge(1, 4, {.x = -0.5, .y = 0.5}),
                   make_square_edge(2, std::nullopt, {.x = -0.5, .y = -0.25}),
                   make_square_edge(3, 4, {.x = 0.5, .y = -0.5})};
    for (int id = 4; id < 8; ++id)
    {
        graph.interior_edges.push_back(skeleton_solver::interior_edge{.edge_id = skeleton_solver::edge_id{id},
                                                                      .clockwise_parent = {},
                                                                      .widdershins_parent = {},
                                                                      .length = {},
                                                                      .max_offset = std::nullopt,
                                                                      .culled = id == 7});
    }
    graph.num_exterior_nodes = 4;
    return graph;
}

skeleton_solver::edge make_square_edge(int source, std::optional<int> target, skeleton_solver::vector2 basis)
{
    std::optional<skeleton_solver::node_id> const reached =
        target ? std::optional{skeleton_solver::node_id{*target}} : std::nullopt;
    return skeleton_solver::edge{.source = skeleton_solver::node_id{source}, .target = reached, .basis = basis};
}

std::vector<skeleton_solver::diagnostic> make_square_diagnostics()
{
    skeleton_solver::causality_detail const at_node{.oracle = skeleton_solver::causality_oracle::clearance,
                                                    .element_id = skeleton_solver::node_id{4},
                                                    .magnitude = 0.5};
    skeleton_solver::causality_detail const at_edge{.oracle = skeleton_solver::causality_oracle::offset,
                                                    .element_id = skeleton_solver::edge_id{5},
                                                    .magnitude = 1.5};
    return {{.kind = skeleton_solver::diagnostic_kind::causality_violation, .detail = {}, .causality = at_node},
            {.kind = skeleton_solver::diagnostic_kind::causality_violation, .detail = {}, .causality = at_edge},
            {.kind = skeleton_solver::diagnostic_kind::step_failure, .detail = {}, .causality = std::nullopt}};
}

void change_nodes(skeleton_solver::graph& graph, point_change const& change)
{
    for (auto& node : graph.nodes)
    {
        node.position = change(node.position);
    }
}
}
