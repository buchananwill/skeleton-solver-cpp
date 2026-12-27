#include "package_bits/refusal_inputs.h"

#include <skeleton_solver/input_refusal.h>

#include <array>
#include <span>
#include <string>

namespace skeleton_solver_tests
{
namespace detail
{
using skeleton_solver::refusal_kind;

// Each copies the input of the boundary corpus's record that the boundary suite holds to the same kind.
inline constexpr std::array refusal_inputs{
    refusal_input{.kind = refusal_kind::too_few_vertices, .name = "too_few_vertices"},
    refusal_input{.kind = refusal_kind::weight_count, .name = "weight_count"},
    refusal_input{.kind = refusal_kind::weight_not_finite_positive, .name = "weight_not_finite_positive"},
    refusal_input{.kind = refusal_kind::weight_ratio, .name = "weight_ratio"},
    refusal_input{.kind = refusal_kind::weight_change_without_corner, .name = "weight_change_without_corner"},
    refusal_input{.kind = refusal_kind::mis_wound_loop, .name = "mis_wound_loop"},
    refusal_input{.kind = refusal_kind::loop_conflict, .name = "loop_conflict"},
    refusal_input{.kind = refusal_kind::self_intersecting, .name = "self_intersecting"},
    refusal_input{.kind = refusal_kind::outline_touches_itself, .name = "outline_touches_itself"},
    refusal_input{.kind = refusal_kind::outline_without_area, .name = "outline_without_area"},
    refusal_input{.kind = refusal_kind::invalid_option, .name = "invalid_option"},
    refusal_input{.kind = refusal_kind::extent_out_of_range, .name = "extent_out_of_range"},
};
}

std::span<refusal_input const> list_refusal_inputs()
{
    return detail::refusal_inputs;
}

std::string make_refusal_input_path(refusal_input input)
{
    return std::string{SKELETON_SOLVER_PACKAGE_REFUSALS} + "/" + std::string{input.name} + ".input";
}

std::string make_refusal_case_id(refusal_input input)
{
    return "refusal_" + std::string{input.name};
}
}
