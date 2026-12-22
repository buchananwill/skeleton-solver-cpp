#pragma once

#include "skeleton_solver/element_ids.h"

#include <array>

// algorithm-termination-cases.ts: the pair's snap pre-pass.
namespace skeleton_solver::detail
{
struct solver_state;

enum class snap_outcome { both_snapped, unresolved };

// resolveEdgesPointingAtNodes and the retry; a snap taken stays whatever the outcome.
[[nodiscard]] snap_outcome snap_pair(solver_state& state, std::array<edge_id, 2> pair);
}
