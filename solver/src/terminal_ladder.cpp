#include "fp_guard.h"

#include "terminal_ladder.h"

#include "arrival.h"
#include "arrivals.h"
#include "collision_event.h"
#include "edge_queries.h"
#include "geometry_roles.h"
#include "graph_edits.h"
#include "ray.h"
#include "ray_intersection.h"
#include "skeleton_solver/diagnostic.h"
#include "skeleton_solver/element_ids.h"
#include "skeleton_solver/graph.h"
#include "skeleton_solver/vector2.h"
#include "solver_state.h"
#include "step_failure.h"
#include "tolerance_constants.h"
#include "vector_math.h"
#include "wavefront_links.h"
#include "wavefront_member.h"

#include <algorithm>
#include <cstddef>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace skeleton_solver::detail
{
inline constexpr std::string_view coaxial_completion_sentence =
    "A sub-polygon with live edges produced no event and no closure; it was completed by pricing its pair of least "
    "symmetric lateral offset as head-on.";

// One anti-parallel, pointing-together pair, with the symmetric lateral offset that priced it.
struct coaxial_completion
{
    colliding_edges edges;
    double offset;
};

[[nodiscard]] bool does_anchor_lie_on_ray(separation_vector separation, ray_basis basis,
                                          coaxiality_floor_length lane); // anchorLiesOnRay
[[nodiscard]] std::optional<arrival> find_arrival_at_anchor(solver_state const& state, edge_id bisector,
                                                            edge_id anchor);
[[nodiscard]] std::optional<std::vector<arrival>> find_arrivals_at_anchor(solver_state const& state,
                                                                          std::span<edge_id const> ids, edge_id anchor);
[[nodiscard]] bool are_arrivals_simultaneous(std::span<arrival const> arrivals);
[[nodiscard]] std::optional<closure_position> find_closure(solver_state const& state, std::span<edge_id const> ids);
[[nodiscard]] std::optional<closure_position>
find_parallel_closure(solver_state const& state,
                      std::span<edge_id const> ids); // solveParallelClosure
[[nodiscard]] std::vector<vector2> read_bases(graph const& solved, std::span<edge_id const> ids);
[[nodiscard]] std::vector<vector2> read_parent_bases(graph const& solved, std::span<edge_id const> ids);
[[nodiscard]] bool are_all_parallel(std::span<vector2 const> bases, sine_bar resolution);
[[nodiscard]] bool is_parallel_to_later(std::span<vector2 const> bases, std::size_t index, sine_bar resolution);
[[nodiscard]] bool does_anti_parallel_arm_admit(solver_state const& state, std::span<edge_id const> ids,
                                                std::span<vector2 const> bases); // antiParallelArmAdmits
[[nodiscard]] bool is_head_on_with_later(solver_state const& state, std::span<edge_id const> ids,
                                         std::span<vector2 const> bases, std::size_t index);
[[nodiscard]] std::optional<edge_id> find_leading_anchor(solver_state const& state, std::span<edge_id const> ids,
                                                         std::span<vector2 const> bases);
[[nodiscard]] bool does_anchor_lead(graph const& solved, std::span<edge_id const> ids, std::span<vector2 const> bases,
                                    std::size_t anchor_index);
[[nodiscard]] std::optional<coaxial_completion> find_coaxial_completion(solver_state const& state,
                                                                        std::span<edge_id const> ids);
[[nodiscard]] std::optional<coaxial_completion> price_coaxial_pair(solver_state const& state, edge_id first,
                                                                   edge_id second);
[[nodiscard]] std::optional<coaxial_completion> prefer_least_offset(std::optional<coaxial_completion> best,
                                                                    std::optional<coaxial_completion> candidate);
[[nodiscard]] std::vector<edge_id> find_unresolved(graph const& solved, std::span<edge_id const> ids);
void cull_self_loops(graph& solved, std::span<edge_id const> ids);
void add_parent_once(std::vector<exterior_id>& parents, exterior_id parent);

std::vector<exterior_id> find_distinct_parents(graph const& solved, std::span<edge_id const> ids)
{
    std::vector<exterior_id> parents;
    for (edge_id const id : ids)
    {
        add_parent_once(parents, get_clockwise_parent(solved, id));
        add_parent_once(parents, get_widdershins_parent(solved, id));
    }
    return parents;
}

std::optional<closure_position> find_degenerate_closure(solver_state const& state, std::span<edge_id const> ids)
{
    for (edge_id const anchor : ids)
    {
        std::optional<std::vector<arrival>> const arrivals = find_arrivals_at_anchor(state, ids, anchor);
        if (arrivals.has_value() && are_arrivals_simultaneous(*arrivals))
        {
            return closure_position{get_source_position(state.graph, anchor)};
        }
    }
    return std::nullopt;
}

std::optional<terminal_rung> climb_terminal_ladder(solver_state& state, std::span<edge_id const> ids)
{
    std::optional<closure_position> const closure = find_closure(state, ids);
    if (closure.has_value())
    {
        return terminal_rung{*closure};
    }
    std::optional<coaxial_completion> const completion = find_coaxial_completion(state, ids);
    if (completion.has_value())
    {
        state.diagnostics.push_back(diagnostic{.kind = diagnostic_kind::coaxial_completion,
                                               .detail = std::string{coaxial_completion_sentence},
                                               .causality = std::nullopt});
        return terminal_rung{completion->edges};
    }
    return std::nullopt;
}

std::optional<step_failure_kind> apply_closure(solver_state& state, std::span<edge_id const> ids, closure_position at)
{
    // The edits below grow the nodes' edge lists, which `ids` may span.
    std::vector<edge_id> const closing{ids.begin(), ids.end()};
    std::vector<edge_id> const unresolved = find_unresolved(state.graph, closing);
    if (!unresolved.empty())
    {
        step_result<node_id> const terminated = terminate_edges_at_point(state, unresolved, at.value);
        if (std::holds_alternative<step_failure_kind>(terminated))
        {
            return std::get<step_failure_kind>(terminated);
        }
    }
    cull_self_loops(state.graph, closing);
    accept_edges(state, closing);
    retire_bisectors(state, closing);
    return std::nullopt;
}

void add_parent_once(std::vector<exterior_id>& parents, exterior_id parent)
{
    if (std::ranges::find(parents, parent) == parents.end())
    {
        parents.push_back(parent);
    }
}

bool does_anchor_lie_on_ray(separation_vector separation, ray_basis basis, coaxiality_floor_length lane)
{
    return dot(separation.value, basis.value) > 0 && compute_lateral_offset(separation, basis) < lane.value;
}

std::optional<arrival> find_arrival_at_anchor(solver_state const& state, edge_id bisector, edge_id anchor)
{
    ray const bisector_ray = make_edge_ray(state.graph, bisector);
    arrival const birth = make_birth_arrival(state.graph, bisector);
    vector2 const separation = subtract(get_source_position(state.graph, anchor), bisector_ray.source.value);
    double const distance = size_of_vector(separation);
    // EXACT: every ray source is a stored node position, so an edge sourced at the anchor has a separation of 0.
    bool const is_at_anchor = bisector.value == anchor.value || distance == 0;
    if (is_at_anchor)
    {
        return birth;
    }
    if (!does_anchor_lie_on_ray(separation_vector{separation}, bisector_ray.basis, state.tolerances.lane))
    {
        return std::nullopt;
    }
    arrival const reached = make_arrival(state.graph, bisector, ray_distance{distance});
    if (compare_arrivals(reached, birth, simultaneity_window_length{held_simultaneity_window})
        == arrival_order::earlier)
    {
        return std::nullopt;
    }
    return reached;
}

std::optional<std::vector<arrival>> find_arrivals_at_anchor(solver_state const& state, std::span<edge_id const> ids,
                                                            edge_id anchor)
{
    std::vector<arrival> arrivals;
    for (edge_id const bisector : ids)
    {
        std::optional<arrival> const found = find_arrival_at_anchor(state, bisector, anchor);
        if (!found.has_value())
        {
            return std::nullopt;
        }
        arrivals.push_back(*found);
    }
    return arrivals;
}

// Anchored on the first arrival, each compared with that one and never chained.
bool are_arrivals_simultaneous(std::span<arrival const> arrivals)
{
    for (std::size_t index = 0; index < arrivals.size(); ++index)
    {
        arrival_order const order =
            compare_arrivals(arrivals[index], arrivals.front(), simultaneity_window_length{held_simultaneity_window});
        if (order != arrival_order::same)
        {
            return false;
        }
    }
    return true;
}

std::optional<closure_position> find_closure(solver_state const& state, std::span<edge_id const> ids)
{
    std::optional<closure_position> const degenerate = find_degenerate_closure(state, ids);
    if (degenerate.has_value())
    {
        return degenerate;
    }
    return find_parallel_closure(state, ids);
}

std::optional<closure_position> find_parallel_closure(solver_state const& state, std::span<edge_id const> ids)
{
    std::vector<vector2> const parent_bases = read_parent_bases(state.graph, ids);
    if (!are_all_parallel(parent_bases, state.tolerances.resolution))
    {
        return std::nullopt;
    }
    std::vector<vector2> const bases = read_bases(state.graph, ids);
    if (!are_all_parallel(bases, state.tolerances.resolution))
    {
        return std::nullopt;
    }
    if (!does_anti_parallel_arm_admit(state, ids, bases))
    {
        return std::nullopt;
    }
    std::optional<edge_id> const leading = find_leading_anchor(state, ids, bases);
    if (!leading.has_value())
    {
        return std::nullopt;
    }
    return closure_position{get_source_position(state.graph, *leading)};
}

std::vector<vector2> read_bases(graph const& solved, std::span<edge_id const> ids)
{
    std::vector<vector2> bases;
    for (edge_id const id : ids)
    {
        bases.push_back(get_edge(solved, id).basis);
    }
    return bases;
}

std::vector<vector2> read_parent_bases(graph const& solved, std::span<edge_id const> ids)
{
    std::vector<vector2> bases;
    for (exterior_id const parent : find_distinct_parents(solved, ids))
    {
        bases.push_back(get_edge(solved, to_edge_id(parent)).basis);
    }
    return bases;
}

bool are_all_parallel(std::span<vector2 const> bases, sine_bar resolution)
{
    for (std::size_t index = 0; index < bases.size(); ++index)
    {
        if (!is_parallel_to_later(bases, index, resolution))
        {
            return false;
        }
    }
    return true;
}

bool is_parallel_to_later(std::span<vector2 const> bases, std::size_t index, sine_bar resolution)
{
    for (std::size_t later = index + 1; later < bases.size(); ++later)
    {
        if (!is_sine_below(bases[index], bases[later], resolution))
        {
            return false;
        }
    }
    return true;
}

bool does_anti_parallel_arm_admit(solver_state const& state, std::span<edge_id const> ids,
                                  std::span<vector2 const> bases)
{
    for (std::size_t index = 0; index < ids.size(); ++index)
    {
        if (is_head_on_with_later(state, ids, bases, index))
        {
            return false;
        }
    }
    return true;
}

bool is_head_on_with_later(solver_state const& state, std::span<edge_id const> ids, std::span<vector2 const> bases,
                           std::size_t index)
{
    for (std::size_t later = index + 1; later < ids.size(); ++later)
    {
        if (dot(bases[index], bases[later]) > 0)
        {
            continue;
        }
        ray_intersection const priced =
            intersect_rays(make_edge_ray(state.graph, ids[index]), make_edge_ray(state.graph, ids[later]),
                           state.tolerances.lane, state.tolerances.resolution);
        if (priced.kind == intersection_kind::head_on)
        {
            return true;
        }
    }
    return false;
}

// Of the sources every other live edge reaches forward, the lowest id, as the partition's order is not the edges'.
std::optional<edge_id> find_leading_anchor(solver_state const& state, std::span<edge_id const> ids,
                                           std::span<vector2 const> bases)
{
    std::optional<edge_id> leading;
    for (std::size_t index = 0; index < ids.size(); ++index)
    {
        bool const is_lower = !leading.has_value() || ids[index].value < leading->value;
        if (does_anchor_lead(state.graph, ids, bases, index) && is_lower)
        {
            leading = ids[index];
        }
    }
    return leading;
}

bool does_anchor_lead(graph const& solved, std::span<edge_id const> ids, std::span<vector2 const> bases,
                      std::size_t anchor_index)
{
    vector2 const anchor_position = get_source_position(solved, ids[anchor_index]);
    for (std::size_t index = 0; index < ids.size(); ++index)
    {
        bool const is_reached_forward =
            ids[index].value == ids[anchor_index].value
            || dot(subtract(anchor_position, get_source_position(solved, ids[index])), bases[index]) > 0;
        if (!is_reached_forward)
        {
            return false;
        }
    }
    return true;
}

std::optional<coaxial_completion> find_coaxial_completion(solver_state const& state, std::span<edge_id const> ids)
{
    std::optional<coaxial_completion> best;
    for (std::size_t index = 0; index < ids.size(); ++index)
    {
        for (std::size_t later = index + 1; later < ids.size(); ++later)
        {
            best = prefer_least_offset(best, price_coaxial_pair(state, ids[index], ids[later]));
        }
    }
    return best;
}

std::optional<coaxial_completion> price_coaxial_pair(solver_state const& state, edge_id first, edge_id second)
{
    ray const first_ray = make_edge_ray(state.graph, first);
    ray const second_ray = make_edge_ray(state.graph, second);
    vector2 const first_basis = first_ray.basis.value;
    vector2 const second_basis = second_ray.basis.value;
    if (!is_sine_below(first_basis, second_basis, state.tolerances.resolution) || dot(first_basis, second_basis) >= 0)
    {
        return std::nullopt;
    }
    vector2 const separation = subtract(second_ray.source.value, first_ray.source.value);
    bool const is_pointing_together = dot(separation, first_basis) > 0 && dot(negate(separation), second_basis) > 0;
    if (!is_pointing_together)
    {
        return std::nullopt;
    }
    return coaxial_completion{
        .edges = colliding_edges{.instigator = instigator_id{first}, .target = collision_target_id{second}},
        .offset = compute_symmetric_lateral_offset(separation_vector{separation}, ray_basis{first_basis},
                                                   ray_basis{second_basis})};
}

// The first of equal offsets stays, and a NaN offset never replaces one.
std::optional<coaxial_completion> prefer_least_offset(std::optional<coaxial_completion> best,
                                                      std::optional<coaxial_completion> candidate)
{
    if (!candidate.has_value())
    {
        return best;
    }
    if (!best.has_value() || candidate->offset < best->offset)
    {
        return candidate;
    }
    return best;
}

std::vector<edge_id> find_unresolved(graph const& solved, std::span<edge_id const> ids)
{
    std::vector<edge_id> unresolved;
    for (edge_id const id : ids)
    {
        if (!get_edge(solved, id).target.has_value())
        {
            unresolved.push_back(id);
        }
    }
    return unresolved;
}

void cull_self_loops(graph& solved, std::span<edge_id const> ids)
{
    for (edge_id const id : ids)
    {
        edge const& closing = get_edge(solved, id);
        if (closing.target == closing.source)
        {
            get_editable_interior_edge(solved, id).culled = true;
        }
    }
}
}

#include "fp_guard_end.h"
