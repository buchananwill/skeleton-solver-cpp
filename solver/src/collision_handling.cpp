#include "fp_guard.h"

#include "collision_handling.h"

#include "bisection.h"
#include "collision.h"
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

// The walls a meeting's two births take beyond the instigator's own: the one's widdershins and the other's clockwise.
struct far_walls
{
    clockwise_parent_id clockwise;
    widdershins_parent_id widdershins;
};

[[nodiscard]] bool is_split_event(collision_event event);
[[nodiscard]] step_result<node_id> end_edge_at_position(solver_state& state, edge_id ending, vector2 position);
[[nodiscard]] std::array<bisection, 2> make_instigator_bisections(graph const& solved, resolution_site site,
                                                                  far_walls beyond);
[[nodiscard]] step_result<std::vector<birth_token>> bear_collapse(solver_state& state, layer_links& layer,
                                                                  resolution_site site, collapse_sides sides);
[[nodiscard]] step_result<std::vector<birth_token>> bear_vertex_meeting(solver_state& state, layer_links& layer,
                                                                        resolution_site site);
[[nodiscard]] step_result<std::vector<birth_token>> bear_strike(solver_state& state, layer_links& layer,
                                                                resolution_site site, wavefront_segment segment);

step_result<std::vector<birth_token>> handle_collision_event(solver_state& state, layer_links& layer,
                                                             collision_event event)
{
    if (is_either_accepted(state, event.edges))
    {
        return std::vector<birth_token>{};
    }
    step_result<node_id> const placed = end_edge_at_position(state, event.edges.instigator.value, event.position);
    if (std::holds_alternative<step_failure_kind>(placed))
    {
        return std::get<step_failure_kind>(placed);
    }
    resolution_site const site{.event = event, .node = std::get<node_id>(placed)};
    if (is_split_event(event))
    {
        return bear_strike(state, layer, site, *event.struck_segment);
    }
    // The target arrives at the node as the instigator does, so it ends there too.
    step_result<node_id> const target_ended = end_edge_at_position(state, event.edges.target.value, event.position);
    if (std::holds_alternative<step_failure_kind>(target_ended))
    {
        return std::get<step_failure_kind>(target_ended);
    }
    std::optional<collapse_sides> const sides = find_collapse_sides(state, event.edges);
    return sides.has_value() ? bear_collapse(state, layer, site, *sides) : bear_vertex_meeting(state, layer, site);
}

bool is_split_event(collision_event event)
{
    return event.type == collision_type::interior_against_exterior;
}

step_result<node_id> end_edge_at_position(solver_state& state, edge_id ending, vector2 position)
{
    return terminate_edges_at_point(state, std::array<edge_id, 1>{ending}, position);
}

std::array<bisection, 2> make_instigator_bisections(graph const& solved, resolution_site site, far_walls beyond)
{
    interior_edge const& instigator = get_interior_edge(solved, site.event.edges.instigator.value);
    return {bisection{.clockwise_parent = instigator.clockwise_parent,
                      .widdershins_parent = beyond.widdershins,
                      .source = site.node},
            bisection{.clockwise_parent = beyond.clockwise,
                      .widdershins_parent = instigator.widdershins_parent,
                      .source = site.node}};
}

step_result<std::vector<birth_token>> bear_collapse(solver_state& state, layer_links& layer, resolution_site site,
                                                    collapse_sides sides)
{
    accept_edges(state, std::array<edge_id, 2>{sides.widdershins.value, sides.clockwise.value});
    graph const& solved = state.graph;
    bisection const collapse{.clockwise_parent = get_interior_edge(solved, sides.clockwise.value).clockwise_parent,
                             .widdershins_parent =
                                 get_interior_edge(solved, sides.widdershins.value).widdershins_parent,
                             .source = site.node};
    step_result<birth_token> const linked = link_pair_collapse(state, layer, sides, collapse);
    if (std::holds_alternative<step_failure_kind>(linked))
    {
        return std::get<step_failure_kind>(linked);
    }
    return std::vector<birth_token>{std::get<birth_token>(linked)};
}

step_result<std::vector<birth_token>> bear_vertex_meeting(solver_state& state, layer_links& layer, resolution_site site)
{
    colliding_edges const pair = site.event.edges;
    accept_edges(state, std::array<edge_id, 2>{pair.instigator.value, pair.target.value});
    interior_edge const& target = get_interior_edge(state.graph, pair.target.value);
    std::array<bisection, 2> const born = make_instigator_bisections(
        state.graph, site, far_walls{.clockwise = target.clockwise_parent, .widdershins = target.widdershins_parent});
    std::array<birth_token, 2> const tokens = link_vertex_to_vertex(state, layer, pair, born);
    return std::vector<birth_token>{tokens[0], tokens[1]};
}

step_result<std::vector<birth_token>> bear_strike(solver_state& state, layer_links& layer, resolution_site site,
                                                  wavefront_segment segment)
{
    accept_edges(state, std::array<edge_id, 1>{site.event.edges.instigator.value});
    edge_id const wall = site.event.edges.target.value;
    std::array<bisection, 2> const born = make_instigator_bisections(
        state.graph, site,
        far_walls{.clockwise = clockwise_parent_id{wall}, .widdershins = widdershins_parent_id{wall}});
    split_strike const strike{
        .instigator = site.event.edges.instigator, .segment = segment, .position = site.event.position};
    std::array<birth_token, 2> const tokens = link_split(state, layer, strike, born);
    return std::vector<birth_token>{tokens[0], tokens[1]};
}
}

#include "fp_guard_end.h"
