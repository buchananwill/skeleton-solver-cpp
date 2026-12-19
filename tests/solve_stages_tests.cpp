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
    detail::add_bisectors_rows();
}
}
