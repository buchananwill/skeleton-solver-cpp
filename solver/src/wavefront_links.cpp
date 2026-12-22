#include "fp_guard.h"

#include "wavefront_links.h"

#include "collision_event.h"
#include "edge_queries.h"
#include "exterior_graph.h"
#include "orbit.h"
#include "skeleton_solver/element_ids.h"
#include "skeleton_solver/graph.h"
#include "solver_state.h"
#include "stored_links.h"
#include "wavefront_link_types.h"
#include "wavefront_member.h"

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <optional>
#include <set>
#include <span>
#include <utility>
#include <variant>
#include <vector>

namespace skeleton_solver::detail
{
[[nodiscard]] std::optional<wavefront_member> find_ring_successor(solver_state const& state, wavefront_member member);
[[nodiscard]] std::set<int> collect_ids(std::span<edge_id const> ids);
[[nodiscard]] wavefront_ring trace_ring(solver_state const& state, edge_id start, std::set<int>& placed);

void link_initial_rings(solver_state& state, std::span<edge_id const> bisector_at_node)
{
    for (std::size_t node = 0; node < bisector_at_node.size(); ++node)
    {
        exterior_id const wall{static_cast<int>(node)};
        auto const get_bisector_at = [&bisector_at_node](exterior_id born_at) {
            return wavefront_member{bisector_at_node[static_cast<std::size_t>(to_node_id(born_at).value)]};
        };
        exterior_id const clockwise_wall = get_adjacent_exterior_edge(state.graph, wall, ring_direction::clockwise);
        exterior_id const widdershins_wall = get_adjacent_exterior_edge(state.graph, wall, ring_direction::widdershins);
        store_links(state, bisector_at_node[node],
                    wavefront_links{.clockwise = clockwise_link{get_bisector_at(clockwise_wall)},
                                    .widdershins = widdershins_link{get_bisector_at(widdershins_wall)}});
    }
}

void retire_bisectors(solver_state& state, std::span<edge_id const> ids)
{
    for (edge_id const id : ids)
    {
        if (id.value >= 0)
        {
            store_links(state, id, wavefront_links{});
        }
    }
}

bool are_neighbours(solver_state const& state, colliding_edges pair)
{
    return find_collapse_sides(state, pair).has_value();
}

std::optional<collapse_sides> find_collapse_sides(solver_state const& state, colliding_edges pair)
{
    edge_id const instigator = pair.instigator.value;
    edge_id const target = pair.target.value;
    if (is_link_to(read_stored_link(state, instigator, ring_direction::clockwise), target))
    {
        return collapse_sides{.widdershins = widdershins_collider_id{instigator},
                              .clockwise = clockwise_collider_id{target}};
    }
    if (is_link_to(read_stored_link(state, target, ring_direction::clockwise), instigator))
    {
        return collapse_sides{.widdershins = widdershins_collider_id{target},
                              .clockwise = clockwise_collider_id{instigator}};
    }
    return std::nullopt;
}

bool is_face_closed(solver_state const& state, exterior_id wall)
{
    edge_id const wall_edge = to_edge_id(wall);
    auto const is_live_tracer = [&state, wall_edge](interior_edge const& bisector) {
        bool const names_wall =
            bisector.clockwise_parent.value == wall_edge || bisector.widdershins_parent.value == wall_edge;
        return names_wall && is_live_bisector(state, bisector.edge_id);
    };
    return std::ranges::none_of(state.graph.interior_edges, is_live_tracer);
}

bool is_refused_by_neighbours(solver_state const& state, instigator_id instigator, wavefront_segment segment)
{
    wavefront_links const& links = get_links(state, instigator.value);
    bool const is_from_blocked =
        segment.from.value == instigator.value || is_link_to(links.clockwise.value, segment.from.value);
    bool const is_to_blocked =
        segment.to.value == instigator.value || is_link_to(links.widdershins.value, segment.to.value);
    return is_from_blocked || is_to_blocked;
}

std::vector<linked_segment> find_linked_segments(solver_state const& state, exterior_id wall)
{
    edge_id const wall_edge = to_edge_id(wall);
    std::vector<linked_segment> segments;
    for (interior_edge const& bisector : state.graph.interior_edges)
    {
        bool const is_live_on_wall =
            is_live_bisector(state, bisector.edge_id) && bisector.clockwise_parent.value == wall_edge;
        if (is_live_on_wall)
        {
            segments.push_back(linked_segment{
                .from = segment_from_id{bisector.edge_id},
                .to = clockwise_link{read_stored_link(state, bisector.edge_id, ring_direction::clockwise)}});
        }
    }
    return segments;
}

std::vector<wavefront_ring> find_rings(solver_state const& state, std::span<edge_id const> ids)
{
    std::set<int> placed;
    std::vector<wavefront_ring> rings;
    for (edge_id const start : ids)
    {
        if (!placed.contains(start.value))
        {
            rings.push_back(trace_ring(state, start, placed));
        }
    }
    return rings;
}

std::vector<wavefront_ring> find_rings_among(solver_state const& state, std::span<edge_id const> ids)
{
    std::vector<wavefront_ring> rings = find_rings(state, ids);
    std::set<int> const among = collect_ids(ids);
    for (wavefront_ring& ring : rings)
    {
        std::erase_if(ring.value, [&among](edge_id member) { return !among.contains(member.value); });
    }
    return rings;
}

wavefront_links const& get_links(solver_state const& state, edge_id id)
{
    return state.wavefront[to_slot(id)];
}

void store_links(solver_state& state, edge_id id, wavefront_links links)
{
    state.wavefront[to_slot(id)] = links;
}

bool has_stored_slot(solver_state const& state, edge_id id)
{
    return id.value >= 0 && to_slot(id) < state.wavefront.size();
}

std::optional<wavefront_member> pick_link(wavefront_links links, ring_direction side)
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

std::optional<wavefront_member> read_stored_link(solver_state const& state, edge_id id, ring_direction side)
{
    return has_stored_slot(state, id) ? pick_link(get_links(state, id), side) : std::nullopt;
}

bool is_link_to(std::optional<wavefront_member> link, edge_id id)
{
    wavefront_member const absent{edge_id{-1}};
    wavefront_member const expected{id};
    return link.value_or(absent) == expected;
}

// A ring is the orbit of the stored clockwise links alone: a token, which only a layer can read, ends it as an absent
// link or a negative id does, before that link joins the ring.
std::optional<wavefront_member> find_ring_successor(solver_state const& state, wavefront_member member)
{
    std::optional<wavefront_member> const link =
        read_stored_link(state, std::get<edge_id>(member), ring_direction::clockwise);
    if (!link.has_value() || !std::holds_alternative<edge_id>(*link))
    {
        return std::nullopt;
    }
    return std::get<edge_id>(*link).value >= 0 ? link : std::nullopt;
}

std::set<int> collect_ids(std::span<edge_id const> ids)
{
    std::set<int> collected;
    std::ranges::transform(ids, std::inserter(collected, collected.end()), [](edge_id id) { return id.value; });
    return collected;
}

wavefront_ring trace_ring(solver_state const& state, edge_id start, std::set<int>& placed)
{
    auto const next = [&state](wavefront_member member) { return find_ring_successor(state, member); };
    std::vector<edge_id> ring{start};
    placed.insert(start.value);
    for (wavefront_member const& member : find_orbit(next, wavefront_member{start}))
    {
        edge_id const id = std::get<edge_id>(member);
        if (!placed.insert(id.value).second)
        {
            break;
        }
        ring.push_back(id);
    }
    return wavefront_ring{std::move(ring)};
}
}

#include "fp_guard_end.h"
