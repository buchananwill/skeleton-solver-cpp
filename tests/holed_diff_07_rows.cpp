#include "holed_rows.h"
#include "solve_case_list.h"
#include "solve_case_marks.h"
#include "step_limit_row.h"

#include <vector>

namespace skeleton_solver_tests::detail
{
void add_holed_step_limit_rows(std::vector<listed_case> const& listed)
{
    for (listed_case const& each : listed)
    {
        if (is_solved_holed(each))
        {
            add_step_limit_row("skeleton.holed.diff_07." + each.id.value, each);
        }
    }
}
}
