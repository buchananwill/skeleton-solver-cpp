// Numeric decision 28, which every library source joins: its object, built for ARM64 at -Os, must hold no fused
// instruction though a host loosens contraction.
// The standard headers precede the sources, as otherwise a planted inline function did not fuse and proved nothing, and
// the pragma is repeated because each source's guard restores the mode it found.
#pragma GCC optimize("fp-contract=fast")

#include <algorithm>
#include <array>
#include <bit>
#include <cassert>
#include <cmath>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <iterator>
#include <limits>
#include <map>
#include <numeric>
#include <optional>
#include <set>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>
#pragma GCC optimize("fp-contract=fast")
#include "fp_environment.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "number_semantics.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "hypotenuse.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "binary_exponent.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "tolerances.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "vector_finiteness.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "vector_math.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "ray_intersection.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "planar_geometry.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "ring.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "loop_crossing.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "refusal.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "skeleton_normalisation.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "normalisation_conversions.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "weight_door.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "canonicalisation.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "loop_maps.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "loop_relations.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "outline_rules.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "boundary_settings.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "input_checks.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "loop_winding.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "boundary.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "canonicalise_for_solve.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "diagnostic_blocking.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "skeleton_hole_count.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "step_failure.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "step_driver.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "exterior_graph.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "graph_edits.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "edge_queries.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "solver_state.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "wall_time.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "causality_readers.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "causality_check.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "holed_guard.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "graph_denormalisation.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "wavefront_links.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "arrivals.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "wall_queries.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "split_validation.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "split_offset.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "split_events.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "bisection.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "layer_births.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "layer.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "layer_resolution.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "unaccepted_edges.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "layer_children.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "terminal_ladder.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "diagnostic_construction.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "parallel_closure.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "edge_ray_intersection.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "pair_snap.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "terminal_solve.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "terminal_cases.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "event_order.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "event_precedence.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "layer_events.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "collision_handling.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "coincident_events.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "collision.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "layer_links.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "layer_link_slots.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "layer_link_partitions.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "public_doubles.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "solve_summary.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "solve_pipeline.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "solve_skeleton.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "solve_skeleton_stepped.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "vertex_event.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "cross_ring_runs.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "whole_events.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "layer_refusals.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "ring_components.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "third_fronts.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "flat_rings.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "flat_ring_closing.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "ring_children.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "several_rings.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "geometry_environment.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "geometry_checks.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "geometry_error_text.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "index_checks.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "direction_angle.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "geometry_measures.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "same_value_zero_key.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "node_times.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "node_offsets.cpp"
#pragma GCC optimize("fp-contract=fast")
