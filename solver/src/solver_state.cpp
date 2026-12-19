#include "fp_guard.h"

#include "solver_state.h"

#include "boundary.h"
#include "exterior_graph.h"
#include "skeleton_solver/graph.h"
#include "tolerances.h"
#include "wavefront_link_types.h"

#include <cstddef>
#include <utility>
#include <vector>

namespace skeleton_solver::detail
{
solver_state make_solver_state(prepared_boundary const& prepared)
{
    skeleton_solver::graph exterior = make_exterior_graph(prepared);
    auto const exterior_count = static_cast<std::size_t>(exterior.num_exterior_nodes);
    return solver_state{
        .graph = std::move(exterior),
        .accepted = std::vector<bool>(exterior_count, false),
        .wavefront = std::vector<wavefront_links>(exterior_count),
        .memo = {},
        .tolerances = {.floor = prepared.perceptual_floor,
                       .lane = compute_coaxiality_floor(prepared.perceptual_floor),
                       .resolution = compute_angular_resolution(prepared.perceptual_floor)},
        .step_members = {},
        .diagnostics = {},
    };
}
}

#include "fp_guard_end.h"
