#pragma once

#include <string_view>

namespace skeleton_solver_tests::detail
{
struct listed_case;

// Registers the row `name`: the case's solved scene draws the same SVG bytes as the replay of its record.
void add_demo_row(std::string_view name, listed_case const& listed);
}
