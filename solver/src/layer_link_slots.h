#pragma once

#include "exterior_graph.h"
#include "orbit.h"
#include "wavefront_member.h"

#include <cstddef>
#include <optional>
#include <set>
#include <span>
#include <vector>

// layer-links.ts: the reads and writes of one link, shared by the sources that link, cut, settle and partition a layer.
namespace skeleton_solver::detail
{
struct bisection;
struct layer_links;
struct solver_state;

// A link to read or write: the `side` link of `holder`, where an absent holder has none to read and takes no write.
struct neighbour_slot
{
    std::optional<wavefront_member> holder;
    ring_direction side{};
};

[[nodiscard]] std::size_t to_birth_slot(birth_token token);
[[nodiscard]] birth_token to_birth_token(std::size_t slot);
// A token that names a birth of this layer, whether it is pending or born.
[[nodiscard]] bool is_known_token(layer_links const& layer, birth_token token);
[[nodiscard]] bool is_pending_token(layer_links const& layer, birth_token token);
// The bisection a birth of this layer will bear; the token must be known.
[[nodiscard]] bisection const& read_born(layer_links const& layer, birth_token token);
[[nodiscard]] bool is_listed(std::span<birth_token const> listed, birth_token token);
// The token a member holds, whether or not it is pending.
[[nodiscard]] std::optional<birth_token> find_held_token(wavefront_member member);
// LayerLinks.clockwiseOf and widdershinsOf: the stored link of a bisector, the pending link of a pending birth.
[[nodiscard]] std::optional<wavefront_member> read_neighbour(solver_state const& state, layer_links const& layer,
                                                             neighbour_slot slot);
// LayerLinks.setClockwise and setWiddershins.
void write_neighbour(solver_state& state, layer_links& layer, neighbour_slot slot,
                     std::optional<wavefront_member> value);
[[nodiscard]] std::vector<wavefront_member> find_layer_orbit(solver_state const& state, layer_links const& layer,
                                                             wavefront_member start, ring_direction side);
[[nodiscard]] std::set<orbit_key> find_ring_through(solver_state const& state, layer_links const& layer,
                                                    wavefront_member start);
}
