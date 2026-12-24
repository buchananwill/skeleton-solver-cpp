#include "fp_guard.h"

#include "wall_time.h"

#include "edge_queries.h"
#include "geometry_roles.h"
#include "planar_geometry.h"
#include "segment.h"
#include "skeleton_solver/element_ids.h"
#include "skeleton_solver/graph.h"
#include "skeleton_solver/vector2.h"
#include "solver_state.h"
#include "vector_math.h"

#include <optional>
#include <span>

namespace skeleton_solver::detail
{
[[nodiscard]] std::optional<exterior_id> find_first_parent(graph const& solved, std::span<edge_id const> ids);

segment make_wall_segment(graph const& solved, exterior_id wall)
{
    edge const& leaving = get_edge(solved, to_edge_id(wall));
    node_id const target = leaving.target.value_or(leaving.source);
    return segment{.start = segment_start{get_node(solved, leaving.source).position},
                   .end = segment_end{get_node(solved, target).position}};
}

double distance_to_wall_line(graph const& solved, exterior_id wall, vector2 point)
{
    return compute_distance_to_supporting_line(point, make_wall_segment(solved, wall));
}

double inward_distance_from_wall(graph const& solved, exterior_id wall, vector2 point)
{
    edge_id const leaving = to_edge_id(wall);
    vector2 const normal = rotate_clockwise_90(get_edge(solved, leaving).basis);
    return dot(normal, subtract(point, get_source_position(solved, leaving)));
}

std::optional<exterior_id> find_dating_wall(graph const& solved, node_id dated)
{
    node const& incident = get_node(solved, dated);
    std::optional<exterior_id> const from_in_edges = find_first_parent(solved, incident.in_edges.value);
    if (from_in_edges)
    {
        return from_in_edges;
    }
    return find_first_parent(solved, incident.out_edges.value);
}

bool are_walls_antiparallel(solver_state const& state, clockwise_parent_id clockwise, widdershins_parent_id widdershins)
{
    vector2 const clockwise_direction = get_wall_basis(state.graph, to_exterior_id(clockwise.value)).value;
    vector2 const widdershins_direction = get_wall_basis(state.graph, to_exterior_id(widdershins.value)).value;
    return are_directions_same(clockwise_direction, negate(widdershins_direction), state.tolerances.resolution);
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
