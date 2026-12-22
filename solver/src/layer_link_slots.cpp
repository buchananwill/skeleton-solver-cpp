#include "fp_guard.h"

#include "layer_link_slots.h"

#include "bisection.h"
#include "exterior_graph.h"
#include "layer_links.h"
#include "orbit.h"
#include "skeleton_solver/element_ids.h"
#include "solver_state.h"
#include "stored_links.h"
#include "wavefront_link_types.h"
#include "wavefront_member.h"

#include <algorithm>
#include <cstddef>
#include <optional>
#include <set>
#include <span>
#include <variant>
#include <vector>

namespace skeleton_solver::detail
{
std::size_t to_birth_slot(birth_token token)
{
    return static_cast<std::size_t>(token.value);
}

birth_token to_birth_token(std::size_t slot)
{
    return birth_token{static_cast<int>(slot)};
}

bool is_known_token(layer_links const& layer, birth_token token)
{
    return token.value >= 0 && to_birth_slot(token) < layer.births.size();
}

// A token that no birth of this layer holds, or that has left the pending births, reads as no link, as upstream's
// absent entry does.
bool is_pending_token(layer_links const& layer, birth_token token)
{
    return is_known_token(layer, token) && layer.births[to_birth_slot(token)].is_pending;
}

bisection const& read_born(layer_links const& layer, birth_token token)
{
    return layer.births[to_birth_slot(token)].born;
}

bool is_listed(std::span<birth_token const> listed, birth_token token)
{
    return std::ranges::find(listed, token) != listed.end();
}

std::optional<birth_token> find_held_token(wavefront_member member)
{
    return std::holds_alternative<birth_token>(member) ? std::optional<birth_token>{std::get<birth_token>(member)}
                                                       : std::nullopt;
}

std::optional<wavefront_member> read_neighbour(solver_state const& state, layer_links const& layer, neighbour_slot slot)
{
    if (!slot.holder.has_value())
    {
        return std::nullopt;
    }
    std::optional<birth_token> const held = find_held_token(*slot.holder);
    if (held.has_value())
    {
        return is_pending_token(layer, *held) ? pick_link(layer.births[to_birth_slot(*held)].links, slot.side)
                                              : std::nullopt;
    }
    return read_stored_link(state, std::get<edge_id>(*slot.holder), slot.side);
}

// A negative id is skipped as upstream skips it, and an id past the stored slots takes no write, as it reads as no
// link.
void write_neighbour(solver_state& state, layer_links& layer, neighbour_slot slot,
                     std::optional<wavefront_member> value)
{
    if (!slot.holder.has_value())
    {
        return;
    }
    std::optional<birth_token> const held = find_held_token(*slot.holder);
    if (held.has_value())
    {
        if (is_pending_token(layer, *held))
        {
            pending_birth& birth = layer.births[to_birth_slot(*held)];
            birth.links = replace_link(birth.links, slot.side, value);
        }
        return;
    }
    edge_id const id = std::get<edge_id>(*slot.holder);
    if (has_stored_slot(state, id))
    {
        store_links(state, id, replace_link(get_links(state, id), slot.side, value));
    }
}

std::vector<wavefront_member> find_layer_orbit(solver_state const& state, layer_links const& layer,
                                               wavefront_member start, ring_direction side)
{
    auto const next = [&state, &layer, side](wavefront_member member) {
        return read_neighbour(state, layer, neighbour_slot{.holder = member, .side = side});
    };
    return find_orbit(next, start);
}

// ringThrough: the orbit that breaks is returned as far as it went.
std::set<orbit_key> find_ring_through(solver_state const& state, layer_links const& layer, wavefront_member start)
{
    std::set<orbit_key> ring{make_orbit_key(start)};
    for (wavefront_member const& member : find_layer_orbit(state, layer, start, ring_direction::clockwise))
    {
        ring.insert(make_orbit_key(member));
    }
    return ring;
}
}

#include "fp_guard_end.h"
