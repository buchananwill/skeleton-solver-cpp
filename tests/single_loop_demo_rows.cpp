#include "case_row_checks.h"
#include "single_loop_rows.h"
#include "solve_case_list.h"
#include "solve_case_marks.h"
#include "test_registry.h"

#include <string>
#include <vector>

namespace skeleton_solver_tests::detail
{
void add_demo_row(listed_case const& listed);

void add_demo_rows(std::vector<listed_case> const& listed)
{
    std::vector<std::string> const known_reds = list_known_red_rows();
    for (listed_case const& each : listed)
    {
        bool const is_single_loop_corpus = each.origin == case_origin::corpus && !is_holed(each.shape);
        if (is_single_loop_corpus && has_step_row(each, known_reds))
        {
            add_demo_row(each);
        }
    }
}

void add_demo_row(listed_case const& listed)
{
    add_test(make_suite_name("single_loop_demo", listed) + "." + listed.id.value, [listed] { check_demo_row(listed); });
}
}
