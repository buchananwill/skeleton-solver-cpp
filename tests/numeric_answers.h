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

[[nodiscard]] answers answer_result(skeleton_solver::vector2 point);

// A number, or a flag.
template <typename Scalar>
[[nodiscard]] answers answer_result(Scalar scalar)
{
    return answers{scalar};
}

template <typename Tag>
[[nodiscard]] answers answer_result(skeleton_solver::strong_value<Tag, double> number)
{
    return answer_result(number.value);
}
}
