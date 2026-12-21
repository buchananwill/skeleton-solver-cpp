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

// The width and height of the points' bounds, both -infinity for no point.
[[nodiscard]] vector2 measure_extent(std::span<vector2 const> points);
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
    vector2 const extent = detail::measure_extent(boundary);
    double const diagonal = detail::compute_hypotenuse_slow(extent.x, extent.y);
    return boundary_scale{diagonal > 0 ? diagonal : 1};
}

namespace detail
{
vector2 measure_extent(std::span<vector2 const> points)
{
    double least_x = positive_infinity;
    double least_y = positive_infinity;
    double greatest_x = -positive_infinity;
    double greatest_y = -positive_infinity;
    for (auto const& point : points)
    {
        least_x = minimum(least_x, point.x);
        least_y = minimum(least_y, point.y);
        greatest_x = maximum(greatest_x, point.x);
        greatest_y = maximum(greatest_y, point.y);
    }
    return {.x = greatest_x - least_x, .y = greatest_y - least_y};
}
}
}

#include "fp_guard_end.h"
