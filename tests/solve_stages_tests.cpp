#include "solve_stages_rows.h"
#include "suites.h"

namespace skeleton_solver_tests
{
void add_solve_stages_tests()
{
    detail::add_state_rows();
    detail::add_graph_edit_rows();
    detail::add_links_rows();
    detail::add_arrivals_rows();
    detail::add_wall_time_rows();
    detail::add_causality_rows();
    detail::add_denormalisation_rows();
    detail::add_event_order_rows();
    detail::add_coincidence_rows();
}
}
