#pragma once

#include "geometry_roles.h"
#include "wavefront_member.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/strong_value.h>
#include <skeleton_solver/vector2.h>

#include <vector>

namespace skeleton_solver::detail
{
struct solver_state;
}

// Hand-built rings for the rows of skeleton.solve_stages that read a ring's winding and its members' travel.
namespace skeleton_solver_tests::detail
{
enum class corner_order { clockwise, widdershins };

using high_corner = skeleton_solver::strong_value<struct high_corner_tag, skeleton_solver::vector2>;

// A member on a node of its own at `from`, with `wall` for both parents, which travels along `basis`.
struct travelling_member
{
    skeleton_solver::vector2 from;
    skeleton_solver::edge_id wall;
    skeleton_solver::detail::bisector_basis basis;
};

// A rectangle's corners from `low`, whose signed area is negative where they run clockwise.
[[nodiscard]] std::vector<skeleton_solver::vector2> make_wound_rectangle(skeleton_solver::vector2 low, high_corner high,
                                                                         corner_order order);
// A bisector for each member, in their order and unlinked.
[[nodiscard]] skeleton_solver::detail::wavefront_ring
add_travelling_members(skeleton_solver::detail::solver_state& state, std::vector<travelling_member> const& members);
}
