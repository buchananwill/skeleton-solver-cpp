#pragma once

#include <skeleton_solver/strong_value.h>

#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace skeleton_solver
{
struct diagnostic;
struct input_refusal;
struct stepped_solve_result;
}

namespace skeleton_solver_tests::detail
{
using difference_place = skeleton_solver::strong_value<struct difference_place_tag, std::string>;
using difference_line = skeleton_solver::strong_value<struct difference_line_tag, std::string>;

struct expected_line
{
    difference_place place;                 // the line's start
    std::optional<difference_line> whole{}; // where a kind or an id is spelled, the line entire
};

template <typename Outcome>
struct changed_row
{
    std::string name;
    std::vector<expected_line> lines; // in order
    std::function<void(Outcome&)> change;
};

using changed_result_row = changed_row<skeleton_solver::stepped_solve_result>;
using changed_refusal_row = changed_row<skeleton_solver::input_refusal>;

[[nodiscard]] skeleton_solver::diagnostic make_causality();
[[nodiscard]] std::vector<changed_result_row> make_changed_rows();
[[nodiscard]] std::vector<changed_refusal_row> make_changed_refusal_rows();
}
