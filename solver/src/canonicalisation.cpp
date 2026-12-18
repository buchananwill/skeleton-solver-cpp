#include "fp_guard.h"

#include "canonicalisation.h"

#include "geometry_roles.h"
#include "number_semantics.h"
#include "planar_geometry.h"
#include "ring_index.h"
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
#include <span>
#include <utility>
#include <vector>

namespace skeleton_solver::detail
{
// The ring as it stands: each survivor beside the input index it came from, and each input vertex's pin.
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

inline constexpr std::size_t minimum_ring_size = 3;

[[nodiscard]] surviving_ring make_surviving_ring(std::span<vector2 const> ring,
                                                 std::span<input_vertex_index const> pins);
[[nodiscard]] double compute_deviation(std::span<vector2 const> ring, std::size_t index);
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
        auto const offset = static_cast<std::ptrdiff_t>(weakest->index);
        survivors.vertices.erase(survivors.vertices.begin() + offset);
        survivors.origins.erase(survivors.origins.begin() + offset);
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

// deviationAt: from the chord's line, not its segment.
double compute_deviation(std::span<vector2 const> ring, std::size_t index)
{
    segment const chord{.start = segment_start{ring[get_previous_index(index, ring.size())]},
                        .end = segment_end{ring[get_next_index(index, ring.size())]}};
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
    std::vector<std::optional<canonical_vertex_index>> remap(survivors.is_pinned.size());
    for (std::size_t at = 0; at < survivors.origins.size(); ++at)
    {
        remap[survivors.origins[at]] = canonical_vertex_index{static_cast<int>(at)};
    }
    return remap;
}

int count_pinned_under_floor(surviving_ring const& survivors, noise_floor_length floor)
{
    int count = 0;
    for (std::size_t at = 0; at < survivors.vertices.size(); ++at)
    {
        bool const is_kept_by_its_pin =
            survivors.is_pinned[survivors.origins[at]] && compute_deviation(survivors.vertices, at) < floor.value;
        if (is_kept_by_its_pin)
        {
            ++count;
        }
    }
    return count;
}
}

#include "fp_guard_end.h"
