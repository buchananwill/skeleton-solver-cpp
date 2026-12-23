#include "fp_guard.h"

#include "collinear_samples_checks.h"

#include "edge_queries.h"
#include "geometry_roles.h"
#include "planar_geometry.h"
#include "segment.h"
#include "solve_arcs.h"
#include "vector_math.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/vector2.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <string>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::graph;
using skeleton_solver::node_id;
using skeleton_solver::vector2;
using skeleton_solver::detail::compute_distance;
using skeleton_solver::detail::get_node;
using skeleton_solver::detail::segment;
using skeleton_solver::detail::segment_end;
using skeleton_solver::detail::segment_start;

// Upstream derives these by hand for the bare shape; the issue note tables them.
inline constexpr std::array<segment, 8> bare_arcs{{
    {.start = segment_start{vector2{.x = 100, .y = 100}}, .end = segment_end{vector2{.x = 175, .y = 175}}},
    {.start = segment_start{vector2{.x = 250, .y = 250}}, .end = segment_end{vector2{.x = 175, .y = 175}}},
    {.start = segment_start{vector2{.x = 175, .y = 175}}, .end = segment_end{vector2{.x = 175, .y = 325}}},
    {.start = segment_start{vector2{.x = 175, .y = 175}}, .end = segment_end{vector2{.x = 325, .y = 175}}},
    {.start = segment_start{vector2{.x = 100, .y = 400}}, .end = segment_end{vector2{.x = 175, .y = 325}}},
    {.start = segment_start{vector2{.x = 250, .y = 400}}, .end = segment_end{vector2{.x = 175, .y = 325}}},
    {.start = segment_start{vector2{.x = 400, .y = 100}}, .end = segment_end{vector2{.x = 325, .y = 175}}},
    {.start = segment_start{vector2{.x = 400, .y = 250}}, .end = segment_end{vector2{.x = 325, .y = 175}}},
}};

// How far along a bare arc, from its start, one arc on it reaches.
struct covered_span
{
    double from{};
    double to{};
};

[[nodiscard]] bool is_on_bare_arc(solve_arc arc, segment bare, rounding_bar bar);
[[nodiscard]] std::vector<covered_span> list_covered_spans(std::vector<solve_arc> const& arcs, segment bare,
                                                           rounding_bar bar);
[[nodiscard]] bool is_covered_end_to_end(std::vector<covered_span> spans, segment bare, rounding_bar bar);
[[nodiscard]] bool is_sample(graph const& solved, node_id id, rounding_bar bar);
[[nodiscard]] bool has_sample_neighbour(graph const& solved, std::vector<solve_arc> const& arcs, node_id at,
                                        rounding_bar bar);
[[nodiscard]] std::vector<node_id> list_neighbours(std::vector<solve_arc> const& arcs, node_id of);
[[nodiscard]] bool is_on_any_bare_arc(solve_arc arc, rounding_bar bar);
[[nodiscard]] bool is_on_bare_shape(vector2 point, rounding_bar bar);
[[nodiscard]] bool is_bare_corner(vector2 point, rounding_bar bar);
void add_uncovered_bare_arcs(std::vector<solve_arc> const& arcs, rounding_bar bar, std::vector<std::string>& found);
[[nodiscard]] std::vector<node_id> list_arc_ends(std::vector<solve_arc> const& arcs, segment bare, rounding_bar bar);
[[nodiscard]] std::vector<node_id> list_unmet_divisions(graph const& solved, std::vector<solve_arc> const& arcs,
                                                        segment bare, rounding_bar bar);
void add_unmet_divisions(graph const& solved, std::vector<solve_arc> const& arcs, rounding_bar bar,
                         std::vector<std::string>& found);
void add_stray_arcs(graph const& solved, std::vector<solve_arc> const& arcs, rounding_bar bar,
                    std::vector<std::string>& found);
void add_sample_breaches(graph const& solved, std::vector<solve_arc> const& arcs, rounding_bar bar,
                         std::vector<std::string>& found);

std::vector<std::string> find_collinear_sample_breaches(graph const& solved, rounding_bar bar)
{
    std::vector<solve_arc> const arcs = list_solve_arcs(solved);
    std::vector<std::string> found;
    add_uncovered_bare_arcs(arcs, bar, found);
    add_unmet_divisions(solved, arcs, bar, found);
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
    constexpr std::array<vector2, 6> corners{{{.x = 100, .y = 100},
                                              {.x = 250, .y = 250},
                                              {.x = 100, .y = 400},
                                              {.x = 250, .y = 400},
                                              {.x = 400, .y = 100},
                                              {.x = 400, .y = 250}}};
    return std::ranges::any_of(corners,
                               [point, bar](vector2 corner) { return compute_distance(point, corner) <= bar.value; });
}

bool is_sample(graph const& solved, node_id id, rounding_bar bar)
{
    return id.value < solved.num_exterior_nodes && !is_bare_corner(get_node(solved, id).position, bar);
}

