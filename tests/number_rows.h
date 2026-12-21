#pragma once

#include <skeleton_solver/strong_value.h>

#include <string>
#include <vector>

namespace skeleton_solver_tests::detail
{
using number_spelling = skeleton_solver::strong_value<struct number_spelling_tag, std::string>;

struct refused_number
{
    std::string name;
    number_spelling spelling;
};

// Each is text that a person might type and that a case file never holds, so that no field holds a number the file
// could not.
[[nodiscard]] std::vector<refused_number> make_refused_numbers();
// Values whose shortest text must read back to the same bits.
[[nodiscard]] std::vector<double> make_round_trip_values();
}
