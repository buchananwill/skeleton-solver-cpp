#include "fp_guard.h"

#include "collinear_samples_checks.h"

#include "planar_geometry.h"
#include "segment.h"
#include "solve_arcs.h"

#include <skeleton_solver/graph.h>
#include <skeleton_solver/vector2.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <string>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::graph;
using skeleton_solver::vector2;
using skeleton_solver::detail::compute_distance;
using skeleton_solver::detail::segment;
using skeleton_solver::detail::segment_end;
using skeleton_solver::detail::segment_start;

// Upstream derives these by hand for the bare shape; the issue note tables them.
inline constexpr std::array<segment, 8> bare_arcs{{
    {.start = segment_start{vector2{100, 100}}, .end = segment_end{vector2{175, 175}}},
    {.start = segment_start{vector2{250, 250}}, .end = segment_end{vector2{175, 175}}},
    {.start = segment_start{vector2{175, 175}}, .end = segment_end{vector2{175, 325}}},
    {.start = segment_start{vector2{175, 175}}, .end = segment_end{vector2{325, 175}}},
    {.start = segment_start{vector2{100, 400}}, .end = segment_end{vector2{175, 325}}},
    {.start = segment_start{vector2{250, 400}}, .end = segment_end{vector2{175, 325}}},
    {.start = segment_start{vector2{400, 100}}, .end = segment_end{vector2{325, 175}}},
    {.start = segment_start{vector2{400, 250}}, .end = segment_end{vector2{325, 175}}},
}};

[[nodiscard]] bool is_on_bare_arc(solve_arc arc, segment bare, rounding_bar bar);
[[nodiscard]] double measure_covered_length(std::vector<solve_arc> const& arcs, segment bare, rounding_bar bar);
// The other end of each arc from the sample's node.
[[nodiscard]] std::vector<vector2> list_far_ends(std::vector<solve_arc> const& arcs, skeleton_solver::node_id sample);
[[nodiscard]] bool is_on_any_bare_arc(solve_arc arc, rounding_bar bar);
[[nodiscard]] bool is_on_bare_shape(vector2 point, rounding_bar bar);
[[nodiscard]] bool is_bare_corner(vector2 point, rounding_bar bar);
void add_uncovered_bare_arcs(std::vector<solve_arc> const& arcs, rounding_bar bar, std::vector<std::string>& found);
void add_stray_arcs(graph const& solved, std::vector<solve_arc> const& arcs, rounding_bar bar,
                    std::vector<std::string>& found);
void add_sample_breaches(graph const& solved, std::vector<solve_arc> const& arcs, rounding_bar bar,
                         std::vector<std::string>& found);

std::vector<std::string> find_collinear_sample_breaches(graph const& solved, rounding_bar bar)
{
    std::vector<solve_arc> const arcs = list_solve_arcs(solved);
    std::vector<std::string> found;
    add_uncovered_bare_arcs(arcs, bar, found);
    add_stray_arcs(solved, arcs, bar, found);
    add_sample_breaches(solved, arcs, bar, found);
    return found;
}

bool is_on_bare_arc(solve_arc arc, segment bare, rounding_bar bar)
{
    return skeleton_solver::detail::compute_distance_to_segment(arc.line.start.value, bare) <= bar.value
           && skeleton_solver::detail::compute_distance_to_segment(arc.line.end.value, bare) <= bar.value;
}

bool is_on_any_bare_arc(solve_arc arc, rounding_bar bar)
{
    return std::ranges::any_of(bare_arcs, [arc, bar](segment bare) { return is_on_bare_arc(arc, bare, bar); });
}

bool is_on_bare_shape(vector2 point, rounding_bar bar)
{
    return std::ranges::any_of(bare_arcs, [point, bar](segment bare) {
        return skeleton_solver::detail::compute_distance_to_segment(point, bare) <= bar.value;
    });
}

bool is_bare_corner(vector2 point, rounding_bar bar)
{
    constexpr std::array<vector2, 6> corners{{{100, 100}, {250, 250}, {100, 400}, {250, 400}, {400, 100}, {400, 250}}};
    return std::ranges::any_of(corners,
                               [point, bar](vector2 corner) { return compute_distance(point, corner) <= bar.value; });
}

void add_uncovered_bare_arcs(std::vector<solve_arc> const& arcs, rounding_bar bar, std::vector<std::string>& found)
{
    for (std::size_t at = 0; at < bare_arcs.size(); ++at)
    {
        segment const bare = bare_arcs[at];
        double const covered = measure_covered_length(arcs, bare, bar);
        double const length = compute_distance(bare.start.value, bare.end.value);
        if (!(std::fabs(covered - length) <= bar.value))
        {
            found.push_back("bare arc " + std::to_string(at) + " of length " + std::to_string(length)
                            + " is covered for " + std::to_string(covered));
        }
    }
}

double measure_covered_length(std::vector<solve_arc> const& arcs, segment bare, rounding_bar bar)
{
    double covered = 0;
    for (solve_arc const& arc : arcs)
    {
        if (is_on_bare_arc(arc, bare, bar))
        {
            covered += compute_distance(arc.line.start.value, arc.line.end.value);
        }
    }
    return covered;
}

// Every arc is a part of a bare arc or comes from a sample.
void add_stray_arcs(graph const& solved, std::vector<solve_arc> const& arcs, rounding_bar bar,
                    std::vector<std::string>& found)
{
    for (solve_arc const& arc : arcs)
    {
        auto const is_sample = [&solved, bar](skeleton_solver::node_id id) {
            return id.value < solved.num_exterior_nodes
                   && !is_bare_corner(solved.nodes[static_cast<std::size_t>(id.value)].position, bar);
        };
        if (!is_on_any_bare_arc(arc, bar) && !is_sample(arc.source) && !is_sample(arc.target))
        {
            found.push_back("arc " + spell(arc) + " is on no bare arc and comes from no sample");
        }
    }
}

void add_sample_breaches(graph const& solved, std::vector<solve_arc> const& arcs, rounding_bar bar,
                         std::vector<std::string>& found)
{
    for (int sample = 0; sample < solved.num_exterior_nodes; ++sample)
    {
        if (is_bare_corner(solved.nodes[static_cast<std::size_t>(sample)].position, bar))
        {
            continue;
        }
        std::vector<vector2> const far_ends = list_far_ends(arcs, skeleton_solver::node_id{sample});
        bool const is_one_arc_to_the_shape = far_ends.size() == 1 && is_on_bare_shape(far_ends.front(), bar);
        if (!is_one_arc_to_the_shape)
        {
            found.push_back("sample " + std::to_string(sample) + " does not have one arc to the bare shape's arcs");
        }
    }
}

std::vector<vector2> list_far_ends(std::vector<solve_arc> const& arcs, skeleton_solver::node_id sample)
{
    std::vector<vector2> far_ends;
    for (solve_arc const& arc : arcs)
    {
        if (arc.source.value == sample.value)
        {
            far_ends.push_back(arc.line.end.value);
        }
        else if (arc.target.value == sample.value)
        {
            far_ends.push_back(arc.line.start.value);
        }
    }
    return far_ends;
}
}

#include "fp_guard_end.h"
