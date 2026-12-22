#include "fp_guard.h"

#include "unsettled_doubles.h"

#include <skeleton_solver/diagnostic.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/normalisation.h>
#include <skeleton_solver/solve_result.h>
#include <skeleton_solver/stepped_solve_result.h>
#include <skeleton_solver/vector2.h>

#include <cmath>
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::graph;
using skeleton_solver::vector2;

void add_unsettled_graph(graph const& checked, std::string const& place, std::vector<std::string>& found);
void add_unsettled_point(vector2 checked, std::string const& place, std::vector<std::string>& found);
void add_unsettled(double checked, std::string const& place, std::vector<std::string>& found);

std::vector<std::string> find_unsettled_doubles(skeleton_solver::stepped_solve_result const& solved)
{
    std::vector<std::string> found;
    add_unsettled_graph(solved.result.graph, "result", found);
    for (std::size_t at = 0; at < solved.snapshots.size(); ++at)
    {
        add_unsettled_graph(solved.snapshots[at], "snapshot " + std::to_string(at), found);
    }
    for (skeleton_solver::diagnostic const& report : solved.result.diagnostics)
    {
        if (report.causality)
        {
            add_unsettled(report.causality->magnitude, "a causality magnitude", found);
        }
    }
    add_unsettled_point(solved.result.normalisation.centre, "the normalisation centre", found);
    add_unsettled(solved.result.normalisation.to_unit_scale.value, "to_unit_scale", found);
    add_unsettled(solved.result.normalisation.from_unit_scale.value, "from_unit_scale", found);
    return found;
}

void add_unsettled_graph(graph const& checked, std::string const& place, std::vector<std::string>& found)
{
    for (std::size_t at = 0; at < checked.nodes.size(); ++at)
    {
        add_unsettled_point(checked.nodes[at].position, place + " position of node " + std::to_string(at), found);
    }
    for (std::size_t at = 0; at < checked.edges.size(); ++at)
    {
        add_unsettled_point(checked.edges[at].basis, place + " basis of edge " + std::to_string(at), found);
    }
    for (skeleton_solver::interior_edge const& interior : checked.interior_edges)
    {
        std::string const edge_place = place + " edge " + std::to_string(interior.edge_id.value);
        add_unsettled(interior.length.value, edge_place + " length", found);
        if (interior.max_offset)
        {
            add_unsettled(interior.max_offset->value, edge_place + " max_offset", found);
        }
    }
    for (double const weight : checked.exterior_weights)
    {
        add_unsettled(weight, place + " exterior weight", found);
    }
}

void add_unsettled_point(vector2 checked, std::string const& place, std::vector<std::string>& found)
{
    add_unsettled(checked.x, place + " x", found);
    add_unsettled(checked.y, place + " y", found);
}

void add_unsettled(double checked, std::string const& place, std::vector<std::string>& found)
{
    bool const is_negative_zero = checked == 0 && std::signbit(checked);
    if (!std::isfinite(checked) || is_negative_zero)
    {
        found.push_back(place + " is " + (is_negative_zero ? std::string{"-0"} : std::to_string(checked)));
    }
}
}

#include "fp_guard_end.h"
