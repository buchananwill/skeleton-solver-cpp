#include "solve_invariants_rows.h"

#include "edge_queries.h"
#include "oracle_reader_outcome_rows.h"
#include "vector_math.h"
#include "wall_time.h"

#include <skeleton_solver/diagnostic.h>
#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/solve_result.h>

#include <algorithm>
#include <optional>
#include <string>
#include <utility>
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
using skeleton_solver::widdershins_parent_id;
using skeleton_solver::detail::distance_to_wall_line;
using skeleton_solver::detail::find_dating_wall;
using skeleton_solver::detail::get_edge;
using skeleton_solver::detail::get_node;
using skeleton_solver::detail::negate;

inline constexpr int outside_every_table = 100000;

[[nodiscard]] expected_line finding_start(std::string text);
[[nodiscard]] edge_id first_interior_id(graph const& solved);
[[nodiscard]] bool is_ridge(graph const& solved, edge const& travelled);
[[nodiscard]] std::optional<edge_id> find_ridge(graph const& solved);
[[nodiscard]] std::optional<node_id> find_farthest_wall_node(graph const& solved, exterior_id wall);
void add_diagnostic(solve_result& result, diagnostic_kind kind);
void change_incomplete(solve_result& result);
void change_foreign_diagnostic(solve_result& result);
void change_winding_normalised(solve_result& result);
void change_vertices_canonicalised(solve_result& result);
void change_source_outside(solve_result& result);
void change_target_outside(solve_result& result);
void change_in_edge_outside(solve_result& result);
void change_out_edge_outside(solve_result& result);
void change_wall_count(solve_result& result);
void change_slot_id(solve_result& result);
void change_clockwise_parent(solve_result& result);
void change_widdershins_parent(solve_result& result);
void change_missing_out_edge(solve_result& result);
void change_missing_in_edge(solve_result& result);
void change_descending_in_edges(solve_result& result);
void change_culled_elsewhere(solve_result& result);
void change_unculled_at_source(solve_result& result);
void change_no_target(solve_result& result);
void change_off_every_arc(solve_result& result);
void change_arcs_split(solve_result& result);
void change_hole_count(solve_result& result);
void change_cycle_rank(solve_result& result);
void change_wall_without_walk(solve_result& result);
void change_wall_without_target(solve_result& result);
void change_wall_source(solve_result& result);
void change_node_to_far_corner(solve_result& result);
void change_basis_against_travel(solve_result& result);
void change_rates_reversed(solve_result& result);

