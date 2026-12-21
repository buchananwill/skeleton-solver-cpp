#include "fp_guard.h"

#include "edge_queries.h"

#include "geometry_roles.h"
#include "ray.h"
#include "skeleton_solver/element_ids.h"
#include "skeleton_solver/graph.h"
#include "skeleton_solver/vector2.h"
#include "solver_state.h"
#include "vector_math.h"

#include <cstddef>

namespace skeleton_solver::detail
{
[[nodiscard]] std::size_t to_interior_slot(graph const& solved, edge_id id);

edge_id to_edge_id(exterior_id wall)
{
    return edge_id{wall.value};
}

exterior_id to_exterior_id(edge_id id)
{
    return exterior_id{id.value};
}

node_id to_node_id(exterior_id wall)
{
    return node_id{wall.value};
}

std::size_t to_slot(edge_id id)
{
    return static_cast<std::size_t>(id.value);
}

edge const& get_edge(graph const& solved, edge_id id)
{
    return solved.edges[to_slot(id)];
}

edge& get_edge(graph& solved, edge_id id)
{
    return solved.edges[to_slot(id)];
}

node const& get_node(graph const& solved, node_id id)
{
    return solved.nodes[static_cast<std::size_t>(id.value)];
}

node& get_node(graph& solved, node_id id)
{
    return solved.nodes[static_cast<std::size_t>(id.value)];
}

interior_edge const& get_interior_edge(graph const& solved, edge_id id)
{
    return solved.interior_edges[to_interior_slot(solved, id)];
}

interior_edge& get_interior_edge(graph& solved, edge_id id)
{
    return solved.interior_edges[to_interior_slot(solved, id)];
}

exterior_id get_clockwise_parent(graph const& solved, edge_id bisector)
{
    return to_exterior_id(get_interior_edge(solved, bisector).clockwise_parent.value);
}

exterior_id get_widdershins_parent(graph const& solved, edge_id bisector)
{
    return to_exterior_id(get_interior_edge(solved, bisector).widdershins_parent.value);
}

double get_weight(graph const& solved, exterior_id wall)
{
    return solved.exterior_weights[static_cast<std::size_t>(wall.value)];
}

wall_basis get_wall_basis(graph const& solved, exterior_id wall)
{
    return wall_basis{get_edge(solved, to_edge_id(wall)).basis};
}

vector2 get_source_position(graph const& solved, edge_id id)
{
    return get_node(solved, get_edge(solved, id).source).position;
}

ray make_edge_ray(graph const& solved, edge_id id)
{
    return ray{.source = ray_source{get_source_position(solved, id)}, .basis = ray_basis{get_edge(solved, id).basis}};
}

bool is_interior_edge(graph const& solved, edge_id id)
{
    bool const is_past_walls = id.value >= solved.num_exterior_nodes;
    return is_past_walls && to_interior_slot(solved, id) < solved.interior_edges.size();
}

edge_rank get_edge_rank(graph const& solved, edge_id id)
{
    if (id.value < solved.num_exterior_nodes)
    {
        return edge_rank::exterior;
    }
    node_id const source = get_edge(solved, id).source;
    return source.value < solved.num_exterior_nodes ? edge_rank::primary : edge_rank::secondary;
}

bool is_reflex(solver_state const& state, edge_id bisector)
{
    graph const& solved = state.graph;
    exterior_id const clockwise_wall = get_clockwise_parent(solved, bisector);
    exterior_id const widdershins_wall = get_widdershins_parent(solved, bisector);
    vector2 const clockwise_direction = get_wall_basis(solved, clockwise_wall).value;
    vector2 const widdershins_direction = get_wall_basis(solved, widdershins_wall).value;
    // Between walls of unequal weight the bisector leans with the speeds, so the walls' own turn answers.
    bool const is_turn_decisive =
        get_weight(solved, clockwise_wall) != get_weight(solved, widdershins_wall)
        && !is_sine_below(widdershins_direction, clockwise_direction, state.tolerances.resolution);
    return is_turn_decisive ? cross(widdershins_direction, clockwise_direction) > 0
                            : dot(clockwise_direction, get_edge(solved, bisector).basis) < 0;
}

// An id that is not born yet is not accepted, so a read past `accepted` is false.
bool is_accepted(solver_state const& state, edge_id id)
{
    std::size_t const slot = to_slot(id);
    return slot < state.accepted.size() && state.accepted[slot];
}

bool is_live_bisector(solver_state const& state, edge_id id)
{
    return is_interior_edge(state.graph, id) && !is_accepted(state, id);
}

std::size_t to_interior_slot(graph const& solved, edge_id id)
{
    return static_cast<std::size_t>(id.value - solved.num_exterior_nodes);
}
}

#include "fp_guard_end.h"
