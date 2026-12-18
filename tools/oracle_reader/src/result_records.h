#pragma once

#include "record_reader.h"

#include <skeleton_solver/diagnostic.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/loop_map.h>
#include <skeleton_solver/normalisation.h>

#include <skeleton_solver_oracle/case_record.h>
#include <vector>

namespace skeleton_solver_oracle::detail
{
// The records of a public result and of a refusal. References into the graph are checked by the caller, which learns
// its counts only later.
[[nodiscard]] skeleton_solver::input_refusal read_refusal(record_reader& reader, case_input const& input);
[[nodiscard]] skeleton_solver::normalisation read_normalisation(record_reader& reader);
[[nodiscard]] std::vector<located<skeleton_solver::loop_map>> read_loop_maps(record_reader& reader,
                                                                             case_input const& input);
[[nodiscard]] std::vector<located<skeleton_solver::diagnostic>> read_diagnostics(record_reader& reader);
[[nodiscard]] std::vector<skeleton_solver::loop> read_loop_table(record_reader& reader, int num_exterior_nodes);
}
