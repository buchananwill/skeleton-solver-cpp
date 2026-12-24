#include "fp_guard.h"

#include "fp_environment.h"

#include "fusion_probe.h"
#include "fusion_probe_definition.h"

#include <bit>
#include <cstdint>
#include <limits>

namespace skeleton_solver::detail
{
bool rounds_to_nearest_even();
bool keeps_subnormals();
bool has_any_bit_set(double value);
bool reads_subnormals();

bool is_fp_environment_supported()
{
    bool const sources_avoid_fusion =
        fp_environment_avoids_fusion() && hypotenuse_avoids_fusion() && loop_crossing_avoids_fusion()
        && planar_geometry_avoids_fusion() && ray_intersection_avoids_fusion() && tolerances_avoids_fusion()
        && vector_math_avoids_fusion() && weight_door_avoids_fusion() && normalisation_conversions_avoids_fusion()
        && causality_check_avoids_fusion() && arrivals_avoids_fusion() && split_validation_avoids_fusion()
        && split_offset_avoids_fusion() && event_order_avoids_fusion() && coincident_events_avoids_fusion()
        && event_precedence_avoids_fusion() && terminal_solve_avoids_fusion() && collision_avoids_fusion()
        && third_fronts_avoids_fusion() && ring_components_avoids_fusion() && holed_guard_avoids_fusion()
        && flat_rings_avoids_fusion();
    return rounds_to_nearest_even() && keeps_subnormals() && reads_subnormals() && sources_avoid_fusion;
}

bool rounds_to_nearest_even()
{
    double const volatile one = 1.0;
    double const volatile half = 0x1p-53;
    double const volatile next = 1.0 + 0x1p-52;
    double const volatile sum_rounded_down = one + half;
    double const volatile sum_rounded_up = next + half;
    return sum_rounded_down == 1.0 && sum_rounded_up == 1.0 + 0x1p-51;
}

bool keeps_subnormals()
{
    double const volatile smallest_normal = (std::numeric_limits<double>::min)();
    double const volatile one_half = 0.5;
    double const volatile halved = smallest_normal * one_half;
    // Tested as bits and not compared, so that this probe judges flushed results alone and not flushed inputs.
    return has_any_bit_set(halved);
}

bool has_any_bit_set(double value)
{
    return std::bit_cast<std::uint64_t>(value) != 0;
}

bool reads_subnormals()
{
    double const volatile smallest_subnormal = std::numeric_limits<double>::denorm_min();
    double const volatile scale = 0x1p60;
    double const volatile scaled = smallest_subnormal * scale;
    return scaled > 0.0;
}

SKELETON_SOLVER_DEFINE_FUSION_PROBE(fp_environment_avoids_fusion)
}

#include "fp_guard_end.h"