void add_uncovered_bare_arcs(std::vector<solve_arc> const& arcs, rounding_bar bar, std::vector<std::string>& found)
{
    for (std::size_t at = 0; at < bare_arcs.size(); ++at)
    {
        segment const bare = bare_arcs[at];
        if (!is_covered_end_to_end(list_covered_spans(arcs, bare, bar), bare, bar))
        {
            found.push_back("bare arc " + std::to_string(at) + " is not covered from end to end");
        }
    }
}

std::vector<covered_span> list_covered_spans(std::vector<solve_arc> const& arcs, segment bare, rounding_bar bar)
{
    vector2 const origin = bare.start.value;
    vector2 const step = skeleton_solver::detail::subtract(bare.end.value, origin);
    double const length = compute_distance(origin, bare.end.value);
    auto const project = [origin, step, length](vector2 point) {
        return skeleton_solver::detail::dot(skeleton_solver::detail::subtract(point, origin), step) / length;
    };
    std::vector<covered_span> spans;
    for (solve_arc const& arc : arcs)
    {
        if (is_on_bare_arc(arc, bare, bar))
        {
            double const start = project(arc.line.start.value);
            double const end = project(arc.line.end.value);
            spans.push_back({.from = (std::min)(start, end), .to = (std::max)(start, end)});
        }
    }
    return spans;
}

bool is_covered_end_to_end(std::vector<covered_span> spans, segment bare, rounding_bar bar)
{
    std::ranges::sort(spans, {}, &covered_span::from);
    double reach = 0;
    for (covered_span const span : spans)
    {
        if (span.from > reach + bar.value)
        {
            return false;
        }
        reach = (std::max)(reach, span.to);
    }
    return reach >= compute_distance(bare.start.value, bare.end.value) - bar.value;
}

// A node that divides a bare arc is one that a sample's arc meets.
void add_unmet_divisions(graph const& solved, std::vector<solve_arc> const& arcs, rounding_bar bar,
                         std::vector<std::string>& found)
{
    for (std::size_t at = 0; at < bare_arcs.size(); ++at)
    {
        for (node_id const end : list_unmet_divisions(solved, arcs, bare_arcs[at], bar))
        {
            found.push_back("bare arc " + std::to_string(at) + " is divided at node " + std::to_string(end.value)
                            + ", which no sample's arc meets");
        }
    }
}

// One entry for each end of each arc on the bare arc that divides it and meets no sample.
std::vector<node_id> list_unmet_divisions(graph const& solved, std::vector<solve_arc> const& arcs, segment bare,
                                          rounding_bar bar)
{
    std::vector<node_id> unmet = list_arc_ends(arcs, bare, bar);
    std::erase_if(unmet, [&solved, &arcs, bare, bar](node_id end) {
        vector2 const position = get_node(solved, end).position;
        bool const is_dividing = compute_distance(position, bare.start.value) > bar.value
                                 && compute_distance(position, bare.end.value) > bar.value;
        return !is_dividing || has_sample_neighbour(solved, arcs, end, bar);
    });
    return unmet;
}

std::vector<node_id> list_arc_ends(std::vector<solve_arc> const& arcs, segment bare, rounding_bar bar)
{
    std::vector<node_id> ends;
    for (solve_arc const& arc : arcs)
    {
        if (is_on_bare_arc(arc, bare, bar))
        {
            ends.push_back(arc.source);
            ends.push_back(arc.target);
        }
    }
    return ends;
}

bool has_sample_neighbour(graph const& solved, std::vector<solve_arc> const& arcs, node_id at, rounding_bar bar)
{
    return std::ranges::any_of(list_neighbours(arcs, at),
                               [&solved, bar](node_id other) { return is_sample(solved, other, bar); });
}

void add_stray_arcs(graph const& solved, std::vector<solve_arc> const& arcs, rounding_bar bar,
                    std::vector<std::string>& found)
{
    for (solve_arc const& arc : arcs)
    {
        bool const is_from_a_sample = is_sample(solved, arc.source, bar) || is_sample(solved, arc.target, bar);
        if (!is_on_any_bare_arc(arc, bar) && !is_from_a_sample)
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
        if (!is_sample(solved, node_id{sample}, bar))
        {
            continue;
        }
        std::vector<node_id> const neighbours = list_neighbours(arcs, node_id{sample});
        bool const is_one_arc_to_the_shape =
            neighbours.size() == 1 && is_on_bare_shape(get_node(solved, neighbours.front()).position, bar);
        if (!is_one_arc_to_the_shape)
        {
            found.push_back("sample " + std::to_string(sample) + " does not have one arc to the bare shape's arcs");
        }
    }
}

std::vector<node_id> list_neighbours(std::vector<solve_arc> const& arcs, node_id of)
{
    std::vector<node_id> neighbours;
    for (solve_arc const& arc : arcs)
    {
        if (arc.source == of)
        {
            neighbours.push_back(arc.target);
        }
        else if (arc.target == of)
        {
            neighbours.push_back(arc.source);
        }
    }
    return neighbours;
}
}

#include "fp_guard_end.h"
