#include "fp_guard.h"

#include "canonicalisation.h"

#include "geometry_roles.h"
#include "number_semantics.h"
#include "planar_geometry.h"
#include "ring.h"
#include "segment.h"
#include "skeleton_solver/canonical_polygon.h"
#include "skeleton_solver/floor_lengths.h"
#include "skeleton_solver/input_refusal.h"
#include "skeleton_solver/vector2.h"
#include "tolerance_constants.h"

#include <algorithm>
#include <cstddef>
#include <numeric>
#include <optional>
#include <ranges>
#include <span>
#include <utility>
#include <vector>

namespace skeleton_solver::detail
{
struct surviving_ring
{
    std::vector<vector2> vertices;
    std::vector<std::size_t> origins;
    std::vector<bool> is_pinned; // by input vertex
};

struct weakest_vertex
{
    std::size_t index{};
    double deviation{};
};

[[nodiscard]] surviving_ring make_surviving_ring(std::span<vector2 const> ring,
                                                 std::span<input_vertex_index const> pins);
[[nodiscard]] double compute_deviation(std::span<vector2 const> ring, std::size_t index);
void remove_survivor(surviving_ring& survivors, std::size_t index);
[[nodiscard]] std::optional<weakest_vertex> find_weakest_vertex(surviving_ring const& survivors);
[[nodiscard]] std::vector<std::optional<canonical_vertex_index>> make_index_remap(surviving_ring const& survivors);
[[nodiscard]] int count_pinned_under_floor(surviving_ring const& survivors, noise_floor_length floor);

canonical_polygon canonicalise_polygon(std::span<vector2 const> ring, noise_floor_length floor,
                                       std::span<input_vertex_index const> pins)
{
    surviving_ring survivors = make_surviving_ring(ring, pins);
    int removed = 0;
    double max_deviation = 0;
    // Each pass removes one vertex, so the ring's size bounds the loop.
    while (survivors.vertices.size() > minimum_ring_size)
    {
        std::optional<weakest_vertex> const weakest = find_weakest_vertex(survivors);
        bool const is_removable = weakest && weakest->deviation < floor.value;
        if (!is_removable)
        {
            break;
        }
        remove_survivor(survivors, weakest->index);
        ++removed;
        max_deviation = maximum(max_deviation, weakest->deviation);
    }
    std::vector<std::optional<canonical_vertex_index>> index_remap = make_index_remap(survivors);
    int const pinned = static_cast<int>(std::ranges::count(survivors.is_pinned, true));
    int const pinned_under_floor = count_pinned_under_floor(survivors, floor);
    return canonical_polygon{.vertices = std::move(survivors.vertices),
                             .removed = removed_vertex_count{removed},
                             .max_deviation = max_deviation,
                             .index_remap = std::move(index_remap),
                             .pinned = pinned_vertex_count{pinned},
                             .pinned_under_floor = pinned_under_floor_count{pinned_under_floor}};
}

surviving_ring make_surviving_ring(std::span<vector2 const> ring, std::span<input_vertex_index const> pins)
{
    std::vector<std::size_t> origins(ring.size());
    std::iota(origins.begin(), origins.end(), std::size_t{0});
    std::vector<bool> is_pinned(ring.size(), false);
    for (auto const& pin : pins)
    {
        is_pinned[static_cast<std::size_t>(pin.value)] = true;
    }
    return surviving_ring{
        .vertices = {ring.begin(), ring.end()}, .origins = std::move(origins), .is_pinned = std::move(is_pinned)};
}

void remove_survivor(surviving_ring& survivors, std::size_t index)
{
    auto const offset = static_cast<std::ptrdiff_t>(index);
    survivors.vertices.erase(survivors.vertices.begin() + offset);
    survivors.origins.erase(survivors.origins.begin() + offset);
}

// deviationAt: from the chord's line, not its segment.
double compute_deviation(std::span<vector2 const> ring, std::size_t index)
{
    ring_size const count{ring.size()};
    segment const chord{.start = segment_start{ring[get_previous_index(index, count)]},
                        .end = segment_end{ring[get_next_index(index, count)]}};
    return compute_distance_to_supporting_line(ring[index], chord);
}

// Strictly less, so the lowest index wins a tie and a NaN is never chosen.
std::optional<weakest_vertex> find_weakest_vertex(surviving_ring const& survivors)
{
    std::optional<weakest_vertex> weakest;
    double least = positive_infinity;
    for (std::size_t at = 0; at < survivors.vertices.size(); ++at)
    {
        if (survivors.is_pinned[survivors.origins[at]])
        {
            continue;
        }
        double const deviation = compute_deviation(survivors.vertices, at);
        if (deviation < least)
        {
            least = deviation;
            weakest = weakest_vertex{.index = at, .deviation = deviation};
        }
    }
    return weakest;
}

std::vector<std::optional<canonical_vertex_index>> make_index_remap(surviving_ring const& survivors)
{
    std::size_t const input_count = survivors.is_pinned.size();
    std::vector<std::optional<canonical_vertex_index>> remap(input_count);
    for (std::size_t at = 0; at < survivors.origins.size(); ++at)
    {
        remap[survivors.origins[at]] = canonical_vertex_index{static_cast<int>(at)};
    }
    return remap;
}

int count_pinned_under_floor(surviving_ring const& survivors, noise_floor_length floor)
{
    auto const places = std::views::iota(std::size_t{0}, survivors.vertices.size());
    return static_cast<int>(std::ranges::count_if(places, [&survivors, floor](std::size_t at) {
        return survivors.is_pinned[survivors.origins[at]] && compute_deviation(survivors.vertices, at) < floor.value;
    }));
}
}

#include "fp_guard_end.h"
