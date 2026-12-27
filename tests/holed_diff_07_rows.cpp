#include "case_row_checks.h"
#include "holed_rows.h"
#include "solve_case_list.h"
#include "test_registry.h"

#include <vector>

namespace skeleton_solver_tests::detail
{
void add_holed_step_limit_row(listed_case const& listed);

void add_holed_step_limit_rows(std::vector<listed_case> const& listed)
{
    // No holed case is a refusal of its input, so every one is solved, those refused by name included.
    for (listed_case const& each : listed)
    {
        if (is_holed(each.shape))
        {
            add_holed_step_limit_row(each);
        }
    }
}

void add_holed_step_limit_row(listed_case const& listed)
{
    add_test("skeleton.holed.diff_07." + listed.id.value, [listed] { check_step_limit_row(listed); });
}
}
