#include "host_macros.h"

#include <skeleton_solver/canonical_polygon.h>
#include <skeleton_solver/canonicalise_for_solve.h>
#include <skeleton_solver/diagnostic.h>
#include <skeleton_solver/diagnostic_blocking.h>
#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/floor_lengths.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/hole.h>
#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/loop_map.h>
#include <skeleton_solver/normalisation.h>
#include <skeleton_solver/normalisation_conversions.h>
#include <skeleton_solver/skeleton_hole_count.h>
#include <skeleton_solver/solve_options.h>
#include <skeleton_solver/solve_result.h>
#include <skeleton_solver/stepped_solve_result.h>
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
#include <iterator>
#include <limits>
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
        double const volatile x = 1.0 + 0x1p-30;                                                                       \
        double const volatile y = 1.0 + 0x1p-29;                                                                       \
        double const ax = x;                                                                                           \
        double const bx = x;                                                                                           \
        double const ay = y;                                                                                           \
        double const by = y;                                                                                           \
        return ax * by - ay * bx;                                                                                      \
    }

namespace skeleton_solver_smoke::detail
{
double fusion_before_sources();
double fusion_after_sources();
bool have_same_bits(double left, double right);
}

SKELETON_SOLVER_SMOKE_DEFINE_FUSION_PROBE(fusion_before_sources)

#include "binary_exponent.cpp"
#include "fp_environment.cpp"
#include "hypotenuse.cpp"
#include "loop_crossing.cpp"
#include "number_semantics.cpp"
#include "planar_geometry.cpp"
#include "ray_intersection.cpp"
#include "tolerances.cpp"
#include "vector_math.cpp"

SKELETON_SOLVER_SMOKE_DEFINE_FUSION_PROBE(fusion_after_sources)

bool skeleton_solver_smoke::detail::have_same_bits(double left, double right)
{
    return std::bit_cast<std::uint64_t>(left) == std::bit_cast<std::uint64_t>(right);
}

int main()
{
    bool const environment_holds = skeleton_solver::detail::is_fp_environment_supported();
    bool const host_modes_agree = skeleton_solver_smoke::detail::have_same_bits(
        skeleton_solver_smoke::detail::fusion_before_sources(), skeleton_solver_smoke::detail::fusion_after_sources());
    bool const is_smoke_green = environment_holds && host_modes_agree;
    return is_smoke_green ? 0 : 1;
}
