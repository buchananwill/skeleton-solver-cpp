#include "collision.h"
#include "collision_event.h"
#include "solve_stages_checks.h"
#include "solve_stages_pricing_checks.h"
#include "solve_stages_pricing_states.h"
#include "solve_stages_rows.h"
#include "solver_state.h"
#include "test_registry.h"

#include <string>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::detail::collide_interior_edges;
using skeleton_solver::detail::colliding_edges;
using skeleton_solver::detail::solver_state;

struct silent_row
{
    std::string name;
    solver_state state;
    colliding_edges pair;
};

// Events 23: the kinds with no event, and head-on rates that cancel.
void add_pricing_kind_rows()
{
    std::vector<silent_row> const rows{
        {.name = "diverging",
         .state = make_corner_pair_state(point(0.5, 0.5), point(-0.5, 0.5)),
         .pair = make_edge_pair(4, 5)},
        {.name = "parallel",
         .state = make_corner_pair_state(point(0.5, 0.5), point(0.5, 0.5)),
         .pair = make_edge_pair(4, 5)},
        {.name = "identical_source",
         .state = make_square_state_with_bisectors({point(0.5, 0.5), point(-0.5, 0.5)}),
         .pair = make_edge_pair(4, 5)},
        {.name = "collinear_from_the_second", .state = make_collinear_state(), .pair = make_edge_pair(5, 4)},
        {.name = "head_on_with_cancelling_rates", .state = make_cancelling_state(), .pair = make_edge_pair(4, 5)}};
    for (silent_row const& row : rows)
    {
        add_test("skeleton.solve_stages.pricing.no_event." + row.name,
                 [row] { expect_no_events(collide_interior_edges(row.state, row.pair)); });
    }
}
}
