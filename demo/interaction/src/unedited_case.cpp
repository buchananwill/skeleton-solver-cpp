#include "unedited_case.h"

#include <skeleton_solver_demo/session.h>

namespace skeleton_solver_demo::detail
{
bool is_unedited_case(session const& shown)
{
    return shown.opened.has_value() && !shown.preview.has_value() && shown.history.current == 0;
}
}
