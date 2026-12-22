#include "fp_guard.h"

#include "terminal_cases.h"

#include "arrival.h"
#include "arrivals.h"
#include "collision.h"
#include "collision_event.h"
#include "edge_queries.h"
#include "geometry_roles.h"
#include "graph_edits.h"
#include "ray.h"
#include "ray_intersection.h"
#include "skeleton_solver/element_ids.h"
#include "skeleton_solver/graph.h"
#include "skeleton_solver/vector2.h"
#include "solver_state.h"
#include "step_failure.h"
#include "terminal_ladder.h"
#include "terminal_solve.h"
#include "tolerance_constants.h"
#include "vector_math.h"
#include "wavefront_links.h"
#include "wavefront_member.h"

#include <array>
#include <cstddef>
#include <optional>
#include <span>
#include <variant>
#include <vector>

namespace skeleton_solver::detail
{
// The pairings of a triangle's three bisectors, in the order the handler collides them (TRIANGLE_INTERSECT_PAIRINGS).
inline constexpr std::array<std::array<std::size_t, 2>, 6> triangle_pairings{
    {{0, 1}, {1, 2}, {2, 0}, {1, 0}, {2, 1}, {0, 2}}};

[[nodiscard]] colliding_edges make_colliding_edges(std::array<edge_id, 2> ordered);
[[nodiscard]] bool is_snap_admissible(solver_state const& state, edge_id bisector, node_id candidate,
                                      ray_distance distance);
[[nodiscard]] std::optional<node_id> find_snap_target(solver_state const& state, edge_id bisector);
[[nodiscard]] bool try_snap_edge(solver_state& state, edge_id bisector); // tryAttachEdgeToNode
[[nodiscard]] bool snap_pair(solver_state& state,
                             std::array<edge_id, 2> pair); // resolveEdgesPointingAtNodes, the retry
void close_edges(solver_state& state, std::span<edge_id const> ids);
[[nodiscard]] std::optional<step_failure_kind> terminate_and_close(solver_state& state, std::span<edge_id const> ids,
                                                                   vector2 position);
[[nodiscard]] step_result<std::optional<collision_event>> find_best_pair_event(solver_state const& state,
                                                                               std::array<edge_id, 2> ordered);
[[nodiscard]] std::optional<step_failure_kind> handle_colliding_pair(solver_state& state, std::array<edge_id, 2> pair);
[[nodiscard]] std::optional<step_failure_kind> handle_unpriced_pair(solver_state& state, std::array<edge_id, 2> pair);
[[nodiscard]] std::optional<step_failure_kind> close_on_best_event(solver_state& state, std::array<edge_id, 2> pair,
                                                                   collision_event best);
[[nodiscard]] std::optional<step_failure_kind> climb_pair_ladder(solver_state& state, std::array<edge_id, 2> pair);
[[nodiscard]] priced_events price_triangle_pairings(solver_state const& state, std::array<edge_id, 3> triangle);
[[nodiscard]] std::optional<step_failure_kind> climb_triangle_ladder(solver_state& state,
                                                                     std::array<edge_id, 3> triangle);

std::optional<step_failure_kind> handle_pair(solver_state& state, std::array<edge_id, 2> pair)
{
    if (snap_pair(state, pair))
    {
        close_edges(state, pair);
        return std::nullopt;
    }
    ray const first = make_edge_ray(state.graph, pair[0]);
    ray const second = make_edge_ray(state.graph, pair[1]);
    intersection_kind const kind =
        intersect_rays(first, second, state.tolerances.lane, state.tolerances.resolution).kind;
    if (kind == intersection_kind::head_on)
    {
        cross_wire(state.graph, make_colliding_edges(pair));
        close_edges(state, pair);
        return std::nullopt;
    }
    if (kind == intersection_kind::identical_source)
    {
        return terminate_and_close(state, pair, get_source_position(state.graph, pair[0]));
    }
    return handle_colliding_pair(state, pair);
}

std::optional<step_failure_kind> handle_triangle(solver_state& state, std::array<edge_id, 3> triangle)
{
    std::optional<terminal_solution> const solved = solve_terminal_triangle(state.graph, triangle);
    if (solved.has_value())
    {
        return terminate_and_close(state, triangle, solved->position);
    }
    priced_events const priced = price_triangle_pairings(state, triangle);
    if (std::holds_alternative<step_failure_kind>(priced))
    {
        return std::get<step_failure_kind>(priced);
    }
    std::optional<collision_event> const best = find_best_collision(std::get<std::vector<collision_event>>(priced));
    if (best.has_value())
    {
        return terminate_and_close(state, triangle, best->position);
    }
    return climb_triangle_ladder(state, triangle);
}

colliding_edges make_colliding_edges(std::array<edge_id, 2> ordered)
{
    return colliding_edges{.instigator = instigator_id{ordered[0]}, .target = collision_target_id{ordered[1]}};
}

// A snap is a collision at `distance` along the ray: it may not precede the bisector's birth, and a node that is
// already dated must have the same moment.
bool is_snap_admissible(solver_state const& state, edge_id bisector, node_id candidate, ray_distance distance)
{
    simultaneity_window_length const window{held_simultaneity_window};
    arrival const snap = make_arrival(state.graph, bisector, distance);
    if (compare_arrivals(snap, make_birth_arrival(state.graph, bisector), window) == arrival_order::earlier)
    {
        return false;
    }
    std::optional<arrival> const dated = find_node_birth_arrival(state.graph, candidate);
    if (!dated.has_value())
    {
        return true;
    }
    return compare_arrivals(*dated, snap, window) == arrival_order::same;
}

// The nearest node but the bisector's source, which a snap may reach.
std::optional<node_id> find_snap_target(solver_state const& state, edge_id bisector)
{
    graph const& solved = state.graph;
    node_id const own_source = get_edge(solved, bisector).source;
    vector2 const source = get_source_position(solved, bisector);
    vector2 const basis = get_edge(solved, bisector).basis;
    std::optional<node_id> nearest;
    double nearest_distance = positive_infinity;
    for (std::size_t index = 0; index < solved.nodes.size(); ++index)
    {
        node_id const candidate{static_cast<int>(index)};
        vector2 const separation = subtract(solved.nodes[index].position, source);
        double const distance = size_of_vector(separation);
        bool const is_nearer_on_ray = candidate != own_source && distance > 0 && distance < nearest_distance
                                      && are_directions_same(separation, basis, point_on_ray_sine_bar);
        if (is_nearer_on_ray && is_snap_admissible(state, bisector, candidate, ray_distance{distance}))
        {
            nearest = candidate;
            nearest_distance = distance;
        }
    }
    return nearest;
}

bool try_snap_edge(solver_state& state, edge_id bisector)
{
    std::optional<node_id> const target = find_snap_target(state, bisector);
    if (!target.has_value())
    {
        return false;
    }
    get_edge(state.graph, bisector).target = *target;
    add_in_edge(get_node(state.graph, *target), bisector);
    return true;
}

// True where both edges snap, the one left being tried again as upstream does.
bool snap_pair(solver_state& state, std::array<edge_id, 2> pair)
{
    std::vector<edge_id> unresolved;
    for (edge_id const bisector : pair)
    {
        if (!try_snap_edge(state, bisector))
        {
            unresolved.push_back(bisector);
        }
    }
    if (unresolved.empty())
    {
        return true;
    }
    return unresolved.size() == 1 && try_snap_edge(state, unresolved.front());
}

void close_edges(solver_state& state, std::span<edge_id const> ids)
{
    accept_edges(state, ids);
    retire_bisectors(state, ids);
}

std::optional<step_failure_kind> terminate_and_close(solver_state& state, std::span<edge_id const> ids,
                                                     vector2 position)
{
    step_result<node_id> const terminated = terminate_edges_at_point(state, ids, position);
    if (std::holds_alternative<step_failure_kind>(terminated))
    {
        return std::get<step_failure_kind>(terminated);
    }
    close_edges(state, ids);
    return std::nullopt;
}

step_result<std::optional<collision_event>> find_best_pair_event(solver_state const& state,
                                                                 std::array<edge_id, 2> ordered)
{
    priced_events const priced = collide_interior_edges(state, make_colliding_edges(ordered));
    if (std::holds_alternative<step_failure_kind>(priced))
    {
        return std::get<step_failure_kind>(priced);
    }
    return find_best_collision(std::get<std::vector<collision_event>>(priced));
}

std::optional<step_failure_kind> handle_colliding_pair(solver_state& state, std::array<edge_id, 2> pair)
{
    step_result<std::optional<collision_event>> const forward = find_best_pair_event(state, pair);
    if (std::holds_alternative<step_failure_kind>(forward))
    {
        return std::get<step_failure_kind>(forward);
    }
    auto const& best = std::get<std::optional<collision_event>>(forward);
    if (best.has_value())
    {
        return close_on_best_event(state, pair, *best);
    }
    return handle_unpriced_pair(state, pair);
}

// 'co-linear-from-2' defers to the other edge's pass, which this base case honours by the reverse ordering.
std::optional<step_failure_kind> handle_unpriced_pair(solver_state& state, std::array<edge_id, 2> pair)
{
    std::optional<closure_position> const closure = find_degenerate_closure(state, pair);
    if (closure.has_value())
    {
        return apply_closure(state, pair, *closure);
    }
    step_result<std::optional<collision_event>> const reversed =
        find_best_pair_event(state, std::array<edge_id, 2>{pair[1], pair[0]});
    if (std::holds_alternative<step_failure_kind>(reversed))
    {
        return std::get<step_failure_kind>(reversed);
    }
    auto const& best = std::get<std::optional<collision_event>>(reversed);
    if (best.has_value())
    {
        return close_on_best_event(state, pair, *best);
    }
    return climb_pair_ladder(state, pair);
}

// A co-linear same-direction pair closes on its leading source, the second's where it lies ahead of the first's.
std::optional<step_failure_kind> close_on_best_event(solver_state& state, std::array<edge_id, 2> pair,
                                                     collision_event best)
{
    if (best.intersection != intersection_kind::co_linear_from_1)
    {
        return terminate_and_close(state, pair, best.position);
    }
    vector2 const separation =
        subtract(get_source_position(state.graph, pair[1]), get_source_position(state.graph, pair[0]));
    edge_id const leading = dot(separation, get_edge(state.graph, pair[0]).basis) > 0 ? pair[1] : pair[0];
    return apply_closure(state, pair, closure_position{get_source_position(state.graph, leading)});
}

std::optional<step_failure_kind> climb_pair_ladder(solver_state& state, std::array<edge_id, 2> pair)
{
    std::optional<terminal_rung> const rung = climb_terminal_ladder(state, pair);
    if (!rung.has_value())
    {
        return step_failure_kind::no_pair_event;
    }
    if (std::holds_alternative<closure_position>(*rung))
    {
        return apply_closure(state, pair, std::get<closure_position>(*rung));
    }
    cross_wire(state.graph, std::get<colliding_edges>(*rung));
    close_edges(state, pair);
    return std::nullopt;
}

priced_events price_triangle_pairings(solver_state const& state, std::array<edge_id, 3> triangle)
{
    std::vector<collision_event> events;
    for (std::array<std::size_t, 2> const& pairing : triangle_pairings)
    {
        priced_events const priced = collide_interior_edges(
            state, make_colliding_edges(std::array<edge_id, 2>{triangle[pairing[0]], triangle[pairing[1]]}));
        if (std::holds_alternative<step_failure_kind>(priced))
        {
            return priced;
        }
        auto const& found = std::get<std::vector<collision_event>>(priced);
        events.insert(events.end(), found.begin(), found.end());
    }
    return events;
}

// The completion is priced head-on and the whole triangle terminates at that event's point.
std::optional<step_failure_kind> climb_triangle_ladder(solver_state& state, std::array<edge_id, 3> triangle)
{
    std::optional<terminal_rung> const rung = climb_terminal_ladder(state, triangle);
    if (!rung.has_value())
    {
        return step_failure_kind::no_triangle_event;
    }
    if (std::holds_alternative<closure_position>(*rung))
    {
        return apply_closure(state, triangle, std::get<closure_position>(*rung));
    }
    collision_event const event = price_head_on_pair(state, std::get<colliding_edges>(*rung));
    return terminate_and_close(state, triangle, event.position);
}
}

#include "fp_guard_end.h"
