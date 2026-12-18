#include "fp_guard.h"

#include "skeleton_solver/canonicalise_for_solve.h"

#include "boundary_settings.h"
#include "canonicalisation.h"
#include "fp_environment.h"
#include "input_checks.h"
#include "refusal.h"
#include "skeleton_normalisation.h"
#include "skeleton_solver/floor_lengths.h"
#include "skeleton_solver/input_refusal.h"
#include "skeleton_solver/normalisation.h"
#include "skeleton_solver/vector2.h"
#include "weight_door.h"

#include <array>
#include <optional>
#include <span>
#include <utility>
#include <variant>
#include <vector>

namespace skeleton_solver
{
canonicalise_outcome canonicalise_for_solve(std::span<vector2 const> vertices, std::span<double const> weights,
                                            std::optional<perceptual_floor_length> perceptual_floor)
{
    if (!detail::is_fp_environment_supported())
    {
        return detail::make_refusal(refusal_kind::unsupported_floating_point_environment);
    }
    perceptual_floor_length const floor = detail::resolve_perceptual_floor(perceptual_floor);
    if (!detail::is_valid_perceptual_floor(floor))
    {
        return detail::make_refusal(refusal_kind::invalid_option);
    }
    if (vertices.size() > detail::max_input_vertices)
    {
        return detail::make_refusal(refusal_kind::input_too_large);
    }
    std::array<std::span<vector2 const>, 1> const rings{vertices};
    normalisation const across = detail::make_normalisation(rings);
    std::array<std::vector<vector2>, 1> const unit_loops{detail::normalise_ring(vertices, across)};
    std::vector<input_vertex_index> pins;
    if (!weights.empty())
    {
        std::array<detail::caller_loop, 1> const caller_loops{
            detail::caller_loop{.vertices = vertices, .weights = weights, .loop = loop_index{0}}};
        detail::door_outcome door = detail::pass_weight_door(unit_loops, caller_loops, floor);
        if (std::holds_alternative<input_refusal>(door))
        {
            return std::get<input_refusal>(std::move(door));
        }
        pins = detail::find_weight_change_vertices(std::get<detail::divided_weights>(door).front());
    }
    return detail::canonicalise_polygon(unit_loops.front(), noise_floor_length{floor.value}, pins);
}
}

#include "fp_guard_end.h"
