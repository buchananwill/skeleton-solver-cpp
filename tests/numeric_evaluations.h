#pragma once

#include "numeric_tokens.h"

#include <skeleton_solver/vector2.h>

#include <functional>
#include <map>
#include <string>
#include <variant>
#include <vector>

namespace skeleton_solver_tests::detail
{
// A result token: a number compared by bits, or a flag, count or name compared as text.
using answer = std::variant<double, std::string>;
using answers = std::vector<answer>;
using evaluation = std::function<answers(token_reader&)>;
// Keyed by primitive, or by `<primitive>/<group>` where a group's inputs have a form of their own.
using evaluation_table = std::map<std::string, evaluation, std::less<>>;

[[nodiscard]] answers answer_number(double number);
[[nodiscard]] answers answer_flag(bool flag);
[[nodiscard]] answers answer_point(skeleton_solver::vector2 point);

[[nodiscard]] evaluation_table make_scalar_evaluations();
[[nodiscard]] evaluation_table make_vector_evaluations();
[[nodiscard]] evaluation_table make_planar_evaluations();
[[nodiscard]] evaluation_table make_sort_evaluations();
}
