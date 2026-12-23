// skeleton.single_loop: the node's own rows (single-loop proof decision 11).
#include "single_loop_rows.h"
#include "solve_case_list.h"
#include "suites.h"

#include <vector>

namespace skeleton_solver_tests
{
void add_single_loop_tests()
{
    std::vector<detail::listed_case> const listed = detail::list_solve_cases();
    detail::add_unwound_rows(listed);
    detail::add_several_rings_rows(listed);
    detail::add_invariant_rows(listed);
    detail::add_step_limit_rows(listed);
    detail::add_named_deviation_rows(listed);
    detail::add_parity_verdict_rows();
    detail::add_demo_rows(listed);
}
}
