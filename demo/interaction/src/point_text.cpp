#include "point_text.h"

#include <skeleton_solver/vector2.h>

#include <skeleton_solver_demo/number_field.h>
#include <string>

namespace skeleton_solver_demo::detail
{
std::string make_point_text(skeleton_solver::vector2 point)
{
    return "(" + format_number(point.x) + ", " + format_number(point.y) + ")";
}
}
