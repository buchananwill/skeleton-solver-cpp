#include "graph_comparison.h"

#include "difference_log.h"

#include <skeleton_solver/graph.h>

#include <string>
#include <vector>

namespace skeleton_solver_oracle::detail
{
void compare_node(std::vector<std::string>& differences, std::string const& place, skeleton_solver::node const& actual,
                  skeleton_solver::node const& expected);
void compare_edge(std::vector<std::string>& differences, std::string const& place, skeleton_solver::edge const& actual,
                  skeleton_solver::edge const& expected);
void compare_interior_edge(std::vector<std::string>& differences, std::string const& place,
                           skeleton_solver::interior_edge const& actual,
                           skeleton_solver::interior_edge const& expected);
void compare_loop(std::vector<std::string>& differences, std::string const& place, skeleton_solver::loop const& actual,
                  skeleton_solver::loop const& expected);

void compare_graphs(std::vector<std::string>& differences, std::string const& place,
                    skeleton_solver::graph const& actual, skeleton_solver::graph const& expected)
{
    compare_value(differences, name_field(place, "num_exterior_nodes"), actual.num_exterior_nodes,
                  expected.num_exterior_nodes);
    compare_values(differences, name_field(place, "exterior_weights"), actual.exterior_weights,
                   expected.exterior_weights);
    compare_each<compare_node>(differences, name_field(place, "node"), actual.nodes, expected.nodes);
    compare_each<compare_edge>(differences, name_field(place, "edge"), actual.edges, expected.edges);
    compare_each<compare_interior_edge>(differences, name_field(place, "interior edge"), actual.interior_edges,
                                        expected.interior_edges);
    compare_each<compare_loop>(differences, name_field(place, "loop"), actual.loops, expected.loops);
}

void compare_node(std::vector<std::string>& differences, std::string const& place, skeleton_solver::node const& actual,
                  skeleton_solver::node const& expected)
{
    compare_points(differences, name_field(place, "position"), actual.position, expected.position);
    compare_values(differences, name_field(place, "in_edges"), actual.in_edges.value, expected.in_edges.value);
    compare_values(differences, name_field(place, "out_edges"), actual.out_edges.value, expected.out_edges.value);
}

void compare_edge(std::vector<std::string>& differences, std::string const& place, skeleton_solver::edge const& actual,
                  skeleton_solver::edge const& expected)
{
    compare_value(differences, name_field(place, "source"), actual.source, expected.source);
    compare_value(differences, name_field(place, "target"), actual.target, expected.target);
    compare_points(differences, name_field(place, "basis"), actual.basis, expected.basis);
}

void compare_interior_edge(std::vector<std::string>& differences, std::string const& place,
                           skeleton_solver::interior_edge const& actual, skeleton_solver::interior_edge const& expected)
{
    compare_value(differences, name_field(place, "edge_id"), actual.edge_id, expected.edge_id);
    compare_value(differences, name_field(place, "clockwise_parent"), actual.clockwise_parent,
                  expected.clockwise_parent);
    compare_value(differences, name_field(place, "widdershins_parent"), actual.widdershins_parent,
                  expected.widdershins_parent);
    compare_value(differences, name_field(place, "length"), actual.length, expected.length);
    compare_value(differences, name_field(place, "max_offset"), actual.max_offset, expected.max_offset);
    compare_value(differences, name_field(place, "culled"), actual.culled, expected.culled);
}

void compare_loop(std::vector<std::string>& differences, std::string const& place, skeleton_solver::loop const& actual,
                  skeleton_solver::loop const& expected)
{
    compare_value(differences, name_field(place, "start"), actual.start, expected.start);
    compare_value(differences, name_field(place, "count"), actual.count, expected.count);
}
}
