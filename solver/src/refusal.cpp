#include "fp_guard.h"

#include "refusal.h"

#include "skeleton_solver/input_refusal.h"
#include "unsupported_environment_sentence.h"

#include <string>
#include <string_view>

namespace skeleton_solver::detail
{
[[nodiscard]] std::string_view describe_refusal(refusal_kind kind);

input_refusal make_refusal(refusal_kind kind, refusal_place place)
{
    return input_refusal{
        .kind = kind, .loop = place.loop, .index = place.index, .detail = std::string{describe_refusal(kind)}};
}

std::string_view describe_refusal(refusal_kind kind)
{
    switch (kind)
    {
    case refusal_kind::too_few_vertices:
        return "A loop needs at least three vertices.";
    case refusal_kind::non_finite_vertex:
        return "Every vertex coordinate must be a finite number.";
    case refusal_kind::weight_count:
        return "A loop with weights needs exactly one weight per vertex.";
    case refusal_kind::weight_not_finite_positive:
        return "Every edge weight must be a finite, strictly positive number.";
    case refusal_kind::weight_ratio:
        return "The ratio of the fastest edge weight to the slowest is beyond what the perceptual floor allows.";
    case refusal_kind::weight_change_without_corner:
        return "Weights may change only at a visible corner.";
    case refusal_kind::mis_wound_loop:
        return "With the winding taken as given, the outline must be clockwise and each hole widdershins.";
    case refusal_kind::loop_conflict:
        return "The loops cross, touch or nest wrongly, or a hole has no visible area.";
    case refusal_kind::self_intersecting:
        return "The outline crosses itself.";
    case refusal_kind::outline_touches_itself:
        return "The outline touches itself.";
    case refusal_kind::outline_without_area:
        return "The outline has no visible area.";
    case refusal_kind::invalid_option:
        return "The perceptual floor must be finite and positive, and the noise floor finite and not negative.";
    case refusal_kind::input_too_large:
        return "The input has too many loops or vertices.";
    case refusal_kind::unsupported_floating_point_environment:
        return unsupported_environment_sentence;
    case refusal_kind::extent_out_of_range:
        return "The extent of the loops cannot be scaled into the unit square.";
    }
    return "The input is refused.";
}
}

#include "fp_guard_end.h"
