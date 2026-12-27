// skeleton.holed: the holed solver's own rows (holed proof decision 12).
#include "holed_rows.h"
#include "solve_case_list.h"
#include "suites.h"

#include <vector>

namespace skeleton_solver_tests
{
void add_holed_tests()
{
    std::vector<detail::listed_case> const listed = detail::list_solve_cases();
    detail::add_holed_refused_rows(listed);
    detail::add_holed_step_limit_rows(listed);
    detail::add_holed_demo_rows(listed);
}
}
