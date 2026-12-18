#include "fp_guard.h"

#include "planar_geometry.h"

#include "fusion_probe.h"
#include "fusion_probe_definition.h"
#include "geometry_roles.h"
#include "hypotenuse.h"
#include "number_semantics.h"
#include "segment.h"
#include "skeleton_solver/vector2.h"
#include "tolerance_constants.h"
#include "vector_math.h"

#include <cmath>
#include <cstddef>
#include <optional>
#include <span>

namespace skeleton_solver::detail
{
SKELETON_SOLVER_DEFINE_FUSION_PROBE(planar_geometry_avoids_fusion)

std::optional<segment_intersection> intersect_segments(segment const& first, segment const& second)
{
    vector2 const first_step = subtract(first.end.value, first.start.value);
    vector2 const second_step = subtract(second.end.value, second.start.value);
    double const sine_product = cross(first_step, second_step);

    double const parallel_bound = cross_product_rounding_units * unit_roundoff * hypotenuse(first_step.x, first_step.y)
                                  * hypotenuse(second_step.x, second_step.y);
    if (std::fabs(sine_product) <= parallel_bound)
    {
        return std::nullopt;
    }

    vector2 const between_starts = subtract(second.start.value, first.start.value);
    double const first_parameter = cross(between_starts, second_step) / sine_product;
    double const second_parameter = cross(between_starts, first_step) / sine_product;

    // Kept as upstream's rejection, which lets a NaN parameter through as a hit.
    if (first_parameter < 0 || first_parameter > 1 || second_parameter < 0 || second_parameter > 1)
    {
        return std::nullopt;
    }

    return segment_intersection{.first = first_segment_parameter{first_parameter},
                                .second = second_segment_parameter{second_parameter},
                                .point = add(first.start.value, scale(first_step, scale_factor{first_parameter}))};
}

double signed_area(std::span<vector2 const> ring)
{
    double area = 0;
    std::size_t const count = ring.size();
    if (count == 0)
    {
        return 0;
    }
    vector2 const origin = ring[0];
    for (std::size_t at = 0; at < count; ++at)
    {
        std::size_t const next = (at + 1) % count;
        area +=
            (ring[at].x - origin.x) * (ring[next].y - origin.y) - (ring[next].x - origin.x) * (ring[at].y - origin.y);
    }
    return area / 2;
}

perimeter_length ring_perimeter(std::span<vector2 const> ring)
{
    double perimeter = 0;
    for (std::size_t at = 0; at < ring.size(); ++at)
    {
        std::size_t const next = (at + 1) % ring.size();
        perimeter += hypotenuse(ring[next].x - ring[at].x, ring[next].y - ring[at].y);
    }
    return perimeter_length{perimeter};
}

bool is_clockwise(std::span<vector2 const> ring)
{
    return signed_area(ring) < 0;
}

// The crossing-number test in PNPOLY's form; see THIRD_PARTY_NOTICES.md.
bool is_point_in_polygon(vector2 point, std::span<vector2 const> ring)
{
    if (ring.empty())
    {
        return false;
    }
    bool is_inside = false;
    vector2 previous = ring.back();
    for (vector2 const current : ring)
    {
        bool const straddles = (current.y > point.y) != (previous.y > point.y);
        if (straddles
            && point.x < ((previous.x - current.x) * (point.y - current.y)) / (previous.y - current.y) + current.x)
        {
            is_inside = !is_inside;
        }
        previous = current;
    }
    return is_inside;
}

double distance_to_supporting_line(vector2 point, segment const& line)
{
    vector2 const start = line.start.value;
    double const step_x = line.end.value.x - start.x;
    double const step_y = line.end.value.y - start.y;
    double const length = hypotenuse(step_x, step_y);
    if (length == 0)
    {
        return hypotenuse(point.x - start.x, point.y - start.y);
    }
    return std::fabs((point.x - start.x) * step_y - (point.y - start.y) * step_x) / length;
}

double distance_to_segment(vector2 point, segment const& target)
{
    vector2 const start = target.start.value;
    double const step_x = target.end.value.x - start.x;
    double const step_y = target.end.value.y - start.y;
    double const length_squared = step_x * step_x + step_y * step_y;
    if (length_squared == 0)
    {
        return hypotenuse(point.x - start.x, point.y - start.y);
    }
    double const along =
        minimum(1, maximum(0, ((point.x - start.x) * step_x + (point.y - start.y) * step_y) / length_squared));
    return hypotenuse(point.x - (start.x + step_x * along), point.y - (start.y + step_y * along));
}
}

#include "fp_guard_end.h"
