#include "pun_check.h"

#include <skeleton_solver/diagnostic.h>
#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/loop_map.h>
#include <skeleton_solver/normalisation.h>
#include <skeleton_solver/solve_result.h>
#include <skeleton_solver/stepped_solve_result.h>
#include <skeleton_solver/vector2.h>

#include <optional>
#include <skeleton_solver_oracle/case_record.h>
#include <skeleton_solver_oracle/index_entry.h>
#include <skeleton_solver_oracle/number_vector.h>
#include <skeleton_solver_oracle/read_result.h>
#include <skeleton_solver_oracle/text_record.h>
#include <skeleton_solver_oracle/trace.h>

namespace skeleton_solver_tests
{
// Scope 68's two exemptions, a point's (x, y) and a directed edge's (source, target): the check sees types alone, so
// every pair of doubles and every node id beside an optional one is exempt in this file.
template <>
inline constexpr bool is_exempt<double, double> = true;
template <>
inline constexpr bool is_exempt<skeleton_solver::node_id, std::optional<skeleton_solver::node_id>> = true;
}

SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver::vector2, x, y);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver::node, position, in_edges, out_edges);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver::edge, source, target, basis);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver::interior_edge, edge_id, clockwise_parent, widdershins_parent, length,
                             max_offset, culled);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver::loop, start, count);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver::graph, nodes, edges, interior_edges, exterior_weights, loops,
                             num_exterior_nodes);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver::loop_map, vertex_to_node, edge_to_edge, reversed);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver::normalisation, centre, to_unit_scale, from_unit_scale, degenerate_extent);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver::causality_detail, oracle, element_id, magnitude);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver::diagnostic, kind, detail, causality);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver::input_refusal, kind, loop, index, detail);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver::solve_result, graph, diagnostics, loop_maps, normalisation, complete);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver::stepped_solve_result, snapshots, result, first_failed_snapshot);

SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver_oracle::read_failure, fault, line);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver_oracle::text_record, line, text);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver_oracle::number_vector, token, bits);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver_oracle::index_entry, suite, name, authority, roster, title);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver_oracle::case_loop, vertices, weights);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver_oracle::case_input, loops, perceptual_floor, noise_floor, winding);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver_oracle::case_record, input, outcome);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver_oracle::wavefront_link, clockwise, widdershins);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver_oracle::boundary, inputs, positions, max_offsets, accepted, links);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver_oracle::trace, num_exterior_edges, boundaries);

SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_oracle::read_records));
