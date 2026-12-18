#pragma once

#include "graph.h"
#include "input_refusal.h"
#include "solve_result.h"

#include <cstddef>
#include <optional>
#include <variant>
#include <vector>

namespace skeleton_solver
{
struct stepped_solve_result
{
    std::vector<graph> snapshots;
    solve_result result;
    std::optional<std::size_t> first_failed_snapshot;
};

using stepped_solve_outcome = std::variant<stepped_solve_result, input_refusal>;
}
