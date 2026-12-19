#include "fp_guard.h"

#include "step_failure.h"

#include <string_view>

namespace skeleton_solver::detail
{
std::string_view describe_step_failure(step_failure_kind kind)
{
    // No default, so that a new kind fails to compile until it has its sentence.
    switch (kind)
    {
    case step_failure_kind::several_rings:
        return std::string_view{"The step spans several rings, which the solver does not yet take."};
    case step_failure_kind::broken_wavefront_link:
        return std::string_view{
            "A wall's segment ends on a bisector that is not live: the wavefront's links are broken."};
    case step_failure_kind::accepted_parent:
        return std::string_view{"A bisector was to be born with a parent wall that is already accepted."};
    case step_failure_kind::non_finite_node:
        return std::string_view{"A node was to be placed at a position that is not finite."};
    case step_failure_kind::unanchored_merge:
        return std::string_view{"A merge of the layer has no anchoring edge."};
    case step_failure_kind::non_adjacent_collapse:
        return std::string_view{"A collapse joined two edges that are not neighbours on the wavefront."};
    case step_failure_kind::no_pair_event:
        return std::string_view{"The pair of bisectors has no event that closes it."};
    case step_failure_kind::no_triangle_event:
        return std::string_view{"The three bisectors have no event that closes them."};
    case step_failure_kind::no_layer_event:
        return std::string_view{"The layer has no collision event to handle."};
    case step_failure_kind::one_bisector_child:
        return std::string_view{"A step left a child region of one bisector."};
    case step_failure_kind::step_limit_reached:
        return std::string_view{"The step limit was reached before the wavefront closed."};
    }
    return std::string_view{"The step failed for a reason that has no name."};
}
}

#include "fp_guard_end.h"
