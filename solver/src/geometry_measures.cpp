#include "fp_guard.h"

#include "skeleton_solver/geometry_measures.h"

#include "fusion_probe_definition.h"
#include "geometry_fusion_probe.h"
#include "hypotenuse.h"
#include "number_semantics.h"
#include "planar_geometry.h"
#include "skeleton_solver/strip.h"
#include "skeleton_solver/vector2.h"
#include "tolerance_constants.h"

#include <cmath>
#include <span>

namespace skeleton_solver
{
namespace detail
{
SKELETON_SOLVER_DEFINE_FUSION_PROBE(geometry_measures_avoids_fusion)
}

strip_area compute_strip_area(strip const& measured)
{
    double area = std::fabs(detail::compute_signed_area(measured.boundary.value));
    for (auto const& hole : measured.holes)
    {
        area -= std::fabs(detail::compute_signed_area(hole));
    }
    return strip_area{area};
}

ring_area compute_ring_area(std::span<vector2 const> ring)
{
    return ring_area{detail::compute_signed_area(ring)};
}

boundary_scale compute_boundary_scale(std::span<vector2 const> boundary)
{
    if (boundary.empty())
    {
        return boundary_scale{1};
    }
    double least_x = detail::positive_infinity;
    double least_y = detail::positive_infinity;
    double greatest_x = -detail::positive_infinity;
    double greatest_y = -detail::positive_infinity;
    for (auto const& point : boundary)
    {
        least_x = detail::minimum(least_x, point.x);
        least_y = detail::minimum(least_y, point.y);
        greatest_x = detail::maximum(greatest_x, point.x);
        greatest_y = detail::maximum(greatest_y, point.y);
    }
    double const diagonal = detail::compute_hypotenuse(greatest_x - least_x, greatest_y - least_y);
    return boundary_scale{diagonal > 0 ? diagonal : 1};
}
}

#include "fp_guard_end.h"
