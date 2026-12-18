#include "fp_guard.h"

#include "skeleton_solver/diagnostic_blocking.h"

#include "skeleton_solver/diagnostic.h"

namespace skeleton_solver
{
bool is_blocking(diagnostic_kind kind)
{
    // No default, so that a new kind fails to compile until it is classed.
    switch (kind)
    {
    case diagnostic_kind::winding_normalised:
    case diagnostic_kind::vertices_canonicalised:
    case diagnostic_kind::coaxial_completion:
    case diagnostic_kind::causality_violation:
    case diagnostic_kind::holed_unculled_self_loop:
        return false;
    case diagnostic_kind::step_failure:
    case diagnostic_kind::unresolved_edges:
    case diagnostic_kind::simultaneous_across_rings:
    case diagnostic_kind::multi_ring_step_refused:
    case diagnostic_kind::holed_topology_violation:
    case diagnostic_kind::holed_equal_time_violation:
    case diagnostic_kind::holed_time_order_violation:
    case diagnostic_kind::holed_planarity_violation:
        return true;
    }
    return true;
}
}

#include "fp_guard_end.h"
