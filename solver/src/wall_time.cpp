#include "fp_guard.h"

#include "wall_time.h"

#include "edge_queries.h"
#include "geometry_roles.h"
#include "planar_geometry.h"
#include "segment.h"
#include "skeleton_solver/element_ids.h"
#include "skeleton_solver/graph.h"
#include "skeleton_solver/vector2.h"
#include "vector_math.h"

#include <cstddef>
#include <optional>
#include <span>

namespace skeleton_solver::detail
{
[[nodiscard]] bool is_interior_edge(graph const& solved, edge_id id);
[[nodiscard]] std::optional<exterior_id> find_first_parent(graph const& solved, std::span<edge_id const> ids);

segment make_wall_segment(graph const& solved, exterior_id wall)
{
    edge const& leaving = solved.edges[static_cast<std::size_t>(wall.value)];
    node_id const target = leaving.target.value_or(leaving.source);
    return segment{.start = segment_start{solved.nodes[static_cast<std::size_t>(leaving.source.value)].position},
                   .end = segment_end{solved.nodes[static_cast<std::size_t>(target.value)].position}};
}

double distance_to_wall_line(graph const& solved, exterior_id wall, vector2 point)
{
    return compute_distance_to_supporting_line(point, make_wall_segment(solved, wall));
}

double inward_distance_from_wall(graph const& solved, exterior_id wall, vector2 point)
{
    vector2 const normal = rotate_clockwise_90(solved.edges[static_cast<std::size_t>(wall.value)].basis);
    return dot(normal, subtract(point, get_source_position(solved, to_edge_id(wall))));
}

std::optional<exterior_id> find_dating_wall(graph const& solved, node_id dated)
{
    node const& incident = solved.nodes[static_cast<std::size_t>(dated.value)];
    std::optional<exterior_id> const from_in_edges = find_first_parent(solved, incident.in_edges.value);
    if (from_in_edges)
    {
        return from_in_edges;
    }
    return find_first_parent(solved, incident.out_edges.value);
}

bool is_interior_edge(graph const& solved, edge_id id)
{
    auto const index = static_cast<std::size_t>(id.value - solved.num_exterior_nodes);
    return id.value >= solved.num_exterior_nodes && index < solved.interior_edges.size();
}

std::optional<exterior_id> find_first_parent(graph const& solved, std::span<edge_id const> ids)
{
    for (edge_id const id : ids)
    {
        if (is_interior_edge(solved, id))
        {
            return get_clockwise_parent(solved, id);
        }
    }
    return std::nullopt;
}
}

#include "fp_guard_end.h"
