#include "fp_guard.h"

#include "bisection.h"

#include "arrivals.h"
#include "edge_queries.h"
#include "exterior_graph.h"
#include "geometry_roles.h"
#include "number_semantics.h"
#include "ray.h"
#include "ray_intersection.h"
#include "skeleton_solver/element_ids.h"
#include "skeleton_solver/graph.h"
#include "skeleton_solver/vector2.h"
#include "solver_state.h"
#include "step_failure.h"
#include "tolerance_constants.h"
#include "vector_math.h"
#include "wavefront_links.h"

#include <optional>
#include <vector>

namespace skeleton_solver::detail
{
[[nodiscard]] edge_id add_bisector_edge(solver_state& state, bisection born);
[[nodiscard]] vector2 make_bisector_basis(solver_state const& state, bisection born);
// ensureBisectionIsInterior
[[nodiscard]] vector2 orient_by_parents(clockwise_basis clockwise, widdershins_basis widdershins,
                                        bisector_basis bisected, sine_bar resolution);
void bound_by_walls(solver_state& state, edge_id bisector);
[[nodiscard]] std::optional<offset_time> find_wall_bound(solver_state const& state, edge_id bisector, exterior_id wall);
[[nodiscard]] bool is_ahead_on_both(ray_intersection hit);
// solver-context.ts updateMaxOffset: a time below zero is ignored, and otherwise the minimum is kept, so zero and NaN
// can be stored.
void update_max_offset(interior_edge& bisector, offset_time time);

void initialise_wavefront(solver_state& state)
{
    std::vector<edge_id> bisector_at_node;
    for (auto const& each : state.graph.loops)
    {
        for (int local = 0; local < each.count; ++local)
        {
            exterior_id const clockwise_wall{each.start.value + local};
            exterior_id const widdershins_wall =
                get_adjacent_exterior_edge(state.graph, clockwise_wall, ring_direction::widdershins);
            bisector_at_node.push_back(create_bisector(
                state, bisection{.clockwise_parent = clockwise_parent_id{to_edge_id(clockwise_wall)},
                                 .widdershins_parent = widdershins_parent_id{to_edge_id(widdershins_wall)},
                                 .source = to_node_id(clockwise_wall)}));
        }
    }
    link_initial_rings(state, bisector_at_node);
}

edge_id create_bisector(solver_state& state, bisection born)
{
    edge_id const id = add_bisector_edge(state, born);
    state.accepted.resize(state.graph.edges.size(), false);
    state.wavefront.resize(state.graph.edges.size());
    bound_by_walls(state, id);
    return id;
}

step_result<edge_id> bear_bisector(solver_state& state, bisection born)
{
    bool const has_accepted_parent =
        is_accepted(state, born.clockwise_parent.value) || is_accepted(state, born.widdershins_parent.value);
    if (has_accepted_parent)
    {
        return step_failure_kind::accepted_parent;
    }
    return create_bisector(state, born);
}

edge_id add_bisector_edge(solver_state& state, bisection born)
{
    graph& solved = state.graph;
    edge_id const id{static_cast<int>(solved.edges.size())};
    vector2 const basis = make_bisector_basis(state, born);
    solved.interior_edges.push_back(interior_edge{.edge_id = id,
                                                  .clockwise_parent = born.clockwise_parent,
                                                  .widdershins_parent = born.widdershins_parent,
                                                  .length = skeleton_solver::length{largest_finite_double},
                                                  .max_offset = std::nullopt,
                                                  .culled = false});
    solved.edges.push_back(skeleton_solver::edge{.source = born.source, .target = std::nullopt, .basis = basis});
    get_node(solved, born.source).out_edges.value.push_back(id);
    return id;
}

vector2 make_bisector_basis(solver_state const& state, bisection born)
{
    graph const& solved = state.graph;
    clockwise_basis const clockwise{get_edge(solved, born.clockwise_parent.value).basis};
    widdershins_basis const widdershins{get_edge(solved, born.widdershins_parent.value).basis};
    widdershins_basis const negated_widdershins{negate(widdershins.value)};
    vector2 const bisected = make_weighted_bisected_basis(
        clockwise, negated_widdershins,
        clockwise_weight{get_weight(solved, to_exterior_id(born.clockwise_parent.value))},
        widdershins_weight{get_weight(solved, to_exterior_id(born.widdershins_parent.value))});
    double const rate = cross(bisected, clockwise.value);
    bool const is_rate_zero = is_sine_below(bisected, clockwise.value, zero_rate_sine_bar);
    if (is_rate_zero)
    {
        return orient_by_parents(clockwise, widdershins, bisector_basis{bisected}, state.tolerances.resolution);
    }
    return rate < 0 ? negate(bisected) : bisected;
}

vector2 orient_by_parents(clockwise_basis clockwise, widdershins_basis widdershins, bisector_basis bisected,
                          sine_bar resolution)
{
    double const turn = cross(clockwise.value, widdershins.value);
    bool const is_straight = is_sine_below(clockwise.value, widdershins.value, resolution);
    return turn < 0 && !is_straight ? negate(bisected.value) : bisected.value;
}

void bound_by_walls(solver_state& state, edge_id bisector)
{
    exterior_id const clockwise_parent = get_clockwise_parent(state.graph, bisector);
    exterior_id const widdershins_parent = get_widdershins_parent(state.graph, bisector);
    for (int index = 0; index < state.graph.num_exterior_nodes; ++index)
    {
        exterior_id const wall{index};
        bool const is_parent = wall == clockwise_parent || wall == widdershins_parent;
        std::optional<offset_time> const bound = is_parent ? std::nullopt : find_wall_bound(state, bisector, wall);
        if (bound.has_value())
        {
            update_max_offset(get_interior_edge(state.graph, bisector), *bound);
        }
    }
}

std::optional<offset_time> find_wall_bound(solver_state const& state, edge_id bisector, exterior_id wall)
{
    graph const& solved = state.graph;
    edge_id const wall_edge = to_edge_id(wall);
    ray const bisector_ray = make_edge_ray(solved, bisector);
    ray_intersection const from_source = intersect_rays(bisector_ray, make_edge_ray(solved, wall_edge),
                                                        state.tolerances.lane, state.tolerances.resolution);
    // The walls of a solver-built graph all have a target (SSC.D262), so the guard is unreachable; upstream asserts it.
    std::optional<node_id> const target = get_edge(solved, wall_edge).target;
    if (!is_ahead_on_both(from_source) || !target.has_value())
    {
        return std::nullopt;
    }
    ray const from_target{.source = ray_source{get_node(solved, *target).position},
                          .basis = ray_basis{negate(get_edge(solved, wall_edge).basis)}};
    ray_intersection const from_end =
        intersect_rays(bisector_ray, from_target, state.tolerances.lane, state.tolerances.resolution);
    if (!is_ahead_on_both(from_end))
    {
        return std::nullopt;
    }
    return offset_time{get_time(make_arrival(solved, bisector, ray_distance{from_source.first.value}))};
}

bool is_ahead_on_both(ray_intersection hit)
{
    return hit.first.value > 0 && hit.second.value > 0;
}

void update_max_offset(interior_edge& bisector, offset_time time)
{
    if (time.value < 0)
    {
        return;
    }
    double const held = bisector.max_offset.value_or(time).value;
    bisector.max_offset = offset_time{minimum(held, time.value)};
}
}

#include "fp_guard_end.h"
