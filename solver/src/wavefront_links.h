#pragma once

#include "skeleton_solver/element_ids.h"
#include "wavefront_link_types.h"
#include "wavefront_member.h"

#include <optional>
#include <span>
#include <vector>

// wavefront-links.ts, its functions; the structs they use are wavefront_link_types.h's.
namespace skeleton_solver::detail
{
struct colliding_edges;
struct solver_state;
struct wavefront_segment;

// linkInitialRings. It writes the slot of each id, which must exist: `create_bisector` pushes a `wavefront_links{}` and
// an `accepted` entry per new edge id before anything links it, and this runs after every first bisector exists.
void link_initial_rings(solver_state& state, std::span<edge_id const> bisector_at_node);
// retireBisectors. A negative id is skipped as upstream skips it; every other id must have its slot, as above.
void retire_bisectors(solver_state& state, std::span<edge_id const> ids);
[[nodiscard]] bool are_neighbours(solver_state const& state, colliding_edges pair); // areNeighbours
[[nodiscard]] std::optional<collapse_sides> find_collapse_sides(solver_state const& state,
                                                                colliding_edges pair); // pairCollapseSides
[[nodiscard]] bool is_face_closed(solver_state const& state, exterior_id wall);        // exteriorFaceIsClosed
[[nodiscard]] bool is_refused_by_neighbours(solver_state const& state, instigator_id instigator,
                                            wavefront_segment segment); // linkGuardRefuses
[[nodiscard]] std::vector<linked_segment> find_linked_segments(solver_state const& state,
                                                               exterior_id wall); // wavefrontSegmentsOf
[[nodiscard]] std::vector<wavefront_ring> find_rings(solver_state const& state,
                                                     std::span<edge_id const> ids); // ringsOfWavefront
[[nodiscard]] std::vector<wavefront_ring> find_rings_among(solver_state const& state,
                                                           std::span<edge_id const> ids); // ringsAmong
}
