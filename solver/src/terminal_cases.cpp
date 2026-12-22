#include "fp_guard.h"

#include "terminal_cases.h"

#include "collision.h"
#include "collision_event.h"
#include "edge_queries.h"
#include "edge_ray_intersection.h"
#include "graph_edits.h"
#include "pair_snap.h"
#include "ray_intersection.h"
#include "skeleton_solver/element_ids.h"
#include "skeleton_solver/graph.h"
#include "skeleton_solver/vector2.h"
#include "solver_state.h"
#include "step_failure.h"
#include "terminal_ladder.h"
#include "terminal_solve.h"
#include "vector_math.h"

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

enum class ordering_outcome { closed, unpriced };

[[nodiscard]] std::optional<step_failure_kind> terminate_and_close(solver_state& state, std::span<edge_id const> ids,
                                                                   vector2 position);
[[nodiscard]] step_result<std::optional<collision_event>> find_best_event(priced_events const& priced);
[[nodiscard]] std::optional<step_failure_kind> handle_colliding_pair(solver_state& state, std::array<edge_id, 2> pair);
[[nodiscard]] std::optional<step_failure_kind> handle_unpriced_pair(solver_state& state, std::array<edge_id, 2> pair);
// Prices `ordering` and, where it has a best event, closes `pair` on it.
[[nodiscard]] step_result<ordering_outcome> close_on_ordering(solver_state& state, std::array<edge_id, 2> pair,
                                                              colliding_edges ordering);
[[nodiscard]] std::optional<step_failure_kind> close_on_best_event(solver_state& state, std::array<edge_id, 2> pair,
                                                                   collision_event best);
[[nodiscard]] edge_id find_leading_source(solver_state const& state, std::array<edge_id, 2> pair);
// The ladder, a closure applied: what is left to do is the completion's pair, and `unmet` is what no rung gives.
[[nodiscard]] step_result<std::optional<colliding_edges>>
climb_to_completion(solver_state& state, std::span<edge_id const> ids, step_failure_kind unmet);
[[nodiscard]] std::optional<step_failure_kind> climb_pair_ladder(solver_state& state, std::array<edge_id, 2> pair);
[[nodiscard]] priced_events price_triangle_pairings(solver_state const& state, std::array<edge_id, 3> triangle);
[[nodiscard]] std::optional<step_failure_kind> climb_triangle_ladder(solver_state& state,
                                                                     std::array<edge_id, 3> triangle);

