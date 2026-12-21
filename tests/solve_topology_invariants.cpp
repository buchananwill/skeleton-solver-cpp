#include "solve_topology_invariants.h"

#include <skeleton_solver/graph.h>
#include <skeleton_solver/skeleton_hole_count.h>
#include <skeleton_solver/strong_value.h>

#include <algorithm>
#include <cstddef>
#include <numeric>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::edge;
using skeleton_solver::graph;
using skeleton_solver::interior_edge;

using arc = std::pair<std::size_t, std::size_t>; // the lower node, then the higher
using walk_start = skeleton_solver::strong_value<struct walk_start_tag, std::size_t>;
using walk_goal = skeleton_solver::strong_value<struct walk_goal_tag, std::size_t>;

// The nodes the arcs touch and the groups they form.
struct arc_reach
{
    std::vector<bool> is_touched;
    std::size_t groups{};
};

[[nodiscard]] arc_reach measure_reach(graph const& solved, std::set<arc> const& arcs);
[[nodiscard]] std::size_t find_group_root(std::vector<std::size_t>& parents, std::size_t node);
[[nodiscard]] std::vector<std::vector<std::size_t>> make_face_adjacency(graph const& solved, std::size_t wall);
[[nodiscard]] bool is_walk_joined(std::vector<std::vector<std::size_t>> const& adjacency, walk_start start,
                                  walk_goal goal);
void push_unseen(std::vector<std::size_t> const& neighbours, std::vector<bool>& seen,
                 std::vector<std::size_t>& pending);

std::vector<std::string> find_connectivity_breaches(graph const& solved)
{
    std::vector<std::string> found;
    std::set<arc> arcs;
    for (interior_edge const& interior : solved.interior_edges)
    {
        edge const& found_edge = solved.edges[static_cast<std::size_t>(interior.edge_id.value)];
        if (!found_edge.target)
        {
            found.push_back("interior edge " + std::to_string(interior.edge_id.value) + " has no target");
        }
        else if (!interior.culled)
        {
            auto const source = static_cast<std::size_t>(found_edge.source.value);
            auto const target = static_cast<std::size_t>(found_edge.target->value);
            arcs.insert(source < target ? arc{source, target} : arc{target, source});
        }
    }
    arc_reach const reach = measure_reach(solved, arcs);
    auto const touched = static_cast<std::size_t>(std::ranges::count(reach.is_touched, true));
    if (reach.groups != 1)
    {
        found.push_back("the arcs form " + std::to_string(reach.groups) + " connected graphs, not one");
    }
    for (std::size_t wall = 0; wall < static_cast<std::size_t>(solved.num_exterior_nodes); ++wall)
    {
        if (!reach.is_touched[wall])
        {
            found.push_back("exterior node " + std::to_string(wall) + " is on no arc");
        }
    }
    auto const rank = static_cast<std::ptrdiff_t>(arcs.size()) - static_cast<std::ptrdiff_t>(touched)
                      + static_cast<std::ptrdiff_t>(reach.groups);
    auto const holes = static_cast<std::ptrdiff_t>(skeleton_solver::count_skeleton_holes(solved));
    if (rank != holes)
    {
        found.push_back("the arcs have cycle rank " + std::to_string(rank) + " where the hole count is "
                        + std::to_string(holes));
    }
    return found;
}

std::vector<std::string> find_face_breaches(graph const& solved)
{
    std::vector<std::string> found;
    for (std::size_t wall = 0; wall < static_cast<std::size_t>(solved.num_exterior_nodes); ++wall)
    {
        edge const& wall_edge = solved.edges[wall];
        if (!wall_edge.target)
        {
            found.push_back("wall " + std::to_string(wall) + " has no target");
        }
        else if (!is_walk_joined(make_face_adjacency(solved, wall), walk_start{wall},
                                 walk_goal{static_cast<std::size_t>(wall_edge.target->value)}))
        {
            found.push_back("wall " + std::to_string(wall) + " has no interior walk from its source to its target");
        }
    }
    return found;
}

arc_reach measure_reach(graph const& solved, std::set<arc> const& arcs)
{
    std::vector<std::size_t> parents(solved.nodes.size());
    std::iota(parents.begin(), parents.end(), std::size_t{0});
    std::vector<bool> is_touched(solved.nodes.size(), false);
    for (arc const& each : arcs)
    {
        is_touched[each.first] = true;
        is_touched[each.second] = true;
        parents[find_group_root(parents, each.first)] = find_group_root(parents, each.second);
    }
    std::size_t groups = 0;
    for (std::size_t node = 0; node < parents.size(); ++node)
    {
        bool const is_group_root = is_touched[node] && find_group_root(parents, node) == node;
        if (is_group_root)
        {
            ++groups;
        }
    }
    return arc_reach{.is_touched = is_touched, .groups = groups};
}

std::size_t find_group_root(std::vector<std::size_t>& parents, std::size_t node)
{
    std::size_t root = node;
    while (parents[root] != root)
    {
        root = parents[root];
    }
    parents[node] = root;
    return root;
}

std::vector<std::vector<std::size_t>> make_face_adjacency(graph const& solved, std::size_t wall)
{
    std::vector<std::vector<std::size_t>> adjacency(solved.nodes.size());
    for (interior_edge const& interior : solved.interior_edges)
    {
        auto const wall_id = static_cast<int>(wall);
        bool const is_on_face =
            interior.clockwise_parent.value.value == wall_id || interior.widdershins_parent.value.value == wall_id;
        edge const& found_edge = solved.edges[static_cast<std::size_t>(interior.edge_id.value)];
        if (is_on_face && found_edge.target)
        {
            auto const source = static_cast<std::size_t>(found_edge.source.value);
            auto const target = static_cast<std::size_t>(found_edge.target->value);
            adjacency[source].push_back(target);
            adjacency[target].push_back(source);
        }
    }
    return adjacency;
}

bool is_walk_joined(std::vector<std::vector<std::size_t>> const& adjacency, walk_start start, walk_goal goal)
{
    std::vector<bool> seen(adjacency.size(), false);
    seen[start.value] = true;
    std::vector<std::size_t> pending{start.value};
    while (!pending.empty())
    {
        std::size_t const at = pending.back();
        pending.pop_back();
        auto const is_goal = [goal](std::size_t next) { return next == goal.value; };
        if (std::ranges::any_of(adjacency[at], is_goal))
        {
            return true;
        }
        push_unseen(adjacency[at], seen, pending);
    }
    return false;
}

void push_unseen(std::vector<std::size_t> const& neighbours, std::vector<bool>& seen, std::vector<std::size_t>& pending)
{
    for (std::size_t const next : neighbours)
    {
        if (!seen[next])
        {
            seen[next] = true;
            pending.push_back(next);
        }
    }
}
}