std::vector<changed_solve_row> make_changed_solve_rows()
{
    return {
        {.name = "incomplete", .lines = {finding_start("the solve is not complete")}, .change = change_incomplete},
        {.name = "foreign_diagnostic",
         .lines = {finding_start("diagnostic 0 of kind step_failure")},
         .change = change_foreign_diagnostic},
        {.name = "winding_normalised_is_allowed", .lines = {}, .change = change_winding_normalised},
        {.name = "vertices_canonicalised_is_allowed", .lines = {}, .change = change_vertices_canonicalised},
        {.name = "source_outside_the_nodes",
         .lines = {finding_start("edge 0 has a source outside the nodes")},
         .change = change_source_outside},
        {.name = "target_outside_the_nodes",
         .lines = {finding_start("edge 0 has a target outside the nodes")},
         .change = change_target_outside},
        {.name = "in_edge_outside_the_edges",
         .lines = {finding_start("node 0 has an in_edge outside the edges")},
         .change = change_in_edge_outside},
        {.name = "out_edge_outside_the_edges",
         .lines = {finding_start("node 0 has an out_edge outside the edges")},
         .change = change_out_edge_outside},
        {.name = "wall_count_over_the_nodes",
         .lines = {finding_start("num_exterior_nodes 100000 exceeds the nodes or the edges")},
         .change = change_wall_count},
        {.name = "interior_edge_off_its_slot",
         .lines = {finding_start("interior edge 0 does not carry the id of its slot")},
         .change = change_slot_id},
        {.name = "clockwise_parent_that_is_no_wall",
         .lines = {finding_start("interior edge 5 has a parent that is no wall")},
         .change = change_clockwise_parent},
        {.name = "widdershins_parent_that_is_no_wall",
         .lines = {finding_start("interior edge 5 has a parent that is no wall")},
         .change = change_widdershins_parent},
        {.name = "edge_missing_from_out_edges",
         .lines = {finding_start("edge 0 is not in the out_edges of its source node 0")},
         .change = change_missing_out_edge},
        {.name = "edge_missing_from_in_edges",
         .lines = {finding_start("edge 5 is not in the in_edges of its target node 5")},
         .change = change_missing_in_edge},
        {.name = "descending_in_edges",
         .lines = {finding_start("the in_edges of node 5 do not ascend")},
         .change = change_descending_in_edges},
        {.name = "culled_edge_ending_elsewhere",
         .lines = {finding_start("culled edge 5 does not end at its source")},
         .change = change_culled_elsewhere},
        {.name = "unculled_edge_ending_at_its_source",
         .lines = {finding_start("edge 5 ends at its source and is not culled")},
         .change = change_unculled_at_source},
        {.name = "interior_edge_without_target",
         .lines = {finding_start("interior edge 5 has no target")},
         .change = change_no_target},
        {.name = "exterior_node_on_no_arc",
         .lines = {finding_start("exterior node 0 is on no arc")},
         .change = change_off_every_arc},
        {.name = "arcs_split_in_two",
         .lines = {finding_start("the arcs form 2 connected graphs, not one")},
         .change = change_arcs_split},
        {.name = "hole_count_over_the_cycle_rank",
         .lines = {finding_start("the arcs have cycle rank 0 where the hole count is 1")},
         .change = change_hole_count},
        {.name = "cycle_rank_over_the_hole_count",
         .lines = {finding_start("the arcs have cycle rank 1 where the hole count is 0")},
         .change = change_cycle_rank},
        {.name = "wall_without_a_walk",
         .lines = {finding_start("wall 0 has no interior walk from its source to its target")},
         .change = change_wall_without_walk},
        {.name = "wall_without_a_target",
         .lines = {finding_start("wall 0 has no target")},
         .change = change_wall_without_target},
        {.name = "wall_source_off_its_index",
         .lines = {finding_start("wall 0 has no interior walk from its source to its target")},
         .change = change_wall_source},
        {.name = "node_moved_to_a_far_corner",
         .lines = {finding_start("clearance: node 5 lies short of its clearance"),
                   finding_start("offset: interior edge 10 runs backwards in time")},
         .change = change_node_to_far_corner},
        {.name = "basis_against_travel",
         .lines = {finding_start("direction: interior edge 5 ends behind its source")},
         .change = change_basis_against_travel},
        {.name = "every_rate_reversed",
         .lines = {finding_start("rate: interior edge")},
         .change = change_rates_reversed},
    };
}

expected_line finding_start(std::string text)
{
    return expected_line{.place = difference_place{std::move(text)}};
}

edge_id first_interior_id(graph const& solved)
{
    return solved.interior_edges.front().edge_id;
}

bool is_ridge(graph const& solved, edge const& travelled)
{
    return travelled.target && travelled.source.value >= solved.num_exterior_nodes
           && travelled.target->value >= solved.num_exterior_nodes;
}

