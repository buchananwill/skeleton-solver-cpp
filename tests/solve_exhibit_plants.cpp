#include "solve_exhibit_plants.h"

#include "graph_fixtures.h"
#include "solve_case_list.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/vector2.h>

#include <string>
#include <utility>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::edge_id;
using skeleton_solver::graph;
using skeleton_solver::node_id;
using skeleton_solver::vector2;

struct planted_arc
{
    node_id source{};
    node_id target{};
    skeleton_solver::exterior_id wall{}; // both of its parents
};

// The walls join the first `num_walls` positions in a ring, and the arcs are the interior edges after them.
[[nodiscard]] graph make_planted_graph(std::vector<vector2> const& positions, int num_walls,
                                       std::vector<planted_arc> const& arcs);
void add_time_order_rows(std::vector<exhibit_row>& rows);
void add_crossing_rows(std::vector<exhibit_row>& rows);
void add_collinear_rows(std::vector<exhibit_row>& rows);
// The arcs among nodes 3 and after, over a triangle of walls.
[[nodiscard]] graph make_crossing_graph(std::vector<vector2> const& interior, std::vector<planted_arc> const& arcs);
// The bare shape's skeleton with one sample at (100, 250), whose arc divides the ridge at node 10.
[[nodiscard]] graph make_sampled_graph(std::vector<vector2> const& extra, std::vector<planted_arc> const& arcs);
[[nodiscard]] std::vector<planted_arc> list_sampled_arcs();

std::vector<exhibit_row> make_exhibit_rows()
{
    std::vector<exhibit_row> rows;
    add_time_order_rows(rows);
    add_crossing_rows(rows);
    add_collinear_rows(rows);
    return rows;
}

graph make_planted_graph(std::vector<vector2> const& positions, int num_walls, std::vector<planted_arc> const& arcs)
{
    graph planted;
    planted.num_exterior_nodes = num_walls;
    for (vector2 const position : positions)
    {
        planted.nodes.push_back(make_node(position));
    }
    for (int wall = 0; wall < num_walls; ++wall)
    {
        planted.edges.push_back({.source = node_id{wall}, .target = node_id{(wall + 1) % num_walls}, .basis = {}});
        planted.exterior_weights.push_back(1);
    }
    for (planted_arc const& arc : arcs)
    {
        edge_id const parent{arc.wall.value};
        skeleton_solver::interior_edge record = make_record(static_cast<int>(planted.edges.size()), culling::live);
        record.clockwise_parent = skeleton_solver::clockwise_parent_id{parent};
        record.widdershins_parent = skeleton_solver::widdershins_parent_id{parent};
        planted.interior_edges.push_back(record);
        planted.edges.push_back({.source = arc.source, .target = arc.target, .basis = {}});
    }
    return planted;
}

// Walls 0 and 2 are the x and y axes. Node 3 is dated by wall 0 and node 4 by wall 2, so the second arc is backwards
// only where each node has one time of its own.
void add_time_order_rows(std::vector<exhibit_row>& rows)
{
    std::vector<planted_arc> const arcs{
        {.source = node_id{0}, .target = node_id{3}, .wall = skeleton_solver::exterior_id{0}},
        {.source = node_id{3}, .target = node_id{4}, .wall = skeleton_solver::exterior_id{2}}};
    rows.push_back(
        {.name = "time_order_sound",
         .exhibit = solve_case_id{"exhibits_fuzz_147"},
         .lines = {},
         .solved = make_planted_graph(
             {{.x = 0, .y = 0}, {.x = 10, .y = 0}, {.x = 0, .y = 10}, {.x = 1, .y = 2}, {.x = 3, .y = 5}}, 3, arcs)});
    rows.push_back(
        {.name = "time_order_backwards",
         .exhibit = solve_case_id{"weighted_rosters_missing_edge_at_node_11"},
         .lines = {"interior edge 4 runs backwards"},
         .solved = make_planted_graph(
             {{.x = 0, .y = 0}, {.x = 10, .y = 0}, {.x = 0, .y = 10}, {.x = 1, .y = 2}, {.x = 1.5, .y = 5}}, 3, arcs)});
}

graph make_crossing_graph(std::vector<vector2> const& interior, std::vector<planted_arc> const& arcs)
{
    std::vector<vector2> positions{{.x = 0, .y = 0}, {.x = 10, .y = 0}, {.x = 0, .y = 10}};
    positions.insert(positions.end(), interior.begin(), interior.end());
    return make_planted_graph(positions, 3, arcs);
}

