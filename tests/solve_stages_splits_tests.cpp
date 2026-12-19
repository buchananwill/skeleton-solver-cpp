#include "solve_stages_rows.h"
#include "solve_stages_split_checks.h"

namespace skeleton_solver_tests::detail
{
void add_splits_rows()
{
    add_split_validation_rows();
    add_split_event_rows();
}
}
