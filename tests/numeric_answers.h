#pragma once

#include <skeleton_solver/strong_value.h>
#include <skeleton_solver/vector2.h>

#include <string>
#include <variant>
#include <vector>

namespace skeleton_solver_tests::detail
{
// A result token: a number compared by bits, a flag, or a count or name compared as text.
using answer = std::variant<double, bool, std::string>;
using answers = std::vector<answer>;

[[nodiscard]] answers answer_result(double number);
[[nodiscard]] answers answer_result(bool flag);
[[nodiscard]] answers answer_result(skeleton_solver::vector2 point);

template <typename Tag>
[[nodiscard]] answers answer_result(skeleton_solver::strong_value<Tag, double> number)
{
    return answer_result(number.value);
}
}
