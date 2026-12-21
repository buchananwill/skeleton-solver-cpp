#include "graph_denormalisation.h"
#include "pun_check.h"

#include <skeleton_solver/graph.h>
#include <skeleton_solver/normalisation.h>

#include <tuple>
#include <type_traits>

SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::denormalise_graph));

// The check compares complete types only, and the header forward-declares both; naming them here includes them.
static_assert(std::is_same_v<skeleton_solver_tests::parameters_of<decltype(skeleton_solver::detail::denormalise_graph)>,
                             std::tuple<skeleton_solver::graph&, skeleton_solver::normalisation>>);
