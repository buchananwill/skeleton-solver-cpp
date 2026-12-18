#pragma once

#include <skeleton_solver/canonicalise_for_solve.h>
#include <skeleton_solver/diagnostic.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/loop_map.h>
#include <skeleton_solver/normalisation.h>
#include <skeleton_solver/vector2.h>

#include <optional>
#include <skeleton_solver_oracle/case_record.h>
#include <skeleton_solver_oracle/outline_predicate.h>
#include <skeleton_solver_oracle/read_result.h>
#include <string_view>
#include <variant>
#include <vector>

namespace skeleton_solver_oracle
{
struct boundary_result
{
    skeleton_solver::normalisation normalisation;
    std::vector<skeleton_solver::loop> loops;
    std::vector<skeleton_solver::loop_map> loop_maps;
    std::vector<skeleton_solver::vector2> unit_vertices;
    std::vector<double> weights;
    std::vector<skeleton_solver::diagnostic_kind> diagnostics;
    std::vector<outline_predicate> outline; // single loop only
};

struct boundary_record
{
    case_input input;
    std::variant<boundary_result, skeleton_solver::input_refusal> outcome;
    std::optional<skeleton_solver::canonicalise_outcome> for_solve; // single loop only
};

[[nodiscard]] read_result<boundary_record> read_boundary_case(std::string_view text);
}
