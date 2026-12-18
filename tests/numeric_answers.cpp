#include "numeric_evaluations.h"

#include <skeleton_solver/vector2.h>

namespace skeleton_solver_tests::detail
{
answers answer_number(double number)
{
    return answers{number};
}

answers answer_point(skeleton_solver::vector2 point)
{
    return answers{point.x, point.y};
}
}
