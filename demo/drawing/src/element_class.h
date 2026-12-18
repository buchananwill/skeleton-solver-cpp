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
}
