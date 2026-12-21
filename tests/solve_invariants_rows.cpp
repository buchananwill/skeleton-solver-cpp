#include "solve_invariants_rows.h"

#include "edge_queries.h"
#include "wall_time.h"

#include <skeleton_solver/diagnostic.h>
#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/solve_result.h>
#include <skeleton_solver/vector2.h>

#include <algorithm>
#include <optional>
#include <string>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::clockwise_parent_id;
using skeleton_solver::diagnostic;
using skeleton_solver::diagnostic_kind;
using skeleton_solver::edge;
using skeleton_solver::edge_id;
using skeleton_solver::exterior_id;
using skeleton_solver::graph;
using skeleton_solver::interior_edge;
using skeleton_solver::loop;
using skeleton_solver::node;
using skeleton_solver::node_id;
using skeleton_solver::solve_result;
using skeleton_solver::vector2;
using skeleton_solver::detail::distance_to_wall_line;
using skeleton_solver::detail::find_dating_wall;
using skeleton_solver::detail::get_edge;
using skeleton_solver::detail::get_node;

using findings = std::vector<std::string>;

[[nodiscard]] edge_id first_interior_id(graph const& solved);
[[nodiscard]] std::optional<edge_id> find_ridge(graph const& solved);
[[nodiscard]] std::optional<node_id> find_farthest_wall_node(graph const& solved, exterior_id wall);
[[nodiscard]] findings plant_incomplete(solve_result& result);
[[nodiscard]] findings plant_foreign_diagnostic(solve_result& result);
[[nodiscard]] findings plant_source_outside(solve_result& result);
[[nodiscard]] findings plant_in_edge_outside(solve_result& result);
[[nodiscard]] findings plant_slot_id(solve_result& result);
[[nodiscard]] findings plant_parent_not_wall(solve_result& result);
[[nodiscard]] findings plant_missing_out_edge(solve_result& result);
[[nodiscard]] findings plant_missing_in_edge(solve_result& result);
[[nodiscard]] findings plant_descending_in_edges(solve_result& result);
[[nodiscard]] findings plant_culled_elsewhere(solve_result& result);
[[nodiscard]] findings plant_unculled_at_source(solve_result& result);
[[nodiscard]] findings plant_no_target(solve_result& result);
[[nodiscard]] findings plant_off_every_arc(solve_result& result);
[[nodiscard]] findings plant_cycle_rank(solve_result& result);
[[nodiscard]] findings plant_wall_without_walk(solve_result& result);
[[nodiscard]] findings plant_wall_without_target(solve_result& result);
[[nodiscard]] findings plant_node_on_far_corner(solve_result& result);
[[nodiscard]] findings plant_basis_against_travel(solve_result& result);
[[nodiscard]] findings plant_rates_reversed(solve_result& result);

std::vector<unsound_row> make_unsound_rows()
{
    return {
        {.name = "incomplete", .make_unsound = plant_incomplete},
        {.name = "foreign_diagnostic", .make_unsound = plant_foreign_diagnostic},
        {.name = "source_outside_the_nodes", .make_unsound = plant_source_outside},
        {.name = "in_edge_outside_the_edges", .make_unsound = plant_in_edge_outside},
        {.name = "interior_edge_off_its_slot", .make_unsound = plant_slot_id},
        {.name = "parent_that_is_no_wall", .make_unsound = plant_parent_not_wall},
        {.name = "edge_missing_from_out_edges", .make_unsound = plant_missing_out_edge},
        {.name = "edge_missing_from_in_edges", .make_unsound = plant_missing_in_edge},
        {.name = "descending_in_edges", .make_unsound = plant_descending_in_edges},
        {.name = "culled_edge_ending_elsewhere", .make_unsound = plant_culled_elsewhere},
        {.name = "unculled_edge_ending_at_its_source", .make_unsound = plant_unculled_at_source},
        {.name = "interior_edge_without_target", .make_unsound = plant_no_target},
        {.name = "exterior_node_on_no_arc", .make_unsound = plant_off_every_arc},
        {.name = "cycle_rank_over_the_hole_count", .make_unsound = plant_cycle_rank},
        {.name = "wall_without_a_walk", .make_unsound = plant_wall_without_walk},
        {.name = "wall_without_a_target", .make_unsound = plant_wall_without_target},
        {.name = "node_moved_to_a_far_corner", .make_unsound = plant_node_on_far_corner},
        {.name = "basis_against_travel", .make_unsound = plant_basis_against_travel},
        {.name = "every_rate_reversed", .make_unsound = plant_rates_reversed},
    };
}

edge_id first_interior_id(graph const& solved)
{
    return solved.interior_edges.front().edge_id;
}

std::optional<edge_id> find_ridge(graph const& solved)
{
    for (interior_edge const& interior : solved.interior_edges)
    {
        edge const& found = get_edge(solved, interior.edge_id);
        bool const is_between_interior_nodes = found.target && found.source.value >= solved.num_exterior_nodes
                                               && found.target->value >= solved.num_exterior_nodes;
        if (is_between_interior_nodes)
        {
            return interior.edge_id;
        }
    }
    return std::nullopt;
}

std::optional<node_id> find_farthest_wall_node(graph const& solved, exterior_id wall)
{
    std::optional<node_id> farthest;
    double farthest_distance = 0;
    for (int at = 0; at < solved.num_exterior_nodes; ++at)
    {
        double const distance = distance_to_wall_line(solved, wall, get_node(solved, node_id{at}).position);
        if (distance > farthest_distance)
        {
            farthest = node_id{at};
            farthest_distance = distance;
        }
    }
    return farthest;
}

