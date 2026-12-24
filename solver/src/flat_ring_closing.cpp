#include "fp_guard.h"

#include "bisection.h"
#include "collision_handling.h"
#include "edge_queries.h"
#include "flat_rings.h"
#include "graph_edits.h"
#include "membership.h"
#include "ring_components.h"
#include "skeleton_solver/element_ids.h"
#include "skeleton_solver/graph.h"
#include "skeleton_solver/vector2.h"
#include "solver_state.h"
#include "step_failure.h"
#include "wavefront_links.h"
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
[[nodiscard]] step_result<std::vector<flat_ring_plan>>
find_flat_ring_plans(solver_state const& state, std::span<wavefront_ring const> rings, layer_reading const& at);
[[nodiscard]] std::optional<edge_id> find_first_newborn(flat_ring_plan const& plan, plan_node node,
                                                        newborn_ids const& newborn);
[[nodiscard]] step_result<std::vector<node_id>> place_plan_nodes(solver_state& state, flat_ring_plan const& plan,
                                                                 newborn_ids const& newborn);
[[nodiscard]] vector2 get_plan_node_position(graph const& solved, std::span<node_id const> node_ids, plan_node node);
[[nodiscard]] plan_node find_member_end(flat_ring_plan const& plan, std::size_t index);
void cull_if_ended_at_source(solver_state& state, edge_id id);
[[nodiscard]] std::optional<step_failure_kind> end_members(solver_state& state, flat_ring_plan const& plan,
                                                           std::span<node_id const> node_ids);
[[nodiscard]] step_result<std::vector<edge_id>> bear_ridges(solver_state& state, ridge_stretches const& ridges,
                                                            std::span<node_id const> node_ids);
[[nodiscard]] std::optional<step_failure_kind> close_flat_ring(solver_state& state, flat_ring_plan const& plan,
                                                               newborn_ids const& newborn); // closeFlatRing

step_result<std::vector<edge_id>> close_flat_rings(solver_state& state, std::span<wavefront_ring const> rings,
                                                   layer_reading const& at)
{
    step_result<std::vector<flat_ring_plan>> const planned = find_flat_ring_plans(state, rings, at);
    if (std::holds_alternative<step_failure_kind>(planned))
    {
        return std::get<step_failure_kind>(planned);
    }
    std::vector<edge_id> closed;
    for (flat_ring_plan const& plan : std::get<std::vector<flat_ring_plan>>(planned))
    {
        std::optional<step_failure_kind> const failed = close_flat_ring(state, plan, at.newborn);
        if (failed.has_value())
        {
            return *failed;
        }
        closed.insert(closed.end(), plan.ring.value.begin(), plan.ring.value.end());
    }
    return closed;
}

// A candidate is a ring of three members or more whose polygon is degenerate; the first that fails refuses the step.
step_result<std::vector<flat_ring_plan>>
find_flat_ring_plans(solver_state const& state, std::span<wavefront_ring const> rings, layer_reading const& at)
{
    std::vector<flat_ring_plan> plans;
    for (wavefront_ring const& ring : rings)
    {
        if (ring.value.size() < 3)
        {
            continue;
        }
        measured_ring const measured = measure_ring_area(state, ring, at);
        if (!measured.is_degenerate)
        {
            continue;
        }
        step_result<flat_ring_plan> verdict = find_flat_ring_plan(state, ring, at, measured.polygon);
        if (std::holds_alternative<step_failure_kind>(verdict))
        {
            return std::get<step_failure_kind>(verdict);
        }
        plans.push_back(std::get<flat_ring_plan>(std::move(verdict)));
    }
    return plans;
}

std::optional<edge_id> find_first_newborn(flat_ring_plan const& plan, plan_node node, newborn_ids const& newborn)
{
    for (std::size_t index = 0; index < plan.ring.value.size(); ++index)
    {
        edge_id const id = plan.ring.value[index];
        if (plan.node_of[index] == node && contains_value(newborn.value, id))
        {
            return id;
        }
    }
    return std::nullopt;
}

