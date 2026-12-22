#pragma once

#include <string_view>

namespace skeleton_solver_demo::detail
{
struct numbered_line
{
    int number{};          // from 1
    std::string_view text; // borrows the text it was read from
};
}
