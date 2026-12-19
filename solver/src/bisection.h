#pragma once

#include "skeleton_solver/element_ids.h"
#include "skeleton_solver/graph.h"
#include "step_failure.h"

// algorithm-helpers.ts, the births of bisectors, and solver-context.ts updateMaxOffset.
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

// createBisectionInteriorEdge without addBisectionEdge's refusal, which bear_bisector makes. It grows `accepted` and
// `wavefront` to the length of `graph.edges`, so the new id has a slot before anything links it; link_initial_rings,
// which runs after every first bisector exists, indexes `wavefront` unchecked.
[[nodiscard]] edge_id create_bisector(solver_state& state, bisection born);

// bisectWithParams: a birth with an accepted parent fails, with `accepted_parent`, before anything changes.
[[nodiscard]] step_result<edge_id> bear_bisector(solver_state& state, bisection born);

// updateMaxOffset: a time below zero is ignored, and otherwise the minimum is kept, so zero and NaN can be stored.
void update_max_offset(interior_edge& bisector, offset_time time);
}
