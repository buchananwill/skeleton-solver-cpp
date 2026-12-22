#pragma once

#include "collision_event.h"
#include "skeleton_solver/element_ids.h"
#include "skeleton_solver/strong_value.h"
#include "skeleton_solver/vector2.h"
#include "step_failure.h"

#include <array>
#include <optional>
#include <span>
#include <variant>
#include <vector>

// terminal-ladder.ts
namespace skeleton_solver
{
struct graph;

namespace detail
{
struct solver_state;

using closure_position = strong_value<struct closure_position_tag, vector2>;
using terminal_rung = std::variant<closure_position, colliding_edges>; // a closure, or the completion's pair

// The pair in the order given: the first instigates.
[[nodiscard]] colliding_edges make_colliding_edges(std::array<edge_id, 2> ordered);
// acceptAll with retireBisectors
void close_edges(solver_state& state, std::span<edge_id const> ids);
// distinctExteriorParents
[[nodiscard]] std::vector<exterior_id> find_distinct_parents(graph const& solved, std::span<edge_id const> ids);
// solveDegenerateClosure
[[nodiscard]] std::optional<closure_position> find_degenerate_closure(solver_state const& state,
                                                                      std::span<edge_id const> ids);
// climbTerminalLadder, with solveParallelClosure and findCoaxialCompletion
[[nodiscard]] std::optional<terminal_rung> climb_terminal_ladder(solver_state& state, std::span<edge_id const> ids);
// applyDegenerateClosure
[[nodiscard]] std::optional<step_failure_kind> apply_closure(solver_state& state, std::span<edge_id const> ids,
                                                             closure_position at);
}
}
