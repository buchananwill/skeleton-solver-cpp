#pragma once

#include "skeleton_solver/element_ids.h"
#include "skeleton_solver/vector2.h"

// solver-context.ts, the context's readers.
namespace skeleton_solver
{
struct graph;
struct interior_edge;

namespace detail
{
struct ray;
struct solver_state;

enum class edge_rank { exterior, primary, secondary };

[[nodiscard]] edge_id to_edge_id(exterior_id wall);
[[nodiscard]] interior_edge const& get_interior_edge(graph const& solved, edge_id id); // getInteriorWithId
[[nodiscard]] exterior_id get_clockwise_parent(graph const& solved, edge_id bisector);
[[nodiscard]] exterior_id get_widdershins_parent(graph const& solved, edge_id bisector);
[[nodiscard]] double get_weight(graph const& solved, exterior_id wall);     // weightOf
[[nodiscard]] vector2 get_source_position(graph const& solved, edge_id id); // sourcePosition
[[nodiscard]] ray make_edge_ray(graph const& solved, edge_id id);           // projectRay, projectRayInterior
[[nodiscard]] edge_rank get_edge_rank(graph const& solved, edge_id id);     // edgeRank
[[nodiscard]] bool is_reflex(graph const& solved, edge_id bisector);        // isReflexEdge
[[nodiscard]] bool is_accepted(solver_state const& state, edge_id id);      // isAccepted
[[nodiscard]] bool is_live_bisector(solver_state const& state, edge_id id); // wavefront-links.ts isLiveBisector
}
}
