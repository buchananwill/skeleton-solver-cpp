#pragma once

#include "skeleton_solver/element_ids.h"
#include "skeleton_solver/vector2.h"
#include "step_failure.h"

#include <span>

// solver-context.ts and graph-helpers.ts, the edits of the graph.
namespace skeleton_solver
{
struct graph;
struct node;

namespace detail
{
struct colliding_edges;
struct solver_state;

void add_in_edges(node& receiving, std::span<edge_id const> ids); // addInEdges
// terminateEdgesAtPoint, with findOrAddNode
[[nodiscard]] step_result<node_id> terminate_edges_at_point(solver_state& state, std::span<edge_id const> ids,
                                                            vector2 position);
void cross_wire(graph& solved, colliding_edges pair);                 // crossWireEdges
void accept_edges(solver_state& state, std::span<edge_id const> ids); // accept, acceptAll
}
}
