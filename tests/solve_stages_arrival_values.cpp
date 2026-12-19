#include "solve_stages_arrival_values.h"

#include "arrival.h"
#include "geometry_roles.h"
#include "solve_stages_checks.h"

namespace skeleton_solver_tests::detail
{
using skeleton_solver::detail::arrival;

arrival make_arrival(double distance, double weight)
{
    return arrival{.distance = skeleton_solver::detail::arrival_distance{distance},
                   .weight = skeleton_solver::detail::edge_weight{weight}};
}

void expect_same_arrival(arrival actual, arrival expected)
{
    expect_bits(actual.distance.value, expected.distance.value, "distance");
    expect_bits(actual.weight.value, expected.weight.value, "weight");
}
}
