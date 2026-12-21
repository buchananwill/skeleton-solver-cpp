#pragma once

#include "exterior_graph.h"
#include "skeleton_solver/element_ids.h"
#include "wavefront_member.h"

#include <optional>

// wavefront-links.ts: the stored links of one bisector, shared by the sources that read or write them. A slot is read
// only where it exists, as upstream reads an absent entry as no link, and a write likewise skips an id without one.
namespace skeleton_solver::detail
{
struct solver_state;
struct wavefront_links;

[[nodiscard]] wavefront_links const& get_links(solver_state const& state, edge_id id);
void store_links(solver_state& state, edge_id id, wavefront_links links);
[[nodiscard]] bool has_stored_slot(solver_state const& state, edge_id id);
[[nodiscard]] std::optional<wavefront_member> pick_link(wavefront_links links, ring_direction side);
[[nodiscard]] wavefront_links replace_link(wavefront_links links, ring_direction side,
                                           std::optional<wavefront_member> value);
// storedClockwiseOf and its widdershins twin.
[[nodiscard]] std::optional<wavefront_member> read_stored_link(solver_state const& state, edge_id id,
                                                               ring_direction side);
// Upstream's absent link is the number -1, so it equals an id of -1.
[[nodiscard]] bool is_link_to(std::optional<wavefront_member> link, edge_id id);
}
