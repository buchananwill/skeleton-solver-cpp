#pragma once

#include "arrival.h"
#include "segment.h"
#include "skeleton_solver/element_ids.h"
#include "skeleton_solver/vector2.h"

#include <optional>
#include <span>
#include <vector>

// causality-check.ts: what the four oracles read from a finished graph, each read absent where upstream's is.
namespace skeleton_solver
{
struct graph;

namespace detail
{
// An interior edge that has a target.
struct edge_travel
{
    node_id source;
    node_id target;
    vector2 basis;
};

// `exteriorWeights[wall] ?? 1`.
[[nodiscard]] double read_weight_or_unit(graph const& solved, exterior_id wall);
// deriveArrivals' entry for one node: absent for an interior node that no interior edge dates.
[[nodiscard]] std::optional<arrival> derive_arrival(graph const& solved, node_id at);
[[nodiscard]] std::vector<std::optional<arrival>> derive_arrivals(graph const& solved);
[[nodiscard]] std::optional<arrival> find_arrival(std::span<std::optional<arrival> const> arrivals, node_id found);
[[nodiscard]] std::optional<edge_travel> find_travel(graph const& solved, edge_id id);
[[nodiscard]] std::optional<vector2> find_displacement(graph const& solved, edge_travel travel);
[[nodiscard]] std::optional<vector2> find_basis(graph const& solved, edge_id id);
[[nodiscard]] std::vector<segment> make_wall_segments(graph const& solved);
[[nodiscard]] double find_slowest_weight(graph const& solved);
[[nodiscard]] double find_nearest_wall_distance(std::span<segment const> walls, vector2 position);
}
}
