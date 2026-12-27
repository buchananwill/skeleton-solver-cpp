#include "demo_row.h"
#include "single_loop_rows.h"
#include "solve_case_list.h"
#include "solve_case_marks.h"

#include <string>
#include <vector>

namespace skeleton_solver_tests::detail
{
void add_demo_rows(std::vector<listed_case> const& listed)
{
    std::vector<std::string> const known_reds = list_known_red_rows();
    for (listed_case const& each : listed)
    {
        if (has_single_loop_demo_row(each, known_reds))
        {
            add_demo_row(make_suite_name("single_loop_demo", each) + "." + each.id.value, each);
        }
    }
}
}
