#include "solve_index_invariants.h"

#include "index_checks.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>

#include <algorithm>
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::edge;
using skeleton_solver::edge_id;
using skeleton_solver::graph;
using skeleton_solver::interior_edge;
using skeleton_solver::node;
using skeleton_solver::node_id;
using skeleton_solver::detail::is_count_at_most;
using skeleton_solver::detail::is_index_in;

void add_membership_breaches(graph const& solved, std::vector<std::string>& found);
void add_ascent_breaches(graph const& solved, std::vector<std::string>& found);
void add_out_edge_breaches(graph const& solved, std::vector<std::string>& found);
void add_in_edge_breaches(graph const& solved, std::vector<std::string>& found);
[[nodiscard]] bool is_in_edge_of(graph const& solved, node_id target, edge_id id);
void add_count_breaches(graph const& solved, std::vector<std::string>& found);
void add_edge_range_breaches(graph const& solved, std::vector<std::string>& found);
void add_node_range_breaches(graph const& solved, std::vector<std::string>& found);
void add_parent_range_breaches(graph const& solved, std::vector<std::string>& found);
[[nodiscard]] bool is_edge_ending_at_source(edge const& found);

std::vector<std::string> find_range_breaches(graph const& solved)
{
    std::vector<std::string> found;
    add_count_breaches(solved, found);
    add_edge_range_breaches(solved, found);
    add_node_range_breaches(solved, found);
    add_parent_range_breaches(solved, found);
    return found;
}

std::vector<std::string> find_adjacency_breaches(graph const& solved)
{
    std::vector<std::string> found;
    add_membership_breaches(solved, found);
    add_ascent_breaches(solved, found);
    return found;
}

std::vector<std::string> find_culling_breaches(graph const& solved)
{
    std::vector<std::string> found;
    for (std::size_t at = 0; at < solved.edges.size(); ++at)
    {
        bool const is_interior = at >= static_cast<std::size_t>(solved.num_exterior_nodes);
        bool const is_culled =
            is_interior && solved.interior_edges[at - static_cast<std::size_t>(solved.num_exterior_nodes)].culled;
        bool const is_ending_at_source = is_edge_ending_at_source(solved.edges[at]);
        if (is_culled && !is_ending_at_source)
        {
            found.push_back("culled edge " + std::to_string(at) + " does not end at its source");
        }
        if (is_ending_at_source && !is_culled)
        {
            found.push_back("edge " + std::to_string(at) + " ends at its source and is not culled");
        }
    }
    return found;
}

void add_count_breaches(graph const& solved, std::vector<std::string>& found)
{
    bool const is_wall_count_valid = is_count_at_most(solved.num_exterior_nodes, solved.nodes.size())
                                     && is_count_at_most(solved.num_exterior_nodes, solved.edges.size());
    if (!is_wall_count_valid)
    {
        found.push_back("num_exterior_nodes " + std::to_string(solved.num_exterior_nodes)
                        + " exceeds the nodes or the edges");
        return;
    }
    auto const exterior = static_cast<std::size_t>(solved.num_exterior_nodes);
    if (solved.edges.size() != exterior + solved.interior_edges.size())
    {
        found.push_back("the edges are not the exterior edges and then the interior edges");
    }
    for (std::size_t at = 0; at < solved.interior_edges.size(); ++at)
    {
        if (solved.interior_edges[at].edge_id.value != solved.num_exterior_nodes + static_cast<int>(at))
        {
            found.push_back("interior edge " + std::to_string(at) + " does not carry the id of its slot");
        }
    }
}

void add_edge_range_breaches(graph const& solved, std::vector<std::string>& found)
{
    for (std::size_t at = 0; at < solved.edges.size(); ++at)
    {
        edge const& found_edge = solved.edges[at];
        if (!is_index_in(found_edge.source.value, solved.nodes.size()))
        {
            found.push_back("edge " + std::to_string(at) + " has a source outside the nodes");
        }
        if (found_edge.target && !is_index_in(found_edge.target->value, solved.nodes.size()))
        {
            found.push_back("edge " + std::to_string(at) + " has a target outside the nodes");
        }
    }
}

void add_node_range_breaches(graph const& solved, std::vector<std::string>& found)
{
    for (std::size_t at = 0; at < solved.nodes.size(); ++at)
    {
        auto const is_outside = [&solved](edge_id id) { return !is_index_in(id.value, solved.edges.size()); };
        node const& found_node = solved.nodes[at];
        if (std::ranges::any_of(found_node.in_edges.value, is_outside))
        {
            found.push_back("node " + std::to_string(at) + " has an in_edge outside the edges");
        }
        if (std::ranges::any_of(found_node.out_edges.value, is_outside))
        {
            found.push_back("node " + std::to_string(at) + " has an out_edge outside the edges");
        }
    }
}

void add_parent_range_breaches(graph const& solved, std::vector<std::string>& found)
{
    for (interior_edge const& interior : solved.interior_edges)
    {
        auto const walls = static_cast<std::size_t>(solved.num_exterior_nodes);
        bool const is_clockwise_inside = is_index_in(interior.clockwise_parent.value.value, walls);
        bool const is_widdershins_inside = is_index_in(interior.widdershins_parent.value.value, walls);
        if (!is_clockwise_inside || !is_widdershins_inside)
        {
            found.push_back("interior edge " + std::to_string(interior.edge_id.value)
                            + " has a parent that is no wall");
        }
    }
}

void add_membership_breaches(graph const& solved, std::vector<std::string>& found)
{
    add_out_edge_breaches(solved, found);
    add_in_edge_breaches(solved, found);
}

void add_out_edge_breaches(graph const& solved, std::vector<std::string>& found)
{
    for (std::size_t at = 0; at < solved.edges.size(); ++at)
    {
        node const& source = solved.nodes[static_cast<std::size_t>(solved.edges[at].source.value)];
        if (std::ranges::find(source.out_edges.value, edge_id{static_cast<int>(at)}) == source.out_edges.value.end())
        {
            found.push_back("edge " + std::to_string(at) + " is not in the out_edges of its source node "
                            + std::to_string(solved.edges[at].source.value));
        }
    }
}

void add_in_edge_breaches(graph const& solved, std::vector<std::string>& found)
{
    for (std::size_t at = 0; at < solved.edges.size(); ++at)
    {
        std::optional<node_id> const target = solved.edges[at].target;
        if (target && !is_in_edge_of(solved, target.value(), edge_id{static_cast<int>(at)}))
        {
            found.push_back("edge " + std::to_string(at) + " is not in the in_edges of its target node "
                            + std::to_string(target->value));
        }
    }
}

bool is_in_edge_of(graph const& solved, node_id target, edge_id id)
{
    std::vector<edge_id> const& in_edges = solved.nodes[static_cast<std::size_t>(target.value)].in_edges.value;
    return std::ranges::find(in_edges, id) != in_edges.end();
}

void add_ascent_breaches(graph const& solved, std::vector<std::string>& found)
{
    auto const by_id = [](edge_id first, edge_id second) { return first.value < second.value; };
    for (std::size_t at = 0; at < solved.nodes.size(); ++at)
    {
        if (!std::ranges::is_sorted(solved.nodes[at].in_edges.value, by_id))
        {
            found.push_back("the in_edges of node " + std::to_string(at) + " do not ascend");
        }
    }
}

bool is_edge_ending_at_source(edge const& found)
{
    return found.target && found.target->value == found.source.value;
}
}