void add_crossing_rows(std::vector<exhibit_row>& rows)
{
    std::vector<planted_arc> const chain{{.source = node_id{3}, .target = node_id{4}, .wall = {}},
                                         {.source = node_id{4}, .target = node_id{5}, .wall = {}},
                                         {.source = node_id{4}, .target = node_id{6}, .wall = {}}};
    std::vector<planted_arc> const apart{{.source = node_id{3}, .target = node_id{4}, .wall = {}},
                                         {.source = node_id{5}, .target = node_id{6}, .wall = {}}};
    solve_case_id const exhibit{"exhibits_seed_795"};
    rows.push_back({.name = "arcs_meet_at_nodes",
                    .exhibit = exhibit,
                    .lines = {},
                    .solved = make_crossing_graph(
                        {{.x = 1, .y = 1}, {.x = 2, .y = 1}, {.x = 3, .y = 1}, {.x = 2, .y = 3}}, chain)});
    rows.push_back({.name = "arcs_cross",
                    .exhibit = exhibit,
                    .lines = {"arcs 3-4 and 5-6 cross"},
                    .solved = make_crossing_graph(
                        {{.x = 1, .y = 1}, {.x = 3, .y = 3}, {.x = 1, .y = 3}, {.x = 3, .y = 1}}, apart)});
    rows.push_back({.name = "arc_ends_inside_another",
                    .exhibit = exhibit,
                    .lines = {"arcs 3-4 and 5-6 cross"},
                    .solved = make_crossing_graph(
                        {{.x = 1, .y = 1}, {.x = 3, .y = 1}, {.x = 2, .y = 1}, {.x = 2, .y = 3}}, apart)});
    rows.push_back({.name = "arc_ends_short_of_another_by_rounding",
                    .exhibit = exhibit,
                    .lines = {"arcs 3-4 and 5-6 cross"},
                    .solved = make_crossing_graph(
                        {{.x = 1, .y = 1}, {.x = 3, .y = 1}, {.x = 2, .y = 1 + 1e-12}, {.x = 2, .y = 3}}, apart)});
    rows.push_back({.name = "arcs_overlap",
                    .exhibit = exhibit,
                    .lines = {"arcs 3-4 and 5-6 cross or overlap"},
                    .solved = make_crossing_graph(
                        {{.x = 1, .y = 1}, {.x = 3, .y = 1}, {.x = 2, .y = 1}, {.x = 4, .y = 1}}, apart)});
}

graph make_sampled_graph(std::vector<vector2> const& extra, std::vector<planted_arc> const& arcs)
{
    // Seven walls, the second position the sample; then the three meetings of the bare arcs and the division.
    std::vector<vector2> positions{{.x = 100, .y = 100}, {.x = 100, .y = 250}, {.x = 100, .y = 400},
                                   {.x = 250, .y = 400}, {.x = 250, .y = 250}, {.x = 400, .y = 250},
                                   {.x = 400, .y = 100}, {.x = 175, .y = 175}, {.x = 175, .y = 325},
                                   {.x = 325, .y = 175}, {.x = 175, .y = 250}};
    positions.insert(positions.end(), extra.begin(), extra.end());
    return make_planted_graph(positions, 7, arcs);
}

std::vector<planted_arc> list_sampled_arcs()
{
    std::vector<std::pair<int, int>> const ends{{0, 7}, {4, 7}, {7, 10}, {10, 8}, {7, 9},
                                                {2, 8}, {3, 8}, {6, 9},  {5, 9},  {1, 10}};
    std::vector<planted_arc> arcs;
    arcs.reserve(ends.size());
    for (auto const& [source, target] : ends)
    {
        arcs.push_back({.source = node_id{source}, .target = node_id{target}, .wall = {}});
    }
    return arcs;
}

void add_collinear_rows(std::vector<exhibit_row>& rows)
{
    solve_case_id const exhibit{"exhibits_collinear_samples"};
    rows.push_back({.name = "collinear_samples_sound",
                    .exhibit = exhibit,
                    .lines = {},
                    .solved = make_sampled_graph({}, list_sampled_arcs())});
    // The first hip is split at node 11, which no sample's arc meets.
    std::vector<planted_arc> split = list_sampled_arcs();
    split.front().target = node_id{11};
    split.push_back({.source = node_id{11}, .target = node_id{7}, .wall = {}});
    rows.push_back({.name = "collinear_samples_divided_without_a_sample",
                    .exhibit = exhibit,
                    .lines = {"bare arc 0 is divided at node 11"},
                    .solved = make_sampled_graph({{.x = 137.5, .y = 137.5}}, split)});
    // The ridge's first half is covered twice and its second not at all, so the arcs' lengths still add to the ridge's.
    std::vector<planted_arc> doubled = list_sampled_arcs();
    doubled[3] = {.source = node_id{11}, .target = node_id{12}, .wall = {}};
    rows.push_back({.name = "collinear_samples_overlap_and_gap",
                    .exhibit = exhibit,
                    .lines = {"bare arc 2 is not covered"},
                    .solved = make_sampled_graph({{.x = 175, .y = 175}, {.x = 175, .y = 250}}, doubled)});
    std::vector<planted_arc> unjoined = list_sampled_arcs();
    unjoined.pop_back();
    rows.push_back({.name = "collinear_samples_sample_without_an_arc",
                    .exhibit = exhibit,
                    .lines = {"sample 1 does not have one arc"},
                    .solved = make_sampled_graph({}, unjoined)});
}
}
