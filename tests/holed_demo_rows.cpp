#include "demo_row.h"
#include "holed_rows.h"
#include "solve_case_list.h"
#include "solve_case_marks.h"

#include <string>
#include <vector>

namespace skeleton_solver_tests::detail
{
void add_holed_demo_rows(std::vector<listed_case> const& listed)
{
    std::vector<std::string> const known_reds = list_known_red_rows();
    for (listed_case const& each : listed)
    {
        if (has_holed_demo_row(each, known_reds))
        {
            add_demo_row("skeleton.holed.demo." + each.id.value, each);
        }
    }
}
}
