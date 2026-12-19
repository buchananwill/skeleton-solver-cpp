#include "fp_guard.h"

#include "graph_edits.h"

#include "collision_event.h"
#include "number_semantics.h"
#include "skeleton_solver/element_ids.h"
#include "skeleton_solver/graph.h"
#include "skeleton_solver/vector2.h"
#include "solver_state.h"
#include "stable_sort.h"
#include "step_failure.h"
#include "tolerance_constants.h"
#include "vector_math.h"

#include <array>
#include <cstddef>
#include <optional>
#include <span>
#include <variant>
#include <vector>

namespace skeleton_solver::detail
{
[[nodiscard]] std::optional<node_id> find_node_at_point(graph const& solved, vector2 position);
[[nodiscard]] step_result<node_id> find_or_add_node(graph& solved, vector2 position);

void add_in_edges(node& receiving, std::span<edge_id const> ids)
{
    std::vector<edge_id> const added{ids.begin(), ids.end()};
    std::vector<edge_id>& held = receiving.in_edges.value;
    held.insert(held.end(), added.begin(), added.end());
    sort_stably(std::span<edge_id>{held}, [](edge_id first, edge_id second) { return first.value < second.value; });
}

step_result<node_id> terminate_edges_at_point(solver_state& state, std::span<edge_id const> ids, vector2 position)
{
    step_result<node_id> const found = find_or_add_node(state.graph, position);
    if (std::holds_alternative<step_failure_kind>(found))
    {
        return found;
    }
    node_id const placed = std::get<node_id>(found);
    add_in_edges(state.graph.nodes[static_cast<std::size_t>(placed.value)], ids);
    for (edge_id const id : ids)
    {
        state.graph.edges[static_cast<std::size_t>(id.value)].target = placed;
    }
    return placed;
}

void cross_wire(graph& solved, colliding_edges pair)
{
    edge_id const first = pair.instigator.value;
    edge_id const second = pair.target.value;
    node_id const first_source = solved.edges[static_cast<std::size_t>(first.value)].source;
    node_id const second_source = solved.edges[static_cast<std::size_t>(second.value)].source;
    solved.edges[static_cast<std::size_t>(first.value)].target = second_source;
    solved.edges[static_cast<std::size_t>(second.value)].target = first_source;
    std::array<edge_id, 1> const second_added{second};
    std::array<edge_id, 1> const first_added{first};
    add_in_edges(solved.nodes[static_cast<std::size_t>(first_source.value)], second_added);
    add_in_edges(solved.nodes[static_cast<std::size_t>(second_source.value)], first_added);
}

void accept_edges(solver_state& state, std::span<edge_id const> ids)
{
    for (edge_id const id : ids)
    {
        state.accepted[static_cast<std::size_t>(id.value)] = true;
    }
}

// The lowest id within the box, exterior nodes included.
std::optional<node_id> find_node_at_point(graph const& solved, vector2 position)
{
    for (std::size_t index = 0; index < solved.nodes.size(); ++index)
    {
        if (are_same_point(solved.nodes[index].position, position, arithmetic_same_point_box))
        {
            return node_id{static_cast<int>(index)};
        }
    }
    return std::nullopt;
}

// A node is found before it is added; a non-finite position fails and changes nothing.
step_result<node_id> find_or_add_node(graph& solved, vector2 position)
{
    bool const is_placeable = is_finite(position.x) && is_finite(position.y);
    if (!is_placeable)
    {
        return step_failure_kind::non_finite_node;
    }
    std::optional<node_id> const found = find_node_at_point(solved, position);
    if (found.has_value())
    {
        return *found;
    }
    node_id const added{static_cast<int>(solved.nodes.size())};
    solved.nodes.push_back(node{.position = position, .in_edges = {}, .out_edges = {}});
    return added;
}
}

#include "fp_guard_end.h"
