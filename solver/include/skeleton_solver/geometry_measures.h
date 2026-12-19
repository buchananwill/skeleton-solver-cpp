#pragma once

#include "strong_value.h"
#include "vector2.h"

#include <span>

namespace skeleton_solver
{
struct strip;

using strip_area = strong_value<struct strip_area_tag, double>;
using ring_area = strong_value<struct ring_area_tag, double>; // signed, clockwise negative
using boundary_scale = strong_value<struct boundary_scale_tag, double>;

// A strip's boundary area less each hole's, every area an absolute shoelace from the ring's first vertex; none of these
// checks what it is given.
[[nodiscard]] strip_area compute_strip_area(strip const& measured);
[[nodiscard]] ring_area compute_ring_area(std::span<vector2 const> ring);
// The bounding diagonal, and 1 where it is not positive and for an empty span.
[[nodiscard]] boundary_scale compute_boundary_scale(std::span<vector2 const> boundary);
}
