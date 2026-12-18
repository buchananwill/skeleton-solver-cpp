#include "fp_guard.h"

#include "planar_geometry.h"

#include "fusion_probe.h"
#include "fusion_probe_definition.h"
#include "geometry_roles.h"
#include "hypotenuse.h"
#include "number_semantics.h"
#include "segment.h"
#include "tolerance_constants.h"
#include "vector_math.h"

#include <skeleton_solver/vector2.h>

#include <cmath>
#include <cstddef>
#include <optional>
#include <span>

namespace skeleton_solver::detail
{
SKELETON_SOLVER_DEFINE_FUSION_PROBE(planar_geometry_avoids_fusion)

std::optional<segment_intersection> intersect_segments(segment first, segment second)
{
    vector2 const first_step = subtract(first.end.value, first.start.value);
    vector2 const second_step = subtract(second.end.value, second.start.value);
    double const sine_product = cross(first_step, second_step);

    double const parallel_bound = cross_product_rounding_units * unit_roundoff
                                  * compute_hypotenuse(first_step.x, first_step.y)
                                  * compute_hypotenuse(second_step.x, second_step.y);
    bool const is_parallel = std::fabs(sine_product) <= parallel_bound;
    if (is_parallel)
    {
        return std::nullopt;
    }

    vector2 const between_starts = subtract(second.start.value, first.start.value);
    double const first_parameter = cross(between_starts, second_step) / sine_product;
    double const second_parameter = cross(between_starts, first_step) / sine_product;

    // Kept as upstream's rejection, which lets a NaN parameter through as a hit.
    bool const is_beyond_an_end =
        first_parameter < 0 || first_parameter > 1 || second_parameter < 0 || second_parameter > 1;
    if (is_beyond_an_end)
    {
        return std::nullopt;
    }

    return segment_intersection{.first = first_segment_parameter{first_parameter},
                                .second = second_segment_parameter{second_parameter},
                                .point = add(first.start.value, scale(first_step, scale_factor{first_parameter}))};
}

double compute_signed_area(std::span<vector2 const> ring)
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
        std::size_t const next = get_next_index(at, count);
        area += cross(subtract(ring[at], origin), subtract(ring[next], origin));
    }
    return area / 2;
}

perimeter_length compute_ring_perimeter(std::span<vector2 const> ring)
{
    double perimeter = 0;
    for (std::size_t at = 0; at < ring.size(); ++at)
    {
        perimeter += compute_distance(ring[at], ring[get_next_index(at, ring.size())]);
    }
    return perimeter_length{perimeter};
}

bool is_clockwise(std::span<vector2 const> ring)
{
    return compute_signed_area(ring) < 0;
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
    for (auto const& current : ring)
    {
        bool const straddles = (current.y > point.y) != (previous.y > point.y);
        bool const is_crossed =
            straddles
            && point.x < ((previous.x - current.x) * (point.y - current.y)) / (previous.y - current.y) + current.x;
        if (is_crossed)
        {
            is_inside = !is_inside;
        }
        previous = current;
    }
    return is_inside;
}

double compute_distance_to_supporting_line(vector2 point, segment line)
{
    vector2 const start = line.start.value;
    vector2 const step = subtract(line.end.value, start);
    double const length = compute_hypotenuse(step.x, step.y);
    if (length == 0)
    {
        return compute_distance(start, point);
    }
    return std::fabs(cross(subtract(point, start), step)) / length;
}

double compute_distance_to_segment(vector2 point, segment target)
{
    vector2 const start = target.start.value;
    vector2 const step = subtract(target.end.value, start);
    double const length_squared = dot(step, step);
    if (length_squared == 0)
    {
        return compute_distance(start, point);
    }
    double const along = minimum(1, maximum(0, dot(subtract(point, start), step) / length_squared));
    return compute_distance(add(start, scale(step, scale_factor{along})), point);
}

std::size_t get_next_index(std::size_t index, std::size_t count)
{
    return (index + 1) % count;
}

double compute_distance(vector2 from, vector2 to)
{
    return compute_hypotenuse(to.x - from.x, to.y - from.y);
}
}

#include "fp_guard_end.h"
