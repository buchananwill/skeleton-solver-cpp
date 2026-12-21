#pragma once

#include <string_view>
#include <variant>

// The throws that stepAlgorithm catches.
namespace skeleton_solver::detail
{
enum class step_failure_kind {
    several_rings,
    broken_wavefront_link,
    accepted_parent,
    non_finite_node,
    unanchored_merge,
    non_adjacent_collapse,
    no_pair_event,
    no_triangle_event,
    no_layer_event,
    one_bisector_child,
    step_limit_reached,
    count, // the number of kinds, no failure
};

template <typename Value>
using step_result = std::variant<Value, step_failure_kind>;

[[nodiscard]] std::string_view describe_step_failure(step_failure_kind kind); // the diagnostic's detail
}
