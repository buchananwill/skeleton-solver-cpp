#include "graph_comparison.h"

#include "difference_log.h"

#include <skeleton_solver/graph.h>
#include <skeleton_solver/vector2.h>

#include <algorithm>
#include <cstddef>
#include <string>

namespace skeleton_solver_oracle::detail
{
void compare_points(difference_log& log, std::string const& place, skeleton_solver::vector2 actual,
                    skeleton_solver::vector2 expected);
void compare_nodes(difference_log& log, std::string const& place, skeleton_solver::graph const& actual,
                   skeleton_solver::graph const& expected);
void compare_edges(difference_log& log, std::string const& place, skeleton_solver::graph const& actual,
                   skeleton_solver::graph const& expected);
void compare_interior_edges(difference_log& log, std::string const& place, skeleton_solver::graph const& actual,
                            skeleton_solver::graph const& expected);
void compare_loops(difference_log& log, std::string const& place, skeleton_solver::graph const& actual,
                   skeleton_solver::graph const& expected);

void compare_graphs(difference_log& log, std::string const& place, skeleton_solver::graph const& actual,
                    skeleton_solver::graph const& expected)
{
    compare_value(log, name_field(place, "num_exterior_nodes"), actual.num_exterior_nodes, expected.num_exterior_nodes);
    compare_values(log, name_field(place, "exterior_weights"), actual.exterior_weights, expected.exterior_weights);
    compare_nodes(log, place, actual, expected);
    compare_edges(log, place, actual, expected);
    compare_interior_edges(log, place, actual, expected);
    compare_loops(log, place, actual, expected);
}

void compare_points(difference_log& log, std::string const& place, skeleton_solver::vector2 actual,
                    skeleton_solver::vector2 expected)
{
    compare_value(log, name_field(place, "x"), actual.x, expected.x);
    compare_value(log, name_field(place, "y"), actual.y, expected.y);
}

void compare_nodes(difference_log& log, std::string const& place, skeleton_solver::graph const& actual,
                   skeleton_solver::graph const& expected)
{
    compare_value(log, name_field(place, "node count"), actual.nodes.size(), expected.nodes.size());
    std::size_t const shared = (std::min)(actual.nodes.size(), expected.nodes.size());
    for (std::size_t at = 0; at < shared; ++at)
    {
        std::string const node_place = name_element(place, "node", at);
        compare_points(log, name_field(node_place, "position"), actual.nodes[at].position, expected.nodes[at].position);
        compare_values(log, name_field(node_place, "in_edges"), actual.nodes[at].in_edges.value,
                       expected.nodes[at].in_edges.value);
        compare_values(log, name_field(node_place, "out_edges"), actual.nodes[at].out_edges.value,
                       expected.nodes[at].out_edges.value);
    }
}

void compare_edges(difference_log& log, std::string const& place, skeleton_solver::graph const& actual,
                   skeleton_solver::graph const& expected)
{
    compare_value(log, name_field(place, "edge count"), actual.edges.size(), expected.edges.size());
    std::size_t const shared = (std::min)(actual.edges.size(), expected.edges.size());
    for (std::size_t at = 0; at < shared; ++at)
    {
        std::string const edge_place = name_element(place, "edge", at);
        compare_value(log, name_field(edge_place, "source"), actual.edges[at].source, expected.edges[at].source);
        compare_value(log, name_field(edge_place, "target"), actual.edges[at].target, expected.edges[at].target);
        compare_points(log, name_field(edge_place, "basis"), actual.edges[at].basis, expected.edges[at].basis);
    }
}

void compare_interior_edges(difference_log& log, std::string const& place, skeleton_solver::graph const& actual,
                            skeleton_solver::graph const& expected)
{
    compare_value(log, name_field(place, "interior edge count"), actual.interior_edges.size(),
                  expected.interior_edges.size());
    std::size_t const shared = (std::min)(actual.interior_edges.size(), expected.interior_edges.size());
    for (std::size_t at = 0; at < shared; ++at)
    {
        std::string const interior_place = name_element(place, "interior edge", at);
        skeleton_solver::interior_edge const& actual_edge = actual.interior_edges[at];
        skeleton_solver::interior_edge const& expected_edge = expected.interior_edges[at];
        compare_value(log, name_field(interior_place, "edge_id"), actual_edge.edge_id, expected_edge.edge_id);
        compare_value(log, name_field(interior_place, "clockwise_parent"), actual_edge.clockwise_parent,
                      expected_edge.clockwise_parent);
        compare_value(log, name_field(interior_place, "widdershins_parent"), actual_edge.widdershins_parent,
                      expected_edge.widdershins_parent);
        compare_value(log, name_field(interior_place, "length"), actual_edge.length, expected_edge.length);
        compare_value(log, name_field(interior_place, "max_offset"), actual_edge.max_offset, expected_edge.max_offset);
        compare_value(log, name_field(interior_place, "culled"), actual_edge.culled, expected_edge.culled);
    }
}

void compare_loops(difference_log& log, std::string const& place, skeleton_solver::graph const& actual,
                   skeleton_solver::graph const& expected)
{
    compare_value(log, name_field(place, "loop count"), actual.loops.size(), expected.loops.size());
    std::size_t const shared = (std::min)(actual.loops.size(), expected.loops.size());
    for (std::size_t at = 0; at < shared; ++at)
    {
        std::string const loop_place = name_element(place, "loop", at);
        compare_value(log, name_field(loop_place, "start"), actual.loops[at].start, expected.loops[at].start);
        compare_value(log, name_field(loop_place, "count"), actual.loops[at].count, expected.loops[at].count);
    }
}
}
