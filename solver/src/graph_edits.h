#pragma once

#include "skeleton_solver/element_ids.h"
#include "step_failure.h"

#include <span>

// solver-context.ts and graph-helpers.ts, the edits of the graph.
namespace skeleton_solver
{
struct graph;
struct node;
struct vector2;

namespace detail
{
struct colliding_edges;
struct solver_state;

void add_in_edges(node& receiving, std::span<edge_id const> ids); // addInEdges
void add_in_edge(node& receiving, edge_id id);                    // addInEdges of one
void attach_edge(graph& solved, edge_id id, node_id target);      // its target and the node's in-edge
[[nodiscard]] step_result<node_id> find_or_add_node(graph& solved, vector2 position); // findOrAddNode
// terminateEdgesAtPoint
[[nodiscard]] step_result<node_id> terminate_edges_at_point(solver_state& state, std::span<edge_id const> ids,
                                                            vector2 position);
void cross_wire(graph& solved, colliding_edges pair);                 // crossWireEdges
void accept_edges(solver_state& state, std::span<edge_id const> ids); // accept, acceptAll
}
}
