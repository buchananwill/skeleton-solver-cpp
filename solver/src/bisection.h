#pragma once

#include "skeleton_solver/element_ids.h"
#include "skeleton_solver/graph.h"
#include "step_failure.h"

// algorithm-helpers.ts, the births of bisectors.
namespace skeleton_solver::detail
{
struct solver_state;

struct bisection // BisectionParams
{
    clockwise_parent_id clockwise_parent;
    widdershins_parent_id widdershins_parent;
    node_id source;
};

// initInteriorEdges: the first bisectors in exterior id order, then their rings. It cannot fail, as no edge is accepted
// before it.
void initialise_wavefront(solver_state& state);

// createBisectionInteriorEdge without addBisectionEdge's refusal, which bear_bisector makes; the new id has its slots
// in `accepted` and `wavefront` when it returns.
[[nodiscard]] edge_id create_bisector(solver_state& state, bisection born);

// bisectWithParams: a birth with an accepted parent fails, with `accepted_parent`, before anything changes.
[[nodiscard]] step_result<edge_id> bear_bisector(solver_state& state, bisection born);
}
