#include "fp_guard.h"

#include "node_times.h"

#include "edge_queries.h"
#include "fusion_probe_definition.h"
#include "geometry_fusion_probe.h"
#include "same_value_zero_key.h"
#include "skeleton_solver/element_ids.h"
#include "skeleton_solver/graph.h"
#include "skeleton_solver/node_offsets.h"
#include "stable_sort.h"
#include "tolerance_constants.h"
#include "wall_time.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <map>
#include <numeric>
#include <optional>
#include <span>
#include <vector>

namespace skeleton_solver::detail
{
SKELETON_SOLVER_DEFINE_FUSION_PROBE(node_times_avoids_fusion)

inline constexpr double simultaneity_relative_tolerance = arrival_moment_ulps * double_epsilon;

struct rederived_offset
{
    node_id node;
    double offset{};
};

// The nodes that re-derived one offset, as one key of upstream's Map.
struct equal_offset_group
{
    double offset{};
    std::vector<node_id> nodes;
};

// SimultaneousOffsetSet: `offsets` ascending and distinct, and `nodes` every node reading one of them.
struct simultaneous_offset_set
{
    std::vector<node_id> nodes;
    std::vector<double> offsets;
};

// A node without a dating wall is left out, and so has no time.
[[nodiscard]] std::vector<rederived_offset> rederive_interior_offsets(graph const& solved);
[[nodiscard]] double find_largest_rederived_offset(std::span<rederived_offset const> offsets);
[[nodiscard]] double raise_largest_offset(double largest, double offset);
// A Map stores a -0 key as +0.
[[nodiscard]] double make_offset_key_value(double offset);
[[nodiscard]] std::vector<equal_offset_group> group_equal_offsets(std::span<rederived_offset const> offsets);
// Connected components under "within `tolerance` of the set's last offset", over the groups in ascending order.
[[nodiscard]] std::vector<simultaneous_offset_set>
find_simultaneous_offset_sets(std::span<rederived_offset const> offsets, double tolerance);
// Upstream's sort comparator `(a, b) => a - b`: `first` goes before `second` only where their difference is negative.
[[nodiscard]] bool is_before_by_difference(double first, double second);
// The member nearest the mean, a later member winning only by a strictly smaller distance; `offsets` is never empty.
[[nodiscard]] double find_representative_offset(std::span<double const> offsets);

node_offsets find_node_offsets(graph const& solved)
{
    node_offsets offsets(solved.nodes.size());
    std::ranges::fill(std::span{offsets}.first(static_cast<std::size_t>(solved.num_exterior_nodes)), offset_time{0.0});
    std::vector<rederived_offset> const interior = rederive_interior_offsets(solved);
    double const largest = find_largest_rederived_offset(interior);
    for (simultaneous_offset_set const& set :
         find_simultaneous_offset_sets(interior, largest * simultaneity_relative_tolerance))
    {
        offset_time const representative{find_representative_offset(set.offsets)};
        for (node_id const member : set.nodes)
        {
            offsets[static_cast<std::size_t>(member.value)] = representative;
        }
    }
    return offsets;
}

offset_time find_largest_offset(node_offsets const& offsets)
{
    double largest = 0;
    for (std::optional<offset_time> const& offset : offsets)
    {
        if (offset)
        {
            largest = raise_largest_offset(largest, offset->value);
        }
    }
    return offset_time{largest};
}

std::vector<rederived_offset> rederive_interior_offsets(graph const& solved)
{
    std::vector<rederived_offset> offsets;
    for (auto at = static_cast<std::size_t>(solved.num_exterior_nodes); at < solved.nodes.size(); ++at)
    {
        node_id const dated{static_cast<int>(at)};
        std::optional<exterior_id> const wall = find_dating_wall(solved, dated);
        if (!wall)
        {
            continue;
        }
        double const distance = distance_to_wall_line(solved, *wall, get_node(solved, dated).position);
        offsets.push_back({.node = dated, .offset = distance / get_weight(solved, *wall)});
    }
    return offsets;
}

double find_largest_rederived_offset(std::span<rederived_offset const> offsets)
{
    double largest = 0;
    for (rederived_offset const& entry : offsets)
    {
        largest = raise_largest_offset(largest, entry.offset);
    }
    return largest;
}

double raise_largest_offset(double largest, double offset)
{
    return offset > largest ? offset : largest;
}

double make_offset_key_value(double offset)
{
    return offset == 0 ? 0.0 : offset;
}

std::vector<equal_offset_group> group_equal_offsets(std::span<rederived_offset const> offsets)
{
    std::vector<equal_offset_group> groups;
    std::map<std::uint64_t, std::size_t> group_by_key;
    for (rederived_offset const& entry : offsets)
    {
        auto const [found, is_new] = group_by_key.try_emplace(make_same_value_zero_key(entry.offset), groups.size());
        if (is_new)
        {
            groups.push_back({.offset = make_offset_key_value(entry.offset), .nodes = {entry.node}});
            continue;
        }
        groups[found->second].nodes.push_back(entry.node);
    }
    return groups;
}

std::vector<simultaneous_offset_set> find_simultaneous_offset_sets(std::span<rederived_offset const> offsets,
                                                                   double tolerance)
{
    std::vector<equal_offset_group> const groups = group_equal_offsets(offsets);
    std::vector<std::size_t> const ascending =
        sort_indices_stably(groups.size(), [&groups](std::size_t first, std::size_t second) {
            return is_before_by_difference(groups[first].offset, groups[second].offset);
        });
    std::vector<simultaneous_offset_set> sets;
    for (std::size_t const index : ascending)
    {
        equal_offset_group const& group = groups[index];
        bool const opens_set = sets.empty() || group.offset - sets.back().offsets.back() > tolerance;
        if (opens_set)
        {
            sets.push_back({.nodes = group.nodes, .offsets = {group.offset}});
            continue;
        }
        sets.back().nodes.insert(sets.back().nodes.end(), group.nodes.begin(), group.nodes.end());
        sets.back().offsets.push_back(group.offset);
    }
    return sets;
}

bool is_before_by_difference(double first, double second)
{
    return (first - second) < 0;
}

double find_representative_offset(std::span<double const> offsets)
{
    double const mean = std::accumulate(offsets.begin(), offsets.end(), 0.0) / static_cast<double>(offsets.size());
    double best = offsets.front();
    double best_distance = std::fabs(best - mean);
    for (double const offset : offsets.subspan(1))
    {
        double const distance = std::fabs(offset - mean);
        if (distance < best_distance)
        {
            best = offset;
            best_distance = distance;
        }
    }
    return best;
}
}

#include "fp_guard_end.h"
