#include "fp_guard.h"

#include "loop_relations.h"

#include "loop_crossing.h"
#include "number_semantics.h"
#include "planar_geometry.h"
#include "ring.h"
#include "segment.h"
#include "skeleton_solver/floor_lengths.h"
#include "skeleton_solver/input_refusal.h"
#include "skeleton_solver/strong_value.h"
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
using first_loop_place = strong_value<struct first_loop_place_tag, std::size_t>;
using second_loop_place = strong_value<struct second_loop_place_tag, std::size_t>;

struct loop_pair
{
    first_loop_place first;
    second_loop_place second;
};

// One edge of each loop of a pair, in the order the search asks them.
struct edge_pair
{
    loop_pair loops;
    first_edge_index first;
    second_edge_index second;
};

enum class edge_relation { crossing, contact };

struct edge_search
{
    std::span<std::vector<vector2> const> loops;
    edge_relation relation{};
    perceptual_floor_length floor;
};

[[nodiscard]] std::optional<loop_conflict> find_self_crossing(std::span<std::vector<vector2> const> loops,
                                                              perceptual_floor_length floor);
[[nodiscard]] std::optional<loop_conflict> find_degenerate_hole(std::span<std::vector<vector2> const> loops,
                                                                perceptual_floor_length floor);
[[nodiscard]] std::optional<loop_conflict> find_edge_conflict(edge_search search);
[[nodiscard]] std::optional<loop_conflict> find_conflict_between(edge_search search, loop_pair loops);
[[nodiscard]] std::optional<loop_conflict> find_pair_conflict(edge_search search, edge_pair pair);
[[nodiscard]] bool are_edges_related(segment first, segment second, edge_relation relation,
                                     perceptual_floor_length floor);
[[nodiscard]] bool are_edges_in_contact(segment first, segment second, perceptual_floor_length floor);
[[nodiscard]] bool are_neighbouring_edges(first_edge_index first, second_edge_index second, ring_size count);
[[nodiscard]] std::optional<loop_conflict> find_outside_hole(std::span<std::vector<vector2> const> loops);
[[nodiscard]] std::optional<loop_conflict> find_nested_hole(std::span<std::vector<vector2> const> loops);
[[nodiscard]] std::optional<second_loop_place> find_containing_hole(std::span<std::vector<vector2> const> loops,
                                                                    first_loop_place inner);
[[nodiscard]] loop_conflict make_pair_conflict(loop_conflict_kind kind, loop_pair loops);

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
        found = find_edge_conflict({.loops = loops, .relation = edge_relation::crossing, .floor = floor});
    }
    if (!found)
    {
        found = find_edge_conflict({.loops = loops, .relation = edge_relation::contact, .floor = floor});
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
        if (find_first_crossing(loops[at], floor))
        {
            return make_pair_conflict(loop_conflict_kind::self_crossing,
                                      {.first = first_loop_place{at}, .second = second_loop_place{at}});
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
            return loop_conflict{.kind = loop_conflict_kind::degenerate_hole,
                                 .loops = {loop_index{static_cast<int>(at)}}};
        }
    }
    return std::nullopt;
}

std::optional<loop_conflict> find_edge_conflict(edge_search search)
{
    std::size_t const own_offset = search.relation == edge_relation::contact ? 0 : 1;
    std::optional<loop_conflict> found;
    for (std::size_t first = 0; !found && first < search.loops.size(); ++first)
    {
        for (std::size_t second = first + own_offset; !found && second < search.loops.size(); ++second)
        {
            found =
                find_conflict_between(search, {.first = first_loop_place{first}, .second = second_loop_place{second}});
        }
    }
    return found;
}

