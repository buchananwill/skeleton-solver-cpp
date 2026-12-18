#pragma once

#include "diagnostic.h"
#include "graph.h"
#include "input_refusal.h"
#include "loop_map.h"
#include "normalisation.h"

#include <variant>
#include <vector>

namespace skeleton_solver
{
struct solve_result
{
    skeleton_solver::graph graph;
    std::vector<diagnostic> diagnostics;
    std::vector<loop_map> loop_maps;
    skeleton_solver::normalisation normalisation;
    bool complete{};
};

using solve_outcome = std::variant<solve_result, input_refusal>;
}
