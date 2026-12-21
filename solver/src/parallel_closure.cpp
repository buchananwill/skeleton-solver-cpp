#include "fp_guard.h"

#include "parallel_closure.h"

#include "edge_queries.h"
#include "geometry_roles.h"
#include "ray.h"
#include "ray_intersection.h"
#include "skeleton_solver/element_ids.h"
#include "skeleton_solver/graph.h"
#include "skeleton_solver/vector2.h"
#include "solver_state.h"
#include "terminal_ladder.h"
#include "vector_math.h"

#include <cstddef>
#include <optional>
#include <span>
#include <vector>

namespace skeleton_solver::detail
{
[[nodiscard]] std::vector<vector2> read_bases(graph const& solved, std::span<edge_id const> ids);
[[nodiscard]] std::vector<vector2> read_parent_bases(graph const& solved, std::span<edge_id const> ids);
[[nodiscard]] bool are_all_parallel(std::span<vector2 const> bases, sine_bar resolution);
[[nodiscard]] bool is_parallel_to_later(std::span<vector2 const> bases, std::size_t index, sine_bar resolution);
[[nodiscard]] bool does_anti_parallel_arm_admit(solver_state const& state,
                                                std::span<edge_id const> ids); // antiParallelArmAdmits
[[nodiscard]] bool is_head_on_with_later(solver_state const& state, std::span<edge_id const> ids, std::size_t index);
[[nodiscard]] std::optional<edge_id> find_leading_anchor(graph const& solved, std::span<edge_id const> ids);
[[nodiscard]] bool does_anchor_lead(graph const& solved, std::span<edge_id const> ids, edge_id anchor);

std::optional<closure_position> find_parallel_closure(solver_state const& state, std::span<edge_id const> ids)
{
    if (!are_all_parallel(read_parent_bases(state.graph, ids), state.tolerances.resolution))
    {
        return std::nullopt;
    }
    if (!are_all_parallel(read_bases(state.graph, ids), state.tolerances.resolution))
    {
        return std::nullopt;
    }
    if (!does_anti_parallel_arm_admit(state, ids))
    {
        return std::nullopt;
    }
    std::optional<edge_id> const leading = find_leading_anchor(state.graph, ids);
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

bool does_anti_parallel_arm_admit(solver_state const& state, std::span<edge_id const> ids)
{
    for (std::size_t index = 0; index < ids.size(); ++index)
    {
        if (is_head_on_with_later(state, ids, index))
        {
            return false;
        }
    }
    return true;
}

bool is_head_on_with_later(solver_state const& state, std::span<edge_id const> ids, std::size_t index)
{
    for (std::size_t later = index + 1; later < ids.size(); ++later)
    {
        if (dot(get_edge(state.graph, ids[index]).basis, get_edge(state.graph, ids[later]).basis) > 0)
        {
            continue;
        }
        ray const first = make_edge_ray(state.graph, ids[index]);
        ray const second = make_edge_ray(state.graph, ids[later]);
        ray_intersection const priced =
            intersect_rays(first, second, state.tolerances.lane, state.tolerances.resolution);
        if (priced.kind == intersection_kind::head_on)
        {
            return true;
        }
    }
    return false;
}

// Of the sources every other live edge reaches forward, the lowest id, as the partition's order is not the edges'.
std::optional<edge_id> find_leading_anchor(graph const& solved, std::span<edge_id const> ids)
{
    std::optional<edge_id> leading;
    for (edge_id const anchor : ids)
    {
        bool const is_lower = !leading.has_value() || anchor.value < leading->value;
        if (does_anchor_lead(solved, ids, anchor) && is_lower)
        {
            leading = anchor;
        }
    }
    return leading;
}

bool does_anchor_lead(graph const& solved, std::span<edge_id const> ids, edge_id anchor)
{
    vector2 const anchor_position = get_source_position(solved, anchor);
    for (std::size_t index = 0; index < ids.size(); ++index)
    {
        edge_id const other = ids[index];
        bool const is_reached_forward =
            other == anchor
            || dot(subtract(anchor_position, get_source_position(solved, other)), get_edge(solved, other).basis) > 0;
        if (!is_reached_forward)
        {
            return false;
        }
    }
    return true;
}
}

#include "fp_guard_end.h"
