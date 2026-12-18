#pragma once

#include "record_reader.h"
#include "record_runs.h"

#include <skeleton_solver/diagnostic.h>

#include <array>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

namespace skeleton_solver_oracle::detail
{
// Every diagnostic kind by the word the files spell it with, in the order the kinds are declared.
inline constexpr std::array<std::pair<std::string_view, skeleton_solver::diagnostic_kind>, 13> diagnostic_names{{
    {"winding_normalised", skeleton_solver::diagnostic_kind::winding_normalised},
    {"vertices_canonicalised", skeleton_solver::diagnostic_kind::vertices_canonicalised},
    {"step_failure", skeleton_solver::diagnostic_kind::step_failure},
    {"unresolved_edges", skeleton_solver::diagnostic_kind::unresolved_edges},
    {"coaxial_completion", skeleton_solver::diagnostic_kind::coaxial_completion},
    {"causality_violation", skeleton_solver::diagnostic_kind::causality_violation},
    {"simultaneous_across_rings", skeleton_solver::diagnostic_kind::simultaneous_across_rings},
    {"multi_ring_step_refused", skeleton_solver::diagnostic_kind::multi_ring_step_refused},
    {"holed_topology_violation", skeleton_solver::diagnostic_kind::holed_topology_violation},
    {"holed_equal_time_violation", skeleton_solver::diagnostic_kind::holed_equal_time_violation},
    {"holed_time_order_violation", skeleton_solver::diagnostic_kind::holed_time_order_violation},
    {"holed_planarity_violation", skeleton_solver::diagnostic_kind::holed_planarity_violation},
    {"holed_unculled_self_loop", skeleton_solver::diagnostic_kind::holed_unculled_self_loop},
}};

// The `diagnostics` record and each `diagnostic` record it counts, as `read` gives it.
template <typename Read>
[[nodiscard]] auto read_diagnostic_run(record_reader& reader, Read read)
    -> std::vector<std::invoke_result_t<Read&, record_reader&>>
{
    return read_counted_run(reader, counted_kind{"diagnostics"}, run_kind{"diagnostic"}, std::move(read));
}
}
