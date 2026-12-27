#include "fp_guard.h"

#include "skeleton_solver/node_offsets.h"

#include "geometry_checks.h"
#include "node_times.h"
#include "skeleton_solver/geometry_error.h"
#include "skeleton_solver/solve_result.h"

#include <optional>
#include <variant>

namespace skeleton_solver
{
node_offsets_outcome compute_node_offsets(solve_result const& solved)
{
    std::optional<geometry_error> const unprojectable = detail::check_projectable(solved);
    if (unprojectable)
    {
        return *unprojectable;
    }
    std::optional<geometry_error> const malformed = detail::check_graph_shape(solved.graph);
    if (malformed)
    {
        return *malformed;
    }
    return detail::find_node_offsets(solved.graph);
}

max_offset_outcome compute_max_offset(solve_result const& solved)
{
    node_offsets_outcome const offsets = compute_node_offsets(solved);
    if (std::holds_alternative<geometry_error>(offsets))
    {
        return std::get<geometry_error>(offsets);
    }
    return detail::find_largest_offset(std::get<node_offsets>(offsets));
}
}

#include "fp_guard_end.h"
