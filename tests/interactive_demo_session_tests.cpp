#include "interactive_demo_rows.h"
#include "interactive_demo_session_rows.h"

namespace skeleton_solver_tests::detail
{
void add_session_rows()
{
    add_history_rows();
    add_kept_selection_rows();
    add_preview_rows();
    add_opening_rows();
    add_position_rows();
    add_origin_rows();
    add_selecting_rows();
}
}
