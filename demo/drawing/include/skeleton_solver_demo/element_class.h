#pragma once

#include <string_view>

namespace skeleton_solver_demo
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

[[nodiscard]] std::string_view spell(element_class drawn_as);
}
