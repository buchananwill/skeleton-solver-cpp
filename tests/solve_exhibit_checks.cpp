#include "fp_guard.h"

#include "solve_exhibit_checks.h"

#include "collinear_samples_checks.h"
#include "planar_geometry.h"
#include "segment.h"
#include "solve_arcs.h"
#include "solve_case_list.h"
#include "vector_math.h"
#include "wall_time.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/solve_result.h>
#include <skeleton_solver/vector2.h>

#include <algorithm>
#include <cstddef>
#include <optional>
#include <skeleton_solver_oracle/case_record.h>
#include <string>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::edge;
using skeleton_solver::exterior_id;
using skeleton_solver::graph;
using skeleton_solver::interior_edge;
using skeleton_solver::vector2;

[[nodiscard]] std::vector<std::string> find_backward_edges(graph const& solved, rounding_bar bar);
// A node's time as upstream's weighted-time-order test reads it: its distance from a parent wall's line over that
// wall's weight.
[[nodiscard]] double read_time(graph const& solved, exterior_id wall, vector2 position);
[[nodiscard]] std::vector<std::string> find_crossing_arcs(graph const& solved, rounding_bar bar);
void add_broken_pairs(std::vector<solve_arc> const& arcs, std::size_t first, rounding_bar bar,
                      std::vector<std::string>& found);
[[nodiscard]] bool is_crossing(solve_arc first, solve_arc second, rounding_bar bar);
[[nodiscard]] bool is_overlapping(solve_arc first, solve_arc second, rounding_bar bar);

std::vector<std::string> find_exhibit_breaches(listed_case const& listed,
                                               skeleton_solver_oracle::case_input const& input,
                                               skeleton_solver::solve_result const& result)
{
    if (listed.origin != case_origin::family)
    {
        return {};
    }
    rounding_bar const bar = make_rounding_bar(input);
    bool const is_weighted_exhibit = listed.id.value == "exhibits_fuzz_147" || listed.id.value == "exhibits_fuzz_138";
    if (is_weighted_exhibit)
    {
        return find_backward_edges(result.graph, bar);
    }
    if (listed.id.value == "exhibits_seed_795")
    {
        return find_crossing_arcs(result.graph, bar);
    }
    if (listed.id.value == "exhibits_collinear_samples")
    {
        return find_collinear_sample_breaches(result.graph, bar);
    }
    return {};
}

std::vector<std::string> find_backward_edges(graph const& solved, rounding_bar bar)
{
    std::vector<std::string> found;
    for (interior_edge const& interior : solved.interior_edges)
    {
        edge const& travelled = solved.edges[static_cast<std::size_t>(interior.edge_id.value)];
        if (!travelled.target)
        {
            continue;
        }
        exterior_id const wall{interior.clockwise_parent.value.value};
        double const from =
            read_time(solved, wall, solved.nodes[static_cast<std::size_t>(travelled.source.value)].position);
        double const to =
            read_time(solved, wall, solved.nodes[static_cast<std::size_t>(travelled.target->value)].position);
        if (!(to >= from - bar.value))
        {
            found.push_back("interior edge " + std::to_string(interior.edge_id.value) + " runs backwards from time "
                            + std::to_string(from) + " to " + std::to_string(to));
        }
    }
    return found;
}

double read_time(graph const& solved, exterior_id wall, vector2 position)
{
    return skeleton_solver::detail::distance_to_wall_line(solved, wall, position)
           / solved.exterior_weights[static_cast<std::size_t>(wall.value)];
}

std::vector<std::string> find_crossing_arcs(graph const& solved, rounding_bar bar)
{
    std::vector<std::string> found;
    std::vector<solve_arc> const arcs = list_solve_arcs(solved);
    for (std::size_t first = 0; first < arcs.size(); ++first)
    {
        add_broken_pairs(arcs, first, bar, found);
    }
    return found;
}

void add_broken_pairs(std::vector<solve_arc> const& arcs, std::size_t first, rounding_bar bar,
                      std::vector<std::string>& found)
{
    for (std::size_t second = first + 1; second < arcs.size(); ++second)
    {
        bool const is_broken =
            is_crossing(arcs[first], arcs[second], bar) || is_overlapping(arcs[first], arcs[second], bar);
        if (is_broken)
        {
            found.push_back("arcs " + spell(arcs[first]) + " and " + spell(arcs[second]) + " cross or overlap");
        }
    }
}

// A meeting within the bar of an end of either arc is the arcs meeting at a node, not crossing.
bool is_crossing(solve_arc first, solve_arc second, rounding_bar bar)
{
    std::optional<skeleton_solver::detail::segment_intersection> const hit =
        skeleton_solver::detail::intersect_segments(first.line, second.line);
    if (!hit)
    {
        return false;
    }
    auto const is_at = [&hit, bar](vector2 end) {
        return skeleton_solver::detail::compute_distance(hit->point, end) <= bar.value;
    };
    return !is_at(first.line.start.value) && !is_at(first.line.end.value) && !is_at(second.line.start.value)
           && !is_at(second.line.end.value);
}

// Collinear arcs overlap where their projections onto the first share more than the bar.
bool is_overlapping(solve_arc first, solve_arc second, rounding_bar bar)
{
    vector2 const origin = first.line.start.value;
    double const length = skeleton_solver::detail::compute_distance(origin, first.line.end.value);
    bool const is_on_line =
        skeleton_solver::detail::compute_distance_to_supporting_line(second.line.start.value, first.line) <= bar.value
        && skeleton_solver::detail::compute_distance_to_supporting_line(second.line.end.value, first.line) <= bar.value;
    bool const is_measurable = length > bar.value;
    if (!is_measurable || !is_on_line)
    {
        return false;
    }
    vector2 const step = skeleton_solver::detail::subtract(first.line.end.value, origin);
    auto const project = [origin, step, length](vector2 point) {
        return skeleton_solver::detail::dot(skeleton_solver::detail::subtract(point, origin), step) / length;
    };
    double const from = project(second.line.start.value);
    double const to = project(second.line.end.value);
    double const shared = std::min(length, std::max(from, to)) - std::max(0.0, std::min(from, to));
    return shared > bar.value;
}
}

#include "fp_guard_end.h"
