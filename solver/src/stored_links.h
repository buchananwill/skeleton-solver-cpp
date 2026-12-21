#pragma once

#include "skeleton_solver/element_ids.h"
#include "wavefront_member.h"

#include <optional>

// wavefront-links.ts: the stored links of one bisector, shared by the sources that read or write them. A slot is read
// only where it exists, as upstream reads an absent entry as no link; every writer needs the slot of its id.
namespace skeleton_solver::detail
{
struct solver_state;
struct wavefront_links;

[[nodiscard]] wavefront_links const& get_links(solver_state const& state, edge_id id);
void store_links(solver_state& state, edge_id id, wavefront_links links);
// storedClockwiseOf
[[nodiscard]] std::optional<wavefront_member> read_stored_clockwise(solver_state const& state, edge_id id);
// The same for the widdershins neighbour.
[[nodiscard]] std::optional<wavefront_member> read_stored_widdershins(solver_state const& state, edge_id id);
// Upstream's absent link is the number -1, so it equals an id of -1.
[[nodiscard]] bool is_link_to(std::optional<wavefront_member> link, edge_id id);
}
