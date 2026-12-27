#include "pun_check.h"

#include <skeleton_solver/canonical_polygon.h>
#include <skeleton_solver/canonicalise_for_solve.h>
#include <skeleton_solver/diagnostic.h>
#include <skeleton_solver/diagnostic_blocking.h>
#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/geometry_error.h>
#include <skeleton_solver/geometry_measures.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/hole.h>
#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/loop_map.h>
#include <skeleton_solver/node_offsets.h>
#include <skeleton_solver/normalisation.h>
#include <skeleton_solver/normalisation_conversions.h>
#include <skeleton_solver/skeleton_hole_count.h>
#include <skeleton_solver/solve_options.h>
#include <skeleton_solver/solve_result.h>
#include <skeleton_solver/solve_skeleton.h>
#include <skeleton_solver/solve_skeleton_stepped.h>
#include <skeleton_solver/stepped_solve_result.h>
#include <skeleton_solver/strip.h>
#include <skeleton_solver/strip_options.h>
#include <skeleton_solver/vector2.h>

#include <functional>
#include <optional>
#include <skeleton_solver_oracle/boundary_index.h>
#include <skeleton_solver_oracle/boundary_record.h>
#include <skeleton_solver_oracle/case_record.h>
#include <skeleton_solver_oracle/index_entry.h>
#include <skeleton_solver_oracle/number_vector.h>
#include <skeleton_solver_oracle/read_result.h>
#include <skeleton_solver_oracle/solve_index.h>
#include <skeleton_solver_oracle/text_record.h>
#include <skeleton_solver_oracle/trace.h>
#include <tuple>
#include <type_traits>

namespace skeleton_solver_tests
{
// Scope 68's three exemptions, widened to every pair of these types in this file because the check sees types alone.
template <>
inline constexpr bool is_exempt<double, double> = true;
template <>
inline constexpr bool is_exempt<skeleton_solver::node_id, std::optional<skeleton_solver::node_id>> = true;
template <>
inline constexpr bool is_exempt<skeleton_solver::vector2, skeleton_solver::normalisation> = true;
template <>
inline constexpr bool is_exempt<double, skeleton_solver::normalisation> = true;
}

SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver::vector2, x, y);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver::geometry_error, kind, detail);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver::strip, supporting_walls, supporting_weights, boundary, holes, frontage);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver::corner_side, walls, frontage, wall, strip);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver::corner_context, vertex, previous, next, interior_angle, depth);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver::strip_options, depth, min_edge_length, mitre_tolerance,
                             same_logical_street, classify_corner);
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

SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver::hole, vertices, weights);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver::solve_options, weights, holes, perceptual_floor, noise_floor, winding);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver::canonical_polygon, vertices, removed, max_deviation, index_remap, pinned,
                             pinned_under_floor);

template <typename Function>
struct signature_of;

template <typename Signature>
struct signature_of<std::function<Signature>>
{
    using type = Signature;
};

SKELETON_SOLVER_CHECK_PARAMETERS(signature_of<skeleton_solver::corner_classifier>::type);
// The one exempt parameter list (geometry 7): the two ids of same_street_predicate are the operands of one relation.
static_assert(
    std::is_same_v<skeleton_solver_tests::parameters_of<signature_of<skeleton_solver::same_street_predicate>::type>,
                   std::tuple<skeleton_solver::exterior_id, skeleton_solver::exterior_id>>);

SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::is_blocking));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::compute_strip_area));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::compute_ring_area));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::compute_boundary_scale));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::canonicalise_for_solve));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::normalise_position));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::denormalise_position));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::normalise_length));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::denormalise_length));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::normalise_area));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::denormalise_area));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::count_skeleton_holes));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::compute_node_offsets));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::compute_max_offset));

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

SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver_oracle::blocking_entry, kind, blocking);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver_oracle::corpus_outline_entry, case_id, holding);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver_oracle::boundary_case_entry, family, name);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver_oracle::boundary_index, blocking, corpus_outlines, cases);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver_oracle::boundary_result, normalisation, loops, loop_maps, unit_vertices,
                             weights, diagnostics, outline);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver_oracle::boundary_record, input, outcome, for_solve);

SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_oracle::read_records));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_oracle::read_boundary_index));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_oracle::read_boundary_case));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_oracle::make_boundary_case_path));

SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver_oracle::solve_case_entry, family, name, deviation);

SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_oracle::read_solve_index));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_oracle::make_solve_case_path));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_oracle::make_solve_trace_path));

SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::solve_skeleton));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::solve_skeleton_stepped));
