#pragma once

// One probe for each library source that does floating-point arithmetic, as a host can compile each with options of its
// own.
namespace skeleton_solver::detail
{
[[nodiscard]] bool arrivals_avoids_fusion();
[[nodiscard]] bool causality_check_avoids_fusion();
[[nodiscard]] bool coincident_events_avoids_fusion();
[[nodiscard]] bool collision_avoids_fusion();
[[nodiscard]] bool event_order_avoids_fusion();
[[nodiscard]] bool event_precedence_avoids_fusion();
[[nodiscard]] bool flat_rings_avoids_fusion();
[[nodiscard]] bool fp_environment_avoids_fusion();
[[nodiscard]] bool holed_guard_avoids_fusion();
[[nodiscard]] bool hypotenuse_avoids_fusion();
[[nodiscard]] bool loop_crossing_avoids_fusion();
[[nodiscard]] bool normalisation_conversions_avoids_fusion();
[[nodiscard]] bool planar_geometry_avoids_fusion();
[[nodiscard]] bool ray_intersection_avoids_fusion();
[[nodiscard]] bool ring_components_avoids_fusion();
[[nodiscard]] bool split_offset_avoids_fusion();
[[nodiscard]] bool split_validation_avoids_fusion();
[[nodiscard]] bool terminal_solve_avoids_fusion();
[[nodiscard]] bool third_fronts_avoids_fusion();
[[nodiscard]] bool tolerances_avoids_fusion();
[[nodiscard]] bool vector_math_avoids_fusion();
[[nodiscard]] bool weight_door_avoids_fusion();
}
