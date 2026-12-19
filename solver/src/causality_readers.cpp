#include "fp_guard.h"

#include "causality_readers.h"

#include "arrival.h"
#include "edge_queries.h"
#include "geometry_roles.h"
#include "number_semantics.h"
#include "planar_geometry.h"
#include "segment.h"
#include "skeleton_solver/element_ids.h"
#include "skeleton_solver/graph.h"
#include "skeleton_solver/vector2.h"
#include "vector_math.h"
#include "wall_time.h"

#include <algorithm>
#include <cstddef>
#include <optional>
#include <span>
#include <vector>

namespace skeleton_solver::detail
{
double read_weight_or_unit(graph const& solved, exterior_id wall)
{
    if (static_cast<std::size_t>(wall.value) < solved.exterior_weights.size())
    {
        return get_weight(solved, wall);
    }
    return 1;
}

std::optional<arrival> derive_arrival(graph const& solved, node_id at)
{
    if (at.value < solved.num_exterior_nodes)
    {
        exterior_id const leaving{at.value};
        return arrival{.distance = arrival_distance{0}, .weight = edge_weight{read_weight_or_unit(solved, leaving)}};
    }
    std::optional<exterior_id> const wall = find_dating_wall(solved, at);
    if (!wall)
    {
        return std::nullopt;
    }
    double const distance = distance_to_wall_line(solved, *wall, get_node(solved, at).position);
    return arrival{.distance = arrival_distance{distance}, .weight = edge_weight{read_weight_or_unit(solved, *wall)}};
}

std::vector<std::optional<arrival>> derive_arrivals(graph const& solved)
{
    std::vector<std::optional<arrival>> arrivals;
    arrivals.reserve(solved.nodes.size());
    for (std::size_t at = 0; at < solved.nodes.size(); ++at)
    {
        arrivals.push_back(derive_arrival(solved, node_id{static_cast<int>(at)}));
    }
    return arrivals;
}

std::optional<arrival> find_arrival(std::span<std::optional<arrival> const> arrivals, node_id found)
{
    auto const index = static_cast<std::size_t>(found.value);
    if (index < arrivals.size())
    {
        return arrivals[index];
    }
    return std::nullopt;
}

std::optional<edge_travel> find_travel(graph const& solved, edge_id id)
{
    auto const index = static_cast<std::size_t>(id.value);
    bool const has_target = index < solved.edges.size() && solved.edges[index].target.has_value();
    if (!has_target)
    {
        return std::nullopt;
    }
    edge const& found = solved.edges[index];
    return edge_travel{.source = found.source, .target = *found.target, .basis = found.basis};
}

std::optional<vector2> find_displacement(graph const& solved, edge_travel travel)
{
    auto const from = static_cast<std::size_t>(travel.source.value);
    auto const to = static_cast<std::size_t>(travel.target.value);
    bool const is_end_absent = from >= solved.nodes.size() || to >= solved.nodes.size();
    if (is_end_absent)
    {
        return std::nullopt;
    }
    return subtract(get_node(solved, travel.target).position, get_node(solved, travel.source).position);
}

std::optional<vector2> find_basis(graph const& solved, edge_id id)
{
    auto const index = static_cast<std::size_t>(id.value);
    if (index < solved.edges.size())
    {
        return get_edge(solved, id).basis;
    }
    return std::nullopt;
}

std::vector<segment> make_wall_segments(graph const& solved)
{
    auto const exterior_count = static_cast<std::size_t>(solved.num_exterior_nodes);
    std::size_t const count = (std::min)(solved.edges.size(), exterior_count);
    std::vector<segment> walls;
    walls.reserve(count);
    for (std::size_t wall = 0; wall < count; ++wall)
    {
        walls.push_back(make_wall_segment(solved, exterior_id{static_cast<int>(wall)}));
    }
    return walls;
}

double find_slowest_weight(graph const& solved)
{
    std::vector<double> weights;
    for (int wall = 0; wall < solved.num_exterior_nodes; ++wall)
    {
        weights.push_back(read_weight_or_unit(solved, exterior_id{wall}));
    }
    return minimum_of(weights);
}

double find_nearest_wall_distance(std::span<segment const> walls, vector2 position)
{
    std::vector<double> distances;
    distances.reserve(walls.size());
    for (segment const& wall : walls)
    {
        distances.push_back(compute_distance_to_segment(position, wall));
    }
    return minimum_of(distances);
}
}

#include "fp_guard_end.h"
