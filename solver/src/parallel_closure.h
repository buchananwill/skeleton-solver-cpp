#pragma once

#include "skeleton_solver/element_ids.h"
#include "terminal_ladder.h"

#include <optional>
#include <span>

// terminal-ladder.ts, the parallel closure.
namespace skeleton_solver::detail
{
struct solver_state;

// solveParallelClosure, with antiParallelArmAdmits
[[nodiscard]] std::optional<closure_position> find_parallel_closure(solver_state const& state,
                                                                    std::span<edge_id const> ids);
}
