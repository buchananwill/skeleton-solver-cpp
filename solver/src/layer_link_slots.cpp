#include "fp_guard.h"

#include "layer_link_slots.h"

#include "exterior_graph.h"
#include "layer_links.h"
#include "orbit.h"
#include "skeleton_solver/element_ids.h"
#include "solver_state.h"
#include "stored_links.h"
#include "wavefront_link_types.h"
#include "wavefront_member.h"

#include <cstddef>
#include <optional>
#include <set>
#include <variant>
#include <vector>

namespace skeleton_solver::detail
{
std::size_t to_birth_slot(birth_token token)
{
    return static_cast<std::size_t>(token.value);
}

// A token that no birth of this layer holds, or that has left the pending births, reads as no link, as upstream's
// absent entry does.
bool is_pending_token(layer_links const& layer, birth_token token)
{
    bool const is_born_here = token.value >= 0 && to_birth_slot(token) < layer.births.size();
    return is_born_here && layer.births[to_birth_slot(token)].is_pending;
}

std::optional<wavefront_member> pick_link(wavefront_links const& links, ring_direction side)
{
    return side == ring_direction::clockwise ? links.clockwise.value : links.widdershins.value;
}

wavefront_links replace_link(wavefront_links links, ring_direction side, std::optional<wavefront_member> value)
{
    if (side == ring_direction::clockwise)
    {
        links.clockwise = clockwise_link{value};
    }
    else
    {
        links.widdershins = widdershins_link{value};
    }
    return links;
}

std::optional<wavefront_member> read_neighbour(solver_state const& state, layer_links const& layer, neighbour_slot slot)
{
    if (!slot.holder.has_value())
    {
        return std::nullopt;
    }
    if (std::holds_alternative<birth_token>(*slot.holder))
    {
        birth_token const token = std::get<birth_token>(*slot.holder);
        return is_pending_token(layer, token) ? pick_link(layer.births[to_birth_slot(token)].links, slot.side)
                                              : std::nullopt;
    }
    edge_id const id = std::get<edge_id>(*slot.holder);
    return slot.side == ring_direction::clockwise ? read_stored_clockwise(state, id)
                                                  : read_stored_widdershins(state, id);
}

// A negative id is skipped as upstream skips it; every other id must have its slot, as retire_bisectors needs.
void write_neighbour(solver_state& state, layer_links& layer, neighbour_slot slot,
                     std::optional<wavefront_member> value)
{
    if (!slot.holder.has_value())
    {
        return;
    }
    if (std::holds_alternative<birth_token>(*slot.holder))
    {
        birth_token const token = std::get<birth_token>(*slot.holder);
        if (is_pending_token(layer, token))
        {
            pending_birth& birth = layer.births[to_birth_slot(token)];
            birth.links = replace_link(birth.links, slot.side, value);
        }
        return;
    }
    edge_id const id = std::get<edge_id>(*slot.holder);
    if (id.value >= 0)
    {
        store_links(state, id, replace_link(get_links(state, id), slot.side, value));
    }
}

neighbour_slot clockwise_slot_of(std::optional<wavefront_member> holder)
{
    return neighbour_slot{.holder = holder, .side = ring_direction::clockwise};
}

neighbour_slot widdershins_slot_of(std::optional<wavefront_member> holder)
{
    return neighbour_slot{.holder = holder, .side = ring_direction::widdershins};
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
