#include "fp_guard.h"

#include "tile_union.h"

#include "bit_classification.h"
#include "direction_angle.h"
#include "face_clipping.h"
#include "fusion_probe_definition.h"
#include "geometry_fusion_probe.h"
#include "skeleton_solver/vector2.h"
#include "tolerance_constants.h"
#include "vector_math.h"

#include <bit>
#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <span>
#include <utility>
#include <vector>

namespace skeleton_solver::detail
{
SKELETON_SOLVER_DEFINE_FUSION_PROBE(tile_union_avoids_fusion)

// positionKey's text as bits: each coordinate with -0 as +0 and every NaN as one.
using position_key = std::pair<std::uint64_t, std::uint64_t>;
using segment_ends = std::pair<std::size_t, std::size_t>; // (from, to) position numbers

// Upstream's `points`, each position numbered by its key's first insertion.
struct position_table
{
    std::vector<vector2> points; // by position number, each the last point written under its key
    std::map<position_key, std::size_t> numbers;
};

struct counted_segment
{
    segment_ends ends;
    int count{};
};

// Upstream's `remaining`, each segment numbered by its first insertion and kept there when counted down to zero.
struct segment_table
{
    std::vector<counted_segment> segments;
    std::map<segment_ends, std::size_t> numbers;
};

[[nodiscard]] std::uint64_t make_coordinate_key(double coordinate);
[[nodiscard]] position_key make_position_key(vector2 point);
[[nodiscard]] std::size_t write_position(position_table& positions, position_key key, vector2 point);
void count_segment(segment_table& counted, segment_ends ends);
void count_tile(std::span<vector2 const> tile, position_table& positions, segment_table& counted);
// Upstream's `outgoing`: each position's targets, and the positions that have any in the order they gained their first.
[[nodiscard]] std::vector<std::vector<std::size_t>> list_targets(segment_table const& counted,
                                                                 std::size_t position_count);
[[nodiscard]] std::vector<std::size_t> list_sources(segment_table const& counted, std::size_t position_count);
[[nodiscard]] std::vector<std::vector<vector2>> stitch_contours(std::span<vector2 const> points,
                                                                std::vector<std::vector<std::size_t>> targets,
                                                                std::span<std::size_t const> sources);
// Keeps a closed walk with three or more vertices once repeats are dropped.
void keep_closed_walk(std::optional<std::vector<vector2>> const& walked, std::vector<std::vector<vector2>>& contours);
[[nodiscard]] std::optional<std::vector<vector2>>
walk_contour(std::span<vector2 const> points, std::vector<std::vector<std::size_t>>& targets, std::size_t seed);
[[nodiscard]] std::size_t take_target(std::vector<std::size_t>& targets, std::size_t index);
[[nodiscard]] std::size_t find_sharpest_clockwise_turn(std::span<vector2 const> points, segment_ends arrival,
                                                       std::span<std::size_t const> targets);
[[nodiscard]] double wrap_turn_delta(double delta);

std::vector<std::vector<vector2>> unite_tiles(std::span<std::vector<vector2> const> tiles)
{
    position_table positions;
    segment_table counted;
    for (auto const& tile : tiles)
    {
        count_tile(tile, positions, counted);
    }
    std::size_t const position_count = positions.points.size();
    return stitch_contours(positions.points, list_targets(counted, position_count),
                           list_sources(counted, position_count));
}

std::uint64_t make_coordinate_key(double coordinate)
{
    if (has_nan_bits(coordinate))
    {
        return std::bit_cast<std::uint64_t>(quiet_nan);
    }
    return coordinate == 0 ? std::uint64_t{0} : std::bit_cast<std::uint64_t>(coordinate);
}

position_key make_position_key(vector2 point)
{
    return {make_coordinate_key(point.x), make_coordinate_key(point.y)};
}

std::size_t write_position(position_table& positions, position_key key, vector2 point)
{
    auto const [found, is_new] = positions.numbers.emplace(key, positions.points.size());
    if (is_new)
    {
        positions.points.push_back(point);
    }
    else
    {
        positions.points[found->second] = point;
    }
    return found->second;
}

void count_segment(segment_table& counted, segment_ends ends)
{
    auto const reversed = counted.numbers.find({ends.second, ends.first});
    bool const cancels_reversed = reversed != counted.numbers.end() && counted.segments[reversed->second].count > 0;
    if (cancels_reversed)
    {
        --counted.segments[reversed->second].count;
        return;
    }
    auto const [forward, is_new] = counted.numbers.emplace(ends, counted.segments.size());
    if (is_new)
    {
        counted.segments.push_back({.ends = ends, .count = 0});
    }
    ++counted.segments[forward->second].count;
}

void count_tile(std::span<vector2 const> tile, position_table& positions, segment_table& counted)
{
    for (std::size_t index = 0; index < tile.size(); ++index)
    {
        vector2 const from = tile[index];
        vector2 const to = tile[(index + 1) % tile.size()];
        position_key const from_key = make_position_key(from);
        position_key const to_key = make_position_key(to);
        if (from_key == to_key)
        {
            continue;
        }
        std::size_t const from_number = write_position(positions, from_key, from);
        std::size_t const to_number = write_position(positions, to_key, to);
        count_segment(counted, {from_number, to_number});
    }
}

std::vector<std::vector<std::size_t>> list_targets(segment_table const& counted, std::size_t position_count)
{
    std::vector<std::vector<std::size_t>> targets(position_count);
    for (auto const& segment : counted.segments)
    {
        if (segment.count > 0)
        {
            std::vector<std::size_t>& leaving = targets[segment.ends.first];
            leaving.insert(leaving.end(), static_cast<std::size_t>(segment.count), segment.ends.second);
        }
    }
    return targets;
}

std::vector<std::size_t> list_sources(segment_table const& counted, std::size_t position_count)
{
    std::vector<bool> is_listed(position_count, false);
    std::vector<std::size_t> sources;
    for (auto const& segment : counted.segments)
    {
        bool const is_new_source = segment.count > 0 && !is_listed[segment.ends.first];
        if (is_new_source)
        {
            is_listed[segment.ends.first] = true;
            sources.push_back(segment.ends.first);
        }
    }
    return sources;
}

std::vector<std::vector<vector2>> stitch_contours(std::span<vector2 const> points,
                                                  std::vector<std::vector<std::size_t>> targets,
                                                  std::span<std::size_t const> sources)
{
    std::vector<std::vector<vector2>> contours;
    for (std::size_t const seed : sources)
    {
        // Each walk takes one of the seed's targets, so this ends within their count.
        while (!targets[seed].empty())
        {
            keep_closed_walk(walk_contour(points, targets, seed), contours);
        }
    }
    return contours;
}

void keep_closed_walk(std::optional<std::vector<vector2>> const& walked, std::vector<std::vector<vector2>>& contours)
{
    if (!walked.has_value())
    {
        return;
    }
    std::vector<vector2> deduplicated = drop_repeated_vertices(*walked);
    if (deduplicated.size() >= 3)
    {
        contours.push_back(std::move(deduplicated));
    }
}

// Empty when the walk stops, or passes the points plus two, before it returns to the seed.
std::optional<std::vector<vector2>> walk_contour(std::span<vector2 const> points,
                                                 std::vector<std::vector<std::size_t>>& targets, std::size_t seed)
{
    std::size_t const limit = points.size() + 2;
    std::vector<vector2> contour{points[seed]};
    segment_ends arrival{seed, take_target(targets[seed], 0)};
    while (contour.size() <= limit)
    {
        if (arrival.second == seed)
        {
            return contour;
        }
        contour.push_back(points[arrival.second]);
        std::vector<std::size_t>& leaving = targets[arrival.second];
        if (leaving.empty())
        {
            return std::nullopt;
        }
        std::size_t const chosen = find_sharpest_clockwise_turn(points, arrival, leaving);
        arrival = {arrival.second, take_target(leaving, chosen)};
    }
    return std::nullopt;
}

std::size_t take_target(std::vector<std::size_t>& targets, std::size_t index)
{
    auto const taken = targets.begin() + static_cast<std::ptrdiff_t>(index);
    std::size_t const target = *taken;
    targets.erase(taken);
    return target;
}

// The first of the smallest deltas by strict <, so a NaN delta is never taken and a tie keeps the earlier target.
std::size_t find_sharpest_clockwise_turn(std::span<vector2 const> points, segment_ends arrival,
                                         std::span<std::size_t const> targets)
{
    vector2 const at = points[arrival.second];
    double const arrival_reversed = compute_direction_angle(subtract(points[arrival.first], at)).value;
    std::size_t best = 0;
    double best_delta = positive_infinity;
    for (std::size_t index = 0; index < targets.size(); ++index)
    {
        double const angle = compute_direction_angle(subtract(points[targets[index]], at)).value;
        double const delta = wrap_turn_delta(angle - arrival_reversed);
        if (delta < best_delta)
        {
            best_delta = delta;
            best = index;
        }
    }
    return best;
}

// Into (0, 2 pi]: both angles lie in [-pi, pi], so only a delta of -2 pi takes the raise twice, none takes the
// lowering, and a NaN takes neither.
double wrap_turn_delta(double delta)
{
    constexpr int most_raises = 2;
    constexpr int most_lowerings = 1;
    double const full_turn = pi * 2;
    double wrapped = delta;
    for (int raised = 0; raised < most_raises && wrapped <= 0; ++raised)
    {
        wrapped += full_turn;
    }
    for (int lowered = 0; lowered < most_lowerings && wrapped > full_turn; ++lowered)
    {
        wrapped -= full_turn;
    }
    return wrapped;
}
}

#include "fp_guard_end.h"
