#include "fp_guard.h"

#include "outline_rules.h"

#include "geometry_roles.h"
#include "loop_crossing.h"
#include "loop_relations.h"
#include "planar_geometry.h"
#include "skeleton_solver/floor_lengths.h"
#include "skeleton_solver/input_refusal.h"
#include "skeleton_solver/vector2.h"

#include <array>
#include <optional>
#include <span>
#include <vector>

namespace skeleton_solver::detail
{
std::optional<refusal_kind> find_outline_refusal(std::span<vector2 const> outline, perceptual_floor_length floor)
{
    if (find_first_crossing(outline, floor))
    {
        return refusal_kind::self_intersecting;
    }
    // A zero perimeter is DIFF-66's coincident points, whose area rule is 0 < 0.
    bool const is_without_area = is_degenerate_ring(outline, floor) || compute_ring_perimeter(outline).value == 0;
    if (is_without_area)
    {
        return refusal_kind::outline_without_area;
    }
    std::array<std::vector<vector2>, 1> const alone{std::vector<vector2>{outline.begin(), outline.end()}};
    std::optional<loop_conflict> const conflict = find_loop_conflict(alone, floor);
    bool const is_in_contact = conflict && conflict->kind == loop_conflict_kind::contact;
    if (is_in_contact)
    {
        return refusal_kind::outline_touches_itself;
    }
    return std::nullopt;
}
}

#include "fp_guard_end.h"