std::optional<edge_id> find_ridge(graph const& solved)
{
    for (interior_edge const& interior : solved.interior_edges)
    {
        if (is_ridge(solved, get_edge(solved, interior.edge_id)))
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

void add_diagnostic(solve_result& result, diagnostic_kind kind)
{
    result.diagnostics.push_back(diagnostic{.kind = kind, .detail = {}, .causality = std::nullopt});
}

void change_incomplete(solve_result& result)
{
    result.complete = false;
}

void change_foreign_diagnostic(solve_result& result)
{
    add_diagnostic(result, diagnostic_kind::step_failure);
}

void change_winding_normalised(solve_result& result)
{
    add_diagnostic(result, diagnostic_kind::winding_normalised);
}

void change_vertices_canonicalised(solve_result& result)
{
    add_diagnostic(result, diagnostic_kind::vertices_canonicalised);
}

void change_source_outside(solve_result& result)
{
    get_edge(result.graph, edge_id{0}).source = node_id{outside_every_table};
}

void change_target_outside(solve_result& result)
{
    get_edge(result.graph, edge_id{0}).target = node_id{outside_every_table};
}

void change_in_edge_outside(solve_result& result)
{
    result.graph.nodes.front().in_edges.value.push_back(edge_id{outside_every_table});
}

void change_out_edge_outside(solve_result& result)
{
    result.graph.nodes.front().out_edges.value.push_back(edge_id{outside_every_table});
}

void change_wall_count(solve_result& result)
{
    result.graph.num_exterior_nodes = outside_every_table;
}

void change_slot_id(solve_result& result)
{
    result.graph.interior_edges.front().edge_id = edge_id{result.graph.num_exterior_nodes + 1};
}

void change_clockwise_parent(solve_result& result)
{
    result.graph.interior_edges.front().clockwise_parent =
        clockwise_parent_id{edge_id{result.graph.num_exterior_nodes}};
}

void change_widdershins_parent(solve_result& result)
{
    result.graph.interior_edges.front().widdershins_parent =
        widdershins_parent_id{edge_id{result.graph.num_exterior_nodes}};
}

void change_missing_out_edge(solve_result& result)
{
    node_id const source = get_edge(result.graph, edge_id{0}).source;
    get_node(result.graph, source).out_edges.value.clear();
}

void change_missing_in_edge(solve_result& result)
{
    edge_id const first = first_interior_id(result.graph);
    std::optional<node_id> const target = get_edge(result.graph, first).target;
    if (target)
    {
        std::erase(get_node(result.graph, *target).in_edges.value, first);
    }
}

void change_descending_in_edges(solve_result& result)
{
    auto const has_two_in_edges = [](node const& candidate) { return candidate.in_edges.value.size() >= 2; };
    auto const crowded = std::ranges::find_if(result.graph.nodes, has_two_in_edges);
    if (crowded != result.graph.nodes.end())
    {
        std::ranges::reverse(crowded->in_edges.value);
    }
}

void change_culled_elsewhere(solve_result& result)
{
    result.graph.interior_edges.front().culled = true;
}

void change_unculled_at_source(solve_result& result)
{
    edge& travelled = get_edge(result.graph, first_interior_id(result.graph));
    travelled.target = travelled.source;
}

void change_no_target(solve_result& result)
{
    get_edge(result.graph, first_interior_id(result.graph)).target.reset();
}

void change_off_every_arc(solve_result& result)
{
    edge& travelled = get_edge(result.graph, first_interior_id(result.graph));
    if (travelled.source.value < result.graph.num_exterior_nodes)
    {
        travelled.target = travelled.source;
        result.graph.interior_edges.front().culled = true;
    }
}

void change_arcs_split(solve_result& result)
{
    for (interior_edge& interior : result.graph.interior_edges)
    {
        if (is_ridge(result.graph, get_edge(result.graph, interior.edge_id)))
        {
            interior.culled = true;
        }
    }
}

void change_hole_count(solve_result& result)
{
    result.graph.loops.push_back(loop{});
}

void change_cycle_rank(solve_result& result)
{
    edge_id const last = result.graph.interior_edges.back().edge_id;
    get_edge(result.graph, last).target = node_id{0};
}

void change_wall_without_walk(solve_result& result)
{
    for (interior_edge const& interior : result.graph.interior_edges)
    {
        get_edge(result.graph, interior.edge_id).target.reset();
    }
}

void change_wall_without_target(solve_result& result)
{
    get_edge(result.graph, edge_id{0}).target.reset();
}

void change_wall_source(solve_result& result)
{
    get_edge(result.graph, edge_id{0}).source = node_id{2};
}

void change_node_to_far_corner(solve_result& result)
{
    std::optional<edge_id> const ridge = find_ridge(result.graph);
    if (!ridge)
    {
        return;
    }
    node_id const moved = get_edge(result.graph, *ridge).source;
    std::optional<exterior_id> const wall = find_dating_wall(result.graph, moved);
    std::optional<node_id> const corner = wall ? find_farthest_wall_node(result.graph, *wall) : std::nullopt;
    if (corner)
    {
        get_node(result.graph, moved).position = get_node(result.graph, *corner).position;
    }
}

void change_basis_against_travel(solve_result& result)
{
    edge& travelled = get_edge(result.graph, first_interior_id(result.graph));
    travelled.basis = negate(travelled.basis);
}

void change_rates_reversed(solve_result& result)
{
    for (interior_edge const& interior : result.graph.interior_edges)
    {
        edge& travelled = get_edge(result.graph, interior.edge_id);
        travelled.basis = negate(travelled.basis);
    }
}
}
