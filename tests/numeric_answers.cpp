#include "numeric_evaluations.h"

#include <skeleton_solver/vector2.h>

#include <string>

namespace skeleton_solver_tests::detail
{
answers answer_number(double number)
{
    return answers{number};
}

answers answer_flag(bool flag)
{
    return answers{std::string{flag ? "1" : "0"}};
}

answers answer_point(skeleton_solver::vector2 point)
{
    return answers{point.x, point.y};
}
}
