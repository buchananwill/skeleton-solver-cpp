#pragma once

#include "skeleton_solver/element_ids.h"
#include "skeleton_solver/strong_value.h"
#include "skeleton_solver/vector2.h"
#include "step_failure.h"
#include "wavefront_member.h"

#include <span>
#include <vector>

// ring-components.ts, and solver-context.ts's wavefrontVertexAt.
namespace skeleton_solver::detail
{
struct solver_state;

using layer_time = strong_value<struct layer_time_tag, double>;
using newborn_ids = strong_value<struct newborn_ids_tag, std::vector<edge_id>>; // born in this layer

struct layer_reading
{
    layer_time time;
    newborn_ids newborn;
};

// RingArea
struct measured_ring
{
    std::vector<vector2> polygon;
    double area{};
    bool is_degenerate{};
};

// RingComponent
struct ring_component
{
    wavefront_ring outer;
    std::vector<wavefront_ring> inner;
};

// wavefrontVertexAt; reads split_validation.h's make_vertex_at_offset (seam S17).
[[nodiscard]] vector2 find_wavefront_vertex(solver_state const& state, edge_id bisector, layer_time time);
// ringPolygonAt
[[nodiscard]] std::vector<vector2> find_ring_polygon(solver_state const& state, wavefront_ring const& ring,
                                                     layer_reading const& at);
// ringArea: the one definition of a degenerate ring, which the components refuse and the flat rings take.
[[nodiscard]] measured_ring measure_ring_area(solver_state const& state, wavefront_ring const& ring,
                                              layer_reading const& at);
// componentsOfRings
[[nodiscard]] step_result<std::vector<ring_component>>
find_ring_components(solver_state const& state, std::span<wavefront_ring const> rings, layer_reading const& at);
}
