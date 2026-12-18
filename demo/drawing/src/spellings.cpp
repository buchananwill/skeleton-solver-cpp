#include "spellings.h"

#include "element_class.h"

#include <skeleton_solver/diagnostic.h>
#include <skeleton_solver/input_refusal.h>

#include <string_view>

namespace skeleton_solver_demo::detail
{
std::string_view spell(element_class drawn_as)
{
    switch (drawn_as)
    {
    case element_class::outline:
        return "outline";
    case element_class::hole:
        return "hole";
    case element_class::vertex:
        return "vertex";
    case element_class::skeleton:
        return "skeleton";
    case element_class::newly_targeted:
        return "new";
    case element_class::culled:
        return "culled";
    case element_class::open:
        return "open";
    case element_class::unresolved:
        return "unresolved";
    case element_class::mark:
        return "mark";
    case element_class::failed:
        return "failed";
    }
    return "unknown";
}

std::string_view spell(skeleton_solver::refusal_kind kind)
{
    switch (kind)
    {
    case skeleton_solver::refusal_kind::too_few_vertices:
        return "too_few_vertices";
    case skeleton_solver::refusal_kind::non_finite_vertex:
        return "non_finite_vertex";
    case skeleton_solver::refusal_kind::weight_count:
        return "weight_count";
    case skeleton_solver::refusal_kind::weight_not_finite_positive:
        return "weight_not_finite_positive";
    case skeleton_solver::refusal_kind::weight_ratio:
        return "weight_ratio";
    case skeleton_solver::refusal_kind::weight_change_without_corner:
        return "weight_change_without_corner";
    case skeleton_solver::refusal_kind::mis_wound_loop:
        return "mis_wound_loop";
    case skeleton_solver::refusal_kind::loop_conflict:
        return "loop_conflict";
    case skeleton_solver::refusal_kind::self_intersecting:
        return "self_intersecting";
    case skeleton_solver::refusal_kind::outline_touches_itself:
        return "outline_touches_itself";
    case skeleton_solver::refusal_kind::outline_without_area:
        return "outline_without_area";
    case skeleton_solver::refusal_kind::invalid_option:
        return "invalid_option";
    case skeleton_solver::refusal_kind::input_too_large:
        return "input_too_large";
    case skeleton_solver::refusal_kind::unsupported_floating_point_environment:
        return "unsupported_floating_point_environment";
    case skeleton_solver::refusal_kind::extent_out_of_range:
        return "extent_out_of_range";
    }
    return "unknown";
}

std::string_view spell(skeleton_solver::diagnostic_kind kind)
{
    switch (kind)
    {
    case skeleton_solver::diagnostic_kind::winding_normalised:
        return "winding_normalised";
    case skeleton_solver::diagnostic_kind::vertices_canonicalised:
        return "vertices_canonicalised";
    case skeleton_solver::diagnostic_kind::step_failure:
        return "step_failure";
    case skeleton_solver::diagnostic_kind::unresolved_edges:
        return "unresolved_edges";
    case skeleton_solver::diagnostic_kind::coaxial_completion:
        return "coaxial_completion";
    case skeleton_solver::diagnostic_kind::causality_violation:
        return "causality_violation";
    case skeleton_solver::diagnostic_kind::simultaneous_across_rings:
        return "simultaneous_across_rings";
    case skeleton_solver::diagnostic_kind::multi_ring_step_refused:
        return "multi_ring_step_refused";
    case skeleton_solver::diagnostic_kind::holed_topology_violation:
        return "holed_topology_violation";
    case skeleton_solver::diagnostic_kind::holed_equal_time_violation:
        return "holed_equal_time_violation";
    case skeleton_solver::diagnostic_kind::holed_time_order_violation:
        return "holed_time_order_violation";
    case skeleton_solver::diagnostic_kind::holed_planarity_violation:
        return "holed_planarity_violation";
    case skeleton_solver::diagnostic_kind::holed_unculled_self_loop:
        return "holed_unculled_self_loop";
    }
    return "unknown";
}

std::string_view spell(skeleton_solver::causality_oracle oracle)
{
    switch (oracle)
    {
    case skeleton_solver::causality_oracle::offset:
        return "offset";
    case skeleton_solver::causality_oracle::clearance:
        return "clearance";
    case skeleton_solver::causality_oracle::direction:
        return "direction";
    case skeleton_solver::causality_oracle::rate:
        return "rate";
    }
    return "unknown";
}
}
