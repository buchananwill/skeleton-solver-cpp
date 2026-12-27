#pragma once

#include "step_failure.h"
#include "step_input.h"
#include "wavefront_member.h"

#include <span>
#include <vector>

// algorithm-complex-cases.ts: the generic step, one layer of three bisectors or more.
namespace skeleton_solver::detail
{
struct solver_state;

// handleInteriorNGon: the layer's events are gathered, windowed, resolved and born, and the child steps returned; none
// where a closure finishes the step. A failure returns at once, the changes made before it kept. On a step of several
// rings, a layer that stays unsettled is refused once its event set is final and before any event resolves; a layer
// that settles leaves the rings' components as children.
// Preconditions, which the driver's dispatch holds: `input` has at least three members, `rings` are their rings as the
// driver read them (node 8 5) and `state.step_members` records them (upstream's beginStep), which split validation
// reads.
[[nodiscard]] step_result<std::vector<step_input>> handle_layer(solver_state& state, step_input const& input,
                                                                std::span<wavefront_ring const> rings);
}
