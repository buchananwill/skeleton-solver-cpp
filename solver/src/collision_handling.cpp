#include "fp_guard.h"

#include "collision_handling.h"

#include "bisection.h"
#include "collision_event.h"
#include "edge_queries.h"
#include "graph_edits.h"
#include "layer_links.h"
#include "skeleton_solver/element_ids.h"
#include "skeleton_solver/graph.h"
#include "skeleton_solver/vector2.h"
#include "solver_state.h"
#include "step_failure.h"
#include "wavefront_link_types.h"
#include "wavefront_links.h"
#include "wavefront_member.h"

#include <array>
#include <optional>
#include <variant>
#include <vector>

namespace skeleton_solver::detail
{
// An event whose instigator has been ended at the node its position gave.
struct resolution_site
{
    collision_event event;
    node_id node;
};

[[nodiscard]] bool is_split_event(collision_event event);
[[nodiscard]] step_result<node_id> end_edge_at_position(solver_state& state, edge_id ending, vector2 position);
[[nodiscard]] clockwise_parent_id read_clockwise_parent_id(graph const& solved, edge_id bisector);
[[nodiscard]] widdershins_parent_id read_widdershins_parent_id(graph const& solved, edge_id bisector);
[[nodiscard]] step_result<std::vector<birth_token>> bear_collapse(solver_state& state, layer_links& layer,
                                                                  resolution_site site, collapse_sides sides);
[[nodiscard]] step_result<std::vector<birth_token>> bear_vertex_meeting(solver_state& state, layer_links& layer,
                                                                        resolution_site site);
[[nodiscard]] step_result<std::vector<birth_token>> bear_strike(solver_state& state, layer_links& layer,
                                                                resolution_site site);

step_result<std::vector<birth_token>> handle_collision_event(solver_state& state, layer_links& layer,
                                                             collision_event event)
{
    edge_id const instigator = event.edges.instigator.value;
    if (is_accepted(state, instigator) || is_accepted(state, event.edges.target.value))
    {
        return std::vector<birth_token>{};
    }
    bool const is_split = is_split_event(event);
    if (is_split && !event.struck_segment.has_value())
    {
        return step_failure_kind::broken_wavefront_link;
    }
    std::optional<collapse_sides> const sides = is_split ? std::nullopt : find_collapse_sides(state, event.edges);
    step_result<node_id> const placed = end_edge_at_position(state, instigator, event.position);
    if (std::holds_alternative<step_failure_kind>(placed))
    {
        return std::get<step_failure_kind>(placed);
    }
    resolution_site const site{.event = event, .node = std::get<node_id>(placed)};
    if (sides.has_value())
    {
        return bear_collapse(state, layer, site, *sides);
    }
    return is_split ? bear_strike(state, layer, site) : bear_vertex_meeting(state, layer, site);
}

bool is_split_event(collision_event event)
{
    return event.type == collision_type::interior_against_exterior;
}

// terminateEdgesAtPoint of one edge.
step_result<node_id> end_edge_at_position(solver_state& state, edge_id ending, vector2 position)
{
    std::array<edge_id, 1> const ids{ending};
    return terminate_edges_at_point(state, ids, position);
}

clockwise_parent_id read_clockwise_parent_id(graph const& solved, edge_id bisector)
{
    return clockwise_parent_id{to_edge_id(get_clockwise_parent(solved, bisector))};
}

widdershins_parent_id read_widdershins_parent_id(graph const& solved, edge_id bisector)
{
    return widdershins_parent_id{to_edge_id(get_widdershins_parent(solved, bisector))};
}

// Both colliders are accepted, and the one bisector born takes the clockwise collider's clockwise wall and the
// widdershins collider's widdershins wall.
step_result<std::vector<birth_token>> bear_collapse(solver_state& state, layer_links& layer, resolution_site site,
                                                    collapse_sides sides)
{
    step_result<node_id> const target_ended =
        end_edge_at_position(state, site.event.edges.target.value, site.event.position);
    if (std::holds_alternative<step_failure_kind>(target_ended))
    {
        return std::get<step_failure_kind>(target_ended);
    }
    std::array<edge_id, 2> const colliders{sides.widdershins.value, sides.clockwise.value};
    accept_edges(state, colliders);
    bisection const collapse{.clockwise_parent = read_clockwise_parent_id(state.graph, sides.clockwise.value),
                             .widdershins_parent = read_widdershins_parent_id(state.graph, sides.widdershins.value),
                             .source = site.node};
    step_result<birth_token> const linked = link_pair_collapse(state, layer, sides, collapse);
    if (std::holds_alternative<step_failure_kind>(linked))
    {
        return std::get<step_failure_kind>(linked);
    }
    return std::vector<birth_token>{std::get<birth_token>(linked)};
}

// The target arrives at the node as the instigator does, so it ends there too; each takes the other's far wall.
step_result<std::vector<birth_token>> bear_vertex_meeting(solver_state& state, layer_links& layer, resolution_site site)
{
    colliding_edges const pair = site.event.edges;
    edge_id const instigator = pair.instigator.value;
    edge_id const target = pair.target.value;
    step_result<node_id> const target_ended = end_edge_at_position(state, target, site.event.position);
    if (std::holds_alternative<step_failure_kind>(target_ended))
    {
        return std::get<step_failure_kind>(target_ended);
    }
    accept_edges(state, std::array<edge_id, 2>{instigator, target});
    graph const& solved = state.graph;
    std::array<bisection, 2> const born{bisection{.clockwise_parent = read_clockwise_parent_id(solved, instigator),
                                                  .widdershins_parent = read_widdershins_parent_id(solved, target),
                                                  .source = site.node},
                                        bisection{.clockwise_parent = read_clockwise_parent_id(solved, target),
                                                  .widdershins_parent = read_widdershins_parent_id(solved, instigator),
                                                  .source = site.node}};
    std::array<birth_token, 2> const tokens = link_vertex_to_vertex(state, layer, pair, born);
    return std::vector<birth_token>{tokens[0], tokens[1]};
}

// The instigator strikes the wall that is the event's target, which its two births take as the one's widdershins parent
// and the other's clockwise parent. The caller has checked that the struck segment is there.
step_result<std::vector<birth_token>> bear_strike(solver_state& state, layer_links& layer, resolution_site site)
{
    edge_id const instigator = site.event.edges.instigator.value;
    edge_id const wall = site.event.edges.target.value;
    accept_edges(state, std::array<edge_id, 1>{instigator});
    graph const& solved = state.graph;
    std::array<bisection, 2> const born{bisection{.clockwise_parent = read_clockwise_parent_id(solved, instigator),
                                                  .widdershins_parent = widdershins_parent_id{wall},
                                                  .source = site.node},
                                        bisection{.clockwise_parent = clockwise_parent_id{wall},
                                                  .widdershins_parent = read_widdershins_parent_id(solved, instigator),
                                                  .source = site.node}};
    split_strike const strike{.instigator = site.event.edges.instigator,
                              .segment = *site.event.struck_segment,
                              .position = site.event.position};
    std::array<birth_token, 2> const tokens = link_split(state, layer, strike, born);
    return std::vector<birth_token>{tokens[0], tokens[1]};
}
}

#include "fp_guard_end.h"
