#pragma once

#include "exterior_graph.h"
#include "orbit.h"
#include "wavefront_member.h"

#include <cstddef>
#include <optional>
#include <set>
#include <vector>

// layer-links.ts: the reads and writes of one link, shared by the sources that link, cut, settle and partition a layer.
namespace skeleton_solver::detail
{
struct layer_links;
struct solver_state;
struct wavefront_links;

// A link to read or write: the `side` link of `holder`, where an absent holder has none to read and takes no write.
struct neighbour_slot
{
    std::optional<wavefront_member> holder;
    ring_direction side{};
};

[[nodiscard]] std::size_t to_birth_slot(birth_token token);
[[nodiscard]] bool is_pending_token(layer_links const& layer, birth_token token);
[[nodiscard]] std::optional<wavefront_member> pick_link(wavefront_links const& links, ring_direction side);
[[nodiscard]] wavefront_links replace_link(wavefront_links links, ring_direction side,
                                           std::optional<wavefront_member> value);
// LayerLinks.clockwiseOf and widdershinsOf: the stored link of a bisector, the pending link of a pending birth.
[[nodiscard]] std::optional<wavefront_member> read_neighbour(solver_state const& state, layer_links const& layer,
                                                             neighbour_slot slot);
// LayerLinks.setClockwise and setWiddershins.
void write_neighbour(solver_state& state, layer_links& layer, neighbour_slot slot,
                     std::optional<wavefront_member> value);
[[nodiscard]] neighbour_slot clockwise_slot_of(std::optional<wavefront_member> holder);
[[nodiscard]] neighbour_slot widdershins_slot_of(std::optional<wavefront_member> holder);
[[nodiscard]] std::vector<wavefront_member> find_layer_orbit(solver_state const& state, layer_links const& layer,
                                                             wavefront_member start, ring_direction side);
[[nodiscard]] std::set<orbit_key> find_ring_through(solver_state const& state, layer_links const& layer,
                                                    wavefront_member start);
}
