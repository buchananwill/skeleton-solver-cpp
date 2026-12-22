#include "fp_guard.h"

#include "pair_snap.h"

#include "arrival.h"
#include "arrivals.h"
#include "edge_queries.h"
#include "geometry_roles.h"
#include "graph_edits.h"
#include "skeleton_solver/element_ids.h"
#include "skeleton_solver/graph.h"
#include "skeleton_solver/vector2.h"
#include "solver_state.h"
#include "tolerance_constants.h"
#include "vector_math.h"

#include <array>
#include <cstddef>
#include <optional>

namespace skeleton_solver::detail
{
[[nodiscard]] bool is_snap_admissible(solver_state const& state, edge_id bisector, node_id candidate,
                                      ray_distance distance);
[[nodiscard]] std::optional<node_id> find_snap_target(solver_state const& state, edge_id bisector);
[[nodiscard]] bool try_snap_edge(solver_state& state, edge_id bisector); // tryAttachEdgeToNode

snap_outcome snap_pair(solver_state& state, std::array<edge_id, 2> pair)
{
    bool const is_first_snapped = try_snap_edge(state, pair[0]);
    bool const is_second_snapped = try_snap_edge(state, pair[1]);
    if (is_first_snapped && is_second_snapped)
    {
        return snap_outcome::both_snapped;
    }
    if (!is_first_snapped && !is_second_snapped)
    {
        return snap_outcome::unresolved;
    }
    edge_id const left = is_first_snapped ? pair[1] : pair[0];
    // Upstream's retry cannot differ from the first attempt, so no row can fail on it: ISSUE-snap-retry-untestable.
    bool const is_left_snapped = try_snap_edge(state, left);
    return is_left_snapped ? snap_outcome::both_snapped : snap_outcome::unresolved;
}

// A snap is a collision at `distance` along the ray: it may not precede the bisector's birth, and a node that is
// already dated must have the same moment.
bool is_snap_admissible(solver_state const& state, edge_id bisector, node_id candidate, ray_distance distance)
{
    std::optional<arrival> const snap = find_arrival_since_birth(state.graph, bisector, distance);
    if (!snap.has_value())
    {
        return false;
    }
    std::optional<arrival> const dated = find_node_birth_arrival(state.graph, candidate);
    if (!dated.has_value())
    {
        return true;
    }
    simultaneity_window_length const window{held_simultaneity_window};
    return compare_arrivals(*dated, *snap, window) == arrival_order::same;
}

// The nearest node but the bisector's source, which a snap may reach.
std::optional<node_id> find_snap_target(solver_state const& state, edge_id bisector)
{
    graph const& solved = state.graph;
    edge const& snapping = get_edge(solved, bisector);
    vector2 const source = get_node(solved, snapping.source).position;
    std::optional<node_id> nearest;
    double nearest_distance = positive_infinity;
    for (std::size_t index = 0; index < solved.nodes.size(); ++index)
    {
        node_id const candidate{static_cast<int>(index)};
        vector2 const separation = subtract(solved.nodes[index].position, source);
        double const distance = size_of_vector(separation);
        bool const is_nearer_on_ray = candidate != snapping.source && distance > 0 && distance < nearest_distance
                                      && are_directions_same(separation, snapping.basis, point_on_ray_sine_bar);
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
    attach_edge(state.graph, bisector, *target);
    return true;
}
}

#include "fp_guard_end.h"
