#include "fp_guard.h"

#include "loop_crossing.h"

#include "fusion_probe.h"
#include "fusion_probe_definition.h"
#include "geometry_roles.h"
#include "number_semantics.h"
#include "planar_geometry.h"
#include "segment.h"

#include <skeleton_solver/floor_lengths.h>
#include <skeleton_solver/vector2.h>

#include <cstddef>
#include <optional>
#include <span>

namespace skeleton_solver::detail
{
[[nodiscard]] std::optional<loop_crossing> find_later_crossing(std::span<vector2 const> ring, std::size_t first,
                                                               perceptual_floor_length floor);
[[nodiscard]] segment get_ring_edge(std::span<vector2 const> ring, std::size_t index);
[[nodiscard]] segment_length get_edge_length(segment edge);
[[nodiscard]] bool is_crossing_away_from_ends(segment first, segment second, perceptual_floor_length floor);

SKELETON_SOLVER_DEFINE_FUSION_PROBE(loop_crossing_avoids_fusion)

bool is_endpoint_touch(double parameter, segment_length length, perceptual_floor_length floor)
{
    return minimum(parameter, 1 - parameter) * length.value < floor.value;
}

std::optional<loop_crossing> find_first_crossing(std::span<vector2 const> ring, perceptual_floor_length floor)
{
    std::size_t const count = ring.size();
    if (count < 4)
    {
        return std::nullopt;
    }
    for (std::size_t first = 0; first < count; ++first)
    {
        std::optional<loop_crossing> const found = find_later_crossing(ring, first, floor);
        if (found)
        {
            return found;
        }
    }
    return std::nullopt;
}

std::optional<loop_crossing> find_later_crossing(std::span<vector2 const> ring, std::size_t first,
                                                 perceptual_floor_length floor)
{
    for (std::size_t second = first + 2; second < ring.size(); ++second)
    {
        // The closing edge is the first edge's neighbour.
        bool const is_adjacent = first == 0 && second == ring.size() - 1;
        bool const is_found =
            !is_adjacent && is_crossing_away_from_ends(get_ring_edge(ring, first), get_ring_edge(ring, second), floor);
        if (is_found)
        {
            // Node 6's size refusal (boundary decision 14) keeps a ring's indices within int.
            return loop_crossing{.first = first_edge_index{static_cast<int>(first)},
                                 .second = second_edge_index{static_cast<int>(second)}};
        }
    }
    return std::nullopt;
}

segment get_ring_edge(std::span<vector2 const> ring, std::size_t index)
{
    return segment{.start = segment_start{ring[index]}, .end = segment_end{ring[get_next_index(index, ring.size())]}};
}

segment_length get_edge_length(segment edge)
{
    return segment_length{compute_distance(edge.start.value, edge.end.value)};
}

bool is_crossing_away_from_ends(segment first, segment second, perceptual_floor_length floor)
{
    std::optional<segment_intersection> const hit = intersect_segments(first, second);
    return hit && !is_endpoint_touch(hit->first.value, get_edge_length(first), floor)
           && !is_endpoint_touch(hit->second.value, get_edge_length(second), floor);
}
}

#include "fp_guard_end.h"