std::optional<step_failure_kind> handle_pair(solver_state& state, std::array<edge_id, 2> pair)
{
    if (snap_pair(state, pair) == snap_outcome::both_snapped)
    {
        close_edges(state, pair);
        return std::nullopt;
    }
    intersection_kind const kind = intersect_edge_rays(state, pair).kind;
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
    step_result<std::optional<collision_event>> const priced =
        find_best_event(price_triangle_pairings(state, triangle));
    if (std::holds_alternative<step_failure_kind>(priced))
    {
        return std::get<step_failure_kind>(priced);
    }
    auto const& best = std::get<std::optional<collision_event>>(priced);
    if (best.has_value())
    {
        return terminate_and_close(state, triangle, best->position);
    }
    return climb_triangle_ladder(state, triangle);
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

step_result<std::optional<collision_event>> find_best_event(priced_events const& priced)
{
    if (std::holds_alternative<step_failure_kind>(priced))
    {
        return std::get<step_failure_kind>(priced);
    }
    return find_best_collision(std::get<std::vector<collision_event>>(priced));
}

std::optional<step_failure_kind> handle_colliding_pair(solver_state& state, std::array<edge_id, 2> pair)
{
    step_result<ordering_outcome> const forward = close_on_ordering(state, pair, make_colliding_edges(pair));
    if (std::holds_alternative<step_failure_kind>(forward))
    {
        return std::get<step_failure_kind>(forward);
    }
    if (std::get<ordering_outcome>(forward) == ordering_outcome::closed)
    {
        return std::nullopt;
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
    step_result<ordering_outcome> const reversed =
        close_on_ordering(state, pair, make_colliding_edges(std::array<edge_id, 2>{pair[1], pair[0]}));
    if (std::holds_alternative<step_failure_kind>(reversed))
    {
        return std::get<step_failure_kind>(reversed);
    }
    if (std::get<ordering_outcome>(reversed) == ordering_outcome::closed)
    {
        return std::nullopt;
    }
    return climb_pair_ladder(state, pair);
}

step_result<ordering_outcome> close_on_ordering(solver_state& state, std::array<edge_id, 2> pair,
                                                colliding_edges ordering)
{
    step_result<std::optional<collision_event>> const priced = find_best_event(collide_interior_edges(state, ordering));
    if (std::holds_alternative<step_failure_kind>(priced))
    {
        return std::get<step_failure_kind>(priced);
    }
    auto const& best = std::get<std::optional<collision_event>>(priced);
    if (!best.has_value())
    {
        return ordering_outcome::unpriced;
    }
    std::optional<step_failure_kind> const failure = close_on_best_event(state, pair, *best);
    if (failure.has_value())
    {
        return *failure;
    }
    return ordering_outcome::closed;
}

std::optional<step_failure_kind> close_on_best_event(solver_state& state, std::array<edge_id, 2> pair,
                                                     collision_event best)
{
    if (best.intersection != intersection_kind::co_linear_from_1)
    {
        return terminate_and_close(state, pair, best.position);
    }
    edge_id const leading = find_leading_source(state, pair);
    return apply_closure(state, pair, closure_position{get_source_position(state.graph, leading)});
}

// The second's where it lies ahead of the first's along the first's basis.
edge_id find_leading_source(solver_state const& state, std::array<edge_id, 2> pair)
{
    vector2 const separation =
        subtract(get_source_position(state.graph, pair[1]), get_source_position(state.graph, pair[0]));
    return dot(separation, get_edge(state.graph, pair[0]).basis) > 0 ? pair[1] : pair[0];
}

step_result<std::optional<colliding_edges>> climb_to_completion(solver_state& state, std::span<edge_id const> ids,
                                                                step_failure_kind unmet)
{
    std::optional<terminal_rung> const rung = climb_terminal_ladder(state, ids);
    if (!rung.has_value())
    {
        return unmet;
    }
    if (std::holds_alternative<colliding_edges>(*rung))
    {
        return std::optional<colliding_edges>{std::get<colliding_edges>(*rung)};
    }
    std::optional<step_failure_kind> const failure = apply_closure(state, ids, std::get<closure_position>(*rung));
    if (failure.has_value())
    {
        return *failure;
    }
    return std::optional<colliding_edges>{};
}

std::optional<step_failure_kind> climb_pair_ladder(solver_state& state, std::array<edge_id, 2> pair)
{
    step_result<std::optional<colliding_edges>> const climbed =
        climb_to_completion(state, pair, step_failure_kind::no_pair_event);
    if (std::holds_alternative<step_failure_kind>(climbed))
    {
        return std::get<step_failure_kind>(climbed);
    }
    auto const& completion = std::get<std::optional<colliding_edges>>(climbed);
    if (completion.has_value())
    {
        cross_wire(state.graph, *completion);
        close_edges(state, pair);
    }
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

std::optional<step_failure_kind> climb_triangle_ladder(solver_state& state, std::array<edge_id, 3> triangle)
{
    step_result<std::optional<colliding_edges>> const climbed =
        climb_to_completion(state, triangle, step_failure_kind::no_triangle_event);
    if (std::holds_alternative<step_failure_kind>(climbed))
    {
        return std::get<step_failure_kind>(climbed);
    }
    auto const& completion = std::get<std::optional<colliding_edges>>(climbed);
    if (!completion.has_value())
    {
        return std::nullopt;
    }
    return terminate_and_close(state, triangle, price_head_on_pair(state, *completion).position);
}
}

#include "fp_guard_end.h"