findings plant_incomplete(solve_result& result)
{
    result.complete = false;
    return {"the solve is not complete"};
}

findings plant_foreign_diagnostic(solve_result& result)
{
    result.diagnostics.push_back(
        diagnostic{.kind = diagnostic_kind::step_failure, .detail = {}, .causality = std::nullopt});
    return {"diagnostic " + std::to_string(result.diagnostics.size() - 1) + " of kind"};
}

findings plant_source_outside(solve_result& result)
{
    get_edge(result.graph, edge_id{0}).source = node_id{100000};
    return {"edge 0 has a source outside the nodes"};
}

findings plant_in_edge_outside(solve_result& result)
{
    result.graph.nodes.front().in_edges.value.push_back(edge_id{100000});
    return {"node 0 has an in_edge outside the edges"};
}

findings plant_slot_id(solve_result& result)
{
    result.graph.interior_edges.front().edge_id = edge_id{result.graph.num_exterior_nodes + 1};
    return {"interior edge 0 does not carry the id of its slot"};
}

findings plant_parent_not_wall(solve_result& result)
{
    interior_edge& first = result.graph.interior_edges.front();
    first.clockwise_parent = clockwise_parent_id{edge_id{result.graph.num_exterior_nodes}};
    return {"interior edge " + std::to_string(first.edge_id.value) + " has a parent that is no wall"};
}

findings plant_missing_out_edge(solve_result& result)
{
    node_id const source = get_edge(result.graph, edge_id{0}).source;
    get_node(result.graph, source).out_edges.value.clear();
    return {"edge 0 is not in the out_edges of its source node " + std::to_string(source.value)};
}

findings plant_missing_in_edge(solve_result& result)
{
    edge_id const first = first_interior_id(result.graph);
    std::optional<node_id> const target = get_edge(result.graph, first).target;
    if (!target)
    {
        return {};
    }
    std::erase(get_node(result.graph, *target).in_edges.value, first);
    return {"edge " + std::to_string(first.value) + " is not in the in_edges of its target node "
            + std::to_string(target->value)};
}

findings plant_descending_in_edges(solve_result& result)
{
    auto const has_two_in_edges = [](node const& found) { return found.in_edges.value.size() >= 2; };
    auto const crowded = std::ranges::find_if(result.graph.nodes, has_two_in_edges);
    if (crowded == result.graph.nodes.end())
    {
        return {};
    }
    std::ranges::reverse(crowded->in_edges.value);
    return {"the in_edges of node " + std::to_string(crowded - result.graph.nodes.begin()) + " do not ascend"};
}

findings plant_culled_elsewhere(solve_result& result)
{
    result.graph.interior_edges.front().culled = true;
    return {"culled edge " + std::to_string(first_interior_id(result.graph).value) + " does not end at its source"};
}

findings plant_unculled_at_source(solve_result& result)
{
    edge_id const first = first_interior_id(result.graph);
    edge& found = get_edge(result.graph, first);
    found.target = found.source;
    return {"edge " + std::to_string(first.value) + " ends at its source and is not culled"};
}

findings plant_no_target(solve_result& result)
{
    edge_id const first = first_interior_id(result.graph);
    get_edge(result.graph, first).target.reset();
    return {"interior edge " + std::to_string(first.value) + " has no target"};
}

findings plant_off_every_arc(solve_result& result)
{
    edge_id const first = first_interior_id(result.graph);
    edge& found = get_edge(result.graph, first);
    if (found.source.value >= result.graph.num_exterior_nodes)
    {
        return {};
    }
    found.target = found.source;
    result.graph.interior_edges.front().culled = true;
    return {"exterior node " + std::to_string(found.source.value) + " is on no arc"};
}

findings plant_cycle_rank(solve_result& result)
{
    result.graph.loops.push_back(loop{});
    return {"the arcs have cycle rank 0 where the hole count is 1"};
}

findings plant_wall_without_walk(solve_result& result)
{
    for (interior_edge const& interior : result.graph.interior_edges)
    {
        get_edge(result.graph, interior.edge_id).target.reset();
    }
    return {"wall 0 has no interior walk from its source to its target"};
}

findings plant_wall_without_target(solve_result& result)
{
    get_edge(result.graph, edge_id{0}).target.reset();
    return {"wall 0 has no target"};
}

findings plant_node_on_far_corner(solve_result& result)
{
    std::optional<edge_id> const ridge = find_ridge(result.graph);
    if (!ridge)
    {
        return {};
    }
    node_id const moved = get_edge(result.graph, *ridge).source;
    std::optional<exterior_id> const wall = find_dating_wall(result.graph, moved);
    std::optional<node_id> const corner = wall ? find_farthest_wall_node(result.graph, *wall) : std::nullopt;
    if (!corner)
    {
        return {};
    }
    get_node(result.graph, moved).position = get_node(result.graph, *corner).position;
    return {"clearance: node " + std::to_string(moved.value) + " lies short of its clearance",
            "offset: interior edge " + std::to_string(ridge->value) + " runs backwards in time"};
}

findings plant_basis_against_travel(solve_result& result)
{
    edge_id const first = first_interior_id(result.graph);
    vector2& basis = get_edge(result.graph, first).basis;
    basis = vector2{.x = -basis.x, .y = -basis.y};
    return {"direction: interior edge " + std::to_string(first.value) + " ends behind its source"};
}

findings plant_rates_reversed(solve_result& result)
{
    for (interior_edge const& interior : result.graph.interior_edges)
    {
        vector2& basis = get_edge(result.graph, interior.edge_id).basis;
        basis = vector2{.x = -basis.x, .y = -basis.y};
    }
    return {"rate: interior edge"};
}
}