std::optional<loop_conflict> find_conflict_between(edge_search search, loop_pair loops)
{
    std::size_t const first_count = search.loops[loops.first.value].size();
    std::size_t const second_count = search.loops[loops.second.value].size();
    bool const is_one_loop = loops.first.value == loops.second.value;
    std::optional<loop_conflict> found;
    for (std::size_t at = 0; !found && at < first_count; ++at)
    {
        for (std::size_t other = is_one_loop ? at + 1 : 0; !found && other < second_count; ++other)
        {
            found = find_pair_conflict(search, {.loops = loops,
                                                .first = first_edge_index{static_cast<int>(at)},
                                                .second = second_edge_index{static_cast<int>(other)}});
        }
    }
    return found;
}

std::optional<loop_conflict> find_pair_conflict(edge_search search, edge_pair pair)
{
    std::span<vector2 const> const first_ring = search.loops[pair.loops.first.value];
    std::span<vector2 const> const second_ring = search.loops[pair.loops.second.value];
    bool const is_one_loop = pair.loops.first.value == pair.loops.second.value;
    bool const is_neighbour =
        is_one_loop && are_neighbouring_edges(pair.first, pair.second, ring_size{first_ring.size()});
    if (is_neighbour)
    {
        return std::nullopt;
    }
    segment const first_edge = get_ring_edge(first_ring, static_cast<std::size_t>(pair.first.value));
    segment const second_edge = get_ring_edge(second_ring, static_cast<std::size_t>(pair.second.value));
    if (!are_edges_related(first_edge, second_edge, search.relation, search.floor))
    {
        return std::nullopt;
    }
    loop_conflict_kind const kind =
        search.relation == edge_relation::crossing ? loop_conflict_kind::crossing : loop_conflict_kind::contact;
    return make_pair_conflict(kind, pair.loops);
}

bool are_edges_related(segment first, segment second, edge_relation relation, perceptual_floor_length floor)
{
    return relation == edge_relation::crossing ? is_crossing_away_from_ends(first, second, floor)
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

bool are_neighbouring_edges(first_edge_index first, second_edge_index second, ring_size count)
{
    auto const one = static_cast<std::size_t>(first.value);
    auto const other = static_cast<std::size_t>(second.value);
    return one == other || get_next_index(one, count) == other || get_next_index(other, count) == one;
}

// One vertex decides nesting, which is sound once no two loops cross or touch.
std::optional<loop_conflict> find_outside_hole(std::span<std::vector<vector2> const> loops)
{
    for (std::size_t at = 1; at < loops.size(); ++at)
    {
        if (!is_point_in_polygon(loops[at].front(), loops.front()))
        {
            return make_pair_conflict(loop_conflict_kind::hole_outside_outline,
                                      {.first = first_loop_place{at}, .second = second_loop_place{0}});
        }
    }
    return std::nullopt;
}

std::optional<loop_conflict> find_nested_hole(std::span<std::vector<vector2> const> loops)
{
    for (std::size_t at = 1; at < loops.size(); ++at)
    {
        first_loop_place const inner{at};
        std::optional<second_loop_place> const outer = find_containing_hole(loops, inner);
        if (outer)
        {
            return make_pair_conflict(loop_conflict_kind::hole_inside_hole, {.first = inner, .second = *outer});
        }
    }
    return std::nullopt;
}

std::optional<second_loop_place> find_containing_hole(std::span<std::vector<vector2> const> loops,
                                                      first_loop_place inner)
{
    for (std::size_t outer = 1; outer < loops.size(); ++outer)
    {
        bool const is_containing =
            outer != inner.value && is_point_in_polygon(loops[inner.value].front(), loops[outer]);
        if (is_containing)
        {
            return second_loop_place{outer};
        }
    }
    return std::nullopt;
}

loop_conflict make_pair_conflict(loop_conflict_kind kind, loop_pair loops)
{
    return loop_conflict{
        .kind = kind,
        .loops = {loop_index{static_cast<int>(loops.first.value)}, loop_index{static_cast<int>(loops.second.value)}}};
}
}

#include "fp_guard_end.h"
