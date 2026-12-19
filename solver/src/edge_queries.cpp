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
edge_id to_edge_id(exterior_id wall)
{
    return edge_id{wall.value};
}

interior_edge const& get_interior_edge(graph const& solved, edge_id id)
{
    return solved.interior_edges[static_cast<std::size_t>(id.value - solved.num_exterior_nodes)];
}

exterior_id get_clockwise_parent(graph const& solved, edge_id bisector)
{
    return exterior_id{get_interior_edge(solved, bisector).clockwise_parent.value.value};
}

exterior_id get_widdershins_parent(graph const& solved, edge_id bisector)
{
    return exterior_id{get_interior_edge(solved, bisector).widdershins_parent.value.value};
}

double get_weight(graph const& solved, exterior_id wall)
{
    return solved.exterior_weights[static_cast<std::size_t>(wall.value)];
}

vector2 get_source_position(graph const& solved, edge_id id)
{
    node_id const source = solved.edges[static_cast<std::size_t>(id.value)].source;
    return solved.nodes[static_cast<std::size_t>(source.value)].position;
}

ray make_edge_ray(graph const& solved, edge_id id)
{
    return ray{.source = ray_source{get_source_position(solved, id)},
               .basis = ray_basis{solved.edges[static_cast<std::size_t>(id.value)].basis}};
}

edge_rank get_edge_rank(graph const& solved, edge_id id)
{
    if (id.value < solved.num_exterior_nodes)
    {
        return edge_rank::exterior;
    }
    node_id const source = solved.edges[static_cast<std::size_t>(id.value)].source;
    return source.value < solved.num_exterior_nodes ? edge_rank::primary : edge_rank::secondary;
}

bool is_reflex(graph const& solved, edge_id bisector)
{
    exterior_id const parent = get_clockwise_parent(solved, bisector);
    vector2 const parent_basis = solved.edges[static_cast<std::size_t>(parent.value)].basis;
    vector2 const own_basis = solved.edges[static_cast<std::size_t>(bisector.value)].basis;
    return dot(parent_basis, own_basis) < 0;
}

bool is_accepted(solver_state const& state, edge_id id)
{
    auto const index = static_cast<std::size_t>(id.value);
    return index < state.accepted.size() && state.accepted[index];
}

bool is_live_bisector(solver_state const& state, edge_id id)
{
    bool const is_interior = id.value >= state.graph.num_exterior_nodes;
    bool const is_born = static_cast<std::size_t>(id.value) < state.graph.edges.size();
    return is_interior && is_born && !is_accepted(state, id);
}
}

#include "fp_guard_end.h"
