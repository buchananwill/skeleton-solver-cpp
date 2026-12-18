#pragma once

namespace skeleton_solver_demo::detail
{
enum class element_class {
    outline,
    hole,
    vertex,
    skeleton,
    newly_targeted,
    culled,
    open,
    unresolved,
    mark,
    failed,
};

// The key names every class in the order above, so `failed` stays last.
inline constexpr int element_class_count = static_cast<int>(element_class::failed) + 1;
}
