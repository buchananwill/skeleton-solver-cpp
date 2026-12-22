#include "solve_stages_builders.h"

#include "bisection.h"
#include "boundary.h"
#include "solve_stages_checks.h"
#include "solver_state.h"
#include "step_input.h"

#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::detail::prepared_boundary;
using skeleton_solver::detail::solver_state;
using skeleton_solver::detail::step_input;

step_input make_step_input(std::vector<int> const& numbers)
{
    return step_input{.members = make_edge_ids(numbers)};
}

solver_state make_initialised_state(prepared_boundary const& prepared)
{
    solver_state state = skeleton_solver::detail::make_solver_state(prepared);
    skeleton_solver::detail::initialise_wavefront(state);
    return state;
}
}
