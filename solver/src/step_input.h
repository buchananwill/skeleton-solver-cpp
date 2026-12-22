#pragma once

#include "skeleton_solver/element_ids.h"

#include <vector>

// AlgorithmStepInput: the bisectors one step takes.
namespace skeleton_solver::detail
{
struct step_input
{
    std::vector<edge_id> members;
};
}
