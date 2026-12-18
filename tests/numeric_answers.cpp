#include "numeric_answers.h"

#include <skeleton_solver/vector2.h>

namespace skeleton_solver_tests::detail
{
answers answer_result(double number)
{
    return answers{number};
}

answers answer_result(bool flag)
{
    return answers{flag};
}

answers answer_result(skeleton_solver::vector2 point)
{
    return answers{point.x, point.y};
}
}
