#include "fp_guard.h"

#include "event_precedence.h"

#include "collision_event.h"
#include "edge_queries.h"
#include "fusion_probe.h"
#include "fusion_probe_definition.h"
#include "hypotenuse.h"
#include "ray.h"
#include "skeleton_solver/element_ids.h"
#include "skeleton_solver/floor_lengths.h"
#include "skeleton_solver/graph.h"
#include "skeleton_solver/vector2.h"
#include "solver_state.h"
#include "vector_math.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <optional>
#include <span>
#include <vector>

namespace skeleton_solver::detail
{
[[nodiscard]] double find_distance_along_ray(graph const& solved, vector2 point, edge_id bisector); // distanceAlongRay
[[nodiscard]] std::optional<double> find_distance_on(std::span<bisector_distance const> read, edge_id bisector);
[[nodiscard]] std::vector<bisector_distance> read_bisector_distances(solver_state const& state,
                                                                     collision_event event); // bisectorsMeeting
[[nodiscard]] bool must_precede(std::span<bisector_distance const> first, std::span<bisector_distance const> second,
                                perceptual_floor_length floor); // nearerAlongSharedBisector's relation
[[nodiscard]] std::vector<std::size_t> find_blocked(std::span<std::size_t const> group,
                                                    std::span<std::vector<bisector_distance> const> distances,
                                                    std::size_t first_in_group, perceptual_floor_length floor);
[[nodiscard]] std::vector<std::vector<std::size_t>>
find_blocks(std::span<std::size_t const> group, std::span<std::vector<bisector_distance> const> distances,
            perceptual_floor_length floor);
[[nodiscard]] std::size_t find_next_unblocked(std::span<int const> blocker_counts, std::vector<bool> const& placed);

SKELETON_SOLVER_DEFINE_FUSION_PROBE(event_precedence_avoids_fusion)

std::vector<std::vector<bisector_distance>> read_distance_table(solver_state const& state,
                                                                std::span<collision_event const> events)
{
    std::vector<std::vector<bisector_distance>> distances;
    for (collision_event const& event : events)
    {
        distances.push_back(read_bisector_distances(state, event));
    }
    return distances;
}

std::vector<std::size_t> order_by_precedence_in_group(std::span<std::size_t const> group,
                                                      std::span<std::vector<bisector_distance> const> distances,
                                                      perceptual_floor_length floor)
{
    std::vector<std::vector<std::size_t>> const blocks = find_blocks(group, distances, floor);
    std::vector<int> blocker_counts(group.size(), 0);
    for (std::vector<std::size_t> const& blocked : blocks)
    {
        for (std::size_t const blocked_in_group : blocked)
        {
            ++blocker_counts[blocked_in_group];
        }
    }
    std::vector<bool> placed(group.size(), false);
    std::vector<std::size_t> ordered;
    while (ordered.size() < group.size())
    {
        std::size_t const next_in_group = find_next_unblocked(blocker_counts, placed);
        placed[next_in_group] = true;
        ordered.push_back(group[next_in_group]);
        for (std::size_t const blocked_in_group : blocks[next_in_group])
        {
            --blocker_counts[blocked_in_group];
        }
    }
    return ordered;
}

double find_distance_along_ray(graph const& solved, vector2 point, edge_id bisector)
{
    ray const along = make_edge_ray(solved, bisector);
    vector2 const basis = along.basis.value;
    return dot(basis, subtract(point, along.source.value)) / compute_hypotenuse_slow(basis.x, basis.y);
}

std::optional<double> find_distance_on(std::span<bisector_distance const> read, edge_id bisector)
{
    auto const held = std::ranges::find(read, bisector, &bisector_distance::bisector);
    if (held == read.end())
    {
        return std::nullopt;
    }
    return held->distance;
}

std::vector<bisector_distance> read_bisector_distances(solver_state const& state, collision_event event)
{
    std::array<edge_id, 2> const meeting{event.edges.instigator.value, event.edges.target.value};
    std::vector<bisector_distance> read;
    for (edge_id const edge : meeting)
    {
        bool const is_unread_bisector =
            get_edge_rank(state.graph, edge) != edge_rank::exterior && !find_distance_on(read, edge).has_value();
        if (is_unread_bisector)
        {
            read.push_back(bisector_distance{.bisector = edge,
                                             .distance = find_distance_along_ray(state.graph, event.position, edge)});
        }
    }
    return read;
}

bool must_precede(std::span<bisector_distance const> first, std::span<bisector_distance const> second,
                  perceptual_floor_length floor)
{
    for (bisector_distance const& held : first)
    {
        std::optional<double> const other = find_distance_on(second, held.bisector);
        bool const is_nearer_on_shared = other.has_value() && *other - held.distance > floor.value;
        if (is_nearer_on_shared)
        {
            return true;
        }
    }
    return false;
}

std::vector<std::size_t> find_blocked(std::span<std::size_t const> group,
                                      std::span<std::vector<bisector_distance> const> distances,
                                      std::size_t first_in_group, perceptual_floor_length floor)
{
    std::vector<std::size_t> blocked;
    for (std::size_t second_in_group = 0; second_in_group < group.size(); ++second_in_group)
    {
        bool const is_blocked =
            first_in_group != second_in_group
            && must_precede(distances[group[first_in_group]], distances[group[second_in_group]], floor);
        if (is_blocked)
        {
            blocked.push_back(second_in_group);
        }
    }
    return blocked;
}

std::vector<std::vector<std::size_t>> find_blocks(std::span<std::size_t const> group,
                                                  std::span<std::vector<bisector_distance> const> distances,
                                                  perceptual_floor_length floor)
{
    std::vector<std::vector<std::size_t>> blocks;
    for (std::size_t first_in_group = 0; first_in_group < group.size(); ++first_in_group)
    {
        blocks.push_back(find_blocked(group, distances, first_in_group, floor));
    }
    return blocks;
}

std::size_t find_next_unblocked(std::span<int const> blocker_counts, std::vector<bool> const& placed)
{
    for (std::size_t index = 0; index < placed.size(); ++index)
    {
        bool const is_free = !placed[index] && blocker_counts[index] == 0;
        if (is_free)
        {
            return index;
        }
    }
    return static_cast<std::size_t>(std::ranges::find(placed, false) - placed.begin());
}
}

#include "fp_guard_end.h"
