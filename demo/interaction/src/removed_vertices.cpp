#include "shown_result.h"

#include <skeleton_solver/canonical_polygon.h>
#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/loop_map.h>
#include <skeleton_solver/solve_result.h>

#include <algorithm>
#include <cstddef>
#include <limits>
#include <optional>
#include <skeleton_solver_demo/inspection.h>
#include <skeleton_solver_demo/session.h>

namespace skeleton_solver_demo
{
skeleton_solver::removed_vertex_count count_removed_vertices(session const& shown)
{
    auto const result = detail::find_current_result(shown);
    if (!result)
    {
        return skeleton_solver::removed_vertex_count{0};
    }
    std::ptrdiff_t removed = 0;
    for (skeleton_solver::loop_map const& map : result->get().loop_maps)
    {
        removed += std::ranges::count_if(map.vertex_to_node, [](std::optional<skeleton_solver::node_id> const& mapped) {
            return !mapped.has_value();
        });
    }
    // A result can hold more removed vertices than the count's int does, so the count saturates instead of wrapping.
    std::ptrdiff_t const largest_count = (std::numeric_limits<int>::max)();
    return skeleton_solver::removed_vertex_count{static_cast<int>((std::min)(removed, largest_count))};
}
}