step_result<std::vector<node_id>> place_plan_nodes(solver_state& state, flat_ring_plan const& plan,
                                                   newborn_ids const& newborn)
{
    std::vector<node_id> node_ids;
    for (std::size_t index = 0; index < plan.nodes.size(); ++index)
    {
        std::optional<edge_id> const first = find_first_newborn(plan, to_plan_node(index), newborn);
        step_result<node_id> const placed = first.has_value()
                                                ? step_result<node_id>{get_edge(state.graph, *first).source}
                                                : find_or_add_node(state.graph, plan.nodes[index]);
        if (std::holds_alternative<step_failure_kind>(placed))
        {
            return std::get<step_failure_kind>(placed);
        }
        node_ids.push_back(std::get<node_id>(placed));
    }
    return node_ids;
}

vector2 get_plan_node_position(graph const& solved, std::span<node_id const> node_ids, plan_node node)
{
    return get_node(solved, node_ids[to_node_index(node)]).position;
}

plan_node find_member_end(flat_ring_plan const& plan, std::size_t index)
{
    edge_id const member = plan.ring.value[index];
    auto const found =
        std::ranges::find_if(plan.level_ends, [member](level_end const& entry) { return entry.member == member; });
    return found != plan.level_ends.end() ? found->end : plan.node_of[index];
}

void cull_if_ended_at_source(solver_state& state, edge_id id)
{
    edge const& ended = get_edge(state.graph, id);
    if (ended.target == ended.source)
    {
        get_interior_edge(state.graph, id).culled = true;
    }
}

std::optional<step_failure_kind> end_members(solver_state& state, flat_ring_plan const& plan,
                                             std::span<node_id const> node_ids)
{
    for (std::size_t index = 0; index < plan.ring.value.size(); ++index)
    {
        edge_id const id = plan.ring.value[index];
        step_result<node_id> const ended = end_edge_at_position(
            state, id, get_plan_node_position(state.graph, node_ids, find_member_end(plan, index)));
        if (std::holds_alternative<step_failure_kind>(ended))
        {
            return std::get<step_failure_kind>(ended);
        }
        cull_if_ended_at_source(state, id);
    }
    return std::nullopt;
}

step_result<std::vector<edge_id>> bear_ridges(solver_state& state, ridge_stretches const& ridges,
                                              std::span<node_id const> node_ids)
{
    std::vector<edge_id> born;
    for (flat_stretch const stretch : ridges.value)
    {
        step_result<edge_id> const ridge =
            bear_bisector(state, bisection{.clockwise_parent = stretch.clockwise_wall,
                                           .widdershins_parent = stretch.widdershins_wall,
                                           .source = node_ids[to_node_index(stretch.from)]});
        if (std::holds_alternative<step_failure_kind>(ridge))
        {
            return std::get<step_failure_kind>(ridge);
        }
        edge_id const id = std::get<edge_id>(ridge);
        step_result<node_id> const ended =
            end_edge_at_position(state, id, get_plan_node_position(state.graph, node_ids, stretch.to));
        if (std::holds_alternative<step_failure_kind>(ended))
        {
            return std::get<step_failure_kind>(ended);
        }
        born.push_back(id);
    }
    return born;
}

// Closing writes no link but the ring's own members', which leave the wavefront.
std::optional<step_failure_kind> close_flat_ring(solver_state& state, flat_ring_plan const& plan,
                                                 newborn_ids const& newborn)
{
    step_result<std::vector<node_id>> const placed = place_plan_nodes(state, plan, newborn);
    if (std::holds_alternative<step_failure_kind>(placed))
    {
        return std::get<step_failure_kind>(placed);
    }
    auto const& node_ids = std::get<std::vector<node_id>>(placed);
    std::optional<step_failure_kind> const unended = end_members(state, plan, node_ids);
    if (unended.has_value())
    {
        return unended;
    }
    step_result<std::vector<edge_id>> const ridges = bear_ridges(state, plan.ridges, node_ids);
    if (std::holds_alternative<step_failure_kind>(ridges))
    {
        return std::get<step_failure_kind>(ridges);
    }
    std::vector<edge_id> accepted = plan.ring.value;
    auto const& born = std::get<std::vector<edge_id>>(ridges);
    accepted.insert(accepted.end(), born.begin(), born.end());
    accept_edges(state, accepted);
    retire_bisectors(state, plan.ring.value);
    return std::nullopt;
}
}

#include "fp_guard_end.h"
