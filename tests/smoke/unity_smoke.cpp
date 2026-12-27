#include "fusion_probe_definition.h"
#include "host_macros.h"

#include <skeleton_solver/canonical_polygon.h>
#include <skeleton_solver/canonicalise_for_solve.h>
#include <skeleton_solver/diagnostic.h>
#include <skeleton_solver/diagnostic_blocking.h>
#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/floor_lengths.h>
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
#include <skeleton_solver/strong_value.h>
#include <skeleton_solver/vector2.h>
#include <skeleton_solver/version.h>
#include <skeleton_solver/winding_policy.h>

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <iterator>
#include <limits>
#include <map>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

#define SKELETON_SOLVER_SMOKE_DEFINE_FUSION_PROBE(name)                                                                \
    double skeleton_solver_smoke::detail::name()                                                                       \
    {                                                                                                                  \
        SKELETON_SOLVER_DECLARE_FUSION_DIFFERENCE(difference);                                                         \
        return difference;                                                                                             \
    }

namespace skeleton_solver_smoke::detail
{
double fusion_before_sources();
double fusion_after_sources();
bool have_same_bits(double left, double right);
}

SKELETON_SOLVER_SMOKE_DEFINE_FUSION_PROBE(fusion_before_sources)

#include "arrivals.cpp"
#include "binary_exponent.cpp"
#include "bisection.cpp"
#include "boundary.cpp"
#include "boundary_settings.cpp"
#include "canonicalisation.cpp"
#include "canonicalise_for_solve.cpp"
#include "causality_check.cpp"
#include "causality_readers.cpp"
#include "coincident_events.cpp"
#include "collision.cpp"
#include "collision_handling.cpp"
#include "cross_ring_runs.cpp"
#include "diagnostic_blocking.cpp"
#include "diagnostic_construction.cpp"
#include "direction_angle.cpp"
#include "edge_queries.cpp"
#include "edge_ray_intersection.cpp"
#include "event_order.cpp"
#include "event_precedence.cpp"
#include "exterior_graph.cpp"
#include "flat_ring_closing.cpp"
#include "flat_rings.cpp"
#include "fp_environment.cpp"
#include "geometry_checks.cpp"
#include "geometry_environment.cpp"
#include "geometry_error_text.cpp"
#include "geometry_measures.cpp"
#include "graph_denormalisation.cpp"
#include "graph_edits.cpp"
#include "holed_guard.cpp"
#include "hypotenuse.cpp"
#include "index_checks.cpp"
#include "input_checks.cpp"
#include "layer.cpp"
#include "layer_births.cpp"
#include "layer_children.cpp"
#include "layer_events.cpp"
#include "layer_link_partitions.cpp"
#include "layer_link_slots.cpp"
#include "layer_links.cpp"
#include "layer_refusals.cpp"
#include "layer_resolution.cpp"
#include "loop_crossing.cpp"
#include "loop_maps.cpp"
#include "loop_relations.cpp"
#include "loop_winding.cpp"
#include "node_offsets.cpp"
#include "node_times.cpp"
#include "normalisation_conversions.cpp"
#include "number_semantics.cpp"
#include "outline_rules.cpp"
#include "pair_snap.cpp"
#include "parallel_closure.cpp"
#include "planar_geometry.cpp"
#include "public_doubles.cpp"
#include "ray_intersection.cpp"
#include "refusal.cpp"
#include "ring.cpp"
#include "ring_children.cpp"
#include "ring_components.cpp"
#include "same_value_zero_key.cpp"
#include "several_rings.cpp"
#include "skeleton_hole_count.cpp"
#include "skeleton_normalisation.cpp"
#include "solve_pipeline.cpp"
#include "solve_skeleton.cpp"
#include "solve_skeleton_stepped.cpp"
#include "solve_summary.cpp"
#include "solver_state.cpp"
#include "split_events.cpp"
#include "split_offset.cpp"
#include "split_validation.cpp"
#include "step_driver.cpp"
#include "step_failure.cpp"
#include "terminal_cases.cpp"
#include "terminal_ladder.cpp"
#include "terminal_solve.cpp"
#include "third_fronts.cpp"
#include "tolerances.cpp"
#include "unaccepted_edges.cpp"
#include "vector_finiteness.cpp"
#include "vector_math.cpp"
#include "vertex_event.cpp"
#include "wall_queries.cpp"
#include "wall_time.cpp"
#include "wavefront_links.cpp"
#include "weight_door.cpp"
#include "whole_events.cpp"

SKELETON_SOLVER_SMOKE_DEFINE_FUSION_PROBE(fusion_after_sources)

bool skeleton_solver_smoke::detail::have_same_bits(double left, double right)
{
    return std::bit_cast<std::uint64_t>(left) == std::bit_cast<std::uint64_t>(right);
}

int main()
{
    using fusion_probe = double (*)();
    // A probe inlined into main takes main's floating-point options, so each is called through a volatile pointer.
    fusion_probe const volatile before_sources = &skeleton_solver_smoke::detail::fusion_before_sources;
    fusion_probe const volatile after_sources = &skeleton_solver_smoke::detail::fusion_after_sources;
    bool const environment_holds = skeleton_solver::detail::is_geometry_environment_supported();
    bool const host_modes_agree = skeleton_solver_smoke::detail::have_same_bits(before_sources(), after_sources());
    bool const is_smoke_green = environment_holds && host_modes_agree;
    return is_smoke_green ? 0 : 1;
}
