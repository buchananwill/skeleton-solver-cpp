#pragma once

// One probe for each library source that does floating-point arithmetic, as a host can compile each with options of its
// own.
namespace skeleton_solver::detail
{
[[nodiscard]] bool hypotenuse_avoids_fusion();
[[nodiscard]] bool loop_crossing_avoids_fusion();
[[nodiscard]] bool planar_geometry_avoids_fusion();
[[nodiscard]] bool ray_intersection_avoids_fusion();
[[nodiscard]] bool tolerances_avoids_fusion();
[[nodiscard]] bool vector_math_avoids_fusion();
}

// True where the code of the source that expands this did not fuse; an inline function would be shared between sources.
#define SKELETON_SOLVER_DEFINE_FUSION_PROBE(name)                                                                      \
    bool name()                                                                                                        \
    {                                                                                                                  \
        double const volatile x = 1.0 + 0x1p-30;                                                                       \
        double const volatile y = 1.0 + 0x1p-29;                                                                       \
        double const ax = x;                                                                                           \
        double const bx = x;                                                                                           \
        double const ay = y;                                                                                           \
        double const by = y;                                                                                           \
        return ax * by - ay * bx == 0.0;                                                                               \
    }
