#include "fp_guard.h"

#include "wavefront_links.h"

#include "collision_event.h"
#include "edge_queries.h"
#include "exterior_graph.h"
#include "orbit.h"
#include "skeleton_solver/element_ids.h"
#include "skeleton_solver/graph.h"
#include "solver_state.h"
#include "wavefront_link_types.h"
#include "wavefront_member.h"

#include <algorithm>
#include <cstddef>
#include <optional>
#include <span>
#include <utility>
#include <variant>
#include <vector>

namespace skeleton_solver::detail
{
[[nodiscard]] std::size_t to_slot(edge_id id);
[[nodiscard]] wavefront_links const& get_links(solver_state const& state, edge_id id);
[[nodiscard]] wavefront_links& get_links(solver_state& state, edge_id id);
[[nodiscard]] std::optional<wavefront_member> read_stored_clockwise(solver_state const& state,
                                                                    edge_id id); // storedClockwiseOf
[[nodiscard]] bool is_link_to(std::optional<wavefront_member> const& link, edge_id id);
[[nodiscard]] std::optional<wavefront_member> find_ring_successor(solver_state const& state, wavefront_member member);
[[nodiscard]] std::vector<bool> mark_edges(solver_state const& state, std::span<edge_id const> ids);
[[nodiscard]] wavefront_ring trace_ring(solver_state const& state, edge_id start, std::vector<bool>& placed);

void link_initial_rings(solver_state& state, std::span<edge_id const> bisector_at_node)
{
    for (std::size_t node = 0; node < bisector_at_node.size(); ++node)
    {
        exterior_id const wall{static_cast<int>(node)};
        auto const clockwise_node =
            static_cast<std::size_t>(get_adjacent_exterior_edge(state.graph, wall, ring_direction::clockwise).value);
        auto const widdershins_node =
            static_cast<std::size_t>(get_adjacent_exterior_edge(state.graph, wall, ring_direction::widdershins).value);
        get_links(state, bisector_at_node[node]) =
            wavefront_links{.clockwise = clockwise_link{wavefront_member{bisector_at_node[clockwise_node]}},
                            .widdershins = widdershins_link{wavefront_member{bisector_at_node[widdershins_node]}}};
    }
}

void retire_bisectors(solver_state& state, std::span<edge_id const> ids)
{
    for (edge_id const id : ids)
    {
        get_links(state, id) = wavefront_links{};
    }
}

bool are_neighbours(solver_state const& state, colliding_edges pair)
{
    edge_id const instigator = pair.instigator.value;
    edge_id const target = pair.target.value;
    return is_link_to(read_stored_clockwise(state, instigator), target)
           || is_link_to(read_stored_clockwise(state, target), instigator);
}

std::optional<collapse_sides> find_collapse_sides(solver_state const& state, colliding_edges pair)
{
    edge_id const instigator = pair.instigator.value;
    edge_id const target = pair.target.value;
    if (is_link_to(read_stored_clockwise(state, instigator), target))
    {
        return collapse_sides{.widdershins = widdershins_collider_id{instigator},
                              .clockwise = clockwise_collider_id{target}};
    }
    if (is_link_to(read_stored_clockwise(state, target), instigator))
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
    std::vector<linked_segment> segments;
    for (interior_edge const& bisector : state.graph.interior_edges)
    {
        if (is_live_bisector(state, bisector.edge_id) && bisector.clockwise_parent.value == to_edge_id(wall))
        {
            segments.push_back(linked_segment{.from = segment_from_id{bisector.edge_id},
                                              .to = clockwise_link{read_stored_clockwise(state, bisector.edge_id)}});
        }
    }
    return segments;
}

std::vector<wavefront_ring> find_rings(solver_state const& state, std::span<edge_id const> ids)
{
    std::vector<bool> placed(state.wavefront.size(), false);
    std::vector<wavefront_ring> rings;
    for (edge_id const start : ids)
    {
        if (!placed[to_slot(start)])
        {
            rings.push_back(trace_ring(state, start, placed));
        }
    }
    return rings;
}

std::vector<wavefront_ring> find_rings_among(solver_state const& state, std::span<edge_id const> ids)
{
    std::vector<wavefront_ring> rings = find_rings(state, ids);
    std::vector<bool> const among = mark_edges(state, ids);
    for (wavefront_ring& ring : rings)
    {
        std::erase_if(ring.value, [&among](edge_id member) { return !among[to_slot(member)]; });
    }
    return rings;
}

std::size_t to_slot(edge_id id)
{
    return static_cast<std::size_t>(id.value);
}

wavefront_links const& get_links(solver_state const& state, edge_id id)
{
    return state.wavefront[to_slot(id)];
}

wavefront_links& get_links(solver_state& state, edge_id id)
{
    return state.wavefront[to_slot(id)];
}

std::optional<wavefront_member> read_stored_clockwise(solver_state const& state, edge_id id)
{
    bool const is_stored = id.value >= 0 && to_slot(id) < state.wavefront.size();
    return is_stored ? get_links(state, id).clockwise.value : std::nullopt;
}

bool is_link_to(std::optional<wavefront_member> const& link, edge_id id)
{
    wavefront_member const expected{id};
    return link == expected;
}

// A ring is the orbit of the stored clockwise links alone: a token, which only a layer can read, ends it as an absent
// link does.
std::optional<wavefront_member> find_ring_successor(solver_state const& state, wavefront_member member)
{
    if (!std::holds_alternative<edge_id>(member))
    {
        return std::nullopt;
    }
    std::optional<wavefront_member> const link = read_stored_clockwise(state, std::get<edge_id>(member));
    bool const is_token = link.has_value() && std::holds_alternative<birth_token>(*link);
    return is_token ? std::nullopt : link;
}

std::vector<bool> mark_edges(solver_state const& state, std::span<edge_id const> ids)
{
    std::vector<bool> marked(state.wavefront.size(), false);
    for (edge_id const id : ids)
    {
        marked[to_slot(id)] = true;
    }
    return marked;
}

wavefront_ring trace_ring(solver_state const& state, edge_id start, std::vector<bool>& placed)
{
    auto const next = [&state](wavefront_member member) { return find_ring_successor(state, member); };
    std::vector<edge_id> ring{start};
    placed[to_slot(start)] = true;
    for (wavefront_member const& member : find_orbit(next, wavefront_member{start}))
    {
        edge_id const id = std::get<edge_id>(member);
        if (placed[to_slot(id)])
        {
            break;
        }
        ring.push_back(id);
        placed[to_slot(id)] = true;
    }
    return wavefront_ring{std::move(ring)};
}
}

#include "fp_guard_end.h"
