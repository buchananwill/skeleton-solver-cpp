#include "case_row_checks.h"
#include "holed_rows.h"
#include "solve_case_list.h"
#include "solve_case_marks.h"
#include "test_registry.h"

#include <string>
#include <vector>

namespace skeleton_solver_tests::detail
{
void add_holed_demo_row(listed_case const& listed);

void add_holed_demo_rows(std::vector<listed_case> const& listed)
{
    std::vector<std::string> const known_reds = list_known_red_rows();
    for (listed_case const& each : listed)
    {
        if (is_holed(each.shape) && has_step_row(each, known_reds))
        {
            add_holed_demo_row(each);
        }
    }
}

void add_holed_demo_row(listed_case const& listed)
{
    add_test("skeleton.holed.demo." + listed.id.value, [listed] { check_demo_row(listed); });
}
}
