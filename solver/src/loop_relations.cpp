#include "fp_guard.h"

#include "loop_relations.h"

#include "loop_crossing.h"
#include "number_semantics.h"
#include "planar_geometry.h"
#include "segment.h"
#include "skeleton_solver/floor_lengths.h"
#include "skeleton_solver/input_refusal.h"
#include "skeleton_solver/vector2.h"
#include "tolerances.h"

#include <array>
#include <cmath>
#include <cstddef>
#include <optional>
#include <span>
#include <vector>

namespace skeleton_solver::detail
{
// Two loops by their places among the loops; the same place twice asks a loop of itself.
struct loop_pair
{
    std::size_t first{};
    std::size_t second{};
};

// One search for two edges that cross, or that are in contact.
struct edge_search
{
    std::span<std::vector<vector2> const> loops;
    loop_conflict_kind kind{};
    perceptual_floor_length floor;
};

[[nodiscard]] std::optional<loop_conflict> find_self_crossing(std::span<std::vector<vector2> const> loops,
                                                              perceptual_floor_length floor);
[[nodiscard]] std::optional<loop_conflict> find_degenerate_hole(std::span<std::vector<vector2> const> loops,
                                                                perceptual_floor_length floor);
[[nodiscard]] std::optional<loop_conflict> find_edge_pair(edge_search search);
[[nodiscard]] std::optional<loop_conflict> find_partner_loop(edge_search search, std::size_t first);
[[nodiscard]] std::optional<loop_conflict> find_edges_between(edge_search search, loop_pair pair);
[[nodiscard]] std::optional<loop_conflict> find_partner_edge(edge_search search, loop_pair pair, std::size_t at);
[[nodiscard]] bool are_edges_related(segment first, segment second, loop_conflict_kind kind,
                                     perceptual_floor_length floor);
[[nodiscard]] bool are_edges_in_contact(segment first, segment second, perceptual_floor_length floor);
[[nodiscard]] bool share_a_vertex(std::size_t first, std::size_t second, std::size_t count);
[[nodiscard]] std::optional<loop_conflict> find_outside_hole(std::span<std::vector<vector2> const> loops);
[[nodiscard]] std::optional<loop_conflict> find_nested_hole(std::span<std::vector<vector2> const> loops);
[[nodiscard]] std::optional<std::size_t> find_containing_hole(std::span<std::vector<vector2> const> loops,
                                                              std::size_t inner);
[[nodiscard]] loop_conflict make_nesting_conflict(loop_conflict_kind kind, loop_pair pair);

std::optional<loop_conflict> find_loop_conflict(std::span<std::vector<vector2> const> loops,
                                                perceptual_floor_length floor)
{
    std::optional<loop_conflict> found = find_self_crossing(loops, floor);
    if (!found)
    {
        found = find_degenerate_hole(loops, floor);
    }
    if (!found)
    {
        found = find_edge_pair({.loops = loops, .kind = loop_conflict_kind::crossing, .floor = floor});
    }
    if (!found)
    {
        found = find_edge_pair({.loops = loops, .kind = loop_conflict_kind::contact, .floor = floor});
    }
    if (!found)
    {
        found = find_outside_hole(loops);
    }
    if (!found)
    {
        found = find_nested_hole(loops);
    }
    return found;
}

bool is_degenerate_ring(std::span<vector2 const> ring, perceptual_floor_length floor)
{
    return std::fabs(compute_signed_area(ring)) < compute_degenerate_area_bar(floor, compute_ring_perimeter(ring));
}

std::optional<loop_conflict> find_self_crossing(std::span<std::vector<vector2> const> loops,
                                                perceptual_floor_length floor)
{
    for (std::size_t at = 0; at < loops.size(); ++at)
    {
        std::optional<loop_crossing> const crossing = find_first_crossing(loops[at], floor);
        if (crossing)
        {
            loop_index const own{static_cast<int>(at)};
            return loop_conflict{
                .kind = loop_conflict_kind::self_crossing,
                .loops = {own, own},
                .edges = {input_edge_index{crossing->first.value}, input_edge_index{crossing->second.value}}};
        }
    }
    return std::nullopt;
}

// Only holes are asked: a single degenerate outline is the outline rules' to refuse.
std::optional<loop_conflict> find_degenerate_hole(std::span<std::vector<vector2> const> loops,
                                                  perceptual_floor_length floor)
{
    for (std::size_t at = 1; at < loops.size(); ++at)
    {
        if (is_degenerate_ring(loops[at], floor))
        {
            return loop_conflict{
                .kind = loop_conflict_kind::degenerate_hole, .loops = {loop_index{static_cast<int>(at)}}, .edges = {}};
        }
    }
    return std::nullopt;
}

std::optional<loop_conflict> find_edge_pair(edge_search search)
{
    for (std::size_t first = 0; first < search.loops.size(); ++first)
    {
        std::optional<loop_conflict> found = find_partner_loop(search, first);
        if (found)
        {
            return found;
        }
    }
    return std::nullopt;
}

// Contact asks each loop of itself before the loops after it; crossing asks only different loops.
std::optional<loop_conflict> find_partner_loop(edge_search search, std::size_t first)
{
    std::size_t const own_offset = search.kind == loop_conflict_kind::contact ? 0 : 1;
    for (std::size_t second = first + own_offset; second < search.loops.size(); ++second)
    {
        std::optional<loop_conflict> found = find_edges_between(search, {.first = first, .second = second});
        if (found)
        {
            return found;
        }
    }
    return std::nullopt;
}

std::optional<loop_conflict> find_edges_between(edge_search search, loop_pair pair)
{
    for (std::size_t at = 0; at < search.loops[pair.first].size(); ++at)
    {
        std::optional<loop_conflict> found = find_partner_edge(search, pair, at);
        if (found)
        {
            return found;
        }
    }
    return std::nullopt;
}

// Within one loop, only the later edges that share no vertex with edge `at`.
std::optional<loop_conflict> find_partner_edge(edge_search search, loop_pair pair, std::size_t at)
{
    std::span<vector2 const> const first_ring = search.loops[pair.first];
    std::span<vector2 const> const second_ring = search.loops[pair.second];
    bool const is_one_loop = pair.first == pair.second;
    segment const first_edge = get_ring_edge(first_ring, at);
    for (std::size_t other = is_one_loop ? at + 1 : 0; other < second_ring.size(); ++other)
    {
        bool const is_neighbour = is_one_loop && share_a_vertex(at, other, first_ring.size());
        if (!is_neighbour
            && are_edges_related(first_edge, get_ring_edge(second_ring, other), search.kind, search.floor))
        {
            return loop_conflict{
                .kind = search.kind,
                .loops = {loop_index{static_cast<int>(pair.first)}, loop_index{static_cast<int>(pair.second)}},
                .edges = {input_edge_index{static_cast<int>(at)}, input_edge_index{static_cast<int>(other)}}};
        }
    }
    return std::nullopt;
}

bool are_edges_related(segment first, segment second, loop_conflict_kind kind, perceptual_floor_length floor)
{
    return kind == loop_conflict_kind::crossing ? is_crossing_away_from_ends(first, second, floor)
                                                : are_edges_in_contact(first, second, floor);
}

// edgesTouch: it sees a shared wall, which the intersection of parallel segments cannot.
bool are_edges_in_contact(segment first, segment second, perceptual_floor_length floor)
{
    std::array<double, 4> const distances{
        compute_distance_to_segment(first.start.value, second), compute_distance_to_segment(first.end.value, second),
        compute_distance_to_segment(second.start.value, first), compute_distance_to_segment(second.end.value, first)};
    return minimum_of(distances) < floor.value;
}

bool share_a_vertex(std::size_t first, std::size_t second, std::size_t count)
{
    return first == second || get_next_index(first, count) == second || get_next_index(second, count) == first;
}

// One vertex decides nesting, which is sound once no two loops cross or touch.
std::optional<loop_conflict> find_outside_hole(std::span<std::vector<vector2> const> loops)
{
    for (std::size_t at = 1; at < loops.size(); ++at)
    {
        if (!is_point_in_polygon(loops[at].front(), loops.front()))
        {
            return make_nesting_conflict(loop_conflict_kind::hole_outside_outline, {.first = at, .second = 0});
        }
    }
    return std::nullopt;
}

std::optional<loop_conflict> find_nested_hole(std::span<std::vector<vector2> const> loops)
{
    for (std::size_t inner = 1; inner < loops.size(); ++inner)
    {
        std::optional<std::size_t> const outer = find_containing_hole(loops, inner);
        if (outer)
        {
            return make_nesting_conflict(loop_conflict_kind::hole_inside_hole, {.first = inner, .second = *outer});
        }
    }
    return std::nullopt;
}

std::optional<std::size_t> find_containing_hole(std::span<std::vector<vector2> const> loops, std::size_t inner)
{
    for (std::size_t outer = 1; outer < loops.size(); ++outer)
    {
        if (outer != inner && is_point_in_polygon(loops[inner].front(), loops[outer]))
        {
            return outer;
        }
    }
    return std::nullopt;
}

loop_conflict make_nesting_conflict(loop_conflict_kind kind, loop_pair pair)
{
    return loop_conflict{.kind = kind,
                         .loops = {loop_index{static_cast<int>(pair.first)}, loop_index{static_cast<int>(pair.second)}},
                         .edges = {}};
}
}

#include "fp_guard_end.h"
