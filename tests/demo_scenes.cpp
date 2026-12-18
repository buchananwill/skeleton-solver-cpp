#include "demo_scenes.h"

#include "picture_reading.h"

#include <skeleton_solver/diagnostic.h>
#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/stepped_solve_result.h>
#include <skeleton_solver/vector2.h>

#include <optional>
#include <skeleton_solver_demo/scene.h>
#include <skeleton_solver_demo/svg.h>
#include <utility>
#include <vector>

namespace skeleton_solver_tests::detail
{
[[nodiscard]] skeleton_solver::graph make_square_graph();
[[nodiscard]] std::vector<skeleton_solver::diagnostic> make_square_diagnostics();
void change_nodes(skeleton_solver::graph& graph, point_change const& change);

std::vector<skeleton_solver::vector2> make_square_loop()
{
    return {{.x = 0, .y = 0}, {.x = 4, .y = 0}, {.x = 4, .y = 4}, {.x = 0, .y = 4}};
}

skeleton_solver_demo::scene make_square_scene()
{
    skeleton_solver::graph const last_step = make_square_graph();
    skeleton_solver::graph first_step = last_step;
    first_step.edges[5].target = std::nullopt;
    first_step.edges[7].target = std::nullopt;
    return skeleton_solver_demo::scene{
        .loops = {make_square_loop()},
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

drawn_page draw_page(skeleton_solver_demo::scene const& drawn)
{
    return parse_picture(skeleton_solver_demo::draw_svg(drawn));
}

skeleton_solver::graph make_square_graph()
{
    std::vector<skeleton_solver::vector2> positions = make_square_loop();
    positions.push_back({.x = 2, .y = 2});
    std::vector<skeleton_solver::node> nodes;
    for (auto const& position : positions)
    {
        nodes.push_back(skeleton_solver::node{.position = position, .in_edges = {}, .out_edges = {}});
    }
    std::vector<skeleton_solver::interior_edge> interior_edges;
    for (int id = 4; id < 8; ++id)
    {
        interior_edges.push_back(skeleton_solver::interior_edge{.edge_id = skeleton_solver::edge_id{id},
                                                                .clockwise_parent = {},
                                                                .widdershins_parent = {},
                                                                .length = {},
                                                                .max_offset = std::nullopt,
                                                                .culled = id == 7});
    }
    using skeleton_solver::node_id;
    return skeleton_solver::graph{
        .nodes = std::move(nodes),
        .edges = {{.source = node_id{0}, .target = node_id{1}, .basis = {.x = 1, .y = 0}},
                  {.source = node_id{1}, .target = node_id{2}, .basis = {.x = 0, .y = 1}},
                  {.source = node_id{2}, .target = node_id{3}, .basis = {.x = -1, .y = 0}},
                  {.source = node_id{3}, .target = node_id{0}, .basis = {.x = 0, .y = -1}},
                  {.source = node_id{0}, .target = node_id{4}, .basis = {.x = 0.5, .y = 0.5}},
                  {.source = node_id{1}, .target = node_id{4}, .basis = {.x = -0.5, .y = 0.5}},
                  {.source = node_id{2}, .target = std::nullopt, .basis = {.x = -0.5, .y = -0.25}},
                  {.source = node_id{3}, .target = node_id{4}, .basis = {.x = 0.5, .y = -0.5}}},
        .interior_edges = std::move(interior_edges),
        .exterior_weights = {},
        .loops = {},
        .num_exterior_nodes = 4};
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
