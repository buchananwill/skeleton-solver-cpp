#include "fp_guard.h"

#include "loop_crossing.h"

#include "fusion_probe.h"
#include "fusion_probe_definition.h"
#include "geometry_roles.h"
#include "hypotenuse.h"
#include "number_semantics.h"
#include "planar_geometry.h"
#include "segment.h"
#include "skeleton_solver/floor_lengths.h"
#include "skeleton_solver/vector2.h"

#include <cstddef>
#include <optional>
#include <span>

namespace skeleton_solver::detail
{
// The first crossing of the edge at `first` with a later one.
[[nodiscard]] std::optional<loop_crossing> find_crossing_from(std::span<vector2 const> ring, std::size_t first,
                                                              perceptual_floor_length floor);
[[nodiscard]] segment get_ring_edge(std::span<vector2 const> ring, std::size_t index);
[[nodiscard]] segment_length get_edge_length(segment const& edge);
// Whether the two edges cross elsewhere than at a shared end.
[[nodiscard]] bool is_true_crossing(segment const& first, segment const& second, perceptual_floor_length floor);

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
        std::optional<loop_crossing> const found = find_crossing_from(ring, first, floor);
        if (found)
        {
            return found;
        }
    }
    return std::nullopt;
}

std::optional<loop_crossing> find_crossing_from(std::span<vector2 const> ring, std::size_t first,
                                                perceptual_floor_length floor)
{
    for (std::size_t second = first + 2; second < ring.size(); ++second)
    {
        // The closing edge is the first edge's neighbour.
        bool const is_adjacent = first == 0 && second == ring.size() - 1;
        if (!is_adjacent && is_true_crossing(get_ring_edge(ring, first), get_ring_edge(ring, second), floor))
        {
            return loop_crossing{.first = first_edge_index{static_cast<int>(first)},
                                 .second = second_edge_index{static_cast<int>(second)}};
        }
    }
    return std::nullopt;
}

segment get_ring_edge(std::span<vector2 const> ring, std::size_t index)
{
    return segment{.start = segment_start{ring[index]}, .end = segment_end{ring[(index + 1) % ring.size()]}};
}

segment_length get_edge_length(segment const& edge)
{
    return segment_length{hypotenuse(edge.end.value.x - edge.start.value.x, edge.end.value.y - edge.start.value.y)};
}

bool is_true_crossing(segment const& first, segment const& second, perceptual_floor_length floor)
{
    std::optional<segment_intersection> const hit = intersect_segments(first, second);
    return hit && !is_endpoint_touch(hit->first.value, get_edge_length(first), floor)
           && !is_endpoint_touch(hit->second.value, get_edge_length(second), floor);
}
}

#include "fp_guard_end.h"
