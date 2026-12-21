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

// None of the three functions checks what it is given or the floating-point environment: their bits are guaranteed only
// in a supported one.

// The boundary's area less each hole's, each the absolute value of the shoelace relative to the ring's first vertex.
[[nodiscard]] strip_area compute_strip_area(strip const& measured);
// The signed shoelace relative to the ring's first vertex.
[[nodiscard]] ring_area compute_ring_area(std::span<vector2 const> ring);
// The bounding diagonal, and 1 where it is not positive; an empty span's is +infinity, as upstream's exteriorScale's.
[[nodiscard]] boundary_scale compute_boundary_scale(std::span<vector2 const> boundary);
}
