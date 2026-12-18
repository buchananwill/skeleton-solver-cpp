#pragma once

#include "numeric_answers.h"
#include "token_reader.h"

#include <functional>
#include <map>
#include <string>

namespace skeleton_solver_tests::detail
{
using evaluation = std::function<answers(token_reader&)>;
// Keyed by primitive, or by `<primitive>/<group>` where a group's inputs have a form of their own.
using evaluation_table = std::map<std::string, evaluation, std::less<>>;

[[nodiscard]] evaluation_table make_scalar_evaluations();
[[nodiscard]] evaluation_table make_vector_evaluations();
[[nodiscard]] evaluation_table make_planar_evaluations();
[[nodiscard]] evaluation_table make_sort_evaluations();
}
