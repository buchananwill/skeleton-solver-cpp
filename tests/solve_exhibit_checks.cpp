#include "fp_guard.h"

#include "solve_exhibit_checks.h"

#include "collinear_samples_checks.h"
#include "edge_queries.h"
#include "planar_geometry.h"
#include "segment.h"
#include "solve_arcs.h"
#include "solve_case_list.h"
#include "solve_index_invariants.h"
#include "vector_math.h"
#include "wall_time.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/solve_result.h>
#include <skeleton_solver/vector2.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <optional>
#include <skeleton_solver_oracle/case_record.h>
#include <string>
#include <string_view>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::edge;
using skeleton_solver::exterior_id;
using skeleton_solver::graph;
using skeleton_solver::interior_edge;
using skeleton_solver::node_id;
using skeleton_solver::vector2;
using skeleton_solver::detail::get_edge;
using skeleton_solver::detail::get_weight;

// The cases of ISSUE-weighted-split-missed.
inline constexpr std::array<std::string_view, 10> time_ordered_cases{
    "exhibits_fuzz_147",
    "exhibits_fuzz_138",
    "holed_exhibits_fuzz_199",
    "holed_exhibits_fuzz_800",
    "holed_exhibits_fuzz_139",
    "weighted_rosters_missing_edge_at_node_11",
    "weighted_rosters_premature_split_octagon",
    "weighted_rosters_premature_bisector_split_fails",
    "weighted_rosters_premature_bisector_split_passes",
    "weighted_rosters_slightly_deformed_peanut_1",
};

// The cases of ISSUE-straight-bisector-collinear-walls.
inline constexpr std::array<std::string_view, 6> crossing_checked_cases{
    "exhibits_seed_795",       "holed_exhibits_seed_10", "holed_exhibits_three_holes_in_a_row",
    "holed_exhibits_grid_129", "holed_exhibits_k2",      "holed_exhibits_k2_rotated",
};

[[nodiscard]] std::vector<std::string> find_backward_edges(graph const& solved, rounding_bar bar);
// Each node's time as upstream's weighted-time-order test dates it: 0 at an exterior node, and elsewhere its distance
// from the line of the clockwise parent of its lowest-id incident interior edge, over that wall's weight.
[[nodiscard]] std::vector<double> list_node_times(graph const& solved);
[[nodiscard]] std::vector<std::optional<exterior_id>> list_dating_walls(graph const& solved);
[[nodiscard]] std::vector<std::string> find_crossing_arcs(graph const& solved, rounding_bar bar);
void add_broken_pairs(std::vector<solve_arc> const& arcs, std::size_t first, rounding_bar bar,
                      std::vector<std::string>& found);
[[nodiscard]] bool is_crossing(solve_arc first, solve_arc second, rounding_bar bar);
[[nodiscard]] bool is_at_an_end(vector2 point, solve_arc arc, rounding_bar bar);
[[nodiscard]] bool is_ending_inside(solve_arc ending, solve_arc other, rounding_bar bar);
[[nodiscard]] bool is_overlapping(solve_arc first, solve_arc second, rounding_bar bar);

std::vector<std::string> find_exhibit_breaches(listed_case const& listed,
                                               skeleton_solver_oracle::case_input const& input,
                                               skeleton_solver::solve_result const& result)
{
    // Every instrument reads ids unchecked, and find_unsoundness reports the ranges.
    if (!find_range_breaches(result.graph).empty())
    {
        return {};
    }
    rounding_bar const bar = make_rounding_bar(input);
    if (std::ranges::find(time_ordered_cases, listed.id.value) != time_ordered_cases.end())
    {
        return find_backward_edges(result.graph, bar);
    }
    if (std::ranges::find(crossing_checked_cases, listed.id.value) != crossing_checked_cases.end())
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
    std::vector<double> const times = list_node_times(solved);
    for (interior_edge const& interior : solved.interior_edges)
    {
        edge const& travelled = get_edge(solved, interior.edge_id);
        if (!travelled.target)
        {
            continue;
        }
        double const from = times[static_cast<std::size_t>(travelled.source.value)];
        double const to = times[static_cast<std::size_t>(travelled.target->value)];
        if (!(to >= from - bar.value))
        {
            found.push_back("interior edge " + std::to_string(interior.edge_id.value) + " runs backwards from time "
                            + std::to_string(from) + " to " + std::to_string(to));
        }
    }
    return found;
}

std::vector<double> list_node_times(graph const& solved)
{
    std::vector<std::optional<exterior_id>> const walls = list_dating_walls(solved);
    std::vector<double> times(solved.nodes.size(), 0);
    for (std::size_t at = 0; at < walls.size(); ++at)
    {
        if (walls[at])
        {
            times[at] = skeleton_solver::detail::distance_to_wall_line(solved, *walls[at], solved.nodes[at].position)
                        / get_weight(solved, *walls[at]);
        }
    }
    return times;
}

// The interior edges ascend by id, so the first to reach a node is its lowest.
std::vector<std::optional<exterior_id>> list_dating_walls(graph const& solved)
{
    std::vector<std::optional<exterior_id>> walls(solved.nodes.size());
    auto const date = [&solved, &walls](node_id dated, exterior_id wall) {
        bool const is_interior = dated.value >= solved.num_exterior_nodes;
        std::optional<exterior_id>& held = walls[static_cast<std::size_t>(dated.value)];
        if (is_interior && !held)
        {
            held = wall;
        }
    };
    for (interior_edge const& interior : solved.interior_edges)
    {
        edge const& travelled = get_edge(solved, interior.edge_id);
        exterior_id const wall{interior.clockwise_parent.value.value};
        date(travelled.source, wall);
        if (travelled.target)
        {
            date(*travelled.target, wall);
        }
    }
    return walls;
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

// Only a meeting within the bar of an end of each arc is the arcs meeting at a node.
bool is_crossing(solve_arc first, solve_arc second, rounding_bar bar)
{
    if (is_ending_inside(first, second, bar) || is_ending_inside(second, first, bar))
    {
        return true;
    }
    std::optional<skeleton_solver::detail::segment_intersection> const hit =
        skeleton_solver::detail::intersect_segments(first.line, second.line);
    return hit && !(is_at_an_end(hit->point, first, bar) && is_at_an_end(hit->point, second, bar));
}

bool is_at_an_end(vector2 point, solve_arc arc, rounding_bar bar)
{
    return skeleton_solver::detail::compute_distance(point, arc.line.start.value) <= bar.value
           || skeleton_solver::detail::compute_distance(point, arc.line.end.value) <= bar.value;
}

// An end that rounding leaves short of the other arc meets it without intersecting it.
bool is_ending_inside(solve_arc ending, solve_arc other, rounding_bar bar)
{
    std::array<vector2, 2> const ends{ending.line.start.value, ending.line.end.value};
    return std::ranges::any_of(ends, [other, bar](vector2 end) {
        return skeleton_solver::detail::compute_distance_to_segment(end, other.line) <= bar.value
               && !is_at_an_end(end, other, bar);
    });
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
    double const shared = (std::min)(length, (std::max)(from, to)) - (std::max)(0.0, (std::min)(from, to));
    return shared > bar.value;
}
}

#include "fp_guard_end.h"
