#pragma once

#include "geometry_roles.h"
#include "skeleton_solver/element_ids.h"
#include "skeleton_solver/vector2.h"

#include <cstddef>

// solver-context.ts, the context's readers.
namespace skeleton_solver
{
struct edge;
struct graph;
struct interior_edge;
struct node;

namespace detail
{
struct ray;
struct solver_state;

enum class edge_rank { exterior, primary, secondary };

[[nodiscard]] edge_id to_edge_id(exterior_id wall);
[[nodiscard]] exterior_id to_exterior_id(edge_id id);
[[nodiscard]] node_id to_node_id(exterior_id wall); // exterior edge e leaves exterior node e
[[nodiscard]] std::size_t to_slot(edge_id id);      // the index of an id's slot in a vector kept by edge id
[[nodiscard]] edge const& get_edge(graph const& solved, edge_id id);
[[nodiscard]] edge& get_edge(graph& solved, edge_id id);
[[nodiscard]] node const& get_node(graph const& solved, node_id id);
[[nodiscard]] node& get_node(graph& solved, node_id id);
[[nodiscard]] interior_edge const& get_interior_edge(graph const& solved, edge_id id); // getInteriorWithId
[[nodiscard]] interior_edge& get_interior_edge(graph& solved, edge_id id);
[[nodiscard]] exterior_id get_clockwise_parent(graph const& solved, edge_id bisector);
[[nodiscard]] exterior_id get_widdershins_parent(graph const& solved, edge_id bisector);
[[nodiscard]] double get_weight(graph const& solved, exterior_id wall); // weightOf
[[nodiscard]] wall_basis get_wall_basis(graph const& solved, exterior_id wall);
[[nodiscard]] vector2 get_source_position(graph const& solved, edge_id id); // sourcePosition
[[nodiscard]] ray make_edge_ray(graph const& solved, edge_id id);           // projectRay, projectRayInterior
[[nodiscard]] bool is_interior_edge(graph const& solved, edge_id id);       // an id that holds an interior edge
[[nodiscard]] edge_rank get_edge_rank(graph const& solved, edge_id id);     // edgeRank
[[nodiscard]] bool is_reflex(solver_state const& state, edge_id bisector);  // isReflexEdge
[[nodiscard]] bool is_accepted(solver_state const& state, edge_id id);      // isAccepted
[[nodiscard]] bool is_live_bisector(solver_state const& state, edge_id id); // wavefront-links.ts isLiveBisector
}
}
